/***************************************************************************//**
 *   @file   axi_jesd204_rx.h
 *   @brief  Driver for the Analog Devices AXI-JESD204-RX peripheral.
 *   @author DBogdan (dragos.bogdan@analog.com)
********************************************************************************
 * Copyright (c) 2018-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef AXI_JESD204_RX_H_
#define AXI_JESD204_RX_H_

#include <stdint.h>
#include <stdbool.h>
#include "jesd204.h"
#include "no_os_clk.h"
#include "no_os_gpio.h"

struct axi_clkgen;

struct jesd204_rx_config {
	uint8_t octets_per_frame;
	uint16_t frames_per_multiframe;
	uint8_t subclass_version;
};

#ifdef CONFIG_CAPI_XCVR
struct capi_xcvr_handle;
#endif

/**
 * @struct jesd204_rx
 * @brief JESD204B/C Receive Peripheral Device Structure.
 */
struct axi_jesd204_rx {
	/** Device Name */
	const char *name;
	/** Base address */
	uint32_t base;
	/** Version of the Peripheral */
	uint32_t version;
	/* Number of lanes of the peripheral */
	uint32_t num_lanes;
	/** Data path width */
	uint32_t data_path_width;
	/** TPL data path width */
	uint32_t tpl_data_path_width;
	/** Rx coniguration */
	struct jesd204_rx_config config;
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
 * @struct jesd204_rx_init
 * @brief JESD204B/C Receive Peripheral Initialization Structure.
 */
struct jesd204_rx_init {
	/** Device Name */
	const char *name;
	/** Base address */
	uint32_t base;
	/** Number of octets per frame (F) */
	uint8_t octets_per_frame;
	/** Number of frames per multi-frame (K) */
	uint16_t frames_per_multiframe;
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

/** JESD204 RX Lane Clock Enable */
int32_t axi_jesd204_rx_lane_clk_enable(struct axi_jesd204_rx *jesd);
/** JESD204 RX Lane Clock Disable */
int32_t axi_jesd204_rx_lane_clk_disable(struct axi_jesd204_rx *jesd);
/** JESD204 RX Status Read (link-level status; also per-lane info for every
 *  lane when JESD204_DUMP_LANE_STATUS is defined) */
uint32_t axi_jesd204_rx_status_read(struct axi_jesd204_rx *jesd);
/** JESD204 RX Lane Info read */
int32_t axi_jesd204_rx_laneinfo_read(struct axi_jesd204_rx *jesd,
				     uint32_t lane);
/** JESD204 RX Lane Status check (true if the lane is desynced) */
bool axi_jesd204_rx_check_lane_status(struct axi_jesd204_rx *jesd,
				      uint32_t lane);
/** JESD204 RX Watchdog */
int32_t axi_jesd204_rx_watchdog(struct axi_jesd204_rx *jesd);
/** Device initialization */
int32_t axi_jesd204_rx_init_legacy(struct axi_jesd204_rx **jesd204,
				   const struct jesd204_rx_init *init);
/** Device initialization, JESD FSM ON */
int32_t axi_jesd204_rx_init(struct axi_jesd204_rx **jesd204,
			    const struct jesd204_rx_init *init);
/** Resources Deallocation */
int32_t axi_jesd204_rx_remove(struct axi_jesd204_rx *jesd);
#endif
