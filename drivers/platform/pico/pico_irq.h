/***************************************************************************//**
 *   @file   pico/pico_irq.h
 *   @brief  Header file for pico irq specifics.
 *   @author RBolboac (ramona.bolboaca@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef PICO_IRQ_H_
#define PICO_IRQ_H_

#include "no_os_irq.h"

/**
 * @brief pico platform specific irq platform ops structure
 */
extern const struct no_os_irq_platform_ops pico_irq_ops;

#endif
