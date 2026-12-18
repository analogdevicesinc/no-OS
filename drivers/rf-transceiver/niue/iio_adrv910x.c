/***************************************************************************//**
 *   @file   iio_adrv910x.c
 *   @brief  Implementation of iio_adrv910x
 *   This module is a wrapper over "adrv910x", and it is used by "iio".
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <sys/types.h>
#include <inttypes.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include "no_os_error.h"
#include "iio_adrv910x.h"
#include "adrv910x.h"
#include "no_os_util.h"
#include "no_os_alloc.h"

enum {
	ADRV910X_IIO_RAW_LABEL,
	ADRV910X_IIO_RAW_HARDWAREGAIN,
	ADRV910X_IIO_RAW_SAMP_FREQ,
	ADRV910X_IIO_RAW_FREQUENCY,
};

enum {
	ADRV910X_IIO_EXT_TRACK_MIN,
	ADRV910X_IIO_EXT_TRACK_RX_HD2 = ADRV910X_IIO_EXT_TRACK_MIN,
	ADRV910X_IIO_EXT_TRACK_RX_QEC_WPOLY,
	ADRV910X_IIO_EXT_TRACK_RX_BBDC,
	ADRV910X_IIO_EXT_TRACK_RX_RFDC,
	ADRV910X_IIO_EXT_TRACK_RX_QEC_FIC,
	ADRV910X_IIO_EXT_TRACK_RX_GAIN_CTL_DETECT,
	ADRV910X_IIO_EXT_TRACK_RX_RSSI,
	ADRV910X_IIO_EXT_TRACK_MAX,
	ADRV910X_IIO_EXT_RSSI,
	ADRV910X_IIO_EXT_RF_BANDWIDTH,
};

enum {
	ADRV910X_IIO_RX_ENSM_MODE,
	ADRV910X_IIO_RX_ENSM_MODE_AVAILABLE,
	ADRV910X_IIO_RX_GAIN_CTL_MODE,
	ADRV910X_IIO_RX_GAIN_CTL_MODE_AVAILABLE,
	ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE,
	ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE_AVAILABLE,
	ADRV910X_IIO_RX_PORT_EN_MODE,
	ADRV910X_IIO_RX_PORT_EN_MODE_AVAILABLE,
};

enum {
	ADRV910X_IIO_TX_ENSM_MODE,
	ADRV910X_IIO_TX_ENSM_MODE_AVAILABLE,
	ADRV910X_IIO_TX_PORT_EN_MODE,
	ADRV910X_IIO_TX_PORT_EN_MODE_AVAILABLE,
	ADRV910X_IIO_TX_ATTEN_CTL_MODE,
	ADRV910X_IIO_TX_ATTEN_CTL_MODE_AVAILABLE,
};

static const char * const adrv910x_iio_ensm_modes[] = {
	"calibrated", "primed", "rf_enabled"
};

static const char * const adrv910x_iio_port_en_modes[] = {
	"spi", "pin"
};

static const char * const adrv910x_iio_agc_modes[] = {
	"spi", "pin", "automatic"
};

static const char * const adrv910x_iio_dgain_modes[] = {
	"automatic", "spi"
};

static const char * const adrv910x_iio_atten_modes[] = {
	"bypass", "spi", "pin"
};

static const uint32_t
adrv910x_iio_track_cal_masks[ADRV910X_IIO_EXT_TRACK_MAX] = {
	[ADRV910X_IIO_EXT_TRACK_RX_HD2] = TRACKING_CAL_RX_HD2,
	[ADRV910X_IIO_EXT_TRACK_RX_QEC_WPOLY] = TRACKING_CAL_RX_QEC_WBPOLY,
	[ADRV910X_IIO_EXT_TRACK_RX_BBDC] = TRACKING_CAL_RX_BBDC,
	[ADRV910X_IIO_EXT_TRACK_RX_RFDC] = TRACKING_CAL_RX_RFDC,
	[ADRV910X_IIO_EXT_TRACK_RX_QEC_FIC] = TRACKING_CAL_RX_QEC_FIC,
	[ADRV910X_IIO_EXT_TRACK_RX_GAIN_CTL_DETECT] =
	TRACKING_CAL_RX_GAIN_CONTROL_DETECTORS,
	[ADRV910X_IIO_EXT_TRACK_RX_RSSI] = TRACKING_CAL_RX_RSSI,
};

/**
 * @brief Translate an IIO channel to a driver port.
 * @param channel - Channel properties.
 * @param port - Where the port (ADRV910X_RX1, ADRV910X_RX2 or ADRV910X_TX) is
 *		 stored.
 * @return 0 in case of success, negative value on failure.
 */
static int adrv910x_iio_port_get(const struct iio_ch_info *channel,
				 uint32_t *port)
{
	if (channel->type != IIO_VOLTAGE && channel->type != IIO_ALTVOLTAGE)
		return -EINVAL;

	if (channel->ch_out && channel->ch_num == 0)
		*port = ADRV910X_TX;
	else if (!channel->ch_out && channel->ch_num < ADRV910X_RX_MAX)
		*port = channel->ch_num;
	else
		return -ENOENT;

	return 0;
}

/**
 * @brief Find a string in a list of enum items.
 * @param items - List of items.
 * @param n_items - Number of items.
 * @param buf - String to look for.
 * @return Index of the item, or negative value if not found.
 */
static int __adrv910x_iio_enum_find(const char * const *items,
				    uint32_t n_items, const char *buf)
{
	uint32_t i;

	for (i = 0; i < n_items; i++) {
		if (!strcmp(items[i], buf))
			return i;
	}

	return -EINVAL;
}

/**
 * @brief Write a list of enum items, separated by spaces.
 * @param buf - Where the list is stored.
 * @param len - Maximum length of the list.
 * @param items - List of items.
 * @param n_items - Number of items.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int __adrv910x_iio_enum_available(char *buf, uint32_t len,
					 const char * const *items,
					 uint32_t n_items)
{
	uint32_t i;
	int l = 0;

	for (i = 0; i < n_items && (uint32_t)l < len; i++)
		l += snprintf(buf + l, len - l, "%s%s", i ? " " : "", items[i]);

	return l;
}

#define adrv910x_iio_enum_find(items, buf)				\
	__adrv910x_iio_enum_find(items, NO_OS_ARRAY_SIZE(items), buf)

#define adrv910x_iio_enum_available(buf, len, items)			\
	__adrv910x_iio_enum_available(buf, len, items, NO_OS_ARRAY_SIZE(items))

/**
 * @brief Show the ENSM state of a port.
 * @param phy - adrv910x_rf_phy instance.
 * @param port - Driver port.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_ensm_mode_show(struct adrv910x_rf_phy *phy,
				       uint32_t port, char *buf, uint32_t len)
{
	adi_adrv910x_ChannelState_e state;
	int ret;

	ret = adrv910x_ensm_mode_get(phy, port, &state);
	if (ret)
		return ret;

	/*
	 * ADI_ADRV910X_CHANNEL_STANDBY is not part of the list, so the
	 * remaining states are shifted by one. Linux does not check for
	 * STANDBY and would return index -1; report an error instead.
	 */
	if (state == ADI_ADRV910X_CHANNEL_STANDBY ||
	    state > ADI_ADRV910X_CHANNEL_RF_ENABLED)
		return -EINVAL;

	return snprintf(buf, len, "%s", adrv910x_iio_ensm_modes[state - 1]);
}

/**
 * @brief Store the ENSM state of a port.
 * @param phy - adrv910x_rf_phy instance.
 * @param port - Driver port.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_ensm_mode_store(struct adrv910x_rf_phy *phy,
					uint32_t port, char *buf, uint32_t len)
{
	int idx, ret;

	idx = adrv910x_iio_enum_find(adrv910x_iio_ensm_modes, buf);
	if (idx < 0)
		return idx;

	ret = adrv910x_ensm_mode_set(phy, port, idx + 1);
	if (ret)
		return ret;

	return len;
}

/**
 * @brief Show the port enable mode of a port.
 * @param phy - adrv910x_rf_phy instance.
 * @param port - Driver port.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_port_en_mode_show(struct adrv910x_rf_phy *phy,
		uint32_t port, char *buf, uint32_t len)
{
	adi_adrv910x_ChannelEnableMode_e mode;
	int ret;

	ret = adrv910x_port_en_mode_get(phy, port, &mode);
	if (ret)
		return ret;

	if (mode >= NO_OS_ARRAY_SIZE(adrv910x_iio_port_en_modes))
		return -EINVAL;

	return snprintf(buf, len, "%s", adrv910x_iio_port_en_modes[mode]);
}

/**
 * @brief Store the port enable mode of a port.
 * @param phy - adrv910x_rf_phy instance.
 * @param port - Driver port.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_port_en_mode_store(struct adrv910x_rf_phy *phy,
		uint32_t port, char *buf, uint32_t len)
{
	int idx, ret;

	idx = adrv910x_iio_enum_find(adrv910x_iio_port_en_modes, buf);
	if (idx < 0)
		return idx;

	ret = adrv910x_port_en_mode_set(phy, port, idx);
	if (ret)
		return ret;

	return len;
}

/**
 * @brief Show the channel label, hardware gain, sample rate or carrier
 * frequency.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_RAW_*.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_read_raw(void *device, char *buf, uint32_t len,
				 const struct iio_ch_info *channel,
				 intptr_t priv)
{
	struct adrv910x_rf_phy *phy = device;
	uint64_t freq_hz;
	uint32_t port, rate_hz;
	int32_t gain_mdb;
	int ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_RAW_LABEL:
		return snprintf(buf, len, "%s%d%s",
				channel->ch_out ? "TX" : "RX",
				channel->ch_num + 1,
				channel->type == IIO_ALTVOLTAGE ? "_LO" : "");
	case ADRV910X_IIO_RAW_HARDWAREGAIN:
		ret = adrv910x_hardware_gain_get(phy, port, &gain_mdb);
		if (ret)
			return ret;

		return snprintf(buf, len, "%s%d.%03d dB",
				gain_mdb < 0 ? "-" : "",
				abs(gain_mdb) / 1000, abs(gain_mdb) % 1000);
	case ADRV910X_IIO_RAW_SAMP_FREQ:
		ret = adrv910x_sampling_frequency_get(phy, port, &rate_hz);
		if (ret)
			return ret;

		return snprintf(buf, len, "%"PRIu32, rate_hz);
	case ADRV910X_IIO_RAW_FREQUENCY:
		ret = adrv910x_carrier_freq_get(phy, port, &freq_hz);
		if (ret)
			return ret;

		return snprintf(buf, len, "%"PRIu64, freq_hz);
	default:
		return -EINVAL;
	}
}

/**
 * @brief Store the hardware gain or carrier frequency.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_RAW_*.
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_write_raw(void *device, char *buf, uint32_t len,
				  const struct iio_ch_info *channel,
				  intptr_t priv)
{
	struct adrv910x_rf_phy *phy = device;
	int32_t gain_mdb;
	uint32_t port;
	float gain_db;
	int ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_RAW_HARDWAREGAIN:
		gain_db = strtof(buf, NULL) * 1000;
		gain_mdb = (int32_t)(gain_db + (gain_db < 0 ? -0.5f : 0.5f));
		ret = adrv910x_hardware_gain_set(phy, port, gain_mdb);
		break;
	case ADRV910X_IIO_RAW_FREQUENCY:
		ret = adrv910x_carrier_freq_set(phy, port,
						strtoull(buf, NULL, 0));
		break;
	default:
		return -EINVAL;
	}

	if (ret)
		return ret;

	return len;
}

/**
 * @brief Show the RSSI, RF bandwidth or the state of a tracking calibration.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_EXT_*.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_phy_ext_read(void *device, char *buf, uint32_t len,
				     const struct iio_ch_info *channel,
				     intptr_t priv)
{
	struct adrv910x_rf_phy *phy = device;
	uint32_t port, val;
	bool enable;
	int ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_EXT_RSSI:
		ret = adrv910x_rssi_get(phy, port, &val);
		if (ret)
			return ret;

		return snprintf(buf, len, "%"PRIu32".%03"PRIu32" dB",
				val / 1000, val % 1000);
	case ADRV910X_IIO_EXT_RF_BANDWIDTH:
		ret = adrv910x_rf_bandwidth_get(phy, port, &val);
		if (ret)
			return ret;

		return snprintf(buf, len, "%"PRIu32, val);
	case ADRV910X_IIO_EXT_TRACK_MIN ... ADRV910X_IIO_EXT_TRACK_MAX - 1:
		ret = adrv910x_track_cal_get(phy, port,
					     adrv910x_iio_track_cal_masks[priv],
					     &enable);
		if (ret)
			return ret;

		return snprintf(buf, len, "%u", enable);
	default:
		return -EINVAL;
	}
}

/**
 * @brief Store the state of a tracking calibration.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_EXT_*.
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_phy_ext_write(void *device, char *buf, uint32_t len,
				      const struct iio_ch_info *channel,
				      intptr_t priv)
{
	struct adrv910x_rf_phy *phy = device;
	uint32_t port;
	int ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_EXT_TRACK_MIN ... ADRV910X_IIO_EXT_TRACK_MAX - 1:
		ret = adrv910x_track_cal_set(phy, port,
					     adrv910x_iio_track_cal_masks[priv],
					     strtol(buf, NULL, 0) != 0);
		break;
	default:
		return -EINVAL;
	}

	if (ret)
		return ret;

	return len;
}

/**
 * @brief Show an RX mode attribute (ENSM, gain control, digital gain control,
 * port enable) or the list of its available values.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_RX_*.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_rx_ext_read(void *device, char *buf, uint32_t len,
				    const struct iio_ch_info *channel,
				    intptr_t priv)
{
	adi_adrv910x_RxInterfaceGainCtrlMode_e digital_mode;
	adi_adrv910x_RxGainControlMode_e agc_mode;
	struct adrv910x_rf_phy *phy = device;
	uint32_t port;
	int ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_RX_ENSM_MODE:
		return adrv910x_iio_ensm_mode_show(phy, port, buf, len);
	case ADRV910X_IIO_RX_ENSM_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_ensm_modes);
	case ADRV910X_IIO_RX_GAIN_CTL_MODE:
		ret = adrv910x_gain_control_mode_get(phy, port, &agc_mode);
		if (ret)
			return ret;

		if (agc_mode >= NO_OS_ARRAY_SIZE(adrv910x_iio_agc_modes))
			return -EINVAL;

		return snprintf(buf, len, "%s",
				adrv910x_iio_agc_modes[agc_mode]);
	case ADRV910X_IIO_RX_GAIN_CTL_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_agc_modes);
	case ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE:
		ret = adrv910x_digital_gain_control_mode_get(phy, port,
				&digital_mode);
		if (ret)
			return ret;

		if (digital_mode >= NO_OS_ARRAY_SIZE(adrv910x_iio_dgain_modes))
			return -EINVAL;

		return snprintf(buf, len, "%s",
				adrv910x_iio_dgain_modes[digital_mode]);
	case ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_dgain_modes);
	case ADRV910X_IIO_RX_PORT_EN_MODE:
		return adrv910x_iio_port_en_mode_show(phy, port, buf, len);
	case ADRV910X_IIO_RX_PORT_EN_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_port_en_modes);
	default:
		return -EINVAL;
	}
}

/**
 * @brief Store an RX mode attribute (ENSM, gain control, digital gain control,
 * port enable).
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_RX_*.
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_rx_ext_write(void *device, char *buf, uint32_t len,
				     const struct iio_ch_info *channel,
				     intptr_t priv)
{
	struct adrv910x_rf_phy *phy = device;
	uint32_t port;
	int idx, ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_RX_ENSM_MODE:
		return adrv910x_iio_ensm_mode_store(phy, port, buf, len);
	case ADRV910X_IIO_RX_GAIN_CTL_MODE:
		idx = adrv910x_iio_enum_find(adrv910x_iio_agc_modes, buf);
		if (idx < 0)
			return idx;

		ret = adrv910x_gain_control_mode_set(phy, port, idx);
		break;
	case ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE:
		idx = adrv910x_iio_enum_find(adrv910x_iio_dgain_modes, buf);
		if (idx < 0)
			return idx;

		ret = adrv910x_digital_gain_control_mode_set(phy, port, idx);
		break;
	case ADRV910X_IIO_RX_PORT_EN_MODE:
		return adrv910x_iio_port_en_mode_store(phy, port, buf, len);
	default:
		return -EINVAL;
	}

	if (ret)
		return ret;

	return len;
}

/**
 * @brief Show a TX mode attribute (ENSM, port enable, attenuation control) or
 * the list of its available values.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_TX_*.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_tx_ext_read(void *device, char *buf, uint32_t len,
				    const struct iio_ch_info *channel,
				    intptr_t priv)
{
	adi_adrv910x_TxAttenuationControlMode_e atten_mode;
	struct adrv910x_rf_phy *phy = device;
	uint32_t port;
	int ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_TX_ENSM_MODE:
		return adrv910x_iio_ensm_mode_show(phy, port, buf, len);
	case ADRV910X_IIO_TX_ENSM_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_ensm_modes);
	case ADRV910X_IIO_TX_PORT_EN_MODE:
		return adrv910x_iio_port_en_mode_show(phy, port, buf, len);
	case ADRV910X_IIO_TX_PORT_EN_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_port_en_modes);
	case ADRV910X_IIO_TX_ATTEN_CTL_MODE:
		ret = adrv910x_atten_control_mode_get(phy, port, &atten_mode);
		if (ret)
			return ret;

		switch (atten_mode) {
		case ADI_ADRV910X_TX_ATTENUATION_CONTROL_MODE_BYPASS:
		case ADI_ADRV910X_TX_ATTENUATION_CONTROL_MODE_SPI:
			return snprintf(buf, len, "%s",
					adrv910x_iio_atten_modes[atten_mode]);
		case ADI_ADRV910X_TX_ATTENUATION_CONTROL_MODE_PIN:
			return snprintf(buf, len, "%s",
					adrv910x_iio_atten_modes[2]);
		default:
			return -EINVAL;
		}
	case ADRV910X_IIO_TX_ATTEN_CTL_MODE_AVAILABLE:
		return adrv910x_iio_enum_available(buf, len,
						   adrv910x_iio_atten_modes);
	default:
		return -EINVAL;
	}
}

/**
 * @brief Store a TX mode attribute (ENSM, port enable, attenuation control).
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @param channel - Channel properties.
 * @param priv - Attribute selector, one of ADRV910X_IIO_TX_*.
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_tx_ext_write(void *device, char *buf, uint32_t len,
				     const struct iio_ch_info *channel,
				     intptr_t priv)
{
	adi_adrv910x_TxAttenuationControlMode_e atten_mode;
	struct adrv910x_rf_phy *phy = device;
	uint32_t port;
	int idx, ret;

	ret = adrv910x_iio_port_get(channel, &port);
	if (ret)
		return ret;

	switch (priv) {
	case ADRV910X_IIO_TX_ENSM_MODE:
		return adrv910x_iio_ensm_mode_store(phy, port, buf, len);
	case ADRV910X_IIO_TX_PORT_EN_MODE:
		return adrv910x_iio_port_en_mode_store(phy, port, buf, len);
	case ADRV910X_IIO_TX_ATTEN_CTL_MODE:
		idx = adrv910x_iio_enum_find(adrv910x_iio_atten_modes, buf);
		if (idx < 0)
			return idx;

		if (idx == 2)
			atten_mode =
				ADI_ADRV910X_TX_ATTENUATION_CONTROL_MODE_PIN;
		else
			atten_mode = idx;

		ret = adrv910x_atten_control_mode_set(phy, port, atten_mode);
		break;
	default:
		return -EINVAL;
	}

	if (ret)
		return ret;

	return len;
}

static struct iio_attribute adrv910x_iio_rx1_attributes[] = {
	{
		.name = "label",
		.priv = ADRV910X_IIO_RAW_LABEL,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "hardwaregain",
		.priv = ADRV910X_IIO_RAW_HARDWAREGAIN,
		.show = adrv910x_iio_read_raw,
		.store = adrv910x_iio_write_raw,
	},
	{
		.name = "sampling_frequency",
		.priv = ADRV910X_IIO_RAW_SAMP_FREQ,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "ensm_mode",
		.priv = ADRV910X_IIO_RX_ENSM_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "ensm_mode_available",
		.priv = ADRV910X_IIO_RX_ENSM_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "gain_control_mode",
		.priv = ADRV910X_IIO_RX_GAIN_CTL_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "gain_control_mode_available",
		.priv = ADRV910X_IIO_RX_GAIN_CTL_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "digital_gain_control_mode",
		.priv = ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "digital_gain_control_mode_available",
		.priv = ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "port_en_mode",
		.priv = ADRV910X_IIO_RX_PORT_EN_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "port_en_mode_available",
		.priv = ADRV910X_IIO_RX_PORT_EN_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "rssi",
		.priv = ADRV910X_IIO_EXT_RSSI,
		.show = adrv910x_iio_phy_ext_read,
	},
	{
		.name = "bandwidth",
		.priv = ADRV910X_IIO_EXT_RF_BANDWIDTH,
		.show = adrv910x_iio_phy_ext_read,
	},
	{
		.name = "track_quadrature_err_wpoly_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_QEC_WPOLY,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_rf_dc_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_RFDC,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_quadrature_err_fic_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_QEC_FIC,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_gain_ctl_detect_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_GAIN_CTL_DETECT,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_rssi_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_RSSI,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	END_ATTRIBUTES_ARRAY,
};

static struct iio_attribute adrv910x_iio_rx2_attributes[] = {
	{
		.name = "label",
		.priv = ADRV910X_IIO_RAW_LABEL,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "hardwaregain",
		.priv = ADRV910X_IIO_RAW_HARDWAREGAIN,
		.show = adrv910x_iio_read_raw,
		.store = adrv910x_iio_write_raw,
	},
	{
		.name = "sampling_frequency",
		.priv = ADRV910X_IIO_RAW_SAMP_FREQ,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "ensm_mode",
		.priv = ADRV910X_IIO_RX_ENSM_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "ensm_mode_available",
		.priv = ADRV910X_IIO_RX_ENSM_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "gain_control_mode",
		.priv = ADRV910X_IIO_RX_GAIN_CTL_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "gain_control_mode_available",
		.priv = ADRV910X_IIO_RX_GAIN_CTL_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "digital_gain_control_mode",
		.priv = ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "digital_gain_control_mode_available",
		.priv = ADRV910X_IIO_RX_DIGITAL_GAIN_CTL_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "port_en_mode",
		.priv = ADRV910X_IIO_RX_PORT_EN_MODE,
		.show = adrv910x_iio_rx_ext_read,
		.store = adrv910x_iio_rx_ext_write,
	},
	{
		.name = "port_en_mode_available",
		.priv = ADRV910X_IIO_RX_PORT_EN_MODE_AVAILABLE,
		.show = adrv910x_iio_rx_ext_read,
	},
	{
		.name = "rssi",
		.priv = ADRV910X_IIO_EXT_RSSI,
		.show = adrv910x_iio_phy_ext_read,
	},
	{
		.name = "bandwidth",
		.priv = ADRV910X_IIO_EXT_RF_BANDWIDTH,
		.show = adrv910x_iio_phy_ext_read,
	},
	{
		.name = "track_harmonic_distortion_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_HD2,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_rf_dc_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_RFDC,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_baseband_dc_reject_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_BBDC,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_quadrature_err_fic_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_QEC_FIC,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_gain_ctl_detect_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_GAIN_CTL_DETECT,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	{
		.name = "track_rssi_en",
		.priv = ADRV910X_IIO_EXT_TRACK_RX_RSSI,
		.show = adrv910x_iio_phy_ext_read,
		.store = adrv910x_iio_phy_ext_write,
	},
	END_ATTRIBUTES_ARRAY,
};

static struct iio_attribute adrv910x_iio_tx_attributes[] = {
	{
		.name = "label",
		.priv = ADRV910X_IIO_RAW_LABEL,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "hardwaregain",
		.priv = ADRV910X_IIO_RAW_HARDWAREGAIN,
		.show = adrv910x_iio_read_raw,
		.store = adrv910x_iio_write_raw,
	},
	{
		.name = "sampling_frequency",
		.priv = ADRV910X_IIO_RAW_SAMP_FREQ,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "ensm_mode",
		.priv = ADRV910X_IIO_TX_ENSM_MODE,
		.show = adrv910x_iio_tx_ext_read,
		.store = adrv910x_iio_tx_ext_write,
	},
	{
		.name = "ensm_mode_available",
		.priv = ADRV910X_IIO_TX_ENSM_MODE_AVAILABLE,
		.show = adrv910x_iio_tx_ext_read,
	},
	{
		.name = "port_en_mode",
		.priv = ADRV910X_IIO_TX_PORT_EN_MODE,
		.show = adrv910x_iio_tx_ext_read,
		.store = adrv910x_iio_tx_ext_write,
	},
	{
		.name = "port_en_mode_available",
		.priv = ADRV910X_IIO_TX_PORT_EN_MODE_AVAILABLE,
		.show = adrv910x_iio_tx_ext_read,
	},
	{
		.name = "atten_control_mode",
		.priv = ADRV910X_IIO_TX_ATTEN_CTL_MODE,
		.show = adrv910x_iio_tx_ext_read,
		.store = adrv910x_iio_tx_ext_write,
	},
	{
		.name = "atten_control_mode_available",
		.priv = ADRV910X_IIO_TX_ATTEN_CTL_MODE_AVAILABLE,
		.show = adrv910x_iio_tx_ext_read,
	},
	{
		.name = "bandwidth_hz",
		.priv = ADRV910X_IIO_EXT_RF_BANDWIDTH,
		.show = adrv910x_iio_phy_ext_read,
	},
	END_ATTRIBUTES_ARRAY,
};

static struct iio_attribute adrv910x_iio_lo_attributes[] = {
	{
		.name = "label",
		.priv = ADRV910X_IIO_RAW_LABEL,
		.show = adrv910x_iio_read_raw,
	},
	{
		.name = "frequency",
		.priv = ADRV910X_IIO_RAW_FREQUENCY,
		.show = adrv910x_iio_read_raw,
		.store = adrv910x_iio_write_raw,
	},
	END_ATTRIBUTES_ARRAY,
};

#define ADRV910X_IIO_VOLTAGE_IN(_idx, _attrs) {\
	.name = "voltage" # _idx,\
	.attributes = _attrs,\
	.ch_out = false,\
	.scan_type = NULL,\
	.indexed = true,\
	.channel = _idx,\
	.ch_type = IIO_VOLTAGE,\
}

#define ADRV910X_IIO_VOLTAGE_OUT(_idx) {\
	.name = "voltage" # _idx,\
	.attributes = adrv910x_iio_tx_attributes,\
	.ch_out = true,\
	.scan_type = NULL,\
	.indexed = true,\
	.channel = _idx,\
	.ch_type = IIO_VOLTAGE,\
}

#define ADRV910X_IIO_ALTVOLTAGE(_idx, _out) {\
	.name = "altvoltage" # _idx,\
	.attributes = adrv910x_iio_lo_attributes,\
	.ch_out = _out,\
	.scan_type = NULL,\
	.indexed = true,\
	.channel = _idx,\
	.ch_type = IIO_ALTVOLTAGE,\
}

static struct iio_channel iio_adrv910x_channels[] = {
	ADRV910X_IIO_VOLTAGE_IN(0, adrv910x_iio_rx1_attributes),
	ADRV910X_IIO_ALTVOLTAGE(0, false),
	ADRV910X_IIO_VOLTAGE_IN(1, adrv910x_iio_rx2_attributes),
	ADRV910X_IIO_ALTVOLTAGE(1, false),
	ADRV910X_IIO_VOLTAGE_OUT(0),
	ADRV910X_IIO_ALTVOLTAGE(0, true),
};

enum {
	ADRV910X_IIO_DBG_INITIALIZE,
	ADRV910X_IIO_DBG_API_VERSION,
	ADRV910X_IIO_DBG_STREAM_VERSION,
	ADRV910X_IIO_DBG_SSI_DELAYS,
	ADRV910X_IIO_DBG_RERUN_CALS,
	ADRV910X_IIO_DBG_TX_SSI_TEST_MODE_STATUS,
	ADRV910X_IIO_DBG_AGC_CONFIG,
	ADRV910X_IIO_DBG_CARRIER_HZ,
	ADRV910X_IIO_DBG_SSI_TEST_MODE,
	ADRV910X_IIO_DBG_SSI_LOOPBACK,
	ADRV910X_IIO_DBG_SSI_CLK_DELAY,
	ADRV910X_IIO_DBG_SSI_REFCLK_DELAY,
	ADRV910X_IIO_DBG_SSI_STROBE_DELAY,
	ADRV910X_IIO_DBG_SSI_I_DATA_DELAY,
	ADRV910X_IIO_DBG_SSI_Q_DATA_DELAY,
};

#define ADRV910X_IIO_DBG(item, port)	(((item) << 8) | (port))
#define ADRV910X_IIO_DBG_ITEM(priv)	((uint32_t)(priv) >> 8)
#define ADRV910X_IIO_DBG_PORT(priv)	((uint32_t)(priv) & 0xff)

/* Same order as adi_adrv910x_SsiTestModeData_e */
static const char * const adrv910x_iio_ssi_test_modes[] = {
	"normal", "fixed_pattern", "ramp_nibble", "ramp_16bit", "prbs15",
	"prbs7"
};

struct adrv910x_iio_agc_field {
	const char *name;
	size_t offset;
	size_t size;
};

#define ADRV910X_IIO_AGC(m) {						\
	#m, offsetof(adi_adrv910x_GainControlCfg_t, m),			\
	sizeof(((adi_adrv910x_GainControlCfg_t *)0)->m)			\
}

/* AGC fields printed by rxN_agc_config, in the order of the Linux driver */
static const struct adrv910x_iio_agc_field adrv910x_iio_agc_fields[] = {
	ADRV910X_IIO_AGC(peakWaitTime),
	ADRV910X_IIO_AGC(maxGainIndex),
	ADRV910X_IIO_AGC(minGainIndex),
	ADRV910X_IIO_AGC(gainUpdateCounter),
	ADRV910X_IIO_AGC(attackDelay_us),
	ADRV910X_IIO_AGC(slowLoopSettlingDelay),
	ADRV910X_IIO_AGC(lowThreshPreventGainInc),
	ADRV910X_IIO_AGC(changeGainIfThreshHigh),
	ADRV910X_IIO_AGC(agcMode),
	ADRV910X_IIO_AGC(resetOnRxon),
	ADRV910X_IIO_AGC(resetOnRxonGainIndex),
	ADRV910X_IIO_AGC(enableSyncPulseForGainCounter),
	ADRV910X_IIO_AGC(enableFastRecoveryLoop),
	ADRV910X_IIO_AGC(power.powerEnableMeasurement),
	ADRV910X_IIO_AGC(power.underRangeHighPowerThresh),
	ADRV910X_IIO_AGC(power.underRangeLowPowerThresh),
	ADRV910X_IIO_AGC(power.underRangeHighPowerGainStepRecovery),
	ADRV910X_IIO_AGC(power.underRangeLowPowerGainStepRecovery),
	ADRV910X_IIO_AGC(power.powerMeasurementDuration),
	ADRV910X_IIO_AGC(power.powerMeasurementDelay),
	ADRV910X_IIO_AGC(power.rxTddPowerMeasDuration),
	ADRV910X_IIO_AGC(power.rxTddPowerMeasDelay),
	ADRV910X_IIO_AGC(power.overRangeHighPowerThresh),
	ADRV910X_IIO_AGC(power.overRangeLowPowerThresh),
	ADRV910X_IIO_AGC(power.overRangeHighPowerGainStepAttack),
	ADRV910X_IIO_AGC(power.overRangeLowPowerGainStepAttack),
	ADRV910X_IIO_AGC(power.feedback_inner_high_inner_low),
	ADRV910X_IIO_AGC(power.feedback_apd_high_apd_low),
	ADRV910X_IIO_AGC(peak.agcUnderRangeLowInterval),
	ADRV910X_IIO_AGC(peak.agcUnderRangeMidInterval),
	ADRV910X_IIO_AGC(peak.agcUnderRangeHighInterval),
	ADRV910X_IIO_AGC(peak.apdHighThresh),
	ADRV910X_IIO_AGC(peak.apdLowThresh),
	ADRV910X_IIO_AGC(peak.apdUpperThreshPeakExceededCount),
	ADRV910X_IIO_AGC(peak.apdLowerThreshPeakExceededCount),
	ADRV910X_IIO_AGC(peak.apdGainStepAttack),
	ADRV910X_IIO_AGC(peak.apdGainStepRecovery),
	ADRV910X_IIO_AGC(peak.enableHbOverload),
	ADRV910X_IIO_AGC(peak.hbOverloadDurationCount),
	ADRV910X_IIO_AGC(peak.hbOverloadThreshCount),
	ADRV910X_IIO_AGC(peak.hbHighThresh),
	ADRV910X_IIO_AGC(peak.hbUnderRangeLowThresh),
	ADRV910X_IIO_AGC(peak.hbUnderRangeMidThresh),
	ADRV910X_IIO_AGC(peak.hbUnderRangeHighThresh),
	ADRV910X_IIO_AGC(peak.hbUpperThreshPeakExceededCount),
	ADRV910X_IIO_AGC(peak.hbUnderRangeHighThreshExceededCount),
	ADRV910X_IIO_AGC(peak.hbGainStepHighRecovery),
	ADRV910X_IIO_AGC(peak.hbGainStepLowRecovery),
	ADRV910X_IIO_AGC(peak.hbGainStepMidRecovery),
	ADRV910X_IIO_AGC(peak.hbGainStepAttack),
	ADRV910X_IIO_AGC(peak.hbOverloadPowerMode),
	ADRV910X_IIO_AGC(peak.hbUnderRangeMidThreshExceededCount),
	ADRV910X_IIO_AGC(peak.hbUnderRangeLowThreshExceededCount),
	ADRV910X_IIO_AGC(peak.feedback_apd_low_hb_low),
	ADRV910X_IIO_AGC(peak.feedback_apd_high_hb_high),
};

/**
 * @brief Append formatted text to an attribute value.
 * @param buf - Attribute value buffer.
 * @param len - Size of the buffer.
 * @param l - Length already written.
 * @param fmt - printf() style format.
 * @return New length, never more than len - 1.
 */
static int adrv910x_iio_cat(char *buf, uint32_t len, int l, const char *fmt,
			    ...)
{
	va_list args;
	int n;

	if (l < 0 || (uint32_t)l + 1 >= len)
		return l;

	va_start(args, fmt);
	n = vsnprintf(buf + l, len - l, fmt, args);
	va_end(args);
	if (n < 0)
		return l;

	return no_os_min((uint32_t)(l + n), len - 1);
}

/**
 * @brief Get one SSI delay of a port from the delay configuration.
 * @param d - SSI delay configuration.
 * @param item - One of ADRV910X_IIO_DBG_SSI_*_DELAY.
 * @param port - Driver port.
 * @return Pointer to the delay, or NULL if the port has no such delay.
 */
static uint8_t *adrv910x_iio_delay_field(adi_adrv910x_SsiCalibrationCfg_t *d,
		uint32_t item, uint32_t port)
{
	bool tx = port == ADRV910X_TX;

	if (!tx && port >= ADRV910X_RX_MAX)
		return NULL;

	switch (item) {
	case ADRV910X_IIO_DBG_SSI_CLK_DELAY:
		return tx ? &d->txClkDelay : &d->rxClkDelay[port];
	case ADRV910X_IIO_DBG_SSI_REFCLK_DELAY:
		return tx ? &d->txRefClkDelay : NULL;
	case ADRV910X_IIO_DBG_SSI_STROBE_DELAY:
		return tx ? &d->txStrobeDelay : &d->rxStrobeDelay[port];
	case ADRV910X_IIO_DBG_SSI_I_DATA_DELAY:
		return tx ? &d->txIDataDelay : &d->rxIDataDelay[port];
	case ADRV910X_IIO_DBG_SSI_Q_DATA_DELAY:
		return tx ? &d->txQDataDelay : &d->rxQDataDelay[port];
	default:
		return NULL;
	}
}

/**
 * @brief Show the AGC configuration of an RX port, one field per line.
 * @param phy - adrv910x_rf_phy instance.
 * @param port - Driver port.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_agc_show(struct adrv910x_rf_phy *phy, uint32_t port,
				 char *buf, uint32_t len)
{
	adi_adrv910x_GainControlCfg_t agc = { 0 };
	const uint8_t *base = (const uint8_t *)&agc;
	uint32_t i, val;
	uint16_t v16;
	uint8_t v8;
	int ret, l = 0;

	ret = adrv910x_rx_agc_get(phy, port, &agc);
	if (ret)
		return ret;

	for (i = 0; i < NO_OS_ARRAY_SIZE(adrv910x_iio_agc_fields); i++) {
		const struct adrv910x_iio_agc_field *f =
				&adrv910x_iio_agc_fields[i];

		switch (f->size) {
		case 1:
			memcpy(&v8, base + f->offset, 1);
			val = v8;
			break;
		case 2:
			memcpy(&v16, base + f->offset, 2);
			val = v16;
			break;
		default:
			memcpy(&val, base + f->offset, 4);
			break;
		}

		l = adrv910x_iio_cat(buf, len, l, "%s: %"PRIu32"\n", f->name,
				     val);
	}

	return l;
}

/**
 * @brief Show the SSI delays of all ports, as read from the device.
 * @param phy - adrv910x_rf_phy instance.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_ssi_delays_show(struct adrv910x_rf_phy *phy,
					char *buf, uint32_t len)
{
	adi_adrv910x_SsiCalibrationCfg_t d = { 0 };
	int ret, l = 0, rx;

	ret = adrv910x_ssi_delays_get(phy, &d);
	if (ret)
		return ret;

	/* Same names as Linux, including the tx_rx*DataDelay ones */
	for (rx = 0; rx < ADRV910X_RX_MAX; rx++) {
		l = adrv910x_iio_cat(buf, len, l, "rx%d_ClkDelay: %u\n", rx,
				     d.rxClkDelay[rx]);
		l = adrv910x_iio_cat(buf, len, l, "rx%d_StrobeDelay: %u\n", rx,
				     d.rxStrobeDelay[rx]);
		l = adrv910x_iio_cat(buf, len, l, "rx%d_rxIDataDelay: %u\n", rx,
				     d.rxIDataDelay[rx]);
		l = adrv910x_iio_cat(buf, len, l, "rx%d_rxQDataDelay: %u\n", rx,
				     d.rxQDataDelay[rx]);
	}

	l = adrv910x_iio_cat(buf, len, l, "tx_ClkDelay: %u\n", d.txClkDelay);
	l = adrv910x_iio_cat(buf, len, l, "tx_RefClkDelay: %u\n",
			     d.txRefClkDelay);
	l = adrv910x_iio_cat(buf, len, l, "tx_StrobeDelay: %u\n",
			     d.txStrobeDelay);
	l = adrv910x_iio_cat(buf, len, l, "tx_rxIDataDelay: %u\n",
			     d.txIDataDelay);

	return adrv910x_iio_cat(buf, len, l, "tx_rxQDataDelay: %u\n",
				d.txQDataDelay);
}

/**
 * @brief Show a debug attribute.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Where value is stored.
 * @param len - Maximum length of value to be stored in buf.
 * @param channel - Not used, debug attributes belong to the device.
 * @param priv - ADRV910X_IIO_DBG(item, port).
 * @return Length of chars written in buf, or negative value on failure.
 */
static int adrv910x_iio_debug_read(void *device, char *buf, uint32_t len,
				   const struct iio_ch_info *channel,
				   intptr_t priv)
{
	uint32_t item = ADRV910X_IIO_DBG_ITEM(priv);
	uint32_t port = ADRV910X_IIO_DBG_PORT(priv);
	adi_adrv910x_TxSsiTestModeStatus_t status = { 0 };
	adi_adrv910x_SsiCalibrationCfg_t delays = { 0 };
	struct adrv910x_rf_phy *phy = device;
	adi_adrv910x_StreamVersion_t stream;
	adi_common_ApiVersion_t api;
	uint8_t *delay;
	int ret;

	switch (item) {
	case ADRV910X_IIO_DBG_API_VERSION:
		ret = adrv910x_api_version_get(phy, &api);
		if (ret)
			return ret;

		return snprintf(buf, len, "%"PRIu32".%"PRIu32".%"PRIu32,
				api.major, api.minor, api.patch);
	case ADRV910X_IIO_DBG_STREAM_VERSION:
		ret = adrv910x_stream_version_get(phy, &stream);
		if (ret)
			return ret;

		return snprintf(buf, len, "%u.%u.%u.%u", stream.majorVer,
				stream.minorVer, stream.maintVer,
				stream.buildVer);
	case ADRV910X_IIO_DBG_SSI_DELAYS:
		return adrv910x_iio_ssi_delays_show(phy, buf, len);
	case ADRV910X_IIO_DBG_RERUN_CALS:
		return snprintf(buf, len, "%s", phy->rerun_cals ? "Y" : "N");
	case ADRV910X_IIO_DBG_TX_SSI_TEST_MODE_STATUS:
		ret = adrv910x_ssi_test_mode_status_get(phy, &status);
		if (ret)
			return ret;

		return snprintf(buf, len,
				"dataError: %u\nfifoFull: %u\nfifoEmpty: %u\nstrobeAlignError: %u",
				status.dataError, status.fifoFull,
				status.fifoEmpty, status.strobeAlignError);
	case ADRV910X_IIO_DBG_AGC_CONFIG:
		return adrv910x_iio_agc_show(phy, port, buf, len);
	case ADRV910X_IIO_DBG_CARRIER_HZ:
		if (port >= ADRV910X_CHAN_MAX || !phy->channels[port])
			return -EINVAL;

		return snprintf(buf, len, "%"PRIu64,
				phy->channels[port]->carrier_hz);
	case ADRV910X_IIO_DBG_SSI_TEST_MODE:
		if (port >= ADRV910X_CHAN_MAX || !phy->channels[port])
			return -EINVAL;

		if (phy->channels[port]->ssi_test_mode ==
		    ADI_ADRV910X_SSI_TESTMODE_DATA_FIXED_PATTERN)
			return snprintf(buf, len, "0x%"PRIX32,
					phy->channels[port]->ssi_test_pattern);

		return snprintf(buf, len, "%s", adrv910x_iio_ssi_test_modes[
					phy->channels[port]->ssi_test_mode]);
	case ADRV910X_IIO_DBG_SSI_LOOPBACK:
		if (port >= ADRV910X_CHAN_MAX || !phy->channels[port])
			return -EINVAL;

		return snprintf(buf, len, "%u",
				phy->channels[port]->ssi_loopback);
	case ADRV910X_IIO_DBG_SSI_CLK_DELAY ...
		ADRV910X_IIO_DBG_SSI_Q_DATA_DELAY:
		ret = adrv910x_ssi_delays_get(phy, &delays);
		if (ret)
			return ret;

		delay = adrv910x_iio_delay_field(&delays, item, port);
		if (!delay)
			return -EINVAL;

		return snprintf(buf, len, "%u", *delay);
	default:
		return -EINVAL;
	}
}

/**
 * @brief Store a debug attribute.
 * @param device - adrv910x_rf_phy instance.
 * @param buf - Value to be written to attribute.
 * @param len - Length of the data in "buf".
 * @param channel - Not used, debug attributes belong to the device.
 * @param priv - ADRV910X_IIO_DBG(item, port).
 * @return Number of bytes written to device, or negative value on failure.
 */
static int adrv910x_iio_debug_write(void *device, char *buf, uint32_t len,
				    const struct iio_ch_info *channel,
				    intptr_t priv)
{
	uint32_t item = ADRV910X_IIO_DBG_ITEM(priv);
	uint32_t port = ADRV910X_IIO_DBG_PORT(priv);
	adi_adrv910x_SsiCalibrationCfg_t delays = { 0 };
	adi_adrv910x_SsiTestModeData_e mode;
	struct adrv910x_rf_phy *phy = device;
	uint32_t pattern = 0;
	uint8_t *delay;
	int idx, ret;

	switch (item) {
	case ADRV910X_IIO_DBG_INITIALIZE:
		if (!strtol(buf, NULL, 0))
			return -EINVAL;

		ret = adrv910x_init_with_profile(phy, NULL, NULL);
		break;
	case ADRV910X_IIO_DBG_RERUN_CALS:
		if (buf[0] == 'y' || buf[0] == 'Y' || buf[0] == '1')
			phy->rerun_cals = true;
		else if (buf[0] == 'n' || buf[0] == 'N' || buf[0] == '0')
			phy->rerun_cals = false;
		else
			return -EINVAL;

		ret = 0;
		break;
	case ADRV910X_IIO_DBG_CARRIER_HZ:
		if (port >= ADRV910X_CHAN_MAX || !phy->channels[port])
			return -EINVAL;

		phy->channels[port]->carrier_hz = strtoull(buf, NULL, 0);
		ret = 0;
		break;
	case ADRV910X_IIO_DBG_SSI_TEST_MODE:
		if (!strncmp(buf, "0x", 2) || !strncmp(buf, "0X", 2)) {
			mode = ADI_ADRV910X_SSI_TESTMODE_DATA_FIXED_PATTERN;
			pattern = strtoul(buf, NULL, 16);
		} else {
			idx = adrv910x_iio_enum_find(
				      adrv910x_iio_ssi_test_modes, buf);
			if (idx < 0)
				return idx;

			mode = idx;
		}

		ret = adrv910x_ssi_test_mode_set(phy, port, mode, pattern);
		break;
	case ADRV910X_IIO_DBG_SSI_LOOPBACK:
		ret = adrv910x_ssi_loopback_set(phy, port,
						strtol(buf, NULL, 0) != 0);
		break;
	case ADRV910X_IIO_DBG_SSI_CLK_DELAY ...
		ADRV910X_IIO_DBG_SSI_Q_DATA_DELAY:
		ret = adrv910x_ssi_delays_get(phy, &delays);
		if (ret)
			return ret;

		delay = adrv910x_iio_delay_field(&delays, item, port);
		if (!delay)
			return -EINVAL;

		*delay = strtoul(buf, NULL, 0);
		ret = adrv910x_ssi_delays_set(phy, &delays);
		break;
	default:
		return -EINVAL;
	}

	if (ret)
		return ret;

	return len;
}

#define ADRV910X_IIO_DBG_ATTR(_name, _item, _port, _show, _store) {	\
	.name = _name,							\
	.priv = ADRV910X_IIO_DBG(_item, _port),				\
	.show = _show,							\
	.store = _store,						\
}

#define ADRV910X_IIO_DBG_RW(_name, _item, _port)			\
	ADRV910X_IIO_DBG_ATTR(_name, _item, _port,			\
			      adrv910x_iio_debug_read,			\
			      adrv910x_iio_debug_write)

#define ADRV910X_IIO_DBG_RO(_name, _item, _port)			\
	ADRV910X_IIO_DBG_ATTR(_name, _item, _port,			\
			      adrv910x_iio_debug_read, NULL)

#define ADRV910X_IIO_DBG_WO(_name, _item, _port)			\
	ADRV910X_IIO_DBG_ATTR(_name, _item, _port, NULL,		\
			      adrv910x_iio_debug_write)

#define ADRV910X_IIO_DBG_RX(_n, _port)					\
	ADRV910X_IIO_DBG_RO("rx" #_n "_agc_config",			\
			    ADRV910X_IIO_DBG_AGC_CONFIG, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_carrier_hz",			\
			    ADRV910X_IIO_DBG_CARRIER_HZ, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_ssi_clk_delay",			\
			    ADRV910X_IIO_DBG_SSI_CLK_DELAY, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_ssi_strobe_delay",		\
			    ADRV910X_IIO_DBG_SSI_STROBE_DELAY, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_ssi_i_data_delay",		\
			    ADRV910X_IIO_DBG_SSI_I_DATA_DELAY, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_ssi_q_data_delay",		\
			    ADRV910X_IIO_DBG_SSI_Q_DATA_DELAY, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_ssi_test_mode",			\
			    ADRV910X_IIO_DBG_SSI_TEST_MODE, _port),	\
	ADRV910X_IIO_DBG_RW("rx" #_n "_ssi_loopback",			\
			    ADRV910X_IIO_DBG_SSI_LOOPBACK, _port)


static const struct iio_attribute adrv910x_iio_debug_template[] = {
	ADRV910X_IIO_DBG_WO("initialize", ADRV910X_IIO_DBG_INITIALIZE, 0),
	ADRV910X_IIO_DBG_RO("api_version", ADRV910X_IIO_DBG_API_VERSION, 0),
	ADRV910X_IIO_DBG_RO("stream_version", ADRV910X_IIO_DBG_STREAM_VERSION,
			    0),
	ADRV910X_IIO_DBG_RO("ssi_delays", ADRV910X_IIO_DBG_SSI_DELAYS, 0),
	ADRV910X_IIO_DBG_RW("rerun_calls_on_lo_retune",
			    ADRV910X_IIO_DBG_RERUN_CALS, 0),
	ADRV910X_IIO_DBG_RX(0, ADRV910X_RX1),
	ADRV910X_IIO_DBG_RX(1, ADRV910X_RX2),
	ADRV910X_IIO_DBG_RW("tx_carrier_hz", ADRV910X_IIO_DBG_CARRIER_HZ,
			    ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_clk_delay", ADRV910X_IIO_DBG_SSI_CLK_DELAY,
			    ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_refclk_delay",
			    ADRV910X_IIO_DBG_SSI_REFCLK_DELAY, ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_strobe_delay",
			    ADRV910X_IIO_DBG_SSI_STROBE_DELAY, ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_i_data_delay",
			    ADRV910X_IIO_DBG_SSI_I_DATA_DELAY, ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_q_data_delay",
			    ADRV910X_IIO_DBG_SSI_Q_DATA_DELAY, ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_test_mode", ADRV910X_IIO_DBG_SSI_TEST_MODE,
			    ADRV910X_TX),
	ADRV910X_IIO_DBG_RO("tx_ssi_test_mode_status",
			    ADRV910X_IIO_DBG_TX_SSI_TEST_MODE_STATUS,
			    ADRV910X_TX),
	ADRV910X_IIO_DBG_RW("tx_ssi_loopback", ADRV910X_IIO_DBG_SSI_LOOPBACK,
			    ADRV910X_TX),
	END_ATTRIBUTES_ARRAY,
};

/**
 * @brief Read a device register.
 * @param dev - adrv910x_rf_phy instance.
 * @param reg - Register address.
 * @param readval - Where the register value is stored.
 * @return 0 in case of success, negative value on failure.
 */
static int adrv910x_iio_reg_read(void *dev, uint32_t reg, uint32_t *readval)
{
	uint8_t val;
	int ret;

	ret = adrv910x_reg_read(dev, reg, &val);
	if (ret)
		return ret;

	*readval = val;

	return 0;
}

/**
 * @brief Write a device register.
 * @param dev - adrv910x_rf_phy instance.
 * @param reg - Register address.
 * @param writeval - Value to be written.
 * @return 0 in case of success, negative value on failure.
 */
static int adrv910x_iio_reg_write(void *dev, uint32_t reg, uint32_t writeval)
{
	return adrv910x_reg_write(dev, reg, writeval);
}

/**
 * @brief Get iio device descriptor.
 * @param desc - Descriptor.
 * @param dev_descriptor - iio device descriptor.
 */
void iio_adrv910x_get_dev_descriptor(struct iio_adrv910x_desc *desc,
				     struct iio_device **dev_descriptor)
{
	*dev_descriptor = &desc->dev_descriptor;
}

/**
 * @brief Init for reading/writing and parameterization of a
 * adrv910x device.
 * @param desc - Descriptor.
 * @param init - Configuration structure.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t iio_adrv910x_init(struct iio_adrv910x_desc **desc,
			  struct iio_adrv910x_init_param *init)
{
	struct iio_adrv910x_desc *iio_adrv910x_inst;
	struct adrv910x_rf_phy *phy;
	uint32_t i;

	if (!desc || !init || !init->adrv910x_phy)
		return -1;

	phy = init->adrv910x_phy;

	iio_adrv910x_inst = (struct iio_adrv910x_desc *)no_os_calloc(1,
			    sizeof(struct iio_adrv910x_desc));
	if (!iio_adrv910x_inst)
		return -1;

	iio_adrv910x_inst->debug_attributes = no_os_calloc(
			NO_OS_ARRAY_SIZE(adrv910x_iio_debug_template),
			sizeof(struct iio_attribute));
	if (!iio_adrv910x_inst->debug_attributes) {
		no_os_free(iio_adrv910x_inst);
		return -1;
	}

	memcpy(iio_adrv910x_inst->debug_attributes, adrv910x_iio_debug_template,
	       sizeof(adrv910x_iio_debug_template));

	snprintf(iio_adrv910x_inst->tx_carrier_name,
		 sizeof(iio_adrv910x_inst->tx_carrier_name), "tx%u_carrier_hz",
		 phy->tx_channel.channel.idx);
	for (i = 0; iio_adrv910x_inst->debug_attributes[i].name; i++) {
		struct iio_attribute *attr =
				&iio_adrv910x_inst->debug_attributes[i];

		if (attr->priv == ADRV910X_IIO_DBG(ADRV910X_IIO_DBG_CARRIER_HZ,
						   ADRV910X_TX))
			attr->name = iio_adrv910x_inst->tx_carrier_name;
	}

	iio_adrv910x_inst->dev_descriptor.num_ch = NO_OS_ARRAY_SIZE(
				iio_adrv910x_channels);
	iio_adrv910x_inst->dev_descriptor.channels = iio_adrv910x_channels;
	iio_adrv910x_inst->dev_descriptor.attributes = NULL;
	iio_adrv910x_inst->dev_descriptor.debug_attributes =
		iio_adrv910x_inst->debug_attributes;
	iio_adrv910x_inst->dev_descriptor.buffer_attributes = NULL;
	iio_adrv910x_inst->dev_descriptor.debug_reg_read =
		adrv910x_iio_reg_read;
	iio_adrv910x_inst->dev_descriptor.debug_reg_write =
		adrv910x_iio_reg_write;

	*desc = iio_adrv910x_inst;

	return 0;
}

/**
 * @brief Release resources.
 * @param desc - Descriptor.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t iio_adrv910x_remove(struct iio_adrv910x_desc *desc)
{
	if (!desc)
		return -1;

	no_os_free(desc->debug_attributes);
	no_os_free(desc);

	return 0;
}
