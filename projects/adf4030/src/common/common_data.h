/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by ADF4030 examples.
 *   @author Sirac Kucukarabacioglu (sirac.kucukarabacioglu@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "adf4030.h"
#include "no_os_spi.h"
#include "no_os_uart.h"
#include "no_os_util.h"

extern struct no_os_uart_init_param	adf4030_uart_ip;
extern struct no_os_spi_init_param	adf4030_spi_ip;
extern struct adf4030_init_param 	adf4030_ip;

#endif /* COMMON_DATA_H_ */
