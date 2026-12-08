/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by lt7170 examples.
 *   @author Cherrence Sarip (cherrence.sarip@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "no_os_i2c.h"
#include "parameters.h"
#include "lt7170.h"

#define LT7170_PMBUS_ADDRESS                   0x4F

extern struct no_os_uart_init_param lt7170_uart_ip;
extern struct no_os_i2c_init_param lt7170_i2c_ip;
extern struct lt7170_init_param lt7170_ip;

#endif /* COMMON_DATA_H_ */
