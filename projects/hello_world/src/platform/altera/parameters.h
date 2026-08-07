/***************************************************************************//**
 *   @file   altera/parameters.h
 *   @brief  Definitions specific to Nios V hello_world example.
 *   @author Aurel Miron (aurel.miron@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include <stddef.h>
#include <stdint.h>

/*
 * For the Nios V / Intel FPGA BSP test, the console is the BSP-provided JTAG
 * UART. There is no no-OS UART platform driver for this target yet, so
 * main.c prints via the BSP's own stdio implementation directly instead of
 * going through no_os_uart_init().
 */

#endif /* PARAMETERS_H_ */
