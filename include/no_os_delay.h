/***************************************************************************//**
 *   @file   no_os_delay.h
 *   @brief  Header file of Delay functions
 *   @author DBogdan (dragos.bogdan@analog.com)
********************************************************************************
 * Copyright (c) 2019-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef NO_OS_DELAY_H_
#define NO_OS_DELAY_H_

#include <stdint.h>

/**
 * @struct no_os_time
 * @brief Structure holding time data (seconds, microseconds).
 */
struct no_os_time {
	unsigned int s, us;
};

/* Generate microseconds delay. */
void no_os_udelay(uint32_t usecs);

/* Generate miliseconds delay. */
void no_os_mdelay(uint32_t msecs);

/* Get current time */
struct no_os_time no_os_get_time(void);

#endif // NO_OS_DELAY_H_
