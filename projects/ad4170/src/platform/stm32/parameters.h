/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  Definition of STM32 platform data used by the AD4170 project.
 *   @author Janani Sunil (janani.sunil@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include "stm32_hal.h"
#include "stm32_spi.h"
#include "stm32_uart.h"

#define INTC_DEVICE_ID		0

/* UART device parameters */
#define UART_INSTANCE		&huart5
#define UART_DEVICE_ID		5U /* UART5 */
#define UART_IRQ_ID		UART5_IRQn
#define UART_BAUDRATE		230400
#define uart_platform_ops	stm32_uart_ops
#define UART_EXTRA		&ad4170_uart_extra_ip

#define SPI_DEVICE_ID		1 /* SPI1 */
#define GPIO_CS_PIN		15 /* PA15 */
#define GPIO_CS_PORT		0 /* GPIOA */
#define SPI_MAX_SPEED_HZ	11250000
#define spi_platform_ops	stm32_spi_ops
#define SPI_EXTRA		&ad4170_spi_extra_ip

extern UART_HandleTypeDef huart5;
extern struct stm32_uart_init_param ad4170_uart_extra_ip;
extern struct stm32_spi_init_param ad4170_spi_extra_ip;

#endif /* PARAMETERS_H_ */
