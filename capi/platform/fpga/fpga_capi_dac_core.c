/*
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief CAPI DAC backend for the ADI AXI DAC common core.
 *
 * Follows drivers/axi_core/axi_dac_core:
 *   - init      : RSTN 0 -> MMCM_RSTN | RSTN, RATECNTRL, 100 ms, STATUS must
 *                 be non-zero, clock from CLK_FREQ * CLK_RATIO, SYNC
 *                 (axi_dac_init / _init_finish)
 *   - chan_init : DDS tones, pattern and data source per channel, then SYNC
 *                 (axi_dac_data_setup)
 *   - DDS math  : incr = f * 0xFFFF / clock, init = phase * 0x10000 / 360000,
 *                 scale = micro * 0x4000 / 1e6 with bit 15 as sign
 *                 (axi_dac_dds_set_frequency / _phase / _scale)
 *   - DMA data  : buffer + data source DMA + cyclic DMAC replay
 *                 (axi_dac_load_custom_data and the projects' CYCLIC transfer)
 */

#include "fpga_capi_dac_core_priv.h"
#include "capi_alloc.h"
#include "capi_time.h"
#include <errno.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include "capi_platform.h"

/* --- register access ------------------------------------------------------ */

/**
 * @brief Write a 32-bit core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @param val - Value to write.
 */
static inline void fpga_dac_core_wr(uint32_t base, uint32_t reg, uint32_t val)
{
	CAPI_PLATFORM_IO_WRITE32(base + reg, val);
}

/**
 * @brief Read a 32-bit core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @return Register value.
 */
static inline uint32_t fpga_dac_core_rd(uint32_t base, uint32_t reg)
{
	return CAPI_PLATFORM_IO_READ32(base + reg);
}

/**
 * @brief Read-modify-write a core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @param mask - Bits to replace.
 * @param val - New value of the masked bits.
 */
static void fpga_dac_core_update(uint32_t base, uint32_t reg, uint32_t mask,
				 uint32_t val)
{
	fpga_dac_core_wr(base, reg, (fpga_dac_core_rd(base,
				     reg) & ~mask) | (val & mask));
}

/* --- helpers -------------------------------------------------------------- */

/**
 * @brief Resolve and check the private data of a channel handle.
 * @param handle - DAC channel handle.
 * @param priv - Controller private data.
 * @param cp - Channel private data.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_dac_core_chan_ctx(const struct capi_dac_chan_handle *handle,
				  struct fpga_dac_core_priv **priv,
				  struct fpga_dac_core_chan_priv **cp)
{
	if (!handle || !handle->dac_handle || !handle->dac_handle->extra ||
	    !handle->extra)
		return -EINVAL;

	*priv = handle->dac_handle->extra;
	*cp = handle->extra;

	if (handle->chan_id >= (*priv)->num_channels)
		return -EINVAL;

	return 0;
}

/**
 * @brief Write the DDS increment of tone t (axi_dac_dds_set_frequency).
 * @param priv - Controller private data.
 * @param t - Tone index, channel * 2 + k.
 * @param freq_hz - Frequency in Hz; INCR 0 while the clock is unknown.
 */
static void fpga_dac_core_dds_freq(struct fpga_dac_core_priv *priv, uint32_t t,
				   uint32_t freq_hz)
{
	uint64_t incr;

	incr = priv->clock_hz ? (uint64_t)freq_hz * 0xFFFFULL /
	       priv->clock_hz : 0U;

	/* The driver sets bit 0 of the increment with every frequency write. */
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL, 0U);
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_DDS_INIT_INCR(t),
			     FPGA_DAC_DDS_INCR(~0U),
			     FPGA_DAC_DDS_INCR((uint32_t)incr) | 1U);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);
}

/**
 * @brief Write the DDS initial phase of tone t (axi_dac_dds_set_phase).
 * @param priv - Controller private data.
 * @param t - Tone index, channel * 2 + k.
 * @param phase_mdeg - Phase in millidegrees.
 */
static void fpga_dac_core_dds_phase(struct fpga_dac_core_priv *priv, uint32_t t,
				    uint32_t phase_mdeg)
{
	uint64_t init;

	init = ((uint64_t)phase_mdeg * 0x10000ULL + 360000U / 2U) / 360000U;

	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL, 0U);
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_DDS_INIT_INCR(t),
			     FPGA_DAC_DDS_INIT(~0U),
			     FPGA_DAC_DDS_INIT((uint32_t)init));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);
}

/**
 * @brief Write the DDS scale of tone t (axi_dac_dds_set_scale).
 * @param priv - Controller private data.
 * @param t - Tone index, channel * 2 + k.
 * @param scale_micro - Scale in micro-units, negative inverts.
 */
static void fpga_dac_core_dds_scale(struct fpga_dac_core_priv *priv, uint32_t t,
				    int32_t scale_micro)
{
	uint32_t scale;

	scale = (scale_micro < 0) ? (uint32_t)(-scale_micro) :
		(uint32_t)scale_micro;
	if (scale >= 1999000U)
		scale = 1999000U;
	scale = (uint32_t)(((uint64_t)scale * 0x4000U) / 1000000U);
	if (scale_micro < 0)
		scale |= 0x8000U;

	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL, 0U);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_DDS_SCALE(t),
			 FPGA_DAC_DDS_SCALE(scale));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);
}

/**
 * @brief Read a DDS register with SYNC held low, then SYNC (the driver's
 *        axi_dac_dds_get_* sequence).
 * @param priv - Controller private data.
 * @param reg - Register offset.
 * @return Register value.
 */
static uint32_t fpga_dac_core_dds_rd(struct fpga_dac_core_priv *priv,
				     uint32_t reg)
{
	uint32_t val;

	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL, 0U);
	val = fpga_dac_core_rd(priv->base, reg);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return val;
}

/**
 * @brief Program one DDS tone, field by field as axi_dac_data_setup.
 * @param priv - Controller private data.
 * @param t - Tone index, channel * 2 + k.
 * @param tone - Tone settings.
 */
static void fpga_dac_core_tone_set(struct fpga_dac_core_priv *priv, uint32_t t,
				   const struct fpga_dac_core_tone *tone)
{
	fpga_dac_core_dds_freq(priv, t, tone->freq_hz);
	fpga_dac_core_dds_phase(priv, t, tone->phase_mdeg);
	fpga_dac_core_dds_scale(priv, t, tone->scale_micro);
}

/**
 * @brief Default tones on every channel (axi_dac_data_setup, no channel
 *        table): 3 MHz, scale 0.05, phase 90 degrees on even channels.
 * @note The driver selects DDS through DATA_SELECT(ch * 2 + k), a stride
 *       that skips channels; here each channel is selected once.
 * @param priv - Controller private data.
 */
static void fpga_dac_core_defaults(struct fpga_dac_core_priv *priv)
{
	struct fpga_dac_core_tone tone = {
		.freq_hz = 3000000U,
		.scale_micro = 50000,
	};
	uint32_t ch;

	for (ch = 0U; ch < priv->num_channels; ch++) {
		tone.phase_mdeg = (ch % 2U) ? 0U : 90000U;
		fpga_dac_core_tone_set(priv, ch * 2U, &tone);
		fpga_dac_core_tone_set(priv, ch * 2U + 1U, &tone);
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_7(ch),
				 FPGA_DAC_DATA_SEL(FPGA_DAC_DATA_SEL_DDS));
	}
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);
}

/**
 * @brief Select a channel's data source and latch it (SYNC).
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param sel - Data source.
 */
static void fpga_dac_core_datasel(struct fpga_dac_core_priv *priv, uint32_t ch,
				  enum fpga_dac_core_data_sel sel)
{
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_7(ch),
			 FPGA_DAC_DATA_SEL(sel));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);
}

/**
 * @brief Apply a channel config (axi_dac_data_setup for one channel).
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param cfg - Channel config.
 * @return 0 on success, -EINVAL for an unknown source, -ENOTSUP for DDS or
 *         pattern when the data path is compiled out.
 */
static int fpga_dac_core_chan_apply(struct fpga_dac_core_priv *priv,
				    uint32_t ch,
				    const struct fpga_dac_core_chan_config *cfg)
{
	if (cfg->source > FPGA_DAC_DATA_SEL_PNXX)
		return -EINVAL;
	if ((priv->config & FPGA_DAC_DDS_DISABLE) &&
	    cfg->source == FPGA_DAC_DATA_SEL_DDS)
		return -ENOTSUP;

	if (cfg->source == FPGA_DAC_DATA_SEL_DDS) {
		fpga_dac_core_tone_set(priv, ch * 2U, &cfg->tone[0]);
		fpga_dac_core_tone_set(priv, ch * 2U + 1U,
				       cfg->dual_tone ? &cfg->tone[1] : &cfg->tone[0]);
	}
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_DATA_PATTERN(ch),
			 ((uint32_t)cfg->pat_data_2 << 16) | cfg->pat_data_1);
	fpga_dac_core_datasel(priv, ch, cfg->source);

	return 0;
}

/**
 * @brief Program the DMA-path IQ correction gain; IQCOR_ENB stays off at
 *        unity so the data path is untouched.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param gain - Own-sample coefficient (Q1.14, 0x4000 = 1.0).
 * @return 0 on success, -ENOTSUP when IQ correction is compiled out.
 */
static int fpga_dac_core_iqcor_set(struct fpga_dac_core_priv *priv, uint32_t ch,
				   uint16_t gain)
{
	bool enb = (gain != FPGA_DAC_IQCOR_UNITY);

	if (enb && (priv->config & (FPGA_DAC_IQCORRECTION_DISABLE |
				    FPGA_DAC_DDS_DISABLE)))
		return -ENOTSUP;

	/* axi_dac_set_calib_phase_scale: the partner coefficient is kept. */
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CHAN_CNTRL_8(ch),
			     FPGA_DAC_IQCOR_PACK(ch, 0xFFFFU),
			     FPGA_DAC_IQCOR_PACK(ch, gain));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_6(ch),
			 enb ? FPGA_DAC_IQCOR_ENB : 0U);

	return 0;
}

/**
 * @brief DMA completion: one pass of the buffer went out.
 * @param event - DMA event (unused).
 * @param ctx - DAC controller handle.
 */
static void fpga_dac_core_dma_done(uint32_t event, void *ctx)
{
	struct capi_dac_handle *h = ctx;
	struct fpga_dac_core_priv *priv = h->extra;
	struct capi_dac_chan_handle *ch = priv->dma_owner;
	bool unf;

	(void)event;

	if (!ch)
		return;
	if (!priv->streaming)
		priv->dma_owner = NULL;

	unf = (fpga_dac_core_rd(priv->base, FPGA_DAC_REG_STATUS_UNF) &
	       FPGA_DAC_STATUS_UNF) != 0U;
	if (unf)
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_STATUS_UNF,
				 FPGA_DAC_STATUS_UNF);

	if (!ch->callback)
		return;

	ch->callback(CAPI_DAC_BUFFER_DONE_EVT, ch->callback_arg, 0);
	if (unf)
		ch->callback(CAPI_DAC_UNDERRUN_EVT, ch->callback_arg, 0);
}

/**
 * @brief Send len_beats beats of the buffer, once or cyclic.
 * @param priv - Controller private data.
 * @param h - DAC controller handle.
 * @param ch - Channel the transfer is for (NULL: whole-frame helpers, no
 *             callback).
 * @param cyclic - Hardware cyclic replay.
 * @return 0 on success, negative errno on failure.
 */
static int fpga_dac_core_dma_start(struct fpga_dac_core_priv *priv,
				   struct capi_dac_handle *h,
				   struct capi_dac_chan_handle *ch, bool cyclic)
{
	struct capi_dma_transfer *xfer = &priv->xfer;
	uint32_t beat_bytes = ((priv->num_channels + 1U) / 2U) * 4U;
	capi_dac_callback_t cb = ch ? ch->callback : NULL;
	int ret;

	if (!priv->len_beats)
		return -EINVAL;

	memset(xfer, 0, sizeof(*xfer));
	priv->xfer_extra.cyclic = cyclic;
	xfer->src = (capi_dma_glbl_addr_t)priv->buf;
	xfer->length = priv->len_beats * beat_bytes;
	xfer->xfer_type = CAPI_DMA_MEM_TO_DEV;
	xfer->src_inc = CAPI_DMA_WORD_INCREMENT;
	xfer->dst_inc = CAPI_DMA_NO_INCREMENT;
	xfer->src_size = CAPI_DMA_XFER_SIZE_4_BYTES;
	xfer->dst_size = CAPI_DMA_XFER_SIZE_4_BYTES;
	xfer->extra = &priv->xfer_extra;

	ret = capi_dma_config_xfer(priv->dma_chan, xfer);
	if (ret)
		return ret;

	/*
	 * An underflow since the last buffer (the link ran dry while no DMA was
	 * feeding it) is reported now, then cleared for this transfer.
	 */
	if (fpga_dac_core_rd(priv->base, FPGA_DAC_REG_STATUS_UNF) &
	    FPGA_DAC_STATUS_UNF) {
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_STATUS_UNF,
				 FPGA_DAC_STATUS_UNF);
		if (cb)
			cb(CAPI_DAC_UNDERRUN_EVT, ch->callback_arg, 0);
	}

	ret = capi_dma_register_complete_callback(priv->dma_chan,
			cb ? fpga_dac_core_dma_done : NULL, h);
	if (ret)
		return ret;

	priv->dma_owner = ch;
	priv->streaming = cyclic;
	ret = capi_dma_xfer_start(priv->dma_chan);
	if (ret || (!cyclic && !cb)) {
		priv->dma_owner = NULL;
		priv->streaming = false;
		return ret;
	}

	/*
	 * The link reads before the first beats land: that start-up underflow
	 * is not a stream underrun, drop it once the replay is running.
	 */
	if (cyclic) {
		capi_wait_us(FPGA_DAC_STREAM_PRIME_US);
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_STATUS_UNF,
				 FPGA_DAC_STATUS_UNF);
	}

	return 0;
}

/**
 * @brief Make the DMA free for a new transfer: a cyclic replay is aborted, a
 *        one-shot pass is allowed to finish (bounded, then aborted).
 * @param priv - Controller private data.
 * @return 0 on success, or the DMA error.
 */
static int fpga_dac_core_dma_stop(struct fpga_dac_core_priv *priv)
{
	uint32_t waited;

	/* DDS / pattern-only core: nothing to stop. */
	if (!priv->dma_chan)
		return 0;

	if (!priv->streaming) {
		for (waited = 0U; waited < FPGA_DAC_ONESHOT_WAIT_MS &&
		     !capi_dma_chan_is_completed(priv->dma_chan); waited++)
			capi_wait_ms(1U);
		if (capi_dma_chan_is_completed(priv->dma_chan)) {
			priv->dma_owner = NULL;
			return 0;
		}
	}

	/*
	 * The DMAC raises no interrupt per cyclic pass, so an underflow while
	 * streaming is reported when the stream stops.
	 */
	if (priv->streaming && priv->dma_owner && priv->dma_owner->callback &&
	    (fpga_dac_core_rd(priv->base, FPGA_DAC_REG_STATUS_UNF) &
	     FPGA_DAC_STATUS_UNF)) {
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_STATUS_UNF,
				 FPGA_DAC_STATUS_UNF);
		priv->dma_owner->callback(CAPI_DAC_UNDERRUN_EVT,
					  priv->dma_owner->callback_arg, 0);
	}

	priv->dma_owner = NULL;
	priv->streaming = false;

	return capi_dma_xfer_abort(priv->dma_chan);
}

/**
 * @brief Measure the interface clock into priv->clock_hz
 *        (CLK_FREQ kHz 16.16 times CLK_RATIO).
 * @param priv - Controller private data.
 */
static void fpga_dac_core_measure(struct fpga_dac_core_priv *priv)
{
	uint32_t freq = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_CLK_FREQ);
	uint32_t ratio = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_CLK_RATIO);

	priv->clock_hz = ((uint64_t)freq * ratio * 390625U) >> 8;
}

/**
 * @brief STATUS check, interface clock, SYNC (axi_dac_init_finish).
 * @param priv - Controller private data.
 * @return 0 on success, -EIO if STATUS reads 0 on a non-bus core.
 */
static int fpga_dac_core_finish(struct fpga_dac_core_priv *priv)
{
	/* axi_ad3552r does not set STATUS: the driver skips it for bus cores. */
	if (!fpga_dac_core_rd(priv->base, FPGA_DAC_REG_STATUS) &&
	    priv->bus_type == FPGA_DAC_BUS_NONE)
		return -EIO;

	fpga_dac_core_measure(priv);

	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return 0;
}

/* --- ops ------------------------------------------------------------------ */

/**
 * @brief Initialize the DAC core.
 * @note AXI DAC: axi_dac_init sequence (reset, RATECNTRL, 100 ms, STATUS
 *       check, clock from CLK_FREQ * CLK_RATIO, SYNC, default tones of
 *       axi_dac_data_setup); reads CONFIG. With
 *       defer_finish only axi_dac_init_begin (no register writes); the
 *       caller finishes with fpga_dac_core_init_finish.
 * @param handle - Pointer to the CAPI handle; allocated if *handle is NULL.
 * @param config - CAPI config; identifier = base, extra = fpga_dac_core_config.
 * @return 0 on success, or:
 *         -EINVAL   bad arguments
 *         -ENOMEM   allocation failed
 *         -EIO      STATUS reads 0 after reset release (no interface clock)
 */
/* Allocates the handle, or takes the caller's: user memory carries the
 * private storage in h->extra (CAPI_DAC_HANDLE_FPGA_INIT). */
static int fpga_dac_core_handle_get(struct capi_dac_handle **handle,
				    struct capi_dac_handle **h,
				    struct fpga_dac_core_priv **priv)
{
	if (*handle) {
		*h = *handle;
		if (!(*h)->extra)
			return -EINVAL;
		*priv = (*h)->extra;
		memset(*priv, 0, sizeof(**priv));
		return 0;
	}

	*h = capi_calloc(1, sizeof(**h));
	if (!*h)
		return -ENOMEM;
	*priv = capi_calloc(1, sizeof(**priv));
	if (!*priv) {
		capi_free(*h);
		return -ENOMEM;
	}

	return 0;
}

/* axi_dac_init: reset pulse, rate, settle, then the finish checks. */
static int fpga_dac_core_start(struct fpga_dac_core_priv *priv, uint16_t rate)
{
	int ret;

	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RSTN, 0U);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RSTN,
			 FPGA_DAC_MMCM_RSTN | FPGA_DAC_RSTN);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RATECNTRL,
			 FPGA_DAC_RATE(rate));

	capi_wait_ms(FPGA_DAC_RESET_SETTLE_MS);

	ret = fpga_dac_core_finish(priv);
	if (ret)
		return ret;
	fpga_dac_core_defaults(priv);

	return 0;
}

static int fpga_capi_dac_core_init(struct capi_dac_handle **handle,
				   const struct capi_dac_config *config)
{
	const struct fpga_dac_core_config *extra;
	struct capi_dac_handle *h;
	struct fpga_dac_core_priv *priv;
	bool alloc;
	int ret;

	if (!handle || !config || !config->identifier || !config->extra)
		return -EINVAL;

	extra = config->extra;
	/* The DMA is optional (DDS / pattern only); with it, a buffer. */
	if ((extra->dma_chan && (!extra->buf || !extra->buf_beats)) ||
	    !extra->num_channels || extra->num_channels > FPGA_DAC_MAX_CHANNELS)
		return -EINVAL;

	alloc = (*handle == NULL);
	ret = fpga_dac_core_handle_get(handle, &h, &priv);
	if (ret)
		return ret;

	priv->base = config->identifier;
	priv->num_channels = extra->num_channels;
	priv->bus_type = extra->bus_type;
	priv->dma_chan = extra->dma_chan;
	priv->buf = extra->dma_chan ? extra->buf : NULL;
	priv->buf_beats = extra->dma_chan ? extra->buf_beats : 0U;
	priv->config = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_CONFIG);

	if (!extra->defer_finish) {
		ret = fpga_dac_core_start(priv, extra->rate);
		if (ret) {
			if (alloc) {
				capi_free(priv);
				capi_free(h);
			}
			return ret;
		}
	}

	h->init_allocated = alloc;
	h->dac_ops = config->dac_ops ? config->dac_ops : &fpga_capi_dac_core_ops;
	h->extra = priv;
	*handle = h;

	return 0;
}

/**
 * @brief Deinitialize the DAC: stop the DMA; the core is left running
 *        (axi_dac_remove frees memory only).
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_dac_core_deinit(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;

	priv = handle->extra;
	(void)fpga_dac_core_dma_stop(priv);
	if (priv->dma_chan && priv->dma_chan->xfer == &priv->xfer)
		priv->dma_chan->xfer = NULL;

	/* User-supplied handles keep their private storage. */
	if (handle->init_allocated) {
		handle->extra = NULL;
		capi_free(priv);
		capi_free(handle);
	}

	return 0;
}

/**
 * @brief Release the core from reset.
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle, -EIO if STATUS stays 0.
 */
static int fpga_capi_dac_core_power_on(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;

	priv = handle->extra;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RSTN,
			 FPGA_DAC_MMCM_RSTN | FPGA_DAC_RSTN);
	capi_wait_ms(FPGA_DAC_RESET_SETTLE_MS);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return fpga_dac_core_rd(priv->base, FPGA_DAC_REG_STATUS) ? 0 : -EIO;
}

/**
 * @brief Hold the core in reset (the link carries no samples).
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_dac_core_power_off(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;

	priv = handle->extra;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RSTN, 0U);

	return 0;
}

/* --- public fpga_dac_core_* helpers ------------------------------------------- */

/**
 * @brief Resolve and check the private data of a controller handle.
 * @param handle - DAC handle.
 * @return Private data, or NULL on a bad handle.
 */
static struct fpga_dac_core_priv *fpga_dac_core_priv_of(
	struct capi_dac_handle *handle)
{
	return (handle && handle->extra) ? handle->extra : NULL;
}

int fpga_dac_core_init_finish(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv)
		return -EINVAL;

	return fpga_dac_core_finish(priv);
}

int fpga_dac_core_get_clock_hz(struct capi_dac_handle *handle, uint64_t *hz)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !hz)
		return -EINVAL;

	*hz = priv->clock_hz;

	return 0;
}

int fpga_dac_core_set_clock_hz(struct capi_dac_handle *handle, uint64_t hz)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !hz)
		return -EINVAL;

	priv->clock_hz = hz;

	return 0;
}

int fpga_dac_core_measure_clock_hz(struct capi_dac_handle *handle,
				   uint64_t *hz)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !hz)
		return -EINVAL;
	fpga_dac_core_measure(priv);
	*hz = priv->clock_hz;

	return 0;
}

int fpga_dac_core_reg_read(struct capi_dac_handle *handle, uint32_t reg,
			   uint32_t *val)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !val)
		return -EINVAL;
	*val = fpga_dac_core_rd(priv->base, reg);

	return 0;
}

int fpga_dac_core_reg_write(struct capi_dac_handle *handle, uint32_t reg,
			    uint32_t val)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv)
		return -EINVAL;
	fpga_dac_core_wr(priv->base, reg, val);

	return 0;
}

int fpga_dac_core_reset(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv)
		return -EINVAL;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RSTN, FPGA_DAC_MMCM_RSTN);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RSTN,
			 FPGA_DAC_MMCM_RSTN | FPGA_DAC_RSTN);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return 0;
}

int fpga_dac_core_set_cntrl_2(struct capi_dac_handle *handle, uint32_t mask,
			      uint32_t val)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	uint32_t reg;

	if (!priv || (mask & ~FPGA_DAC_CNTRL_2_MASK))
		return -EINVAL;
	reg = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_CNTRL_2);
	reg = (reg & ~mask) | (val & mask);
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CNTRL_2, reg);

	return 0;
}

int fpga_dac_core_get_cntrl_2(struct capi_dac_handle *handle, uint32_t *val)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !val)
		return -EINVAL;
	*val = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_CNTRL_2);

	return 0;
}

int fpga_dac_core_set_rate(struct capi_dac_handle *handle, uint16_t rate)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv)
		return -EINVAL;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_RATECNTRL,
			 FPGA_DAC_RATE(rate));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return 0;
}

int fpga_dac_core_get_rate(struct capi_dac_handle *handle, uint16_t *rate)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !rate)
		return -EINVAL;
	*rate = (uint16_t)FPGA_DAC_RATE(fpga_dac_core_rd(priv->base,
					FPGA_DAC_REG_RATECNTRL));

	return 0;
}

int fpga_dac_core_get_status(struct capi_dac_handle *handle, uint32_t *status)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv || !status)
		return -EINVAL;
	*status = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_STATUS);

	return 0;
}

/**
 * @brief Check that the core has the TX IODELAY window.
 * @param priv - Controller private data.
 * @return 0 if present, -ENOTSUP otherwise.
 */
static int fpga_dac_core_delay_supported(const struct fpga_dac_core_priv *priv)
{
	if (priv->config & FPGA_DAC_DELAY_CONTROL_DISABLE)
		return -ENOTSUP;
	if (FPGA_DAC_VERSION_MAJOR(fpga_dac_core_rd(priv->base,
				   FPGA_DAC_REG_VERSION)) <
	    FPGA_DAC_DELAY_MIN_MAJOR)
		return -ENOTSUP;

	return 0;
}

int fpga_dac_core_idelay_set(struct capi_dac_handle *handle, uint32_t lane,
			     uint32_t val)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	int ret;

	if (!priv)
		return -EINVAL;
	ret = fpga_dac_core_delay_supported(priv);
	if (ret)
		return ret;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_DELAY(lane), val);

	return 0;
}

int fpga_dac_core_delay_set(struct capi_dac_handle *handle, uint32_t num_lanes,
			    uint32_t delay)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	uint32_t lane;
	int ret, err = 0;

	if (!priv)
		return -EINVAL;
	ret = fpga_dac_core_delay_supported(priv);
	if (ret)
		return ret;
	for (lane = 0; lane < num_lanes; lane++) {
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_DELAY(lane), delay);
		if (fpga_dac_core_rd(priv->base, FPGA_DAC_REG_DELAY(lane)) != delay)
			err = -EIO;
	}

	return err;
}

int fpga_dac_core_data_setup(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);

	if (!priv)
		return -EINVAL;

	fpga_dac_core_defaults(priv);

	return 0;
}

/**
 * @brief Resolve a DAC handle and DDS tone index for the dds_* helpers.
 * @param handle - DAC handle.
 * @param tone - Tone index, channel * 2 + k.
 * @param priv - Out: controller private data.
 * @return 0, -EINVAL on a bad handle or tone, -ENOTSUP when the data path
 *         is compiled out.
 */
static int fpga_dac_core_dds_ctx(struct capi_dac_handle *handle, uint32_t tone,
				 struct fpga_dac_core_priv **priv)
{
	*priv = fpga_dac_core_priv_of(handle);
	if (!*priv || tone >= (*priv)->num_channels * 2U)
		return -EINVAL;
	if ((*priv)->config & FPGA_DAC_DDS_DISABLE)
		return -ENOTSUP;

	return 0;
}

int fpga_dac_core_dds_set_frequency(struct capi_dac_handle *handle,
				    uint32_t tone, uint32_t freq_hz)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_dds_ctx(handle, tone, &priv);
	if (ret)
		return ret;
	/* The driver divides by the clock unchecked. */
	if (!priv->clock_hz)
		return -EINVAL;

	fpga_dac_core_dds_freq(priv, tone, freq_hz);

	return 0;
}

int fpga_dac_core_dds_get_frequency(struct capi_dac_handle *handle,
				    uint32_t tone, uint32_t *freq_hz)
{
	struct fpga_dac_core_priv *priv;
	uint32_t reg;
	int ret;

	if (!freq_hz)
		return -EINVAL;
	ret = fpga_dac_core_dds_ctx(handle, tone, &priv);
	if (ret)
		return ret;

	reg = fpga_dac_core_dds_rd(priv, FPGA_DAC_REG_DDS_INIT_INCR(tone));
	*freq_hz = (uint32_t)(((uint64_t)FPGA_DAC_DDS_INCR(reg) *
			       priv->clock_hz) / 0xFFFFU);

	return 0;
}

int fpga_dac_core_dds_set_phase(struct capi_dac_handle *handle,
				uint32_t tone, uint32_t phase_mdeg)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_dds_ctx(handle, tone, &priv);
	if (ret)
		return ret;

	fpga_dac_core_dds_phase(priv, tone, phase_mdeg);

	return 0;
}

int fpga_dac_core_dds_get_phase(struct capi_dac_handle *handle,
				uint32_t tone, uint32_t *phase_mdeg)
{
	struct fpga_dac_core_priv *priv;
	uint32_t reg;
	int ret;

	if (!phase_mdeg)
		return -EINVAL;
	ret = fpga_dac_core_dds_ctx(handle, tone, &priv);
	if (ret)
		return ret;

	reg = fpga_dac_core_dds_rd(priv, FPGA_DAC_REG_DDS_INIT_INCR(tone));
	*phase_mdeg = (uint32_t)(((uint64_t)FPGA_DAC_TO_DDS_INIT(reg) *
				  360000ULL + 0x10000U / 2U) / 0x10000U);

	return 0;
}

int fpga_dac_core_dds_set_scale(struct capi_dac_handle *handle,
				uint32_t tone, int32_t scale_micro)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_dds_ctx(handle, tone, &priv);
	if (ret)
		return ret;

	fpga_dac_core_dds_scale(priv, tone, scale_micro);

	return 0;
}

int fpga_dac_core_dds_get_scale(struct capi_dac_handle *handle,
				uint32_t tone, int32_t *scale_micro)
{
	struct fpga_dac_core_priv *priv;
	uint32_t scale;
	int ret;

	if (!scale_micro)
		return -EINVAL;
	ret = fpga_dac_core_dds_ctx(handle, tone, &priv);
	if (ret)
		return ret;

	/* Sign-magnitude Q1.14 to micro-units. */
	scale = FPGA_DAC_DDS_SCALE(fpga_dac_core_dds_rd(priv,
				   FPGA_DAC_REG_DDS_SCALE(tone)));
	*scale_micro = (int32_t)(((uint64_t)(scale & 0x7FFFU) * 1000000U) /
				 0x4000U);
	if (scale & 0x8000U)
		*scale_micro = -*scale_micro;

	return 0;
}

int fpga_dac_core_chan_set_tone(struct capi_dac_chan_handle *handle,
				uint8_t idx,
				const struct fpga_dac_core_tone *tone)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t t;
	int ret;

	if (!tone || idx > 1U)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	t = handle->chan_id * 2U + idx;
	ret = fpga_dac_core_dds_set_frequency(handle->dac_handle, t, tone->freq_hz);
	if (!ret)
		ret = fpga_dac_core_dds_set_phase(handle->dac_handle, t,
						  tone->phase_mdeg);
	if (!ret)
		ret = fpga_dac_core_dds_set_scale(handle->dac_handle, t,
						  tone->scale_micro);
	if (!ret)
		cp->cfg.tone[idx] = *tone;

	return ret;
}

int fpga_dac_core_chan_get_tone(struct capi_dac_chan_handle *handle,
				uint8_t idx,
				struct fpga_dac_core_tone *tone)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t t;
	int ret;

	if (!tone || idx > 1U)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	t = handle->chan_id * 2U + idx;
	ret = fpga_dac_core_dds_get_frequency(handle->dac_handle, t, &tone->freq_hz);
	if (!ret)
		ret = fpga_dac_core_dds_get_phase(handle->dac_handle, t,
						  &tone->phase_mdeg);
	if (!ret)
		ret = fpga_dac_core_dds_get_scale(handle->dac_handle, t,
						  &tone->scale_micro);

	return ret;
}

/**
 * @brief Check a run-time data source against the core's features.
 * @param priv - Controller private data.
 * @param sel - Data source.
 * @return 0 if it can be written, -EINVAL / -ENOTSUP otherwise.
 */
static int fpga_dac_core_sel_check(const struct fpga_dac_core_priv *priv,
				   enum fpga_dac_core_data_sel sel)
{
	if ((uint32_t)sel > FPGA_DAC_DATA_SEL_PNXX)
		return -EINVAL;
	if ((priv->config & FPGA_DAC_DDS_DISABLE) &&
	    sel == FPGA_DAC_DATA_SEL_DDS)
		return -ENOTSUP;

	return 0;
}

int fpga_dac_core_chan_set_source(struct capi_dac_chan_handle *handle,
				  enum fpga_dac_core_data_sel sel)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	ret = fpga_dac_core_sel_check(priv, sel);
	if (ret)
		return ret;

	cp->cfg.source = sel;
	fpga_dac_core_datasel(priv, handle->chan_id, sel);

	return 0;
}

int fpga_dac_core_set_source_all(struct capi_dac_handle *handle,
				 enum fpga_dac_core_data_sel sel)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	uint32_t ch;
	int ret;

	if (!priv)
		return -EINVAL;
	ret = fpga_dac_core_sel_check(priv, sel);
	if (ret)
		return ret;

	/* axi_dac_set_datasel(chan < 0): every channel, then one SYNC. */
	for (ch = 0U; ch < priv->num_channels; ch++)
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_7(ch),
				 FPGA_DAC_DATA_SEL(sel));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return 0;
}

int fpga_dac_core_chan_get_source(struct capi_dac_chan_handle *handle,
				  enum fpga_dac_core_data_sel *sel)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	int ret;

	if (!sel)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	*sel = (enum fpga_dac_core_data_sel)FPGA_DAC_DATA_SEL(fpga_dac_core_rd(
				priv->base,
				FPGA_DAC_REG_CHAN_CNTRL_7(handle->chan_id)));

	return 0;
}

int fpga_dac_core_chan_set_iqcor(struct capi_dac_chan_handle *handle,
				 uint16_t own, uint16_t partner)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t ch;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (priv->config & (FPGA_DAC_IQCORRECTION_DISABLE |
			    FPGA_DAC_DDS_DISABLE))
		return -ENOTSUP;

	/*
	 * axi_dac_dds_set_calib_phase_scale: phase 0 writes the own
	 * coefficient ((ch + 0) even -> COEFF_1), phase 1 the partner one;
	 * both masked into CHAN_CNTRL_8, then IQCOR_ENB.
	 */
	ch = handle->chan_id;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_8(ch),
			 FPGA_DAC_IQCOR_PACK(ch, own) |
			 FPGA_DAC_IQCOR_PACK(ch ^ 1U, partner));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_6(ch),
			 FPGA_DAC_IQCOR_ENB);

	return 0;
}

int fpga_dac_core_chan_get_iqcor(struct capi_dac_chan_handle *handle,
				 uint16_t *own, uint16_t *partner)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t reg;
	int ret;

	if (!own || !partner)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	reg = fpga_dac_core_rd(priv->base,
			       FPGA_DAC_REG_CHAN_CNTRL_8(handle->chan_id));
	*own = (uint16_t)FPGA_DAC_IQCOR_GAIN(handle->chan_id, reg);
	*partner = (uint16_t)FPGA_DAC_IQCOR_GAIN(handle->chan_id ^ 1U, reg);

	return 0;
}

/**
 * @brief IIO val/val2 to sign-magnitude Q1.14 (axi_dac_dds_to_signed_mag_fmt).
 * @param val - Integer part, -1..1 (others count as 0).
 * @param val2 - Fractional part in micro-units (signed when val is 0).
 * @return Coefficient.
 */
static uint16_t fpga_dac_core_to_sign_mag(int32_t val, int32_t val2)
{
	uint32_t i;

	switch (val) {
	case 1:
		i = 0x4000U;
		break;
	case -1:
		i = 0xC000U;
		break;
	case 0:
		i = 0U;
		if (val2 < 0) {
			i = 0x8000U;
			val2 = -val2;
		}
		break;
	default:
		i = 0U;
	}

	return (uint16_t)(i | (uint32_t)(((uint64_t)(uint32_t)val2 * 0x4000U +
					  1000000U / 2U) / 1000000U));
}

/**
 * @brief Sign-magnitude Q1.14 to IIO val/val2
 *        (axi_dac_dds_from_signed_mag_fmt).
 * @param c - Coefficient.
 * @param val - Out: integer part.
 * @param val2 - Out: fractional part (carries the sign when val is 0).
 */
static void fpga_dac_core_from_sign_mag(uint32_t c, int32_t *val,
					int32_t *val2)
{
	int32_t sign = (c & 0x8000U) ? -1 : 1;
	int32_t frac;

	*val = (c & 0x4000U) ? sign : 0;
	frac = (int32_t)(((uint64_t)(c & ~0xC000U & 0xFFFFU) * 1000000U +
			  0x4000U / 2U) / 0x4000U);
	*val2 = *val ? frac : frac * sign;
}

/**
 * @brief Write one IQ correction coefficient and IQCOR_ENB
 *        (axi_dac_dds_set_calib_phase_scale).
 * @param handle - Channel handle.
 * @param phase - 0: own coefficient, 1: partner coefficient.
 * @param val - Integer part.
 * @param val2 - Fractional part.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_dac_core_calib_set(struct capi_dac_chan_handle *handle,
				   uint32_t phase, int32_t val, int32_t val2)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t ch;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	/* (ch + phase) even -> COEFF_1, odd -> COEFF_2. */
	ch = handle->chan_id;
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CHAN_CNTRL_8(ch),
			     FPGA_DAC_IQCOR_PACK(ch + phase, 0xFFFFU),
			     FPGA_DAC_IQCOR_PACK(ch + phase,
					     fpga_dac_core_to_sign_mag(val, val2)));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_6(ch),
			 FPGA_DAC_IQCOR_ENB);

	return 0;
}

/**
 * @brief Read one IQ correction coefficient
 *        (axi_dac_dds_get_calib_phase_scale).
 * @param handle - Channel handle.
 * @param phase - 0: own coefficient, 1: partner coefficient.
 * @param val - Out: integer part.
 * @param val2 - Out: fractional part.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_dac_core_calib_get(struct capi_dac_chan_handle *handle,
				   uint32_t phase, int32_t *val, int32_t *val2)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t ch;
	int ret;

	if (!val || !val2)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	ch = handle->chan_id;
	fpga_dac_core_from_sign_mag(FPGA_DAC_IQCOR_GAIN(ch + phase,
				    fpga_dac_core_rd(priv->base,
						    FPGA_DAC_REG_CHAN_CNTRL_8(ch))),
				    val, val2);

	return 0;
}

int fpga_dac_core_chan_set_calib_scale(struct capi_dac_chan_handle *handle,
				       int32_t val, int32_t val2)
{
	return fpga_dac_core_calib_set(handle, 0U, val, val2);
}

int fpga_dac_core_chan_get_calib_scale(struct capi_dac_chan_handle *handle,
				       int32_t *val, int32_t *val2)
{
	return fpga_dac_core_calib_get(handle, 0U, val, val2);
}

int fpga_dac_core_chan_set_calib_phase(struct capi_dac_chan_handle *handle,
				       int32_t val, int32_t val2)
{
	return fpga_dac_core_calib_set(handle, 1U, val, val2);
}

int fpga_dac_core_chan_get_calib_phase(struct capi_dac_chan_handle *handle,
				       int32_t *val, int32_t *val2)
{
	return fpga_dac_core_calib_get(handle, 1U, val, val2);
}

/**
 * @brief Select DMA on every channel and (re)start the DMA over len_beats.
 * @param handle - DAC handle.
 * @param priv - Controller private data.
 * @param cyclic - Hardware cyclic replay.
 * @return 0 on success, or the DMA error.
 */
static int fpga_dac_core_frames_start(struct capi_dac_handle *handle,
				      struct fpga_dac_core_priv *priv, bool cyclic)
{
	uint32_t ch;

	for (ch = 0U; ch < priv->num_channels; ch++)
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_7(ch),
				 FPGA_DAC_DATA_SEL(FPGA_DAC_DATA_SEL_DMA));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return fpga_dac_core_dma_start(priv, handle, NULL, cyclic);
}

int fpga_dac_core_write_frames(struct capi_dac_handle *handle,
			       const uint32_t *frames, uint32_t n_frames,
			       bool cyclic)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	uint32_t words;
	int ret;

	if (!priv || !frames || !n_frames)
		return -EINVAL;
	if (!priv->dma_chan)
		return -ENOTSUP;
	if (n_frames > priv->buf_beats)
		return -EINVAL;

	ret = fpga_dac_core_dma_stop(priv);
	if (ret)
		return ret;

	words = (priv->num_channels + 1U) / 2U;
	memcpy(priv->buf, frames, (size_t)n_frames * words * sizeof(uint32_t));
	priv->len_beats = n_frames;

	return fpga_dac_core_frames_start(handle, priv, cyclic);
}

int fpga_dac_core_load_custom_data(struct capi_dac_handle *handle,
				   const uint32_t *iq, uint32_t n,
				   uintptr_t address)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	uint32_t *dst = (uint32_t *)address;
	uint32_t words, i, p, ch;

	if (!priv || !iq || !n || !address)
		return -EINVAL;

	/*
	 * The same I/Q word to every TX pair. The driver writes num_channels / 2
	 * words (none on a 1-channel core); a lone last channel gets one too.
	 */
	words = (priv->num_channels + 1U) / 2U;
	for (i = 0U; i < n; i++)
		for (p = 0U; p < words; p++)
			dst[i * words + p] = iq[i];

	/* The driver's loop runs to 2 * num_channels; each channel once here. */
	for (ch = 0U; ch < priv->num_channels; ch++)
		fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CHAN_CNTRL_7(ch),
				 FPGA_DAC_DATA_SEL(FPGA_DAC_DATA_SEL_DMA));
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_SYNC_CONTROL,
			 FPGA_DAC_SYNC);

	return 0;
}

int fpga_dac_core_play_custom_data(struct capi_dac_handle *handle,
				   const uint32_t *iq, uint32_t n, bool cyclic)
{
	struct fpga_dac_core_priv *priv = fpga_dac_core_priv_of(handle);
	int ret;

	if (!priv || !iq || !n)
		return -EINVAL;
	if (!priv->dma_chan)
		return -ENOTSUP;
	if (n > priv->buf_beats)
		return -EINVAL;

	ret = fpga_dac_core_dma_stop(priv);
	if (ret)
		return ret;

	ret = fpga_dac_core_load_custom_data(handle, iq, n,
					     (uintptr_t)priv->buf);
	if (ret)
		return ret;
	priv->len_beats = n;

	return fpga_dac_core_dma_start(priv, handle, NULL, cyclic);
}

/* --- AD3552R-style bus cores ---------------------------------------------- */

/**
 * @brief Controller private data of a bus core.
 * @param handle - DAC handle.
 * @param priv - Out: private data.
 * @return 0, -EINVAL on a bad handle, -ENOTSUP on a non-bus core (the
 *         0x80-0x8C registers do not exist there and must not be written).
 */
static int fpga_dac_core_bus_ctx(struct capi_dac_handle *handle,
				 struct fpga_dac_core_priv **priv)
{
	*priv = fpga_dac_core_priv_of(handle);
	if (!*priv)
		return -EINVAL;
	if ((*priv)->bus_type != FPGA_DAC_BUS_QSPI)
		return -ENOTSUP;

	return 0;
}

/**
 * @brief Poll a register until (reg & mask) == val (axi_dac_read_poll_timeout).
 * @param priv - Controller private data.
 * @param reg - Register offset.
 * @param mask - Bits to check.
 * @param val - Expected value of the masked bits.
 * @param timeout_us - Limit, polled in FPGA_DAC_BUS_POLL_US steps.
 * @return 0 when matched, -ETIMEDOUT otherwise.
 */
static int fpga_dac_core_poll(struct fpga_dac_core_priv *priv, uint32_t reg,
			      uint32_t mask, uint32_t val, uint32_t timeout_us)
{
	while (timeout_us) {
		if ((fpga_dac_core_rd(priv->base, reg) & mask) == val)
			return 0;
		capi_wait_us(FPGA_DAC_BUS_POLL_US);
		timeout_us = timeout_us > FPGA_DAC_BUS_POLL_US ?
			     timeout_us - FPGA_DAC_BUS_POLL_US : 0U;
	}

	return -ETIMEDOUT;
}

int fpga_dac_core_bus_write(struct capi_dac_handle *handle, uint8_t reg,
			    uint32_t val, uint8_t size)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;
	if (size != 1U && size != 2U)
		return -EINVAL;

	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_CNTRL_DATA_WR,
			 size == 2U ? FPGA_DAC_DATA_WR_16(val) :
			 FPGA_DAC_DATA_WR_8(val));
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CNTRL_2,
			     FPGA_DAC_SYMB_8B,
			     size == 1U ? FPGA_DAC_SYMB_8B : 0U);
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CUSTOM_CTRL,
			     FPGA_DAC_ADDRESS(0xFFU), FPGA_DAC_ADDRESS(reg));
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CUSTOM_CTRL,
			     FPGA_DAC_TRANSFER_DATA, FPGA_DAC_TRANSFER_DATA);

	ret = fpga_dac_core_poll(priv, FPGA_DAC_REG_CUSTOM_CTRL,
				 FPGA_DAC_TRANSFER_DATA, FPGA_DAC_TRANSFER_DATA,
				 FPGA_DAC_BUS_XFER_TIMEOUT_US);
	if (ret)
		return ret;

	capi_wait_us(FPGA_DAC_BUS_SETTLE_US);
	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CUSTOM_CTRL,
			     FPGA_DAC_TRANSFER_DATA, 0U);

	return 0;
}

int fpga_dac_core_bus_read(struct capi_dac_handle *handle, uint8_t reg,
			   uint32_t *val, uint8_t size)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	if (!val)
		return -EINVAL;
	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;

	ret = fpga_dac_core_bus_write(handle, (uint8_t)FPGA_DAC_RD_ADDR(reg), 0U,
				      size);
	if (ret)
		return ret;

	ret = fpga_dac_core_poll(priv, FPGA_DAC_REG_UI_STATUS, FPGA_DAC_BUSY,
				 0U,
				 FPGA_DAC_BUS_BUSY_TIMEOUT_US);
	if (ret)
		return ret;

	capi_wait_us(FPGA_DAC_BUS_SETTLE_US);
	*val = fpga_dac_core_rd(priv->base, FPGA_DAC_REG_CNTRL_DATA_RD);

	return 0;
}

int fpga_dac_core_bus_set_ddr(struct capi_dac_handle *handle, bool enable)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;

	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CNTRL_2,
			     FPGA_DAC_SDR_DDR_N,
			     enable ? 0U : FPGA_DAC_SDR_DDR_N);

	return 0;
}

int fpga_dac_core_bus_set_io_mode(struct capi_dac_handle *handle,
				  enum fpga_dac_core_io_mode mode)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;
	if ((uint32_t)mode > FPGA_DAC_IO_MODE_QSPI)
		return -EINVAL;

	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CUSTOM_CTRL,
			     FPGA_DAC_IO_MODE(3U), FPGA_DAC_IO_MODE(mode));

	return 0;
}

int fpga_dac_core_bus_set_data_stream(struct capi_dac_handle *handle,
				      bool enable)
{
	struct fpga_dac_core_priv *priv;
	uint32_t m = FPGA_DAC_STREAM | FPGA_DAC_TRANSFER_DATA;
	int ret;

	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;

	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CUSTOM_CTRL, m,
			     enable ? m : 0U);

	return 0;
}

int fpga_dac_core_bus_set_transfer_addr(struct capi_dac_handle *handle,
					uint8_t addr)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;

	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CUSTOM_CTRL,
			     FPGA_DAC_ADDRESS(0xFFU), FPGA_DAC_ADDRESS(addr));

	return 0;
}

int fpga_dac_core_bus_set_data_format(struct capi_dac_handle *handle,
				      uint8_t bits)
{
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_bus_ctx(handle, &priv);
	if (ret)
		return ret;
	if (bits != 8U && bits != 16U)
		return -EINVAL;

	fpga_dac_core_update(priv->base, FPGA_DAC_REG_CNTRL_2,
			     FPGA_DAC_SYMB_8B,
			     bits == 8U ? FPGA_DAC_SYMB_8B : 0U);

	return 0;
}

/* --- sine table ----------------------------------------------------------- */

/* axi_dac_core sine_lut_iq, unchanged values. */
const uint32_t fpga_dac_core_sine_lut_iq[1024] = {
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A,
	0x00002666, 0x01E2265A, 0x03C32636, 0x05A225FB, 0x077D25A9,
	0x0954253F, 0x0B2524BE, 0x0CEF2427, 0x0EB12379, 0x106A22B6,
	0x121921DD, 0x13BD20EF, 0x15551FED, 0x16DF1ED7, 0x185C1DAE,
	0x19C91C73, 0x1B261B26, 0x1C7319C9, 0x1DAE185C, 0x1ED716DF,
	0x1FED1555, 0x20EF13BD, 0x21DD1219, 0x22B6106A, 0x23790EB1,
	0x24270CEF, 0x24BE0B25, 0x253F0954, 0x25A9077D, 0x25FB05A2,
	0x263603C3, 0x265A01E2, 0x26660000, 0x265AFE1E, 0x2636FC3D,
	0x25FBFA5E, 0x25A9F883, 0x253FF6AC, 0x24BEF4DB, 0x2427F311,
	0x2379F14F, 0x22B6EF96, 0x21DDEDE7, 0x20EFEC43, 0x1FEDEAAB,
	0x1ED7E921, 0x1DAEE7A4, 0x1C73E637, 0x1B26E4DA, 0x19C9E38D,
	0x185CE252, 0x16DFE129, 0x1555E013, 0x13BDDF11, 0x1219DE23,
	0x106ADD4A, 0x0EB1DC87, 0x0CEFDBD9, 0x0B25DB42, 0x0954DAC1,
	0x077DDA57, 0x05A2DA05, 0x03C3D9CA, 0x01E2D9A6, 0x0000D99A,
	0xFE1ED9A6, 0xFC3DD9CA, 0xFA5EDA05, 0xF883DA57, 0xF6ACDAC1,
	0xF4DBDB42, 0xF311DBD9, 0xF14FDC87, 0xEF96DD4A, 0xEDE7DE23,
	0xEC43DF11, 0xEAABE013, 0xE921E129, 0xE7A4E252, 0xE637E38D,
	0xE4DAE4DA, 0xE38DE637, 0xE252E7A4, 0xE129E921, 0xE013EAAB,
	0xDF11EC43, 0xDE23EDE7, 0xDD4AEF96, 0xDC87F14F, 0xDBD9F311,
	0xDB42F4DB, 0xDAC1F6AC, 0xDA57F883, 0xDA05FA5E, 0xD9CAFC3D,
	0xD9A6FE1E, 0xD99A0000, 0xD9A601E2, 0xD9CA03C3, 0xDA0505A2,
	0xDA57077D, 0xDAC10954, 0xDB420B25, 0xDBD90CEF, 0xDC870EB1,
	0xDD4A106A, 0xDE231219, 0xDF1113BD, 0xE0131555, 0xE12916DF,
	0xE252185C, 0xE38D19C9, 0xE4DA1B26, 0xE6371C73, 0xE7A41DAE,
	0xE9211ED7, 0xEAAB1FED, 0xEC4320EF, 0xEDE721DD, 0xEF9622B6,
	0xF14F2379, 0xF3112427, 0xF4DB24BE, 0xF6AC253F, 0xF88325A9,
	0xFA5E25FB, 0xFC3D2636, 0xFE1E265A
};

/* --- contract ops ------------------------------------------------------ */

/**
 * @brief Whether a channel is in the running stream.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @return true while the channel streams.
 */
static bool fpga_dac_core_chan_streaming(const struct fpga_dac_core_priv *priv,
		uint32_t ch)
{
	return priv->stream_on && (priv->stream_mask & (1U << ch));
}

/* Largest micro fraction that rounds below 2^14 in Q1.14. */
#define FPGA_DAC_IQCOR_FRAC_MAX	999969

/**
 * @brief Contract scale to sign-magnitude Q1.14
 *        (axi_dac_dds_to_signed_mag_fmt).
 * @param scale - Scale, |scale| < 2.
 * @param coeff - Out: coefficient.
 * @return 0 on success, -EINVAL for an invalid or out of range scale.
 */
static int fpga_dac_core_scale_to_coeff(const struct capi_value *scale,
					uint16_t *coeff)
{
	int64_t micro, mag;
	int32_t val, val2;

	if (!scale || !capi_value_valid(scale))
		return -EINVAL;
	micro = capi_value_micro(scale);
	if (micro <= -2000000 || micro >= 2000000)
		return -EINVAL;

	/* Driver convention: val2 carries the sign only when val is 0. */
	mag = micro < 0 ? -micro : micro;
	val = mag >= 1000000 ? (micro < 0 ? -1 : 1) : 0;
	val2 = (int32_t)(mag % 1000000);
	/* A fraction that rounds to 2^14 would carry into the integer bit. */
	if (val2 > FPGA_DAC_IQCOR_FRAC_MAX)
		val2 = FPGA_DAC_IQCOR_FRAC_MAX;
	if (!val && micro < 0)
		val2 = -val2;
	*coeff = fpga_dac_core_to_sign_mag(val, val2);

	return 0;
}

/**
 * @brief Sign-magnitude Q1.14 to a contract scale
 *        (axi_dac_dds_from_signed_mag_fmt).
 * @param coeff - Coefficient.
 * @param scale - Out: scale, CAPI_VALUE_INT_PLUS_MICRO.
 */
static void fpga_dac_core_coeff_to_scale(uint32_t coeff,
		struct capi_value *scale)
{
	scale->type = CAPI_VALUE_INT_PLUS_MICRO;
	fpga_dac_core_from_sign_mag(coeff, &scale->val, &scale->val2);
}

/**
 * @brief Initialize a channel: data source and DDS tones from the extra
 *        config, unity DMA-path gain.
 * @param handle - Pointer to the channel handle; allocated if NULL.
 * @param config - Channel config; resolution 0 means 16 bits; extra =
 *                 fpga_dac_core_chan_config or NULL.
 * @return 0 on success, or:
 *         -EINVAL   bad arguments, channel index, resolution or source
 *         -ENOMEM   allocation failed
 *         -ENOTSUP  a feature compiled out of the core
 */
static int fpga_capi_dac_core_chan_init(struct capi_dac_chan_handle **handle,
					const struct capi_dac_chan_config *config)
{
	struct capi_dac_chan_handle *ch;
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	bool alloc;
	int ret;

	if (!handle || !config || !config->dac_handle ||
	    !config->dac_handle->extra)
		return -EINVAL;

	priv = config->dac_handle->extra;
	if (config->chan_id >= priv->num_channels)
		return -EINVAL;
	/* Every channel has a 16-bit lane of the DMA beat. */
	if (config->resolution > 16U)
		return -EINVAL;

	alloc = (*handle == NULL);
	if (alloc) {
		ch = capi_calloc(1, sizeof(*ch));
		if (!ch)
			return -ENOMEM;
		cp = capi_calloc(1, sizeof(*cp));
		if (!cp) {
			capi_free(ch);
			return -ENOMEM;
		}
	} else {
		/* User memory: the handle carries the private storage
		 * (CAPI_DAC_CHAN_HANDLE_FPGA_INIT). */
		ch = *handle;
		if (!ch->extra)
			return -EINVAL;
		cp = ch->extra;
		memset(cp, 0, sizeof(*cp));
	}

	ret = 0;
	if (config->extra) {
		cp->cfg = *(const struct fpga_dac_core_chan_config *)config->extra;
		ret = fpga_dac_core_chan_apply(priv, config->chan_id, &cp->cfg);
	}
	if (!ret)
		ret = fpga_dac_core_iqcor_set(priv, config->chan_id,
					      FPGA_DAC_IQCOR_UNITY);
	if (ret) {
		if (alloc) {
			capi_free(cp);
			capi_free(ch);
		}
		return ret;
	}

	cp->alloc = alloc;
	ch->dac_handle = config->dac_handle;
	ch->chan_id = config->chan_id;
	ch->resolution = config->resolution ? config->resolution : 16U;
	ch->is_signed = true;
	ch->extra = cp;
	*handle = ch;

	return 0;
}

static int fpga_capi_dac_core_stream_disable(struct capi_dac_handle *handle);

/**
 * @brief Deinitialize a channel: stop its stream or DMA, output zero, unity
 *        gain.
 * @param handle - Channel handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_dac_core_chan_deinit(struct capi_dac_chan_handle *handle)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	if (fpga_dac_core_chan_streaming(priv, handle->chan_id))
		(void)fpga_capi_dac_core_stream_disable(handle->dac_handle);
	else if (priv->dma_owner == handle)
		(void)fpga_dac_core_dma_stop(priv);

	fpga_dac_core_datasel(priv, handle->chan_id, FPGA_DAC_DATA_SEL_ZERO);
	(void)fpga_dac_core_iqcor_set(priv, handle->chan_id, FPGA_DAC_IQCOR_UNITY);

	/* User-supplied channel handles keep their private storage. */
	if (cp->alloc) {
		handle->extra = NULL;
		capi_free(cp);
		capi_free(handle);
	}

	return 0;
}

/**
 * @brief Set the DMA-path gain: IQ correction own-sample coefficient,
 *        sign-magnitude Q1.14 (axi_dac_dds_set_calib_phase_scale).
 * @param handle - Channel handle.
 * @param scale - Gain, |scale| < 2, 1 for none.
 * @return 0 on success, -EINVAL on bad arguments, a scale out of range or
 *         IQ correction compiled out (any scale but 1), -EBUSY while the
 *         channel streams.
 */
static int fpga_capi_dac_core_chan_set_calibscale(struct capi_dac_chan_handle
		*handle, const struct capi_value *scale)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint16_t coeff;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (fpga_dac_core_chan_streaming(priv, handle->chan_id))
		return -EBUSY;
	ret = fpga_dac_core_scale_to_coeff(scale, &coeff);
	if (ret)
		return ret;

	ret = fpga_dac_core_iqcor_set(priv, handle->chan_id, coeff);

	return ret == -ENOTSUP ? -EINVAL : ret;
}

/**
 * @brief Read back the DMA-path gain (IQ correction own-sample coefficient).
 * @param handle - Channel handle.
 * @param scale - Out: gain, CAPI_VALUE_INT_PLUS_MICRO.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_dac_core_chan_get_calibscale(struct capi_dac_chan_handle
		*handle, struct capi_value *scale)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	int ret;

	if (!scale)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	fpga_dac_core_coeff_to_scale(FPGA_DAC_IQCOR_GAIN(handle->chan_id,
				     fpga_dac_core_rd(priv->base,
						     FPGA_DAC_REG_CHAN_CNTRL_8(handle->chan_id))),
				     scale);

	return 0;
}

/**
 * @brief Output one code: the pattern source with both pattern words set to
 *        the code (DATA_PATTERN, data source SED), a constant output.
 * @param handle - Channel handle.
 * @param code - Code, in the channel's resolution, two's complement.
 * @return 0 on success, -EINVAL on a bad handle or a code out of range,
 *         -EBUSY while the channel streams.
 */
static int fpga_capi_dac_core_chan_write(struct capi_dac_chan_handle *handle,
		int32_t code)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	int32_t lim;
	uint16_t pat;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (fpga_dac_core_chan_streaming(priv, handle->chan_id))
		return -EBUSY;

	lim = (int32_t)(1UL << (handle->resolution - 1U));
	if (code < -lim || code >= lim)
		return -EINVAL;

	/* A one-shot pass of this channel's buffer lane ends first. */
	if (priv->dma_owner == handle) {
		ret = fpga_dac_core_dma_stop(priv);
		if (ret)
			return ret;
	}

	/* The code is MSB-aligned in the 16-bit lane, as DMA samples are. */
	pat = (uint16_t)((uint32_t)code << (16U - handle->resolution));
	cp->cfg.pat_data_1 = pat;
	cp->cfg.pat_data_2 = pat;
	cp->cfg.source = FPGA_DAC_DATA_SEL_SED;
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_DATA_PATTERN(handle->chan_id),
			 ((uint32_t)pat << 16) | pat);
	fpga_dac_core_datasel(priv, handle->chan_id, FPGA_DAC_DATA_SEL_SED);

	return 0;
}

/**
 * @brief Read back the code chan_write set.
 * @param handle - Channel handle.
 * @param code - Out: code.
 * @return 0 on success, -EINVAL on bad arguments, -EBUSY while the channel
 *         streams, -ENODATA when the channel's source is not a chan_write
 *         code (DDS, DMA, PN, ...).
 */
static int fpga_capi_dac_core_chan_read(struct capi_dac_chan_handle *handle,
					int32_t *code)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	uint32_t pat;
	int ret;

	if (!code)
		return -EINVAL;
	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (fpga_dac_core_chan_streaming(priv, handle->chan_id))
		return -EBUSY;

	pat = fpga_dac_core_rd(priv->base,
			       FPGA_DAC_REG_DATA_PATTERN(handle->chan_id));
	if (cp->cfg.source != FPGA_DAC_DATA_SEL_SED ||
	    (pat >> 16) != (pat & 0xFFFFU))
		return -ENODATA;

	*code = (int32_t)(int16_t)(pat & 0xFFFFU) >> (16U - handle->resolution);

	return 0;
}

/**
 * @brief Set the channel calibration: calibscale (DMA-path gain); the core
 *        has no bias, calibbias must be 0.
 * @param handle - Channel handle.
 * @param cal - Calibration.
 * @return 0 on success, -EINVAL on bad arguments, a non-zero calibbias or a
 *         scale the core cannot apply, -EBUSY while the channel streams.
 */
static int fpga_capi_dac_core_chan_set_calibration(const struct
		capi_dac_chan_handle
		*handle, struct capi_dac_chan_calibration *cal)
{
	if (!cal || cal->calibbias)
		return -EINVAL;

	return fpga_capi_dac_core_chan_set_calibscale(
		       (struct capi_dac_chan_handle *)handle, &cal->calibscale);
}

/**
 * @brief Get the channel calibration: calibbias 0, calibscale the DMA-path
 *        gain.
 * @param handle - Channel handle.
 * @param cal - Out: calibration.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_dac_core_chan_get_calibration(const struct
		capi_dac_chan_handle
		*handle, struct capi_dac_chan_calibration *cal)
{
	if (!cal)
		return -EINVAL;

	cal->calibbias = 0;

	return fpga_capi_dac_core_chan_get_calibscale(
		       (struct capi_dac_chan_handle *)handle, &cal->calibscale);
}

/**
 * @brief Attach the event callback (BUFFER_DONE / UNDERRUN), taken from the
 *        DMAC interrupt. For a stream the first channel's callback is used.
 * @param handle - Channel handle.
 * @param cb - Callback, NULL to detach.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_dac_core_attach_callback(struct capi_dac_chan_handle
		*handle,
		capi_dac_callback_t cb)
{
	struct fpga_dac_core_chan_priv *cp;
	struct fpga_dac_core_priv *priv;
	int ret;

	ret = fpga_dac_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	handle->callback = cb;

	return 0;
}

/**
 * @brief Sample rate: the measured interface clock.
 * @param handle - DAC handle.
 * @param hz - Out: rate, CAPI_VALUE_INT.
 * @return 0 on success, -EINVAL on bad arguments or an unknown clock,
 *         -ERANGE above INT32_MAX.
 */
static int fpga_capi_dac_core_get_samples_hz(struct capi_dac_handle *handle,
		struct capi_value *hz)
{
	struct fpga_dac_core_priv *priv;

	if (!handle || !handle->extra || !hz)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->clock_hz)
		return -EINVAL;
	if (priv->clock_hz > INT32_MAX)
		return -ERANGE;

	hz->type = CAPI_VALUE_INT;
	hz->val = (int32_t)priv->clock_hz;
	hz->val2 = 0;

	return 0;
}

/**
 * @brief Start a stream: the channels, in ascending channel order (the
 *        lanes of the DMA beat), take the DMA as data source.
 * @param handle - DAC handle.
 * @param chans - Channels of this DAC, ascending chan_id.
 * @param nb_chans - Number of channels.
 * @return 0 on success, -EINVAL on bad arguments, a channel of another DAC
 *         or out of order, -ENOTSUP without a DMA channel, or the DMA error.
 */
static int fpga_capi_dac_core_stream_enable(struct capi_dac_handle *handle,
		struct capi_dac_chan_handle **chans, uint32_t nb_chans)
{
	struct fpga_dac_core_priv *priv;
	uint32_t i, mask = 0U;
	int ret;

	if (!handle || !handle->extra || !chans || !nb_chans)
		return -EINVAL;
	priv = handle->extra;
	if (nb_chans > priv->num_channels)
		return -EINVAL;
	for (i = 0U; i < nb_chans; i++) {
		if (!chans[i] || chans[i]->dac_handle != handle ||
		    !chans[i]->extra || chans[i]->chan_id >= priv->num_channels)
			return -EINVAL;
		if (i && chans[i]->chan_id <= chans[i - 1U]->chan_id)
			return -EINVAL;
		mask |= 1U << chans[i]->chan_id;
	}
	if (!priv->dma_chan)
		return -ENOTSUP;

	/* Enabling a running stream restarts it. */
	ret = fpga_dac_core_dma_stop(priv);
	if (ret)
		return ret;

	for (i = 0U; i < nb_chans; i++) {
		struct fpga_dac_core_chan_priv *cp = chans[i]->extra;

		cp->cfg.source = FPGA_DAC_DATA_SEL_DMA;
		fpga_dac_core_datasel(priv, chans[i]->chan_id,
				      FPGA_DAC_DATA_SEL_DMA);
		priv->stream_res[i] = chans[i]->resolution;
	}
	fpga_dac_core_wr(priv->base, FPGA_DAC_REG_STATUS_UNF,
			 FPGA_DAC_STATUS_UNF);

	priv->stream_mask = mask;
	priv->stream_nb = nb_chans;
	priv->stream_first = chans[0];
	priv->stream_pass = false;
	priv->stream_on = true;

	return 0;
}

/**
 * @brief Stop the stream: the last pass is let finish (bounded), then the
 *        stream channels output zero (the core cannot hold the last code).
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle, or the DMA error.
 */
static int fpga_capi_dac_core_stream_disable(struct capi_dac_handle *handle)
{
	struct fpga_dac_core_priv *priv;
	uint32_t ch;
	int ret;

	if (!handle || !handle->extra)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->stream_on)
		return 0;

	ret = fpga_dac_core_dma_stop(priv);
	for (ch = 0U; ch < priv->num_channels; ch++)
		if (priv->stream_mask & (1U << ch))
			fpga_dac_core_datasel(priv, ch, FPGA_DAC_DATA_SEL_ZERO);

	priv->stream_on = false;
	priv->stream_mask = 0U;
	priv->stream_nb = 0U;
	priv->stream_first = NULL;
	priv->stream_pass = false;

	return ret;
}

/**
 * @brief Stream format: every scan is one DMA beat, channel n's code in
 *        bits [16n+15:16n], two's complement MSB-aligned to its resolution
 *        (as chan_write), little endian.
 *        Lanes of channels outside the stream are padding.
 * @param handle - DAC handle.
 * @param fmts - Out: formats of the stream channels, in stream order.
 * @param nb - In: room in fmts; out: number of stream channels.
 * @param scan_bytes - Out: beat size.
 * @return 0 on success, -EINVAL on bad arguments or without a stream,
 *         -ENOSPC if fmts is too small.
 */
static int fpga_capi_dac_core_stream_get_format(struct capi_dac_handle *handle,
		struct capi_stream_chan_format *fmts, uint32_t *nb,
		uint32_t *scan_bytes)
{
	struct fpga_dac_core_priv *priv;
	uint32_t ch, k = 0U;

	if (!handle || !handle->extra || !nb || !scan_bytes)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->stream_on)
		return -EINVAL;
	if (*nb < priv->stream_nb || !fmts) {
		*nb = priv->stream_nb;
		return -ENOSPC;
	}

	for (ch = 0U; ch < priv->num_channels; ch++) {
		if (!(priv->stream_mask & (1U << ch)))
			continue;
		fmts[k].offset = ch * 2U;
		/* MSB-aligned, as chan_write places a code. */
		fmts[k].storage_bits = 16U;
		fmts[k].real_bits = priv->stream_res[k];
		fmts[k].shift = (uint8_t)(16U - priv->stream_res[k]);
		fmts[k].is_signed = true;
		fmts[k].big_endian = false;
		k++;
	}
	*nb = k;
	*scan_bytes = ((priv->num_channels + 1U) / 2U) * 4U;

	return 0;
}

/**
 * @brief Wait for the last write_samples pass to end.
 * @param priv - Controller private data.
 * @param timeout_ms - Wait limit, CAPI_STREAM_WAIT_FOREVER for none.
 * @param waited - In/out: ms waited so far in this call.
 * @return true when the DMA is free.
 */
static bool fpga_dac_core_dma_wait(struct fpga_dac_core_priv *priv,
				   uint32_t timeout_ms, uint32_t *waited)
{
	if (!priv->stream_pass)
		return true;

	while (!capi_dma_chan_is_completed(priv->dma_chan)) {
		if (timeout_ms != CAPI_STREAM_WAIT_FOREVER &&
		    *waited >= timeout_ms)
			return false;
		capi_wait_ms(1U);
		(*waited)++;
	}

	return true;
}

/**
 * @brief Queue scans: copied into the DMA buffer, buf_beats scans per
 *        one-shot DMA pass. A pass starts once the previous one ended, so
 *        the link underflows between passes: that is not reported as
 *        -EPIPE (CAPI_DAC_UNDERRUN_EVT still reaches the callback).
 * @param handle - DAC handle.
 * @param buf - Scans, nb_scans * scan_bytes.
 * @param nb_scans - Number of scans, at most INT32_MAX.
 * @param timeout_ms - Wait for the DMA, ms; 0: start a pass only if the DMA
 *                     is free.
 * @return Scans queued, or -EINVAL on bad arguments or without a stream, or
 *         the DMA error.
 */
static int fpga_capi_dac_core_write_samples(struct capi_dac_handle *handle,
		const void *buf, uint32_t nb_scans, uint32_t timeout_ms)
{
	struct fpga_dac_core_priv *priv;
	const uint8_t *src = buf;
	uint32_t beat_bytes, done = 0U, n, waited = 0U;
	int ret;

	if (!handle || !handle->extra || !buf || nb_scans > INT32_MAX)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->stream_on)
		return -EINVAL;
	if (!priv->buf || !priv->buf_beats)
		return -ENOTSUP;

	beat_bytes = ((priv->num_channels + 1U) / 2U) * 4U;
	while (done < nb_scans) {
		if (!fpga_dac_core_dma_wait(priv, timeout_ms, &waited))
			break;

		n = nb_scans - done;
		if (n > priv->buf_beats)
			n = priv->buf_beats;
		memcpy(priv->buf, src + done * beat_bytes, n * beat_bytes);
		priv->len_beats = n;

		ret = fpga_dac_core_dma_start(priv, handle, priv->stream_first,
					      false);
		if (ret)
			return ret;
		priv->stream_pass = true;
		done += n;
	}

	return (int)done;
}

/**
 * @brief Core register read.
 * @param handle - DAC handle.
 * @param reg - Register byte offset.
 * @param val - Out: value.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_dac_core_reg_read(struct capi_dac_handle *handle,
				       uint32_t reg, uint32_t *val)
{
	return fpga_dac_core_reg_read(handle, reg, val);
}

/**
 * @brief Core register write.
 * @param handle - DAC handle.
 * @param reg - Register byte offset.
 * @param val - Value.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_dac_core_reg_write(struct capi_dac_handle *handle,
					uint32_t reg, uint32_t val)
{
	return fpga_dac_core_reg_write(handle, reg, val);
}

const struct capi_dac_ops fpga_capi_dac_core_ops = {
	.init = fpga_capi_dac_core_init,
	.deinit = fpga_capi_dac_core_deinit,
	.power_on = fpga_capi_dac_core_power_on,
	.power_off = fpga_capi_dac_core_power_off,
	.chan_init = fpga_capi_dac_core_chan_init,
	.chan_deinit = fpga_capi_dac_core_chan_deinit,
	.chan_set_calibscale = fpga_capi_dac_core_chan_set_calibscale,
	.chan_get_calibscale = fpga_capi_dac_core_chan_get_calibscale,
	.chan_write = fpga_capi_dac_core_chan_write,
	.chan_read = fpga_capi_dac_core_chan_read,
	.stream_enable = fpga_capi_dac_core_stream_enable,
	.stream_disable = fpga_capi_dac_core_stream_disable,
	.stream_get_format = fpga_capi_dac_core_stream_get_format,
	.write_samples = fpga_capi_dac_core_write_samples,
	.chan_set_calibration = fpga_capi_dac_core_chan_set_calibration,
	.chan_get_calibration = fpga_capi_dac_core_chan_get_calibration,
	.capi_dac_attach_callback = fpga_capi_dac_core_attach_callback,
	.get_samples_hz = fpga_capi_dac_core_get_samples_hz,
	.reg_read = fpga_capi_dac_core_reg_read,
	.reg_write = fpga_capi_dac_core_reg_write,
};
