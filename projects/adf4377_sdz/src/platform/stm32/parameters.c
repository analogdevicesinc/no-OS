/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  Definition of STM32 platform data used by adf4377 project.
 *   @author Antoniu Miclaus (antoniu.miclaus@analog.com)
 *   @author Jude Osemene (jude.osemene@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "parameters.h"
#include "common_data.h"

struct stm32_uart_init_param adf4377_uart_extra_ip = {
	.huart = &huart5,
};

struct stm32_spi_init_param adf4377_spi_extra_ip = {
	.chip_select_port = SPI_CS_PORT,
};

struct stm32_gpio_init_param adf4377_gpio_extra_ip = {
	.mode = GPIO_MODE_OUTPUT_PP,
	.speed = GPIO_SPEED_MEDIUM,
};

struct no_os_gpio_init_param adf4377_gpio_ip = {
	.number = GPIO_SDP,
	.port = GPIO_SDP_PORT,
	.platform_ops = GPIO_OPS,
	.extra = GPIO_EXTRA,
};
