/***************************************************************************//**
 *   @file   common_data.c
 *   @brief  Defines common data to be used by ad7866 examples.
 *   @author John Erasmus Mari Geronimo (johnerasmusmari.geronimo@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "common_data.h"

struct no_os_uart_init_param ad7866_uart_ip = {
	.device_id = UART_DEVICE_ID,
	.irq_id = UART_IRQ_ID,
	.asynchronous_rx = true,
	.baud_rate = UART_BAUDRATE,
	.size = NO_OS_UART_CS_8,
	.parity = NO_OS_UART_PAR_NO,
	.stop = NO_OS_UART_STOP_1_BIT,
	.extra = UART_EXTRA,
	.platform_ops = UART_OPS,
};

static struct no_os_spi_init_param ad7866_spi_ip = {
	.device_id = SPI_DEVICE_ID,
	.max_speed_hz = SPI_BAUDRATE,
	.chip_select = SPI_CS,
	.mode = NO_OS_SPI_MODE_2,
	.bit_order = NO_OS_SPI_BIT_ORDER_MSB_FIRST,
	.platform_ops = SPI_OPS,
	.extra = SPI_EXTRA,
};

#ifdef GPIO_A0_PORT
static struct no_os_gpio_init_param ad7866_gpio_a0_ip = {
	.port = GPIO_A0_PORT,
	.number = GPIO_A0,
	.platform_ops = GPIO_OPS,
	.extra = GPIO_EXTRA,
};
#endif

/* Set vref_mv to match the reference setup of the board. */
struct ad7866_init_param ad7866_ip = {
	.spi_init = &ad7866_spi_ip,
#ifdef GPIO_A0_PORT
	.gpio_a0_init = &ad7866_gpio_a0_ip,
#else
	/* A0 is tied low, so only VA1 and VB1 are converted */
	.gpio_a0_init = NULL,
#endif
	/* RANGE is tied to the supply: VREF +/- VREF, twos complement */
	.gpio_range_init = NULL,
	.vref_mv = AD7866_VREF_INTERNAL_MV,
	.pair = AD7866_PAIR_1,
	.range = AD7866_RANGE_VREF_PM_VREF,
};
