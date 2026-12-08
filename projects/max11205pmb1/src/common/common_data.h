/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by max11205pmb1 examples.
 *   @author RBolboac (ramona.bolboaca@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "max11205.h"

extern struct no_os_uart_init_param max11205_uart_ip;

extern struct no_os_spi_init_param max11205_spi_ip;
extern struct no_os_gpio_init_param max11205_gpio_rdy_ip;
extern struct no_os_irq_init_param max11205_gpio_irq_ip;
extern struct max11205_init_param max11205_ip;

#endif /* COMMON_DATA_H_ */
