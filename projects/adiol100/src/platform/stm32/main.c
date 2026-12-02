/***************************************************************************//**
 *   @file   main.c
 *   @brief  ADIOL100 project main entry point (STM32 platform).
 *   @author Liviu Stan (liviu.stan@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "parameters.h"
#include "common_data.h"
#include "no_os_uart.h"

#ifdef CONFIG_ADIOL100_BASIC_EXAMPLE
extern int basic_example_main(void);
#endif

int main(void)
{
	int ret;
	struct no_os_uart_desc *uart;

	adiol100_spi_extra.get_input_clock = HAL_RCC_GetPCLK2Freq;

	stm32_init();

	ret = no_os_uart_init(&uart, &adiol100_uart_ip);
	if (ret)
		return ret;

	no_os_uart_stdio(uart);

#ifdef CONFIG_ADIOL100_BASIC_EXAMPLE
	ret = basic_example_main();
#endif

	no_os_uart_remove(uart);

	return ret;
}
