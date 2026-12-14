/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera Agilex 5 GTS transceiver backend for CAPI.
 *
 * Drives the transceiver control that the ADI Intel JESD204 HDL wraps around
 * each GTS PHY:
 * - the refclk-ready line, an output-PIO bit that lets the HDL refclk state
 *   machine gate the GTS reference clock on;
 * - the GTS PLL reconfiguration window, whose refclk-buffer request is set
 *   once the clock is up;
 * - the axi_xcvr control core (the link_management window), whose RESETN
 *   register releases the PHY and whose STATUS register reports ready.
 *
 * The lane rate is fixed when the GTS IP is generated, so set_lane_rate
 * returns -ENOTSUP.
 */

#ifndef ALTERA_CAPI_XCVR_GTS_H_
#define ALTERA_CAPI_XCVR_GTS_H_

#include <stdint.h>
#include <capi_xcvr.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Altera GTS transceiver configuration, passed via config->extra.
 */
struct capi_xcvr_altera_gts_config {
	/** Base of the axi_xcvr control core (link_management window). */
	uintptr_t xcvr_base;
	/** Base of the GTS PLL reconfiguration window; 0 if not used. */
	uintptr_t gts_pll_base;
	/**
	 * Base of the output PIO carrying the refclk-ready line; 0 if not used.
	 * The bit is set with a read-modify-write of the PIO data register, so
	 * other drivers may own the remaining bits of the same PIO.
	 */
	uintptr_t refclk_pio_base;
	/** Bit of the refclk-ready line in that PIO (0-31). */
	uint8_t refclk_pio_bit;
};

extern const struct capi_xcvr_ops capi_xcvr_altera_gts_ops;

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_XCVR_GTS_H_ */
