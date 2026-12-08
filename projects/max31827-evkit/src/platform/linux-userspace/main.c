/*******************************************************************************
 *   @file   main.c
 *   @brief  Main file for the linux-userspace platform of max31827-evkit project.
 *   @author Radu Sabau (radu.sabau@analog.com)
 *******************************************************************************
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "common_data.h"
#include "no_os_error.h"
#include "parameters.h"

extern int example_main();

int main()
{
	return example_main();
}
