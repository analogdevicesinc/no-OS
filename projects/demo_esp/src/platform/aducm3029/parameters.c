/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  Definition of aducm3029 platform data used by demo_esp
 *   @author Antoniu Miclaus (antoniu.miclaus@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "parameters.h"

struct aducm_timer_init_param timer_extra_ip = {
	.source_freq = PCLK_DIV256,
};
