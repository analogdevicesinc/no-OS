/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  Definition of Maxim platform data used by ltm4686 project.
 *   @author Cedric Justine Encarnacion (cedricjustine.encarnacion@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "parameters.h"

struct max_uart_init_param ltm4686_uart_extra = {
	.flow = MAX_UART_FLOW_DIS,
};

struct max_i2c_init_param ltm4686_i2c_extra = {
	.vssel = MXC_GPIO_VSSEL_VDDIOH
};
