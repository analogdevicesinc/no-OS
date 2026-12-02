/***************************************************************************//**
 *   @file   stress.h
 *   @brief  Stress tests of the CAPI fpga backends (SPI Engine, DMAC, CLKGEN).
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef AD5766_STRESS_H_
#define AD5766_STRESS_H_

#include "capi_spi.h"
#include "ad5766_capi.h"
#include "ad5766_core.h"

int stress_spi_echo(struct capi_spi_device *spi);
int stress_spi_timing(struct capi_spi_device *spi);
int stress_offload(struct ad5766_core *core,
		   const struct ad5766_core_init_param *base,
		   struct ad5766_capi_dev *dac);
int stress_clkgen(void);

#endif /* AD5766_STRESS_H_ */
