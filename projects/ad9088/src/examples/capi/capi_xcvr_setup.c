/***************************************************************************//**
 *   @file   capi_xcvr_setup.c
 *   @brief  CAPI transceiver setup shared by the ad9088 CAPI examples
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "capi_xcvr_setup.h"
#include "altera_capi_xcvr_gts.h"
#include "common_data.h"
#include "parameters.h"
#include "no_os_print_log.h"

/*
 * One GTS PHY per direction. The refclk-ready lines are bits of sys_gpio_out
 * (the same PIO as the AD9084 resetb); the backend sets them with a
 * read-modify-write, so the no-OS GPIO driver keeps owning the other bits.
 */
static struct capi_xcvr_altera_gts_config rx_gts_cfg = {
	.xcvr_base = RX_XCVR_BASEADDR,
	.gts_pll_base = GTS_PLL_RX_BASEADDR,
	.refclk_pio_base = GPIO_BASEADDR,
	.refclk_pio_bit = GPIO_REFCLK_READY_RX - GPIO_OFFSET,
};

static struct capi_xcvr_altera_gts_config tx_gts_cfg = {
	.xcvr_base = TX_XCVR_BASEADDR,
	.gts_pll_base = GTS_PLL_TX_BASEADDR,
	.refclk_pio_base = GPIO_BASEADDR,
	.refclk_pio_bit = GPIO_REFCLK_READY_TX - GPIO_OFFSET,
};

static const struct capi_xcvr_config rx_xcvr_cfg = {
	.ops = &capi_xcvr_altera_gts_ops,
	.name = "rx_gts",
	.extra = &rx_gts_cfg,
};

static const struct capi_xcvr_config tx_xcvr_cfg = {
	.ops = &capi_xcvr_altera_gts_ops,
	.name = "tx_gts",
	.extra = &tx_gts_cfg,
};

int capi_example_xcvr_init(struct capi_xcvr_handle **rx_xcvr,
			   struct capi_xcvr_handle **tx_xcvr)
{
	int ret;

	*rx_xcvr = NULL;
	*tx_xcvr = NULL;

	ret = capi_xcvr_init(rx_xcvr, &rx_xcvr_cfg);
	if (ret) {
		pr_err("RX CAPI transceiver init failed (%d)\n", ret);
		return ret;
	}

	ret = capi_xcvr_init(tx_xcvr, &tx_xcvr_cfg);
	if (ret) {
		pr_err("TX CAPI transceiver init failed (%d)\n", ret);
		capi_xcvr_deinit(rx_xcvr);
		return ret;
	}

	/* Through CAPI only: the direct GTS path sees no GPIO and no bases. */
	rx_jesd204_ip.xcvr = *rx_xcvr;
	rx_jesd204_ip.refclk_ready = NULL;
	rx_jesd204_ip.gts_pll_base = 0;
	rx_jesd204_ip.xcvr_base = 0;

	tx_jesd204_ip.xcvr = *tx_xcvr;
	tx_jesd204_ip.refclk_ready = NULL;
	tx_jesd204_ip.gts_pll_base = 0;
	tx_jesd204_ip.xcvr_base = 0;

	return 0;
}

void capi_example_xcvr_remove(struct capi_xcvr_handle *rx_xcvr,
			      struct capi_xcvr_handle *tx_xcvr)
{
	if (tx_xcvr)
		capi_xcvr_deinit(&tx_xcvr);
	if (rx_xcvr)
		capi_xcvr_deinit(&rx_xcvr);
}
