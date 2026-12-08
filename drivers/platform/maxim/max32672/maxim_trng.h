/***************************************************************************//**
 *   @file   maxim_trng.h
 *   @brief  MAX32672 specific header for TRNG driver
 *   @author Antoniu Miclaus (antoniu.miclaus@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef MAXIM_TRNG_H_
#define MAXIM_TRNG_H_

#include "no_os_trng.h"

/**
 * @brief Max32672 specific TRNG platform ops structure
 */
extern const struct no_os_trng_platform_ops max_trng_ops;

#endif // MAXIM_TRNG_H_
