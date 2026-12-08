/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  Definitions specific to Linux platform used by ad9545
 *           project.
 *   @author Jonathan Santos (jonathan.santos@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "parameters.h"

struct linux_i2c_init_param ad9545_i2c_extra_ip = {
	.device_id = 0
};
