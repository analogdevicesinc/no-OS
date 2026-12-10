/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform GPIO driver for CAPI
 *
 * Supported peripheral: Avalon PIO (altera_avalon_pio), up to 32 pins.
 * The port identifier is the PIO base address.
 */

#ifndef ALTERA_CAPI_GPIO_H_
#define ALTERA_CAPI_GPIO_H_

#include <stdint.h>
#include <capi_gpio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Avalon PIO direction mode, as configured in Platform Designer.
 */
enum capi_gpio_altera_pio_mode {
	/** Bidirectional pins with a direction register (default). */
	CAPI_GPIO_ALTERA_PIO_INOUT,
	/** Input-only PIO: no direction register, outputs not supported. */
	CAPI_GPIO_ALTERA_PIO_INPUT,
	/** Output-only PIO: no direction register, inputs not supported. */
	CAPI_GPIO_ALTERA_PIO_OUTPUT,
};

/**
 * @brief Altera platform-specific GPIO configuration.
 *
 * Passed via config->extra. If extra is NULL, INOUT mode is assumed.
 */
struct capi_gpio_altera_config {
	/** PIO direction mode. */
	enum capi_gpio_altera_pio_mode mode;
};

extern const struct capi_gpio_ops capi_gpio_altera_ops;

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_GPIO_H_ */
