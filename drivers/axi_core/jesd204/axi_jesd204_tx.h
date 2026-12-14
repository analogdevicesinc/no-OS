/***************************************************************************//**
 *   @file   axi_jesd204_tx.h
 *   @brief  Driver for the Analog Devices AXI-JESD204-TX peripheral.
 *   @author DBogdan (dragos.bogdan@analog.com)
********************************************************************************
 * Copyright (c) 2018-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef AXI_JESD204_TX_H_
#define AXI_JESD204_TX_H_

#include <stdint.h>
#include <stdbool.h>
#include "jesd204.h"
#include "no_os_clk.h"
#include "no_os_gpio.h"

struct axi_clkgen;

struct jesd204_tx_config {
	uint8_t device_id;
	uint8_t bank_id;
	uint8_t lane_id;
	uint8_t lanes_per_device;
	uint8_t octets_per_frame;
	uint16_t frames_per_multiframe;
	uint8_t converters_per_device;
	uint8_t resolution;
	uint8_t bits_per_sample;
	uint8_t samples_per_frame;
	uint8_t jesd_version;
	uint8_t subclass_version;
	uint8_t control_bits_per_sample;
	uint32_t version;
	bool enable_scrambling;
	bool high_density;
};

#ifdef CONFIG_CAPI_XCVR
struct capi_xcvr_handle;
#endif

/**
 * @struct jesd204_tx
 * @brief JESD204B/C Transmit Peripheral Device Structure.
 */
struct axi_jesd204_tx {
	/** Device Name */
	const char *name;
	/** Base address */
	uint32_t base;
	/** Number of lanes */
	uint32_t num_lanes;
	/** Data path width */
	uint32_t data_path_width;
	/** TPL data path width */
	uint32_t tpl_data_path_width;
	/** Tx coniguration */
	struct jesd204_tx_config config;
	/** Device Clock in KHz */
	uint32_t device_clk_khz;
	/** Lane Clock in KHz */
	uint32_t lane_clk_khz;
	/** Selected Encoder */
	enum jesd204_encoder encoder;
	/** Lane Clock */
	struct no_os_clk_desc *lane_clk;
	/** Optional device-clock generator. When set, the link FSM trims it
	 *  to the per-path device clock (link_rate * data_path_width /
	 *  tpl_data_path_width), like Linux; NULL leaves it unchanged. */
	struct axi_clkgen *device_clkgen;
	/** JESD204 FSM device */
	struct jesd204_dev *jdev;
	/** Optional GT reset GPIOs (Versal) */
	struct no_os_gpio_desc *gt_reset_pll;
	struct no_os_gpio_desc *gt_reset_dp;
	struct no_os_gpio_desc *gt_reset_done;
#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	/** Optional Intel GTS refclk-ready GPIO */
	struct no_os_gpio_desc *refclk_ready;
	/** Optional Intel GTS PLL reconfiguration window base address */
	uint32_t gts_pll_base;
	/** Optional Intel axi_xcvr (link_management) window base address */
	uint32_t xcvr_base;
#endif
#ifdef CONFIG_CAPI_XCVR
	/** Optional CAPI transceiver; brought up at JESD204 link setup */
	struct capi_xcvr_handle *xcvr;
#endif
};

/**
 * @struct jesd204_tx_init
 * @brief JESD204B/C Transmit Peripheral Initialization Structure.
 */
struct jesd204_tx_init {
	/** Device Name */
	const char *name;
	/** Base address */
	uint32_t base;
	/** Number of octets per frame (F) */
	uint8_t octets_per_frame;
	/** Number of frames per multi-frame (K) */
	uint16_t frames_per_multiframe;
	/**  Number of converter per device (M) */
	uint8_t converters_per_device;
	/** Converter resolution (N) */
	uint8_t converter_resolution;
	/** Number of bits per sample (N') */
	uint8_t bits_per_sample;
	/** If specified the JESD204B link is configured for high density (HD) operation. */
	bool high_density;
	/**  Number of control bits per conversion sample (CS) */
	uint8_t control_bits_per_sample;
	/** The JESD204B subclass */
	uint8_t subclass;
	/** Device Clock in KHz for the JESD204 interface */
	uint32_t device_clk_khz;
	/** Lane Clock in KHz */
	uint32_t lane_clk_khz;
	/** Lane Clock */
	struct no_os_clk_desc *lane_clk;
	/** Optional GT reset GPIO init params (Versal) */
	struct no_os_gpio_init_param *gt_reset_pll;
	struct no_os_gpio_init_param *gt_reset_dp;
	struct no_os_gpio_init_param *gt_reset_done;
#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	/** Optional Intel GTS refclk-ready GPIO init param */
	struct no_os_gpio_init_param *refclk_ready;
	/** Optional Intel GTS PLL reconfiguration window base address */
	uint32_t gts_pll_base;
	/** Optional Intel axi_xcvr (link_management) window base address */
	uint32_t xcvr_base;
#endif
#ifdef CONFIG_CAPI_XCVR
	/** Optional CAPI transceiver; brought up at JESD204 link setup */
	struct capi_xcvr_handle *xcvr;
#endif
};

/** JESD204 TX Lane Clock Enable */
int32_t axi_jesd204_tx_lane_clk_enable(struct axi_jesd204_tx *jesd);
/** JESD204 TX Lane Clock Disable */
int32_t axi_jesd204_tx_lane_clk_disable(struct axi_jesd204_tx *jesd);
/** JESD204 TX Status Read */
uint32_t axi_jesd204_tx_status_read(struct axi_jesd204_tx *jesd);
/** Device initialization */
int32_t axi_jesd204_tx_init_legacy(struct axi_jesd204_tx **jesd204,
				   const struct jesd204_tx_init *init);
/** Device initialization, JED FSM ON */
int32_t axi_jesd204_tx_init(struct axi_jesd204_tx **jesd204,
			    const struct jesd204_tx_init *init);
/** Resources Deallocation */
int32_t axi_jesd204_tx_remove(struct axi_jesd204_tx *jesd);
#endif
