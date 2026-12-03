/***************************************************************************//**
 *   @file   adrv910x/src/common/common_data.c
 *   @brief  Defines common data and the bring-up shared by adrv910x examples.
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2020-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common_data.h"

#include "no_os_print_log.h"
#include "no_os_error.h"
#include "no_os_util.h"
#include "no_os_spi.h"
#include "no_os_clk.h"
#include "no_os_delay.h"

#include "adi_adrv910x_arm_types.h"
#include "nevis_template_profile.h"
#include "Nevis_profile.h"

struct adrv910x_axi_rx axi_rx[ADRV910X_RX_MAX] = {
	[ADRV910X_RX1] = {
		.adc_init = {
			.name = "axi-adrv910x-rx1-lpc",
			.base = RX1_ADC_BASEADDR,
			.num_channels = ADRV910X_I_Q_CHANNELS,
		},
		.dmac_init = { "rx1_dmac", RX1_DMA_BASEADDR, IRQ_DISABLED },
	},
	[ADRV910X_RX2] = {
		.adc_init = {
			.name = "axi-adrv910x-rx2-lpc",
			.base = RX2_ADC_BASEADDR,
			.num_channels = ADRV910X_I_Q_CHANNELS,
		},
		.dmac_init = { "rx2_dmac", RX2_DMA_BASEADDR, IRQ_DISABLED },
	},
};

/*
 * By default the TX core sends a single DDS tone, I and Q in quadrature. It is
 * switched to the DMA when a buffer is pushed over IIO or by the DMA example.
 */
#define ADRV910X_DDS_TONE_HZ	100000
#define ADRV910X_DDS_SCALE	250000	/* 0.25 per tone, two tones summed */

static struct axi_dac_channel tx_dac_channels[ADRV910X_I_Q_CHANNELS] = {
	/* I */
	[0] = {
		.sel = AXI_DAC_DATA_SEL_DDS,
		.dds_frequency_0 = ADRV910X_DDS_TONE_HZ,
		.dds_phase_0 = 90000,
		.dds_scale_0 = ADRV910X_DDS_SCALE,
	},
	/* Q */
	[1] = {
		.sel = AXI_DAC_DATA_SEL_DDS,
		.dds_frequency_0 = ADRV910X_DDS_TONE_HZ,
		.dds_phase_0 = 0,
		.dds_scale_0 = ADRV910X_DDS_SCALE,
	},
};

struct adrv910x_axi_tx axi_tx = {
	.dac_init = {
		.name = "axi-adrv910x-tx-lpc",
		.base = TX1_DAC_BASEADDR,
		.num_channels = ADRV910X_I_Q_CHANNELS,
		.channels = tx_dac_channels,
	},
	.dmac_init = { "tx_dmac", TX1_DMA_BASEADDR, IRQ_DISABLED },
};

int get_sampling_frequency(struct axi_adc *dev, uint32_t chan,
			   uint64_t *sampling_freq_hz)
{
	int c;

	if (!dev || !sampling_freq_hz)
		return -EINVAL;

	for (c = 0; c < ADRV910X_RX_MAX; c++) {
		if (dev->base != axi_rx[c].adc_init.base)
			continue;

		*sampling_freq_hz = axi_rx[c].rate;
		return 0;
	}

	return -ENODEV;
}

/* spiSettings comes from Nevis_profile.h */
struct adi_adrv910x_SpiSettings *adrv910x_spi_settings_get(void)
{
	return &spiSettings;
}

static int32_t adrv910x_dev_clk_recalc_rate(struct no_os_clk_desc *desc,
		uint64_t *rate)
{
	*rate = 38400000;

	return 0;
}

static int32_t adrv910x_dev_clk_set_rate(struct no_os_clk_desc *desc,
		uint64_t rate)
{
	// Do nothing
	return 0;
}

static int32_t adrv910x_dev_clk_round_rate(struct no_os_clk_desc *desc,
		uint64_t rate,
		uint64_t *rounded_rate)
{
	pr_debug("%s: Rate %lu Hz", __func__, rate);

	*rounded_rate = rate;

	return 0;
}

static const struct no_os_clk_platform_ops adrv910x_dev_clk_ops = {
	.clk_round_rate = &adrv910x_dev_clk_round_rate,
	.clk_set_rate = &adrv910x_dev_clk_set_rate,
	.clk_recalc_rate = &adrv910x_dev_clk_recalc_rate,
};

/* AGC settings of the use case, previously hardcoded in adrv910x_init() */
static const adi_adrv910x_GainControlCfg_t agc_uc5 = {
	.peakWaitTime = 4,
	.maxGainIndex = 255,
	.minGainIndex = 187,
	.gainUpdateCounter = 600,
	.attackDelay_us = 10,
	.slowLoopSettlingDelay = 16,
	.lowThreshPreventGainInc = false,
	.changeGainIfThreshHigh = 3,
	.agcMode = ADI_ADRV910X_RX_GAIN_CONTROL_DETECTION_MODE_PEAK,
	.resetOnRxon = false,
	.resetOnRxonGainIndex = 255,
	.enableSyncPulseForGainCounter = false,
	.enableFastRecoveryLoop = false,
	.power = {
		.powerEnableMeasurement = true,
		.underRangeHighPowerThresh = 10,
		.underRangeLowPowerThresh = 4,
		.underRangeHighPowerGainStepRecovery = 2,
		.underRangeLowPowerGainStepRecovery = 4,
		.powerMeasurementDuration = 10,
		.powerMeasurementDelay = 2,
		.rxTddPowerMeasDuration = 0,
		.rxTddPowerMeasDelay = 0,
		.overRangeHighPowerThresh = 0,
		.overRangeLowPowerThresh = 7,
		.overRangeHighPowerGainStepAttack = 4,
		.overRangeLowPowerGainStepAttack = 4,
		.feedback_inner_high_inner_low = ADI_ADRV910X_GPIO_PIN_CRUMB_UNASSIGNED,
		.feedback_apd_high_apd_low = ADI_ADRV910X_GPIO_PIN_CRUMB_UNASSIGNED
	},
	.peak = {
		.agcUnderRangeLowInterval = 50,
		.agcUnderRangeMidInterval = 2,
		.agcUnderRangeHighInterval = 4,
		.apdHighThresh = 19,
		.apdLowThresh = 12,
		.apdUpperThreshPeakExceededCount = 6,
		.apdLowerThreshPeakExceededCount = 3,
		.apdGainStepAttack = 2,
		.apdGainStepRecovery = 2,
		.enableHbOverload = true,
		.hbOverloadDurationCount = 1,
		.hbOverloadThreshCount = 1,
		.hbHighThresh = 8208,
		.hbUnderRangeLowThresh = 2911,
		.hbUnderRangeMidThresh = 4112,
		.hbUnderRangeHighThresh = 5810,
		.hbUpperThreshPeakExceededCount = 6,
		.hbUnderRangeHighThreshExceededCount = 3,
		.hbGainStepHighRecovery = 2,
		.hbGainStepLowRecovery = 6,
		.hbGainStepMidRecovery = 4,
		.hbGainStepAttack = 2,
		.hbOverloadPowerMode = 0,
		.hbUnderRangeMidThreshExceededCount = 3,
		.hbUnderRangeLowThreshExceededCount = 3,
		.feedback_apd_low_hb_low = ADI_ADRV910X_GPIO_PIN_CRUMB_UNASSIGNED,
		.feedback_apd_high_hb_high = ADI_ADRV910X_GPIO_PIN_CRUMB_UNASSIGNED
	},
	.extLna = {
		.settlingDelay = 0
	},
	.rxQecFreezeEnable = false,
	.gpioFreezePin = ADI_ADRV910X_GPIO_UNASSIGNED
};

struct axi_adc **adrv910x_rx_adc(struct adrv910x_rf_phy *phy, uint32_t port)
{
	return port == ADRV910X_RX1 ? &phy->rx1_adc : &phy->rx2_adc;
}

struct axi_dmac **adrv910x_rx_dmac(struct adrv910x_rf_phy *phy, uint32_t port)
{
	return port == ADRV910X_RX1 ? &phy->rx1_dmac : &phy->rx2_dmac;
}

/* Referenced by the driver after adrv910x_common_init() returns */
static struct adrv910x_init_param adrv910x_init_par;

void adrv910x_common_remove(struct adrv910x_rf_phy *phy)
{
	uint32_t c;

	for (c = 0; c < ADRV910X_RX_MAX; c++) {
		if (*adrv910x_rx_dmac(phy, c))
			axi_dmac_remove(*adrv910x_rx_dmac(phy, c));
		if (*adrv910x_rx_adc(phy, c))
			axi_adc_remove(*adrv910x_rx_adc(phy, c));
	}
	if (phy->tx1_dmac)
		axi_dmac_remove(phy->tx1_dmac);
	if (phy->tx1_dac)
		axi_dac_remove(phy->tx1_dac);

	adrv910x_remove(phy);

	if (adrv910x_init_par.dev_clk) {
		no_os_clk_remove(adrv910x_init_par.dev_clk);
		adrv910x_init_par.dev_clk = NULL;
	}
}

int adrv910x_common_init(struct adrv910x_rf_phy *phy)
{
	/*
	 * These are referenced by the driver after this function returns, so
	 * they must outlive it.
	 */
	static adi_adrv910x_Device_t adrv910x_device;
	static struct no_os_clk_init_param clk_init;
	uint32_t c;
	int ret;

	memset(&adrv910x_init_par, 0, sizeof(adrv910x_init_par));
	memset(&adrv910x_device, 0, sizeof(adrv910x_device));
	memset(&clk_init, 0, sizeof(clk_init));

	printf("Hello\nStarting ADRV910x initialization...\n");
	printf("Built on %s %s\n", __DATE__, __TIME__);
	phy->adrv910x = &adrv910x_device;
	phy->adrv910x->common.devHalInfo = &phy->hal;

	/* Initialize dev_clk component */
	clk_init.name = "adrv910x_ext_refclk";
	clk_init.hw_ch_num = 1;
	clk_init.platform_ops = &adrv910x_dev_clk_ops;
	clk_init.dev_desc = phy;

	ret = no_os_clk_init(&adrv910x_init_par.dev_clk, &clk_init);
	if (ret) {
		pr_err("Failed to create descriptor for dev_clk.\n");
		return ret;
	}

	/* Configure initialization parameters */
	adrv910x_init_par.dev_clk_frequency_hz = 38400000; /* 38.4 MHz */
	adrv910x_init_par.clk_out_divisor = ADI_ADRV910X_DEVICECLOCKDIVISOR_BYPASS;
	adrv910x_init_par.reset_gpio_init = NULL; /* GPIO initialized by platform */
	adrv910x_init_par.spi = NULL; /* SPI will be initialized by HAL */
	adrv910x_init_par.pfbuf = pfirBuffer;
	adrv910x_init_par.rx_gain_table = gainTableRows_RX_1_CORRECTION_TABLE;
	adrv910x_init_par.tx_atten_table = attenTableRows;
	/*
	 * Use case settings: the profile header has a single carrier, named
	 * carrier_RX_1 by the tool that generates it, and RX and TX share the
	 * LO, so all ports get it. The driver only uses the ones the profile
	 * enables: RX1 and TX in the LVDS profile, RX2 and the narrowband TX
	 * in the CMOS one.
	 */
	adrv910x_init_par.rx_carrier_hz[ADRV910X_RX1] =
		carrier_RX_1.carrierFrequency_Hz;
	adrv910x_init_par.rx_carrier_hz[ADRV910X_RX2] =
		carrier_RX_1.carrierFrequency_Hz;
	adrv910x_init_par.tx_carrier_hz = carrier_RX_1.carrierFrequency_Hz;
	/*
	 * AGC of the CMOS use case, where RX2 is the RX port. RX1, used by the
	 * LVDS profile, gets the default AGC settings of the driver.
	 */
	adrv910x_init_par.rx_agc[ADRV910X_RX2] = &agc_uc5;
	adrv910x_init_par.device_profile = &profile_PS1;
	/* Images linked in by adrv910x_add_firmware() */
	adrv910x_init_par.arm_binary_ptr = ADRV910X_FW_START(arm_fw_bin);
	adrv910x_init_par.arm_binary_size = ADRV910X_FW_SIZE(arm_fw_bin);
	adrv910x_init_par.stream_binary_ptr = ADRV910X_FW_START(stream_bin);
	adrv910x_init_par.stream_binary_size = ADRV910X_FW_SIZE(stream_bin);

	/*
	 * Allocate the ADC/DAC cores and assign them to the phy. The driver
	 * configures them in adrv910x_init().
	 */
	for (c = 0; c < ADRV910X_RX_MAX; c++) {
		ret = axi_adc_init_begin(adrv910x_rx_adc(phy, c),
					 &axi_rx[c].adc_init);
		if (ret) {
			printf("axi_adc_init_begin() failed with status %d\n",
			       ret);
			goto error;
		}
	}

	ret = axi_dac_init_begin(&phy->tx1_dac, &axi_tx.dac_init);
	if (ret) {
		printf("axi_dac_init_begin() failed with status %d\n", ret);
		goto error;
	}

	/* Initialize the device from the init parameters */
	ret = adrv910x_init(phy, &adrv910x_init_par);
	if (ret) {
		pr_err("Device initialization failed: %d\n", ret);
		goto error;
	}

	printf("ADRV910x initialization completed successfully!\n");

	/*
	 * The enable pins are not driven by this application, so every port
	 * the profile enables, RX and TX, is controlled over SPI and moved to
	 * RF enabled. The AXI cores have no clock otherwise.
	 */
	for (c = 0; c < ADRV910X_CHAN_MAX; c++) {
		if (!phy->channels[c]->enabled)
			continue;

		ret = adrv910x_port_en_mode_set(phy, c, ADI_ADRV910X_SPI_MODE);
		if (ret) {
			printf("port %lu: SPI enable mode failed: %d\n",
			       (unsigned long)c, ret);
			goto error;
		}

		ret = adrv910x_ensm_mode_set(phy, c,
					     ADI_ADRV910X_CHANNEL_RF_ENABLED);
		if (ret) {
			printf("port %lu: move to rf_enabled failed: %d\n",
			       (unsigned long)c, ret);
			goto error;
		}
	}

	/*
	 * Report the state and the carrier every port ended up with: in TDD
	 * the device might not keep RX and TX RF enabled at the same time, and
	 * ports sharing an LO must have the same carrier.
	 */
	for (c = 0; c < ADRV910X_CHAN_MAX; c++) {
		adi_adrv910x_ChannelState_e state;
		uint64_t carrier_hz;

		if (!phy->channels[c]->enabled)
			continue;

		ret = adrv910x_ensm_mode_get(phy, c, &state);
		if (ret) {
			printf("port %lu: state read failed: %d\n",
			       (unsigned long)c, ret);
			goto error;
		}

		ret = adrv910x_carrier_freq_get(phy, c, &carrier_hz);
		if (ret) {
			printf("port %lu: carrier read failed: %d\n",
			       (unsigned long)c, ret);
			goto error;
		}

		printf("%s: state %d (%s), carrier %lu Hz, LO %d\n",
		       c == ADRV910X_TX ? "TX" : (c ? "RX2" : "RX1"), state,
		       state == ADI_ADRV910X_CHANNEL_RF_ENABLED ?
		       "rf_enabled" : "not rf_enabled",
		       (unsigned long)carrier_hz, phy->channels[c]->lo);
	}

	/* Finalize the ADC/DAC cores initialization and init their DMAs */
	for (c = 0; c < ADRV910X_RX_MAX; c++) {
		if (!phy->channels[c]->enabled)
			continue;

		ret = axi_adc_init_finish(*adrv910x_rx_adc(phy, c));
		if (ret) {
			printf("axi_adc_init_finish() failed with status %d\n",
			       ret);
			goto error;
		}

		ret = axi_dmac_init(adrv910x_rx_dmac(phy, c),
				    &axi_rx[c].dmac_init);
		if (ret) {
			printf("axi_dmac_init() failed with status %d\n", ret);
			goto error;
		}

		axi_rx[c].rate = phy->channels[c]->rate;
		printf("%s: ready for capture at %lu Hz\n",
		       axi_rx[c].adc_init.name, (unsigned long)axi_rx[c].rate);
	}

	printf("TX: %s by the profile\n",
	       phy->channels[ADRV910X_TX]->enabled ? "enabled" : "not enabled");

	if (phy->channels[ADRV910X_TX]->enabled) {
		ret = axi_dac_init_finish(phy->tx1_dac);
		if (ret) {
			printf("axi_dac_init_finish() failed with status %d\n",
			       ret);
			goto error;
		}

		/*
		 * The DDS runs at the sample rate of the port, not at the
		 * interface clock axi_dac_init_finish() measured, so that is
		 * what its frequencies must be computed against.
		 */
		phy->tx1_dac->clock_hz = phy->channels[ADRV910X_TX]->rate;

		/* Apply the data source of tx_dac_channels: the DDS tone */
		axi_dac_data_setup(phy->tx1_dac);

		ret = axi_dmac_init(&phy->tx1_dmac, &axi_tx.dmac_init);
		if (ret) {
			printf("axi_dmac_init() failed with status %d\n", ret);
			goto error;
		}

		axi_tx.rate = phy->channels[ADRV910X_TX]->rate;
		printf("%s: ready for transmit at %lu Hz\n",
		       axi_tx.dac_init.name, (unsigned long)axi_tx.rate);
	}

	return 0;

error:
	printf("Stopped with status %d\n", ret);
	adrv910x_common_remove(phy);

	return ret;
}
