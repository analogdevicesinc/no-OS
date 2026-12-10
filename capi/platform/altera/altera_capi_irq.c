/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform IRQ driver for CAPI (Nios V internal controller).
 *
 * IRQ numbers are the Platform Designer interrupt numbers (0..NIOSV_NIRQ-1),
 * the same ones passed to ad_cpu_interrupt in the HDL. The HAL maps them to
 * the RISC-V mie/mip bits 16 and up.
 *
 * The Nios V CLINT has no priorities and its platform lines are level-high,
 * cleared at the peripheral, so priority, trigger and clear-pending calls
 * return -ENOTSUP except for the one trigger mode the hardware has.
 */
#include <capi_irq.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/alt_irq.h>
#include <intel_niosv.h>

#ifndef ALT_ENHANCED_INTERRUPT_API_PRESENT
#error "CAPI IRQ on Nios V needs the HAL enhanced interrupt API"
#endif

/* Nios V has a single internal interrupt controller. */
#define ALTERA_CAPI_IRQ_IC_ID	0U

struct altera_capi_irq_slot {
	capi_isr_callback_t isr;
	void *arg;
};

static struct altera_capi_irq_slot irq_slots[NIOSV_NIRQ];
static bool irq_initialized;

/* HAL entry point; forwards to the CAPI callback of this line. */
static void altera_capi_irq_trampoline(void *context)
{
	struct altera_capi_irq_slot *slot = context;

	if (slot->isr != NULL)
		slot->isr(slot->arg);
}

static int altera_capi_irq_check(uint32_t irq)
{
	if (!irq_initialized)
		return -EPERM;

	if (irq >= NIOSV_NIRQ)
		return -EINVAL;

	return 0;
}

/**
 * @brief Initialize the IRQ layer.
 *
 * @param[in] config irq_ctrl_id must be 0 (the only controller); extra unused.
 * @return 0 on success, -EINVAL on a bad controller id.
 */
int capi_irq_init(struct capi_irq_config *config)
{
	if (config == NULL || config->irq_ctrl_id != ALTERA_CAPI_IRQ_IC_ID)
		return -EINVAL;

	if (irq_initialized)
		return 0;

	for (uint32_t i = 0; i < NIOSV_NIRQ; i++) {
		irq_slots[i].isr = NULL;
		irq_slots[i].arg = NULL;
	}
	irq_initialized = true;

	return 0;
}

/**
 * @brief Disable and unregister every line connected through CAPI.
 *
 * @return 0 on success, -EPERM if not initialized.
 */
int capi_irq_deinit(void)
{
	if (!irq_initialized)
		return -EPERM;

	for (uint32_t i = 0; i < NIOSV_NIRQ; i++) {
		if (irq_slots[i].isr == NULL)
			continue;

		alt_ic_isr_register(ALTERA_CAPI_IRQ_IC_ID, i, NULL, NULL, NULL);
		alt_ic_irq_disable(ALTERA_CAPI_IRQ_IC_ID, i);
		irq_slots[i].isr = NULL;
		irq_slots[i].arg = NULL;
	}
	irq_initialized = false;

	return 0;
}

/**
 * @brief Set mstatus.MIE.
 */
int capi_irq_global_enable(void)
{
	alt_irq_cpu_enable_interrupts();

	return 0;
}

/**
 * @brief Clear mstatus.MIE.
 */
int capi_irq_global_disable(void)
{
#if NIOSV_HAS_IRQ_SUPPORT
	NIOSV_CLR_CSR(NIOSV_MSTATUS_CSR, NIOSV_MSTATUS_MIE_MASK);
#endif

	return 0;
}

int capi_irq_enable(uint32_t irq)
{
	int ret = altera_capi_irq_check(irq);

	if (ret)
		return ret;

	return alt_ic_irq_enable(ALTERA_CAPI_IRQ_IC_ID, irq) ? -EIO : 0;
}

int capi_irq_disable(uint32_t irq)
{
	int ret = altera_capi_irq_check(irq);

	if (ret)
		return ret;

	return alt_ic_irq_disable(ALTERA_CAPI_IRQ_IC_ID, irq) ? -EIO : 0;
}

/**
 * @brief Connect (or, with isr NULL, disconnect) a callback to a line.
 *
 * alt_ic_isr_register() enables the line as a side effect; the previous
 * enable state is restored so connect and enable stay separate steps.
 *
 * @return 0 on success, -EPERM, -EINVAL or -EIO.
 */
int capi_irq_connect(uint32_t irq, capi_isr_callback_t isr, void *arg)
{
	struct altera_capi_irq_slot *slot;
	alt_u32 was_enabled;
	int ret;

	ret = altera_capi_irq_check(irq);
	if (ret)
		return ret;

	slot = &irq_slots[irq];
	was_enabled = alt_ic_irq_enabled(ALTERA_CAPI_IRQ_IC_ID, irq);

	/* Keep the line quiet while the slot changes. */
	alt_ic_irq_disable(ALTERA_CAPI_IRQ_IC_ID, irq);
	slot->isr = isr;
	slot->arg = arg;

	if (alt_ic_isr_register(ALTERA_CAPI_IRQ_IC_ID, irq,
				isr ? altera_capi_irq_trampoline : NULL,
				isr ? slot : NULL, NULL)) {
		slot->isr = NULL;
		slot->arg = NULL;
		return -EIO;
	}

	if (was_enabled && isr != NULL)
		alt_ic_irq_enable(ALTERA_CAPI_IRQ_IC_ID, irq);
	else
		alt_ic_irq_disable(ALTERA_CAPI_IRQ_IC_ID, irq);

	return 0;
}

/**
 * @brief Not supported: platform lines are level and cleared at the source.
 */
int capi_irq_clear_pending(uint32_t irq)
{
	int ret = altera_capi_irq_check(irq);

	return ret ? ret : -ENOTSUP;
}

/**
 * @brief Report whether the line is asserted (mip bit), enabled or not.
 *
 * @param[in] irq Line number.
 * @param[out] pactive 1 if asserted, 0 otherwise.
 * @return 0 on success, -EPERM, -EINVAL, or -ENOTSUP with the CLIC.
 */
int capi_irq_get_status(uint32_t irq, uint32_t *pactive)
{
	int ret = altera_capi_irq_check(irq);

	if (ret)
		return ret;
	if (pactive == NULL)
		return -EINVAL;

#if NIOSV_HAS_CLIC || !NIOSV_HAS_IRQ_SUPPORT
	return -ENOTSUP;
#else
	alt_u32 mip;

	NIOSV_READ_CSR(NIOSV_MIP_CSR, mip);
	*pactive = (mip >> (irq + 16U)) & 1U;

	return 0;
#endif
}

int capi_irq_set_priority(uint32_t irq, uint32_t priority)
{
	int ret = altera_capi_irq_check(irq);

	(void)priority;

	return ret ? ret : -ENOTSUP;
}

int capi_irq_get_priority(uint32_t irq, uint32_t *priority)
{
	int ret = altera_capi_irq_check(irq);

	if (ret)
		return ret;
	if (priority == NULL)
		return -EINVAL;

	return -ENOTSUP;
}

/**
 * @brief Only CAPI_IRQ_LEVEL_HIGH is accepted (the only hardware mode).
 */
int capi_irq_set_level_edge_trigger(uint32_t irq,
				    enum capi_irq_trig_level trigger)
{
	int ret = altera_capi_irq_check(irq);

	if (ret)
		return ret;

	return trigger == CAPI_IRQ_LEVEL_HIGH ? 0 : -ENOTSUP;
}
