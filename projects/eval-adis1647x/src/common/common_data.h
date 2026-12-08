/***************************************************************************//**
 *   @file   eval-adis1647x/src/common/common_data.h
 *   @brief  Defines common data to be used by eval-adis1647x examples.
 *   @author RBolboac (ramona.gradinariu@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "adis1647x.h"

extern struct no_os_uart_init_param adis1647x_uart_ip;
extern struct no_os_spi_init_param adis1647x_spi_ip;
extern struct no_os_gpio_init_param adis1647x_gpio_reset_ip;
extern struct adis_init_param adis1647x_ip;

#endif /* COMMON_DATA_H_ */
