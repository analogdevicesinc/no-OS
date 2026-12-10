/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform SPI driver implementation (Avalon SPI master).
 *
 * Blocking, polled transfers only. Each frame: select the native CS (or
 * assert the GPIO CS), set SSO so CS stays low between bytes, shift the
 * bytes, wait for the shifter to empty, then release CS.
 */
#include <capi_spi.h>
#include <capi_gpio.h>
#include <altera_capi_spi_priv.h>
#include <capi_alloc.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <io.h>
#include <altera_avalon_spi_regs.h>

#define ALTERA_SPI_REG(r)		((r) * 4)
#define ALTERA_SPI_DEFAULT_SLAVES	16U
/* Upper bound on status polls per byte before giving up. */
#define ALTERA_SPI_POLL_LIMIT		1000000U

static uint32_t spi_rd(const struct capi_spi_altera_handle *ah, uint32_t reg)
{
	return IORD_32DIRECT(ah->base, ALTERA_SPI_REG(reg));
}

static void spi_wr(const struct capi_spi_altera_handle *ah, uint32_t reg,
		   uint32_t val)
{
	IOWR_32DIRECT(ah->base, ALTERA_SPI_REG(reg), val);
}

static int spi_wait(const struct capi_spi_altera_handle *ah, uint32_t mask)
{
	for (uint32_t i = 0; i < ALTERA_SPI_POLL_LIMIT; i++) {
		if (spi_rd(ah, ALTERA_AVALON_SPI_STATUS_REG) & mask)
			return 0;
	}

	return -ETIMEDOUT;
}

static uint16_t spi_native_cs(const struct capi_spi_device *device)
{
	return device->native_cs ? device->native_cs : 0x1U;
}

static int spi_validate_device(const struct capi_spi_altera_handle *ah,
			       const struct capi_spi_device *device)
{
	uint8_t slaves = ah->hw.num_slaves ? ah->hw.num_slaves :
			 ALTERA_SPI_DEFAULT_SLAVES;

	if ((device->mode & ~(CAPI_SPI_CPHA | CAPI_SPI_CPOL)) != 0)
		return -EINVAL;
	if ((uint8_t)device->mode != ah->hw.mode)
		return -ENOTSUP;
	if (device->lsb_first != ah->hw.lsb_first)
		return -ENOTSUP;
	if (device->flow_ctl_param.mode != CAPI_SPI_FLOW_CTL_DISABLE)
		return -ENOTSUP;
	if (device->non_continuous_mode)
		return -ENOTSUP;
	/* SCLK is fixed: the device must be able to run at the core rate. */
	if (ah->hw.sclk_hz != 0 && device->max_speed_hz != 0 &&
	    device->max_speed_hz < ah->hw.sclk_hz)
		return -ENOTSUP;

	if ((device->cs_gpio == NULL) != (device->cs_gpio_num == 0))
		return -EINVAL;
	if (device->cs_gpio_num > 0)
		return device->native_cs ? -EINVAL : 0;

	if (spi_native_cs(device) >> slaves)
		return -EINVAL;

	return 0;
}

static int gpio_cs_set(const struct capi_spi_device *device, bool assert)
{
	int first_error = 0;
	int ret;

	for (uint8_t i = 0; i < device->cs_gpio_num; i++) {
		ret = capi_gpio_pin_set_value(&device->cs_gpio[i],
					      assert ? CAPI_GPIO_HIGH :
					      CAPI_GPIO_LOW);
		if (ret && !first_error)
			first_error = ret;
	}

	return first_error;
}

static int spi_cs_begin(struct capi_spi_altera_handle *ah,
			const struct capi_spi_device *device)
{
	if (device->cs_gpio_num > 0)
		return gpio_cs_set(device, true);

	if (ah->cs_manual)
		return 0;

	spi_wr(ah, ALTERA_AVALON_SPI_SLAVE_SEL_REG, spi_native_cs(device));
	spi_wr(ah, ALTERA_AVALON_SPI_CONTROL_REG,
	       ALTERA_AVALON_SPI_CONTROL_SSO_MSK);

	return 0;
}

static int spi_cs_end(struct capi_spi_altera_handle *ah,
		      const struct capi_spi_device *device)
{
	if (device->cs_gpio_num > 0)
		return gpio_cs_set(device, false);

	if (ah->cs_manual)
		return 0;

	spi_wr(ah, ALTERA_AVALON_SPI_CONTROL_REG, 0);
	spi_wr(ah, ALTERA_AVALON_SPI_SLAVE_SEL_REG, 0);

	return 0;
}

/*
 * Shift len bytes in one CS frame. Byte i sends tx[i] while i < tx_len (zero
 * otherwise) and stores the received byte in rx[i - rx_off] while
 * rx_off <= i < rx_off + rx_len.
 */
static int spi_frame(struct capi_spi_altera_handle *ah,
		     const struct capi_spi_device *device,
		     const uint8_t *tx, uint32_t tx_len,
		     uint8_t *rx, uint32_t rx_off, uint32_t rx_len,
		     uint32_t len)
{
	uint32_t in;
	int ret, cs_ret;

	/* Drop any stale byte and overrun flag. */
	(void)spi_rd(ah, ALTERA_AVALON_SPI_RXDATA_REG);
	spi_wr(ah, ALTERA_AVALON_SPI_STATUS_REG, 0);

	ret = spi_cs_begin(ah, device);
	if (ret)
		return ret;

	for (uint32_t i = 0; i < len; i++) {
		ret = spi_wait(ah, ALTERA_AVALON_SPI_STATUS_TRDY_MSK);
		if (ret)
			break;

		spi_wr(ah, ALTERA_AVALON_SPI_TXDATA_REG,
		       (tx != NULL && i < tx_len) ? tx[i] : 0);

		ret = spi_wait(ah, ALTERA_AVALON_SPI_STATUS_RRDY_MSK);
		if (ret)
			break;

		in = spi_rd(ah, ALTERA_AVALON_SPI_RXDATA_REG);
		if (rx != NULL && i >= rx_off && i - rx_off < rx_len)
			rx[i - rx_off] = (uint8_t)in;
	}

	if (!ret)
		ret = spi_wait(ah, ALTERA_AVALON_SPI_STATUS_TMT_MSK);

	cs_ret = spi_cs_end(ah, device);

	return ret ? ret : cs_ret;
}

static struct capi_spi_altera_handle *spi_priv(struct capi_spi_device *device,
		struct capi_spi_transfer *transfer, int *err)
{
	struct capi_spi_altera_handle *ah;

	*err = -EINVAL;
	if (device == NULL || device->controller == NULL || transfer == NULL)
		return NULL;

	ah = device->controller->priv;
	if (ah == NULL || !ah->initialized)
		return NULL;

	*err = spi_validate_device(ah, device);
	if (*err)
		return NULL;

	if (transfer->xfer_delay_clk_cycles != 0 || transfer->continuous_frame) {
		*err = -ENOTSUP;
		return NULL;
	}

	return ah;
}

/**
 * @brief Initialize the controller: no CS selected, SSO released.
 *
 * @return 0 on success, -EINVAL, -ENOTSUP, -EBUSY or -ENOMEM.
 */
static int capi_spi_altera_init(struct capi_spi_controller_handle **handle,
				const struct capi_spi_config *config)
{
	struct capi_spi_altera_handle *ah;
	struct capi_spi_controller_handle *h;
	bool alloc_handle;

	if (handle == NULL || config == NULL)
		return -EINVAL;
	if (config->is_target || config->loopback ||
	    config->dma_handle != NULL || config->rx_dma_handle != NULL ||
	    config->clk_freq_hz != 0)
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
	ah->base = (uintptr_t)config->identifier;
	ah->initialized = true;
	if (config->extra != NULL)
		ah->hw = *(const struct capi_spi_altera_config *)config->extra;

	spi_wr(ah, ALTERA_AVALON_SPI_CONTROL_REG, 0);
	spi_wr(ah, ALTERA_AVALON_SPI_SLAVE_SEL_REG, 0);
	(void)spi_rd(ah, ALTERA_AVALON_SPI_RXDATA_REG);
	spi_wr(ah, ALTERA_AVALON_SPI_STATUS_REG, 0);

	h->init_allocated = alloc_handle;
	h->ops = config->ops;
	h->priv = ah;

	return 0;
}

static int capi_spi_altera_deinit(struct capi_spi_controller_handle *handle)
{
	struct capi_spi_altera_handle *ah;

	if (handle == NULL || handle->priv == NULL)
		return -EINVAL;

	ah = handle->priv;
	if (ah->initialized) {
		spi_wr(ah, ALTERA_AVALON_SPI_CONTROL_REG, 0);
		spi_wr(ah, ALTERA_AVALON_SPI_SLAVE_SEL_REG, 0);
	}
	ah->base = 0;
	ah->initialized = false;
	ah->cs_manual = false;

	if (handle->init_allocated) {
		capi_free(ah);
		capi_free(handle);
	} else {
		handle->ops = NULL;
	}

	return 0;
}

/**
 * @brief Full-duplex transfer of max(tx_size, rx_size) bytes in one frame.
 */
static int capi_spi_altera_transceive(struct capi_spi_device *device,
				      struct capi_spi_transfer *transfer)
{
	struct capi_spi_altera_handle *ah;
	uint32_t len;
	int ret;

	ah = spi_priv(device, transfer, &ret);
	if (ah == NULL)
		return ret;

	len = transfer->tx_size > transfer->rx_size ? transfer->tx_size :
	      transfer->rx_size;
	if (len == 0)
		return -EINVAL;

	return spi_frame(ah, device, transfer->tx_buf, transfer->tx_size,
			 transfer->rx_buf, 0, transfer->rx_size, len);
}

/**
 * @brief Send tx_size bytes, then clock rx_size bytes in, in one frame.
 */
static int capi_spi_altera_read_command(struct capi_spi_device *device,
					struct capi_spi_transfer *transfer)
{
	struct capi_spi_altera_handle *ah;
	uint32_t len;
	int ret;

	ah = spi_priv(device, transfer, &ret);
	if (ah == NULL)
		return ret;

	len = (uint32_t)transfer->tx_size + transfer->rx_size;
	if (len == 0)
		return 0;

	return spi_frame(ah, device, transfer->tx_buf, transfer->tx_size,
			 transfer->rx_buf, transfer->tx_size, transfer->rx_size,
			 len);
}

/**
 * @brief Manual CS control. AUTO releases a manually held native CS.
 */
static int capi_spi_altera_set_cs(struct capi_spi_device *device,
				  enum capi_spi_cs_control cs)
{
	struct capi_spi_altera_handle *ah;
	int ret;

	if (device == NULL || device->controller == NULL ||
	    device->controller->priv == NULL)
		return -EINVAL;

	ah = device->controller->priv;
	if (!ah->initialized)
		return -EINVAL;

	ret = spi_validate_device(ah, device);
	if (ret)
		return ret;

	if (device->cs_gpio_num > 0) {
		switch (cs) {
		case CAPI_SPI_CS_AUTO:
			return 0;
		case CAPI_SPI_CS_MANUAL_ASSERT:
			return gpio_cs_set(device, true);
		case CAPI_SPI_CS_MANUAL_DEASSERT:
			return gpio_cs_set(device, false);
		default:
			return -EINVAL;
		}
	}

	switch (cs) {
	case CAPI_SPI_CS_MANUAL_ASSERT:
		ah->cs_manual = false;
		ret = spi_cs_begin(ah, device);
		ah->cs_manual = true;
		return ret;
	case CAPI_SPI_CS_AUTO:
	case CAPI_SPI_CS_MANUAL_DEASSERT:
		if (!ah->cs_manual)
			return 0;
		ah->cs_manual = false;
		return spi_cs_end(ah, device);
	default:
		return -EINVAL;
	}
}

static int capi_spi_altera_async(struct capi_spi_device *device,
				 struct capi_spi_transfer *transfer)
{
	(void)device;
	(void)transfer;

	return -ENOTSUP;
}

static int capi_spi_altera_abort_async(struct capi_spi_device *device)
{
	(void)device;

	return -ENOTSUP;
}

static int capi_spi_altera_register_callback(struct capi_spi_controller_handle
		*handle, capi_spi_callback_t const callback, void *callback_arg)
{
	(void)handle;
	(void)callback;
	(void)callback_arg;

	return -ENOTSUP;
}

static int capi_spi_altera_target(struct capi_spi_controller_handle *handle)
{
	(void)handle;

	return -ENOTSUP;
}

static void capi_spi_altera_isr(void *handle)
{
	(void)handle;
}

const struct capi_spi_ops capi_spi_altera_ops = {
	.init = capi_spi_altera_init,
	.deinit = capi_spi_altera_deinit,
	.transceive = capi_spi_altera_transceive,
	.transceive_async = capi_spi_altera_async,
	.read_command = capi_spi_altera_read_command,
	.read_command_async = capi_spi_altera_async,
	.abort_async = capi_spi_altera_abort_async,
	.register_callback = capi_spi_altera_register_callback,
	.set_cs = capi_spi_altera_set_cs,
	.register_target = capi_spi_altera_target,
	.unregister_target = capi_spi_altera_target,
	.isr = capi_spi_altera_isr,
};
