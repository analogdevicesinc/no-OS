/***************************************************************************//**
 *   @file   capi_xcvr_setup.h
 *   @brief  CAPI transceiver setup shared by the ad9088 CAPI examples
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef CAPI_XCVR_SETUP_H_
#define CAPI_XCVR_SETUP_H_

#include "capi_xcvr.h"

/**
 * @brief Create the RX and TX CAPI transceivers and hand them to the JESD204
 *        link cores.
 *
 * Fills rx_jesd204_ip.xcvr and tx_jesd204_ip.xcvr and clears the direct GTS
 * fields of both, so the link cores bring the transceivers up through CAPI
 * only. Call before axi_jesd204_{rx,tx}_init().
 *
 * @param rx_xcvr - RX transceiver handle (output).
 * @param tx_xcvr - TX transceiver handle (output).
 * @return 0 on success, negative error code otherwise.
 */
int capi_example_xcvr_init(struct capi_xcvr_handle **rx_xcvr,
			   struct capi_xcvr_handle **tx_xcvr);

/**
 * @brief Free the transceivers created by capi_example_xcvr_init().
 * @param rx_xcvr - RX transceiver handle.
 * @param tx_xcvr - TX transceiver handle.
 */
void capi_example_xcvr_remove(struct capi_xcvr_handle *rx_xcvr,
			      struct capi_xcvr_handle *tx_xcvr);

#endif /* CAPI_XCVR_SETUP_H_ */
