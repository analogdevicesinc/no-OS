/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  Definitions specific to STM32 platform used by ad7866 project.
 *   @author John Erasmus Mari Geronimo (johnerasmusmari.geronimo@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include "stm32_hal.h"
#include "stm32_gpio.h"
#include "stm32_spi.h"
#include "stm32_uart.h"
#include "stm32_uart_stdio.h"

#define UART_EXTRA			&uart_extra_ip
#define UART_OPS			&stm32_uart_ops
#define SPI_OPS				&stm32_spi_ops
#define SPI_EXTRA			&spi_extra_ip
#define GPIO_OPS			&stm32_gpio_ops
#define GPIO_EXTRA			&gpio_extra_ip

/* ST-LINK virtual COM port */
extern UART_HandleTypeDef huart3;
#define UART_HANDLE			&huart3
#define UART_DEVICE_ID			1
#define UART_BAUDRATE			115200
#define UART_IRQ_ID			USART3_IRQn

/*
 * EVAL-CN0368-SDPZ on the J3 header, wired with jumpers to the Arduino
 * header: SCLK to D13 (PA5), DOUT to D12 (PG9) and /CS to D10 (PD14).
 * RANGE is tied to the 5 V supply of the board and DOUTB is not connected.
 * A0 is low unless its test point is wired to D3 (PE13).
 */
#define SPI_DEVICE_ID			1
#define SPI_BAUDRATE			2000000
#define SPI_CLOCK			HAL_RCC_GetPCLK2Freq
#define SPI_CS_PORT			3
#define SPI_CS				14

#ifdef AD7866_A0_WIRED
#define GPIO_A0_PORT			4
#define GPIO_A0				13
#endif

#define HW_CARRIER_NAME			"NUCLEO_H563ZI"

extern struct stm32_uart_init_param uart_extra_ip;
extern struct stm32_spi_init_param spi_extra_ip;
extern struct stm32_gpio_init_param gpio_extra_ip;

#endif /* PARAMETERS_H_ */
