/***************************************************************************//**
 *   @file   adrv910x.h
 *   @brief  adrv910x driver header.
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef ADRV910X_H_
#define ADRV910X_H_

#include "adi_adrv910x_types.h"
#include "adi_adrv910x_arm_types.h"
#include "adi_common_types.h"
#include "device_profile_top_t.h"
#include "adi_adrv910x_cals_types.h"
#include "device_profile_init_cals_t.h"
#include "adi_adrv910x_rx_types.h"
#include "adi_adrv910x_tx_types.h"
#include "device_profile_pfir_buffer_t.h"
#include "device_profile_channels_t.h"
#include "adi_adrv910x_radio_types.h"
#include "adi_adrv910x_ssi_types.h"
#include "device_profile_ssi_t.h"
#include "adi_adrv910x_stream_types.h"

#include "no_os_platform.h"
#include "no_os_gpio.h"
#include "no_os_spi.h"
#include "no_os_clk.h"

#include "axi_adc_core.h"
#include "axi_dac_core.h"
#include "axi_dmac.h"

#define api_call(phy, func, args...)	({				\
	int api_ret = func((phy)->adrv910x, ##args);			\
									\
	if (api_ret)							\
		api_ret = adrv910x_dev_err(phy);	\
									\
	api_ret;								\
})

enum {
	ADRV910X_RX1,
	ADRV910X_RX2,
	ADRV910X_RX_MAX,
	ADRV910X_TX = ADRV910X_RX_MAX,
	ADRV910X_CHAN_MAX
};

/* RF port bookkeeping, mirrors struct adrv9104_chan of the Linux driver */
struct adrv910x_chan {
	uint64_t carrier_hz;
	uint32_t rate;
	adi_common_Port_e port;
	adi_common_ChannelNumber_e number;
	LoId_e lo;
	bool enabled;
	uint8_t idx;
	/* Last SSI test mode, pattern and loopback state set on the port */
	adi_adrv910x_SsiTestModeData_e ssi_test_mode;
	uint32_t ssi_test_pattern;
	bool ssi_loopback;
};

struct adrv910x_rx {
	struct adrv910x_chan channel;
	adi_adrv910x_GainControlCfg_t agc;
};

struct adrv910x_tx {
	struct adrv910x_chan channel;
	bool dac_boost_en;
	bool txnb;
	/* Last TX SSI test mode, used to check the received pattern */
	adi_adrv910x_TxSsiTestModeCfg_t ssi_test_cfg;
};

struct adrv910x_rf_phy {
	struct spi_device *spi;
	struct no_os_gpio_desc *reset_gpio;
	struct no_os_clk_desc *dev_clk;

	adi_adrv910x_Device_t adrv910x_device;
	adi_adrv910x_Device_t *adrv910x;
	struct adrv910x_hal_cfg hal;

	/* Profile and calibration configuration */
	adi_adrv910x_Profiles_t *device_profile;
	const uint8_t *arm_binary;
	uint32_t arm_binary_size;
	const uint8_t *stream_binary;
	uint32_t stream_binary_size;
	initCals_t init_cals;
	trackingCals_t tracking_cals;
	pfirBuffer_t pfbuf;

	adi_adrv910x_RxGainTableRow_t *rx_gain_table;
	adi_adrv910x_TxAttenTableRow_t *tx_atten_table;

	/* RF ports, enabled according to the profile channel mask */
	struct adrv910x_chan *channels[ADRV910X_CHAN_MAX];
	struct adrv910x_rx rx_channels[ADRV910X_RX_MAX];
	struct adrv910x_tx tx_channel;
	/* SSI type of the enabled ports, taken from the profile */
	ssiType_e ssi_type;
	/* Re-run the init calibrations when a carrier moves 100 MHz or more */
	bool rerun_cals;

	/* Clock configuration */
	uint32_t dev_clk_frequency_hz;
	adi_adrv910x_DeviceClockDivisor_e clk_out_divisor;

	/*
	 * AXI cores of the data ports. The application allocates the ADC and
	 * DAC cores and assigns them here before adrv910x_init(), which then
	 * configures them as the profile says.
	 */
	struct axi_adc *rx1_adc;
	struct axi_adc *rx2_adc;
	struct axi_dac *tx1_dac;
	struct axi_dmac *rx1_dmac;
	struct axi_dmac *rx2_dmac;
	struct axi_dmac *tx1_dmac;
};

/*
 * PS1 ARM firmware and stream images linked in by adrv910x_add_firmware()
 * (adrv910x_firmware.cmake). The linker derives each symbol from the path the
 * image is embedded under: ADRV910X_FW_SYM() builds the name, and
 * ADRV910X_FW_START() / ADRV910X_FW_SIZE() give the arguments for
 * struct adrv910x_init_param.
 */
#define ADRV910X_FW_SYM(sym)						\
	_binary_drivers_rf_transceiver_niue_firmware_##sym

#define ADRV910X_FW_DECL(sym)						\
	extern const uint8_t ADRV910X_FW_SYM(sym##_start)[];		\
	extern const uint8_t ADRV910X_FW_SYM(sym##_end)[]

#define ADRV910X_FW_START(sym)	ADRV910X_FW_SYM(sym##_start)
#define ADRV910X_FW_SIZE(sym)						\
	((uint32_t)(ADRV910X_FW_SYM(sym##_end) - ADRV910X_FW_SYM(sym##_start)))

ADRV910X_FW_DECL(arm_fw_bin);
ADRV910X_FW_DECL(stream_bin);

struct adrv910x_init_param {
	struct no_os_clk_desc *dev_clk;
	struct no_os_gpio_desc *reset_gpio_init;
	struct spi_device *spi;
	adi_adrv910x_Profiles_t *device_profile;
	const uint8_t *arm_binary_ptr;
	uint32_t arm_binary_size;
	const uint8_t *stream_binary_ptr;
	uint32_t stream_binary_size;
	uint32_t dev_clk_frequency_hz;
	adi_adrv910x_DeviceClockDivisor_e clk_out_divisor;
	adi_adrv910x_RxGainTableRow_t *rx_gain_table;
	adi_adrv910x_TxAttenTableRow_t *tx_atten_table;
	pfirBuffer_t pfbuf;
	/*
	 * Per port settings (devicetree properties in the Linux driver). All
	 * optional: a carrier of 0 selects the default one (2.4 GHz for RX,
	 * 2.45 GHz for TX) and a NULL AGC selects the default AGC settings.
	 */
	uint64_t rx_carrier_hz[ADRV910X_RX_MAX];
	uint64_t tx_carrier_hz;
	const adi_adrv910x_GainControlCfg_t *rx_agc[ADRV910X_RX_MAX];
	bool tx_dac_boost_en;
	bool rerun_cals_on_lo_retune;
};

int adrv910x_dev_err_impl(const struct adrv910x_rf_phy *phy,
			  const char *function, const int line);

#define adrv910x_dev_err(phy)	adrv910x_dev_err_impl(phy, __func__, __LINE__)

/* Initialize the device from the init parameters. */
int adrv910x_init(struct adrv910x_rf_phy *phy,
		  const struct adrv910x_init_param *init_param);
/* Release the resources taken by adrv910x_init(). */
int adrv910x_remove(struct adrv910x_rf_phy *phy);
int adrv910x_init_with_profile(struct adrv910x_rf_phy *phy,
			       adi_adrv910x_Profiles_t *profile,
			       const pfirBuffer_t *pfbuf);
int adrv910x_channel_to_state_cache(struct adrv910x_rf_phy *phy,
				    const struct adrv910x_chan *chan,
				    adi_adrv910x_ChannelState_e state,
				    adi_adrv910x_ChannelState_e *curr);
int adrv910x_channel_to_state(struct adrv910x_rf_phy *phy,
			      const struct adrv910x_chan *chan,
			      adi_adrv910x_ChannelState_e state);

/*
 * Runtime API, the counterpart of the Linux IIO attributes. 'port' is one of
 * ADRV910X_RX1, ADRV910X_RX2 or ADRV910X_TX and must be enabled by the profile.
 */
int adrv910x_hardware_gain_set(struct adrv910x_rf_phy *phy, uint32_t port,
			       int32_t gain_mdb);
int adrv910x_hardware_gain_get(struct adrv910x_rf_phy *phy, uint32_t port,
			       int32_t *gain_mdb);
int adrv910x_sampling_frequency_get(struct adrv910x_rf_phy *phy, uint32_t port,
				    uint32_t *rate_hz);
int adrv910x_carrier_freq_set(struct adrv910x_rf_phy *phy, uint32_t port,
			      uint64_t freq_hz);
int adrv910x_carrier_freq_get(struct adrv910x_rf_phy *phy, uint32_t port,
			      uint64_t *freq_hz);
int adrv910x_rf_bandwidth_get(struct adrv910x_rf_phy *phy, uint32_t port,
			      uint32_t *bw_hz);
int adrv910x_rssi_get(struct adrv910x_rf_phy *phy, uint32_t port,
		      uint32_t *rssi_mdb);
int adrv910x_track_cal_get(struct adrv910x_rf_phy *phy, uint32_t port,
			   uint32_t mask, bool *enable);
int adrv910x_track_cal_set(struct adrv910x_rf_phy *phy, uint32_t port,
			   uint32_t mask, bool enable);
int adrv910x_port_en_mode_get(struct adrv910x_rf_phy *phy, uint32_t port,
			      adi_adrv910x_ChannelEnableMode_e *mode);
int adrv910x_port_en_mode_set(struct adrv910x_rf_phy *phy, uint32_t port,
			      adi_adrv910x_ChannelEnableMode_e mode);
int adrv910x_ensm_mode_get(struct adrv910x_rf_phy *phy, uint32_t port,
			   adi_adrv910x_ChannelState_e *state);
int adrv910x_ensm_mode_set(struct adrv910x_rf_phy *phy, uint32_t port,
			   adi_adrv910x_ChannelState_e state);
int adrv910x_gain_control_mode_get(struct adrv910x_rf_phy *phy, uint32_t port,
				   adi_adrv910x_RxGainControlMode_e *mode);
int adrv910x_gain_control_mode_set(struct adrv910x_rf_phy *phy, uint32_t port,
				   adi_adrv910x_RxGainControlMode_e mode);
int adrv910x_digital_gain_control_mode_get(struct adrv910x_rf_phy *phy,
		uint32_t port, adi_adrv910x_RxInterfaceGainCtrlMode_e *mode);
int adrv910x_digital_gain_control_mode_set(struct adrv910x_rf_phy *phy,
		uint32_t port, adi_adrv910x_RxInterfaceGainCtrlMode_e mode);
int adrv910x_atten_control_mode_get(struct adrv910x_rf_phy *phy, uint32_t port,
				    adi_adrv910x_TxAttenuationControlMode_e *mode);
int adrv910x_atten_control_mode_set(struct adrv910x_rf_phy *phy, uint32_t port,
				    adi_adrv910x_TxAttenuationControlMode_e mode);
int adrv910x_reg_read(struct adrv910x_rf_phy *phy, uint16_t reg, uint8_t *val);
int adrv910x_reg_write(struct adrv910x_rf_phy *phy, uint16_t reg, uint8_t val);

/* Counterparts of the Linux debugfs entries */
int adrv910x_api_version_get(struct adrv910x_rf_phy *phy,
			     adi_common_ApiVersion_t *version);
int adrv910x_rx_agc_get(struct adrv910x_rf_phy *phy, uint32_t port,
			adi_adrv910x_GainControlCfg_t *agc);
int adrv910x_ssi_delays_set(struct adrv910x_rf_phy *phy,
			    adi_adrv910x_SsiCalibrationCfg_t *delays);
int adrv910x_ssi_delays_get(struct adrv910x_rf_phy *phy,
			    adi_adrv910x_SsiCalibrationCfg_t *delays);
int adrv910x_stream_version_get(struct adrv910x_rf_phy *phy,
				adi_adrv910x_StreamVersion_t *version);
int adrv910x_ssi_test_mode_set(struct adrv910x_rf_phy *phy, uint32_t port,
			       adi_adrv910x_SsiTestModeData_e mode,
			       uint32_t pattern);
int adrv910x_ssi_test_mode_status_get(struct adrv910x_rf_phy *phy,
				      adi_adrv910x_TxSsiTestModeStatus_t *status);
int adrv910x_ssi_loopback_set(struct adrv910x_rf_phy *phy, uint32_t port,
			      bool enable);

/* AXI cores interface, adrv910x_conv.c */
int adrv910x_axi_ssi_configure(struct adrv910x_rf_phy *phy);
int adrv910x_intf_tuning(struct adrv910x_rf_phy *phy);
int adrv910x_axi_interface_set(const struct adrv910x_rf_phy *phy,
			       const uint8_t n_lanes, const bool cmos_ddr,
			       const uint32_t port);
void adrv910x_axi_interface_enable(const struct adrv910x_rf_phy *phy,
				   const uint32_t port, const bool en);

struct adi_adrv910x_SpiSettings *adrv910x_spi_settings_get(void);

#endif
