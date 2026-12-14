/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Xilinx data-cache maintenance for CAPI.
 *
 * Wraps the standalone BSP range calls (xil_cache.h). The BSP flush writes
 * back and invalidates the lines.
 */

#include <capi_cache.h>
#include <xil_cache.h>
#include <stdint.h>
#include <errno.h>

int capi_cache_flush_range(void *addr, size_t len)
{
	if (!addr && len)
		return -EINVAL;

	Xil_DCacheFlushRange((UINTPTR)addr, len);

	return 0;
}

int capi_cache_invalidate_range(void *addr, size_t len)
{
	if (!addr && len)
		return -EINVAL;

	Xil_DCacheInvalidateRange((UINTPTR)addr, len);

	return 0;
}
