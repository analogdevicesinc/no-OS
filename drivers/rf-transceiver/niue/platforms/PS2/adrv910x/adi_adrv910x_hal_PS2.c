/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
 * \file
 * \brief PS2 implementation of the ADRV910X HAL
 * 
 * Copyright (c) 2021 Analog Devices, Inc. All Rights Reserved.
 * This software is proprietary to Analog Devices, Inc. and its licensors.
 */

#include "adi_adrv910x_hal_PS2.h"

int32_t ps2_adi_adrv910x_hal_open(void *devHalCfg)
{
    /* ps2 code goes here */
    return 0;
}

int32_t ps2_adi_adrv910x_hal_close(void *devHalCfg)
{
    /* ps2 code goes here */
    return 0;
}

int32_t ps2_adi_adrv910x_hal_spi_write(void *devHalCfg, const uint8_t txData[], uint32_t numTxBytes)
{
    /* ps2 code goes here */
    return 0;
}

int32_t ps2_adi_adrv910x_hal_spi_read(void *devHalCfg, const uint8_t txData[], uint8_t rxData[], uint32_t numTxRxBytes)
{
    /* ps2 code goes here */
    return 0;
}

int32_t ps2_adi_adrv910x_hal_resetbPin_set(void *devHalCfg, uint8_t pinLevel)
{
    /* ps2 code goes here */
    return 0;
}
