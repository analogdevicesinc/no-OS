/*******************************************************************************
 *   @file   common_data.h
 *   @brief  Defines common data to be used by MAX20362 examples.
 *   @author Wilbert Jethro R. Limjoco (Wilbertjethro.Limjoco@analog.com)
********************************************************************************
* Copyright (c) 2026 Analog Devices, Inc.
*
* SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "no_os_uart.h"
#include "no_os_i2c.h"
#include "no_os_gpio.h"
#include "no_os_util.h"
#include "no_os_delay.h"
#include "max20362.h"
#include "parameters.h"

extern struct no_os_uart_init_param uart_ip;
extern struct max20362_init_param max20362_ip;

#endif // COMMON_DATA_H_
