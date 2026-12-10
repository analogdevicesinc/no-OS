/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform timer private driver contract.
 */

#ifndef ALTERA_CAPI_TIMER_PRIV_H_
#define ALTERA_CAPI_TIMER_PRIV_H_

#include <stdbool.h>
#include <stdint.h>
#include <altera_capi_timer.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct capi_timer_altera_handle
 * @brief Altera timer private state.
 */
struct capi_timer_altera_handle {
	/** Timer base address. */
	uintptr_t base;
	/** Set by init, cleared by deinit (0 is a valid base). */
	bool initialized;
	/** Timer input clock in Hz. */
	uint32_t input_clock_hz;
	/** Counter maximum (period register value). */
	uint32_t max;
	/** Counter direction reported by counter_get. */
	uint32_t direction;
	/** Continuous (rollover) mode. */
	bool rollover;
	/** IRQ ID (valid if use_irq). */
	uint32_t irq_id;
	/** IRQ connected during init. */
	bool use_irq;
	/** Overflow event IRQ enabled. */
	bool event_irq_enabled;
	/** Overflow event callback. */
	capi_timer_event_callback event_callback;
	/** Overflow event callback argument. */
	void *event_callback_arg;
};

/**
 * @brief Declare a stack-allocated Altera timer handle.
 */
#define CAPI_TIMER_HANDLE_ALTERA_DEFINE(name)                          \
	struct capi_timer_handle name = {                              \
		.ops = NULL,                                           \
		.init_allocated = false,                               \
		.priv = &(struct capi_timer_altera_handle){0}          \
	}

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_TIMER_PRIV_H_ */
