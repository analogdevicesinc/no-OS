/***************************************************************************//**
 *   @file   capi_xcvr_setup.h
 *   @brief  CAPI transceiver setup for the AD9082 (VPK180) CAPI examples.
 *   @author Analog Devices, Inc.
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef CAPI_XCVR_SETUP_H_
#define CAPI_XCVR_SETUP_H_

#include "capi_xcvr.h"

/* Transceiver handles app_jesd_init() passes to the JESD204 link cores. */
extern struct capi_xcvr_handle *app_tx_xcvr;
extern struct capi_xcvr_handle *app_rx_xcvr;

/* Create the TX and RX transceiver handles; call before app_jesd_init(). */
int app_capi_xcvr_init(void);

/* Release the handles and their GPIO port; call after the link cores. */
void app_capi_xcvr_remove(void);

#endif /* CAPI_XCVR_SETUP_H_ */
