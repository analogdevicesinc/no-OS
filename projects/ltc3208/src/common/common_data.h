/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by LTC3208 examples.
 *   @author Edelweise Escala (edelweise.escala@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "ltc3208.h"

extern const struct no_os_i2c_init_param iip;
extern const struct no_os_gpio_init_param gip;
extern struct ltc3208_init_param ltc3208_user_init;

#endif /* COMMON_DATA_H_ */
