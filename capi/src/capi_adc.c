/*
 * Copyright (c) 2024-2025 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_adc.c
 * @brief This file contains a set of small wrapper functions that can be used to access
 *        the ADC driver via its ops pointer structure. Note, it does not
 *        implement any thread safety such as mutually excluding calls to the ADC functions.
 *        If this is needed, it is suggested that this file and all of the other driver
 *        wrappers be copied and enhanced in your project.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <errno.h>
#include <capi_adc.h>

int capi_adc_init(struct capi_adc_handle **handle, struct capi_adc_config *config)
{
	if (!handle || !config || !config->adc_ops) {
		return -EINVAL;
	}
	if (!config->adc_ops->init) {
		return -ENOSYS;
	}
	return config->adc_ops->init(handle, config);
}

int capi_adc_deinit(struct capi_adc_handle *handle)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->deinit) {
		return -ENOSYS;
	}
	return handle->adc_ops->deinit(handle);
}

int capi_adc_power_on(struct capi_adc_handle *handle)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->power_on) {
		return -ENOSYS;
	}
	return handle->adc_ops->power_on(handle);
}

int capi_adc_power_off(struct capi_adc_handle *handle)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->power_off) {
		return -ENOSYS;
	}
	return handle->adc_ops->power_off(handle);
}

int capi_adc_is_power_on(struct capi_adc_handle *handle, bool *is_on)
{
	if (!handle || !handle->adc_ops || !is_on) {
		return -EINVAL;
	}
	if (!handle->adc_ops->is_power_on) {
		return -ENOSYS;
	}
	return handle->adc_ops->is_power_on(handle, is_on);
}

int capi_adc_set_vref_source(struct capi_adc_handle *handle, enum capi_adc_vref_src src)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->set_vref_source) {
		return -ENOSYS;
	}
	return handle->adc_ops->set_vref_source(handle, src);
}

int capi_adc_get_vref_source(struct capi_adc_handle *handle, enum capi_adc_vref_src *src)
{
	if (!handle || !handle->adc_ops || !src) {
		return -EINVAL;
	}
	if (!handle->adc_ops->get_vref_source) {
		return -ENOSYS;
	}
	return handle->adc_ops->get_vref_source(handle, src);
}

int capi_adc_set_oversampling(struct capi_adc_handle *handle, uint32_t ratio)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->set_oversampling) {
		return -ENOSYS;
	}
	return handle->adc_ops->set_oversampling(handle, ratio);
}

int capi_adc_get_oversampling(struct capi_adc_handle *handle, uint32_t *ratio)
{
	if (!handle || !handle->adc_ops || !ratio) {
		return -EINVAL;
	}
	if (!handle->adc_ops->get_oversampling) {
		return -ENOSYS;
	}
	return handle->adc_ops->get_oversampling(handle, ratio);
}

int capi_adc_get_oversampling_available(struct capi_adc_handle *handle, uint32_t *ratios,
					uint32_t *nb)
{
	if (!handle || !handle->adc_ops || !nb || (*nb && !ratios)) {
		return -EINVAL;
	}
	if (!handle->adc_ops->get_oversampling_available) {
		return -ENOSYS;
	}
	return handle->adc_ops->get_oversampling_available(handle, ratios, nb);
}

int capi_adc_set_calibration(struct capi_adc_handle *handle, uint8_t *cal_data)
{
	if (!handle || !handle->adc_ops || !cal_data) {
		return -EINVAL;
	}
	if (!handle->adc_ops->set_calibration) {
		return -ENOSYS;
	}
	return handle->adc_ops->set_calibration(handle, cal_data);
}

int capi_adc_chan_init(struct capi_adc_chan_handle **handle,
		       const struct capi_adc_chan_config *config)
{
	if (!handle || !config || !config->adc_handle || !config->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!config->adc_handle->adc_ops->chan_init) {
		return -ENOSYS;
	}
	return config->adc_handle->adc_ops->chan_init(handle, config);
}

int capi_adc_chan_deinit(struct capi_adc_chan_handle *handle)
{
	if (!handle || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_deinit) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_deinit(handle);
}

int capi_adc_chan_get_offset(struct capi_adc_chan_handle *handle, struct capi_value *offset)
{
	if (!handle || !offset || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_offset) {
		/* (code + 0) * scale */
		*offset = (struct capi_value){CAPI_VALUE_INT, 0, 0};
		return 0;
	}
	return handle->adc_handle->adc_ops->chan_get_offset(handle, offset);
}

int capi_adc_chan_set_calibbias(struct capi_adc_chan_handle *handle, int32_t bias)
{
	if (!handle || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_set_calibbias) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_set_calibbias(handle, bias);
}

int capi_adc_chan_get_calibbias(struct capi_adc_chan_handle *handle, int32_t *bias)
{
	if (!handle || !bias || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_calibbias) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_calibbias(handle, bias);
}

int capi_adc_chan_set_calibscale(struct capi_adc_chan_handle *handle,
				 const struct capi_value *scale)
{
	if (!handle || !scale || !capi_value_valid(scale) || !handle->adc_handle ||
	    !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_set_calibscale) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_set_calibscale(handle, scale);
}

int capi_adc_chan_get_calibscale(struct capi_adc_chan_handle *handle, struct capi_value *scale)
{
	if (!handle || !scale || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_calibscale) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_calibscale(handle, scale);
}

int capi_adc_chan_get_scale(struct capi_adc_chan_handle *handle, struct capi_value *scale)
{
	if (!handle || !scale || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_scale) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_scale(handle, scale);
}

int capi_adc_chan_set_scale(struct capi_adc_chan_handle *handle, const struct capi_value *scale)
{
	if (!handle || !scale || !capi_value_valid(scale) || !handle->adc_handle ||
	    !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_set_scale) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_set_scale(handle, scale);
}

int capi_adc_chan_get_scale_available(struct capi_adc_chan_handle *handle, struct capi_value *scale,
				      uint32_t *nb)
{
	if (!handle || !nb || (*nb && !scale) || !handle->adc_handle ||
	    !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_scale_available) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_scale_available(handle, scale, nb);
}

int capi_adc_chan_set_samples_hz(struct capi_adc_chan_handle *handle, const struct capi_value *hz)
{
	if (!handle || !hz || !capi_value_valid(hz) || !handle->adc_handle ||
	    !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_set_samples_hz) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_set_samples_hz(handle, hz);
}

int capi_adc_chan_get_samples_hz(struct capi_adc_chan_handle *handle, struct capi_value *hz)
{
	if (!handle || !hz || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_samples_hz) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_samples_hz(handle, hz);
}

int capi_adc_chan_get_samples_hz_available(struct capi_adc_chan_handle *handle,
					   struct capi_value *hz, uint32_t *nb)
{
	if (!handle || !nb || (*nb && !hz) || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_samples_hz_available) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_samples_hz_available(handle, hz, nb);
}

int capi_adc_chan_read(struct capi_adc_chan_handle *handle, int32_t *data)
{
	if (!handle || !handle->adc_handle || !handle->adc_handle->adc_ops || !data) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_read) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_read(handle, data);
}

int capi_adc_chan_read_async(struct capi_adc_chan_handle *handle, capi_adc_callback_t callback,
			     void *data)
{
	if (!handle || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_read_async) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_read_async(handle, callback, data);
}

int capi_adc_chan_set_calibration(const struct capi_adc_chan_handle *handle,
				  struct capi_adc_chan_calibration *cal)
{
	if (!handle || !cal || !capi_value_valid(&cal->calibscale) || !handle->adc_handle ||
	    !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_set_calibration) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_set_calibration(handle, cal);
}

int capi_adc_chan_get_calibration(const struct capi_adc_chan_handle *handle,
				  struct capi_adc_chan_calibration *cal)
{
	if (!handle || !cal || !handle->adc_handle || !handle->adc_handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_handle->adc_ops->chan_get_calibration) {
		return -ENOSYS;
	}
	return handle->adc_handle->adc_ops->chan_get_calibration(handle, cal);
}

int capi_adc_set_samples_hz(struct capi_adc_handle *handle, const struct capi_value *hz)
{
	if (!handle || !handle->adc_ops || !hz || !capi_value_valid(hz)) {
		return -EINVAL;
	}
	if (!handle->adc_ops->set_samples_hz) {
		return -ENOSYS;
	}
	return handle->adc_ops->set_samples_hz(handle, hz);
}

int capi_adc_get_samples_hz(struct capi_adc_handle *handle, struct capi_value *hz)
{
	if (!handle || !handle->adc_ops || !hz) {
		return -EINVAL;
	}
	if (!handle->adc_ops->get_samples_hz) {
		return -ENOSYS;
	}
	return handle->adc_ops->get_samples_hz(handle, hz);
}

int capi_adc_get_samples_hz_available(struct capi_adc_handle *handle, struct capi_value *hz,
				      uint32_t *nb)
{
	if (!handle || !handle->adc_ops || !nb || (*nb && !hz)) {
		return -EINVAL;
	}
	if (!handle->adc_ops->get_samples_hz_available) {
		return -ENOSYS;
	}
	return handle->adc_ops->get_samples_hz_available(handle, hz, nb);
}

int capi_adc_stream_enable(struct capi_adc_handle *handle, struct capi_adc_chan_handle **chans,
			   uint32_t nb_chans)
{
	uint32_t i, j;

	if (!handle || !handle->adc_ops || !chans || !nb_chans) {
		return -EINVAL;
	}
	for (i = 0; i < nb_chans; i++) {
		if (!chans[i] || chans[i]->adc_handle != handle) {
			return -EINVAL;
		}
		/* each channel once */
		for (j = 0; j < i; j++) {
			if (chans[j]->chan_id == chans[i]->chan_id) {
				return -EINVAL;
			}
		}
	}
	if (!handle->adc_ops->stream_enable) {
		return -ENOSYS;
	}
	return handle->adc_ops->stream_enable(handle, chans, nb_chans);
}

int capi_adc_stream_disable(struct capi_adc_handle *handle)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->stream_disable) {
		return -ENOSYS;
	}
	return handle->adc_ops->stream_disable(handle);
}

int capi_adc_stream_get_format(struct capi_adc_handle *handle, struct capi_stream_chan_format *fmts,
			       uint32_t *nb, uint32_t *scan_bytes)
{
	uint32_t room;
	int ret;

	if (!handle || !handle->adc_ops || !nb || (*nb && !fmts) || !scan_bytes) {
		return -EINVAL;
	}
	if (!handle->adc_ops->stream_get_format) {
		return -ENOSYS;
	}
	room = *nb;
	ret = handle->adc_ops->stream_get_format(handle, fmts, nb, scan_bytes);
	/* more formats than the room: the check would read past fmts */
	if (!ret && (*nb > room || !capi_stream_formats_valid(fmts, *nb, *scan_bytes))) {
		return -EIO;
	}
	return ret;
}

int capi_adc_read_samples(struct capi_adc_handle *handle, void *buf, uint32_t nb_scans,
			  uint32_t timeout_ms)
{
	/* the count of scans read is the int returned */
	if (!handle || !handle->adc_ops || (nb_scans && !buf) || nb_scans > INT32_MAX) {
		return -EINVAL;
	}
	if (!handle->adc_ops->read_samples) {
		return -ENOSYS;
	}
	return handle->adc_ops->read_samples(handle, buf, nb_scans, timeout_ms);
}

int capi_adc_reg_read(struct capi_adc_handle *handle, uint32_t reg, uint32_t *val)
{
	if (!handle || !handle->adc_ops || !val) {
		return -EINVAL;
	}
	if (!handle->adc_ops->reg_read) {
		return -ENOSYS;
	}
	return handle->adc_ops->reg_read(handle, reg, val);
}

int capi_adc_reg_write(struct capi_adc_handle *handle, uint32_t reg, uint32_t val)
{
	if (!handle || !handle->adc_ops) {
		return -EINVAL;
	}
	if (!handle->adc_ops->reg_write) {
		return -ENOSYS;
	}
	return handle->adc_ops->reg_write(handle, reg, val);
}
