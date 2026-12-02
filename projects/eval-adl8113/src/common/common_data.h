/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by eval-adl8113 project.
 *   @author Raul Geo <Raul.Georgian@analog.com>
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "adl8113.h"
#include "no_os_gpio.h"
#include "no_os_uart.h"
#include "parameters.h"

extern struct no_os_gpio_init_param led_red_ip;
extern struct no_os_gpio_init_param led_green_ip;
extern struct no_os_gpio_init_param led_blue_ip;
extern struct no_os_gpio_init_param button1_ip;
extern struct no_os_gpio_init_param button2_ip;
extern struct adl8113_init_param adl8113_param;
extern struct no_os_uart_init_param adl8113_uart_ip;

#endif /* COMMON_DATA_H_ */
