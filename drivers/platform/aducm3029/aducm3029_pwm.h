/***************************************************************************//**
 *   @file   aducm3029_pwm.h
 *   @brief  Header file for aducm3029 pwm specifics.
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef ADUCM3029_PWM_H_
#define ADUCM3029_PWM_H_

#include "no_os_pwm.h"

/**
 * @brief ADUCM3029 specific PWM platform ops structure
 */
extern const struct no_os_pwm_platform_ops aducm3029_pwm_ops;

#endif // ADUCM3029_PWM_H_
