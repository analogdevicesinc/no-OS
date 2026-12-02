/***************************************************************************//**
 *   @file   ad5766_core.c
 *   @brief  axi_ad5766 sequencer + SPI Engine offload + AXI DMAC streaming,
 *           on CAPI. Port of projects/ad5766-sdz/src/ad5766_core.c.
 *   @details In hdl/projects/ad5766_sdz the axi_ad5766 core sits on the
 *            SPI Engine offload 0 control port: it stores the offload command
 *            program, replays it on every rate pulse, and builds each 24-bit
 *            frame from its sequencer (command byte, DAC address) and the
 *            DMA sample (two data bytes). So the program is loaded through
 *            the SPI Engine backend and the samples are streamed by a cyclic
 *            MEM_TO_DEV DMA; only the sequencer and rate registers are
 *            written directly.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include <errno.h>
#include <string.h>
#include "ad5766_core.h"
#include "ad5766_capi.h"
#include "fpga_capi_spi_engine.h"
#include "capi_platform.h"
#include "xilinx_capi_platform.h"

/* axi_ad5766 registers (byte offsets; up_dac_common + up_ad5766_sequencer). */
#define AD5766_CORE_REG_VERSION		0x0000U
#define AD5766_CORE_REG_RSTN		0x0040U	/* word 0x10 */
#define AD5766_CORE_RSTN_RESETN		(1U << 0)
#define AD5766_CORE_RSTN_MMCM_RESETN	(1U << 1)
#define AD5766_CORE_REG_DATARATE	0x004CU	/* word 0x13 */
/* Sequencer slot n: word 0x440 + n. */
#define AD5766_CORE_REG_SEQ(n)		(0x1100U + 4U * ((n) & 0xFU))
/* Last slot: the sequence wraps after it. */
#define AD5766_CORE_SEQ_END		(1U << 16)

/*
 * SPI Engine offload 0 control (axi_spi_engine OFFLOAD0_CTRL). Same offset as
 * FPGA_SPI_ENGINE_REG_OFFLOAD_CTRL(0); the backend only exports raw register
 * access, so the offset is named here.
 */
#define AD5766_SPI_ENGINE_OFFLOAD0_CTRL		0x100U
#define AD5766_SPI_ENGINE_OFFLOAD_ENABLE	(1U << 0)

/* Bytes of one AD5766 frame, sent as 8-bit SPI Engine words. */
#define AD5766_FRAME_BYTES	3U

static inline void ad5766_core_write(const struct ad5766_core *core,
				     uint32_t reg, uint32_t val)
{
	CAPI_PLATFORM_IO_WRITE32(core->core_baseaddr + reg, val);
}

static inline uint32_t ad5766_core_read(const struct ad5766_core *core,
					uint32_t reg)
{
	return CAPI_PLATFORM_IO_READ32(core->core_baseaddr + reg);
}

/**
 * @brief Start streaming: sequencer, rate, offload program, cyclic DMA.
 * @note Order as legacy ad5766_core_setup(). The offload is enabled last; a
 *       synchronous SPI transfer after this disables it (backend behaviour),
 *       so configure the DAC before calling.
 * @param core - Streaming state (caller storage, must outlive the stream).
 * @param param - Setup parameters.
 * @return 0 on success, negative error code otherwise.
 */
int ad5766_core_setup(struct ad5766_core *core,
		      const struct ad5766_core_init_param *param)
{
	/*
	 * One frame per trigger: CS low, 3 x 8-bit TRANSFER (write only), CS
	 * high. The backend prefixes CLK_DIV, XFER_LEN and CONFIG and appends
	 * SYNC. CS delay 1 as the legacy program.
	 */
	uint16_t prog[3];
	/*
	 * The SDO bytes come from axi_ad5766, not from the SPI Engine SDO
	 * memory. The backend still refuses a write program whose SDO memory is
	 * shorter than its TRANSFER, so load placeholder words; the SPI Engine
	 * SDO memory is not connected to the sequencer path.
	 */
	const uint32_t sdo_placeholder[AD5766_FRAME_BYTES] = { 0 };
	struct fpga_spi_engine_offload_msg msg = {
		.cmds = prog,
		.n_cmds = sizeof(prog) / sizeof(prog[0]),
		.raw_cmds = true,
		.sdo = sdo_placeholder,
		.n_sdo = AD5766_FRAME_BYTES,
	};
	uint32_t ch;
	int ret;

	if (!core || !param || !param->spi || !param->dma || !param->samples ||
	    !param->length || !param->rate_hz || !param->core_clk_hz)
		return -EINVAL;
	if (param->length % (AD5766_CAPI_NUM_CH * sizeof(uint16_t)))
		return -EINVAL;

	memset(core, 0, sizeof(*core));
	core->core_baseaddr = param->core_baseaddr;
	core->spi = param->spi;
	core->dma = param->dma;

	core->rate_reg = param->core_clk_hz / param->rate_hz;
	if (core->rate_reg == 0U || core->rate_reg > 0xFFFFU)
		return -EINVAL;
	/* native_cs is the device's chip-select bitmask (CS 0 = 0x1). */
	if (!param->spi->native_cs || (param->spi->native_cs & ~0xFFU))
		return -EINVAL;

	prog[0] = FPGA_SPI_ENGINE_CMD_ASSERT(1U,
					     0xFFU ^ (param->spi->native_cs & 0xFFU));
	prog[1] = FPGA_SPI_ENGINE_CMD_WRITE(AD5766_FRAME_BYTES);
	prog[2] = FPGA_SPI_ENGINE_CMD_ASSERT(1U, 0xFFU);

	/* Sequencer: slot n writes and updates DAC n (command 0x2n). */
	for (ch = 0; ch < AD5766_CAPI_NUM_CH; ch++)
		ad5766_core_write(core, AD5766_CORE_REG_SEQ(ch),
				  AD5766_CAPI_CMD_WR_DAC_REG(ch) |
				  (ch == AD5766_CAPI_NUM_CH - 1U ?
				   AD5766_CORE_SEQ_END : 0U));

	ad5766_core_write(core, AD5766_CORE_REG_RSTN,
			  AD5766_CORE_RSTN_RESETN |
			  AD5766_CORE_RSTN_MMCM_RESETN);
	ad5766_core_write(core, AD5766_CORE_REG_DATARATE, core->rate_reg);
	if (ad5766_core_read(core, AD5766_CORE_REG_DATARATE) != core->rate_reg)
		return -EIO;

	/* Offload program into axi_ad5766 (offload 0), left disabled. */
	ret = fpga_spi_engine_offload_load(core->spi, &msg);
	if (ret)
		return ret;

	/* Cyclic MEM_TO_DEV stream of the interleaved samples. */
	core->xfer_cfg.cyclic = true;
	core->xfer.src = (capi_dma_glbl_addr_t)(uintptr_t)param->samples;
	core->xfer.dst = 0;
	core->xfer.length = param->length;
	core->xfer.xfer_type = CAPI_DMA_MEM_TO_DEV;
	core->xfer.src_inc = CAPI_DMA_HALFWORD_INCREMENT;
	core->xfer.dst_inc = CAPI_DMA_NO_INCREMENT;
	core->xfer.src_size = CAPI_DMA_XFER_SIZE_2_BYTES;
	core->xfer.dst_size = CAPI_DMA_XFER_SIZE_2_BYTES;
	core->xfer.extra = &core->xfer_cfg;

	ret = capi_dma_config_xfer(core->dma, &core->xfer);
	if (ret)
		return ret;

	/* The backend flushes the source range (fpga_dmac_cache_flush). */
	ret = capi_dma_xfer_start(core->dma);
	if (ret)
		return ret;

	ret = fpga_spi_engine_reg_write(core->spi->controller,
					AD5766_SPI_ENGINE_OFFLOAD0_CTRL,
					AD5766_SPI_ENGINE_OFFLOAD_ENABLE);
	if (ret)
		(void)capi_dma_xfer_abort(core->dma);

	return ret;
}

/**
 * @brief Stop streaming: offload off, DMA aborted, sequencer held in reset.
 * @param core - Streaming state.
 * @return 0 on success, negative error code otherwise.
 */
int ad5766_core_stop(struct ad5766_core *core)
{
	int ret;

	if (!core || !core->spi || !core->dma)
		return -EINVAL;

	ret = fpga_spi_engine_reg_write(core->spi->controller,
					AD5766_SPI_ENGINE_OFFLOAD0_CTRL, 0U);
	(void)capi_dma_xfer_abort(core->dma);
	ad5766_core_write(core, AD5766_CORE_REG_RSTN, 0U);

	return ret;
}
