/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief AMD GT transceiver backend for CAPI, reset through GPIO lines.
 *
 * For designs where the GT reset controller is driven from GPIO, as in the
 * Versal reference designs: a PLL reset and a datapath reset, each pulsed
 * high and followed by a wait on a reset-done input. refclk_enable
 * pulses the PLL reset and reset pulses the datapath reset, the same
 * sequence the JESD204 link cores run on their gt_reset_* GPIOs.
 */

#include <capi_xcvr.h>
#include <capi_gpio.h>
#include <capi_alloc.h>
#include <capi_time.h>
#include <xilinx_capi_xcvr_gt.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Reset pulse width and reset-done wait, as on the gt_reset_* GPIO path. */
#define GT_RESET_PULSE_US		20
#define GT_RESET_DONE_TIMEOUT_MS	32

static int gt_pulse(struct capi_gpio_pin *reset)
{
	int ret;

	ret = capi_gpio_pin_set_value(reset, 1);
	if (ret)
		return ret;
	capi_wait_us(GT_RESET_PULSE_US);

	return capi_gpio_pin_set_value(reset, 0);
}

static int capi_xcvr_xilinx_gt_is_ready(struct capi_xcvr_handle *handle,
					bool *ready)
{
	struct capi_xcvr_xilinx_gt_config *priv;
	uint8_t val;
	int ret;

	if (!handle || !handle->priv || !ready)
		return -EINVAL;

	priv = handle->priv;
	ret = capi_gpio_pin_get_value(&priv->reset_done, &val);
	if (ret)
		return ret;

	*ready = val != 0;

	return 0;
}

static int capi_xcvr_xilinx_gt_wait_ready(struct capi_xcvr_handle *handle,
		uint32_t timeout_ms)
{
	bool ready;
	int ret;

	do {
		ret = capi_xcvr_xilinx_gt_is_ready(handle, &ready);
		if (ret)
			return ret;
		if (ready)
			return 0;
		if (timeout_ms)
			capi_wait_ms(1);
	} while (timeout_ms--);

	return -ETIMEDOUT;
}

static int capi_xcvr_xilinx_gt_init(struct capi_xcvr_handle **handle,
				    const struct capi_xcvr_config *config)
{
	const struct capi_xcvr_xilinx_gt_config *gcfg;
	struct capi_xcvr_xilinx_gt_config *priv;
	struct capi_xcvr_handle *h;
	bool alloc_handle;
	int ret;

	if (!handle || !config || !config->extra)
		return -EINVAL;

	gcfg = config->extra;
	if (!gcfg->pll_reset.port_handle || !gcfg->dp_reset.port_handle ||
	    !gcfg->reset_done.port_handle)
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
		ret = -ENOMEM;
		goto err_handle;
	}
	memcpy(priv, gcfg, sizeof(*priv));

	/* Both resets idle low until their pulse. */
	ret = capi_gpio_pin_set_value(&priv->pll_reset, 0);
	if (!ret)
		ret = capi_gpio_pin_set_direction(&priv->pll_reset,
						  CAPI_GPIO_OUTPUT);
	if (!ret)
		ret = capi_gpio_pin_set_value(&priv->dp_reset, 0);
	if (!ret)
		ret = capi_gpio_pin_set_direction(&priv->dp_reset,
						  CAPI_GPIO_OUTPUT);
	if (!ret)
		ret = capi_gpio_pin_set_direction(&priv->reset_done,
						  CAPI_GPIO_INPUT);
	if (ret)
		goto err_priv;

	h->init_allocated = alloc_handle;
	h->ops = config->ops;
	h->name = config->name ? config->name : "gt";
	h->priv = priv;
	*handle = h;

	return 0;

err_priv:
	capi_free(priv);
err_handle:
	if (alloc_handle)
		capi_free(h);

	return ret;
}

static int capi_xcvr_xilinx_gt_deinit(struct capi_xcvr_handle *handle)
{
	if (!handle)
		return -EINVAL;

	capi_free(handle->priv);
	handle->priv = NULL;
	if (handle->init_allocated)
		capi_free(handle);

	return 0;
}

static int capi_xcvr_xilinx_gt_refclk_enable(struct capi_xcvr_handle *handle)
{
	struct capi_xcvr_xilinx_gt_config *priv;
	int ret;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	ret = gt_pulse(&priv->pll_reset);
	if (ret)
		return ret;

	return capi_xcvr_xilinx_gt_wait_ready(handle, GT_RESET_DONE_TIMEOUT_MS);
}

static int capi_xcvr_xilinx_gt_reset(struct capi_xcvr_handle *handle)
{
	struct capi_xcvr_xilinx_gt_config *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;

	return gt_pulse(&priv->dp_reset);
}

static int capi_xcvr_xilinx_gt_set_lane_rate(struct capi_xcvr_handle *handle,
		uint64_t lane_rate_khz)
{
	(void)handle;
	(void)lane_rate_khz;

	/* The lane rate is fixed by the GT configuration in the HDL design. */
	return -ENOTSUP;
}

const struct capi_xcvr_ops capi_xcvr_xilinx_gt_ops = {
	.init = capi_xcvr_xilinx_gt_init,
	.deinit = capi_xcvr_xilinx_gt_deinit,
	.refclk_enable = capi_xcvr_xilinx_gt_refclk_enable,
	.reset = capi_xcvr_xilinx_gt_reset,
	.wait_ready = capi_xcvr_xilinx_gt_wait_ready,
	.is_ready = capi_xcvr_xilinx_gt_is_ready,
	.set_lane_rate = capi_xcvr_xilinx_gt_set_lane_rate,
};
