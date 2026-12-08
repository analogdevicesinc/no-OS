/*******************************************************************************
 *   @file   common_data.h
 *   @brief  Defines common data to be used by ltc2378 examples.
 *   @author Cherrence Sarip (cherrence.sarip@analog.com)
 ********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "ltc2378.h"
#ifdef IIO_SUPPORT
#include "iio_ltc2378.h"
#endif

extern struct no_os_uart_init_param uip;

extern const struct no_os_spi_init_param ltc2378_spi_ip;
extern const struct no_os_gpio_init_param ltc2378_gpio_cnv;
extern const struct no_os_gpio_init_param ltc2378_gpio_busy;
extern const struct ltc2378_init_param ltc2378_ip;

#endif /* COMMON_DATA_H_ */
