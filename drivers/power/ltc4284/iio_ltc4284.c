/***************************************************************************//**
 *   @file   iio_ltc4284.c
 *   @brief  Implementation of LTC4284 IIO Driver
 *   @author Carlos Jones Jr <carlosjr.jones@analog.com>
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <stdlib.h>
#include <errno.h>
#include <inttypes.h>
#include "iio_ltc4284.h"
#include "no_os_alloc.h"
#include "no_os_units.h"

/**
 * @brief Read raw value from LTC4284 IIO channel
 * @param dev - IIO device descriptor
 * @param buf - Output buffer
 * @param len - Buffer length
 * @param channel - IIO channel info
 * @param priv - Private data
 * @return Number of bytes written, or negative error code
 */
static int ltc4284_iio_read_raw(void *dev, char *buf, uint32_t len,
				const struct iio_ch_info *channel,
				intptr_t priv)
{
	struct ltc4284_iio_desc *iio_ltc4284 = dev;
	struct ltc4284_dev *ltc4284 = iio_ltc4284->ltc4284_dev;
	int32_t vals[1];
	uint32_t value32;
	uint64_t value64;
	int ret;

	switch (channel->address) {
	case LTC4284_IIO_VIN_CHAN:
		ret = ltc4284_read_vin(ltc4284, &value32);
		vals[0] = (int32_t)value32;
		break;
	case LTC4284_IIO_IIN_CHAN:
		ret = ltc4284_read_iin(ltc4284, &value32);
		vals[0] = (int32_t)value32;
		break;
	case LTC4284_IIO_VOUT_CHAN:
		ret = ltc4284_read_vout(ltc4284, &value32);
		vals[0] = (int32_t)value32;
		break;
	case LTC4284_IIO_POWER_CHAN:
		ret = ltc4284_read_power(ltc4284, &value32);
		vals[0] = (int32_t)value32;
		break;
	case LTC4284_IIO_ENERGY_CHAN:
		ret = ltc4284_read_energy(ltc4284, &value64);
		if (ret)
			return ret;

		return snprintf(buf, len, "%"PRIu64, value64);
	default:
		return -EINVAL;
	}

	if (ret)
		return ret;

	return iio_format_value(buf, len, IIO_VAL_INT, 1, vals);
}

/**
 * @brief Get the ADC conversion time for the current ADC mode
 * @param dev - LTC4284 device descriptor
 * @param t_us - Conversion time in microseconds
 * @return 0 in case of success, negative error code otherwise
 */
static int ltc4284_iio_get_tconv_us(struct ltc4284_dev *dev, uint32_t *t_us)
{
	uint8_t reg;
	uint8_t mode;
	int ret;

	ret = ltc4284_read_byte(dev, LTC4284_REG_PGIO_CONFIG_2, &reg);
	if (ret)
		return ret;

	mode = no_os_field_get(LTC4284_PGIO_CONFIG_2_ADC, reg);

	/* ADC = xx1: 16-bit mode */
	if (mode & LTC4284_ADC_MODE_16BIT) {
		*t_us = LTC4284_TCONV_16BIT_US;
		return 0;
	}

	switch (mode) {
	case LTC4284_ADC_MODE_8BIT:
		*t_us = LTC4284_TCONV_8BIT_US;
		break;
	case LTC4284_ADC_MODE_10BIT:
		*t_us = LTC4284_TCONV_10BIT_US;
		break;
	case LTC4284_ADC_MODE_12BIT:
		*t_us = LTC4284_TCONV_12BIT_US;
		break;
	case LTC4284_ADC_MODE_14BIT:
		*t_us = LTC4284_TCONV_14BIT_US;
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

/**
 * @brief Read scale value for the LTC4284 energy channel
 * @param dev - IIO device descriptor
 * @param buf - Output buffer
 * @param len - Buffer length
 * @param channel - IIO channel info
 * @param priv - Private data
 * @return Number of bytes written, or negative error code
 */
static int ltc4284_iio_read_energy_scale(void *dev, char *buf, uint32_t len,
		const struct iio_ch_info *channel,
		intptr_t priv)
{
	struct ltc4284_iio_desc *iio_ltc4284 = dev;
	struct ltc4284_dev *ltc4284 = iio_ltc4284->ltc4284_dev;
	uint64_t lsb_nj;
	uint32_t t_us;
	uint32_t rem;
	int32_t vals[2];
	int ret;

	ret = ltc4284_iio_get_tconv_us(ltc4284, &t_us);
	if (ret)
		return ret;

	/* Datasheet p.51: E = CODE * 32.768 mV * 2.048 V * tCONV /
	 * (2^24 * RSENSE). With tCONV in us and RSENSE in uohm this is
	 * 4 * tCONV / RSENSE nJ per LSB at the RTNS pin; multiply by
	 * vpwr_divider for bus energy, as for power.
	 */
	lsb_nj = no_os_div_u64((uint64_t)LTC4284_ENERGY_LSB_NJ_FACTOR * t_us *
			       ltc4284->vpwr_divider, ltc4284->rsense_uohm);

	/* Scale in joules: integer part + nano part */
	vals[0] = (int32_t)no_os_div_u64_rem(lsb_nj, NANO, &rem);
	vals[1] = (int32_t)rem;

	return iio_format_value(buf, len, IIO_VAL_INT_PLUS_NANO, 2, vals);
}

/**
 * @brief Read scale value from LTC4284 IIO channel
 * @param dev - IIO device descriptor
 * @param buf - Output buffer
 * @param len - Buffer length
 * @param channel - IIO channel info
 * @param priv - Private data
 * @return Number of bytes written, or negative error code
 */
static int ltc4284_iio_read_scale(void *dev, char *buf, uint32_t len,
				  const struct iio_ch_info *channel,
				  intptr_t priv)
{
	int32_t vals[2];

	/* Scale factor: raw value in mV/mA/mW to base units (V/A/W)
	 * Scale = 1/1000 for all channels
	 */
	vals[0] = 1;
	vals[1] = (int32_t)MILLI;

	return iio_format_value(buf, len, IIO_VAL_FRACTIONAL, 2, vals);
}

/**
 * @brief IIO channel attributes for voltage (input)
 */
static struct iio_attribute ltc4284_voltage_input_attrs[] = {
	{
		.name = "raw",
		.show = ltc4284_iio_read_raw,
	},
	{
		.name = "scale",
		.show = ltc4284_iio_read_scale,
	},
	END_ATTRIBUTES_ARRAY
};

/**
 * @brief IIO channel attributes for current (input)
 */
static struct iio_attribute ltc4284_current_input_attrs[] = {
	{
		.name = "raw",
		.show = ltc4284_iio_read_raw,
	},
	{
		.name = "scale",
		.show = ltc4284_iio_read_scale,
	},
	END_ATTRIBUTES_ARRAY
};

/**
 * @brief IIO channel attributes for power
 */
static struct iio_attribute ltc4284_power_attrs[] = {
	{
		.name = "raw",
		.show = ltc4284_iio_read_raw,
	},
	{
		.name = "scale",
		.show = ltc4284_iio_read_scale,
	},
	END_ATTRIBUTES_ARRAY
};

/**
 * @brief IIO channel attributes for energy
 */
static struct iio_attribute ltc4284_energy_attrs[] = {
	{
		.name = "raw",
		.show = ltc4284_iio_read_raw,
	},
	{
		.name = "scale",
		.show = ltc4284_iio_read_energy_scale,
	},
	END_ATTRIBUTES_ARRAY
};

/**
 * @brief LTC4284 IIO channels definition
 */
static struct iio_channel ltc4284_channels[] = {
	{
		.name = "vin",
		.ch_type = IIO_VOLTAGE,
		.indexed = 1,
		.channel = 0,
		.address = LTC4284_IIO_VIN_CHAN,
		.attributes = ltc4284_voltage_input_attrs,
		.ch_out = false
	},
	{
		.name = "iin",
		.ch_type = IIO_CURRENT,
		.indexed = 1,
		.channel = 0,
		.address = LTC4284_IIO_IIN_CHAN,
		.attributes = ltc4284_current_input_attrs,
		.ch_out = false
	},
	{
		.name = "vout",
		.ch_type = IIO_VOLTAGE,
		.indexed = 1,
		.channel = 1,
		.address = LTC4284_IIO_VOUT_CHAN,
		.attributes = ltc4284_voltage_input_attrs,
		.ch_out = false
	},
	{
		.name = "power",
		.ch_type = IIO_POWER,
		.indexed = 1,
		.channel = 0,
		.address = LTC4284_IIO_POWER_CHAN,
		.attributes = ltc4284_power_attrs,
		.ch_out = false
	},
	{
		/* 48-bit ENERGY accumulator code; the scale attribute
		 * converts it to joules. no-OS IIO has no energy channel
		 * type, so IIO_COUNT is used.
		 */
		.name = "energy",
		.ch_type = IIO_COUNT,
		.indexed = 1,
		.channel = 0,
		.address = LTC4284_IIO_ENERGY_CHAN,
		.attributes = ltc4284_energy_attrs,
		.ch_out = false
	}
};

/**
 * @brief LTC4284 IIO device structure
 */
static struct iio_device ltc4284_iio_dev = {
	.num_ch = NO_OS_ARRAY_SIZE(ltc4284_channels),
	.channels = ltc4284_channels,
};

/**
 * @brief Initialize LTC4284 IIO interface
 * @param iio_desc - Pointer to IIO descriptor pointer
 * @param init_param - Initialization parameters
 * @return 0 in case of success, negative error code otherwise
 */
int ltc4284_iio_init(struct ltc4284_iio_desc **iio_desc,
		     const struct ltc4284_iio_init_param *init_param)
{
	struct ltc4284_iio_desc *desc;
	int ret;

	if (!iio_desc || !init_param || !init_param->ltc4284_init)
		return -EINVAL;

	desc = (struct ltc4284_iio_desc *)no_os_calloc(1, sizeof(*desc));
	if (!desc)
		return -ENOMEM;

	ret = ltc4284_init(&desc->ltc4284_dev, init_param->ltc4284_init);
	if (ret)
		goto error_desc;

	desc->iio_dev = &ltc4284_iio_dev;

	*iio_desc = desc;

	return 0;

error_desc:
	no_os_free(desc);
	return ret;
}

/**
 * @brief Remove LTC4284 IIO interface
 * @param desc - IIO descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int ltc4284_iio_remove(struct ltc4284_iio_desc *desc)
{
	int ret;

	if (!desc)
		return -EINVAL;

	ret = ltc4284_remove(desc->ltc4284_dev);
	if (ret)
		return ret;

	no_os_free(desc);

	return 0;
}
