/***************************************************************************//**
 *   @file   interrupt.h
 *   @brief  Data ready interrupt file.
 *   @author REtz (radu.etz@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef INTERRUPT_H_
#define INTERRUPT_H_

#include "no_os_irq.h"

/*! Get IRQN flag value. */
int get_irq_flag_state(void);

/*! Reset IRQN flag value. */
void reset_irq_flag_state(void);

/*! Initialize IRQN interrupt */
int inter_init_irq(struct ade7953_dev *dev);

/*! Get ZX flag value */
int get_zx_flag_state(void);

/*! Reset ZX flag value */
void reset_zx_flag_state(void);

/*! Initialize ZX interrupt */
int inter_init_zx(struct ade7953_dev *dev);

#endif /* INTERRUPT_H_ */
