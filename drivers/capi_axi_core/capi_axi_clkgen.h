/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief CAPI clock backend for the ADI AXI CLKGEN core (axi_clkgen).
 *
 * Controls the MMCM inside an ADI AXI CLKGEN instance: releases/holds its
 * reset, reads the output rate back and programs a new rate. Uses only CAPI
 * services; registers are accessed through capi_io_*().
 *
 * The axi_clkgen core wraps a Xilinx MMCM and is packaged for Vivado only, so
 * this backend applies to Xilinx fabric. Where a core's clock comes from a
 * fixed PLL instead (e.g. the SPI Engine SCLK on Intel fabric), no clock
 * handle is needed.
 *
 * Configuration (struct capi_clk_config):
 *   - ops      : &capi_axi_clkgen_ops
 *   - priv     : struct capi_axi_clkgen_config * (core base, parent clock rate)
 *   - name     : kept in handle->name (axi_clkgen_init .name)
 *   - chan_num : unused
 *
 * Operations:
 *   - init / deinit : store / free the handle; no register access.
 *   - enable        : release the core and MMCM resets, wait for lock
 *                     (100 ms max).
 *   - disable       : hold the MMCM in reset; the register interface stays up.
 *   - get_rate      : parent * M / (D * DOUT), read from the MMCM over DRP.
 *   - round_rate    : best D/M/DOUT within the device VCO/PFD limits
 *                     (selected from FPGA_INFO / FPGA_VOLTAGE).
 *   - set_rate      : program those dividers plus the filter and lock values
 *                     over DRP, then wait for lock. Rate 0, parent 0 or no
 *                     divider set returns -EINVAL without touching the MMCM;
 *                     a DRP access that times out stops the sequence and
 *                     returns -ETIMEDOUT.
 */

#ifndef CAPI_AXI_CLKGEN_H_
#define CAPI_AXI_CLKGEN_H_

#include <stdint.h>
#include <capi_clk.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct capi_axi_clkgen_config
 * @brief CLKGEN configuration, passed via capi_clk_config.priv.
 */
struct capi_axi_clkgen_config {
	/** ADI AXI CLKGEN register-map base address. */
	uint32_t base;
	/** Reference (parent) clock feeding the MMCM, in Hz. */
	uint32_t parent_rate_hz;
};

/**
 * @brief CLKGEN operations table. Select via config->ops.
 */
extern const struct capi_clk_ops capi_axi_clkgen_ops;

#ifdef __cplusplus
}
#endif

#endif /* CAPI_AXI_CLKGEN_H_ */
