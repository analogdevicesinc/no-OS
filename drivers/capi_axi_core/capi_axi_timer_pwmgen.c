/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Implementation of the AXI PWM generator CAPI timer backend.
 *
 * The axi_pwm_gen core has one RESET bit for the whole generator and, per
 * channel, period, duty and offset registers, all counted in ticks of the
 * core's ext_clk. Writes to these registers are staged: the channels switch
 * to the new values together when LOAD_CONFIG is written, so a running
 * output never shows a half-updated period/duty pair. Two register layouts
 * exist, selected from CORE_VERSION: v1 (4 interleaved channels) and v2
 * (16 banked channels).
 *
 * CAPI timer operations map to:
 *   - init: confirm an axi_pwm_gen sits at the base address: CORE_MAGIC
 *     must read 0x601A3471 ("PLSG", fixed in the HDL). Then read the
 *     channel count, clear RESET and confirm the core answers: a value
 *     written to the SCRATCHPAD register (free read/write test register)
 *     must read back. CORE_VERSION selects the channel layout.
 *   - deinit: set RESET.
 *   - start / stop: clear / set RESET (all channels).
 *   - channel_init: check the channel exists.
 *   - channel_config: write period, duty and offset, converted from ns to
 *     ext_clk ticks (rounded up).
 *   - channel_enable: write the period, then LOAD_CONFIG.
 *   - channel_disable: write period 0, then LOAD_CONFIG.
 *
 * See capi_axi_timer_pwmgen.h for configuration.
 */

#include "capi_axi_timer_pwmgen_priv.h"
#include "capi_alloc.h"
#include <errno.h>
#include <stddef.h>
#include <stdbool.h>
#include "capi_io.h"

/* --- static prototypes ---------------------------------------------------- */

static int capi_axi_timer_pwmgen_init(struct capi_timer_handle **handle,
				      const struct capi_timer_config *config);
static int capi_axi_timer_pwmgen_deinit(struct capi_timer_handle *handle);
static int capi_axi_timer_pwmgen_start(struct capi_timer_handle *handle);
static int capi_axi_timer_pwmgen_stop(struct capi_timer_handle *handle);
static int capi_axi_timer_pwmgen_channel_init(struct capi_timer_handle *handle,
		uint32_t chan);
static int capi_axi_timer_pwmgen_channel_deinit(struct capi_timer_handle
		*handle, uint32_t chan);
static int capi_axi_timer_pwmgen_channel_config(struct capi_timer_handle
		*handle, uint32_t chan,
		const struct capi_timer_channel_config *ch_config);
static int capi_axi_timer_pwmgen_channel_enable(struct capi_timer_handle
		*handle, uint32_t chan);
static int capi_axi_timer_pwmgen_channel_disable(struct capi_timer_handle
		*handle, uint32_t chan);
static int capi_axi_timer_pwmgen_nsec_to_ticks(const struct capi_timer_handle
		*handle, uint64_t duration_ns, uint32_t *ticks);
static int capi_axi_timer_pwmgen_ticks_to_nsec(const struct capi_timer_handle
		*handle, uint64_t ticks, uint32_t *duration_ns);

const struct capi_timer_ops capi_axi_timer_pwmgen_ops = {
	.init = capi_axi_timer_pwmgen_init,
	.deinit = capi_axi_timer_pwmgen_deinit,
	.start = capi_axi_timer_pwmgen_start,
	.stop = capi_axi_timer_pwmgen_stop,
	.channel_init = capi_axi_timer_pwmgen_channel_init,
	.channel_deinit = capi_axi_timer_pwmgen_channel_deinit,
	.channel_config = capi_axi_timer_pwmgen_channel_config,
	.channel_enable = capi_axi_timer_pwmgen_channel_enable,
	.channel_disable = capi_axi_timer_pwmgen_channel_disable,
	.nsec_to_ticks = capi_axi_timer_pwmgen_nsec_to_ticks,
	.ticks_to_nsec = capi_axi_timer_pwmgen_ticks_to_nsec,
	/* No free-running counter, compare/capture or interrupt on this core. */
};

/**
 * @brief Write a 32-bit core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @param val - Value to write.
 */
static inline void capi_axi_pwmgen_wr(uint32_t base, uint32_t reg, uint32_t val)
{
	capi_io_write32(base + reg, val);
}

/**
 * @brief Read a 32-bit core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @return Register value.
 */
static inline uint32_t capi_axi_pwmgen_rd(uint32_t base, uint32_t reg)
{
	return capi_io_read32(base + reg);
}

/**
 * @brief Latch the channel registers with LOAD_CONFIG.
 * @param base - Core base address.
 * @note A CONFIG write sets RESET from bit 0 and LOAD_CONFIG from bit 1 in
 *       the same cycle (axi_pwm_gen_regmap). The current RESET bit is
 *       written back unchanged, so a channel update after stop() does not
 *       restart the core; while RESET is set the channels reload on start.
 */
static void capi_axi_pwmgen_load_config(uint32_t base)
{
	uint32_t cfg = capi_axi_pwmgen_rd(base, CAPI_AXI_PWMGEN_REG_CONFIG);

	capi_axi_pwmgen_wr(base, CAPI_AXI_PWMGEN_REG_CONFIG,
			   (cfg & CAPI_AXI_PWMGEN_RESET) |
			   CAPI_AXI_PWMGEN_LOAD_CONFIG);
}

/**
 * @brief Read-modify-write a core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @param mask - Bits to update.
 * @param data - New value of the masked bits.
 */
static void capi_axi_pwmgen_write_mask(uint32_t base, uint32_t reg,
				       uint32_t mask,
				       uint32_t data)
{
	uint32_t temp = capi_axi_pwmgen_rd(base, reg);

	capi_axi_pwmgen_wr(base, reg, (temp & ~mask) | (data & mask));
}

/**
 * @brief Convert nanoseconds to ext_clk ticks, rounded up.
 * @param priv - Pointer to the backend private handle.
 * @param ns - Duration in nanoseconds.
 * @param ticks - Output: ext_clk ticks.
 * @return 0 on success, -EINVAL if the result does not fit a 32-bit register.
 */
static int capi_axi_pwmgen_ns_to_ticks(const struct capi_axi_pwmgen_priv
				       *priv, uint64_t ns, uint32_t *ticks)
{
	uint64_t khz = priv->input_clock_hz / CAPI_AXI_PWMGEN_NSEC_PER_USEC;
	uint64_t tmp;

	/* Downscale by 1000 in order to avoid overflow when multiplying */
	if (khz && ns > UINT64_MAX / khz)
		return -EINVAL;
	tmp = khz * ns;
	tmp = (tmp + CAPI_AXI_PWMGEN_USEC_PER_SEC - 1ULL) /
	      CAPI_AXI_PWMGEN_USEC_PER_SEC;
	if (tmp > UINT32_MAX)
		return -EINVAL;

	*ticks = (uint32_t)tmp;

	return 0;
}

/**
 * @brief Validate handle and channel and return the private handle.
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @return Private handle, or NULL if handle/channel are invalid or the channel
 *         was not claimed with channel_init().
 */
static struct capi_axi_pwmgen_priv *
capi_axi_pwmgen_chan_priv(struct capi_timer_handle *handle, uint32_t chan)
{
	struct capi_axi_pwmgen_priv *priv;

	if (!handle || !handle->priv)
		return NULL;

	priv = handle->priv;
	if (chan >= priv->num_channels || !priv->chan[chan].initialized)
		return NULL;

	return priv;
}

/* --- ops ------------------------------------------------------------------ */

/**
 * @brief Take the caller's static handle or allocate a new one.
 * @param handle - Caller's handle pointer; *handle NULL means allocate.
 * @param h - Output: handle to initialize.
 * @param alloc - Output: true if the handle was allocated here.
 * @return 0 on success, -EINVAL on a static handle without priv, -EBUSY on
 *         a live static handle, -ENOMEM if allocation fails.
 */
static int capi_axi_pwmgen_handle_get(struct capi_timer_handle **handle,
				      struct capi_timer_handle **h, bool *alloc)
{
	struct capi_axi_pwmgen_priv *priv;

	*alloc = (*handle == NULL);
	if (!*alloc) {
		*h = *handle;
		if (!(*h)->priv)
			return -EINVAL;
		/* Re-init of a live handle is a caller bug, not a reset. */
		if ((*h)->ops)
			return -EBUSY;
		*(struct capi_axi_pwmgen_priv *)(*h)->priv = (struct capi_axi_pwmgen_priv) {
			0
		};
		return 0;
	}

	*h = capi_calloc(1, sizeof(**h));
	if (!*h)
		return -ENOMEM;
	priv = capi_calloc(1, sizeof(*priv));
	if (!priv) {
		capi_free(*h);
		return -ENOMEM;
	}
	(*h)->priv = priv;

	return 0;
}

/**
 * @brief Release RESET and read NPWM and the layout version.
 * @note axi_pwm_init core part; the channel count is clamped to the layout.
 * @param priv - Pointer to the backend private handle (base set).
 * @return 0 on success, -ENODEV on a bad CORE_MAGIC or if the scratchpad
 *         does not read back.
 */
static int capi_axi_pwmgen_core_probe(struct capi_axi_pwmgen_priv *priv)
{
	uint32_t base = priv->base, data;

	/* Not an axi_pwm_gen (e.g. another ADI core): reject before any write. */
	if (capi_axi_pwmgen_rd(base, CAPI_AXI_PWMGEN_REG_CORE_MAGIC) !=
	    CAPI_AXI_PWMGEN_CORE_MAGIC)
		return -ENODEV;

	priv->num_channels = capi_axi_pwmgen_rd(base, CAPI_AXI_PWMGEN_REG_NPWM);

	/* Enable the core */
	capi_axi_pwmgen_write_mask(base, CAPI_AXI_PWMGEN_REG_CONFIG,
				   CAPI_AXI_PWMGEN_RESET, 0);

	capi_axi_pwmgen_wr(base, CAPI_AXI_PWMGEN_REG_SCRATCHPAD,
			   CAPI_AXI_PWMGEN_TEST_DATA);

	/* Get Hardware version */
	data = capi_axi_pwmgen_rd(base, CAPI_AXI_PWMGEN_REG_CORE_VERSION);
	priv->hw_major_ver = (uint8_t)CAPI_AXI_PWMGEN_VERSION_MAJOR(data);

	if (priv->num_channels > CAPI_AXI_PWMGEN_MAX_CHANNELS(priv))
		priv->num_channels = CAPI_AXI_PWMGEN_MAX_CHANNELS(priv);

	return capi_axi_pwmgen_rd(base, CAPI_AXI_PWMGEN_REG_SCRATCHPAD) ==
	       CAPI_AXI_PWMGEN_TEST_DATA ? 0 : -ENODEV;
}

/**
 * @brief Program and enable the channel described by the init extra.
 * @note axi_pwm_init channel part: period, duty and phase, then enable.
 * @param h - Pointer to the CAPI handle.
 * @param ex - Pointer to the backend extra configuration.
 * @return 0 on success, or the first channel op error.
 */
static int capi_axi_pwmgen_extra_apply(struct capi_timer_handle *h,
				       const struct capi_axi_pwmgen_config *ex)
{
	int ret;

	ret = capi_axi_timer_pwmgen_channel_init(h, ex->channel);
	if (!ret)
		ret = capi_axi_pwmgen_set_period(h, ex->channel, ex->pwm.period_ns);
	if (!ret)
		ret = capi_axi_pwmgen_set_duty(h, ex->channel, ex->pwm.active_ns);
	if (!ret)
		ret = capi_axi_pwmgen_set_phase(h, ex->channel, ex->pwm.offset_ns);
	if (!ret)
		ret = capi_axi_timer_pwmgen_channel_enable(h, ex->channel);

	return ret;
}

/**
 * @brief Initialize the CAPI backend instance.
 * @note PWMGEN: axi_pwm_init core part -- reads NPWM, clears RESET (RMW),
 *       writes SCRATCHPAD, reads CORE_VERSION, reads SCRATCHPAD back.
 *       CORE_MAGIC is checked first, so nothing is written to another core.
 *       Channels are set up by channel_init/config, or here from the extra.
 * @param handle - Pointer to the CAPI handle; allocated if *handle is NULL.
 * @param config - Pointer to the CAPI configuration (identifier = base,
 *                 input_clock_hz = ext_clk rate, at least 1 kHz).
 * @return 0 on success, or:
 *         -ENODEV   bad CORE_MAGIC or dead scratchpad
 *         -EBUSY    static handle already initialized
 *         -ENOMEM   allocation failed
 *         -EINVAL   bad arguments or an extra the channel ops reject
 */
static int capi_axi_timer_pwmgen_init(struct capi_timer_handle **handle,
				      const struct capi_timer_config *config)
{
	struct capi_axi_pwmgen_priv *priv;
	struct capi_timer_handle *h;
	bool alloc;
	int ret;

	/* input_clock_hz is the generator's ext_clk: ns <-> ticks needs it. */
	if (!handle || !config || config->identifier == 0U ||
	    config->identifier > UINT32_MAX ||
	    config->input_clock_hz < CAPI_AXI_PWMGEN_NSEC_PER_USEC)
		return -EINVAL;

	ret = capi_axi_pwmgen_handle_get(handle, &h, &alloc);
	if (ret)
		return ret;
	priv = h->priv;
	priv->base = (uint32_t)config->identifier;
	priv->input_clock_hz = config->input_clock_hz;

	ret = capi_axi_pwmgen_core_probe(priv);
	if (ret)
		goto error;

	h->init_allocated = alloc;
	h->ops = config->ops ? config->ops : &capi_axi_timer_pwmgen_ops;
	if (config->extra) {
		ret = capi_axi_pwmgen_extra_apply(h, config->extra);
		if (ret) {
			h->ops = NULL;
			goto error;
		}
	}
	*handle = h;

	return 0;

error:
	if (alloc) {
		capi_free(priv);
		capi_free(h);
	}

	return ret;
}

/**
 * @brief Deinitialize the CAPI backend instance.
 * @note PWMGEN: axi_pwm_remove -- writes CONFIG = RESET, stopping all channels.
 * @param handle - Pointer to the CAPI handle.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_deinit(struct capi_timer_handle *handle)
{
	struct capi_axi_pwmgen_priv *priv;

	if (!handle)
		return -EINVAL;

	priv = handle->priv;
	if (priv && priv->base)
		capi_axi_pwmgen_wr(priv->base, CAPI_AXI_PWMGEN_REG_CONFIG,
				   CAPI_AXI_PWMGEN_RESET);

	if (handle->init_allocated) {
		capi_free(priv);
		capi_free(handle);
	} else {
		/* Static handle: later calls (and a second deinit) get -EINVAL. */
		handle->ops = NULL;
	}

	return 0;
}

/**
 * @brief Start the generator.
 * @note PWMGEN: clears the core RESET bit (RMW), as axi_pwm_init does.
 * @param handle - Pointer to the CAPI handle.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_start(struct capi_timer_handle *handle)
{
	struct capi_axi_pwmgen_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	capi_axi_pwmgen_write_mask(priv->base, CAPI_AXI_PWMGEN_REG_CONFIG,
				   CAPI_AXI_PWMGEN_RESET, 0);

	return 0;
}

/**
 * @brief Stop the generator.
 * @note PWMGEN: sets the core RESET bit (RMW), halting every channel.
 * @param handle - Pointer to the CAPI handle.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_stop(struct capi_timer_handle *handle)
{
	struct capi_axi_pwmgen_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	capi_axi_pwmgen_write_mask(priv->base, CAPI_AXI_PWMGEN_REG_CONFIG,
				   CAPI_AXI_PWMGEN_RESET, CAPI_AXI_PWMGEN_RESET);

	return 0;
}

/**
 * @brief Claim a generator channel.
 * @note PWMGEN: the axi_pwm_init range checks (NPWM and the layout maximum).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @return 0 on success, -EINVAL if the channel does not exist.
 */
static int capi_axi_timer_pwmgen_channel_init(struct capi_timer_handle *handle,
		uint32_t chan)
{
	struct capi_axi_pwmgen_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	if (chan >= priv->num_channels)
		return -EINVAL;

	priv->chan[chan] = (struct capi_axi_pwmgen_chan) {
		.initialized = true
	};

	return 0;
}

/**
 * @brief Release a generator channel.
 * @note PWMGEN: disables the channel output, then forgets it.
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_channel_deinit(struct capi_timer_handle
		*handle, uint32_t chan)
{
	struct capi_axi_pwmgen_priv *priv;
	int ret;

	ret = capi_axi_timer_pwmgen_channel_disable(handle, chan);
	if (ret)
		return ret;

	priv = handle->priv;
	priv->chan[chan].initialized = false;

	return 0;
}

/**
 * @brief Configure a channel in PWM mode.
 * @note PWMGEN: axi_pwm_set_period / set_duty_cycle / set_phase -- writes
 *       CHX_PERIOD (0 while disabled), CHX_DUTY and CHX_PHASE; LOAD_CONFIG
 *       latches them at once on a running channel, else at channel_enable.
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param ch_config - Channel configuration; mode must be CAPI_TIMER_PWM_MODE.
 * @return 0 on success, or:
 *         -ENOTSUP  compare/capture mode
 *         -EINVAL   bad channel or a value that does not fit the 32-bit
 *                   tick registers
 * @note Polarity is ignored (active-high only) and an active time longer
 *       than the period is clamped to the period.
 */
static int capi_axi_timer_pwmgen_channel_config(struct capi_timer_handle
		*handle, uint32_t chan,
		const struct capi_timer_channel_config *ch_config)
{
	struct capi_axi_pwmgen_priv *priv;
	const struct capi_timer_pwm_config *pwm;
	uint32_t period, duty, phase;
	int ret;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv || !ch_config)
		return -EINVAL;

	if (ch_config->mode != CAPI_TIMER_PWM_MODE)
		return -ENOTSUP;

	pwm = &ch_config->config.pwm;
	/* All three converted first: a bad value leaves the channel as is. */
	if (capi_axi_pwmgen_ns_to_ticks(priv, pwm->period_ns, &period) ||
	    capi_axi_pwmgen_ns_to_ticks(priv, pwm->active_ns, &duty) ||
	    capi_axi_pwmgen_ns_to_ticks(priv, pwm->offset_ns, &phase))
		return -EINVAL;

	/*
	 * axi_pwm set_period / set_duty_cycle / set_phase: polarity ignored
	 * (active-high only), duty clamped, applied at the next enable.
	 */
	ret = capi_axi_pwmgen_set_period(handle, chan, pwm->period_ns);
	if (ret)
		return ret;

	ret = capi_axi_pwmgen_set_duty(handle, chan, pwm->active_ns);
	if (ret)
		return ret;

	return capi_axi_pwmgen_set_phase(handle, chan, pwm->offset_ns);
}

/**
 * @brief Start the channel output.
 * @note PWMGEN: axi_pwm_enable -- writes CHX_PERIOD, then LOAD_CONFIG.
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_channel_enable(struct capi_timer_handle
		*handle, uint32_t chan)
{
	struct capi_axi_pwmgen_priv *priv;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv)
		return -EINVAL;

	capi_axi_pwmgen_wr(priv->base, CAPI_AXI_PWMGEN_CHX_PERIOD(priv, chan),
			   priv->chan[chan].period_ticks);
	capi_axi_pwmgen_load_config(priv->base);
	priv->chan[chan].enabled = true;

	return 0;
}

/**
 * @brief Stop the channel output.
 * @note PWMGEN: axi_pwm_disable -- writes CHX_PERIOD 0, then LOAD_CONFIG.
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_channel_disable(struct capi_timer_handle
		*handle, uint32_t chan)
{
	struct capi_axi_pwmgen_priv *priv;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv)
		return -EINVAL;

	capi_axi_pwmgen_wr(priv->base, CAPI_AXI_PWMGEN_CHX_PERIOD(priv, chan),
			   CAPI_AXI_PWMGEN_CHANNEL_DISABLE);
	capi_axi_pwmgen_load_config(priv->base);
	priv->chan[chan].enabled = false;

	return 0;
}

/**
 * @brief Convert a duration to generator ticks.
 * @note PWMGEN: ns -> ext_clk ticks, rounded up.
 * @param handle - Pointer to the CAPI handle.
 * @param duration_ns - Duration in nanoseconds.
 * @param ticks - Output: ext_clk ticks.
 * @return 0 on success, -EINVAL on bad arguments or a result above 32 bit.
 */
static int capi_axi_timer_pwmgen_nsec_to_ticks(const struct capi_timer_handle
		*handle, uint64_t duration_ns, uint32_t *ticks)
{
	if (!handle || !handle->priv || !ticks)
		return -EINVAL;

	return capi_axi_pwmgen_ns_to_ticks(handle->priv, duration_ns, ticks);
}

/**
 * @brief Convert generator ticks to a duration.
 * @note PWMGEN: ticks * 1e9 / input_clock_hz.
 * @param handle - Pointer to the CAPI handle.
 * @param ticks - ext_clk ticks.
 * @param duration_ns - Output: duration in nanoseconds.
 * @return 0 on success, negative errno on failure.
 */
static int capi_axi_timer_pwmgen_ticks_to_nsec(const struct capi_timer_handle
		*handle, uint64_t ticks, uint32_t *duration_ns)
{
	const struct capi_axi_pwmgen_priv *priv;
	uint64_t ns;

	if (!handle || !handle->priv || !duration_ns)
		return -EINVAL;

	priv = handle->priv;
	if (ticks > UINT64_MAX / (CAPI_AXI_PWMGEN_NSEC_PER_USEC *
				  CAPI_AXI_PWMGEN_USEC_PER_SEC))
		return -EINVAL;
	ns = ticks * CAPI_AXI_PWMGEN_NSEC_PER_USEC * CAPI_AXI_PWMGEN_USEC_PER_SEC /
	     priv->input_clock_hz;
	if (ns > UINT32_MAX)
		return -EINVAL;
	*duration_ns = (uint32_t)ns;

	return 0;
}

/* --- public helpers ------------------------------------------------------- */

/**
 * @brief Set the period of a channel (see capi_axi_timer_pwmgen.h).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param period_ns - Value in nanoseconds.
 * @return 0 on success, -EINVAL on a bad handle/channel or a value that does
 *         not fit.
 */
int capi_axi_pwmgen_set_period(struct capi_timer_handle *handle, uint32_t chan,
			       uint64_t period_ns)
{
	struct capi_axi_pwmgen_priv *priv;
	uint32_t ticks;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv || capi_axi_pwmgen_ns_to_ticks(priv, period_ns, &ticks))
		return -EINVAL;

	priv->chan[chan].period_ticks = ticks;
	capi_axi_pwmgen_wr(priv->base, CAPI_AXI_PWMGEN_CHX_PERIOD(priv, chan),
			   priv->chan[chan].enabled ? ticks : 0U);
	priv->chan[chan].period_ns = period_ns;

	return 0;
}

/**
 * @brief Set the active (duty) time of a channel (see capi_axi_timer_pwmgen.h).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param duty_ns - Value in nanoseconds.
 * @return 0 on success, -EINVAL on a bad handle/channel or a value that does
 *         not fit.
 */
int capi_axi_pwmgen_set_duty(struct capi_timer_handle *handle, uint32_t chan,
			     uint64_t duty_ns)
{
	struct capi_axi_pwmgen_priv *priv;
	uint32_t ticks;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv)
		return -EINVAL;
	if (duty_ns > priv->chan[chan].period_ns)
		duty_ns = priv->chan[chan].period_ns;
	if (capi_axi_pwmgen_ns_to_ticks(priv, duty_ns, &ticks))
		return -EINVAL;

	capi_axi_pwmgen_wr(priv->base, CAPI_AXI_PWMGEN_CHX_DUTY(priv, chan), ticks);
	priv->chan[chan].duty_ns = duty_ns;

	return 0;
}

/**
 * @brief Set the offset (phase) of a channel (see capi_axi_timer_pwmgen.h).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param phase_ns - Value in nanoseconds.
 * @return 0 on success, -EINVAL on a bad handle/channel or a value that does
 *         not fit.
 */
int capi_axi_pwmgen_set_phase(struct capi_timer_handle *handle, uint32_t chan,
			      uint64_t phase_ns)
{
	struct capi_axi_pwmgen_priv *priv;
	uint32_t ticks;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv || capi_axi_pwmgen_ns_to_ticks(priv, phase_ns, &ticks))
		return -EINVAL;

	capi_axi_pwmgen_wr(priv->base, CAPI_AXI_PWMGEN_CHX_PHASE(priv, chan), ticks);
	priv->chan[chan].phase_ns = phase_ns;

	return 0;
}

/**
 * @brief Period of a channel as last configured (see capi_axi_timer_pwmgen.h).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param period_ns - Output: value in nanoseconds.
 * @return 0 on success, -EINVAL on a bad handle/channel or NULL output.
 */
int capi_axi_pwmgen_get_period(struct capi_timer_handle *handle, uint32_t chan,
			       uint64_t *period_ns)
{
	struct capi_axi_pwmgen_priv *priv;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv || !period_ns)
		return -EINVAL;
	*period_ns = priv->chan[chan].period_ns;

	return 0;
}

/**
 * @brief Duty of a channel as last configured (see capi_axi_timer_pwmgen.h).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param duty_ns - Output: value in nanoseconds.
 * @return 0 on success, -EINVAL on a bad handle/channel or NULL output.
 */
int capi_axi_pwmgen_get_duty(struct capi_timer_handle *handle, uint32_t chan,
			     uint64_t *duty_ns)
{
	struct capi_axi_pwmgen_priv *priv;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv || !duty_ns)
		return -EINVAL;
	*duty_ns = priv->chan[chan].duty_ns;

	return 0;
}

/**
 * @brief Phase of a channel as last configured (see capi_axi_timer_pwmgen.h).
 * @param handle - Pointer to the CAPI handle.
 * @param chan - Channel index.
 * @param phase_ns - Output: value in nanoseconds.
 * @return 0 on success, -EINVAL on a bad handle/channel or NULL output.
 */
int capi_axi_pwmgen_get_phase(struct capi_timer_handle *handle, uint32_t chan,
			      uint64_t *phase_ns)
{
	struct capi_axi_pwmgen_priv *priv;

	priv = capi_axi_pwmgen_chan_priv(handle, chan);
	if (!priv || !phase_ns)
		return -EINVAL;
	*phase_ns = priv->chan[chan].phase_ns;

	return 0;
}

