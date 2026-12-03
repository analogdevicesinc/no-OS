/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
 * \file
 * \brief PS2 implementation of the common HAL
 * 
 * Copyright (c) 2021 Analog Devices, Inc. All Rights Reserved.
 * This software is proprietary to Analog Devices, Inc. and its licensors.
 */

#ifndef _ADI_COMMON_HAL_PS2_H_
#define _ADI_COMMON_HAL_PS2_H_

#include <stdint.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

int32_t ps2_LogWrite(void *devHalCfg, uint32_t logLevel, const char *comment, va_list argp);
int32_t ps2_TimerWait_us(void *devHalCfg, uint32_t time_us);

#ifdef __cplusplus
}
#endif

#endif
