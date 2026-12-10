/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform UART driver implementation (JTAG UART).
 *
 * Register map:
 *   0x0 data    - write: TX byte; read: bit15 RVALID, bits[7:0] RX byte,
 *                 bits[31:16] RAVAIL
 *   0x4 control - bit10 AC (host read since last clear, write 1 to clear),
 *                 bits[31:16] WSPACE
 */
#include <capi_uart.h>
#include <altera_capi_uart.h>
#include <capi_alloc.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <io.h>
#include <altera_avalon_jtag_uart_regs.h>

#define JTAG_UART_DATA		(ALTERA_AVALON_JTAG_UART_DATA_REG * 4)
#define JTAG_UART_CONTROL	(ALTERA_AVALON_JTAG_UART_CONTROL_REG * 4)

struct capi_uart_altera_handle {
	uintptr_t base;
	bool initialized;
	bool drop_if_no_host;
	uint16_t write_depth;
	struct capi_uart_line_config line;
};

static struct capi_uart_altera_handle *uart_priv(struct capi_uart_handle *h)
{
	struct capi_uart_altera_handle *ah;

	if (h == NULL)
		return NULL;

	ah = h->priv;
	if (ah == NULL || !ah->initialized)
		return NULL;

	return ah;
}

static uint32_t uart_wspace(const struct capi_uart_altera_handle *ah)
{
	return (IORD_32DIRECT(ah->base, JTAG_UART_CONTROL) &
		ALTERA_AVALON_JTAG_UART_CONTROL_WSPACE_MSK) >>
	       ALTERA_AVALON_JTAG_UART_CONTROL_WSPACE_OFST;
}

static bool uart_host_present(const struct capi_uart_altera_handle *ah)
{
	return IORD_32DIRECT(ah->base, JTAG_UART_CONTROL) &
	       ALTERA_AVALON_JTAG_UART_CONTROL_AC_MSK;
}

static int capi_uart_altera_init(struct capi_uart_handle **handle,
				 const struct capi_uart_config *config)
{
	const struct capi_uart_altera_config *acfg;
	struct capi_uart_altera_handle *ah;
	struct capi_uart_handle *h;
	bool alloc_handle;

	if (handle == NULL || config == NULL)
		return -EINVAL;
	if (config->dma_handle != NULL)
		return -ENOTSUP;
	if (config->line_config != NULL && config->line_config->loopback)
		return -ENOTSUP;

	alloc_handle = (*handle == NULL);
	h = *handle;

	if (alloc_handle) {
		h = capi_calloc(1, sizeof(*h));
		if (h == NULL)
			return -ENOMEM;

		ah = capi_calloc(1, sizeof(*ah));
		if (ah == NULL) {
			capi_free(h);
			return -ENOMEM;
		}
		h->priv = ah;
		*handle = h;
	} else {
		ah = h->priv;
		if (ah == NULL)
			return -EINVAL;
		if (h->ops != NULL || ah->initialized)
			return -EBUSY;
	}

	memset(ah, 0, sizeof(*ah));
	ah->base = config->identifier;
	ah->initialized = true;
	acfg = config->extra;
	ah->write_depth = 64;
	if (acfg != NULL) {
		ah->drop_if_no_host = acfg->drop_if_no_host;
		if (acfg->write_depth != 0)
			ah->write_depth = acfg->write_depth;
	}
	if (config->line_config != NULL)
		ah->line = *config->line_config;

	/* Polled only: keep the core's interrupts off. */
	IOWR_32DIRECT(ah->base, JTAG_UART_CONTROL,
		      ALTERA_AVALON_JTAG_UART_CONTROL_AC_MSK);

	h->init_allocated = alloc_handle;
	h->ops = config->ops;
	h->priv = ah;

	return 0;
}

static int capi_uart_altera_deinit(struct capi_uart_handle *handle)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);

	if (ah == NULL)
		return -EINVAL;

	ah->base = 0;
	ah->initialized = false;
	if (handle->init_allocated) {
		capi_free(ah);
		capi_free(handle);
	} else {
		handle->ops = NULL;
	}

	return 0;
}

static int capi_uart_altera_get_line_config(struct capi_uart_handle *handle,
		struct capi_uart_line_config *line_config)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);

	if (ah == NULL || line_config == NULL)
		return -EINVAL;

	*line_config = ah->line;

	return 0;
}

static int capi_uart_altera_set_line_config(struct capi_uart_handle *handle,
		struct capi_uart_line_config *line_config)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);

	if (ah == NULL || line_config == NULL)
		return -EINVAL;
	if (line_config->loopback)
		return -ENOTSUP;

	ah->line = *line_config;

	return 0;
}

/**
 * @brief Blocking transmit. With drop_if_no_host, the rest of the buffer is
 * discarded if the FIFO is full and no JTAG host has read during this call.
 */
static int capi_uart_altera_transmit(struct capi_uart_handle *handle,
				     uint8_t *buf, uint32_t len)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);

	if (ah == NULL || (buf == NULL && len != 0))
		return -EINVAL;

	/* Clear AC: a host read during this call sets it again. */
	if (ah->drop_if_no_host)
		IOWR_32DIRECT(ah->base, JTAG_UART_CONTROL,
			      ALTERA_AVALON_JTAG_UART_CONTROL_AC_MSK);

	for (uint32_t i = 0; i < len; i++) {
		while (uart_wspace(ah) == 0) {
			if (ah->drop_if_no_host && !uart_host_present(ah))
				return 0;
		}
		IOWR_32DIRECT(ah->base, JTAG_UART_DATA, buf[i]);
	}

	return 0;
}

/**
 * @brief Blocking receive of len bytes.
 */
static int capi_uart_altera_receive(struct capi_uart_handle *handle,
				    uint8_t *buf, uint32_t len)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);
	uint32_t data;

	if (ah == NULL || (buf == NULL && len != 0))
		return -EINVAL;

	for (uint32_t i = 0; i < len; i++) {
		do {
			data = IORD_32DIRECT(ah->base, JTAG_UART_DATA);
		} while (!(data & ALTERA_AVALON_JTAG_UART_DATA_RVALID_MSK));

		buf[i] = data & ALTERA_AVALON_JTAG_UART_DATA_DATA_MSK;
	}

	return 0;
}

static int capi_uart_altera_flush_rx_fifo(struct capi_uart_handle *handle)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);

	if (ah == NULL)
		return -EINVAL;

	while (IORD_32DIRECT(ah->base, JTAG_UART_DATA) &
	       ALTERA_AVALON_JTAG_UART_DATA_RVALID_MSK)
		;

	return 0;
}

/**
 * @brief Bytes waiting in the write FIFO: its depth minus the free space the
 * control register reports.
 */
static int capi_uart_altera_get_tx_fifo_count(struct capi_uart_handle *handle,
		uint16_t *count)
{
	struct capi_uart_altera_handle *ah = uart_priv(handle);
	uint32_t wspace;

	if (ah == NULL || count == NULL)
		return -EINVAL;

	wspace = uart_wspace(ah);
	*count = wspace < ah->write_depth ? ah->write_depth - wspace : 0;

	return 0;
}

const struct capi_uart_ops capi_uart_altera_jtag_ops = {
	.init = capi_uart_altera_init,
	.deinit = capi_uart_altera_deinit,
	.get_line_config = capi_uart_altera_get_line_config,
	.set_line_config = capi_uart_altera_set_line_config,
	.transmit = capi_uart_altera_transmit,
	.receive = capi_uart_altera_receive,
	.flush_rx_fifo = capi_uart_altera_flush_rx_fifo,
	.get_tx_fifo_count = capi_uart_altera_get_tx_fifo_count,
};
