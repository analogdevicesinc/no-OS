/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform UART driver for CAPI
 *
 * Supported peripheral: JTAG UART (altera_avalon_jtag_uart), blocking
 * transmit and receive only. The identifier is the core base address. The
 * JTAG link has no baud rate or framing; any line configuration is accepted
 * and only stored.
 */

#ifndef ALTERA_CAPI_UART_H_
#define ALTERA_CAPI_UART_H_

#include <stdbool.h>
#include <stdint.h>
#include <capi_uart.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Altera platform-specific UART configuration (config->extra).
 */
struct capi_uart_altera_config {
	/**
	 * Drop TX data instead of blocking when no JTAG host is reading
	 * (control AC bit clear and the FIFO is full).
	 */
	bool drop_if_no_host;
	/**
	 * Write FIFO depth in bytes (the core's _WRITE_DEPTH in system.h);
	 * 0 selects the core default of 64.
	 */
	uint16_t write_depth;
};

extern const struct capi_uart_ops capi_uart_altera_jtag_ops;

#ifdef __cplusplus
}
#endif

#endif /* ALTERA_CAPI_UART_H_ */
