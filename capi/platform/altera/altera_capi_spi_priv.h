/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform SPI private driver contract.
 */

#ifndef ALTERA_CAPI_SPI_PRIV_H_
#define ALTERA_CAPI_SPI_PRIV_H_

#include <stdbool.h>
#include <stdint.h>
#include <altera_capi_spi.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct capi_spi_altera_handle
 * @brief Altera SPI private controller state.
 */
struct capi_spi_altera_handle {
	/** Controller base address. */
	uintptr_t base;
	/** Set by init, cleared by deinit (0 is a valid base). */
	bool initialized;
	/** Generated core parameters. */
	struct capi_spi_altera_config hw;
	/** Native CS is held asserted by set_cs(MANUAL_ASSERT). */
	bool cs_manual;
};

/**
 * @brief Declare a stack-allocated Altera SPI controller handle.
 */
#define CAPI_SPI_HANDLE_ALTERA_DEFINE(name)                            \
	struct capi_spi_controller_handle name = {                     \
		.ops = NULL,                                           \
		.init_allocated = false,                               \
		.priv = &(struct capi_spi_altera_handle){0}            \
	}

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_SPI_PRIV_H_ */
