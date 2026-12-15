/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Xilinx platform UART driver for CAPI
 *
 * Backends are selected via config.ops. Platform driver code and tests that
 * need backend ops symbols or private handle storage should include
 * xilinx_capi_uart_priv.h.
 */

#ifndef XILINX_CAPI_UART_H_
#define XILINX_CAPI_UART_H_

#include <stdint.h>
#include <stdbool.h>
#include <capi_uart.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct capi_uart_xilinx_config
 * @brief Optional Xilinx platform-specific UART configuration.
 *
 * Passed via config->extra during init. use_irq decides whether the driver
 * connects irq_id through the CAPI IRQ singleton. IRQ ID 0 is valid for an
 * INTC input, so it is passed through unchanged.
 */
struct capi_uart_xilinx_config {
	/** Enable CAPI IRQ connection during init */
	bool use_irq;
	/** Normalized CAPI IRQ ID. Zero is valid for INTC input 0. */
	uint32_t irq_id;
};

/**
 * @brief Xilinx UART operations tables. Select one via config->ops.
 */
extern const struct capi_uart_ops capi_uart_xilinx_ps_ops;
extern const struct capi_uart_ops capi_uart_xilinx_psv_ops;
extern const struct capi_uart_ops capi_uart_xilinx_pl_lite_ops;
extern const struct capi_uart_ops capi_uart_xilinx_pl_ns550_ops;

#ifdef __cplusplus
}
#endif

#endif /* XILINX_CAPI_UART_H_ */
