/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform GPIO private driver contract.
 */

#ifndef ALTERA_CAPI_GPIO_PRIV_H_
#define ALTERA_CAPI_GPIO_PRIV_H_

#include <stdbool.h>
#include <stdint.h>
#include <altera_capi_gpio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct capi_gpio_altera_port_handle
 * @brief Altera GPIO private port state.
 */
struct capi_gpio_altera_port_handle {
	/** PIO base address. */
	uintptr_t base;
	/** Set by init, cleared by deinit (0 is a valid base). */
	bool initialized;
	/** PIO direction mode. */
	enum capi_gpio_altera_pio_mode mode;
	/** Number of pins in this port. */
	uint8_t num_pins;
	/** Cached direction bitmask (CAPI: 0=output, 1=input). */
	uint32_t direction;
	/**
	 * Shadow of the output register. The PIO data register reads back
	 * the input pins, not the output latch, and the default core has no
	 * outset/outclear registers, so writes are done from this shadow.
	 */
	uint32_t out_shadow;
	/** Per-pin flags array (allocated to num_pins entries). */
	uint32_t *pin_flags;
	/** Active-low mask, computed at init from pin_flags. */
	uint32_t active_low_mask;
};

/**
 * @brief Declare a stack-allocated Altera GPIO port handle.
 */
#define CAPI_GPIO_PORT_HANDLE_ALTERA_DEFINE(name)                      \
	struct capi_gpio_port_handle name = {                          \
		.ops = NULL,                                           \
		.init_allocated = false,                               \
		.priv = &(struct capi_gpio_altera_port_handle){0}      \
	}

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_GPIO_PRIV_H_ */
