/***************************************************************************//**
 *   @file   max14916/src/common/common_data.h
 *   @brief  Defines common data to be used by max14916 examples.
 *   @author Radu Sabau (radu.sabau@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_
#include "parameters.h"

#include "max149x6-base.h"
#include "max14916.h"

#ifdef IIO_SUPPORT
#include "iio_max14916.h"
#endif

extern struct no_os_uart_init_param max14916_uart_ip;
extern struct no_os_spi_init_param max14916_spi_ip;
extern struct max149x6_init_param max14916_ip;

#endif /* COMMON_DATA_H_ */
