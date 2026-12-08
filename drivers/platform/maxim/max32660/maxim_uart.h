/***************************************************************************//**
 *   @file   maxim_uart.h
 *   @brief  Header file of UART driver.
 *   @author Ciprian Regus (ciprian.regus@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef MAXIM_UART_H_
#define MAXIM_UART_H_

#include "uart.h"
#include "no_os_irq.h"
#include "max32660.h"
#include "no_os_uart.h"
#include "gpio.h"

/**
 * @brief UART flow control
 */
enum max_uart_flow_ctrl {
	MAX_UART_FLOW_DIS,
	MAX_UART_FLOW_LOW,
	MAX_UART_FLOW_HIGH
};

/**
 * @brief UART pin mapping select
 */
enum max_uart_map {
	MAX_UART_MAP_A,
	MAX_UART_MAP_B,
	MAX_UART_MAP_C,
};

/**
 * @brief Aditional UART config parameters
 */
struct max_uart_init_param {
	enum max_uart_flow_ctrl flow;
	enum max_uart_map map;
	mxc_gpio_vssel_t vssel;
};

/**
 * @brief Platform specific UART state
 */
struct max_uart_desc {
	/** Controller that handles UART interrupts */
	struct no_os_irq_ctrl_desc *nvic;
};

/**
 * @brief Maxim specific UART platform ops structure
 */
extern const struct no_os_uart_platform_ops max_uart_ops;

#endif
