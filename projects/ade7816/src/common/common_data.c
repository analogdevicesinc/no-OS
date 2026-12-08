/***************************************************************************//**
 *   @file   common_data.c
 *   @brief  Defines common data to be used by ade7816 example.
 *   @author Radu Sabau (radu.sabau@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/
#include "common_data.h"

struct no_os_uart_init_param ade7816_uart_ip = {
	.device_id = UART_DEVICE_ID,
	.baud_rate = UART_BAUDRATE,
	.size = NO_OS_UART_CS_8,
	.platform_ops = UART_OPS,
	.parity = NO_OS_UART_PAR_NO,
	.stop = NO_OS_UART_STOP_1_BIT,
	.extra = UART_EXTRA,
};

struct no_os_spi_init_param ade7816_spi_ip = {
	.device_id = SPI_DEVICE_ID,
	.extra = SPI_EXTRA,
	.mode = NO_OS_SPI_MODE_0,
	.max_speed_hz = SPI_BAUDRATE,
	.platform_ops = SPI_OPS,
	.chip_select = SPI_CS,
};

struct no_os_gpio_init_param ade7816_reset_ip = {
	.port = GPIO_RESET_PORT_NUM,
	.pull = NO_OS_PULL_NONE,
	.number = GPIO_RESET_PIN_NUM,
	.platform_ops = GPIO_OPS,
	.extra = GPIO_EXTRA,
};

struct no_os_gpio_init_param ade7816_gpio_irq0_ip = {
	.port = GPIO_IRQ0_PORT_NUM,
	.pull = NO_OS_PULL_NONE,
	.number = GPIO_IRQ0_PIN_NUM,
	.platform_ops = GPIO_OPS,
	.extra = GPIO_EXTRA,
};

struct ade7816_init_param ade7816_ip = {
	.spi_param = &ade7816_spi_ip,
	.i2c_param = NULL,
	.reset_param = &ade7816_reset_ip,
	.ss_param = NULL,
	.gpio_irq0_param = &ade7816_gpio_irq0_ip,
	.gpio_irq1_param = NULL,
	.active_irq = ADE7816_IRQ0,
	.irq0_callback = NULL,
	.comm_type = ADE7816_SPI,
	.handle_irq0 = GPIO_HANDLE,
	.irq0_priority = 1,
};
