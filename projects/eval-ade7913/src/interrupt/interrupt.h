/***************************************************************************//**
 *   @file   inter.h
 *   @brief  Data ready interrupt file.
 *   @author REtz (radu.etz@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef INTERRUPT_H_
#define INTERRUPT_H_

#include "no_os_irq.h"

/*! Get GPIO flag value. */
int get_gpio_flag_state(void);

/*! Reset GPIO flag value. */
void reset_gpio_low_flag_state(void);

/*! Initialize interrupt phase */
int inter_init(struct ade7913_dev *dev);

#endif /* INTERRUPT_H_ */
