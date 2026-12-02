/***************************************************************************//**
 *   @file   riscvrx_delay.c
 *   @brief  Implementation of delay Functions for Lattice RISC-V RX.
 *   @author Vilmos-Csaba Jozsa (vilmoscsaba.jozsa@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

/******************************************************************************/
/***************************** Include Files **********************************/
/******************************************************************************/

#include "no_os_delay.h"
#include "no_os_util.h"
#include "hal.h"
#include "parameters.h"

#ifdef NO_OS_LATTICE_SIMULATION
#define LATTICE_MAX_SIM_DELAY_US	100U
static inline uint32_t lattice_sim_delay_us(uint32_t requested_us)
{
	return requested_us > LATTICE_MAX_SIM_DELAY_US ?
	       LATTICE_MAX_SIM_DELAY_US : requested_us;
}
#endif

/******************************************************************************/
/************************ Functions Definitions *******************************/
/******************************************************************************/

/**
 * @brief Generate microseconds delay.
 * @param usecs - Delay in microseconds.
 */
void no_os_udelay(uint32_t usecs)
{
	uint64_t new_tick;
	uint64_t old_tick;

#ifdef NO_OS_LATTICE_SIMULATION
	usecs = lattice_sim_delay_us(usecs);
#endif

#ifndef CLOCK_OS
#error Error, Please define CLOCK_OS frequency in parameters.h!
#else
#if CLOCK_OS < 1000000
#error Error, CLOCK_OS must be greater than or equal to 1000000!
#endif
	uint64_t u_ticks = ((CLOCK_OS / 1000000) * usecs);
#endif

	old_tick = CLINT_MTIME_H;
	old_tick = CLINT_MTIME_L | (old_tick << 32);

	do {
		new_tick = CLINT_MTIME_H;
		new_tick = CLINT_MTIME_L | (new_tick << 32);

	} while ((new_tick - old_tick) <= u_ticks);
}

/**
 * @brief Generate miliseconds delay.
 * @param msecs - Delay in miliseconds.
 */
void no_os_mdelay(uint32_t msecs)
{
#ifdef NO_OS_LATTICE_SIMULATION
	no_os_udelay(msecs);
#else
	no_os_udelay(msecs * 1000);
#endif
}

/**
 * @brief Get current time.
 * @return Current time structure from system start (seconds, microseconds).
 */
struct no_os_time no_os_get_time(void)
{
	struct no_os_time t = {0, 0};

#ifndef CLOCK_OS
#error Please define CLOCK_OS in sys_platform.h!
#else
	uint64_t cycle_times;
	uint32_t rem;

	cycle_times = CLINT_MTIME_H;
	cycle_times = CLINT_MTIME_L | (cycle_times << 32);

	t.s = no_os_div_u64_rem(cycle_times, CLOCK_OS, &rem);
	t.us = no_os_div_u64((uint64_t)rem * 1000000, CLOCK_OS);
#endif

	return t;
}
