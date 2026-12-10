/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform timer driver for CAPI
 *
 * Supported peripheral: Avalon interval timer (altera_avalon_timer) with a
 * 32-bit counter, writable period and snapshot registers. The timer
 * identifier is its base address; input_clock_hz must be the timer clock
 * (SYS_TIMER_FREQ in the BSP system.h). The core has no compare or capture
 * channels, so only the counter and its overflow (timeout) event are
 * available.
 */

#ifndef ALTERA_CAPI_TIMER_H_
#define ALTERA_CAPI_TIMER_H_

#include <stdbool.h>
#include <stdint.h>
#include <capi_timer.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Altera platform-specific timer configuration (config->extra).
 */
struct capi_timer_altera_config {
	/** Connect and enable the timer IRQ through CAPI IRQ during init. */
	bool use_irq;
	/** Platform Designer IRQ number of the timer (SYS_TIMER_IRQ). */
	uint32_t irq_id;
};

extern const struct capi_timer_ops capi_timer_altera_ops;

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_TIMER_H_ */
