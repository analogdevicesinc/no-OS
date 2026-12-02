/***************************************************************************//**
 *   @file   board.h
 *   @brief  Minimal MAX78000EVKIT camera BSP surface used by CPU1.
 *   @author Victor Pascu (victor.pascu@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef BOARD_H_
#define BOARD_H_

#include "mxc_device.h"
#include "gpio.h"

#ifndef BOARD_EVKIT_V1
#define BOARD_EVKIT_V1
#endif

#define SCCB_SCL_PORT MXC_GPIO0
#define SCCB_SCL_PIN  MXC_GPIO_PIN_30
#define SCCB_SDA_PORT MXC_GPIO0
#define SCCB_SDA_PIN  MXC_GPIO_PIN_31

#define POWER_OFF 0
#define POWER_ON  1

int Camera_Power(int on);

#endif /* BOARD_H_ */
