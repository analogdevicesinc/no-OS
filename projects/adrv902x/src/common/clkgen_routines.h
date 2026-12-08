/***************************************************************************//**
 *   @file   adrv902x/src/common/clkgen_routines.h
 *   @brief  Defines clkgen init and settings to be used by adrv902x examples.
 *   @author GMois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef CLKGEN_ROUTINES_H_
#define CLKGEN_ROUTINES_H_

#include "platform_includes.h"
#include "no_os_print_log.h"
#include "clk_axi_clkgen.h"
#include "adrv9025.h"

/* Initialize clk_axi_clkgen components. */
int clkgen_setup(struct axi_clkgen **rx_clkgen, struct axi_clkgen **tx_clkgen,
		 struct axi_clkgen **orx_clkgen, uint8_t jesd204c_en);
/* Remove clk_axi_clkgen components */
int clkgen_remove(struct axi_clkgen *rx_clkgen, struct axi_clkgen *tx_clkgen,
		  struct axi_clkgen *orx_clkgen);

#endif /* CLKGEN_ROUTINES_H_ */
