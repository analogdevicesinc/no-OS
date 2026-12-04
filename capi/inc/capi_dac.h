

/*
 * Copyright (c) 2024-2025 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_dac.h
 * @brief Common HAL DAC. This is the generic portion of an DAC which
 *        will be covered by all DAC drivers. Other specific features will be
 *        extend the interface based on the HW design.
 *
 * Sample rate, the rate a stream updates the outputs at. A part has one of
 * two:
 * - a rate of the DAC (most parts: an update clock or LDAC pacing all the
 *   channels): capi_dac_set_samples_hz() sets it, and it is the rate of a
 *   stream's scans. The driver leaves the channel rate ops NULL.
 * - a rate per channel (a part that updates its channels one after the
 *   other, each with its own update time): capi_dac_chan_set_samples_hz()
 *   sets a channel's. A stream's scan rate follows from its channels':
 *   capi_dac_get_samples_hz() gives it, and the driver leaves
 *   set_samples_hz NULL.
 */

#ifndef CAPI_DAC_H_
#define CAPI_DAC_H_

#include <stdbool.h>
#include <stdint.h>
#include <capi_stream.h>
#include <capi_value.h>

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Enumeration of the DAC event that caused a call to the
 *        asynchronous callback function.
 */
enum capi_dac_event {
	CAPI_DAC_BUFFER_DONE_EVT,
	CAPI_DAC_BUFFER_THRESHOLD_EVT,
	CAPI_DAC_UNDERRUN_EVT,
	CAPI_DAC_ERROR_EVT,
	CAPI_DAC_CALIBRATION_DONE_EVT,
};

/**
 * @brief Enumeration of the DAC Clock which can be either
 *         from an internal source or an external source
 */
enum capi_dac_clock {
	CAPI_DAC_INTERNAL_CLOCK, /**< Internal clock source. */
	CAPI_DAC_EXTERNAL_CLOCK, /**< External clock source. */
	CAPI_DAC_CLOCK_MAX       /**< Max value. */
};

/**
 * @brief Enumeration of the clock polarity of the input clock.
 */
enum capi_dac_clock_polarity {
	CAPI_DAC_CLOCK_POLARITY_NEG, /**< Negative polarity. */
	CAPI_DAC_CLOCK_POLARITY_POS, /**< Posifitve poloarity. */
	CAPI_DAC_CLOCK_POLARITY_MAX  /**< Max value. */
};

/**
 * @brief Enumeration of voltage reference
 */
enum capi_dac_vref_src {
	CAPI_DAC_VREF_SOURCE_EXTERNAL, /**< VREF comes from external source. */
	CAPI_DAC_VREF_SOURCE_INTERNAL, /**< VREF generated internally. */
	CAPI_DAC_VREF_SOURCE_MAX       /**< Max value. */
};

/**
 * @typedef capi_dac_trigger_src
 * @brief Type definition for DAC trigger source (External, Timer, DMA).
 */
typedef uint32_t capi_dac_trigger_src;

/**
 * @struct capi_dac_powerdown_mode
 * @brief The output of a powered down channel: floating (three_state), or
 *        pulled to ground through ohms_to_gnd ohms.
 */
struct capi_dac_powerdown_mode {
	/** The output floats. */
	bool three_state;
	/** Resistance to ground, in ohms; ignored when three_state. */
	uint32_t ohms_to_gnd;
};

/**
 * @brief DAC Callback.
 *
 * @param [in] event Specifies the event that prompted the callback.
 * @param [in] arg Points to application defined argument.
 * @param [in] event_extra Optional information from the driver.
 */
typedef void (*capi_dac_callback_t)(enum capi_dac_event event, void *arg, int event_extra);

/**
 * @struct capi_dac_config
 * @brief Structure that contains the configuration for a DAC controller.
 */
struct capi_dac_config {
	/** Identifies the instance. */
	uint32_t identifier;
	/** DAC ID. */
	uint32_t dac_id;
	/** Maximum number of channels controller drives */
	uint32_t channel_count;
	/** Interrupt request ID. */
	uint32_t dac_ctrl_id;
	/** Input clock */
	enum capi_dac_clock input_clock;
	/** Clock Polarity */
	enum capi_dac_clock_polarity clock_polarity;
	/** Trigger source */
	capi_dac_trigger_src trig_src;
	/** Platform specific DAC platform ops structure. */
	const struct capi_dac_ops *dac_ops;
	/**
	 * This is intended to store DAC specific configurations,
	 * it should not be a reference to any peripheral descriptor.
	 */
	void *extra;
};

/**
 * @struct capi_dac_handle
 * @brief Structure that contains the context of a DAC controller.
 */
struct capi_dac_handle {
	/** If true, the driver is owner of handle memory. */
	bool init_allocated;
	/** Lock */
	void *lock;
	/** Platform specific DAC platform ops structure. */
	const struct capi_dac_ops *dac_ops;
	/** This is intended to store DAC specific configurations. */
	void *extra;
};

/**
 * @struct capi_dac_chan_calibration
 * @brief A channel's calibration, all at once: its calibbias and calibscale
 *        (capi_dac_chan_set_calibbias(), capi_dac_chan_set_calibscale()).
 */
struct capi_dac_chan_calibration {
	/** Bias added to each code the channel outputs, in codes. */
	int32_t calibbias;
	/** Scale each code the channel outputs is multiplied by (1: none). */
	struct capi_value calibscale;
};

/**
 * @struct capi_dac_chan_config
 * @brief Structure that contains the configuration for a DAC channel.
 */
struct capi_dac_chan_config {
	/** DAC . */
	struct capi_dac_handle *dac_handle;
	/** Identifies the channel. */
	uint32_t chan_id;
	/** Resolution in bits */
	uint8_t resolution;
	/** This is intended to store DAC channel specific configurations. */
	void *extra;
};

/**
 * @struct capi_dac_chan_handle
 * @brief Structure that contains the context of a DAC channel.
 */
struct capi_dac_chan_handle {
	/** DAC handle */
	struct capi_dac_handle *dac_handle;
	/** Channel identifier. */
	uint32_t chan_id;
	/** The channel's codes, set by the driver's chan_init: the part's
	 *  codes as it takes them, in its coding. A code is an int32_t in CPU
	 *  byte order holding resolution bits, right-aligned: two's
	 *  complement, sign extended, when is_signed, else from 0 to
	 *  2^resolution - 1 (resolution up to 31). However the part's register
	 *  holds it, capi_dac_chan_write() takes codes in this form; a
	 *  stream's buffer holds them as capi_dac_stream_get_format() says, the
	 *  same codes encoded. A part whose bipolar codes are offset binary has
	 *  unsigned codes and an offset (capi_dac_chan_get_offset()): mV =
	 *  (code + offset) * scale. A 32-bit part's offset binary codes do
	 *  not fit an int32_t: its driver takes them, written and streamed
	 *  alike, in two's complement (the top bit flipped), is_signed, with
	 *  offset 0. */
	uint8_t resolution;
	/** The codes are two's complement (see resolution). */
	bool is_signed;
	/** Data pointer. */
	uint32_t *data;
	/** Callback pointer. */
	capi_dac_callback_t callback;
	/** Callback argument. */
	void *callback_arg;
	/** Extra information if needed */
	void *extra;
};

/**
 * @brief Initialize an instance of the DAC.
 *
 * @param [in out] handle Points to a pointer of the context structure. If this
 *                 pointer is set to NULL, then the DAC will allocate
 *	               the context structure and be the owner. If the pointer
 *	               is not NULL, the application has allocated the structure and is
 *	               the owner.
 * @param [in] config Points to the configuration for the DAC.
 * @return int 0 for success or error code.
 */
int capi_dac_init(struct capi_dac_handle **handle, struct capi_dac_config *config);

/**
 * @brief Deinitialize the DAC, disable, and bring to default settings.
 *
 * @param [in] handle Points to the DAC context.
 * @return int 0 for success or error code.
 */
int capi_dac_deinit(struct capi_dac_handle *handle);

/**
 * @brief Power up the DAC.
 *
 * @param [in] handle Points to the DAC context.
 * @return int 0 for success or error code.
 */
int capi_dac_power_on(struct capi_dac_handle *handle);

/**
 * @brief Power off the DAC.
 *
 * @param [in] handle Points to the DAC context.
 * @return int 0 for success or error code.
 */
int capi_dac_power_off(struct capi_dac_handle *handle);

/**
 * @brief Set the voltage reference source to internal or external sources.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] src The source of the Voltage reference.
 * @return int 0 for success or error code.
 */
int capi_dac_set_vref_source(struct capi_dac_handle *handle, enum capi_dac_vref_src src);

/**
 * @brief Get the current voltage reference source.
 *
 * @param [in] handle Points to the DAC context.
 * @param [out] src Points to where the source is stored.
 * @return int 0 for success or error code.
 */
int capi_dac_get_vref_source(struct capi_dac_handle *handle, enum capi_dac_vref_src *src);

/**
 * @brief Get the current voltage reference source.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] cal_data Points to the calibration data.
 * @return int 0 for success or error code.
 */
int capi_dac_set_calibration(struct capi_dac_handle *handle, uint8_t *cal_data);

/**
 * @brief Initialize an DAC channel.
 *
 * @param [in out] handle Points to the DAC channel context.
 * @param [in] config Points to the channel configuration parameters.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_init(struct capi_dac_chan_handle **handle,
		       const struct capi_dac_chan_config *config);

/**
 * @brief Disable the DAC channel and free its context. Deinitializing a
 *        channel of the stream stops the stream.
 *
 * @param [in] handle Points to the DAC channel context.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_deinit(struct capi_dac_chan_handle *handle);

/**
 * @brief Get the channel's offset: the code value of 0 mV, negated: mV =
 *        (code + offset) * scale, for a code as capi_dac_chan_write() and a
 *        stream take it. Not a setting: the part's coding (offset binary:
 *        -2^(resolution - 1); 0 for a 32-bit part, whose codes its driver
 *        takes in two's complement), which may follow its configuration (a
 *        bipolar or unipolar output range). A driver without chan_get_offset
 *        has none: the offset is then 0.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] offset The offset, in codes.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_offset(struct capi_dac_chan_handle *handle, struct capi_value *offset);

/**
 * @brief Set the calibration bias the part adds to each code the channel
 *        outputs (an offset register ...): written with
 *        capi_dac_chan_write() or by a stream alike; capi_dac_chan_read()
 *        gives the code before it. A value past the part's range is clamped
 *        to it.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] bias The bias, in codes.
 * @return int 0 for success, -EBUSY while the channel is in a stream, or
 *         another error code.
 */
int capi_dac_chan_set_calibbias(struct capi_dac_chan_handle *handle, int32_t bias);

/**
 * @brief Get the calibration bias the part adds to each code the channel
 *        outputs.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] bias The bias, in codes.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_calibbias(struct capi_dac_chan_handle *handle, int32_t *bias);

/**
 * @brief Set the calibration scale the part multiplies each code the
 *        channel outputs by (a gain register ...), written with
 *        capi_dac_chan_write() or by a stream alike; scale
 *        (capi_dac_chan_get_scale()) does not change with it. The part may
 *        round it.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] scale The factor: 1 for none.
 * @return int 0 for success, -EINVAL for one the part cannot apply, -EBUSY
 *         while the channel is in a stream, or another error code.
 */
int capi_dac_chan_set_calibscale(struct capi_dac_chan_handle *handle,
				 const struct capi_value *scale);

/**
 * @brief Get the calibration scale the part multiplies each code the
 *        channel outputs by.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] scale The factor: 1 for none.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_calibscale(struct capi_dac_chan_handle *handle, struct capi_value *scale);

/**
 * @brief Set the code the DAC channel outputs.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] code The code.
 * @return int 0 for success, -EBUSY while the channel is in a stream (the
 *         stream sets its output), or another error code.
 */
int capi_dac_chan_write(struct capi_dac_chan_handle *handle, int32_t code);

/**
 * @brief Start a stream of the channels in chans: the DAC outputs a scan (a
 *        code for each) per sample period (capi_dac_get_samples_hz()), from
 *        those capi_dac_write_samples() queues. Enabling a running stream
 *        restarts it, dropping the scans queued. While it is on, the settings
 *        its outputs depend on (such as its channels' sample rates and
 *        calibration, the DAC's sample rate) cannot change, and
 *        capi_dac_chan_write() cannot set the channels' outputs: those return
 *        -EBUSY.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] chans The channels, of this DAC, each once (-EINVAL), in scan
 *             order; a part with a fixed update order may require that order
 *             (-EINVAL).
 * @param [in] nb_chans Number of channels in chans.
 * @return int 0 for success or error code.
 */
int capi_dac_stream_enable(struct capi_dac_handle *handle, struct capi_dac_chan_handle **chans,
			   uint32_t nb_chans);

/**
 * @brief Stop the stream. The channels keep their last output.
 *
 * @param [in] handle Points to the DAC context.
 * @return int 0 for success or error code.
 */
int capi_dac_stream_disable(struct capi_dac_handle *handle);

/**
 * @brief Get how the stream's scans are stored in capi_dac_write_samples()'s
 *        buffer: the size of a scan and, for each channel of the stream in
 *        its order, where and how its code is (capi_stream_encode()). A scan
 *        may hold more than the codes (control bits, padding).
 *
 * @param [in] handle Points to the DAC context.
 * @param [out] fmts The channels' formats, fmts[k] for the stream's chans[k].
 * @param [in,out] nb In: the room in fmts; out: the number of channels.
 * @param [out] scan_bytes The size of a scan, in bytes.
 * @return int 0 for success, -ENOSPC if fmts has too little room (nb says
 *         how much it needs), -EINVAL without a stream, -EIO for a format
 *         the driver gives that cannot be used (capi_stream_formats_valid(),
 *         or more channels than the room in fmts), or another error code.
 */
int capi_dac_stream_get_format(struct capi_dac_handle *handle, struct capi_stream_chan_format *fmts,
			       uint32_t *nb, uint32_t *scan_bytes);

/**
 * @brief Queue the next scans of the stream, as the part takes them:
 *        capi_dac_stream_get_format() says how. The driver does not convert
 *        them, but a 32-bit part's offset binary codes, which it takes in
 *        two's complement (capi_dac_chan_handle). Scans are output in order
 *        across calls, and only whole scans are queued. The call waits up to
 *        timeout_ms for room for the nb_scans: 0 queues the scans that fit,
 *        without waiting, and CAPI_STREAM_WAIT_FOREVER waits for room for
 *        them all. If the DAC ran out of scans to output, the call fails
 *        with -EPIPE and the stream must be enabled again.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] buf The scans: nb_scans times the format's scan_bytes.
 * @param [in] nb_scans Number of scans to queue, at most INT32_MAX.
 * @param [in] timeout_ms How long to wait for room, in ms.
 * @return int The number of scans queued: nb_scans, or fewer (0 too) when
 *         the timeout passed first; -EPIPE for an underrun, -EINVAL without a
 *         stream or for more than INT32_MAX scans, or another error code.
 */
int capi_dac_write_samples(struct capi_dac_handle *handle, const void *buf, uint32_t nb_scans,
			   uint32_t timeout_ms);

/**
 * @brief Set the channel's calibration all at once: as
 *        capi_dac_chan_set_calibbias() and capi_dac_chan_set_calibscale().
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] cal The calibration.
 * @return int 0 for success, -EINVAL for a scale that is not
 *         capi_value_valid() or that the part cannot apply, -EBUSY while
 *         the channel is in a stream, or another error code.
 */
int capi_dac_chan_set_calibration(const struct capi_dac_chan_handle *handle,
				  struct capi_dac_chan_calibration *cal);

/**
 * @brief Get the channel's calibration all at once.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] cal The calibration.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_calibration(const struct capi_dac_chan_handle *handle,
				  struct capi_dac_chan_calibration *cal);

/**
 * @brief Attach a callback to a DAC channel, for the events the driver
 *        documents.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] cb The callback.
 * @return int 0 for success or error code.
 */
int capi_dac_attach_callback(struct capi_dac_chan_handle *handle, capi_dac_callback_t cb);

/**
 * @brief Read the code the DAC channel outputs, from the part or, where it
 *        cannot be read back, as last written.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] code The code.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_read(struct capi_dac_chan_handle *handle, int32_t *code);

/**
 * @brief Gets the scale of the DAC channel: mV = (code + offset) * scale,
 *        for a code as capi_dac_chan_write() takes it, the offset
 *        capi_dac_chan_get_offset()'s (0 for two's complement and unipolar
 *        codes).
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] scale The scale, in millivolts per code.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_scale(struct capi_dac_chan_handle *handle, struct capi_value *scale);

/**
 * @brief Sets the scale of the DAC channel, which selects its gain or range.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] scale The scale, in millivolts per code: one of
 *             capi_dac_chan_get_scale_available()'s.
 * @return int 0 for success, -EINVAL for a scale not in the list, -EBUSY
 *         while the channel is in a stream, or another error code.
 */
int capi_dac_chan_set_scale(struct capi_dac_chan_handle *handle, const struct capi_value *scale);

/**
 * @brief Gets the scales the DAC channel can be set to.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] scale The scales, in millivolts per code.
 * @param [in,out] nb In: the room in scale; out: how many scales there are.
 * @return int 0 for success, -ENOSPC if scale has too little room (nb says
 *         how much it needs), or error code.
 */
int capi_dac_chan_get_scale_available(struct capi_dac_chan_handle *handle, struct capi_value *scale,
				      uint32_t *nb);

/**
 * @brief Power the DAC channel down or up. A powered down channel outputs as
 *        its powerdown mode says, and keeps its code.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] powerdown True to power down, false to power up.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_set_powerdown(struct capi_dac_chan_handle *handle, bool powerdown);

/**
 * @brief Gets whether the DAC channel is powered down.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] powerdown True when powered down.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_powerdown(struct capi_dac_chan_handle *handle, bool *powerdown);

/**
 * @brief Sets what the DAC channel outputs when powered down.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] mode The mode: one of capi_dac_chan_get_powerdown_mode_available()'s.
 * @return int 0 for success, -EINVAL for a mode the part does not have, or
 *         error code.
 */
int capi_dac_chan_set_powerdown_mode(struct capi_dac_chan_handle *handle,
				     const struct capi_dac_powerdown_mode *mode);

/**
 * @brief Gets what the DAC channel outputs when powered down.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] mode The mode.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_powerdown_mode(struct capi_dac_chan_handle *handle,
				     struct capi_dac_powerdown_mode *mode);

/**
 * @brief Gets the powerdown modes the DAC channel has.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] modes The modes.
 * @param [in,out] nb In: the room in modes; out: how many modes there are.
 * @return int 0 for success, -ENOSPC if modes has too little room (nb says
 *         how much it needs), or error code.
 */
int capi_dac_chan_get_powerdown_mode_available(struct capi_dac_chan_handle *handle,
					       struct capi_dac_powerdown_mode *modes, uint32_t *nb);

/**
 * @brief Set the DAC's sample rate, on a part with a rate of the DAC (see the
 *        file's description): the rate a stream's scans are output at.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] hz Sample rate in hertz: one of
 *             capi_dac_get_samples_hz_available()'s, as a value of any type.
 * @return int 0 for success, -EINVAL for a rate not in the list, -EBUSY
 *         while a stream is on, -ENOSYS on a part with a rate per channel,
 *         or another error code.
 */
int capi_dac_set_samples_hz(struct capi_dac_handle *handle, const struct capi_value *hz);

/**
 * @brief Get the DAC's sample rate: the rate of a stream's scans. On a part
 *        with a rate per channel, it follows from the channels' rates: those
 *        of the stream's channels, or without a stream, of the channels
 *        initialized.
 *
 * @param [in] handle Points to the DAC context.
 * @param [out] hz Sample rate in hertz.
 * @return int 0 for success, -EINVAL on a part with a rate per channel and
 *         no channel to give it, or another error code.
 */
int capi_dac_get_samples_hz(struct capi_dac_handle *handle, struct capi_value *hz);

/**
 * @brief Get the sample rates the DAC can be set to, on a part with a rate
 *        of the DAC.
 *
 * @param [in] handle Points to the DAC context.
 * @param [out] hz The rates, in hertz.
 * @param [in,out] nb In: the room in hz; out: how many rates there are.
 * @return int 0 for success, -ENOSPC if hz has too little room (nb says how
 *         much it needs), -ENOSYS on a part with a rate per channel, or
 *         another error code.
 */
int capi_dac_get_samples_hz_available(struct capi_dac_handle *handle, struct capi_value *hz,
				      uint32_t *nb);

/**
 * @brief Set the rate the DAC channel is updated at, on a part with a rate
 *        per channel (see the file's description); a part with a rate of the
 *        DAC has capi_dac_set_samples_hz() instead.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [in] hz Sample rate in hertz: one of
 *             capi_dac_chan_get_samples_hz_available()'s, as a value of any
 *             type.
 * @return int 0 for success, -EINVAL for a rate not in the list, -EBUSY
 *         while the channel is in a stream, -ENOSYS on a part without a rate
 *         per channel, or another error code.
 */
int capi_dac_chan_set_samples_hz(struct capi_dac_chan_handle *handle, const struct capi_value *hz);

/**
 * @brief Get the rate the DAC channel is updated at, on a part with a rate
 *        per channel.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] hz Sample rate in hertz.
 * @return int 0 for success or error code.
 */
int capi_dac_chan_get_samples_hz(struct capi_dac_chan_handle *handle, struct capi_value *hz);

/**
 * @brief Get the rates the DAC channel can be set to, on a part with a rate
 *        per channel.
 *
 * @param [in] handle Points to the DAC channel context.
 * @param [out] hz The rates, in hertz.
 * @param [in,out] nb In: the room in hz; out: how many rates there are.
 * @return int 0 for success, -ENOSPC if hz has too little room (nb says how
 *         much it needs), or error code.
 */
int capi_dac_chan_get_samples_hz_available(struct capi_dac_chan_handle *handle,
					   struct capi_value *hz, uint32_t *nb);

/**
 * @struct capi_dac_ops
 * @brief Operation jump table for the DAC. An op left NULL is not supported:
 *        its call returns -ENOSYS, but for chan_get_offset, whose offset is
 *        then 0.
 */
struct capi_dac_ops {
	/** See capi_dac_init() */
	int (*init)(struct capi_dac_handle **handle, const struct capi_dac_config *config);
	/** See capi_dac_deinit() */
	int (*deinit)(struct capi_dac_handle *handle);
	/** See capi_dac_power_on() */
	int (*power_on)(struct capi_dac_handle *handle);
	/** See capi_dac_power_off() */
	int (*power_off)(struct capi_dac_handle *handle);
	/** See capi_dac_set_vref_source() */
	int (*set_vref_source)(struct capi_dac_handle *handle, enum capi_dac_vref_src src);
	/** See capi_dac_get_vref_source() */
	int (*get_vref_source)(struct capi_dac_handle *handle, enum capi_dac_vref_src *src);
	/** See capi_dac_set_calibration() */
	int (*set_calibration)(struct capi_dac_handle *handle, uint8_t *cal_data);
	/** See capi_dac_chan_init() */
	int (*chan_init)(struct capi_dac_chan_handle **handle,
			 const struct capi_dac_chan_config *config);
	/** See capi_dac_chan_deinit() */
	int (*chan_deinit)(struct capi_dac_chan_handle *handle);
	/** See capi_dac_chan_get_offset() */
	int (*chan_get_offset)(struct capi_dac_chan_handle *handle, struct capi_value *offset);
	/** See capi_dac_chan_set_calibbias() */
	int (*chan_set_calibbias)(struct capi_dac_chan_handle *handle, int32_t bias);
	/** See capi_dac_chan_get_calibbias() */
	int (*chan_get_calibbias)(struct capi_dac_chan_handle *handle, int32_t *bias);
	/** See capi_dac_chan_set_calibscale() */
	int (*chan_set_calibscale)(struct capi_dac_chan_handle *handle,
				   const struct capi_value *scale);
	/** See capi_dac_chan_get_calibscale() */
	int (*chan_get_calibscale)(struct capi_dac_chan_handle *handle, struct capi_value *scale);
	/** See capi_dac_chan_write() */
	int (*chan_write)(struct capi_dac_chan_handle *handle, int32_t code);
	/** See capi_dac_stream_enable() */
	int (*stream_enable)(struct capi_dac_handle *handle, struct capi_dac_chan_handle **chans,
			     uint32_t nb_chans);
	/** See capi_dac_stream_disable() */
	int (*stream_disable)(struct capi_dac_handle *handle);
	/** See capi_dac_stream_get_format() */
	int (*stream_get_format)(struct capi_dac_handle *handle,
				 struct capi_stream_chan_format *fmts, uint32_t *nb,
				 uint32_t *scan_bytes);
	/** See capi_dac_write_samples() */
	int (*write_samples)(struct capi_dac_handle *handle, const void *buf, uint32_t nb_scans,
			     uint32_t timeout_ms);
	/** See capi_dac_chan_set_calibration() */
	int (*chan_set_calibration)(const struct capi_dac_chan_handle *handle,
				    struct capi_dac_chan_calibration *cal);
	/** See capi_dac_chan_get_calibration() */
	int (*chan_get_calibration)(const struct capi_dac_chan_handle *handle,
				    struct capi_dac_chan_calibration *cal);
	/** See capi_dac_attach_callback() */
	int (*capi_dac_attach_callback)(struct capi_dac_chan_handle *handle,
					capi_dac_callback_t cb);
	/** See capi_dac_chan_read() */
	int (*chan_read)(struct capi_dac_chan_handle *handle, int32_t *code);
	/** See capi_dac_chan_get_scale() */
	int (*chan_get_scale)(struct capi_dac_chan_handle *handle, struct capi_value *scale);
	/** See capi_dac_chan_set_scale() */
	int (*chan_set_scale)(struct capi_dac_chan_handle *handle, const struct capi_value *scale);
	/** See capi_dac_chan_get_scale_available() */
	int (*chan_get_scale_available)(struct capi_dac_chan_handle *handle,
					struct capi_value *scale, uint32_t *nb);
	/** See capi_dac_chan_set_powerdown() */
	int (*chan_set_powerdown)(struct capi_dac_chan_handle *handle, bool powerdown);
	/** See capi_dac_chan_get_powerdown() */
	int (*chan_get_powerdown)(struct capi_dac_chan_handle *handle, bool *powerdown);
	/** See capi_dac_chan_set_powerdown_mode() */
	int (*chan_set_powerdown_mode)(struct capi_dac_chan_handle *handle,
				       const struct capi_dac_powerdown_mode *mode);
	/** See capi_dac_chan_get_powerdown_mode() */
	int (*chan_get_powerdown_mode)(struct capi_dac_chan_handle *handle,
				       struct capi_dac_powerdown_mode *mode);
	/** See capi_dac_chan_get_powerdown_mode_available() */
	int (*chan_get_powerdown_mode_available)(struct capi_dac_chan_handle *handle,
						 struct capi_dac_powerdown_mode *modes,
						 uint32_t *nb);
	/** See capi_dac_set_samples_hz() */
	int (*set_samples_hz)(struct capi_dac_handle *handle, const struct capi_value *hz);
	/** See capi_dac_get_samples_hz() */
	int (*get_samples_hz)(struct capi_dac_handle *handle, struct capi_value *hz);
	/** See capi_dac_get_samples_hz_available() */
	int (*get_samples_hz_available)(struct capi_dac_handle *handle, struct capi_value *hz,
					uint32_t *nb);
	/** See capi_dac_chan_set_samples_hz() */
	int (*chan_set_samples_hz)(struct capi_dac_chan_handle *handle,
				   const struct capi_value *hz);
	/** See capi_dac_chan_get_samples_hz() */
	int (*chan_get_samples_hz)(struct capi_dac_chan_handle *handle, struct capi_value *hz);
	/** See capi_dac_chan_get_samples_hz_available() */
	int (*chan_get_samples_hz_available)(struct capi_dac_chan_handle *handle,
					     struct capi_value *hz, uint32_t *nb);
	/** See capi_dac_reg_read() */
	int (*reg_read)(struct capi_dac_handle *handle, uint32_t reg, uint32_t *val);
	/** See capi_dac_reg_write() */
	int (*reg_write)(struct capi_dac_handle *handle, uint32_t reg, uint32_t val);
};

/**
 * @brief Read one of the part's registers, for debugging.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] reg The register's address.
 * @param [out] val The register's value, right-aligned.
 * @return int 0 for success, -EINVAL for a register the part does not have,
 *         -EPERM for one it does not read, or another error code.
 */
int capi_dac_reg_read(struct capi_dac_handle *handle, uint32_t reg, uint32_t *val);

/**
 * @brief Write one of the part's registers, for debugging. The driver does
 *        not track what the write changes.
 *
 * @param [in] handle Points to the DAC context.
 * @param [in] reg The register's address.
 * @param [in] val The value to write, right-aligned.
 * @return int 0 for success, -EINVAL for a register the part does not have,
 *         -EPERM for one it does not write, or another error code.
 */
int capi_dac_reg_write(struct capi_dac_handle *handle, uint32_t reg, uint32_t val);

#if defined(__cplusplus)
}
#endif

#endif /* CAPI_DAC_H_ */
