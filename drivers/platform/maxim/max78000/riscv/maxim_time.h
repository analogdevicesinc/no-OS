/***************************************************************************//**
 *   @file   maxim_time.h
 *   @brief  MAX78000 RISC-V (CPU1) time base interface.
 *   @author Victor Pascu (victor.pascu@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef MAXIM_TIME_H_
#define MAXIM_TIME_H_

/** @brief Reserve the configured timer for CPU1 elapsed time. */
int maxim_time_init(void);

#endif /* MAXIM_TIME_H_ */
