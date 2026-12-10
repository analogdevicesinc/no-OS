/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform SPI driver for CAPI
 *
 * Supported peripheral: Avalon SPI master (altera_avalon_spi), 8-bit data.
 * The controller identifier is its base address. SPI mode, bit order and
 * SCLK rate are fixed when the core is generated in Platform Designer and
 * cannot change at run time, so the backend only checks that a device asks
 * for what the core was built with. Describe the core in
 * struct capi_spi_altera_config (values from the BSP system.h).
 *
 * three_pin_mode is accepted only for designs that merge MOSI/MISO in the
 * fabric (for example ad_3w_spi); the CPU side is identical to 4-wire.
 */

#ifndef ALTERA_CAPI_SPI_H_
#define ALTERA_CAPI_SPI_H_

#include <stdbool.h>
#include <stdint.h>
#include <capi_spi.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Generated parameters of the Avalon SPI core (config->extra).
 *
 * If extra is NULL: mode 0, MSB first, SCLK unknown (max_speed_hz is not
 * checked) and up to 16 native chip-selects.
 */
struct capi_spi_altera_config {
	/** SCLK in Hz (<NAME>_TARGETCLOCK), 0 if unknown. */
	uint32_t sclk_hz;
	/** CPOL/CPHA (<NAME>_CLOCKPOLARITY << 1 | <NAME>_CLOCKPHASE). */
	uint8_t mode;
	/** Number of native chip-selects (<NAME>_NUMSLAVES), 0 = 16. */
	uint8_t num_slaves;
	/** Bit order (<NAME>_LSBFIRST). */
	bool lsb_first;
};

extern const struct capi_spi_ops capi_spi_altera_ops;

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_SPI_H_ */
