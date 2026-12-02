/***************************************************************************//**
 *   @file   ad5766_capi.c
 *   @brief  Implementation of the AD5766 driver on CAPI (capi_spi, capi_gpio).
 *   @details Port of ad5766.c: same command set and init order, with the
 *            data sheet fixes noted in ad5766_capi_init().
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include <errno.h>
#include <stddef.h>
#include "ad5766_capi.h"
#include "capi_alloc.h"
#include "capi_time.h"

/**
 * @brief Clock one 24-bit frame (C[3:0] A[3:0] D[15:0]) into the DAC.
 * @param dev - The device structure.
 * @param tx - 3 bytes to send.
 * @param rx - 3 bytes received on SDO, may be NULL.
 * @return 0 in case of success, negative error code otherwise.
 */
static int ad5766_capi_frame(struct ad5766_capi_dev *dev, const uint8_t *tx,
			     uint8_t *rx)
{
	struct capi_spi_transfer xfer = {
		.tx_buf = tx,
		.rx_buf = rx,
		.tx_size = 3,
		.rx_size = rx ? 3 : 0,
	};

	return capi_spi_transceive(dev->spi, &xfer);
}

/**
 * @brief SPI command write to device.
 * @param dev - The device structure.
 * @param cmd - The command byte (C[3:0] A[3:0]).
 * @param data - The data.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_cmd_write(struct ad5766_capi_dev *dev, uint8_t cmd,
			  uint16_t data)
{
	uint8_t buf[3];

	if (!dev || !dev->spi)
		return -EINVAL;

	buf[0] = cmd;
	buf[1] = (uint8_t)(data >> 8);
	buf[2] = (uint8_t)(data & 0xFFU);

	return ad5766_capi_frame(dev, buf, NULL);
}

/**
 * @brief Read back the readback data register of one DAC (Table 32).
 * @note Readback is limited to 10 MHz SCLK, so the device rate is lowered for
 *       the two frames and restored after. The NOP frame clocks the data out.
 * @param dev - The device structure.
 * @param dac - The DAC channel.
 * @param data - 24-bit readback word: 0x8 | DAC address | config bits.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_readback_reg(struct ad5766_capi_dev *dev,
			     enum ad5766_capi_dac dac, uint32_t *data)
{
	const uint8_t select[3] = { AD5766_CAPI_CMD_READBACK_REG(dac), 0, 0 };
	const uint8_t nop[3] = { AD5766_CAPI_CMD_NOP_MUX_OUT, 0, 0 };
	uint8_t rx[3] = { 0 };
	uint32_t speed;
	int ret;

	if (!dev || !dev->spi || !data)
		return -EINVAL;
	if (dev->daisy_chain_en)
		return -ENOTSUP;

	speed = dev->spi->max_speed_hz;
	if (speed > AD5766_CAPI_MAX_READ_HZ)
		dev->spi->max_speed_hz = AD5766_CAPI_MAX_READ_HZ;

	ret = ad5766_capi_frame(dev, select, NULL);
	if (!ret)
		ret = ad5766_capi_frame(dev, nop, rx);

	dev->spi->max_speed_hz = speed;
	if (ret)
		return ret;

	*data = ((uint32_t)rx[0] << 16) | ((uint32_t)rx[1] << 8) | rx[2];

	return 0;
}

/**
 * @brief Software full reset (command 0x7, key 0x1234).
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_do_soft_reset(struct ad5766_capi_dev *dev)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_SW_FULL_RESET,
				     AD5766_CAPI_RESET_KEY);
}

/**
 * @brief Set software LDAC for the selected channels.
 * @param dev - The device structure.
 * @param setting - AD5766_CAPI_LDAC(x) | AD5766_CAPI_LDAC(y) | ...
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_sw_ldac(struct ad5766_capi_dev *dev, uint16_t setting)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_SW_LDAC, setting);
}

/**
 * @brief Set the clear code and the span.
 * @param dev - The device structure.
 * @param clr - The clear (power-up) code.
 * @param span - The output span.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_clr_span(struct ad5766_capi_dev *dev,
			     enum ad5766_capi_clr clr,
			     enum ad5766_capi_span span)
{
	int ret;

	ret = ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_SPAN_REG,
				    AD5766_CAPI_CFG_CLR(clr) |
				    AD5766_CAPI_SPAN(span));
	if (!ret)
		dev->span = span;

	return ret;
}

/**
 * @brief Power down the selected channels.
 * @param dev - The device structure.
 * @param setting - AD5766_CAPI_PWDN(x) | ...; 0 powers all channels up.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_pwr_dac(struct ad5766_capi_dev *dev, uint16_t setting)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_WR_PWR_DAC, setting);
}

/**
 * @brief Power down the dither block of the selected channels.
 * @param dev - The device structure.
 * @param setting - AD5766_CAPI_PWDN(x) | ...
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_pwr_dither(struct ad5766_capi_dev *dev, uint16_t setting)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_WR_PWR_DITHER,
				     setting);
}

/**
 * @brief Select the dither signal (N0 / N1) of each channel.
 * @param dev - The device structure.
 * @param setting - AD5766_CAPI_N0(x) | AD5766_CAPI_N1(y) | ...
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_dither_signal(struct ad5766_capi_dev *dev,
				  uint32_t setting)
{
	int ret;

	ret = ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_DITHER_SIG_1,
				    (uint16_t)(setting & 0xFFFFU));
	if (ret)
		return ret;

	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_DITHER_SIG_2,
				     (uint16_t)(setting >> 16));
}

/**
 * @brief Invert the dither signal of the selected channels.
 * @param dev - The device structure.
 * @param setting - AD5766_CAPI_INV_D(x) | ...
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_inv_dither(struct ad5766_capi_dev *dev, uint16_t setting)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_INV_DITHER, setting);
}

/**
 * @brief Set the dither scaling of each channel.
 * @param dev - The device structure.
 * @param setting - AD5766_CAPI_75(x) | AD5766_CAPI_50(y) | ...
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_dither_scale(struct ad5766_capi_dev *dev,
				 uint32_t setting)
{
	int ret;

	ret = ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_DITHER_SCALE_1,
				    (uint16_t)(setting & 0xFFFFU));
	if (ret)
		return ret;

	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_DITHER_SCALE_2,
				     (uint16_t)(setting >> 16));
}

/**
 * @brief Write the input register of one channel.
 * @param dev - The device structure.
 * @param dac - The DAC channel.
 * @param data - The code.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_in_reg(struct ad5766_capi_dev *dev,
			   enum ad5766_capi_dac dac, uint16_t data)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_WR_IN_REG(dac), data);
}

/**
 * @brief Write the input and DAC register of one channel (output updates).
 * @param dev - The device structure.
 * @param dac - The DAC channel.
 * @param data - The code.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_dac_reg(struct ad5766_capi_dev *dev,
			    enum ad5766_capi_dac dac, uint16_t data)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_WR_DAC_REG(dac), data);
}

/**
 * @brief Write the input and DAC registers of all channels.
 * @param dev - The device structure.
 * @param data - The code.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_set_dac_reg_all(struct ad5766_capi_dev *dev, uint16_t data)
{
	return ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_WR_DAC_REG_ALL, data);
}

/**
 * @brief Initialize the device.
 * @note Order follows ad5766_init(), with two data sheet fixes:
 *       a software full reset before the span write ("Always issue a software
 *       reset before writing to the span register"), and the channels powered
 *       up before the span write ("Ensure that all channels are powered up
 *       before writing to the span register"); the requested power-down mask
 *       is applied after the span.
 * @param device - The device structure.
 * @param init_param - The structure that contains the device initial
 *		       parameters.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_init(struct ad5766_capi_dev **device,
		     const struct ad5766_capi_init_param *init_param)
{
	struct ad5766_capi_dev *dev;
	int ret;

	if (!device || !init_param || !init_param->spi)
		return -EINVAL;

	dev = capi_calloc(1, sizeof(*dev));
	if (!dev)
		return -ENOMEM;

	dev->spi = init_param->spi;
	dev->reset = init_param->reset;
	dev->daisy_chain_en = init_param->daisy_chain_en;

	/* Hardware reset: RESET low >= 100 ns (t10), as legacy 10 ms. */
	if (dev->reset) {
		ret = capi_gpio_pin_set_direction(dev->reset, CAPI_GPIO_OUTPUT);
		if (!ret)
			ret = capi_gpio_pin_set_value(dev->reset, CAPI_GPIO_LOW);
		if (ret)
			goto error;
		capi_wait_ms(10);
		ret = capi_gpio_pin_set_value(dev->reset, CAPI_GPIO_HIGH);
		if (ret)
			goto error;
		capi_wait_ms(10);
	}

	ret = ad5766_capi_do_soft_reset(dev);
	if (ret)
		goto error;
	capi_wait_ms(1);

	ret = ad5766_capi_cmd_write(dev, AD5766_CAPI_CMD_SDO_CNTRL,
				    dev->daisy_chain_en ? AD5766_CAPI_SDO_EN : 0);
	if (ret)
		goto error;

	ret = ad5766_capi_set_pwr_dac(dev, 0);
	if (ret)
		goto error;

	ret = ad5766_capi_set_clr_span(dev, init_param->clr, init_param->span);
	if (ret)
		goto error;

	if (init_param->pwr_dac_setting) {
		ret = ad5766_capi_set_pwr_dac(dev, init_param->pwr_dac_setting);
		if (ret)
			goto error;
	}

	ret = ad5766_capi_set_pwr_dither(dev, init_param->pwr_dither_setting);
	if (ret)
		goto error;

	ret = ad5766_capi_set_dither_signal(dev,
					    init_param->dither_signal_setting);
	if (ret)
		goto error;

	ret = ad5766_capi_set_inv_dither(dev, init_param->inv_dither_setting);
	if (ret)
		goto error;

	ret = ad5766_capi_set_dither_scale(dev,
					   init_param->dither_scale_setting);
	if (ret)
		goto error;

	*device = dev;

	return 0;

error:
	capi_free(dev);

	return ret;
}

/**
 * @brief Free the resources allocated by ad5766_capi_init().
 * @note The SPI device and reset pin are the caller's.
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int ad5766_capi_remove(struct ad5766_capi_dev *dev)
{
	if (!dev)
		return -EINVAL;

	capi_free(dev);

	return 0;
}
