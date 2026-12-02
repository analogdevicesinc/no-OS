/***************************************************************************//**
 *   @file   ad5766_core.h
 *   @brief  axi_ad5766 sequencer + SPI Engine offload + AXI DMAC streaming,
 *           on CAPI.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef AD5766_CORE_H_
#define AD5766_CORE_H_

#include <stddef.h>
#include <stdint.h>
#include "capi_spi.h"
#include "capi_dma.h"
#include "fpga_capi_dmac.h"

/**
 * @struct ad5766_core_init_param
 * @brief Streaming setup. The SPI device and DMA channel belong to the caller.
 */
struct ad5766_core_init_param {
	/** axi_ad5766 register base (sequencer + rate generator). */
	uintptr_t core_baseaddr;
	/** Sequencer clock (spi_clk of axi_ad5766), Hz. */
	uint32_t core_clk_hz;
	/** SPI device on the fpga_capi_spi_engine controller (offload 0). */
	struct capi_spi_device *spi;
	/** MEM_TO_DEV channel of the DAC DMAC, opened on fpga_capi_dmac_ops. */
	struct capi_dma_chan *dma;
	/**
	 * Interleaved 16-bit samples: DAC0, DAC1, ... DAC15, DAC0, ...
	 * Must stay valid while streaming; 64-byte aligned.
	 */
	const uint16_t *samples;
	/** Buffer length in bytes (multiple of 16 channels * 2 bytes). */
	size_t length;
	/** Frame rate (one DAC write per frame), Hz. */
	uint32_t rate_hz;
};

/**
 * @struct ad5766_core
 * @brief Streaming state.
 */
struct ad5766_core {
	uintptr_t core_baseaddr;
	struct capi_spi_device *spi;
	struct capi_dma_chan *dma;
	struct capi_dma_transfer xfer;
	struct fpga_dmac_xfer_config xfer_cfg;
	uint32_t rate_reg;
};

int ad5766_core_setup(struct ad5766_core *core,
		      const struct ad5766_core_init_param *param);
int ad5766_core_stop(struct ad5766_core *core);

#endif /* AD5766_CORE_H_ */
