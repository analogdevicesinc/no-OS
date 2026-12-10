/***************************************************************************//**
 * @file parameters.h
 * @brief CAPI selftest parameters for Altera / Nios V.
 *
 * Peripheral map of the ad9084_ebz nios_a5e design (Agilex 5). All bases and
 * IRQs come from the BSP system.h. Loopbacks available in that design:
 *   GPIO/IRQ: sys_gpio_out bits 16-20 -> sys_gpio_in bits 16-20 (fabric
 *             wiring in system_top.v); sys_gpio_in raises IRQ 5 (level).
 *   TIMER:    sys_timer (Avalon interval timer), IRQ 4, no compare channel.
 *   SPI:      no MOSI/MISO loopback; CHIP_ID reads the ADF4382 on CS0
 *             (3-wire, merged in the fabric by ad_3w_spi).
 * No I2C, no second UART and no memory-to-memory DMA in the design.
 *
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/

#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include <system.h>
#include "capi_uart.h"
#include "altera_capi_uart.h"
#include "altera_capi_gpio.h"
#include "altera_capi_spi.h"
#include "altera_capi_timer.h"
#include "capi_timer.h"

#define PLATFORM_NAME		"ALTERA"

/* Console: JTAG UART (block until a JTAG host reads). */
#define UART_IDENTIFIER		SYS_UART_BASE
#define UART_OPS		&capi_uart_altera_jtag_ops
#define UART_EXTRA_TYPE		struct capi_uart_altera_config
#define UART_EXTRA_INIT		{ .drop_if_no_host = false, \
				  .write_depth = SYS_UART_WRITE_DEPTH }
#define UART_BAUDRATE		115200U

/*
 * GPIO: output-only and input-only PIOs, looped back on bits 16-20. Bits 0-15
 * are not looped, so only the pin-loopback cases run. The output PIO has no
 * readable latch, so the CAPI port drives bits 21-31 to 0 as well; on this
 * design that holds resetb/refclk_ready low, which is harmless here.
 */
#define GPIO_OUTPUT_IDENTIFIER	SYS_GPIO_OUT_BASE
#define GPIO_OUTPUT_NUM_PINS	21U
#define GPIO_OUTPUT_OPS		&capi_gpio_altera_ops
#define GPIO_OUTPUT_EXTRA	struct capi_gpio_altera_config
#define GPIO_OUTPUT_EXTRA_INIT	{ .mode = CAPI_GPIO_ALTERA_PIO_OUTPUT }

#define GPIO_INPUT_IDENTIFIER	SYS_GPIO_IN_BASE
#define GPIO_INPUT_NUM_PINS	21U
#define GPIO_INPUT_OPS		&capi_gpio_altera_ops
#define GPIO_INPUT_EXTRA	struct capi_gpio_altera_config
#define GPIO_INPUT_EXTRA_INIT	{ .mode = CAPI_GPIO_ALTERA_PIO_INPUT }

#define GPIO_HAS_PORT_LOOPBACK	0
#define GPIO_HAS_PIN_LOOPBACK	1
#define GPIO_OUTPUT_PIN_NUMBERS	{ 16U, 17U, 18U, 19U, 20U }
#define GPIO_INPUT_PIN_NUMBERS	{ 16U, 17U, 18U, 19U, 20U }

/* GPIO IRQ: the ack hook drops the level, so one event per pulse. */
#define GPIO_IRQ_EVENTS_PER_EDGE	1U

/* IRQ: the Nios V internal controller (only id 0). */
#define IRQ_CTRL_IDENTIFIER	0U

/* SPI: Avalon SPI master; mode/rate/bit order fixed in the IP. */
#define SPI_OPS			&capi_spi_altera_ops
#define SPI_IDENTIFIER		SYS_SPI_BASE
#define SPI_CLK_FREQ		0U
#define SPI_EXTRA_TYPE		struct capi_spi_altera_config
#define SPI_EXTRA_INIT		{					\
		.sclk_hz = SYS_SPI_TARGETCLOCK,				\
		.mode = (SYS_SPI_CLOCKPOLARITY << 1) | SYS_SPI_CLOCKPHASE, \
		.num_slaves = SYS_SPI_NUMSLAVES,			\
		.lsb_first = SYS_SPI_LSBFIRST,				\
	}
#define SPI_DEVICE_SPEED_HZ	SYS_SPI_TARGETCLOCK
#define SPI_DEVICE_MODE		CAPI_SPI_MODE_0
#define SPI_DEVICE_NATIVE_CS	0x1U	/* CS0: ADF4382 */
#define SPI_HAS_IRQ		0
#define SPI_HAS_DMA		0
#define SPI_HAS_LOOPBACK	0

/* ADF4382: soft reset (reg 0x00 = 0x81), then read CHIP_TYPE (0x03). */
#define SPI_CHIP_ID_INIT_TX	{ 0x00, 0x00, 0x81 }
#define SPI_CHIP_ID_INIT_WAIT_US	1000U
#define SPI_CHIP_ID_CMD		{ 0x80, 0x03 }
#define SPI_CHIP_ID_EXPECTED	{ 0x06 }

/* TIMER: 32-bit down counter, overflow IRQ only. */
#define TIMER_OPS		&capi_timer_altera_ops
#define TIMER_IDENTIFIER	SYS_TIMER_BASE
#define TIMER_INPUT_CLK_HZ	SYS_TIMER_FREQ
#define TIMER_OUTPUT_FREQ_HZ	SYS_TIMER_FREQ
#define TIMER_EXTRA_TYPE	struct capi_timer_altera_config
#define TIMER_EXTRA_INIT	{ .use_irq = true, .irq_id = SYS_TIMER_IRQ }
#define TIMER_DIRECTION		CAPI_TIMER_COUNT_DOWN
#define TIMER_HAS_COMPARE	0
#define TIMER_HAS_IRQ		1

/*
 * One period of ~168 ms at 100 MHz: far longer than the 100 us rate window,
 * so the counter cannot wrap inside it (the 16-bit default wraps every
 * 0.66 ms).
 */
#define TIMER_COUNTER_MAX	0x01000000U
#define TIMER_COUNTER_WIDTH	32U
#define TIMER_RATE_WINDOW_US	100U

#endif /* PARAMETERS_H_ */
