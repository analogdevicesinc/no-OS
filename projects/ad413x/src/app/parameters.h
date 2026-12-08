/***************************************************************************//**
 *   @file   ad413x/src/app/parameters.h
 *   @brief  Parameters Definitions.
 *   @author Andrei Porumb (andrei.porumb@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include <xparameters.h>

#define SPI_DEVICE_ID 	0U
#define GPIO_OFFSET  	54U

#ifdef AD413X_CORAZ7S_CARRIER
#define RDY_PIN   	GPIO_OFFSET + 31U
#else
#define RDY_PIN   	GPIO_OFFSET + 32U
#endif
#define GPIO_IRQ_ID 	52U

#define UART_DEVICE_ID	XPAR_XUARTPS_0_DEVICE_ID
#ifdef AD413X_CORAZ7S_CARRIER
#define UART_IRQ_ID		XPAR_XUARTPS_0_INTR
#else
#define UART_IRQ_ID		XPAR_XUARTPS_1_INTR
#endif
#define UART_BAUDRATE	115200

#endif
