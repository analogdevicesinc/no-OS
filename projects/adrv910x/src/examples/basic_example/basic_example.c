/***************************************************************************//**
 *   @file   adrv910x/src/examples/basic_example/basic_example.c
 *   @brief  Basic example for the adrv910x project: bring the device up
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2020-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <stdio.h>

#include "common_data.h"
#include "basic_example.h"

/***************************************************************************//**
 * @brief Basic example: initialize the device and the AXI cores and stop.
 *
 * @return ret - Result of the example execution.
*******************************************************************************/
int example_main(void)
{
	struct adrv910x_rf_phy phy = { 0 };
	int ret;

	ret = adrv910x_common_init(&phy);
	if (ret)
		return ret;

	printf("Bye\n");

	adrv910x_common_remove(&phy);

	return 0;
}
