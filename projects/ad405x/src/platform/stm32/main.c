/***************************************************************************//**
 *   @file   main.c
 *   @brief  Main file for STM32 platform of ad405x project.
 *   @author Jorge Marques (jorge.marques@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "parameters.h"
#include "common_data.h"
#include "no_os_error.h"

extern int example_main();

/***************************************************************************//**
 * @brief Main function execution for STM32 platform.
 *
 * @return ret - Result of the enabled examples execution.
*******************************************************************************/
int main()
{
	stm32_init();
	return example_main();
}
