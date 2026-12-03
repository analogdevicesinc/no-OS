/***************************************************************************//**
 *   @file   adi_platform.h
 *   @brief  adrv910x HAL functions interface.
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2020-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef ADI_PLATFORM_H_
#define ADI_PLATFORM_H_

#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CLIENT_IGNORE

/**
 * BBIC Logging functions
 */
extern int32_t(*adi_hal_LogWrite)(void *devHalCfg, uint32_t logLevel,
				  const char *comment, va_list argp);

/**
 * BBIC Timer functions
 */
extern int32_t(*adi_hal_Wait_us)(void *devHalCfg, uint32_t time_us);

#endif /* CLIENT_IGNORE */

#ifdef __cplusplus
}
#endif
#endif /* ADI_PLATFORM_H_ */


