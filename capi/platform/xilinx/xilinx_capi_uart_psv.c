/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Xilinx XUartPsv UART driver (Versal PS UART, Arm PL011)
 *
 * SDT BSP only. IRQ is explicit via capi_uart_xilinx_config; on Versal the
 * interrupt ID comes from the BSP (XGet_IntrId() of the instance IntrId).
 * capi_irq_init() must be called before async ops will work.
 *
 * Same structure as the XUartPs backend (xilinx_capi_uart_ps.c). PL011
 * differences: parity is encoded as enable / even / stick bits, there is one
 * TX interrupt (TXIM) and the RX timeout is fixed by the hardware.
 */

#include <capi_uart.h>
#include <xilinx_capi_uart_priv.h>
#include <capi_alloc.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <string.h>
#include "capi_irq.h"
#include "xinterrupt_wrap.h"

#ifdef XPAR_XUARTPSV_NUM_INSTANCES

/* Common UART reset/default line coding used when the caller does not provide one. */
#define CAPI_UART_PSV_DEFAULT_BAUDRATE	115200U

/* PL011 interrupt groups (UARTIMSC bits). */
#define PSV_TX_IRQS	XUARTPSV_UARTIMSC_TXIM
#define PSV_RX_IRQS	(XUARTPSV_UARTIMSC_RXIM | XUARTPSV_UARTIMSC_RTIM)
#define PSV_ERR_IRQS	(XUARTPSV_UARTIMSC_PEIM | XUARTPSV_UARTIMSC_FEIM | \
			 XUARTPSV_UARTIMSC_OEIM | XUARTPSV_UARTIMSC_BEIM)

static int capi_uart_psv_init(struct capi_uart_handle **handle,
			     const struct capi_uart_config *config);
static int capi_uart_psv_deinit(struct capi_uart_handle *handle);
static int capi_uart_psv_get_line_config(struct capi_uart_handle *handle,
					struct capi_uart_line_config *line_config);
static int capi_uart_psv_set_line_config(struct capi_uart_handle *handle,
					struct capi_uart_line_config *line_config);
static int capi_uart_psv_enable_fifo(struct capi_uart_handle *handle,
				    bool enable);
static int capi_uart_psv_flush_tx_fifo(struct capi_uart_handle *handle);
static int capi_uart_psv_flush_rx_fifo(struct capi_uart_handle *handle);
static int capi_uart_psv_get_rx_fifo_count(struct capi_uart_handle *handle,
		uint16_t *count);
static int capi_uart_psv_get_tx_fifo_count(struct capi_uart_handle *handle,
		uint16_t *count);
static int capi_uart_psv_transmit(struct capi_uart_handle *handle, uint8_t *buf,
				 uint32_t len);
static int capi_uart_psv_receive(struct capi_uart_handle *handle, uint8_t *buf,
				uint32_t len);
static int capi_uart_psv_register_callback(struct capi_uart_handle *handle,
		capi_uart_callback const callback,
		void *const callback_arg);
static int capi_uart_psv_transmit_async(struct capi_uart_handle *handle,
				       uint8_t *buf, uint32_t len);
static int capi_uart_psv_receive_async(struct capi_uart_handle *handle,
				      uint8_t *buf, uint32_t len);
static int capi_uart_psv_get_interrupt_reason(struct capi_uart_handle *handle,
		enum capi_uart_interrupt_reason *reason);
static int capi_uart_psv_get_line_status(struct capi_uart_handle *handle,
					uint32_t *status_flags);
static int capi_uart_psv_set_irq_tx(struct capi_uart_handle *handle,
				   bool enable);
static int capi_uart_psv_irq_tx_ready(struct capi_uart_handle *handle,
				     bool *ready);
static int capi_uart_psv_irq_tx_complete(struct capi_uart_handle *handle,
					bool *complete);
static int capi_uart_psv_set_irq_rx(struct capi_uart_handle *handle,
				   bool enable);
static int capi_uart_psv_irq_rx_ready(struct capi_uart_handle *handle,
				     bool *ready);
static int capi_uart_psv_set_irq_err(struct capi_uart_handle *handle,
				    bool enable);
static int capi_uart_psv_is_irq_pending(struct capi_uart_handle *handle,
				       bool *pending);
static void capi_uart_psv_isr(void *handle);
static void psv_tx_done(struct capi_uart_xilinx_handle *xh, u32 event_data);
static void psv_rx_done(struct capi_uart_xilinx_handle *xh, u32 event_data);
static void psv_event_handler(void *callback_ref, u32 event, u32 event_data);

const struct capi_uart_ops capi_uart_xilinx_psv_ops = {
	.init = capi_uart_psv_init,
	.deinit = capi_uart_psv_deinit,
	.get_line_config = capi_uart_psv_get_line_config,
	.set_line_config = capi_uart_psv_set_line_config,
	.enable_fifo = capi_uart_psv_enable_fifo,
	.flush_tx_fifo = capi_uart_psv_flush_tx_fifo,
	.flush_rx_fifo = capi_uart_psv_flush_rx_fifo,
	.get_rx_fifo_count = capi_uart_psv_get_rx_fifo_count,
	.get_tx_fifo_count = capi_uart_psv_get_tx_fifo_count,
	.transmit = capi_uart_psv_transmit,
	.receive = capi_uart_psv_receive,
	.register_callback = capi_uart_psv_register_callback,
	.transmit_async = capi_uart_psv_transmit_async,
	.receive_async = capi_uart_psv_receive_async,
	.get_interrupt_reason = capi_uart_psv_get_interrupt_reason,
	.get_line_status = capi_uart_psv_get_line_status,
	.transmit_9bit = NULL,
	.receive_9bit = NULL,
	.set_flow_control_state = NULL,
	.get_flow_control_state = NULL,
	.isr = capi_uart_psv_isr,
	.read_byte = NULL,
	.write_byte = NULL,
	.set_irq_tx = capi_uart_psv_set_irq_tx,
	.irq_tx_ready = capi_uart_psv_irq_tx_ready,
	.irq_tx_complete = capi_uart_psv_irq_tx_complete,
	.set_irq_rx = capi_uart_psv_set_irq_rx,
	.irq_rx_ready = capi_uart_psv_irq_rx_ready,
	.set_irq_err = capi_uart_psv_set_irq_err,
	.is_irq_pending = capi_uart_psv_is_irq_pending,
};

static XUartPsv *inst(struct capi_uart_xilinx_handle *xh)
{
	return (XUartPsv *)xh->instance;
}

/*
 * Busy checks are PER DIRECTION. TX and RX are independent on a UART, and the
 * async API is explicitly built around holding a receive armed while traffic
 * moves the other way, so a pending receive must not block a transmit (or the
 * reverse). A combined check refuses exactly the arm-RX-then-send-TX sequence
 * that full-duplex callers rely on.
 */
static bool psv_tx_busy(struct capi_uart_xilinx_handle *xh)
{
	return inst(xh)->SendBuffer.RemainingBytes > 0;
}

static bool psv_rx_busy(struct capi_uart_xilinx_handle *xh)
{
	return inst(xh)->ReceiveBuffer.RemainingBytes > 0;
}

static void psv_free_allocated_handle(struct capi_uart_handle **handle)
{
	if (handle == NULL || *handle == NULL)
		return;

	capi_free((*handle)->priv);
	capi_free(*handle);
	*handle = NULL;
}

/**
 * @brief Initialize the CAPI backend instance.
 * @note PSV: XUartPsv_LookupConfig()/XUartPsv_CfgInitialize().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_init(struct capi_uart_handle **handle,
			     const struct capi_uart_config *config)
{
	if (handle == NULL || config == NULL)
		return -EINVAL;
	/* XUartPsv async support is IRQ-only. */
	if (config->dma_handle != NULL)
		return -ENOTSUP;

	int ret;
	bool alloc = (*handle == NULL);
	struct capi_uart_handle *h = *handle;
	struct capi_uart_xilinx_handle *xh;

	if (alloc) {
		h = capi_malloc(sizeof(*h));
		if (h == NULL)
			return -ENOMEM;
		memset(h, 0, sizeof(*h));

		xh = capi_malloc(sizeof(*xh));
		if (xh == NULL) {
			capi_free(h);
			return -ENOMEM;
		}
		h->priv = xh;
		*handle = h;
	} else {
		xh = h->priv;
		if (xh == NULL)
			return -EINVAL;
	}

	memset(xh, 0, sizeof(*xh));
	h->init_allocated = alloc;
	h->ops = config->ops ? config->ops : &capi_uart_xilinx_psv_ops;
	h->priv = xh;

	xh->line_config.baudrate = CAPI_UART_PSV_DEFAULT_BAUDRATE;
	xh->line_config.size = CAPI_UART_DATA_BITS_8;
	xh->line_config.parity = CAPI_UART_PARITY_NONE;
	xh->line_config.stop_bits = CAPI_UART_STOP_1_BIT;
	xh->line_config.flow_control = CAPI_UART_FLOW_CONTROL_NONE;
	if (config->line_config != NULL)
		memcpy(&xh->line_config, config->line_config, sizeof(xh->line_config));

	XUartPsv_Config *cfg = XUartPsv_LookupConfig((UINTPTR)config->identifier);
	if (cfg == NULL) {
		if (alloc)
			psv_free_allocated_handle(handle);
		return -ENODEV;
	}

	XUartPsv *ps = capi_malloc(sizeof(XUartPsv));
	if (ps == NULL) {
		if (alloc)
			psv_free_allocated_handle(handle);
		return -ENOMEM;
	}
	memset(ps, 0, sizeof(XUartPsv));

	if (XUartPsv_CfgInitialize(ps, cfg, cfg->BaseAddress) != XST_SUCCESS) {
		capi_free(ps);
		if (alloc)
			psv_free_allocated_handle(handle);
		return -EIO;
	}

	xh->instance = ps;

	ret = capi_uart_psv_set_line_config(h, &xh->line_config);
	if (ret) {
		capi_free(ps);
		if (alloc)
			psv_free_allocated_handle(handle);
		return ret;
	}
	XUartPsv_SetHandler(ps, psv_event_handler, xh);

	const struct capi_uart_xilinx_config *xcfg =
		(const struct capi_uart_xilinx_config *)config->extra;
	if (xcfg != NULL && xcfg->use_irq) {
		uint32_t irq_id = xcfg->irq_id;
		int ret = capi_irq_connect(irq_id, capi_uart_psv_isr, h);
		if (ret == 0) {
			capi_irq_set_level_edge_trigger(irq_id, CAPI_IRQ_LEVEL_HIGH);
			ret = capi_irq_enable(irq_id);
			if (ret == 0) {
				xh->irq_id = irq_id;
				xh->use_irq = true;
			}
		}
	}

	return 0;
}

/**
 * @brief Deinitialize the CAPI backend instance.
 * @note PSV: XUartPsv_DisableUart()/XUartPsv_SetInterruptMask(0).
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_deinit(struct capi_uart_handle *handle)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	if (xh == NULL)
		return -EINVAL;

	if (inst(xh)->SendBuffer.RemainingBytes > 0
	    || inst(xh)->ReceiveBuffer.RemainingBytes > 0)
		return -EBUSY;

	if (xh->use_irq) {
		capi_irq_disable(xh->irq_id);
		xh->use_irq = false;
	}

	XUartPsv_DisableUart(inst(xh));
	XUartPsv_SetOperMode(inst(xh), 0);
	XUartPsv_SetInterruptMask(inst(xh), 0);

	capi_free(xh->instance);
	xh->instance = NULL;

	if (handle->init_allocated) {
		capi_free(xh);
		capi_free(handle);
	} else {
		handle->ops = NULL;
	}

	return 0;
}

/**
 * @brief Get the UART line configuration.
 * @note PSV: XUartPsv_GetDataFormat()/XUartPsv_ReadReg().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_get_line_config(struct capi_uart_handle *handle,
					struct capi_uart_line_config *line_config)
{
	if (handle == NULL || line_config == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	XUartPsvFormat fmt;
	XUartPsv_GetDataFormat(inst(xh), &fmt);

	line_config->baudrate = fmt.BaudRate;

	switch (fmt.DataBits) {
	case XUARTPSV_FORMAT_6_BITS:
		line_config->size = CAPI_UART_DATA_BITS_6;
		break;
	case XUARTPSV_FORMAT_7_BITS:
		line_config->size = CAPI_UART_DATA_BITS_7;
		break;
	default:
		line_config->size = CAPI_UART_DATA_BITS_8;
		break;
	}

	/* XUartPsv_GetDataFormat() only reports parity enable; read LCR. */
	u32 lcr = XUartPsv_ReadReg(inst(xh)->Config.BaseAddress,
				   XUARTPSV_UARTLCR_OFFSET);
	if (!(lcr & XUARTPSV_UARTLCR_PEN))
		line_config->parity = CAPI_UART_PARITY_NONE;
	else if (lcr & XUARTPSV_UARTLCR_SPS)
		line_config->parity = (lcr & XUARTPSV_UARTLCR_EPS) ?
				      CAPI_UART_PARITY_SPACE :
				      CAPI_UART_PARITY_MARK;
	else
		line_config->parity = (lcr & XUARTPSV_UARTLCR_EPS) ?
				      CAPI_UART_PARITY_EVEN :
				      CAPI_UART_PARITY_ODD;

	line_config->stop_bits = (fmt.StopBits == XUARTPSV_FORMAT_2_STOP_BIT) ?
				 CAPI_UART_STOP_2_BIT
				 : CAPI_UART_STOP_1_BIT;

	u32 cr = XUartPsv_ReadReg(inst(xh)->Config.BaseAddress,
				  XUARTPSV_UARTCR_OFFSET);
	line_config->loopback = (cr & XUARTPSV_UARTCR_LBE) ? true : false;

	/* Not supported by this backend; return safe defaults. */
	line_config->flow_control = CAPI_UART_FLOW_CONTROL_NONE;
	line_config->address_mode = CAPI_UART_ADDRESS_MODE_DISABLED;
	line_config->device_address = 0;
	line_config->sticky_parity = false;

	return 0;
}

/**
 * @brief Set the UART line configuration.
 * @note PSV: XUartPsv_SetBaudRate()/XUartPsv_SetDataFormat().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_set_line_config(struct capi_uart_handle *handle,
					struct capi_uart_line_config *line_config)
{
	if (handle == NULL || line_config == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;

	/* Reject line-config fields this backend does not support. */
	if (line_config->flow_control != CAPI_UART_FLOW_CONTROL_NONE)
		return -ENOTSUP;
	if (line_config->address_mode != CAPI_UART_ADDRESS_MODE_DISABLED)
		return -ENOTSUP;
	if (line_config->device_address != 0)
		return -ENOTSUP;
	if (line_config->sticky_parity)
		return -ENOTSUP;
	if (line_config->parity == CAPI_UART_PARITY_MARK ||
	    line_config->parity == CAPI_UART_PARITY_SPACE)
		return -ENOTSUP;

	XUartPsvFormat fmt;
	fmt.BaudRate = line_config->baudrate;

	switch (line_config->size) {
	case CAPI_UART_DATA_BITS_6:
		fmt.DataBits = XUARTPSV_FORMAT_6_BITS;
		break;
	case CAPI_UART_DATA_BITS_7:
		fmt.DataBits = XUARTPSV_FORMAT_7_BITS;
		break;
	case CAPI_UART_DATA_BITS_8:
		fmt.DataBits = XUARTPSV_FORMAT_8_BITS;
		break;
	default:
		return -ENOTSUP;
	}

	switch (line_config->parity) {
	case CAPI_UART_PARITY_NONE:
		fmt.Parity = XUARTPSV_FORMAT_NO_PARITY;
		break;
	case CAPI_UART_PARITY_ODD:
		fmt.Parity = XUARTPSV_FORMAT_EN_PARITY;
		break;
	case CAPI_UART_PARITY_EVEN:
		fmt.Parity = XUARTPSV_FORMAT_EN_PARITY |
			     XUARTPSV_FORMAT_EVEN_PARITY;
		break;
	default:
		return -ENOTSUP;
	}

	switch (line_config->stop_bits) {
	case CAPI_UART_STOP_1_BIT:
		fmt.StopBits = XUARTPSV_FORMAT_1_STOP_BIT;
		break;
	case CAPI_UART_STOP_2_BIT:
		fmt.StopBits = XUARTPSV_FORMAT_2_STOP_BIT;
		break;
	default:
		return -ENOTSUP;
	}

	if (XUartPsv_SetBaudRate(inst(xh), fmt.BaudRate) != XST_SUCCESS)
		return -EINVAL;

	if (XUartPsv_SetDataFormat(inst(xh), &fmt) != XST_SUCCESS)
		return -EINVAL;

	u8 oper = line_config->loopback ? XUARTPSV_OPER_MODE_LOCAL_LOOP :
		  XUARTPSV_OPER_MODE_NORMAL;
	XUartPsv_SetOperMode(inst(xh), oper);

	memcpy(&xh->line_config, line_config, sizeof(*line_config));
	return 0;
}

/**
 * @brief Enable or disable UART FIFO behavior.
 * @note PSV: FIFOs are always on.
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_enable_fifo(struct capi_uart_handle *handle,
				    bool enable)
{
	(void)handle;
	(void)enable;
	return 0; /* XUartPsv always uses FIFO */
}

/**
 * @brief Flush the UART TX FIFO.
 * @note PSV: XUartPsv_IsTransmitEmpty().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_flush_tx_fifo(struct capi_uart_handle *handle)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	while (!XUartPsv_IsTransmitEmpty(inst(xh)))
		;
	return 0;
}

/**
 * @brief Flush the UART RX FIFO.
 * @note PSV: XUartPsv_IsReceiveData()/XUartPsv_RecvByte().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_flush_rx_fifo(struct capi_uart_handle *handle)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	UINTPTR base = inst(xh)->Config.BaseAddress;
	while (XUartPsv_IsReceiveData(base))
		(void)XUartPsv_RecvByte(base);
	return 0;
}

/**
 * @brief Get the UART RX FIFO occupancy.
 * @note PSV: XUartPsv_IsReceiveData().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_get_rx_fifo_count(struct capi_uart_handle *handle,
		uint16_t *count)
{
	if (handle == NULL || count == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	*count = XUartPsv_IsReceiveData(inst(xh)->Config.BaseAddress) ? 1 : 0;
	return 0;
}

/**
 * @brief Get the UART TX FIFO occupancy.
 * @note PSV: XUartPsv_IsTransmitEmpty().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_get_tx_fifo_count(struct capi_uart_handle *handle,
		uint16_t *count)
{
	if (handle == NULL || count == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	*count = XUartPsv_IsTransmitEmpty(inst(xh)) ? 0 : 1;
	return 0;
}

/**
 * @brief Run a synchronous transmit operation.
 * @note PSV: XUartPsv_Send()/XUartPsv_IsSending().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_transmit(struct capi_uart_handle *handle, uint8_t *buf,
				 uint32_t len)
{
	if (handle == NULL || buf == NULL)
		return -EINVAL;
	if (len == 0)
		return 0;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	if (psv_tx_busy(xh))
		return -EBUSY;

	/* XUartPsv_Send only pushes what fits in the TX FIFO and relies on the
	 * interrupt handler to feed the rest. In this polled path nothing drains
	 * the remainder, so loop until the whole buffer is queued, waiting for
	 * the FIFO to drain between chunks. */
	uint32_t total = 0;
	while (total < len) {
		total += XUartPsv_Send(inst(xh), buf + total, len - total);
		while (XUartPsv_IsSending(inst(xh)))
			;
	}
	return 0;
}

/**
 * @brief Run a synchronous receive operation.
 * @note PSV: XUartPsv_Recv().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_receive(struct capi_uart_handle *handle, uint8_t *buf,
				uint32_t len)
{
	if (handle == NULL || buf == NULL)
		return -EINVAL;
	if (len == 0)
		return 0;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	if (psv_rx_busy(xh))
		return -EBUSY;

	uint32_t total = 0;
	while (total < len)
		total += XUartPsv_Recv(inst(xh), buf + total, len - total);
	return 0;
}

/**
 * @brief Register the CAPI asynchronous callback.
 * @note PSV: Stores callback for XUartPsv events.
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_register_callback(struct capi_uart_handle *handle,
		capi_uart_callback const callback,
		void *const callback_arg)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	if (xh->use_irq)
		capi_irq_disable(xh->irq_id);
	xh->callback = callback;
	xh->callback_arg = callback_arg;
	if (xh->use_irq)
		capi_irq_enable(xh->irq_id);
	return 0;
}

/**
 * @brief Start an asynchronous transmit operation.
 * @note PSV: XUartPsv_Send()/XUartPsv_SetInterruptMask().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_transmit_async(struct capi_uart_handle *handle,
				       uint8_t *buf, uint32_t len)
{
	if (handle == NULL || buf == NULL)
		return -EINVAL;
	if (len == 0)
		return 0;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	if (!xh->use_irq)
		return -ENOTSUP;
	if (inst(xh)->SendBuffer.RemainingBytes > 0)
		return -EBUSY;

	/* Clear stale TX status before starting this transfer. */
	XUartPsv_WriteReg(inst(xh)->Config.BaseAddress, XUARTPSV_UARTICR_OFFSET,
			  XUARTPSV_UARTIMSC_TXIM);

	/* Send first; XUartPsv_Send disables TX interrupts internally. Arm
	 * TXEMPTY only if more bytes remain in the software buffer. */
	XUartPsv_Send(inst(xh), buf, len);
	if (inst(xh)->SendBuffer.RemainingBytes == 0) {
		psv_tx_done(xh, inst(xh)->SendBuffer.RequestedBytes);
		return 0;
	}

	u32 mask = XUartPsv_GetInterruptMask(inst(xh));
	XUartPsv_SetInterruptMask(inst(xh), mask | XUARTPSV_UARTIMSC_TXIM);

	return 0;
}

/**
 * @brief Start an asynchronous receive operation.
 * @note PSV: XUartPsv_SetInterruptMask()/XUartPsv_Recv().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_receive_async(struct capi_uart_handle *handle,
				      uint8_t *buf, uint32_t len)
{
	if (handle == NULL || buf == NULL)
		return -EINVAL;
	if (len == 0)
		return 0;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	if (!xh->use_irq)
		return -ENOTSUP;
	if (inst(xh)->ReceiveBuffer.RemainingBytes > 0)
		return -EBUSY;

	/* OR in RX bits; preserve any active TX mask bits from transmit_async. */
	u32 mask = XUartPsv_GetInterruptMask(inst(xh));
	XUartPsv_SetInterruptMask(inst(xh),
				  mask | PSV_RX_IRQS | PSV_ERR_IRQS);
	XUartPsv_Recv(inst(xh), buf, len);

	/*
	 * XUartPsv_Recv() drains whatever is already sitting in the RX FIFO
	 * synchronously before returning (XUartPsv_ReceiveBuffer() runs inline,
	 * not from the ISR). If the caller pre-buffered the full transfer with
	 * a blocking transmit before arming this receive, len bytes are
	 * already in the FIFO and RemainingBytes hits 0 right here -- no RX
	 * interrupt is coming to complete it, since there is no new edge on an
	 * already-idle line. Mirrors the equivalent lite/NS550 UART fixes.
	 */
	if (inst(xh)->ReceiveBuffer.RemainingBytes == 0)
		psv_rx_done(xh, inst(xh)->ReceiveBuffer.RequestedBytes);

	return 0;
}

/**
 * @brief Get the last UART interrupt reason.
 * @note PSV: Returns cached ISR reason.
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_get_interrupt_reason(struct capi_uart_handle *handle,
		enum capi_uart_interrupt_reason *reason)
{
	if (handle == NULL || reason == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	*reason = xh->last_interrupt_reason;
	return 0;
}

/**
 * @brief Get UART line status flags.
 * @note PSV: XUartPsv_ReadReg(RIS).
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_get_line_status(struct capi_uart_handle *handle,
					uint32_t *status_flags)
{
	if (handle == NULL || status_flags == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	UINTPTR base = inst(xh)->Config.BaseAddress;
	*status_flags = 0;

	u32 ris = XUartPsv_ReadReg(base, XUARTPSV_UARTRIS_OFFSET);

	if (ris & XUARTPSV_UARTRIS_BERIS)
		*status_flags |= CAPI_UART_LINE_STAT_BREAK_IND;
	if (ris & XUARTPSV_UARTRIS_FERIS)
		*status_flags |= CAPI_UART_LINE_STAT_FRAMING_ERROR;
	if (ris & XUARTPSV_UARTRIS_PERIS)
		*status_flags |= CAPI_UART_LINE_STAT_PARITY_ERROR;
	if (ris & XUARTPSV_UARTRIS_OERIS)
		*status_flags |= CAPI_UART_LINE_STAT_OVERRUN_ERROR;

	return 0;
}

/**
 * @brief Dispatch the backend interrupt handler.
 * @note PSV: XUartPsv_InterruptHandler().
 *
 */
static void capi_uart_psv_isr(void *handle)
{
	if (handle == NULL)
		return;

	struct capi_uart_xilinx_handle *xh = ((struct capi_uart_handle *)handle)->priv;
	XUartPsv_InterruptHandler(inst(xh));
}

static void psv_tx_done(struct capi_uart_xilinx_handle *xh, u32 event_data)
{
	if (xh == NULL || xh->instance == NULL)
		return;

	if (inst(xh)->SendBuffer.RequestedBytes == 0 && event_data == 0)
		return;
	if (event_data == 0)
		event_data = inst(xh)->SendBuffer.RequestedBytes;

	xh->last_interrupt_reason = CAPI_UART_INTR_TX_BUFFER_EMPTY;
	XUartPsv_SetInterruptMask(inst(xh), XUartPsv_GetInterruptMask(inst(xh)) &
				  ~PSV_TX_IRQS);
	inst(xh)->SendBuffer.RequestedBytes = 0;
	if (xh->callback)
		xh->callback(CAPI_UART_EVENT_TX_DONE, xh->callback_arg, event_data);
}

static void psv_rx_done(struct capi_uart_xilinx_handle *xh, u32 event_data)
{
	xh->last_interrupt_reason = CAPI_UART_INTR_RX_BUFFER_FULL;
	XUartPsv_SetInterruptMask(inst(xh),
				  XUartPsv_GetInterruptMask(inst(xh)) &
				  ~PSV_RX_IRQS);
	if (xh->callback)
		xh->callback(CAPI_UART_EVENT_RX_DONE, xh->callback_arg, event_data);
}

static void psv_event_handler(void *callback_ref, u32 event, u32 event_data)
{
	struct capi_uart_xilinx_handle *xh = (struct capi_uart_xilinx_handle *)
					     callback_ref;

	if (xh == NULL || xh->instance == NULL)
		return;

	u32 rx_remaining = inst(xh)->ReceiveBuffer.RemainingBytes;

	switch (event) {
	case XUARTPSV_EVENT_SENT_DATA: /* 3 */
		psv_tx_done(xh, event_data);
		break;

	case XUARTPSV_EVENT_RECV_DATA: /* 1 */
		xh->last_interrupt_reason = CAPI_UART_INTR_RX_BUFFER_FULL;
		if (rx_remaining == 0)
			psv_rx_done(xh, event_data);
		break;

	case XUARTPSV_EVENT_RECV_TOUT: /* 2 */
		xh->last_interrupt_reason = CAPI_UART_INTR_RX_BUFFER_FULL;
		/*
		 * A receive timeout is only terminal when the request is actually
		 * satisfied. With bytes still outstanding it means the wire went
		 * briefly idle mid-transfer -- report RX_TIMEOUT as progress and
		 * leave the receive armed so the rest still completes. Masking here
		 * instead would disable the very interrupt the remaining bytes need,
		 * so RX_DONE could never follow and the transfer would stall
		 * forever. Only psv_rx_done() masks, and only on completion; the
		 * NS550 and lite backends keep the same invariant.
		 */
		if (rx_remaining == 0) {
			psv_rx_done(xh, event_data);
		} else if (xh->callback) {
			xh->callback(CAPI_UART_EVENT_RX_TIMEOUT, xh->callback_arg,
				     event_data);
		}
		break;

	case XUARTPSV_EVENT_RECV_ERROR:      /* 4 */
	case XUARTPSV_EVENT_PARE_FRAME_BRKE: /* 6 */
	case XUARTPSV_EVENT_RECV_ORERR:      /* 7 */
		xh->last_interrupt_reason = CAPI_UART_INTR_RX_LINE_STATUS;
		if (xh->callback)
			xh->callback(CAPI_UART_EVENT_INTERRUPT, xh->callback_arg, event_data);
		break;

	default:
		xh->last_interrupt_reason = CAPI_UART_INTR_MODEM_STATUS;
		if (xh->callback)
			xh->callback(CAPI_UART_EVENT_INTERRUPT, xh->callback_arg, event_data);
		break;
	}
}

/**
 * @brief Enable or disable TX interrupt.
 * @note PSV: XUartPsv_SetInterruptMask() with TXIM.
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_set_irq_tx(struct capi_uart_handle *handle, bool enable)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	u32 mask = XUartPsv_GetInterruptMask(inst(xh));
	if (enable)
		mask |= PSV_TX_IRQS;
	else
		mask &= ~PSV_TX_IRQS;
	XUartPsv_SetInterruptMask(inst(xh), mask);
	return 0;
}

/**
 * @brief Check if TX buffer is ready for more data.
 * @note PSV: XUartPsv_IsTransmitEmpty().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_irq_tx_ready(struct capi_uart_handle *handle,
				     bool *ready)
{
	if (handle == NULL || ready == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	*ready = XUartPsv_IsTransmitEmpty(inst(xh)) ? true : false;
	return 0;
}

/**
 * @brief Check if transmission is complete.
 * @note PSV: XUartPsv_IsTransmitEmpty().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_irq_tx_complete(struct capi_uart_handle *handle,
					bool *complete)
{
	if (handle == NULL || complete == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	*complete = XUartPsv_IsTransmitEmpty(inst(xh)) ? true : false;
	return 0;
}

/**
 * @brief Enable or disable RX interrupt.
 * @note PSV: XUartPsv_SetInterruptMask() with RXIM/RTIM.
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_set_irq_rx(struct capi_uart_handle *handle, bool enable)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	u32 mask = XUartPsv_GetInterruptMask(inst(xh));
	if (enable)
		mask |= PSV_RX_IRQS;
	else
		mask &= ~PSV_RX_IRQS;
	XUartPsv_SetInterruptMask(inst(xh), mask);
	return 0;
}

/**
 * @brief Check if RX data is ready.
 * @note PSV: XUartPsv_IsReceiveData().
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_irq_rx_ready(struct capi_uart_handle *handle,
				     bool *ready)
{
	if (handle == NULL || ready == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	UINTPTR base = inst(xh)->Config.BaseAddress;
	*ready = XUartPsv_IsReceiveData(base) ? true : false;
	return 0;
}

/**
 * @brief Enable or disable error/status interrupt.
 * @note PSV: XUartPsv_SetInterruptMask() with error flags.
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_set_irq_err(struct capi_uart_handle *handle,
				    bool enable)
{
	if (handle == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	u32 mask = XUartPsv_GetInterruptMask(inst(xh));
	if (enable)
		mask |= PSV_ERR_IRQS;
	else
		mask &= ~PSV_ERR_IRQS;
	XUartPsv_SetInterruptMask(inst(xh), mask);
	return 0;
}

/**
 * @brief Check if any UART interrupt is pending.
 * @note PSV: XUartPsv_ReadReg(MIS).
 *
 * @return 0 on success, negative errno on failure.
 */
static int capi_uart_psv_is_irq_pending(struct capi_uart_handle *handle,
				       bool *pending)
{
	if (handle == NULL || pending == NULL)
		return -EINVAL;

	struct capi_uart_xilinx_handle *xh = handle->priv;
	UINTPTR base = inst(xh)->Config.BaseAddress;
	u32 mis = XUartPsv_ReadReg(base, XUARTPSV_UARTMIS_OFFSET);
	*pending = (mis != 0) ? true : false;
	return 0;
}

#endif /* XPAR_XUARTPSV_NUM_INSTANCES */
