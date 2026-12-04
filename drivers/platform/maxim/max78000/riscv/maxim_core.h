/***************************************************************************//**
 *   @file   maxim_core.h
 *   @brief  MAX78000 RISC-V (CPU1) core helpers.
 *   @author Victor Pascu (victor.pascu@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef MAXIM_CORE_H_
#define MAXIM_CORE_H_

#include <stdbool.h>
#include "max78000.h"

#define MAXIM_TIME_TIMER_ID MAXIM_RISCV_TIME_TIMER
#define MAXIM_IRQ_HANDLER __attribute__((interrupt("machine")))

/**
 * @brief Disable interrupts on the current core.
 * @return The previous interrupt state (mstatus.MIE), to be passed to
 *         maxim_irq_restore().
 */
static inline uint32_t maxim_irq_save(void)
{
	uint32_t state;

	__asm__ volatile("csrrci %0, mstatus, 8" : "=r"(state) :: "memory");
	return state;
}

/**
 * @brief Restore the interrupt state saved by maxim_irq_save().
 * @param state - Interrupt state returned by maxim_irq_save().
 */
static inline void maxim_irq_restore(uint32_t state)
{
	if (state & 8U)
		__asm__ volatile("csrsi mstatus, 8" ::: "memory");
}

/**
 * @brief Check whether a timer instance can be used by the timer driver.
 * The timer used as the CPU1 time base is reserved.
 * @param id - Timer instance index.
 * @return true if the timer is available, false otherwise.
 */
static inline bool maxim_timer_available(uint32_t id)
{
	return id != MAXIM_RISCV_TIME_TIMER;
}

/**
 * @brief Order shared-memory accesses between the two cores.
 *
 * The CPU1 core is a single in-order hart, so only the compiler needs ordering
 * here. Do not use a FENCE: executing it stalls CPU1 on the MAX78000 (observed
 * on a MAX78000EVKIT), which keeps the core from ever signalling the host.
 */
static inline void maxim_ipc_barrier(void)
{
	__asm__ volatile("" ::: "memory");
}

#endif /* MAXIM_CORE_H_ */
