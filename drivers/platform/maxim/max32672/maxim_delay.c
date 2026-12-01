/*******************************************************************************
 *   @file   maxim_delay.c
 *   @brief  Implementation of maxim delay functions.
 *   @author Ciprian Regus (ciprian.regus@analog.com)
********************************************************************************
 * Copyright 2022(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "no_os_delay.h"
#include "no_os_util.h"
#include "mxc_delay.h"
#include "mxc_sys.h"

static volatile unsigned long long _system_ticks = 0;

extern void SysTick_Handler(void);

/* ************************************************************************** */
void SysTick_Handler(void)
{
	MXC_DelayHandler();
	_system_ticks++;
}

/**
 * @brief Generate microseconds delay.
 * @param usecs - Delay in microseconds.
 */
void no_os_udelay(uint32_t usecs)
{
	MXC_Delay(MXC_DELAY_USEC(usecs));
}

/**
 * @brief Generate milliseconds delay.
 * @param msecs - Delay in milliseconds.
 */
void no_os_mdelay(uint32_t msecs)
{
	MXC_Delay(MXC_DELAY_MSEC(msecs));
}

/**
 * @brief Get current time.
 * @return Current time structure from system start (seconds, microseconds).
 */
struct no_os_time no_os_get_time(void)
{
	struct no_os_time t;
	uint64_t sub_ms;
	uint64_t ticks;
	uint32_t load = SysTick->LOAD;
	uint32_t val;
	uint32_t pend;

	do {
		ticks = _system_ticks;
		val = SysTick->VAL;
		pend = SCB->ICSR & SCB_ICSR_PENDSTSET_Msk;
	} while (ticks != _system_ticks);

	/* Counter wrapped but SysTick_Handler has not run yet */
	if (pend && val > load / 2)
		ticks++;

	sub_ms = ((uint64_t)(load - val) * 1000) / (load + 1);
	t.s = ticks / 1000;
	t.us = (ticks - t.s * 1000) * 1000 + sub_ms;

	return t;
}
