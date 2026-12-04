/*
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief AXI DAC common core register map and private handles for
 *        fpga_capi_dac_core. Offsets are byte addresses of hdl/library/common
 *        up_dac_common (COMMON_ID 0) and up_dac_channel (COMMON_ID 1,
 *        0x400 + ch * 0x40); names follow drivers/axi_core/axi_dac_core.
 */

#ifndef FPGA_CAPI_DAC_CORE_PRIV_H_
#define FPGA_CAPI_DAC_CORE_PRIV_H_

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

#include <stdint.h>
#include "fpga_capi_dac_core.h"
#include "fpga_capi_dmac.h"

/* CONFIG: features compiled out of the core. */
#define FPGA_DAC_REG_VERSION			0x0000U
/* VERSION major field. */
#define FPGA_DAC_VERSION_MAJOR(x)		(((x) >> 16) & 0xFFU)
/* up_dac_common CONFIG (word 0x03). */
#define FPGA_DAC_REG_CONFIG			0x000CU
/* IQCORRECTION_DISABLE * 1. */
#define FPGA_DAC_IQCORRECTION_DISABLE		(1U << 0)
/* up_dac_common CONFIG bit 5 (axi_ad9361_tx DELAYCNTRL_DISABLE). */
#define FPGA_DAC_DELAY_CONTROL_DISABLE		(1U << 5)
/* ad9361_iodelay_set (tx): pcore VERSION major > 8. */
#define FPGA_DAC_DELAY_MIN_MAJOR		9U
/* up_delay_cntrl BASE 0x02 (byte 0x800), 1 per lane. */
#define FPGA_DAC_REG_DELAY(l)			(0x0800U + (l) * 0x4U)
/* CONFIG bit 6: no DDS in the core (DAC_DDS_DISABLE). */
#define FPGA_DAC_DDS_DISABLE			(1U << 6)

/* up_dac_common RSTN (word 0x10). */
#define FPGA_DAC_REG_RSTN			0x0040U
#define FPGA_DAC_MMCM_RSTN			(1U << 1) /* up_mmcm_resetn */
/* up_resetn. */
#define FPGA_DAC_RSTN				(1U << 0)

/* up_dac_common CNTRL_1 (word 0x11). */
#define FPGA_DAC_REG_SYNC_CONTROL		0x0044U
/* up_dac_sync, self-clearing. */
#define FPGA_DAC_SYNC				(1U << 0)

/* up_dac_common CNTRL_2 (word 0x12). */
#define FPGA_DAC_REG_CNTRL_2			0x0048U
/* up_dac_sdr_ddr_n. */
#define FPGA_DAC_SDR_DDR_N			(1U << 16)
/* up_dac_symb_8_16b. */
#define FPGA_DAC_SYMB_8B			(1U << 14)

/* up_dac_common RATECNTRL (word 0x13). */
#define FPGA_DAC_REG_RATECNTRL			0x004CU
/* up_dac_common up_dac_datarate is 16 bits. */
#define FPGA_DAC_RATE(x)			((x) & 0xFFFFU)

/* up_dac_common CLK_FREQ (word 0x15). */
#define FPGA_DAC_REG_CLK_FREQ			0x0054U
/* up_dac_common CLK_RATIO (word 0x16). */
#define FPGA_DAC_REG_CLK_RATIO			0x0058U

/* up_dac_common STATUS (word 0x17), bit 0. */
#define FPGA_DAC_REG_STATUS			0x005CU

/* up_dac_common word 0x22. */
#define FPGA_DAC_REG_STATUS_UNF			0x0088U
/* up_status_unf, W1C. */
#define FPGA_DAC_STATUS_UNF			(1U << 0)

/* Bus cores only (axi_ad3552r): absent on TPL / axi_ad9xxx. */
#define FPGA_DAC_REG_CNTRL_DATA_RD		0x0080U
/* up_dac_custom_wr (word 0x21). */
#define FPGA_DAC_REG_CNTRL_DATA_WR		0x0084U
/* axi_ad35xxr data_write [23:8]. */
#define FPGA_DAC_DATA_WR_16(x)			(((x) << 8) & 0x00FFFF00U)
/* axi_ad35xxr data_write [23:16]. */
#define FPGA_DAC_DATA_WR_8(x)			(((x) << 16) & 0x00FF0000U)
/* up_dac_common word 0x22. */
#define FPGA_DAC_REG_UI_STATUS			0x0088U
/* up_status_if_busy. */
#define FPGA_DAC_BUSY				(1U << 4)
/* up_dac_custom_control (word 0x23). */
#define FPGA_DAC_REG_CUSTOM_CTRL		0x008CU
/* axi_ad35xxr address [31:24]. */
#define FPGA_DAC_ADDRESS(x)			(((uint32_t)(x) << 24) & 0xFF000000U)
/* axi_ad35xxr multi_io_mode [3:2]. */
#define FPGA_DAC_IO_MODE(x)			(((uint32_t)(x) << 2) & 0x0000000CU)
/* axi_ad35xxr stream. */
#define FPGA_DAC_STREAM				(1U << 1)
/* axi_ad35xxr transfer_data. */
#define FPGA_DAC_TRANSFER_DATA			(1U << 0)
/* address[7] = read (axi_ad35xxr_if data_r_wn). */
#define FPGA_DAC_RD_ADDR(x)			((1U << 7) | (x))
/* axi_dac_bus_write / _read poll steps and limits. */
#define FPGA_DAC_BUS_POLL_US			10U
/* transfer timeout, us. */
#define FPGA_DAC_BUS_XFER_TIMEOUT_US		100000U
/* BUSY wait timeout, us. */
#define FPGA_DAC_BUS_BUSY_TIMEOUT_US		100U
/* settle delay, us. */
#define FPGA_DAC_BUS_SETTLE_US			100U

/* DDS tone t = ch * 2 + k (k = 0, 1). */
#define FPGA_DAC_REG_DDS_SCALE(t)		(0x0400U + ((t) >> 1) * 0x40U + \
						 ((t) & 1U) * 0x8U)
/* up_dac_dds_scale [15:0]. */
#define FPGA_DAC_DDS_SCALE(x)			((x) & 0xFFFFU)
/* extract up_dac_dds_init [31:16]. */
#define FPGA_DAC_TO_DDS_INIT(x)			(((x) >> 16) & 0xFFFFU)
/* up_dac_channel DDS init/incr, word 0x1 (k = 0) / 0x3 (k = 1). */
#define FPGA_DAC_REG_DDS_INIT_INCR(t)		(0x0404U + ((t) >> 1) * 0x40U + \
						 ((t) & 1U) * 0x8U)
/* up_dac_dds_init [31:16]. */
#define FPGA_DAC_DDS_INIT(x)			(((x) & 0xFFFFU) << 16)
/* up_dac_dds_incr [15:0]. */
#define FPGA_DAC_DDS_INCR(x)			((x) & 0xFFFFU)

/* up_dac_channel word 0x4, pat_data_2/1. */
#define FPGA_DAC_REG_DATA_PATTERN(c)		(0x0410U + (c) * 0x40U)

/* up_dac_channel word 0x5. */
#define FPGA_DAC_REG_CHAN_CNTRL_6(c)		(0x0414U + (c) * 0x40U)
#define FPGA_DAC_IQCOR_ENB			(1U << 2) /* up_dac_iqcor_enb */

/* up_dac_channel word 0x6. */
#define FPGA_DAC_REG_CHAN_CNTRL_7(c)		(0x0418U + (c) * 0x40U)
/* up_dac_data_sel [3:0]. */
#define FPGA_DAC_DATA_SEL(x)			((x) & 0xFU)

/* up_dac_channel word 0x7. */
#define FPGA_DAC_REG_CHAN_CNTRL_8(c)		(0x041CU + (c) * 0x40U)
/* up_dac_iqcor_coeff_1 [31:16]. */
#define FPGA_DAC_IQCOR_COEFF_1(x)		(((x) & 0xFFFFU) << 16)
/* extract [31:16]. */
#define FPGA_DAC_TO_IQCOR_COEFF_1(x)		(((x) >> 16) & 0xFFFFU)
/* up_dac_iqcor_coeff_2 [15:0]. */
#define FPGA_DAC_IQCOR_COEFF_2(x)		((x) & 0xFFFFU)

/* Unity IQ correction coefficient (Q1.14). */
#define FPGA_DAC_IQCOR_UNITY			0x4000U

/*
 * ad_iqcor in the TPL DAC (Q_OR_I_N = ch % 2): the channel's own gain is
 * COEFF_1 on even and COEFF_2 on odd channels
 * (axi_dac_dds_set_calib_phase_scale).
 */
#define FPGA_DAC_IQCOR_PACK(ch, gain) \
	(((ch) & 1U) ? FPGA_DAC_IQCOR_COEFF_2(gain) : \
		       FPGA_DAC_IQCOR_COEFF_1(gain))
/* Gain of channel ch from a CHAN_CNTRL_8 value. */
#define FPGA_DAC_IQCOR_GAIN(ch, reg) \
	(((ch) & 1U) ? (((reg) >> 0) & 0xFFFFU) : \
		       FPGA_DAC_TO_IQCOR_COEFF_1(reg))

/* Reset-release settle time before STATUS is checked (axi_dac_init). */
#define FPGA_DAC_RESET_SETTLE_MS		100U
/* Channel handles per core (driver limit). */
#define FPGA_DAC_MAX_CHANNELS			16U
/* Longest a one-shot pass may take before a new transfer aborts it. */
#define FPGA_DAC_ONESHOT_WAIT_MS		100U
/* Time for a new cyclic replay to fill the link before UNF counts. */
#define FPGA_DAC_STREAM_PRIME_US		100U

/**
 * @brief Controller private data, in capi_dac_handle.extra.
 */
struct fpga_dac_core_priv {
	uint32_t base;
	uint32_t config;		/* CONFIG register */
	uint64_t clock_hz;		/* interface clock (axi_dac_init_finish) */
	uint8_t num_channels;
	enum fpga_dac_core_bus_type bus_type;
	struct capi_dma_chan *dma_chan;
	/* The DMAC keeps a pointer to the transfer: it lives here. */
	struct capi_dma_transfer xfer;
	struct fpga_dmac_xfer_config xfer_extra;
	uint32_t *buf;
	uint32_t buf_beats;
	/* Beats of buf in use (the last write_samples pass or frames helper). */
	uint32_t len_beats;
	/* Channel that started the running DMA (NULL when idle). */
	struct capi_dac_chan_handle *dma_owner;
	bool streaming;
	/* capi_dac stream: channels (bit n = channel n), count, callback owner */
	bool stream_on;
	uint32_t stream_mask;
	uint32_t stream_nb;
	uint8_t stream_res[FPGA_DAC_MAX_CHANNELS];	/* per stream index */
	struct capi_dac_chan_handle *stream_first;
	bool stream_pass;		/* a write_samples pass was started */
};

/**
 * @brief Channel private data, in capi_dac_chan_handle.extra.
 */
struct fpga_dac_core_chan_priv {
	struct fpga_dac_core_chan_config cfg;
	/* chan_init allocated the channel handle. */
	bool alloc;
};

/**
 * @brief Static handle initializer for apps that avoid malloc.
 */
#define CAPI_DAC_HANDLE_FPGA_INIT()				\
	(&(struct capi_dac_handle) {			\
		.init_allocated = false,			\
		.dac_ops = NULL,				\
		.extra = &(struct fpga_dac_core_priv){0}	\
	})

/**
 * @brief Static channel handle initializer for apps that avoid malloc.
 */
#define CAPI_DAC_CHAN_HANDLE_FPGA_INIT()			\
	(&(struct capi_dac_chan_handle) {			\
		.extra = &(struct fpga_dac_core_chan_priv){0}	\
	})

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* FPGA_CAPI_DAC_CORE_PRIV_H_ */
