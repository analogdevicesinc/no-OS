/***************************************************************************//**
 *   @file   main.c
 *   @brief  Main file for STM32 platform of eval-ad7616 project.
 *   @author Esteban Blanc (eblanc@baylibre.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 * Copyright 2024(c) BayLibre, SAS.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "parameters.h"
#include "common_data.h"
#include "no_os_error.h"

extern int example_main();

struct no_os_uart_desc *uart_desc;

/***************************************************************************//**
 * @brief Main function execution for STM32 platform.
 *
 * @return ret - Result of the enabled examples execution.
*******************************************************************************/
int main()
{
	ad7616_ip.spi_param = &ad7616_spi_ip;
	ad7616_spi_extra_ip.get_input_clock = HAL_RCC_GetPCLK2Freq;

	ad7616_ip.gpio_convst_param->extra = &ad7616_gpio_convst_extra_ip;

	stm32_init();

	return example_main();
}
