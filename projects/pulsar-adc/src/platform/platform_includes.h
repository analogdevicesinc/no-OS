/***************************************************************************//**
 *   @file   platform_includes.h
 *   @brief  Includes for used platforms used by pulsar-adc project.
 *   @author Axel Haslam (ahaslam@baylibre.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef PLATFORM_INCLUDES_H_
#define PLATFORM_INCLUDES_H_

#ifdef XILINX_PLATFORM
#include "xilinx/parameters.h"
#elif defined STM32_PLATFORM
#include "stm32/parameters.h"
#endif

#ifdef IIO_SUPPORT
#include "iio_app.h"
#endif

#endif /* PLATFORM_INCLUDES_H_ */
