/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Common HAL data-cache maintenance API.
 *
 * Keeps a memory buffer coherent with a bus master that bypasses the CPU data
 * cache, such as a DMA controller. Each platform implements these functions
 * directly (no ops structure: a CPU has exactly one data cache).
 *
 * Typical use:
 * - before a DMA reads a buffer the CPU wrote: capi_cache_flush_range();
 * - after a DMA wrote a buffer the CPU will read:
 *   capi_cache_invalidate_range().
 */

#ifndef CAPI_CACHE_H_
#define CAPI_CACHE_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Write back the cached data of a memory range to memory.
 *
 * The lines may also be invalidated, depending on the platform.
 *
 * @param [in] addr Start of the range.
 * @param [in] len Length of the range, in bytes.
 *
 * @return 0 in case of success, negative error code otherwise.
 */
int capi_cache_flush_range(void *addr, size_t len);

/**
 * @brief Discard the cached data of a memory range without writing it back.
 *
 * The next CPU read of the range comes from memory.
 *
 * @param [in] addr Start of the range.
 * @param [in] len Length of the range, in bytes.
 *
 * @return 0 in case of success, negative error code otherwise.
 */
int capi_cache_invalidate_range(void *addr, size_t len);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CAPI_CACHE_H_ */
