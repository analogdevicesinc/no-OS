/***************************************************************************//**
*   @file   common_data.c
*   @brief  Defines common data to be used by lt3074 examples.
*   @author Cedric Justine Encarnacion (cedricjustine.encarnacion@analog.com)
********************************************************************************
* Copyright (c) 2025-2026 Analog Devices, Inc.
*
* SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "common_data.h"

struct no_os_uart_init_param lt3074_uart_ip = {
	.device_id = UART_DEVICE_ID,
	.irq_id = UART_IRQ_ID,
	.asynchronous_rx = true,
	.baud_rate = UART_BAUDRATE,
	.size = NO_OS_UART_CS_8,
	.parity = NO_OS_UART_PAR_NO,
	.stop = NO_OS_UART_STOP_1_BIT,
	.platform_ops = UART_OPS,
	.extra = UART_EXTRA,
};

struct no_os_i2c_init_param lt3074_i2c_ip = {
	.device_id = I2C_DEVICE_ID,
	.max_speed_hz = 100000,
	.platform_ops = I2C_OPS,
	.slave_address = LT3074_PMBUS_59K_261K_ADDRESS,
	.extra = I2C_EXTRA,
};

struct lt3074_init_param lt3074_ip = {
	.i2c_init = &lt3074_i2c_ip,
	.pg_param = NULL,
	.en_param = NULL,
	.alert_param = NULL,
	.crc_en = true
};
