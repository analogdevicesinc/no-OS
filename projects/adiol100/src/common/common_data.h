/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  ADIOL100 project common data declarations.
 *   @author Liviu Stan (liviu.stan@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "adiol100.h"
#include "no_os_irq.h"

extern struct no_os_uart_init_param adiol100_uart_ip;
extern struct no_os_spi_init_param  adiol100_spi_ip;
extern struct adiol100_init_param   adiol100_ip;
extern struct no_os_irq_init_param  gpio_irq_ip;
extern struct no_os_irq_init_param  nvic_ip;

#endif
