/***************************************************************************//**
 * @file main.c
 * @brief CAPI selftest entry point for Altera / Nios V.
 *
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <io.h>
#include <altera_avalon_pio_regs.h>
#include "capi_irq.h"
#include "parameters.h"
#include "common_data.h"

extern int example_main(void);

/* Loopback pin used by the IRQ suite (first entry of the pin map). */
#define GPIO_IRQ_PIN		16U
#define GPIO_IRQ_MASK		(1U << GPIO_IRQ_PIN)

/**
 * @brief Unmask the loopback input pin in the sys_gpio_in IRQ mask.
 */
int platform_gpio_irq_arm(uint32_t *irq_line)
{
	if (irq_line == NULL)
		return -EINVAL;

	IOWR_ALTERA_AVALON_PIO_IRQ_MASK(SYS_GPIO_IN_BASE, GPIO_IRQ_MASK);
	*irq_line = SYS_GPIO_IN_IRQ;

	return 0;
}

/**
 * @brief Acknowledge the loopback interrupt.
 *
 * sys_gpio_in has a level interrupt and no edge capture, so the line stays
 * asserted while the pin is high. Drive the looped-back output low here to
 * drop it; otherwise the ISR would re-enter until the test lowers the pin.
 * Writing 0 matches what the CAPI output port drives on the other bits.
 */
bool platform_gpio_irq_ack(void)
{
	if (!(IORD_ALTERA_AVALON_PIO_DATA(SYS_GPIO_IN_BASE) & GPIO_IRQ_MASK))
		return false;

	IOWR_ALTERA_AVALON_PIO_DATA(SYS_GPIO_OUT_BASE, 0);

	return true;
}

void platform_gpio_irq_disarm(void)
{
	IOWR_ALTERA_AVALON_PIO_IRQ_MASK(SYS_GPIO_IN_BASE, 0);
}

int main(void)
{
	if (capi_irq_init(&irq_config) == 0)
		(void)capi_irq_global_enable();

	return example_main();
}
