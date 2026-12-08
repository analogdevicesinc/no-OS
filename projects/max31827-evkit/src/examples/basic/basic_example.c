/*******************************************************************************
 *   @file   basic_example.c
 *   @brief  Basic example code for max31827 project
 *   @author John Erasmus Mari Geronimo (johnerasmusmari.geronimo@analog.com)
 ********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/
#include "common_data.h"
#include "max31827.h"
#include "no_os_delay.h"
#include "no_os_print_log.h"
#include "no_os_units.h"
/*****************************************************************************
 * @brief Basic example main execution.
 *
 * @return ret - Result of the example execution. If working correctly, will
 *               execute continuously the while(1) loop and will not return.
 *******************************************************************************/
int example_main()
{
	struct max31827_device *dev;
	int ret;
	int32_t val;

#ifndef CONFIG_FTD2XX
	struct no_os_uart_desc *uart;

	ret = no_os_uart_init(&uart, &uip);
	if (ret)
		goto error;

	no_os_uart_stdio(uart);
#endif

	pr_info("\r\nRunning MAX31827 Basic Example\r\n");

	ret = max31827_init(&dev, &max31827_ip);
	if (ret)
		goto free_uart;

	while (1) {
		ret = max31827_read_temp_input(dev, &val);
		if (ret)
			goto free_dev;

		pr_info("Temperature: %d mC\r\n", val);

		no_os_mdelay(1000);
	}

free_dev:
	max31827_remove(dev);
free_uart:
#ifndef CONFIG_FTD2XX
	no_os_uart_remove(uart);
#endif
error:
	pr_info("Error!\r\n");
	return ret;
}
