/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera Agilex 5 GTS transceiver backend for CAPI.
 *
 * Same sequence as the reference Linux driver (altera_adxcvr.c):
 * refclk_enable mirrors adxcvr_jesd204_link_setup(), reset and wait_ready
 * mirror adxcvr_finalize_lane_rate_change().
 *
 * The refclk-ready bit shares its PIO with other control lines (on the
 * AD9084-EBZ, the converter resetb), so it is set with a read-modify-write
 * rather than through a CAPI GPIO port, which would keep its own copy of the
 * PIO outputs and overwrite the other bits.
 */

#include <capi_xcvr.h>
#include <capi_alloc.h>
#include <capi_time.h>
#include <altera_capi_xcvr_gts.h>
#include <io.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* axi_xcvr control core registers (byte offsets). */
#define GTS_XCVR_REG_RESETN		0x0010
#define GTS_XCVR_RESETN			0x1U
#define GTS_XCVR_REG_STATUS		0x0014
#define GTS_XCVR_STATUS_READY		0x1U

/*
 * GTS PLL refclk-buffer request, reg 0x0e bits [23:16]. Written as a byte:
 * the rest of reg 0x0e carries state a 32-bit write would clobber. The
 * request bit clears itself, so it can't be read back to check it.
 */
#define GTS_PLL_REFCLK_REQ_BYTE		(0x0e * 4 + 2)

/* Time for the HDL refclk state machine to ack and the FPGA PLL to lock. */
#define GTS_REFCLK_SETTLE_MS		100
#define GTS_PLL_REQ_SETTLE_MS		10
#define GTS_RESET_PULSE_MS		1

#define ALTERA_PIO_DATA_OFFSET		0x0

static int capi_xcvr_altera_gts_init(struct capi_xcvr_handle **handle,
				     const struct capi_xcvr_config *config)
{
	const struct capi_xcvr_altera_gts_config *gcfg;
	struct capi_xcvr_altera_gts_config *priv;
	struct capi_xcvr_handle *h;
	bool alloc_handle;

	if (!handle || !config || !config->extra)
		return -EINVAL;

	gcfg = config->extra;
	if (!gcfg->xcvr_base || gcfg->refclk_pio_bit > 31)
		return -EINVAL;

	alloc_handle = (*handle == NULL);
	if (alloc_handle) {
		h = capi_malloc(sizeof(*h));
		if (!h)
			return -ENOMEM;
		memset(h, 0, sizeof(*h));
	} else {
		h = *handle;
	}

	priv = capi_malloc(sizeof(*priv));
	if (!priv) {
		if (alloc_handle)
			capi_free(h);
		return -ENOMEM;
	}
	memcpy(priv, gcfg, sizeof(*priv));

	h->init_allocated = alloc_handle;
	h->ops = config->ops;
	h->name = config->name ? config->name : "gts";
	h->priv = priv;
	*handle = h;

	return 0;
}

static int capi_xcvr_altera_gts_deinit(struct capi_xcvr_handle *handle)
{
	if (!handle)
		return -EINVAL;

	capi_free(handle->priv);
	handle->priv = NULL;
	if (handle->init_allocated)
		capi_free(handle);

	return 0;
}

static int capi_xcvr_altera_gts_refclk_enable(struct capi_xcvr_handle *handle)
{
	struct capi_xcvr_altera_gts_config *priv;
	uint32_t data;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	if (!priv->refclk_pio_base && !priv->gts_pll_base)
		return -ENOTSUP;

	if (priv->refclk_pio_base) {
		data = IORD_32DIRECT(priv->refclk_pio_base, ALTERA_PIO_DATA_OFFSET);
		IOWR_32DIRECT(priv->refclk_pio_base, ALTERA_PIO_DATA_OFFSET,
			      data | (1U << priv->refclk_pio_bit));
		capi_wait_ms(GTS_REFCLK_SETTLE_MS);
	}

	if (priv->gts_pll_base) {
		IOWR_8DIRECT(priv->gts_pll_base, GTS_PLL_REFCLK_REQ_BYTE, 0xff);
		capi_wait_ms(GTS_PLL_REQ_SETTLE_MS);
	}

	return 0;
}

static int capi_xcvr_altera_gts_reset(struct capi_xcvr_handle *handle)
{
	struct capi_xcvr_altera_gts_config *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	IOWR_32DIRECT(priv->xcvr_base, GTS_XCVR_REG_RESETN, 0);
	capi_wait_ms(GTS_RESET_PULSE_MS);
	IOWR_32DIRECT(priv->xcvr_base, GTS_XCVR_REG_RESETN, GTS_XCVR_RESETN);

	return 0;
}

static int capi_xcvr_altera_gts_is_ready(struct capi_xcvr_handle *handle,
		bool *ready)
{
	struct capi_xcvr_altera_gts_config *priv;

	if (!handle || !handle->priv || !ready)
		return -EINVAL;

	priv = handle->priv;
	*ready = IORD_32DIRECT(priv->xcvr_base, GTS_XCVR_REG_STATUS) &
		 GTS_XCVR_STATUS_READY;

	return 0;
}

static int capi_xcvr_altera_gts_wait_ready(struct capi_xcvr_handle *handle,
		uint32_t timeout_ms)
{
	bool ready;
	int ret;

	do {
		ret = capi_xcvr_altera_gts_is_ready(handle, &ready);
		if (ret)
			return ret;
		if (ready)
			return 0;
		if (timeout_ms)
			capi_wait_ms(1);
	} while (timeout_ms--);

	return -ETIMEDOUT;
}

static int capi_xcvr_altera_gts_set_lane_rate(struct capi_xcvr_handle *handle,
		uint64_t lane_rate_khz)
{
	(void)handle;
	(void)lane_rate_khz;

	return -ENOTSUP;
}

const struct capi_xcvr_ops capi_xcvr_altera_gts_ops = {
	.init = capi_xcvr_altera_gts_init,
	.deinit = capi_xcvr_altera_gts_deinit,
	.refclk_enable = capi_xcvr_altera_gts_refclk_enable,
	.reset = capi_xcvr_altera_gts_reset,
	.wait_ready = capi_xcvr_altera_gts_wait_ready,
	.is_ready = capi_xcvr_altera_gts_is_ready,
	.set_lane_rate = capi_xcvr_altera_gts_set_lane_rate,
};
