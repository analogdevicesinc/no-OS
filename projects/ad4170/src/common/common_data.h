/***************************************************************************//**
 *   @file   common_data.h
 *   @brief  Defines common data to be used by the AD4170 examples.
 *   @author Janani Sunil (janani.sunil@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef COMMON_DATA_H_
#define COMMON_DATA_H_

#include "parameters.h"
#include "ad4170.h"
#include "no_os_uart.h"

/*
 * Device variant driven by this project. Change to ID_AD4170, ID_AD4171_8,
 * ID_AD4190 or ID_AD4195 to match the board being used.
 * ad4170_init() fails with -EFAULT when this does not match the product ID
 * the device reports.
 */
#ifndef AD4170_DEV_ID
#define AD4170_DEV_ID		ID_AD4171_8
#endif

/* Internal reference output, used as the ADC reference by the example. */
#define AD4170_VREF_MV		2500

/* Digital gain adjustment register value corresponding to a gain of 1. */
#define AD4170_GAIN_DEFAULT	0x555555

/* fADC = fCLK / (32 * FILTER_FS), i.e. 125 kSPS off the 16 MHz clock. */
#define AD4170_FILTER_FS	4

/* RDY GPIO monitor timeout loop counter. */
#define AD4170_RDY_CONV_TIMEOUT	10000000

extern struct no_os_uart_init_param ad4170_uart_ip;
extern struct ad4170_init_param ad4170_ip;

#endif /* COMMON_DATA_H_ */
