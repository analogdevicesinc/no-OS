/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Common HAL transceiver (SERDES PHY) API.
 *
 * Covers the vendor-specific steps a high-speed serial link needs from its
 * FPGA transceivers before the link protocol (e.g. JESD204) can run: gating on
 * the reference clock, releasing the PHY from reset, waiting until it reports
 * ready and, where the hardware allows it, changing the lane rate.
 *
 * The interface is vendor-neutral; one backend exists per transceiver family
 * (for example Intel GTS on Agilex 5, AMD GT on Zynq UltraScale+). A backend
 * returns -ENOTSUP for a step its hardware does not have.
 */

#ifndef CAPI_XCVR_H_
#define CAPI_XCVR_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * The transceiver handle.
 */
struct capi_xcvr_handle {
	/** Set if init() has allocated the required memory. */
	bool init_allocated;
	/** Transceiver specific operations. */
	const struct capi_xcvr_ops *ops;
	/** Transceiver name, for log messages. */
	const char *name;
	/** Reference to transceiver private information. */
	void *priv;
};

/**
 * The transceiver configuration.
 */
struct capi_xcvr_config {
	/** Transceiver specific operations. */
	const struct capi_xcvr_ops *ops;
	/** Optional transceiver name, for log messages. */
	const char *name;
	/** Backend-specific configuration. */
	void *extra;
};

/**
 * @brief Initialize the transceiver.
 *
 * Does not touch the hardware state: the PHY stays as it is until
 * capi_xcvr_refclk_enable() and capi_xcvr_reset() are called.
 *
 * @param [in,out] handle If NULL, the function must allocate the required
 *                        memory. Otherwise, init() will use the preallocated
 *                        structure pointed to by the handle.
 * @param [in] config The transceiver configuration.
 *
 * @return 0 in case of success, negative error code otherwise.
 */
int capi_xcvr_init(struct capi_xcvr_handle **handle,
		   const struct capi_xcvr_config *config);

/**
 * @brief Deinitialize the transceiver.
 *
 * @param [in,out] handle The transceiver handle. If allocated by the init()
 *                        function, deinit() must free the memory.
 *
 * @return 0 in case of success, negative error code otherwise.
 */
int capi_xcvr_deinit(struct capi_xcvr_handle **handle);

/**
 * @brief Gate on the transceiver reference clock.
 *
 * Needed on transceivers that get no reference clock until software enables
 * it. Returns once the clock may be used.
 *
 * @param [in] handle The transceiver handle.
 *
 * @return 0 in case of success, -ENOTSUP if the hardware has no such step,
 *         negative error code otherwise.
 */
int capi_xcvr_refclk_enable(struct capi_xcvr_handle *handle);

/**
 * @brief Reset the transceiver: assert, then release, its reset.
 *
 * Returns after the release; it does not wait for the PHY to become ready
 * (see capi_xcvr_wait_ready()).
 *
 * @param [in] handle The transceiver handle.
 *
 * @return 0 in case of success, negative error code otherwise.
 */
int capi_xcvr_reset(struct capi_xcvr_handle *handle);

/**
 * @brief Wait until the transceiver reports ready.
 *
 * @param [in] handle The transceiver handle.
 * @param [in] timeout_ms Maximum time to wait, in milliseconds.
 *
 * @return 0 once ready, -ETIMEDOUT if it is not ready in time, negative error
 *         code otherwise.
 */
int capi_xcvr_wait_ready(struct capi_xcvr_handle *handle, uint32_t timeout_ms);

/**
 * @brief Read whether the transceiver reports ready.
 *
 * @param [in] handle The transceiver handle.
 * @param [out] ready True if the transceiver is ready.
 *
 * @return 0 in case of success, negative error code otherwise.
 */
int capi_xcvr_is_ready(struct capi_xcvr_handle *handle, bool *ready);

/**
 * @brief Change the lane rate.
 *
 * @param [in] handle The transceiver handle.
 * @param [in] lane_rate_khz The lane rate, in kHz.
 *
 * @return 0 in case of success, -ENOTSUP if the lane rate is fixed by the
 *         hardware design, negative error code otherwise.
 */
int capi_xcvr_set_lane_rate(struct capi_xcvr_handle *handle,
			    uint64_t lane_rate_khz);

/**
 * Container for the transceiver specific operations.
 */
struct capi_xcvr_ops {
	/** Initialize the transceiver. */
	int (*init)(struct capi_xcvr_handle **handle,
		    const struct capi_xcvr_config *config);
	/** Deinitialize the transceiver. */
	int (*deinit)(struct capi_xcvr_handle *handle);
	/** Gate on the reference clock. */
	int (*refclk_enable)(struct capi_xcvr_handle *handle);
	/** Assert, then release, the transceiver reset. */
	int (*reset)(struct capi_xcvr_handle *handle);
	/** Wait until the transceiver reports ready. */
	int (*wait_ready)(struct capi_xcvr_handle *handle, uint32_t timeout_ms);
	/** Read whether the transceiver reports ready. */
	int (*is_ready)(struct capi_xcvr_handle *handle, bool *ready);
	/** Change the lane rate (kHz). */
	int (*set_lane_rate)(struct capi_xcvr_handle *handle,
			     uint64_t lane_rate_khz);
};

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CAPI_XCVR_H_ */
