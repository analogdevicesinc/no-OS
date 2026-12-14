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

/* How long a transceiver gets to report ready after its release. */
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
/**
 * @brief Resolve and check the JESD204 states for the transceiver steps.
 * @param refclk_op - Requested refclk state; 0 selects @p def_refclk.
 * @param release_op - Requested release state; 0 selects @p def_release.
 * @param def_refclk - Default refclk state for this link direction.
 * @param def_release - Default release state for this link direction.
 * @return 0 on success, -EINVAL for an unsupported state.
 * Either step may come first: the transmit side of some converters needs
 * the transceiver released before its reference clock is enabled.
 */
static inline int axi_jesd204_xcvr_ops_init(enum jesd204_dev_op *refclk_op,
		enum jesd204_dev_op *release_op,
		enum jesd204_dev_op def_refclk,
		enum jesd204_dev_op def_release)
{
	enum jesd204_dev_op ops[2];
	int i;

	if (!*refclk_op)
		*refclk_op = def_refclk;
	if (!*release_op)
		*release_op = def_release;

	ops[0] = *refclk_op;
	ops[1] = *release_op;
	for (i = 0; i < 2; i++) {
		switch (ops[i]) {
		case JESD204_OP_LINK_PRE_SETUP:
		case JESD204_OP_LINK_SETUP:
		case JESD204_OP_CLOCKS_ENABLE:
		case JESD204_OP_LINK_ENABLE:
			break;
		default:
			return -EINVAL;
		}
	}

	return 0;
}

/**
 * @brief Run the transceiver steps due at a JESD204 state.
 * @param name - Link core name, for the log lines.
 * @param xcvr - CAPI transceiver handle, or NULL for none.
 * @param refclk_op - State at which to enable the reference clock.
 * @param release_op - State at which to release the transceiver.
 * @param op - State being handled now.
 * @return 0 on success (or if nothing is due), negative error code otherwise.
 */
static inline int axi_jesd204_xcvr_step(const char *name,
					struct capi_xcvr_handle *xcvr,
					enum jesd204_dev_op refclk_op,
					enum jesd204_dev_op release_op,
					enum jesd204_dev_op op)
{
	int ret;

	if (!xcvr)
		return 0;

	if (op == refclk_op) {
		ret = axi_jesd204_xcvr_refclk(name, xcvr);
		if (ret)
			return ret;
	}

	if (op == release_op)
		return axi_jesd204_xcvr_release(name, xcvr);

	return 0;
}
#endif /* AXI_JESD204_CAPI_XCVR_H_ */
