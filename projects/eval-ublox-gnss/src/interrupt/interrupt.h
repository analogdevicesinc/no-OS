/***************************************************************************//**
 *   @file   interrupt.h
 *   @brief  Header file of interrupt configuration for eval-ublox-gnss project.
 *   @author Radu Etz (radu.etz@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef INTERRUPT_H_
#define INTERRUPT_H_

#include "nmea_ubx.h"

/* Interrupt initialization */
int interrupt_init(struct gnss_dev *gnss_dev);

/* Interrupt removal */
int interrupt_remove(struct gnss_dev *gnss_dev);

/* Get interrupt flag value */
int get_irq_flag_state(void);

/* Interrupt flag state */
void reset_irq_flag_state(void);

#endif /* INTERRUPT_H_ */
