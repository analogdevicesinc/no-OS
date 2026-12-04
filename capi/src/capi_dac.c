/*
 * Copyright (c) 2024-2025 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_dac.c
 * @brief This file contains a set of small wrapper functions that can be used to access
 *        the DAC driver via its ops pointer structure. Note, it does not
 *        implement any thread safety such as mutually excluding calls to the DAC functions.
 *        If this is needed, it is suggested that this file and all of the other driver
 *        wrappers be copied and enhanced in your project.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <errno.h>
#include <capi_dac.h>

int capi_dac_init(struct capi_dac_handle **handle, struct capi_dac_config *config)
{
	if (!handle || !config || !config->dac_ops) {
		return -EINVAL;
	}
	if (!config->dac_ops->init) {
		return -ENOSYS;
	}
	return config->dac_ops->init(handle, config);
}

int capi_dac_deinit(struct capi_dac_handle *handle)
{
	if (!handle || !handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_ops->deinit) {
		return -ENOSYS;
	}
	return handle->dac_ops->deinit(handle);
}

int capi_dac_power_on(struct capi_dac_handle *handle)
{
	if (!handle || !handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_ops->power_on) {
		return -ENOSYS;
	}
	return handle->dac_ops->power_on(handle);
}

int capi_dac_power_off(struct capi_dac_handle *handle)
{
	if (!handle || !handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_ops->power_off) {
		return -ENOSYS;
	}
	return handle->dac_ops->power_off(handle);
}

int capi_dac_set_vref_source(struct capi_dac_handle *handle, enum capi_dac_vref_src src)
{
	if (!handle || !handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_ops->set_vref_source) {
		return -ENOSYS;
	}
	return handle->dac_ops->set_vref_source(handle, src);
}

int capi_dac_get_vref_source(struct capi_dac_handle *handle, enum capi_dac_vref_src *src)
{
	if (!handle || !handle->dac_ops || !src) {
		return -EINVAL;
	}
	if (!handle->dac_ops->get_vref_source) {
		return -ENOSYS;
	}
	return handle->dac_ops->get_vref_source(handle, src);
}

int capi_dac_set_calibration(struct capi_dac_handle *handle, uint8_t *cal_data)
{
	if (!handle || !handle->dac_ops || !cal_data) {
		return -EINVAL;
	}
	if (!handle->dac_ops->set_calibration) {
		return -ENOSYS;
	}
	return handle->dac_ops->set_calibration(handle, cal_data);
}

int capi_dac_chan_init(struct capi_dac_chan_handle **handle,
		       const struct capi_dac_chan_config *config)
{
	if (!handle || !config || !config->dac_handle || !config->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!config->dac_handle->dac_ops->chan_init) {
		return -ENOSYS;
	}
	return config->dac_handle->dac_ops->chan_init(handle, config);
}

int capi_dac_chan_deinit(struct capi_dac_chan_handle *handle)
{
	if (!handle || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_deinit) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_deinit(handle);
}

int capi_dac_chan_get_offset(struct capi_dac_chan_handle *handle, struct capi_value *offset)
{
	if (!handle || !offset || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_offset) {
		/* (code + 0) * scale */
		*offset = (struct capi_value){CAPI_VALUE_INT, 0, 0};
		return 0;
	}
	return handle->dac_handle->dac_ops->chan_get_offset(handle, offset);
}

int capi_dac_chan_set_calibbias(struct capi_dac_chan_handle *handle, int32_t bias)
{
	if (!handle || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_calibbias) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_calibbias(handle, bias);
}

int capi_dac_chan_get_calibbias(struct capi_dac_chan_handle *handle, int32_t *bias)
{
	if (!handle || !bias || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_calibbias) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_calibbias(handle, bias);
}

int capi_dac_chan_set_calibscale(struct capi_dac_chan_handle *handle,
				 const struct capi_value *scale)
{
	if (!handle || !scale || !capi_value_valid(scale) || !handle->dac_handle ||
	    !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_calibscale) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_calibscale(handle, scale);
}

int capi_dac_chan_get_calibscale(struct capi_dac_chan_handle *handle, struct capi_value *scale)
{
	if (!handle || !scale || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_calibscale) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_calibscale(handle, scale);
}

int capi_dac_chan_write(struct capi_dac_chan_handle *handle, int32_t code)
{
	if (!handle || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_write) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_write(handle, code);
}

int capi_dac_stream_enable(struct capi_dac_handle *handle, struct capi_dac_chan_handle **chans,
			   uint32_t nb_chans)
{
	uint32_t i, j;

	if (!handle || !handle->dac_ops || !chans || !nb_chans) {
		return -EINVAL;
	}
	for (i = 0; i < nb_chans; i++) {
		if (!chans[i] || chans[i]->dac_handle != handle) {
			return -EINVAL;
		}
		/* each channel once */
		for (j = 0; j < i; j++) {
			if (chans[j]->chan_id == chans[i]->chan_id) {
				return -EINVAL;
			}
		}
	}
	if (!handle->dac_ops->stream_enable) {
		return -ENOSYS;
	}
	return handle->dac_ops->stream_enable(handle, chans, nb_chans);
}

int capi_dac_stream_disable(struct capi_dac_handle *handle)
{
	if (!handle || !handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_ops->stream_disable) {
		return -ENOSYS;
	}
	return handle->dac_ops->stream_disable(handle);
}

int capi_dac_stream_get_format(struct capi_dac_handle *handle, struct capi_stream_chan_format *fmts,
			       uint32_t *nb, uint32_t *scan_bytes)
{
	uint32_t room;
	int ret;

	if (!handle || !handle->dac_ops || !nb || (*nb && !fmts) || !scan_bytes) {
		return -EINVAL;
	}
	if (!handle->dac_ops->stream_get_format) {
		return -ENOSYS;
	}
	room = *nb;
	ret = handle->dac_ops->stream_get_format(handle, fmts, nb, scan_bytes);
	/* more formats than the room: the check would read past fmts */
	if (!ret && (*nb > room || !capi_stream_formats_valid(fmts, *nb, *scan_bytes))) {
		return -EIO;
	}
	return ret;
}

int capi_dac_write_samples(struct capi_dac_handle *handle, const void *buf, uint32_t nb_scans,
			   uint32_t timeout_ms)
{
	/* the count of scans queued is the int returned */
	if (!handle || !handle->dac_ops || (nb_scans && !buf) || nb_scans > INT32_MAX) {
		return -EINVAL;
	}
	if (!handle->dac_ops->write_samples) {
		return -ENOSYS;
	}
	return handle->dac_ops->write_samples(handle, buf, nb_scans, timeout_ms);
}

int capi_dac_chan_set_calibration(const struct capi_dac_chan_handle *handle,
				  struct capi_dac_chan_calibration *cal)
{
	if (!handle || !cal || !capi_value_valid(&cal->calibscale) || !handle->dac_handle ||
	    !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_calibration) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_calibration(handle, cal);
}

int capi_dac_chan_get_calibration(const struct capi_dac_chan_handle *handle,
				  struct capi_dac_chan_calibration *cal)
{
	if (!handle || !cal || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_calibration) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_calibration(handle, cal);
}

int capi_dac_attach_callback(struct capi_dac_chan_handle *handle, capi_dac_callback_t cb)
{
	if (!handle || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->capi_dac_attach_callback) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->capi_dac_attach_callback(handle, cb);
}

int capi_dac_chan_read(struct capi_dac_chan_handle *handle, int32_t *code)
{
	if (!handle || !code || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_read) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_read(handle, code);
}

int capi_dac_chan_get_scale(struct capi_dac_chan_handle *handle, struct capi_value *scale)
{
	if (!handle || !scale || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_scale) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_scale(handle, scale);
}

int capi_dac_chan_set_scale(struct capi_dac_chan_handle *handle, const struct capi_value *scale)
{
	if (!handle || !scale || !capi_value_valid(scale) || !handle->dac_handle ||
	    !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_scale) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_scale(handle, scale);
}

int capi_dac_chan_get_scale_available(struct capi_dac_chan_handle *handle, struct capi_value *scale,
				      uint32_t *nb)
{
	if (!handle || !nb || (*nb && !scale) || !handle->dac_handle ||
	    !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_scale_available) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_scale_available(handle, scale, nb);
}

int capi_dac_chan_set_powerdown(struct capi_dac_chan_handle *handle, bool powerdown)
{
	if (!handle || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_powerdown) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_powerdown(handle, powerdown);
}

int capi_dac_chan_get_powerdown(struct capi_dac_chan_handle *handle, bool *powerdown)
{
	if (!handle || !powerdown || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_powerdown) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_powerdown(handle, powerdown);
}

int capi_dac_chan_set_powerdown_mode(struct capi_dac_chan_handle *handle,
				     const struct capi_dac_powerdown_mode *mode)
{
	if (!handle || !mode || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_powerdown_mode) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_powerdown_mode(handle, mode);
}

int capi_dac_chan_get_powerdown_mode(struct capi_dac_chan_handle *handle,
				     struct capi_dac_powerdown_mode *mode)
{
	if (!handle || !mode || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_powerdown_mode) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_powerdown_mode(handle, mode);
}

int capi_dac_chan_get_powerdown_mode_available(struct capi_dac_chan_handle *handle,
					       struct capi_dac_powerdown_mode *modes, uint32_t *nb)
{
	if (!handle || !nb || (*nb && !modes) || !handle->dac_handle ||
	    !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_powerdown_mode_available) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_powerdown_mode_available(handle, modes, nb);
}

int capi_dac_set_samples_hz(struct capi_dac_handle *handle, const struct capi_value *hz)
{
	if (!handle || !handle->dac_ops || !hz || !capi_value_valid(hz)) {
		return -EINVAL;
	}
	if (!handle->dac_ops->set_samples_hz) {
		return -ENOSYS;
	}
	return handle->dac_ops->set_samples_hz(handle, hz);
}

int capi_dac_get_samples_hz(struct capi_dac_handle *handle, struct capi_value *hz)
{
	if (!handle || !handle->dac_ops || !hz) {
		return -EINVAL;
	}
	if (!handle->dac_ops->get_samples_hz) {
		return -ENOSYS;
	}
	return handle->dac_ops->get_samples_hz(handle, hz);
}

int capi_dac_get_samples_hz_available(struct capi_dac_handle *handle, struct capi_value *hz,
				      uint32_t *nb)
{
	if (!handle || !handle->dac_ops || !nb || (*nb && !hz)) {
		return -EINVAL;
	}
	if (!handle->dac_ops->get_samples_hz_available) {
		return -ENOSYS;
	}
	return handle->dac_ops->get_samples_hz_available(handle, hz, nb);
}

int capi_dac_chan_set_samples_hz(struct capi_dac_chan_handle *handle, const struct capi_value *hz)
{
	if (!handle || !hz || !capi_value_valid(hz) || !handle->dac_handle ||
	    !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_set_samples_hz) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_set_samples_hz(handle, hz);
}

int capi_dac_chan_get_samples_hz(struct capi_dac_chan_handle *handle, struct capi_value *hz)
{
	if (!handle || !hz || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_samples_hz) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_samples_hz(handle, hz);
}

int capi_dac_chan_get_samples_hz_available(struct capi_dac_chan_handle *handle,
					   struct capi_value *hz, uint32_t *nb)
{
	if (!handle || !nb || (*nb && !hz) || !handle->dac_handle || !handle->dac_handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_handle->dac_ops->chan_get_samples_hz_available) {
		return -ENOSYS;
	}
	return handle->dac_handle->dac_ops->chan_get_samples_hz_available(handle, hz, nb);
}

int capi_dac_reg_read(struct capi_dac_handle *handle, uint32_t reg, uint32_t *val)
{
	if (!handle || !handle->dac_ops || !val) {
		return -EINVAL;
	}
	if (!handle->dac_ops->reg_read) {
		return -ENOSYS;
	}
	return handle->dac_ops->reg_read(handle, reg, val);
}

int capi_dac_reg_write(struct capi_dac_handle *handle, uint32_t reg, uint32_t val)
{
	if (!handle || !handle->dac_ops) {
		return -EINVAL;
	}
	if (!handle->dac_ops->reg_write) {
		return -ENOSYS;
	}
	return handle->dac_ops->reg_write(handle, reg, val);
}
