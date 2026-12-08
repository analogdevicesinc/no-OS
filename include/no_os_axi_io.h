/***************************************************************************//**
 *   @file   no_os_axi_io.h
 *   @brief  Header file of AXI IO.
 *   @author Antoniu Miclaus (antoniu.miclaus@analog.com)
********************************************************************************
 * Copyright (c) 2019-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef NO_OS_AXI_IO_H_
#define NO_OS_AXI_IO_H_

#include <stdint.h>

/* AXI IO Read data */
int32_t no_os_axi_io_read(uint32_t base, uint32_t offset, uint32_t *data);

/* AXI IO Write data */
int32_t no_os_axi_io_write(uint32_t base, uint32_t offset, uint32_t data);

#endif // NO_OS_AXI_IO_H_
