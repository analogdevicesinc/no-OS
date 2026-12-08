/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by adf4371 examples.
 *   @author Radu Sabau (radu.sabau@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "adf4371.h"
#include "no_os_spi.h"
#include "no_os_uart.h"
#include "no_os_util.h"


extern struct no_os_gpio_init_param	adf4371_ce_ip;
extern struct no_os_uart_init_param	adf4371_uart_ip;
extern struct no_os_spi_init_param	adf4371_spi_ip;
extern struct adf4371_init_param 	adf4371_ip;

#endif /* COMMON_DATA_H_ */
