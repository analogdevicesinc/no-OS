/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief AMD GT transceiver backend for CAPI, reset through GPIO lines.
 */

#ifndef XILINX_CAPI_XCVR_GT_H_
#define XILINX_CAPI_XCVR_GT_H_

#include <capi_gpio.h>
#include <capi_xcvr.h>

/**
 * @brief Configuration for one GT reset group (one JESD204 link direction).
 *
 * Set as capi_xcvr_config.extra. The pins must belong to CAPI GPIO ports
 * that are already initialized; the backend sets their directions. The
 * backend must be the only writer of the reset pins' port, since a CAPI GPIO
 * port may keep its own copy of the output levels.
 */
struct capi_xcvr_xilinx_gt_config {
	/** PLL reset output, pulsed by refclk_enable */
	struct capi_gpio_pin pll_reset;
	/** Datapath reset output, pulsed by reset */
	struct capi_gpio_pin dp_reset;
	/** Reset-done input, polled after each pulse */
	struct capi_gpio_pin reset_done;
};

/** AMD GT (GPIO reset) transceiver operations. */
extern const struct capi_xcvr_ops capi_xcvr_xilinx_gt_ops;

#endif /* XILINX_CAPI_XCVR_GT_H_ */
