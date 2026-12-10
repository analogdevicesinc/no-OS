/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform timer driver implementation (Avalon interval timer).
 *
 * Register map (32-bit counter):
 *   0x00 status  - bit0 TO (timeout, write any value to clear), bit1 RUN
 *   0x04 control - bit0 ITO, bit1 CONT, bit2 START, bit3 STOP
 *   0x08 periodl / 0x0C periodh
 *   0x10 snapl   / 0x14 snaph (write to latch the counter, then read)
 *
 * The hardware counts down from the period value to 0, then raises TO and
 * reloads (CONT=1) or stops (CONT=0). A count-up view is provided by
 * reporting max - counter.
 */
#include <capi_timer.h>
#include <capi_irq.h>
#include <altera_capi_timer_priv.h>
#include <capi_alloc.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <io.h>

#define ALTERA_TIMER_STATUS		0x00
#define ALTERA_TIMER_CONTROL		0x04
#define ALTERA_TIMER_PERIODL		0x08
#define ALTERA_TIMER_PERIODH		0x0C
#define ALTERA_TIMER_SNAPL		0x10
#define ALTERA_TIMER_SNAPH		0x14

#define ALTERA_TIMER_STATUS_TO		0x1U
#define ALTERA_TIMER_CONTROL_ITO	0x1U
#define ALTERA_TIMER_CONTROL_CONT	0x2U
#define ALTERA_TIMER_CONTROL_START	0x4U
#define ALTERA_TIMER_CONTROL_STOP	0x8U

#define CAPI_TIMER_NSEC_PER_SEC		1000000000ULL

static void capi_timer_altera_isr(struct capi_timer_handle *handle);

static uint32_t timer_rd(const struct capi_timer_altera_handle *ah,
			 uint32_t reg)
{
	return IORD_32DIRECT(ah->base, reg);
}

static void timer_wr(const struct capi_timer_altera_handle *ah, uint32_t reg,
		     uint32_t val)
{
	IOWR_32DIRECT(ah->base, reg, val);
}

/* Control value without START/STOP (those are write-only strobes). */
static uint32_t timer_ctrl(const struct capi_timer_altera_handle *ah)
{
	uint32_t ctrl = 0;

	if (ah->rollover)
		ctrl |= ALTERA_TIMER_CONTROL_CONT;
	if (ah->event_irq_enabled)
		ctrl |= ALTERA_TIMER_CONTROL_ITO;

	return ctrl;
}

static struct capi_timer_altera_handle *timer_priv(struct capi_timer_handle
		*handle)
{
	struct capi_timer_altera_handle *ah;

	if (handle == NULL)
		return NULL;

	ah = handle->priv;
	if (ah == NULL || !ah->initialized)
		return NULL;

	return ah;
}

static void timer_irq_handler(void *ref)
{
	capi_timer_altera_isr(ref);
}

/**
 * @brief Initialize the timer: stopped, timeout cleared, full 32-bit period.
 *
 * @return 0 on success, -EINVAL, -ENOTSUP, -EBUSY or -ENOMEM.
 */
static int capi_timer_altera_init(struct capi_timer_handle **handle,
				  const struct capi_timer_config *config)
{
	const struct capi_timer_altera_config *acfg;
	struct capi_timer_altera_handle *ah;
	struct capi_timer_handle *h;
	bool alloc_handle;
	int ret;

	if (handle == NULL || config == NULL)
		return -EINVAL;
	if (config->input_clock_identifier != 0)
		return -ENOTSUP;
	if (config->input_clock_hz == 0 || config->input_clock_hz > UINT32_MAX)
		return -EINVAL;

	alloc_handle = (*handle == NULL);
	h = *handle;

	if (alloc_handle) {
		h = capi_calloc(1, sizeof(*h));
		if (h == NULL)
			return -ENOMEM;

		ah = capi_calloc(1, sizeof(*ah));
		if (ah == NULL) {
			capi_free(h);
			return -ENOMEM;
		}
		h->priv = ah;
		*handle = h;
	} else {
		ah = h->priv;
		if (ah == NULL)
			return -EINVAL;
		if (h->ops != NULL || ah->initialized)
			return -EBUSY;
	}

	memset(ah, 0, sizeof(*ah));
	ah->base = (uintptr_t)config->identifier;
	ah->initialized = true;
	ah->input_clock_hz = (uint32_t)config->input_clock_hz;
	ah->max = UINT32_MAX;
	ah->direction = CAPI_TIMER_COUNT_DOWN;
	ah->rollover = true;

	/* Stop, clear any stale timeout, then load the full period. */
	timer_wr(ah, ALTERA_TIMER_CONTROL, ALTERA_TIMER_CONTROL_STOP);
	timer_wr(ah, ALTERA_TIMER_STATUS, 0);
	timer_wr(ah, ALTERA_TIMER_PERIODL, ah->max & 0xFFFFU);
	timer_wr(ah, ALTERA_TIMER_PERIODH, ah->max >> 16);
	timer_wr(ah, ALTERA_TIMER_CONTROL, timer_ctrl(ah));

	h->init_allocated = alloc_handle;
	h->ops = config->ops ? config->ops : &capi_timer_altera_ops;
	h->priv = ah;

	acfg = config->extra;
	if (acfg != NULL && acfg->use_irq) {
		ret = capi_irq_connect(acfg->irq_id, timer_irq_handler, h);
		if (!ret)
			ret = capi_irq_enable(acfg->irq_id);
		if (!ret) {
			ah->irq_id = acfg->irq_id;
			ah->use_irq = true;
		}
	}

	return 0;
}

/**
 * @brief Stop the timer, disable its IRQ and release the handle.
 */
static int capi_timer_altera_deinit(struct capi_timer_handle *handle)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL)
		return -EINVAL;

	timer_wr(ah, ALTERA_TIMER_CONTROL, ALTERA_TIMER_CONTROL_STOP);
	timer_wr(ah, ALTERA_TIMER_STATUS, 0);

	if (ah->use_irq) {
		capi_irq_disable(ah->irq_id);
		capi_irq_connect(ah->irq_id, NULL, NULL);
	}
	ah->base = 0;
	ah->initialized = false;

	if (handle->init_allocated) {
		capi_free(ah);
		capi_free(handle);
	} else {
		handle->ops = NULL;
	}

	return 0;
}

static int capi_timer_altera_start(struct capi_timer_handle *handle)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL)
		return -EINVAL;

	timer_wr(ah, ALTERA_TIMER_CONTROL,
		 timer_ctrl(ah) | ALTERA_TIMER_CONTROL_START);

	return 0;
}

static int capi_timer_altera_stop(struct capi_timer_handle *handle)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL)
		return -EINVAL;

	timer_wr(ah, ALTERA_TIMER_CONTROL,
		 timer_ctrl(ah) | ALTERA_TIMER_CONTROL_STOP);

	return 0;
}

/**
 * @brief Configure the counter range and rollover.
 *
 * Only min = 0 is supported. The period register is loaded with max, so one
 * period lasts max + 1 ticks. Writing the period stops the counter; call
 * start() again afterwards.
 *
 * @return 0 on success, -EINVAL or -ENOTSUP.
 */
static int capi_timer_altera_counter_config(struct capi_timer_handle *handle,
		const struct capi_timer_counter_config *config)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL || config == NULL)
		return -EINVAL;
	if (config->extra != NULL || config->min != 0)
		return -ENOTSUP;
	if (config->direction != CAPI_TIMER_COUNT_UP &&
	    config->direction != CAPI_TIMER_COUNT_DOWN)
		return -ENOTSUP;
	if (config->max == 0)
		return -EINVAL;

	ah->max = config->max;
	ah->direction = config->direction;
	ah->rollover = config->rollover;

	timer_wr(ah, ALTERA_TIMER_CONTROL,
		 timer_ctrl(ah) | ALTERA_TIMER_CONTROL_STOP);
	timer_wr(ah, ALTERA_TIMER_PERIODL, ah->max & 0xFFFFU);
	timer_wr(ah, ALTERA_TIMER_PERIODH, ah->max >> 16);
	timer_wr(ah, ALTERA_TIMER_STATUS, 0);

	return 0;
}

/**
 * @brief Latch and read the counter (snapshot registers).
 */
static int capi_timer_altera_counter_get(struct capi_timer_handle *handle,
		uint32_t *counter)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);
	uint32_t snap;

	if (ah == NULL || counter == NULL)
		return -EINVAL;

	timer_wr(ah, ALTERA_TIMER_SNAPL, 0);
	snap = (timer_rd(ah, ALTERA_TIMER_SNAPL) & 0xFFFFU) |
	       ((timer_rd(ah, ALTERA_TIMER_SNAPH) & 0xFFFFU) << 16);

	*counter = ah->direction == CAPI_TIMER_COUNT_UP ? ah->max - snap : snap;

	return 0;
}

static int capi_timer_altera_event_irq_enable(struct capi_timer_handle *handle,
		uint32_t event)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL || event != CAPI_TIMER_GLOBAL_EVENT_COUNTER_OVERFLOW)
		return -EINVAL;
	if (!ah->use_irq)
		return -ENOTSUP;

	ah->event_irq_enabled = true;
	/* Rewriting control without START/STOP keeps the run state. */
	timer_wr(ah, ALTERA_TIMER_CONTROL, timer_ctrl(ah));

	return 0;
}

static int capi_timer_altera_event_irq_disable(struct capi_timer_handle *handle,
		uint32_t event)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL || event != CAPI_TIMER_GLOBAL_EVENT_COUNTER_OVERFLOW)
		return -EINVAL;

	ah->event_irq_enabled = false;
	timer_wr(ah, ALTERA_TIMER_CONTROL, timer_ctrl(ah));

	return 0;
}

static int capi_timer_altera_register_event_callback(struct capi_timer_handle
		*handle, capi_timer_event_callback callback, void *callback_arg)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL)
		return -EINVAL;

	if (ah->use_irq)
		capi_irq_disable(ah->irq_id);
	ah->event_callback = callback;
	ah->event_callback_arg = callback_arg;
	if (ah->use_irq)
		capi_irq_enable(ah->irq_id);

	return 0;
}

/* The interval timer has no compare/capture/PWM channels. */
static int capi_timer_altera_channel_init(struct capi_timer_handle *handle,
		uint32_t chan)
{
	(void)handle;
	(void)chan;

	return -ENOTSUP;
}

static int capi_timer_altera_channel_config(struct capi_timer_handle *handle,
		uint32_t chan, const struct capi_timer_channel_config *ch_config)
{
	(void)ch_config;

	return capi_timer_altera_channel_init(handle, chan);
}

static int capi_timer_altera_channel_value(struct capi_timer_handle *handle,
		uint32_t chan, uint32_t value)
{
	(void)value;

	return capi_timer_altera_channel_init(handle, chan);
}

static int capi_timer_altera_channel_value_get(struct capi_timer_handle
		*handle, uint32_t chan, uint32_t *value)
{
	(void)value;

	return capi_timer_altera_channel_init(handle, chan);
}

static int capi_timer_altera_channel_register_callback(struct capi_timer_handle
		*handle, uint32_t chan, capi_timer_channel_callback callback,
		void *callback_arg)
{
	(void)callback;
	(void)callback_arg;

	return capi_timer_altera_channel_init(handle, chan);
}

static int capi_timer_altera_is_irq_pending(struct capi_timer_handle *handle,
		bool *pending)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL || pending == NULL)
		return -EINVAL;

	*pending = timer_rd(ah, ALTERA_TIMER_STATUS) & ALTERA_TIMER_STATUS_TO;

	return 0;
}

/**
 * @brief Clear the timeout (which drops the level IRQ) and run the callback.
 */
static void capi_timer_altera_isr(struct capi_timer_handle *handle)
{
	struct capi_timer_altera_handle *ah = timer_priv(handle);

	if (ah == NULL)
		return;

	if (!(timer_rd(ah, ALTERA_TIMER_STATUS) & ALTERA_TIMER_STATUS_TO))
		return;

	timer_wr(ah, ALTERA_TIMER_STATUS, 0);

	if (ah->event_irq_enabled && ah->event_callback != NULL)
		ah->event_callback(CAPI_TIMER_GLOBAL_EVENT_COUNTER_OVERFLOW,
				   ah->event_callback_arg, 0);
}

static int capi_timer_altera_nsec_to_ticks(const struct capi_timer_handle
		*handle, uint64_t duration_ns, uint32_t *ticks)
{
	const struct capi_timer_altera_handle *ah;
	uint64_t whole, remainder, result, fraction;

	if (handle == NULL || handle->priv == NULL || ticks == NULL)
		return -EINVAL;

	ah = handle->priv;
	if (ah->input_clock_hz == 0)
		return -EINVAL;

	/* Split before multiplying to avoid 64-bit overflow. */
	whole = duration_ns / CAPI_TIMER_NSEC_PER_SEC;
	remainder = duration_ns % CAPI_TIMER_NSEC_PER_SEC;

	if (whole > UINT32_MAX / ah->input_clock_hz)
		return -EOVERFLOW;

	result = whole * ah->input_clock_hz;
	fraction = (remainder * ah->input_clock_hz) / CAPI_TIMER_NSEC_PER_SEC;
	if (fraction > UINT32_MAX - result)
		return -EOVERFLOW;

	*ticks = (uint32_t)(result + fraction);

	return 0;
}

static int capi_timer_altera_ticks_to_nsec(const struct capi_timer_handle
		*handle, uint64_t ticks, uint32_t *duration_ns)
{
	const struct capi_timer_altera_handle *ah;
	uint64_t whole, remainder, result, fraction;

	if (handle == NULL || handle->priv == NULL || duration_ns == NULL)
		return -EINVAL;

	ah = handle->priv;
	if (ah->input_clock_hz == 0)
		return -EINVAL;

	whole = ticks / ah->input_clock_hz;
	remainder = ticks % ah->input_clock_hz;

	if (whole > UINT32_MAX / CAPI_TIMER_NSEC_PER_SEC)
		return -EOVERFLOW;

	result = whole * CAPI_TIMER_NSEC_PER_SEC;
	fraction = (remainder * CAPI_TIMER_NSEC_PER_SEC) / ah->input_clock_hz;
	if (fraction > UINT32_MAX - result)
		return -EOVERFLOW;

	*duration_ns = (uint32_t)(result + fraction);

	return 0;
}

const struct capi_timer_ops capi_timer_altera_ops = {
	.init = capi_timer_altera_init,
	.deinit = capi_timer_altera_deinit,
	.start = capi_timer_altera_start,
	.stop = capi_timer_altera_stop,
	.counter_config = capi_timer_altera_counter_config,
	.counter_get = capi_timer_altera_counter_get,
	.event_irq_enable = capi_timer_altera_event_irq_enable,
	.event_irq_disable = capi_timer_altera_event_irq_disable,
	.register_event_callback = capi_timer_altera_register_event_callback,
	.channel_init = capi_timer_altera_channel_init,
	.channel_deinit = capi_timer_altera_channel_init,
	.channel_config = capi_timer_altera_channel_config,
	.channel_enable = capi_timer_altera_channel_init,
	.channel_disable = capi_timer_altera_channel_init,
	.channel_compare_set = capi_timer_altera_channel_value,
	.channel_compare_get = capi_timer_altera_channel_value_get,
	.channel_capture_get = capi_timer_altera_channel_value_get,
	.channel_irq_enable = capi_timer_altera_channel_value,
	.channel_irq_disable = capi_timer_altera_channel_value,
	.channel_register_callback = capi_timer_altera_channel_register_callback,
	.is_irq_pending = capi_timer_altera_is_irq_pending,
	.isr = capi_timer_altera_isr,
	.nsec_to_ticks = capi_timer_altera_nsec_to_ticks,
	.ticks_to_nsec = capi_timer_altera_ticks_to_nsec,
};
