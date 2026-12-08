/***************************************************************************//**
 *   @file   main.c
 *   @brief  Main file for the MAX42500 project.
 *   @author Joshua Maniti (Joshua.Maniti@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "parameters.h"
#include "common_data.h"

extern int example_main(void);

int main()
{
	return example_main();
}
