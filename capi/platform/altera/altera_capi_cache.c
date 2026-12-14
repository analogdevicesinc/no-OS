/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera (Nios V) data-cache maintenance for CAPI.
 *
 * Wraps the Nios V HAL calls. The HAL flush writes back and invalidates the
 * lines; on a core without a data cache both calls are no-ops.
 */

#include <capi_cache.h>
#include <sys/alt_cache.h>
#include <errno.h>

int capi_cache_flush_range(void *addr, size_t len)
{
	if (!addr && len)
		return -EINVAL;

	alt_dcache_flush(addr, len);

	return 0;
}

int capi_cache_invalidate_range(void *addr, size_t len)
{
	if (!addr && len)
		return -EINVAL;

	alt_dcache_flush_no_writeback(addr, len);

	return 0;
}
