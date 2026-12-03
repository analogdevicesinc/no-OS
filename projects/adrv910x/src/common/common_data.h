/***************************************************************************//**
 *   @file   adrv910x/src/common/common_data.h
 *   @brief  Defines common data to be used by adrv910x examples.
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2020-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include <stdint.h>

#include "platform_includes.h"
#include "no_os_clk.h"

#include "axi_adc_core.h"
#include "axi_dac_core.h"
#include "axi_dmac.h"

#include "adi_adrv910x_types.h"
#include "adi_adrv910x.h"
#include "adrv910x.h"

/* Bytes of one capture: ADC_BUFFER_SAMPLES 16 bit I/Q pairs */
#define ADC_BUFFER_SIZE	(ADC_BUFFER_SAMPLES * ADRV910X_I_Q_CHANNELS * \
			 sizeof(uint16_t))

/*
 * Init parameters of the AXI cores of one RX port. The cores themselves are
 * part of struct adrv910x_rf_phy.
 */
struct adrv910x_axi_rx {
	struct axi_adc_init adc_init;
	struct axi_dmac_init dmac_init;
	uint32_t rate;
};

/* Init parameters of the AXI cores of the TX port */
struct adrv910x_axi_tx {
	struct axi_dac_init dac_init;
	struct axi_dmac_init dmac_init;
	uint32_t rate;
};

extern struct adrv910x_axi_rx axi_rx[ADRV910X_RX_MAX];
extern struct adrv910x_axi_tx axi_tx;

/* The AXI cores of an RX port, kept in the phy */
struct axi_adc **adrv910x_rx_adc(struct adrv910x_rf_phy *phy, uint32_t port);
struct axi_dmac **adrv910x_rx_dmac(struct adrv910x_rf_phy *phy, uint32_t port);

/* Sampling frequency of an RX port, looked up by the base address of its ADC */
int get_sampling_frequency(struct axi_adc *dev, uint32_t chan,
			   uint64_t *sampling_freq_hz);

/*
 * Initialize the device and the AXI cores: load the profile and the firmware,
 * move every enabled port to RF enabled and set up the ADC/DAC cores and their
 * DMAs. On failure everything allocated so far is released.
 */
int adrv910x_common_init(struct adrv910x_rf_phy *phy);

/* Release the AXI cores and DMAs held by the phy */
void adrv910x_common_remove(struct adrv910x_rf_phy *phy);

/* Entry point of the example selected at configure time */
int example_main(void);

#endif /* COMMON_DATA_H_ */
