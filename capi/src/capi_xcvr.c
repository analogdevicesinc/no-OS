/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_xcvr.c
 * @brief Small wrapper functions that reach the transceiver backend through
 *        its ops structure. No thread safety is implemented.
 */

#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <capi_xcvr.h>

int capi_xcvr_init(struct capi_xcvr_handle **handle,
		   const struct capi_xcvr_config *config)
{
	if (config != NULL && config->ops != NULL && config->ops->init != NULL)
		return config->ops->init(handle, config);

	return -EINVAL;
}

int capi_xcvr_deinit(struct capi_xcvr_handle **handle)
{
	if (handle != NULL && *handle != NULL && (*handle)->ops != NULL &&
	    (*handle)->ops->deinit != NULL)
		return (*handle)->ops->deinit(*handle);

	return -EINVAL;
}

int capi_xcvr_refclk_enable(struct capi_xcvr_handle *handle)
{
	if (handle != NULL && handle->ops != NULL &&
	    handle->ops->refclk_enable != NULL)
		return handle->ops->refclk_enable(handle);

	return -EINVAL;
}

int capi_xcvr_reset(struct capi_xcvr_handle *handle)
{
	if (handle != NULL && handle->ops != NULL && handle->ops->reset != NULL)
		return handle->ops->reset(handle);

	return -EINVAL;
}

int capi_xcvr_wait_ready(struct capi_xcvr_handle *handle, uint32_t timeout_ms)
{
	if (handle != NULL && handle->ops != NULL &&
	    handle->ops->wait_ready != NULL)
		return handle->ops->wait_ready(handle, timeout_ms);

	return -EINVAL;
}

int capi_xcvr_is_ready(struct capi_xcvr_handle *handle, bool *ready)
{
	if (handle != NULL && ready != NULL && handle->ops != NULL &&
	    handle->ops->is_ready != NULL)
		return handle->ops->is_ready(handle, ready);

	return -EINVAL;
}

int capi_xcvr_set_lane_rate(struct capi_xcvr_handle *handle,
			    uint64_t lane_rate_khz)
{
	if (handle != NULL && handle->ops != NULL &&
	    handle->ops->set_lane_rate != NULL)
		return handle->ops->set_lane_rate(handle, lane_rate_khz);

	return -EINVAL;
}
