/***************************************************************************//**
 *   @file   no_os_display.h
 *   @brief  Header file of display utilitary functions
 *   @author Robert Budai (robert.budai@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef NO_OS_DISPLAY_H_
#define NO_OS_DISPLAY_H_

#include <stdint.h>

/**
 * @brief Converts a 2D array from row-major to column-major format on 8 bits MONOCHROME display
 */
int32_t no_os_row_major_to_column_major_8bits(uint8_t *, uint8_t *, int, int);

#endif // NO_OS_DISPLAY_H_
