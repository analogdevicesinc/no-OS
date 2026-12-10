/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera (Nios V) implementations of the capi_time weak hooks.
 *
 * Delays use the HAL busy loop (alt_busy_sleep). Uptime reads the 64-bit
 * RISC-V mtime counter, which runs at the CPU clock (ALT_CPU_FREQ).
 */

#include <capi_time.h>
#include <errno.h>
#include <stdint.h>
#include <system.h>
#include <intel_niosv.h>
#include <priv/alt_busy_sleep.h>

void capi_wait_us_impl(uint32_t us)
{
	alt_busy_sleep(us);
}

void capi_wait_ms_impl(uint32_t ms)
{
	while (ms--)
		alt_busy_sleep(1000U);
}

int capi_uptime_impl(uint64_t *us)
{
	uint64_t ticks;

	if (us == NULL)
		return -EINVAL;

	ticks = alt_niosv_mtime_get();
	/* Split to avoid overflowing ticks * 1e6. */
	*us = (ticks / ALT_CPU_FREQ) * 1000000ULL +
	      ((ticks % ALT_CPU_FREQ) * 1000000ULL) / ALT_CPU_FREQ;

	return 0;
}
