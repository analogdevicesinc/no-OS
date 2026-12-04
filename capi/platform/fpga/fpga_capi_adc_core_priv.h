/*
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief AXI ADC common core register map and private handles for
 *        fpga_capi_adc_core. Offsets are byte addresses of hdl/library/common
 *        up_adc_common (COMMON_ID 0) and up_adc_channel (COMMON_ID 1,
 *        0x400 + ch * 0x40); names follow drivers/axi_core/axi_adc_core.
 */

#ifndef FPGA_CAPI_ADC_CORE_PRIV_H_
#define FPGA_CAPI_ADC_CORE_PRIV_H_

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

#include <stdint.h>
#include "fpga_capi_adc_core.h"

/* up_adc_common VERSION (word 0x00). */
#define FPGA_ADC_REG_VERSION			0x0000U
/* VERSION major field. */
#define FPGA_ADC_VERSION_MAJOR(x)		(((x) >> 16) & 0xFFU)

/* CONFIG (bits in fpga_capi_adc_core.h). */
#define FPGA_ADC_REG_CONFIG			0x000CU
/* axi_adc_delay_set: REG_DELAY needs pcore VERSION major >= 9. */
#define FPGA_ADC_DELAY_MIN_MAJOR		9U

/* up_adc_common RSTN (word 0x10). */
#define FPGA_ADC_REG_RSTN			0x0040U
#define FPGA_ADC_MMCM_RSTN			(1U << 1) /* up_mmcm_resetn */
/* up_resetn. */
#define FPGA_ADC_RSTN				(1U << 0)

/* up_adc_common CNTRL (word 0x11). */
#define FPGA_ADC_REG_CNTRL			0x0044U

/* up_adc_common CNTRL_3 (word 0x13). */
#define FPGA_ADC_REG_CNTRL_3			0x004CU
/* up_adc_crc_enable. */
#define FPGA_ADC_CRC_EN				(1U << 8)

/* up_adc_common CLK_FREQ (word 0x15), up_adc_clk_count. */
#define FPGA_ADC_REG_CLK_FREQ			0x0054U
/* up_adc_common CLK_RATIO (word 0x16). */
#define FPGA_ADC_REG_CLK_RATIO			0x0058U

/* up_adc_common STATUS (word 0x17). */
#define FPGA_ADC_REG_STATUS			0x005CU
/* up_status_s: interface ready. */
#define FPGA_ADC_STATUS				(1U << 0)

/* up_adc_common word 0x22. */
#define FPGA_ADC_REG_STATUS_OVF			0x0088U
/* up_status_ovf, W1C. */
#define FPGA_ADC_STATUS_OVF			(1U << 2)

/* up_adc_channel base, 0x40 per channel. */
#define FPGA_ADC_REG_CHAN_CNTRL(c)		(0x0400U + (c) * 0x40U)
#define FPGA_ADC_IQCOR_ENB			(1U << 9) /* up_adc_iqcor_enb */
/* up_adc_dcfilt_enb. */
#define FPGA_ADC_DCFILT_ENB			(1U << 8)
/* up_adc_dfmt_se. */
#define FPGA_ADC_FORMAT_SIGNEXT			(1U << 6)
/* up_adc_dfmt_type. */
#define FPGA_ADC_FORMAT_TYPE			(1U << 5)
/* up_adc_dfmt_enable. */
#define FPGA_ADC_FORMAT_ENABLE			(1U << 4)
/* up_adc_enable. */
#define FPGA_ADC_ENABLE				(1U << 0)

/* up_adc_channel word 0x1. */
#define FPGA_ADC_REG_CHAN_STATUS(c)		(0x0404U + (c) * 0x40U)
/* pn_err, pn_oos, or bits [2:0]. */
#define FPGA_ADC_CHAN_STATUS_MASK		0x7U

/* up_adc_channel word 0x4. */
#define FPGA_ADC_REG_CHAN_CNTRL_1(c)		(0x0410U + (c) * 0x40U)
/* up_adc_dcfilt_offset [31:16]. */
#define FPGA_ADC_DCFILT_OFFSET(x)		(((x) & 0xFFFFU) << 16)
/* extract [31:16]. */
#define FPGA_ADC_TO_DCFILT_OFFSET(x)		(((x) >> 16) & 0xFFFFU)
/* up_adc_dcfilt_coeff [15:0]. */
#define FPGA_ADC_DCFILT_COEFF(x)		((x) & 0xFFFFU)

/* up_adc_channel word 0x5. */
#define FPGA_ADC_REG_CHAN_CNTRL_2(c)		(0x0414U + (c) * 0x40U)
/* up_adc_iqcor_coeff_1 [31:16]. */
#define FPGA_ADC_IQCOR_COEFF_1(x)		(((x) & 0xFFFFU) << 16)
/* extract [31:16]. */
#define FPGA_ADC_TO_IQCOR_COEFF_1(x)		(((x) >> 16) & 0xFFFFU)
/* up_adc_iqcor_coeff_2 [15:0]. */
#define FPGA_ADC_IQCOR_COEFF_2(x)		((x) & 0xFFFFU)
/* extract [15:0]. */
#define FPGA_ADC_TO_IQCOR_COEFF_2(x)		((x) & 0xFFFFU)

/* up_adc_channel word 0x6. */
#define FPGA_ADC_REG_CHAN_CNTRL_3(c)		(0x0418U + (c) * 0x40U)
/* up_adc_pnseq_sel [19:16]. */
#define FPGA_ADC_PN_SEL(x)			(((x) & 0xFU) << 16)
/* up_adc_data_sel [3:0]. */
#define FPGA_ADC_DATA_SEL(x)			((x) & 0xFU)

/* up_delay_cntrl BASE 0x02 (byte 0x800), 1 per lane. */
#define FPGA_ADC_REG_DELAY(l)			(0x0800U + (l) * 0x4U)

/* Unity IQ correction coefficient (Q1.14). */
#define FPGA_ADC_IQCOR_UNITY			0x4000U

/*
 * ad_iqcor: an even (I) channel scales its own sample by COEFF_1 and its
 * partner's by COEFF_2; an odd (Q) channel the other way round. So the
 * channel's gain is COEFF_1 on even and COEFF_2 on odd channels, the phase
 * (partner share) the other one (axi_adc_set_calib_phase_scale).
 */
#define FPGA_ADC_IQCOR_PACK(ch, gain, phase) \
	(((ch) & 1U) ? (FPGA_ADC_IQCOR_COEFF_1(phase) | \
			FPGA_ADC_IQCOR_COEFF_2(gain)) : \
		       (FPGA_ADC_IQCOR_COEFF_1(gain) | \
			FPGA_ADC_IQCOR_COEFF_2(phase)))
/* Gain of channel ch from a CHAN_CNTRL_2 value. */
#define FPGA_ADC_IQCOR_GAIN(ch, reg) \
	(((ch) & 1U) ? FPGA_ADC_TO_IQCOR_COEFF_2(reg) : \
		       FPGA_ADC_TO_IQCOR_COEFF_1(reg))
/* Phase of channel ch from a CHAN_CNTRL_2 value. */
#define FPGA_ADC_IQCOR_PHASE(ch, reg) \
	(((ch) & 1U) ? FPGA_ADC_TO_IQCOR_COEFF_1(reg) : \
		       FPGA_ADC_TO_IQCOR_COEFF_2(reg))

/* Reset-release settle time before STATUS is checked (axi_adc_init). */
#define FPGA_ADC_RESET_SETTLE_MS		100U
/** Bound on a blocking DMA capture (1 us polls). */
#define FPGA_ADC_DMA_TIMEOUT_US		1000000U
/* Channel handles per core (driver limit). */
#define FPGA_ADC_MAX_CHANNELS			16U

/**
 * @brief Controller private data, in capi_adc_handle.extra.
 */
struct fpga_adc_core_priv {
	uint32_t base;
	uint32_t slave_base;		/* 0: no slave core */
	uint8_t num_slave_channels;	/* channels on the main core if slave */
	uint8_t sample_bytes;		/* 2 or 4 */
	bool packed;
	uint32_t config;		/* CONFIG register */
	uint8_t num_channels;
	uint64_t clock_hz;		/* interface clock (axi_adc_init_finish) */
	struct capi_dma_chan *dma_chan;
	/* The DMAC keeps a pointer to the transfer: it lives here. */
	struct capi_dma_transfer xfer;
	uint32_t *read_buf;
	/* Channel whose capture owns the DMA (NULL when idle). */
	struct capi_adc_chan_handle *busy_chan;
	/* Async single read in progress: where the sample goes. */
	void *async_data;
	bool async_read;
	/* fpga_adc_core_capture in progress / done (no channel owns it). */
	bool cap_busy;
	volatile bool cap_done;
	/* Channels initialized (re-enabled when a stream stops). */
	uint32_t chan_mask;
	/* Stream: on, its channels, their count and resolutions in order. */
	bool stream_on;
	uint32_t stream_mask;
	uint32_t stream_nb;
	uint8_t stream_res[FPGA_ADC_MAX_CHANNELS];
};

/**
 * @brief Channel private data, in capi_adc_chan_handle.extra.
 */
struct fpga_adc_core_chan_priv {
	struct fpga_adc_core_chan_config cfg;
	/* Contract phase (IQ coefficient 2) cached with the gain. */
	uint16_t phase;
	/* chan_init allocated the channel handle. */
	bool alloc;
};

/**
 * @brief Static handle initializer for apps that avoid malloc.
 */
#define CAPI_ADC_HANDLE_FPGA_INIT()				\
	(&(struct capi_adc_handle) {			\
		.init_allocated = false,			\
		.adc_ops = NULL,				\
		.extra = &(struct fpga_adc_core_priv){0}	\
	})

/**
 * @brief Static channel handle initializer for apps that avoid malloc.
 */
#define CAPI_ADC_CHAN_HANDLE_FPGA_INIT()			\
	(&(struct capi_adc_chan_handle) {			\
		.extra = &(struct fpga_adc_core_chan_priv){0}	\
	})

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* FPGA_CAPI_ADC_CORE_PRIV_H_ */
