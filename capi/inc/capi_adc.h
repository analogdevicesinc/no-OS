/*
 * Copyright (c) 2024-2025 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_adc.h
 * @brief Common HAL ADC. This is the generic portion of an ADC which
 *        will be covered by all ADC drivers. Other specific features will be
 *        extend the interface based on the HW design.
 *
 * Sample rate. A part has one of two:
 * - a rate of the ADC (most parts: SAR, simultaneous sampling, a single
 *   sigma-delta channel ...): capi_adc_set_samples_hz() sets it, and it is
 *   the rate of a stream's scans. The driver leaves the channel rate ops
 *   NULL.
 * - a rate per channel (a multiplexed sigma-delta part whose channels each
 *   have their own filter and output data rate):
 *   capi_adc_chan_set_samples_hz() sets a channel's, the rate it converts
 *   at. A stream converts its channels one after the other, so its scan
 *   rate follows from theirs: capi_adc_get_samples_hz() gives it, and the
 *   driver leaves set_samples_hz NULL.
 */

#ifndef _CAPI_ADC_H_
#define _CAPI_ADC_H_

#include <stdbool.h>
#include <stdint.h>
#include <capi_stream.h>
#include <capi_value.h>

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Enumeration of the ADC event that caused a call to the
 *        asynchronous callback function.
 */
enum capi_adc_event {
	CAPI_ADC_EVENT_DATA_RDY, /**< Data read is complete. */
	CAPI_ADC_EVENT_TIMEOUT,  /**< A timeout event occured on the interface. */
	CAPI_ADC_EVENT_MAX       /**< Max value. */
};

/**
 * @brief Enumeration of the ADC Clock which can be either
 *         from an internal source or an external source
 */
enum capi_adc_clock {
	CAPI_ADC_INTERNAL_CLOCK, /**< Internal clock source. */
	CAPI_ADC_EXTERNAL_CLOCK, /**< External clock source. */
	CAPI_ADC_CLOCK_MAX       /**< Max value. */
};

/**
 * @brief Enumeration of the clock polarity of the input clock.
 */
enum capi_adc_clock_polarity {
	CAPI_ADC_CLOCK_POLARITY_NEG, /**< Negative polarity. */
	CAPI_ADC_CLOCK_POLARITY_POS, /**< Posifitve poloarity. */
	CAPI_ADC_CLOCK_POLARITY_MAX  /**< Max value. */
};

/**
 * @brief Enumeration of the clock polarity of the input clock.
 */
enum capi_adc_vref_src {
	CAPI_ADC_VREF_SOURCE_EXTERNAL, /**< VREF comes from external source. */
	CAPI_ADC_VREF_SOURCE_INTERNAL, /**< VREF generated internally. */
	CAPI_ADC_VREF_SOURCE_MAX       /**< Max value. */
};

/**
 * @brief ADC Callback.
 *
 * @param [in] event Specifies the event that prompted the callback.
 * @param [in] arg Points to application defined argument.
 * @param [in] event_extra Optional information from the driver.
 */
typedef void (*capi_adc_callback_t)(enum capi_adc_event event, void *arg, int event_extra);

/**
 * @struct capi_adc_config
 * @brief Structure that holds the ADC configuration.
 */
struct capi_adc_config {
	/** Identifies the instance. */
	uint32_t identifier;
	/** ADC ID. */
	uint32_t adc_id;
	/** Interrupt request ID. */
	uint32_t adc_ctrl_id;
	/** Input clock */
	enum capi_adc_clock input_clock;
	/** Clock Polarity */
	enum capi_adc_clock_polarity clock_polarity;
	/** Platform specific ADC platform ops structure. */
	const struct capi_adc_ops *adc_ops;
	/**
	 * This is intended to store ADC specific configurations,
	 * it should not be a reference to any peripheral descriptor.
	 */
	void *extra;
};

/**
 * @struct capi_adc_handle
 * @brief Structure for ADC context.
 */
struct capi_adc_handle {
	/** If true, the driver is owner of handle memory. */
	bool init_allocated;
	/** Lock */
	void *lock;
	/** Platform specific ADC platform ops structure. */
	const struct capi_adc_ops *adc_ops;
	/** This is intended to store ADC specific configurations. */
	void *extra;
};

/**
 * @struct capi_adc_chan_calibration
 * @brief A channel's calibration, all at once: its calibbias and calibscale
 *        (capi_adc_chan_set_calibbias(), capi_adc_chan_set_calibscale()) and
 *        its phase.
 */
struct capi_adc_chan_calibration {
	/** Bias added to the channel's codes, in codes. */
	int32_t calibbias;
	/** Scale the channel's codes are multiplied by (1: none). */
	struct capi_value calibscale;
	/** Phase to be used for offset into measurement time. */
	uint32_t phase;
};

/**
 * @struct capi_adc_chan_config
 * @brief Structure that holds the ADC Channel configuration.
 */
struct capi_adc_chan_config {
	/** ADC. */
	struct capi_adc_handle *adc_handle;
	/** If true, the driver is the owner of the handle memory. */
	bool init_allocated;
	/** Identifies the channel. */
	uint32_t chan_id;
	/** Resolution in bits, where the part has a choice; chan_init sets the
	 *  handle's resolution to the one it gives. */
	uint8_t resolution;
	/** This is intended to store ADC channel specific configurations. */
	void *extra;
};

/**
 * @struct capi_adc_chan_handle
 * @brief Structure that contains the context of an ADC channel.
 */
struct capi_adc_chan_handle {
	/** ADC handle */
	struct capi_adc_handle *adc_handle;
	/** Channel identifier. */
	uint32_t chan_id;
	/** The channel's codes, set by the driver's chan_init: the part's
	 *  codes as it gives them, in its coding. A code is an int32_t in CPU
	 *  byte order holding resolution bits, right-aligned: two's
	 *  complement, sign extended, when is_signed, else from 0 to
	 *  2^resolution - 1 (resolution up to 31). However the part's register
	 *  holds it, capi_adc_chan_read() gives codes in this form; a stream's
	 *  buffer holds them as capi_adc_stream_get_format() says, the same
	 *  codes decoded. A part whose bipolar codes are offset binary has
	 *  unsigned codes and an offset (capi_adc_chan_get_offset()): mV =
	 *  (code + offset) * scale. A 32-bit part's offset binary codes do not
	 *  fit an int32_t: its driver gives them, read and streamed alike, in
	 *  two's complement (the top bit flipped), is_signed, with offset 0. */
	uint8_t resolution;
	/** The codes are two's complement (see resolution). */
	bool is_signed;
	/** Data pointer. */
	uint32_t *data;
	/** Callback pointer. */
	capi_adc_callback_t callback;
	/** Callback argument. */
	void *callback_arg;
	/** Extra information if needed */
	void *extra;
};

/**
 * @struct capi_adc_ops
 * @brief Operation jump table for the ADC. An op left NULL is not supported:
 *        its call returns -ENOSYS, but for chan_get_offset, whose offset is
 *        then 0.
 */
struct capi_adc_ops {
	/** See capi_adc_init() */
	int (*init)(struct capi_adc_handle **handle, const struct capi_adc_config *config);
	/** See capi_adc_deinit() */
	int (*deinit)(struct capi_adc_handle *handle);
	/** See capi_adc_power_on() */
	int (*power_on)(struct capi_adc_handle *handle);
	/** See capi_adc_power_off() */
	int (*power_off)(struct capi_adc_handle *handle);
	/** See capi_adc_is_power_on() */
	int (*is_power_on)(struct capi_adc_handle *handle, bool *is_on);
	/** See capi_adc_set_vref_source() */
	int (*set_vref_source)(struct capi_adc_handle *handle, enum capi_adc_vref_src src);
	/** See capi_adc_get_vref_source() */
	int (*get_vref_source)(struct capi_adc_handle *handle, enum capi_adc_vref_src *src);
	/** See capi_adc_set_oversampling() */
	int (*set_oversampling)(struct capi_adc_handle *handle, uint32_t ratio);
	/** See capi_adc_get_oversampling() */
	int (*get_oversampling)(struct capi_adc_handle *handle, uint32_t *ratio);
	/** See capi_adc_get_oversampling_available() */
	int (*get_oversampling_available)(struct capi_adc_handle *handle, uint32_t *ratios,
					  uint32_t *nb);
	/** See capi_adc_set_calibration() */
	int (*set_calibration)(struct capi_adc_handle *handle, uint8_t *cal_data);
	/** See capi_adc_chan_init() */
	int (*chan_init)(struct capi_adc_chan_handle **handle,
			 const struct capi_adc_chan_config *config);
	/** See capi_adc_chan_deinit() */
	int (*chan_deinit)(struct capi_adc_chan_handle *handle);
	/** See capi_adc_chan_get_offset() */
	int (*chan_get_offset)(struct capi_adc_chan_handle *handle, struct capi_value *offset);
	/** See capi_adc_chan_set_calibbias() */
	int (*chan_set_calibbias)(struct capi_adc_chan_handle *handle, int32_t bias);
	/** See capi_adc_chan_get_calibbias() */
	int (*chan_get_calibbias)(struct capi_adc_chan_handle *handle, int32_t *bias);
	/** See capi_adc_chan_set_calibscale() */
	int (*chan_set_calibscale)(struct capi_adc_chan_handle *handle,
				   const struct capi_value *scale);
	/** See capi_adc_chan_get_calibscale() */
	int (*chan_get_calibscale)(struct capi_adc_chan_handle *handle, struct capi_value *scale);
	/** See capi_adc_chan_get_scale() */
	int (*chan_get_scale)(struct capi_adc_chan_handle *handle, struct capi_value *scale);
	/** See capi_adc_chan_set_scale() */
	int (*chan_set_scale)(struct capi_adc_chan_handle *handle, const struct capi_value *scale);
	/** See capi_adc_chan_get_scale_available() */
	int (*chan_get_scale_available)(struct capi_adc_chan_handle *handle,
					struct capi_value *scale, uint32_t *nb);
	/** See capi_adc_chan_set_samples_hz() */
	int (*chan_set_samples_hz)(struct capi_adc_chan_handle *handle,
				   const struct capi_value *hz);
	/** See capi_adc_chan_get_samples_hz() */
	int (*chan_get_samples_hz)(struct capi_adc_chan_handle *handle, struct capi_value *hz);
	/** See capi_adc_chan_get_samples_hz_available() */
	int (*chan_get_samples_hz_available)(struct capi_adc_chan_handle *handle,
					     struct capi_value *hz, uint32_t *nb);
	/** See capi_adc_chan_read() */
	int (*chan_read)(struct capi_adc_chan_handle *handle, int32_t *data);
	/** See capi_adc_chan_read_async() */
	int (*chan_read_async)(struct capi_adc_chan_handle *handle, capi_adc_callback_t callback,
			       void *data);
	/** See capi_adc_chan_set_calibration() */
	int (*chan_set_calibration)(const struct capi_adc_chan_handle *handle,
				    struct capi_adc_chan_calibration *cal);
	/** See capi_adc_chan_get_calibration() */
	int (*chan_get_calibration)(const struct capi_adc_chan_handle *handle,
				    struct capi_adc_chan_calibration *cal);
	/** See capi_adc_set_samples_hz() */
	int (*set_samples_hz)(struct capi_adc_handle *handle, const struct capi_value *hz);
	/** See capi_adc_get_samples_hz() */
	int (*get_samples_hz)(struct capi_adc_handle *handle, struct capi_value *hz);
	/** See capi_adc_get_samples_hz_available() */
	int (*get_samples_hz_available)(struct capi_adc_handle *handle, struct capi_value *hz,
					uint32_t *nb);
	/** See capi_adc_stream_enable() */
	int (*stream_enable)(struct capi_adc_handle *handle, struct capi_adc_chan_handle **chans,
			     uint32_t nb_chans);
	/** See capi_adc_stream_disable() */
	int (*stream_disable)(struct capi_adc_handle *handle);
	/** See capi_adc_stream_get_format() */
	int (*stream_get_format)(struct capi_adc_handle *handle,
				 struct capi_stream_chan_format *fmts, uint32_t *nb,
				 uint32_t *scan_bytes);
	/** See capi_adc_read_samples() */
	int (*read_samples)(struct capi_adc_handle *handle, void *buf, uint32_t nb_scans,
			    uint32_t timeout_ms);
	/** See capi_adc_reg_read() */
	int (*reg_read)(struct capi_adc_handle *handle, uint32_t reg, uint32_t *val);
	/** See capi_adc_reg_write() */
	int (*reg_write)(struct capi_adc_handle *handle, uint32_t reg, uint32_t val);
};

/**
 * @brief Initialize an instance of the ADC.
 *
 * @param [in out] handle Points to a pointer of the context structure. If this
 *                 pointer is set to NULL, then the ADC will allocate
 *	               the context structure and be the owner. If the pointer
 *	               is not NULL, the application has allocated the structure and is
 *	               the owner.
 * @param [in] config Points to the configuration for the ADC.
 * @return int 0 for success or error code.
 */
int capi_adc_init(struct capi_adc_handle **handle, struct capi_adc_config *config);

/**
 * @brief Deinitialize the ADC, disable, and bring to default settings.
 *
 * @param [in] handle Points to the ADC context.
 * @return int 0 for success or error code.
 */
int capi_adc_deinit(struct capi_adc_handle *handle);

/**
 * @brief Power up the ADC.
 *
 * @param [in] handle Points to the ADC context.
 * @return int 0 for success or error code.
 */
int capi_adc_power_on(struct capi_adc_handle *handle);

/**
 * @brief Power off the ADC.
 *
 * @param [in] handle Points to the ADC context.
 * @return int 0 for success or error code.
 */
int capi_adc_power_off(struct capi_adc_handle *handle);

/**
 * @brief Return the power state of the ADC.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] is_on True when the ADC is powered on.
 * @return int 0 for success or error code.
 */
int capi_adc_is_power_on(struct capi_adc_handle *handle, bool *is_on);

/**
 * @brief Set the voltage reference source to internal or external sources.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] src The source of the Voltage reference.
 * @return int 0 for success or error code.
 */
int capi_adc_set_vref_source(struct capi_adc_handle *handle, enum capi_adc_vref_src src);

/**
 * @brief Get the current voltage reference source.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] src Points to where the source is stored.
 * @return int 0 for success or error code.
 */
int capi_adc_get_vref_source(struct capi_adc_handle *handle, enum capi_adc_vref_src *src);

/**
 * @brief Set the number of conversions the ADC averages into each code, for
 *        all channels.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] ratio The number: one of capi_adc_get_oversampling_available()'s.
 * @return int 0 for success, -EINVAL for a ratio the part does not have,
 *         -EBUSY while a stream is on, or another error code.
 */
int capi_adc_set_oversampling(struct capi_adc_handle *handle, uint32_t ratio);

/**
 * @brief Get the number of conversions the ADC averages into each code.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] ratio The number; 1 when it does not average.
 * @return int 0 for success or error code.
 */
int capi_adc_get_oversampling(struct capi_adc_handle *handle, uint32_t *ratio);

/**
 * @brief Get the oversampling ratios the ADC has.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] ratios The ratios.
 * @param [in,out] nb In: the room in ratios; out: how many there are.
 * @return int 0 for success, -ENOSPC if ratios has too little room (nb says
 *         how much it needs), or error code.
 */
int capi_adc_get_oversampling_available(struct capi_adc_handle *handle, uint32_t *ratios,
					uint32_t *nb);

/**
 * @brief Get the current voltage reference source.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] cal_data Points to the calibration data.
 * @return int 0 for success or error code.
 */
int capi_adc_set_calibration(struct capi_adc_handle *handle, uint8_t *cal_data);

/**
 * @brief Initialize an ADC channel.
 *
 * @param [in out] handle Points to the ADC channel context.
 * @param [in] config Points to the channel configuration parameters.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_init(struct capi_adc_chan_handle **handle,
		       const struct capi_adc_chan_config *config);

/**
 * @brief Disable the ADC channel and free its context. Deinitializing a
 *        channel of the stream stops the stream.
 *
 * @param [in] handle Points to the ADC channel context.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_deinit(struct capi_adc_chan_handle *handle);

/**
 * @brief Get the channel's offset: the code value of 0 mV, negated: mV =
 *        (code + offset) * scale, for a code as capi_adc_chan_read() and a
 *        stream give it. Not a setting: the part's coding (offset binary:
 *        -2^(resolution - 1); 0 for a 32-bit part, whose codes its driver
 *        gives in two's complement), which may follow its configuration (a
 *        bipolar or unipolar input). A driver without chan_get_offset has
 *        none: the offset is then 0.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] offset The offset, in codes.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_get_offset(struct capi_adc_chan_handle *handle, struct capi_value *offset);

/**
 * @brief Set the calibration bias the part adds to each of the channel's
 *        codes (an offset register ...): capi_adc_chan_read() and a
 *        stream's codes have it alike. A value past the part's range is
 *        clamped to it.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [in] bias The bias, in codes.
 * @return int 0 for success, -EBUSY while the channel is in a stream, or
 *         another error code.
 */
int capi_adc_chan_set_calibbias(struct capi_adc_chan_handle *handle, int32_t bias);

/**
 * @brief Get the calibration bias the part adds to each of the channel's
 *        codes.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] bias The bias, in codes.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_get_calibbias(struct capi_adc_chan_handle *handle, int32_t *bias);

/**
 * @brief Set the calibration scale the part multiplies each of the
 *        channel's codes by (a gain register ...): capi_adc_chan_read() and
 *        a stream's codes have it alike; scale (capi_adc_chan_get_scale())
 *        does not change with it. The part may round it.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [in] scale The factor: 1 for none.
 * @return int 0 for success, -EINVAL for one the part cannot apply, -EBUSY
 *         while the channel is in a stream, or another error code.
 */
int capi_adc_chan_set_calibscale(struct capi_adc_chan_handle *handle,
				 const struct capi_value *scale);

/**
 * @brief Get the calibration scale the part multiplies each of the
 *        channel's codes by.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] scale The factor: 1 for none.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_get_calibscale(struct capi_adc_chan_handle *handle, struct capi_value *scale);

/**
 * @brief Gets the scale of the ADC channel: mV = (code + offset) * scale,
 *        for a code as capi_adc_chan_read() gives it, the offset
 *        capi_adc_chan_get_offset()'s (0 for two's complement and unipolar
 *        codes).
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] scale The scale, in millivolts per code.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_get_scale(struct capi_adc_chan_handle *handle, struct capi_value *scale);

/**
 * @brief Sets the scale of the ADC channel, which selects its gain or range.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [in] scale The scale, in millivolts per code: one of
 *             capi_adc_chan_get_scale_available()'s.
 * @return int 0 for success, -EINVAL for a scale not in the list, -EBUSY
 *         while the channel is in a stream, or another error code.
 */
int capi_adc_chan_set_scale(struct capi_adc_chan_handle *handle, const struct capi_value *scale);

/**
 * @brief Gets the scales the ADC channel can be set to.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] scale The scales, in millivolts per code.
 * @param [in,out] nb In: the room in scale; out: how many scales there are.
 * @return int 0 for success, -ENOSPC if scale has too little room (nb says
 *         how much it needs), or error code.
 */
int capi_adc_chan_get_scale_available(struct capi_adc_chan_handle *handle, struct capi_value *scale,
				      uint32_t *nb);

/**
 * @brief Sets the rate the ADC channel converts at, on a part with a rate
 *        per channel (see the file's description); a part with a rate of
 *        the ADC has capi_adc_set_samples_hz() instead.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [in] hz Sample rate in hertz: one of
 *             capi_adc_chan_get_samples_hz_available()'s, as a value of any
 *             type.
 * @return int 0 for success, -EINVAL for a rate not in the list, -EBUSY
 *         while the channel is in a stream, -ENOSYS on a part without a
 *         rate per channel, or another error code.
 */
int capi_adc_chan_set_samples_hz(struct capi_adc_chan_handle *handle, const struct capi_value *hz);

/**
 * @brief Gets the rate the ADC channel converts at, on a part with a rate
 *        per channel.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] hz Sample rate in hertz.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_get_samples_hz(struct capi_adc_chan_handle *handle, struct capi_value *hz);

/**
 * @brief Gets the rates the ADC channel can be set to, on a part with a
 *        rate per channel.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] hz The rates, in hertz.
 * @param [in,out] nb In: the room in hz; out: how many rates there are.
 * @return int 0 for success, -ENOSPC if hz has too little room (nb says how
 *         much it needs), or error code.
 */
int capi_adc_chan_get_samples_hz_available(struct capi_adc_chan_handle *handle,
					   struct capi_value *hz, uint32_t *nb);

/**
 * @brief Reads a sample from the ADC channel.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] data The code.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_read(struct capi_adc_chan_handle *handle, int32_t *data);

/**
 * @brief Starts an non-blocking asynchronous read of data from the ADC channel. When
 *        the read is complete, the callback will be called.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [in] callback Defines the function to call when asynchronous data read is complete.
 * @param [in] data POints to the location where ADC data will be stored.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_read_async(struct capi_adc_chan_handle *handle, capi_adc_callback_t callback,
			     void *data);

/**
 * @brief Sets the channel's calibration all at once: as
 *        capi_adc_chan_set_calibbias() and capi_adc_chan_set_calibscale(),
 *        and its phase.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [in] cal Holds the calibration data for the channel.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_set_calibration(const struct capi_adc_chan_handle *handle,
				  struct capi_adc_chan_calibration *cal);

/**
 * @brief Gets the channel's calibration all at once.
 *
 * @param [in] handle Points to the ADC channel context.
 * @param [out] cal Holds the calibration data for the channel.
 * @return int 0 for success or error code.
 */
int capi_adc_chan_get_calibration(const struct capi_adc_chan_handle *handle,
				  struct capi_adc_chan_calibration *cal);

/**
 * @brief Sets the sample rate of the ADC, on a part with a rate of the ADC
 *        (see the file's description): how often it converts its channels,
 *        and the rate of a stream's scans.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] hz Sample rate in hertz: one of
 *             capi_adc_get_samples_hz_available()'s, as a value of any type.
 * @return int 0 for success, -EINVAL for a rate not in the list, -EBUSY
 *         while a stream is on, -ENOSYS on a part with a rate per channel,
 *         or another error code.
 */
int capi_adc_set_samples_hz(struct capi_adc_handle *handle, const struct capi_value *hz);

/**
 * @brief Gets the sample rate of the ADC: the rate of a stream's scans. On a
 *        part with a rate per channel, it follows from the channels' rates:
 *        those of the stream's channels, or without a stream, of the
 *        channels initialized.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] hz Sample rate in hertz.
 * @return int 0 for success, -EINVAL on a part with a rate per channel and
 *         no channel to give it, or another error code.
 */
int capi_adc_get_samples_hz(struct capi_adc_handle *handle, struct capi_value *hz);

/**
 * @brief Gets the sample rates the ADC can be set to, on a part with a rate
 *        of the ADC.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] hz The rates, in hertz.
 * @param [in,out] nb In: the room in hz; out: how many rates there are.
 * @return int 0 for success, -ENOSPC if hz has too little room (nb says how
 *         much it needs), -ENOSYS on a part with a rate per channel, or
 *         another error code.
 */
int capi_adc_get_samples_hz_available(struct capi_adc_handle *handle, struct capi_value *hz,
				      uint32_t *nb);

/**
 * @brief Start a stream of the channels in chans: the ADC keeps a scan (a
 *        code of each) per sample period for capi_adc_read_samples().
 *        Enabling a running stream restarts it, dropping the scans kept.
 *        While it is on, the settings its scans depend on (such as the
 *        stream's channels' sample rates and calibration, the ADC's sample
 *        rate, the oversampling ratio) cannot change: their setters return
 *        -EBUSY.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] chans The channels, of this ADC, each once (-EINVAL), in scan
 *             order; a part with a fixed conversion order may require that
 *             order (-EINVAL).
 * @param [in] nb_chans Number of channels in chans.
 * @return int 0 for success or error code.
 */
int capi_adc_stream_enable(struct capi_adc_handle *handle, struct capi_adc_chan_handle **chans,
			   uint32_t nb_chans);

/**
 * @brief Stop the stream.
 *
 * @param [in] handle Points to the ADC context.
 * @return int 0 for success or error code.
 */
int capi_adc_stream_disable(struct capi_adc_handle *handle);

/**
 * @brief Get how the stream's scans are stored in capi_adc_read_samples()'s
 *        buffer: the size of a scan and, for each channel of the stream in
 *        its order, where and how its code is (capi_stream_decode()). A scan
 *        may hold more than the codes (status, padding).
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] fmts The channels' formats, fmts[k] for the stream's chans[k].
 * @param [in,out] nb In: the room in fmts; out: the number of channels.
 * @param [out] scan_bytes The size of a scan, in bytes.
 * @return int 0 for success, -ENOSPC if fmts has too little room (nb says
 *         how much it needs), -EINVAL without a stream, -EIO for a format
 *         the driver gives that cannot be used (capi_stream_formats_valid(),
 *         or more channels than the room in fmts), or another error code.
 */
int capi_adc_stream_get_format(struct capi_adc_handle *handle, struct capi_stream_chan_format *fmts,
			       uint32_t *nb, uint32_t *scan_bytes);

/**
 * @brief Read the next scans of the stream, as the part stores them:
 *        capi_adc_stream_get_format() says how. The driver does not convert
 *        them, but a 32-bit part's offset binary codes, which it gives in
 *        two's complement (capi_adc_chan_handle). Scans are consecutive
 *        across calls, and only whole scans are read. The call waits up to
 *        timeout_ms for the nb_scans: 0 gives the scans already there,
 *        without waiting, and CAPI_STREAM_WAIT_FOREVER waits for them all.
 *        If the driver dropped any, the call fails with -EOVERFLOW and the
 *        stream must be enabled again.
 *
 * @param [in] handle Points to the ADC context.
 * @param [out] buf The scans: nb_scans times the format's scan_bytes.
 * @param [in] nb_scans Number of scans to read, at most INT32_MAX.
 * @param [in] timeout_ms How long to wait for them, in ms.
 * @return int The number of scans read: nb_scans, or fewer (0 too) when the
 *         timeout passed first; -EOVERFLOW for scans dropped, -EINVAL
 *         without a stream or for more than INT32_MAX scans, or another
 *         error code.
 */
int capi_adc_read_samples(struct capi_adc_handle *handle, void *buf, uint32_t nb_scans,
			  uint32_t timeout_ms);

/**
 * @brief Read one of the part's registers, for debugging.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] reg The register's address.
 * @param [out] val The register's value, right-aligned.
 * @return int 0 for success, -EINVAL for a register the part does not have,
 *         -EPERM for one it does not read, or another error code.
 */
int capi_adc_reg_read(struct capi_adc_handle *handle, uint32_t reg, uint32_t *val);

/**
 * @brief Write one of the part's registers, for debugging. The driver does
 *        not track what the write changes.
 *
 * @param [in] handle Points to the ADC context.
 * @param [in] reg The register's address.
 * @param [in] val The value to write, right-aligned.
 * @return int 0 for success, -EINVAL for a register the part does not have,
 *         -EPERM for one it does not write, or another error code.
 */
int capi_adc_reg_write(struct capi_adc_handle *handle, uint32_t reg, uint32_t val);

#if defined(__cplusplus)
}
#endif

#endif /* _CAPI_ADC_H_ */
