/***************************************************************************//**
 *   @file   adrv904x/src/common/common_data.h
 *   @brief  Defines common data to be used by adrv904x examples.
 *   @author GMois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

/******************************************************************************/
/***************************** Include Files **********************************/
/******************************************************************************/
#include "platform_includes.h"
#include "no_os_gpio.h"
#include "no_os_spi.h"

/******************************************************************************/
/********************** Macros and Constants Definitions **********************/
/******************************************************************************/
extern const struct no_os_spi_init_param ad9528_spi_param;
extern struct no_os_gpio_init_param clkchip_gpio_init_param;

#endif /* COMMON_DATA_H_ */
