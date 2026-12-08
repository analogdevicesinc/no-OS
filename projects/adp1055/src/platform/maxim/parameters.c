/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  Definition of Maxim platform data used by adp1055 project.
 *   @author Ivan Gil Mercano (ivangil.mercano@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "parameters.h"

struct max_uart_init_param adp1055_uart_extra = {
	.flow = MAX_UART_FLOW_DIS,
};

struct max_i2c_init_param adp1055_i2c_extra = {
	.vssel = MXC_GPIO_VSSEL_VDDIOH
};

struct max_gpio_init_param adp1055_pg_alt_extra = {
	.vssel = MXC_GPIO_VSSEL_VDDIOH
};
