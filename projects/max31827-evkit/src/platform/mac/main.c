/*******************************************************************************
 *   @file   main.c
 *   @brief  Main file for MAC platform of max31827 project.
 *   @author Radu Sabau (radu.sabau@analog.com)
 *******************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/
#include "common_data.h"

extern int example_main();

/******************************************************************************
 * @brief Main function execution for MAC platform.
 *
 * @return ret - Result of the enabled examples execution.
 *****************************************************************************/
int main()
{
	return example_main();
}
