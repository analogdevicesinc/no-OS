/***************************************************************************//**
 *   @file   ad469x_evb/src/common/common_data.h
 *   @brief  Defines common data to be used by ad469x_evb examples.
 *   @author Axel Haslam (ahaslam@baylibre.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "ad469x.h"

extern struct no_os_uart_init_param iio_uart_ip;
extern struct ad469x_init_param ad469x_init_param;

#endif /* COMMON_DATA_H_ */
