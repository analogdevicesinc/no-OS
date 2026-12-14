/***************************************************************************//**
 *   @file   axi_jesd204_capi_xcvr.h
 *   @brief  JESD204 link-core transceiver bring-up through CAPI
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 * SPDX short identifier: BSD-1-Clause
*******************************************************************************/

#ifndef AXI_JESD204_CAPI_XCVR_H_
#define AXI_JESD204_CAPI_XCVR_H_

#include <errno.h>
#include "capi_xcvr.h"
#include "no_os_print_log.h"

/* Same window the Intel GTS ready poll uses (altera_gts_xcvr.h). */
#define AXI_JESD204_XCVR_READY_TIMEOUT_MS	1000

/**
 * @brief Gate on the reference clock of a CAPI transceiver.
 * @param name - Link core name, for the log line.
 * @param xcvr - CAPI transceiver handle.
 * @return 0 on success (or if the transceiver has no such step), negative
 * error code otherwise.
 */
static inline int axi_jesd204_xcvr_refclk(const char *name,
		struct capi_xcvr_handle *xcvr)
{
	int ret;

	ret = capi_xcvr_refclk_enable(xcvr);
	if (ret == -ENOTSUP)
		return 0;
	if (ret)
		pr_err("%s: transceiver refclk enable failed (%d)\n", name, ret);

	return ret;
}

/**
 * @brief Release a CAPI transceiver from reset and wait for it to be ready.
 * @param name - Link core name, for the log line.
 * @param xcvr - CAPI transceiver handle.
 * @return 0 on success, negative error code otherwise.
 * A ready timeout is not fatal: some PHYs (Intel GTS RX) only report ready
 * once data arrives on the lanes, and the JESD204 state machine is what
 * finally judges the link.
 */
static inline int axi_jesd204_xcvr_release(const char *name,
		struct capi_xcvr_handle *xcvr)
{
	int ret;

	ret = capi_xcvr_reset(xcvr);
	if (ret) {
		pr_err("%s: transceiver reset failed (%d)\n", name, ret);
		return ret;
	}

	ret = capi_xcvr_wait_ready(xcvr, AXI_JESD204_XCVR_READY_TIMEOUT_MS);
	if (ret) {
		pr_debug("%s: transceiver not ready yet (%d)\n", name, ret);
	}

	return 0;
}
#endif /* AXI_JESD204_CAPI_XCVR_H_ */
