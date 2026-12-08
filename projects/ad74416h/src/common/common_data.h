/***************************************************************************//**
 *   @file   ad74416h/src/common/common_data.h
 *   @brief  Defines common data to be used by eval-ad74416h examples.
 *   @author Antoniu Miclaus (antoniu.miclaus@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "ad74416h.h"

extern struct no_os_uart_init_param ad74416h_uart_ip;
extern struct no_os_spi_init_param ad74416h_spi_ip;
extern struct ad74416h_init_param ad74416h_ip;
extern struct ad74416h_init_param ad74416h_ad1_ip;

#endif /* COMMON_DATA_H_ */
