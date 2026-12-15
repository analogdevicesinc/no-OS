/***************************************************************************//**
 *   @file   capi_xcvr_setup.c
 *   @brief  CAPI transceiver setup for the AD9082 (VPK180) CAPI examples.
 *
 *           The GT reset lines are AXI GPIO pins 32-39, which is channel 2 of
 *           the dual-channel core; the MxFE reset and the other no-OS GPIO
 *           users are on channel 1. A CAPI GPIO port owns channel 2 and the
 *           GT backend drives the resets through it, in place of the
 *           gt_reset_* GPIOs the other examples hand to the link cores.
 *   @author Analog Devices, Inc.
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "capi_xcvr_setup.h"
#include "parameters.h"

#include <stddef.h>

#include "capi_gpio.h"
#include "xilinx_capi_gpio.h"
#include "xilinx_capi_xcvr_gt.h"

/* Channel-2 bit of an AXI GPIO pin number (pins 32-63 are channel 2). */
#define GT_BIT(pin)		((pin) - GPIO_OFFSET - 32)
#define GT_PORT_NUM_PINS	8

struct capi_xcvr_handle *app_tx_xcvr;
struct capi_xcvr_handle *app_rx_xcvr;

static struct capi_gpio_port_handle *gt_port;

/**
 * @brief Create the TX and RX transceiver handles.
 * @return 0 on success, negative error code otherwise.
 */
int app_capi_xcvr_init(void)
{
	struct capi_gpio_xilinx_pl_config port_extra = {
		.channel = 2,
	};
	struct capi_gpio_port_config port_config = {
		.ops = &capi_gpio_xilinx_pl_ops,
		.identifier = XPAR_XGPIO_0_BASEADDR,
		.num_pins = GT_PORT_NUM_PINS,
		.extra = &port_extra,
	};
	struct capi_xcvr_xilinx_gt_config tx_gt = {
		.pll_reset = { .number = GT_BIT(TX_GT_PLL_RESET) },
		.dp_reset = { .number = GT_BIT(TX_GT_DP_RESET) },
		.reset_done = { .number = GT_BIT(TX_GT_RESET_DONE) },
	};
	struct capi_xcvr_xilinx_gt_config rx_gt = {
		.pll_reset = { .number = GT_BIT(RX_GT_PLL_RESET) },
		.dp_reset = { .number = GT_BIT(RX_GT_DP_RESET) },
		.reset_done = { .number = GT_BIT(RX_GT_RESET_DONE) },
	};
	struct capi_xcvr_config tx_config = {
		.ops = &capi_xcvr_xilinx_gt_ops,
		.name = "tx_gt",
		.extra = &tx_gt,
	};
	struct capi_xcvr_config rx_config = {
		.ops = &capi_xcvr_xilinx_gt_ops,
		.name = "rx_gt",
		.extra = &rx_gt,
	};
	int ret;

	ret = capi_gpio_port_init(&gt_port, &port_config);
	if (ret)
		return ret;

	tx_gt.pll_reset.port_handle = gt_port;
	tx_gt.dp_reset.port_handle = gt_port;
	tx_gt.reset_done.port_handle = gt_port;
	rx_gt.pll_reset.port_handle = gt_port;
	rx_gt.dp_reset.port_handle = gt_port;
	rx_gt.reset_done.port_handle = gt_port;

	ret = capi_xcvr_init(&app_tx_xcvr, &tx_config);
	if (ret)
		goto err_port;

	ret = capi_xcvr_init(&app_rx_xcvr, &rx_config);
	if (ret)
		goto err_tx;

	return 0;

err_tx:
	capi_xcvr_deinit(&app_tx_xcvr);
	app_tx_xcvr = NULL;
err_port:
	capi_gpio_port_deinit(&gt_port);

	return ret;
}

/**
 * @brief Release the transceiver handles and their GPIO port.
 */
void app_capi_xcvr_remove(void)
{
	if (app_rx_xcvr)
		capi_xcvr_deinit(&app_rx_xcvr);
	if (app_tx_xcvr)
		capi_xcvr_deinit(&app_tx_xcvr);
	app_rx_xcvr = NULL;
	app_tx_xcvr = NULL;

	if (gt_port)
		capi_gpio_port_deinit(&gt_port);
}
