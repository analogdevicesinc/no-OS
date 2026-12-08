/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  Definition of Maxim platform data used by ltc7841 project.
 *   @author Marvin Cabuenas (marvinneil.cabuenas@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "parameters.h"
#include "maxim_gpio.h"
#include "maxim_i2c.h"
#include "maxim_uart.h"

struct max_uart_init_param uart_extra_ip = {
	.flow = MAX_UART_FLOW_DIS
};

struct max_i2c_init_param ltc7841_i2c_extra = {
	.vssel = MXC_GPIO_VSSEL_VDDIOH
};

const struct max_gpio_init_param ltc7841_gpio_extra = {
	.vssel = MXC_GPIO_VSSEL_VDDIOH
};
