/***************************************************************************//**
 *   @file   mxc_sys.h
 *   @brief  Host test stub for the MSDK system API.
 *   @author Victor Pascu (victor.pascu@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef MXC_SYS_H_
#define MXC_SYS_H_
#include <stdint.h>
#define ISO_FREQ 60000000U
uint32_t MXC_SYS_RiscVClockRate(void);
#endif
