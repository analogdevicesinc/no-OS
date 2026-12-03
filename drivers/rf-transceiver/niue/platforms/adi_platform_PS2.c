/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
 * Copyright (c) 2021 Analog Devices, Inc. All Rights Reserved.
 * This software is proprietary to Analog Devices, Inc. and its licensors.
 */

#include "adi_common_hal_PS2.h"
#include "adi_adrv910x_hal_PS2.h"

int32_t adi_adrv910x_ps2_hal_open(void *cfg);
int32_t adi_adrv910x_ps2_hal_close(void *cfg);

/* Logging interface */
int32_t(*adi_common_hal_LogWrite)(void *devHalCfg, uint32_t logLevel, const char *comment, va_list args) = ps2_LogWrite;

/* Timer interface */
int32_t(*adi_common_hal_Wait_us)(void *devHalCfg, uint32_t time_us) = ps2_TimerWait_us;

/* Pointer assignments for ADRV910X HAL */
int32_t(*adi_adrv910x_hal_open)(void *devHalCfg) = adi_adrv910x_ps2_hal_open;
int32_t(*adi_adrv910x_hal_close)(void *devHalCfg) = adi_adrv910x_ps2_hal_close;
int32_t(*adi_adrv910x_hal_spi_write)(void *devHalCfg, const uint8_t txData[], uint32_t numTxBytes) = ps2_adi_adrv910x_hal_spi_write;
int32_t(*adi_adrv910x_hal_spi_read)(void *devHalCfg, const uint8_t txData[], uint8_t rxData[], uint32_t numRxBytes) = ps2_adi_adrv910x_hal_spi_read;

//int32_t(*adi_adrv910x_hal_resetbPin_set)(void *devHalCfg, uint8_t pinLevel) = ps2_adi_adrv910x_hal_resetbPin_set;
