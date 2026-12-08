/***************************************************************************//**
 *   @file   altera_a10_cdr_pll.h
 *   @brief  Driver for the Altera CDR/CMU PLL dynamic reconfiguration.
 *   @author DBogdan (dragos.bogdan@analog.com)
********************************************************************************
 * Copyright (c) 2018-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef ALTERA_A10_CDR_PLL_H_
#define ALTERA_A10_CDR_PLL_H_

#include "altera_adxcvr.h"

int32_t altera_a10_cdr_pll_round_rate(struct adxcvr *xcvr,
				      uint32_t rate_khz);
int32_t altera_a10_cdr_pll_set_rate(struct adxcvr *xcvr,
				    uint32_t rate_khz);
uint32_t altera_a10_cdr_pll_recalc_rate(struct adxcvr *xcvr);

#endif
