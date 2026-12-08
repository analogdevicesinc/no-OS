/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by lt8722 examples.
 *   @author Ramon Cristopher Calam (ramoncristopher.calam@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "lt8722.h"

extern struct no_os_uart_init_param lt8722_uart_ip;
extern struct no_os_spi_init_param lt8722_spi_ip;
extern struct no_os_gpio_init_param lt8722_swen_ip;
extern struct no_os_gpio_init_param lt8722_en_ip;
extern struct lt8722_init_param lt8722_ip;

#endif /* COMMON_DATA_H_ */
