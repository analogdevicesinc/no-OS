/*
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief CAPI ADC backend for the ADI AXI ADC common core.
 *
 * Follows drivers/axi_core/axi_adc_core:
 *   - init        : RSTN 0 -> MMCM_RSTN | RSTN, every channel
 *                   FORMAT_SIGNEXT | FORMAT_ENABLE | ENABLE, 100 ms, then
 *                   STATUS must be non-zero (axi_adc_init / _init_finish)
 *   - calibration : bias in CHAN_CNTRL_1[31:16], scale / phase in the
 *                   CHAN_CNTRL_2 IQ coefficients (axi_adc_set_calib_*)
 *   - PN monitor  : PN_SEL, clear CHAN_STATUS, wait, read (axi_adc_pn_mon)
 *
 * Sample capture uses the peer fpga_capi_dmac channel (DEV_TO_MEM), as the
 * no-OS projects do with axi_dmac_transfer_start.
 */

#include "fpga_capi_adc_core_priv.h"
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
static inline void fpga_adc_core_wr(uint32_t base, uint32_t reg, uint32_t val)
{
	CAPI_PLATFORM_IO_WRITE32(base + reg, val);
}

/**
 * @brief Read a 32-bit core register.
 * @param base - Base address of the core's register block.
 * @param reg - Register byte offset.
 * @return Register value.
 */
static inline uint32_t fpga_adc_core_rd(uint32_t base, uint32_t reg)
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
static void fpga_adc_core_update(uint32_t base, uint32_t reg, uint32_t mask,
				 uint32_t val)
{
	fpga_adc_core_wr(base, reg, (fpga_adc_core_rd(base,
				     reg) & ~mask) | (val & mask));
}

/**
 * @brief Index of a channel inside the core that holds it: channels from
 *        num_slave_channels on live on the slave core (axi_adc_core
 *        update_active_channels split).
 * @param priv - Controller private data.
 * @param ch - Channel index (0 .. num_channels - 1).
 * @return Channel index within its core.
 */
static uint32_t fpga_adc_core_chan_idx(const struct fpga_adc_core_priv *priv,
				       uint32_t ch)
{
	if (priv->slave_base && priv->num_slave_channels &&
	    ch >= priv->num_slave_channels)
		return ch - priv->num_slave_channels;

	return ch;
}

/**
 * @brief Register address of a channel register.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param reg0 - Register offset of channel 0 (FPGA_ADC_REG_CHAN_*(0)).
 * @return Absolute register address on the main or the slave core.
 */
static uint32_t fpga_adc_core_chan_addr(const struct fpga_adc_core_priv *priv,
					uint32_t ch, uint32_t reg0)
{
	uint32_t base = priv->base;

	if (priv->slave_base && priv->num_slave_channels &&
	    ch >= priv->num_slave_channels)
		base = priv->slave_base;

	return base + reg0 + fpga_adc_core_chan_idx(priv, ch) * 0x40U;
}

/**
 * @brief Read a channel register.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param reg0 - Register offset of channel 0.
 * @return Register value.
 */
static uint32_t fpga_adc_core_chan_rd(const struct fpga_adc_core_priv *priv,
				      uint32_t ch, uint32_t reg0)
{
	return CAPI_PLATFORM_IO_READ32(fpga_adc_core_chan_addr(priv, ch, reg0));
}

/**
 * @brief Write a channel register.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param reg0 - Register offset of channel 0.
 * @param val - Value to write.
 */
static void fpga_adc_core_chan_wr(const struct fpga_adc_core_priv *priv,
				  uint32_t ch,
				  uint32_t reg0, uint32_t val)
{
	CAPI_PLATFORM_IO_WRITE32(fpga_adc_core_chan_addr(priv, ch, reg0), val);
}

/**
 * @brief Read-modify-write a channel register.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param reg0 - Register offset of channel 0.
 * @param mask - Bits to replace.
 * @param val - New value of the masked bits.
 */
static void fpga_adc_core_chan_update(const struct fpga_adc_core_priv *priv,
				      uint32_t ch, uint32_t reg0, uint32_t mask,
				      uint32_t val)
{
	fpga_adc_core_chan_wr(priv, ch, reg0,
			      (fpga_adc_core_chan_rd(priv, ch, reg0) & ~mask) |
			      (val & mask));
}

/* --- helpers -------------------------------------------------------------- */

/**
 * @brief Resolve and check the private data of a channel handle.
 * @param handle - ADC channel handle.
 * @param priv - Controller private data.
 * @param cp - Channel private data.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_adc_core_chan_ctx(const struct capi_adc_chan_handle *handle,
				  struct fpga_adc_core_priv **priv,
				  struct fpga_adc_core_chan_priv **cp)
{
	if (!handle || !handle->adc_handle || !handle->adc_handle->extra ||
	    !handle->extra)
		return -EINVAL;

	*priv = handle->adc_handle->extra;
	*cp = handle->extra;

	if (handle->chan_id >= (*priv)->num_channels)
		return -EINVAL;

	return 0;
}

/**
 * @brief Program CHAN_CNTRL / CHAN_CNTRL_1 / CHAN_CNTRL_3 from the channel
 *        config, keeping IQCOR_ENB as it is.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param cfg - Channel config.
 * @return 0 on success, -ENOTSUP for a feature compiled out of the core.
 */
static int fpga_adc_core_chan_apply(struct fpga_adc_core_priv *priv,
				    uint32_t ch,
				    const struct fpga_adc_core_chan_config *cfg)
{
	uint32_t cntrl;

	if (cfg->offset_binary && (priv->config & FPGA_ADC_DATAFORMAT_DISABLE))
		return -ENOTSUP;
	if (cfg->dcfilt_enable && (priv->config & FPGA_ADC_DCFILTER_DISABLE))
		return -ENOTSUP;

	cntrl = FPGA_ADC_FORMAT_SIGNEXT | FPGA_ADC_FORMAT_ENABLE |
		FPGA_ADC_ENABLE;
	if (cfg->offset_binary)
		cntrl |= FPGA_ADC_FORMAT_TYPE;
	if (cfg->dcfilt_enable)
		cntrl |= FPGA_ADC_DCFILT_ENB;

	fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0),
				  ~FPGA_ADC_IQCOR_ENB, cntrl);
	fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_1(0), 0xFFFFU,
				  FPGA_ADC_DCFILT_COEFF(cfg->dcfilt_coeff));
	/* axi_adc_set_pnsel (ADC_PN_SEL) + adrv9002_conv ADC_DATA_SEL. */
	fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_3(0),
				  FPGA_ADC_PN_SEL(0xFU) | FPGA_ADC_DATA_SEL(0xFU),
				  FPGA_ADC_PN_SEL(cfg->pn_sel) |
				  FPGA_ADC_DATA_SEL(cfg->data_sel));

	return 0;
}

/**
 * @brief Program the IQ correction of a channel; IQCOR_ENB stays off at
 *        unity gain and zero phase so the data path is untouched.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param gain - Own-sample coefficient (Q1.14, 0x4000 = 1.0).
 * @param phase - Partner-sample coefficient (Q1.14).
 * @return 0 on success, -ENOTSUP when IQ correction is compiled out.
 */
static int fpga_adc_core_iqcor_set(struct fpga_adc_core_priv *priv, uint32_t ch,
				   uint16_t gain, uint16_t phase)
{
	bool enb = (gain != FPGA_ADC_IQCOR_UNITY) || (phase != 0U);

	if (enb && (priv->config & FPGA_ADC_IQCORRECTION_DISABLE))
		return -ENOTSUP;
	if (phase && (priv->config & FPGA_ADC_SCALECORRECTION_ONLY))
		return -ENOTSUP;

	fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_2(0),
			      FPGA_ADC_IQCOR_PACK(fpga_adc_core_chan_idx(priv, ch), gain, phase));
	fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0),
				  FPGA_ADC_IQCOR_ENB, enb ? FPGA_ADC_IQCOR_ENB : 0U);

	return 0;
}

/**
 * @brief Channel enable mask read from CHAN_CNTRL.ENABLE.
 * @param priv - Controller private data.
 * @return Bit n set when channel n is enabled.
 */
static uint32_t fpga_adc_core_enabled_mask(const struct fpga_adc_core_priv
		*priv)
{
	uint32_t ch, mask = 0U;

	for (ch = 0; ch < priv->num_channels; ch++)
		if (fpga_adc_core_chan_rd(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0)) &
		    FPGA_ADC_ENABLE)
			mask |= 1U << ch;

	return mask;
}

/**
 * @brief Bytes per frame (one sample time) in memory.
 * @note Unpacked: every channel's slot, rounded up to whole 32-bit words
 *       (16-bit default = ((n + 1) / 2) * 4). Packed (util_cpack): the
 *       enabled channels back to back.
 * @param priv - Controller private data.
 * @return Frame size in bytes; 0 when packed and no channel is enabled.
 */
static uint32_t fpga_adc_core_beat_bytes(const struct fpga_adc_core_priv *priv)
{
	uint32_t n = priv->num_channels;

	if (priv->packed)
		return (uint32_t)__builtin_popcount(fpga_adc_core_enabled_mask(priv)) *
		       priv->sample_bytes;

	return ((n * priv->sample_bytes + 3U) / 4U) * 4U;
}

/**
 * @brief Byte offset of a channel's slot inside a frame.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param off - Offset in bytes.
 * @return 0 on success, -EINVAL if packed and the channel is disabled.
 */
static int fpga_adc_core_slot(const struct fpga_adc_core_priv *priv,
			      uint32_t ch,
			      uint32_t *off)
{
	uint32_t mask;

	if (!priv->packed) {
		*off = ch * priv->sample_bytes;
		return 0;
	}

	mask = fpga_adc_core_enabled_mask(priv);
	if (!(mask & (1U << ch)))
		return -EINVAL;
	*off = (uint32_t)__builtin_popcount(mask & ((1U << ch) - 1U)) *
	       priv->sample_bytes;

	return 0;
}

/**
 * @brief Extract one channel's sign-extended sample from a buffer.
 * @param priv - Controller private data.
 * @param buf - Capture buffer.
 * @param frame - Sample time index.
 * @param ch - Channel index.
 * @param val - Sample, sign-extended to 32 bit.
 * @return 0 on success, -EINVAL if packed and the channel is disabled.
 */
static int fpga_adc_core_sample(const struct fpga_adc_core_priv *priv,
				const void *buf,
				uint32_t frame, uint32_t ch, int32_t *val)
{
	const uint8_t *p;
	uint32_t off;
	int ret;

	ret = fpga_adc_core_slot(priv, ch, &off);
	if (ret)
		return ret;

	p = (const uint8_t *)buf + frame * fpga_adc_core_beat_bytes(priv) + off;
	if (priv->sample_bytes == 4U)
		*val = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
				 ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
	else
		*val = (int32_t)(int16_t)((uint16_t)p[0] |
					  ((uint16_t)p[1] << 8));

	return 0;
}

/**
 * @brief The channel's last whole sample in the FPGA_ADC_READ_BEATS bounce
 *        buffer (the oldest frames may predate the request).
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @param val - Sample.
 * @return 0 on success, -EINVAL if no frame fits or the channel is disabled.
 */
static int fpga_adc_core_last_sample(const struct fpga_adc_core_priv *priv,
				     uint32_t ch,
				     int32_t *val)
{
	uint32_t fb = fpga_adc_core_beat_bytes(priv);

	if (!fb || fb > FPGA_ADC_READ_BEATS * 4U)
		return -EINVAL;

	return fpga_adc_core_sample(priv, priv->read_buf,
				    FPGA_ADC_READ_BEATS * 4U / fb - 1U, ch, val);
}

/**
 * @brief DMA completion: deliver DATA_RDY for the capture in progress.
 * @param event - DMA event (unused).
 * @param ctx - ADC controller handle.
 */
static void fpga_adc_core_dma_done(uint32_t event, void *ctx)
{
	struct capi_adc_handle *h = ctx;
	struct fpga_adc_core_priv *priv = h->extra;
	struct capi_adc_chan_handle *ch = priv->busy_chan;

	(void)event;

	if (priv->cap_busy) {
		priv->cap_busy = false;
		priv->cap_done = true;
		return;
	}
	if (!ch)
		return;

	priv->busy_chan = NULL;

	if (priv->async_read) {
		priv->async_read = false;
		(void)fpga_adc_core_last_sample(priv, ch->chan_id,
						(int32_t *)priv->async_data);
	}

	if (ch->callback)
		ch->callback(CAPI_ADC_EVENT_DATA_RDY, ch->callback_arg, 0);
}

/**
 * @brief Start a DEV_TO_MEM capture of len bytes into buf.
 * @param h - ADC controller handle.
 * @param ch - Channel the capture is for.
 * @param buf - Destination, 64-byte aligned.
 * @param len - Length in bytes, whole beats.
 * @param async - True to return before the capture is done (DMAC IRQ).
 * @return 0 on success, negative errno on failure.
 */
static int fpga_adc_core_dma_capture(struct capi_adc_handle *h,
				     struct capi_adc_chan_handle *ch, void *buf,
				     uint32_t len, bool async)
{
	struct fpga_adc_core_priv *priv = h->extra;
	struct capi_dma_transfer *xfer = &priv->xfer;
	uint32_t fb = fpga_adc_core_beat_bytes(priv);
	uint32_t waited;
	int ret;

	if (!priv->dma_chan)
		return -ENOTSUP;
	if (priv->busy_chan || priv->cap_busy)
		return -EBUSY;
	/* Packed frames need not divide the buffer: whole bus words only. */
	if (!buf || !len || (len % 4U) || !fb ||
	    (!priv->packed && (len % fb)))
		return -EINVAL;

	memset(xfer, 0, sizeof(*xfer));
	xfer->dst = (capi_dma_glbl_addr_t)buf;
	xfer->length = len;
	xfer->xfer_type = CAPI_DMA_DEV_TO_MEM;
	xfer->src_inc = CAPI_DMA_NO_INCREMENT;
	xfer->dst_inc = CAPI_DMA_WORD_INCREMENT;
	xfer->src_size = CAPI_DMA_XFER_SIZE_4_BYTES;
	xfer->dst_size = CAPI_DMA_XFER_SIZE_4_BYTES;

	ret = capi_dma_config_xfer(priv->dma_chan, xfer);
	if (ret)
		return ret;

	ret = capi_dma_register_complete_callback(priv->dma_chan,
			async ? fpga_adc_core_dma_done : NULL, h);
	if (ret)
		return ret;

	if (ch)
		priv->busy_chan = ch;
	else
		priv->cap_busy = true;
	ret = capi_dma_xfer_start(priv->dma_chan);
	if (!ret && !async) {
		/* xfer_start returns once submitted; a blocking read waits. */
		for (waited = 0U; waited < FPGA_ADC_DMA_TIMEOUT_US &&
		     !capi_dma_chan_is_completed(priv->dma_chan); waited++)
			capi_wait_us(1U);
		if (!capi_dma_chan_is_completed(priv->dma_chan)) {
			(void)capi_dma_xfer_abort(priv->dma_chan);
			ret = -ETIMEDOUT;
		}
	}
	if (ret) {
		priv->busy_chan = NULL;
		priv->cap_busy = false;
		priv->async_read = false;
	}
	if (!async)
		priv->busy_chan = NULL;

	return ret;
}

/**
 * @brief Measure the interface clock into priv->clock_hz.
 * @note axi_adc_init_finish: CLK_FREQ (kHz, 16.16) times CLK_RATIO.
 * @param priv - Controller private data.
 */
static void fpga_adc_core_measure(struct fpga_adc_core_priv *priv)
{
	priv->clock_hz = ((uint64_t)fpga_adc_core_rd(priv->base,
			  FPGA_ADC_REG_CLK_FREQ) *
			  fpga_adc_core_rd(priv->base, FPGA_ADC_REG_CLK_RATIO) *
			  390625U) >> 8;
}

/**
 * @brief Check STATUS and measure the interface clock.
 * @note axi_adc_init_finish (STATUS, CLK_FREQ * CLK_RATIO).
 * @param priv - Controller private data.
 * @return 0 on success, -EIO if STATUS reads 0 (no interface clock).
 */
static int fpga_adc_core_finish(struct fpga_adc_core_priv *priv)
{
	if (!fpga_adc_core_rd(priv->base, FPGA_ADC_REG_STATUS))
		return -EIO;
	fpga_adc_core_measure(priv);

	return 0;
}

/**
 * @brief Reset the core, release it, enable every channel and settle.
 * @note axi_adc_init up to axi_adc_init_finish: RSTN 0, MMCM_RSTN | RSTN,
 *       CHAN_CNTRL = FORMAT_SIGNEXT | FORMAT_ENABLE | ENABLE, 100 ms.
 * @param priv - Controller private data.
 */
static void fpga_adc_core_start(struct fpga_adc_core_priv *priv)
{
	uint32_t ch;

	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_RSTN, 0U);
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_RSTN,
			 FPGA_ADC_MMCM_RSTN | FPGA_ADC_RSTN);
	for (ch = 0; ch < priv->num_channels; ch++)
		fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0),
				      FPGA_ADC_FORMAT_SIGNEXT | FPGA_ADC_FORMAT_ENABLE |
				      FPGA_ADC_ENABLE);

	capi_wait_ms(FPGA_ADC_RESET_SETTLE_MS);
}

/* --- ops ------------------------------------------------------------------ */

/**
 * @brief Initialize the ADC core.
 * @note AXI ADC: axi_adc_init sequence (reset, enable every channel with
 *       sign extension, 100 ms, STATUS check); reads CONFIG. With
 *       defer_reset_release only axi_adc_init_begin (CONFIG read, no
 *       register write): fpga_adc_core_init_finish() does the rest.
 * @param handle - Pointer to the CAPI handle; allocated if *handle is NULL.
 * @param config - CAPI config; identifier = base, extra = fpga_adc_core_config.
 * @return 0 on success, or:
 *         -EINVAL   bad arguments
 *         -ENOMEM   allocation failed
 *         -EIO      STATUS reads 0 after reset release (no interface clock)
 */
static int fpga_capi_adc_core_init(struct capi_adc_handle **handle,
				   const struct capi_adc_config *config)
{
	const struct fpga_adc_core_config *extra;
	struct capi_adc_handle *h;
	struct fpga_adc_core_priv *priv;
	bool alloc;
	int ret;

	if (!handle || !config || !config->identifier || !config->extra)
		return -EINVAL;

	extra = config->extra;
	if (!extra->num_channels ||
	    extra->num_channels > FPGA_ADC_MAX_CHANNELS)
		return -EINVAL;
	if (extra->sample_bits && extra->sample_bits != 16U &&
	    extra->sample_bits != 32U)
		return -EINVAL;
	if (extra->slave_base && extra->num_slave_channels >= extra->num_channels)
		return -EINVAL;

	alloc = (*handle == NULL);
	if (alloc) {
		h = capi_calloc(1, sizeof(*h));
		if (!h)
			return -ENOMEM;
		priv = capi_calloc(1, sizeof(*priv));
		if (!priv) {
			capi_free(h);
			return -ENOMEM;
		}
	} else {
		/* User memory: the handle carries the private storage
		 * (CAPI_ADC_HANDLE_FPGA_INIT). */
		h = *handle;
		if (!h->extra)
			return -EINVAL;
		priv = h->extra;
		memset(priv, 0, sizeof(*priv));
	}

	priv->base = config->identifier;
	priv->num_channels = extra->num_channels;
	priv->dma_chan = extra->dma_chan;
	priv->read_buf = extra->read_buf;
	priv->slave_base = extra->slave_base;
	priv->num_slave_channels = extra->slave_base ?
				   extra->num_slave_channels : 0U;
	priv->sample_bytes = (extra->sample_bits == 32U) ? 4U : 2U;
	priv->packed = extra->packed;
	priv->config = fpga_adc_core_rd(priv->base, FPGA_ADC_REG_CONFIG);

	/* axi_adc_init_begin touches no register: the caller finishes. */
	if (!extra->defer_reset_release) {
		fpga_adc_core_start(priv);
		ret = fpga_adc_core_finish(priv);
		if (ret) {
			if (alloc) {
				capi_free(priv);
				capi_free(h);
			}
			return ret;
		}
	}

	h->init_allocated = alloc;
	h->adc_ops = config->adc_ops ? config->adc_ops : &fpga_capi_adc_core_ops;
	h->extra = priv;
	*handle = h;

	return 0;
}

/**
 * @brief Deinitialize the ADC: stop a capture; the core is left as it is.
 * @param handle - ADC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_adc_core_deinit(struct capi_adc_handle *handle)
{
	struct fpga_adc_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;

	priv = handle->extra;
	if (priv->dma_chan) {
		if (priv->busy_chan || priv->cap_busy)
			(void)capi_dma_xfer_abort(priv->dma_chan);
		if (priv->dma_chan->xfer == &priv->xfer)
			priv->dma_chan->xfer = NULL;
	}
	/* axi_adc_remove only frees: the core keeps running. */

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
 * @param handle - ADC handle.
 * @return 0 on success, -EINVAL on a bad handle, -EIO if STATUS stays 0.
 */
static int fpga_capi_adc_core_power_on(struct capi_adc_handle *handle)
{
	struct fpga_adc_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;

	priv = handle->extra;
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_RSTN,
			 FPGA_ADC_MMCM_RSTN | FPGA_ADC_RSTN);
	capi_wait_ms(FPGA_ADC_RESET_SETTLE_MS);

	return fpga_adc_core_rd(priv->base, FPGA_ADC_REG_STATUS) ? 0 : -EIO;
}

/**
 * @brief Hold the core in reset (no samples reach the DMAC).
 * @param handle - ADC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_adc_core_power_off(struct capi_adc_handle *handle)
{
	struct fpga_adc_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;

	priv = handle->extra;
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_RSTN, 0U);

	return 0;
}

/**
 * @brief Report whether the core is out of reset.
 * @param handle - ADC handle.
 * @param is_on - True when RSTN is released.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_adc_core_is_power_on(struct capi_adc_handle *handle,
		bool *is_on)
{
	struct fpga_adc_core_priv *priv;

	if (!handle || !handle->extra || !is_on)
		return -EINVAL;

	priv = handle->extra;
	*is_on = (fpga_adc_core_rd(priv->base, FPGA_ADC_REG_RSTN) &
		  FPGA_ADC_RSTN) != 0U;

	return 0;
}

/**
 * @brief Channels the stream is allowed to touch: refuse a change while the
 *        channel is in a stream.
 * @param priv - Controller private data.
 * @param ch - Channel index.
 * @return true while a stream is on and holds the channel.
 */
static bool fpga_adc_core_chan_streaming(const struct fpga_adc_core_priv *priv,
		uint32_t ch)
{
	return priv->stream_on && (priv->stream_mask & (1U << ch));
}

/**
 * @brief Initialize a channel: enable it with the extra config, no
 *        calibration bias, unity calibration scale, IQ correction off.
 * @note The codes are the core's sign-extended samples (FORMAT_SIGNEXT):
 *       two's complement, resolution bits (config->resolution, or the
 *       storage slot width when 0), is_signed.
 * @param handle - Pointer to the channel handle; allocated if NULL.
 * @param config - Channel config; extra = fpga_adc_core_chan_config or NULL.
 * @return 0 on success, or:
 *         -EINVAL   bad arguments, channel index or resolution
 *         -ENOMEM   allocation failed
 *         -ENOTSUP  a requested feature is compiled out of the core
 */
static int fpga_capi_adc_core_chan_init(struct capi_adc_chan_handle **handle,
					const struct capi_adc_chan_config *config)
{
	struct capi_adc_chan_handle *ch;
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint8_t res;
	bool alloc;
	int ret;

	if (!handle || !config || !config->adc_handle ||
	    !config->adc_handle->extra)
		return -EINVAL;

	priv = config->adc_handle->extra;
	if (config->chan_id >= priv->num_channels)
		return -EINVAL;
	res = config->resolution ? config->resolution :
	      (uint8_t)(priv->sample_bytes * 8U);
	if (res > priv->sample_bytes * 8U)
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
		 * (CAPI_ADC_CHAN_HANDLE_FPGA_INIT). */
		ch = *handle;
		if (!ch->extra)
			return -EINVAL;
		cp = ch->extra;
		memset(cp, 0, sizeof(*cp));
	}
	if (config->extra)
		cp->cfg = *(const struct fpga_adc_core_chan_config *)config->extra;
	else
		cp->cfg.pn_sel = FPGA_ADC_PN9;

	ret = fpga_adc_core_chan_apply(priv, config->chan_id, &cp->cfg);
	if (!ret)
		ret = fpga_adc_core_iqcor_set(priv, config->chan_id,
					      FPGA_ADC_IQCOR_UNITY, 0U);
	if (!ret)
		fpga_adc_core_chan_update(priv, config->chan_id,
					  FPGA_ADC_REG_CHAN_CNTRL_1(0),
					  0xFFFF0000U, FPGA_ADC_DCFILT_OFFSET(0U));
	if (ret) {
		if (alloc) {
			capi_free(cp);
			capi_free(ch);
		}
		return ret;
	}

	cp->alloc = alloc;
	priv->chan_mask |= 1U << config->chan_id;
	ch->adc_handle = config->adc_handle;
	ch->chan_id = config->chan_id;
	ch->resolution = res;
	ch->is_signed = true;
	ch->extra = cp;
	*handle = ch;

	return 0;
}

/**
 * @brief Deinitialize a channel: disable it and restore the defaults
 *        (no bias, unity scale, IQ correction off).
 * @param handle - Channel handle.
 * @return 0 on success, -EINVAL on a bad handle, -EBUSY while it is being
 *         captured or is in a stream.
 */
static int fpga_capi_adc_core_chan_deinit(struct capi_adc_chan_handle *handle)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint32_t ch;
	int ret;

	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	ch = handle->chan_id;
	if (priv->busy_chan == handle || fpga_adc_core_chan_streaming(priv, ch))
		return -EBUSY;

	fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0), 0U);
	fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_1(0), 0U);
	fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_2(0),
			      FPGA_ADC_IQCOR_PACK(fpga_adc_core_chan_idx(priv, ch),
					      FPGA_ADC_IQCOR_UNITY, 0U));
	fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_3(0), 0U);
	priv->chan_mask &= ~(1U << ch);

	/* User-supplied channel handles keep their private storage. */
	if (cp->alloc) {
		handle->extra = NULL;
		capi_free(cp);
		capi_free(handle);
	}

	return 0;
}

/**
 * @brief Set the calibration bias: the DC filter offset (ad_dcfilter adds it
 *        to every sample, whether or not the filter itself is enabled).
 * @param handle - Channel handle.
 * @param bias - Bias in codes, clamped to the 16-bit field.
 * @return 0 on success, -EINVAL on a bad handle or a non-zero bias on a core
 *         built without the DC filter, -EBUSY while the channel streams.
 */
static int fpga_capi_adc_core_chan_set_calibbias(struct capi_adc_chan_handle
		*handle, int32_t bias)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (fpga_adc_core_chan_streaming(priv, handle->chan_id))
		return -EBUSY;
	if (bias && (priv->config & FPGA_ADC_DCFILTER_DISABLE))
		return -EINVAL;
	if (bias > INT16_MAX)
		bias = INT16_MAX;
	if (bias < INT16_MIN)
		bias = INT16_MIN;

	fpga_adc_core_chan_update(priv, handle->chan_id,
				  FPGA_ADC_REG_CHAN_CNTRL_1(0), 0xFFFF0000U,
				  FPGA_ADC_DCFILT_OFFSET((uint16_t)(int16_t)bias));

	return 0;
}

/**
 * @brief Get the calibration bias (DC filter offset, sign-extended).
 * @param handle - Channel handle.
 * @param bias - Bias in codes.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_adc_core_chan_get_calibbias(struct capi_adc_chan_handle
		*handle, int32_t *bias)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if (!bias)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	*bias = (int16_t)FPGA_ADC_TO_DCFILT_OFFSET(fpga_adc_core_chan_rd(priv,
			handle->chan_id, FPGA_ADC_REG_CHAN_CNTRL_1(0)));

	return 0;
}

/* Largest micro fraction that rounds below 2^14 in Q1.14. */
#define FPGA_ADC_IQCOR_FRAC_MAX	999969

/**
 * @brief Convert a contract scale to the Q1.14 IQ coefficient.
 * @param scale - Scale, any capi_value type, in (-2, 2).
 * @param coeff - Coefficient.
 * @return 0 on success, -EINVAL for an invalid or out-of-range scale.
 */
static int fpga_adc_core_scale_to_coeff(const struct capi_value *scale,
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
	if (val2 > FPGA_ADC_IQCOR_FRAC_MAX)
		val2 = FPGA_ADC_IQCOR_FRAC_MAX;
	if (!val && micro < 0)
		val2 = -val2;

	return fpga_adc_core_iqcor_from_micro(val, val2, coeff);
}

/**
 * @brief Convert a Q1.14 IQ coefficient to a contract scale (int + micro).
 * @param coeff - Coefficient.
 * @param scale - Scale.
 */
static void fpga_adc_core_coeff_to_scale(uint16_t coeff,
		struct capi_value *scale)
{
	scale->type = CAPI_VALUE_INT_PLUS_MICRO;
	fpga_adc_core_iqcor_to_micro(coeff, &scale->val, &scale->val2);
}

/**
 * @brief Set the calibration scale: the IQ correction own-sample
 *        coefficient (Q1.14; ad_iqcor), the partner coefficient kept.
 * @param handle - Channel handle.
 * @param scale - Factor, 1 for none, in (-2, 2); rounded to 2^-14.
 * @return 0 on success, -EINVAL for a scale out of range or other than 1
 *         on a core built without IQ correction, -EBUSY while the channel
 *         streams.
 */
static int fpga_capi_adc_core_chan_set_calibscale(struct capi_adc_chan_handle
		*handle, const struct capi_value *scale)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint16_t coeff;
	int ret;

	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (fpga_adc_core_chan_streaming(priv, handle->chan_id))
		return -EBUSY;
	ret = fpga_adc_core_scale_to_coeff(scale, &coeff);
	if (ret)
		return ret;

	ret = fpga_adc_core_iqcor_set(priv, handle->chan_id, coeff, cp->phase);

	return ret == -ENOTSUP ? -EINVAL : ret;
}

/**
 * @brief Get the calibration scale (IQ correction own-sample coefficient).
 * @param handle - Channel handle.
 * @param scale - Factor, CAPI_VALUE_INT_PLUS_MICRO.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_adc_core_chan_get_calibscale(struct capi_adc_chan_handle
		*handle, struct capi_value *scale)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if (!scale)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	fpga_adc_core_coeff_to_scale(FPGA_ADC_IQCOR_GAIN(
					     fpga_adc_core_chan_idx(priv, handle->chan_id),
					     fpga_adc_core_chan_rd(priv, handle->chan_id,
							     FPGA_ADC_REG_CHAN_CNTRL_2(0))), scale);

	return 0;
}

/**
 * @brief Read one code: capture FPGA_ADC_READ_BEATS beats and return the
 *        channel's last one (the oldest beats may predate the request).
 * @param handle - Channel handle.
 * @param data - The code, sign-extended.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP without a DMA
 *         channel or read buffer, -EBUSY while another capture or a stream
 *         runs, or the DMA error.
 */
static int fpga_capi_adc_core_chan_read(struct capi_adc_chan_handle *handle,
					int32_t *data)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if (!data)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (!priv->read_buf)
		return -ENOTSUP;
	if (priv->stream_on)
		return -EBUSY;

	ret = fpga_adc_core_dma_capture(handle->adc_handle, handle, priv->read_buf,
					FPGA_ADC_READ_BEATS * 4U, false);
	if (ret)
		return ret;

	return fpga_adc_core_last_sample(priv, handle->chan_id, data);
}

/**
 * @brief Read one code asynchronously; callback gets
 *        CAPI_ADC_EVENT_DATA_RDY once *data (an int32_t) holds it.
 * @note With a polled peer DMA channel the capture completes (and the
 *       callback runs) before this returns.
 * @param handle - Channel handle.
 * @param callback - Completion callback, required.
 * @param data - int32_t *, the sign-extended code.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP without a DMA
 *         channel or read buffer, -EBUSY while another capture or a stream
 *         runs, or the DMA error.
 */
static int fpga_capi_adc_core_chan_read_async(struct capi_adc_chan_handle
		*handle,
		capi_adc_callback_t callback,
		void *data)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if (!data || !callback)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (!priv->read_buf || !priv->dma_chan)
		return -ENOTSUP;
	if (priv->busy_chan || priv->stream_on)
		return -EBUSY;

	handle->callback = callback;
	handle->data = data;
	priv->async_data = data;
	priv->async_read = true;

	return fpga_adc_core_dma_capture(handle->adc_handle, handle, priv->read_buf,
					 FPGA_ADC_READ_BEATS * 4U, true);
}

/**
 * @brief Set a channel's calibbias, calibscale and phase (the IQ partner
 *        coefficient, raw Q1.14 in the low 16 bits) at once.
 * @param handle - Channel handle.
 * @param cal - Calibration.
 * @return 0 on success, -EINVAL on bad arguments or a calibration the core
 *         cannot apply, -EBUSY while the channel streams.
 */
static int fpga_capi_adc_core_chan_set_calibration(const struct
		capi_adc_chan_handle
		*handle, struct capi_adc_chan_calibration *cal)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint16_t coeff;
	int ret;

	if (!cal || cal->phase > 0xFFFFU)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	if (fpga_adc_core_chan_streaming(priv, handle->chan_id))
		return -EBUSY;
	if (cal->calibbias && (priv->config & FPGA_ADC_DCFILTER_DISABLE))
		return -EINVAL;
	ret = fpga_adc_core_scale_to_coeff(&cal->calibscale, &coeff);
	if (ret)
		return ret;

	ret = fpga_adc_core_iqcor_set(priv, handle->chan_id, coeff,
				      (uint16_t)cal->phase);
	if (ret)
		return ret == -ENOTSUP ? -EINVAL : ret;
	cp->phase = (uint16_t)cal->phase;

	return fpga_capi_adc_core_chan_set_calibbias(
		       (struct capi_adc_chan_handle *)handle, cal->calibbias);
}

/**
 * @brief Read a channel's calibbias, calibscale and phase back from the
 *        core (phase: the raw Q1.14 partner coefficient).
 * @param handle - Channel handle.
 * @param cal - Calibration read from the core.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_adc_core_chan_get_calibration(const struct
		capi_adc_chan_handle
		*handle, struct capi_adc_chan_calibration *cal)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint32_t reg, idx;
	int ret;

	if (!cal)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	idx = fpga_adc_core_chan_idx(priv, handle->chan_id);
	reg = fpga_adc_core_chan_rd(priv, handle->chan_id,
				    FPGA_ADC_REG_CHAN_CNTRL_2(0));
	fpga_adc_core_coeff_to_scale(FPGA_ADC_IQCOR_GAIN(idx, reg),
				     &cal->calibscale);
	cal->phase = FPGA_ADC_IQCOR_PHASE(idx, reg);
	cal->calibbias = (int16_t)FPGA_ADC_TO_DCFILT_OFFSET(fpga_adc_core_chan_rd(
				 priv, handle->chan_id,
				 FPGA_ADC_REG_CHAN_CNTRL_1(0)));

	return 0;
}

/**
 * @brief Sample rate of the ADC: the interface clock the core measured
 *        (CLK_FREQ * CLK_RATIO, axi_adc_init_finish), one scan per clock.
 * @param handle - ADC handle.
 * @param hz - Rate in Hz, CAPI_VALUE_INT.
 * @return 0 on success, -EINVAL on bad arguments or before the clock is
 *         measured, -ERANGE above INT32_MAX Hz.
 */
static int fpga_capi_adc_core_get_samples_hz(struct capi_adc_handle *handle,
		struct capi_value *hz)
{
	struct fpga_adc_core_priv *priv;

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
 * @brief Write CHAN_CNTRL.ENABLE for every channel from a mask.
 * @param priv - Controller private data.
 * @param mask - Bit n enables channel n.
 */
static void fpga_adc_core_set_enables(struct fpga_adc_core_priv *priv,
				      uint32_t mask)
{
	uint32_t ch;

	for (ch = 0; ch < priv->num_channels; ch++)
		fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0),
					  FPGA_ADC_ENABLE,
					  (mask & (1U << ch)) ? FPGA_ADC_ENABLE : 0U);
}

/**
 * @brief Start a stream: enable exactly the stream's channels in
 *        CHAN_CNTRL (what util_cpack packs), the others off.
 * @note The channels must be given in ascending order: the core and
 *       util_cpack place them in channel order.
 * @param handle - ADC handle.
 * @param chans - The stream's channels, ascending, each once.
 * @param nb_chans - Number of channels.
 * @return 0 on success, -EINVAL on bad arguments or order, -ENOTSUP without
 *         a DMA channel, -EBUSY while a single-code capture runs.
 */
static int fpga_capi_adc_core_stream_enable(struct capi_adc_handle *handle,
		struct capi_adc_chan_handle **chans, uint32_t nb_chans)
{
	struct fpga_adc_core_priv *priv;
	uint32_t i, mask = 0U;
	int last = -1;

	if (!handle || !handle->extra || !chans || !nb_chans)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->dma_chan)
		return -ENOTSUP;
	if (priv->busy_chan || priv->cap_busy)
		return -EBUSY;
	if (nb_chans > priv->num_channels)
		return -EINVAL;

	for (i = 0; i < nb_chans; i++) {
		if (!chans[i] || chans[i]->adc_handle != handle ||
		    (int)chans[i]->chan_id <= last)
			return -EINVAL;
		last = (int)chans[i]->chan_id;
		mask |= 1U << chans[i]->chan_id;
		priv->stream_res[i] = chans[i]->resolution;
	}

	fpga_adc_core_set_enables(priv, mask);
	priv->stream_mask = mask;
	priv->stream_nb = nb_chans;
	priv->stream_on = true;

	return 0;
}

/**
 * @brief Stop the stream: abort a capture in progress and re-enable the
 *        channels initialized.
 * @param handle - ADC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
static int fpga_capi_adc_core_stream_disable(struct capi_adc_handle *handle)
{
	struct fpga_adc_core_priv *priv;

	if (!handle || !handle->extra)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->stream_on)
		return 0;

	if (priv->cap_busy) {
		priv->cap_busy = false;
		(void)capi_dma_xfer_abort(priv->dma_chan);
	}
	fpga_adc_core_set_enables(priv, priv->chan_mask);
	priv->stream_on = false;
	priv->stream_mask = 0U;
	priv->stream_nb = 0U;

	return 0;
}

/**
 * @brief Format of a scan in read_samples' buffer: the frame layout (see the
 *        file description), little endian, sign-extended slots.
 * @param handle - ADC handle.
 * @param fmts - Format of each stream channel, in stream order.
 * @param nb - In: room in fmts; out: number of stream channels.
 * @param scan_bytes - Frame size in bytes.
 * @return 0 on success, -EINVAL on bad arguments or without a stream,
 *         -ENOSPC if fmts is too small.
 */
static int fpga_capi_adc_core_stream_get_format(struct capi_adc_handle
		*handle, struct capi_stream_chan_format *fmts, uint32_t *nb,
		uint32_t *scan_bytes)
{
	struct fpga_adc_core_priv *priv;
	uint32_t ch, k = 0U, off;

	if (!handle || !handle->extra || !nb || !scan_bytes)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->stream_on)
		return -EINVAL;
	if (*nb < priv->stream_nb || !fmts) {
		*nb = priv->stream_nb;
		return -ENOSPC;
	}

	for (ch = 0; ch < priv->num_channels; ch++) {
		if (!(priv->stream_mask & (1U << ch)))
			continue;
		if (fpga_adc_core_slot(priv, ch, &off))
			return -EINVAL;
		fmts[k].offset = (uint16_t)off;
		fmts[k].storage_bits = (uint8_t)(priv->sample_bytes * 8U);
		fmts[k].real_bits = priv->stream_res[k];
		fmts[k].shift = 0U;
		fmts[k].is_signed = true;
		fmts[k].big_endian = false;
		k++;
	}
	*nb = k;
	*scan_bytes = fpga_adc_core_beat_bytes(priv);

	return 0;
}

/**
 * @brief Read nb_scans scans of the stream into buf with one DMA capture.
 * @note The AXI DMAC captures a block per call: scans are consecutive
 *       inside a call, but the core keeps converting between calls and
 *       those scans are not kept (no -EOVERFLOW is reported for them).
 *       buf must be 64-byte aligned and nb_scans * scan_bytes a multiple
 *       of 4. timeout_ms 0 returns 0 scans without capturing.
 * @param handle - ADC handle.
 * @param buf - Destination.
 * @param nb_scans - Number of scans.
 * @param timeout_ms - Wait limit; CAPI_STREAM_WAIT_FOREVER waits for all.
 * @return Number of scans read (nb_scans, or 0 on timeout), -EINVAL on bad
 *         arguments or without a stream, or the DMA error.
 */
static int fpga_capi_adc_core_read_samples(struct capi_adc_handle *handle,
		void *buf, uint32_t nb_scans, uint32_t timeout_ms)
{
	struct fpga_adc_core_priv *priv;
	uint64_t bytes, us;
	uint32_t fb;
	int ret;

	if (!handle || !handle->extra || !buf || nb_scans > INT32_MAX)
		return -EINVAL;
	priv = handle->extra;
	if (!priv->stream_on || ((uintptr_t)buf % 64U))
		return -EINVAL;
	if (!nb_scans || !timeout_ms)
		return 0;

	fb = fpga_adc_core_beat_bytes(priv);
	bytes = (uint64_t)nb_scans * fb;
	if (!fb || bytes > UINT32_MAX || (bytes % 4U))
		return -EINVAL;

	priv->cap_done = false;
	priv->async_read = false;
	ret = fpga_adc_core_dma_capture(handle, NULL, buf, (uint32_t)bytes,
					true);
	if (ret)
		return ret;

	/* IRQ mode completes from the ISR; is_completed finishes a polled one. */
	for (us = 0; !capi_dma_chan_is_completed(priv->dma_chan) ||
	     !priv->cap_done; us++) {
		if (timeout_ms != CAPI_STREAM_WAIT_FOREVER &&
		    us >= (uint64_t)timeout_ms * 1000U) {
			priv->cap_busy = false;
			(void)capi_dma_xfer_abort(priv->dma_chan);
			return 0;
		}
		capi_wait_us(1U);
	}

	return (int)nb_scans;
}

/**
 * @brief Read a core register (debug access).
 * @param handle - ADC handle.
 * @param reg - Register byte offset.
 * @param val - Value read.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_adc_core_reg_read(struct capi_adc_handle *handle,
				       uint32_t reg, uint32_t *val)
{
	return fpga_adc_core_reg_read(handle, reg, val);
}

/**
 * @brief Write a core register (debug access).
 * @param handle - ADC handle.
 * @param reg - Register byte offset.
 * @param val - Value to write.
 * @return 0 on success, -EINVAL on bad arguments.
 */
static int fpga_capi_adc_core_reg_write(struct capi_adc_handle *handle,
					uint32_t reg, uint32_t val)
{
	return fpga_adc_core_reg_write(handle, reg, val);
}

int fpga_adc_core_get_clock_hz(struct capi_adc_handle *handle, uint64_t *hz)
{
	struct fpga_adc_core_priv *priv;

	if (!handle || !handle->extra || !hz)
		return -EINVAL;
	priv = handle->extra;
	*hz = priv->clock_hz;

	return 0;
}

int fpga_adc_core_chan_get_status(struct capi_adc_chan_handle *handle,
				  uint32_t delay_ms, uint32_t *status)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if (!status)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	fpga_adc_core_chan_wr(priv, handle->chan_id, FPGA_ADC_REG_CHAN_STATUS(0),
			      FPGA_ADC_CHAN_STATUS_MASK);
	capi_wait_ms(delay_ms);
	*status = fpga_adc_core_chan_rd(priv, handle->chan_id,
					FPGA_ADC_REG_CHAN_STATUS(0)) &
		  FPGA_ADC_CHAN_STATUS_MASK;

	return 0;
}

/**
 * @brief Resolve the private data of a controller handle.
 * @param handle - ADC controller handle.
 * @return Private data, NULL on a bad handle.
 */
static struct fpga_adc_core_priv *fpga_adc_core_ctx(struct capi_adc_handle
		*handle)
{
	return handle ? handle->extra : NULL;
}

int fpga_adc_core_reg_read(struct capi_adc_handle *handle, uint32_t reg,
			   uint32_t *val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !val)
		return -EINVAL;
	*val = fpga_adc_core_rd(priv->base, reg);

	return 0;
}

int fpga_adc_core_reg_write(struct capi_adc_handle *handle, uint32_t reg,
			    uint32_t val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;
	fpga_adc_core_wr(priv->base, reg, val);

	return 0;
}

int fpga_adc_core_slave_reg_read(struct capi_adc_handle *handle, uint32_t reg,
				 uint32_t *val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !val)
		return -EINVAL;
	if (!priv->slave_base)
		return -ENODEV;
	*val = fpga_adc_core_rd(priv->slave_base, reg);

	return 0;
}

int fpga_adc_core_slave_reg_write(struct capi_adc_handle *handle, uint32_t reg,
				  uint32_t val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;
	if (!priv->slave_base)
		return -ENODEV;
	fpga_adc_core_wr(priv->slave_base, reg, val);

	return 0;
}

int fpga_adc_core_get_config(struct capi_adc_handle *handle, uint32_t *config)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !config)
		return -EINVAL;
	*config = priv->config;

	return 0;
}

int fpga_adc_core_measure_clock_hz(struct capi_adc_handle *handle,
				   uint64_t *hz)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !hz)
		return -EINVAL;
	fpga_adc_core_measure(priv);
	*hz = priv->clock_hz;

	return 0;
}

int fpga_adc_core_reset(struct capi_adc_handle *handle)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_RSTN, FPGA_ADC_MMCM_RSTN);
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_RSTN,
			 FPGA_ADC_MMCM_RSTN | FPGA_ADC_RSTN);

	return 0;
}

int fpga_adc_core_get_status(struct capi_adc_handle *handle, uint32_t *status)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !status)
		return -EINVAL;
	*status = fpga_adc_core_rd(priv->base, FPGA_ADC_REG_STATUS);

	return 0;
}

int fpga_adc_core_iqcor_from_micro(int32_t val, int32_t val2, uint16_t *coeff)
{
	uint32_t fract;
	uint64_t llval;

	if (!coeff)
		return -EINVAL;
	switch (val) {
	case 1:
		fract = 0x4000U;
		break;
	case -1:
		fract = 0xC000U;
		break;
	case 0:
		fract = 0U;
		if (val2 < 0) {
			fract = 0x8000U;
			val2 = -val2;
		}
		break;
	default:
		return -EINVAL;
	}
	if (val2 < 0)
		return -EINVAL;

	llval = ((uint64_t)val2 * 0x4000U + 500000U) / 1000000U;
	*coeff = (uint16_t)(fract | llval);

	return 0;
}

void fpga_adc_core_iqcor_to_micro(uint16_t coeff, int32_t *val, int32_t *val2)
{
	int32_t sign = (coeff & 0x8000U) ? -1 : 1;
	int32_t ipart = (coeff & 0x4000U) ? sign : 0;
	int32_t fpart = (int32_t)((((uint32_t)coeff & 0x3FFFU) * 1000000ULL +
				   0x2000U) / 0x4000U);

	if (val)
		*val = ipart;
	if (val2)
		*val2 = ipart ? fpart : fpart * sign;
}

int fpga_adc_core_init_finish(struct capi_adc_handle *handle)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;

	return fpga_adc_core_finish(priv);
}

int fpga_adc_core_set_cntrl(struct capi_adc_handle *handle, uint32_t mask,
			    uint32_t val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || (mask & ~FPGA_ADC_CNTRL_MASK))
		return -EINVAL;
	fpga_adc_core_update(priv->base, FPGA_ADC_REG_CNTRL, mask, val);

	return 0;
}

int fpga_adc_core_get_cntrl(struct capi_adc_handle *handle, uint32_t *val)
{
	return fpga_adc_core_reg_read(handle, FPGA_ADC_REG_CNTRL, val);
}

int fpga_adc_core_set_crc(struct capi_adc_handle *handle, bool enable)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;
	fpga_adc_core_update(priv->base, FPGA_ADC_REG_CNTRL_3,
			     FPGA_ADC_CRC_EN,
			     enable ? FPGA_ADC_CRC_EN : 0U);

	return 0;
}

int fpga_adc_core_set_active_mask(struct capi_adc_handle *handle, uint32_t mask)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);
	uint32_t ch;

	if (!priv)
		return -EINVAL;
	if (priv->busy_chan || priv->cap_busy)
		return -EBUSY;

	for (ch = 0; ch < priv->num_channels; ch++)
		fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0),
					  FPGA_ADC_ENABLE,
					  (mask & (1U << ch)) ? FPGA_ADC_ENABLE : 0U);

	return 0;
}

int fpga_adc_core_get_active_mask(struct capi_adc_handle *handle,
				  uint32_t *mask)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !mask)
		return -EINVAL;
	*mask = fpga_adc_core_enabled_mask(priv);

	return 0;
}

int fpga_adc_core_chan_set_pn_sel(struct capi_adc_chan_handle *handle,
				  enum fpga_adc_core_pn_sel sel)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if ((uint32_t)sel > 0xFU)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	fpga_adc_core_chan_update(priv, handle->chan_id,
				  FPGA_ADC_REG_CHAN_CNTRL_3(0),
				  FPGA_ADC_PN_SEL(0xFU), FPGA_ADC_PN_SEL(sel));
	cp->cfg.pn_sel = sel;

	return 0;
}

int fpga_adc_core_chan_set_data_sel(struct capi_adc_chan_handle *handle,
				    uint8_t sel)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	int ret;

	if (sel > 0xFU)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	fpga_adc_core_chan_update(priv, handle->chan_id,
				  FPGA_ADC_REG_CHAN_CNTRL_3(0),
				  FPGA_ADC_DATA_SEL(0xFU), FPGA_ADC_DATA_SEL(sel));
	cp->cfg.data_sel = sel;

	return 0;
}

int fpga_adc_core_frame_bytes(struct capi_adc_handle *handle, uint32_t *bytes)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !bytes)
		return -EINVAL;
	*bytes = fpga_adc_core_beat_bytes(priv);

	return 0;
}

int fpga_adc_core_buf_sample(struct capi_adc_handle *handle, const void *buf,
			     uint32_t frame, uint32_t chan, int32_t *val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv || !buf || !val || chan >= priv->num_channels)
		return -EINVAL;

	return fpga_adc_core_sample(priv, buf, frame, chan, val);
}

int fpga_adc_core_capture(struct capi_adc_handle *handle, void *buf,
			  uint32_t bytes, uint32_t timeout_ms)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);
	uint32_t us;
	int ret;

	if (!priv || ((uintptr_t)buf % 64U))
		return -EINVAL;
	if (!timeout_ms)
		timeout_ms = 1000U;

	priv->cap_done = false;
	priv->async_read = false;
	ret = fpga_adc_core_dma_capture(handle, NULL, buf, bytes, true);
	if (ret)
		return ret;

	/* IRQ mode completes from the ISR; is_completed finishes a polled one. */
	for (us = 0; !capi_dma_chan_is_completed(priv->dma_chan) ||
	     !priv->cap_done; us++) {
		if (us == timeout_ms * 1000U) {
			priv->cap_busy = false;
			(void)capi_dma_xfer_abort(priv->dma_chan);
			return -ETIMEDOUT;
		}
		capi_wait_us(1U);
	}

	return 0;
}

int fpga_adc_core_idelay_set(struct capi_adc_handle *handle, uint32_t lane,
			     uint32_t val)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_DELAY(lane), val);

	return 0;
}

int fpga_adc_core_delay_set(struct capi_adc_handle *handle, uint32_t num_lanes,
			    uint32_t delay)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);
	uint32_t lane;

	if (!priv)
		return -EINVAL;
	if (FPGA_ADC_VERSION_MAJOR(fpga_adc_core_rd(priv->base,
				   FPGA_ADC_REG_VERSION)) <
	    FPGA_ADC_DELAY_MIN_MAJOR)
		return -ENOTSUP;

	/* The driver only prints a read-back mismatch (lane without IDELAY). */
	for (lane = 0; lane < num_lanes; lane++)
		fpga_adc_core_wr(priv->base, FPGA_ADC_REG_DELAY(lane), delay);

	return 0;
}

int fpga_adc_core_pn_mon(struct capi_adc_handle *handle,
			 enum fpga_adc_core_pn_sel sel, uint32_t delay_ms)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);
	uint32_t ch;

	if (!priv)
		return -EINVAL;

	for (ch = 0; ch < priv->num_channels; ch++) {
		fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL(0),
					  FPGA_ADC_ENABLE, FPGA_ADC_ENABLE);
		fpga_adc_core_chan_update(priv, ch, FPGA_ADC_REG_CHAN_CNTRL_3(0),
					  FPGA_ADC_PN_SEL(0xFU), FPGA_ADC_PN_SEL(sel));
	}
	capi_wait_ms(1U);

	for (ch = 0; ch < priv->num_channels; ch++)
		fpga_adc_core_chan_wr(priv, ch, FPGA_ADC_REG_CHAN_STATUS(0), 0xFFU);
	capi_wait_ms(delay_ms);

	for (ch = 0; ch < priv->num_channels; ch++)
		if (fpga_adc_core_chan_rd(priv, ch, FPGA_ADC_REG_CHAN_STATUS(0)))
			return -EIO;

	return 0;
}

/* Tries every tap; err_field[d] = 1 where the PN monitor fails. Returns
 * false when no tap passes. */
static bool fpga_adc_core_delay_scan(struct capi_adc_handle *handle,
				     uint32_t num_lanes,
				     enum fpga_adc_core_pn_sel sel,
				     uint8_t *err_field)
{
	bool any_valid = false;
	uint32_t d;

	for (d = 0; d < FPGA_ADC_DELAY_TAPS; d++) {
		(void)fpga_adc_core_delay_set(handle, num_lanes, d);
		capi_wait_ms(20U);
		err_field[d] = fpga_adc_core_pn_mon(handle, sel, 100U) ? 1U : 0U;
		if (!err_field[d])
			any_valid = true;
	}

	return any_valid;
}

/* Middle tap of the widest passing window (up to 5 windows), verbatim from
 * axi_adc_delay_calibrate. */
static uint32_t fpga_adc_core_delay_pick(const uint8_t *err_field)
{
	uint16_t valid_range[5] = {0};
	uint16_t invalid_range[5] = {0};
	uint8_t cnt_valid[5] = {0};
	uint16_t start_valid = FPGA_ADC_DELAY_TAPS;
	uint16_t start_invalid = FPGA_ADC_DELAY_TAPS;
	uint8_t interval = 0, max_interval = 0, max_valid_range = 0;
	uint32_t val;

	for (val = 0; val < FPGA_ADC_DELAY_TAPS && interval < 5U; val++) {
		if (err_field[val] == 0) {
			if (start_valid == FPGA_ADC_DELAY_TAPS)
				start_valid = val;
			if (start_valid != FPGA_ADC_DELAY_TAPS &&
			    start_invalid != FPGA_ADC_DELAY_TAPS) {
				start_valid = FPGA_ADC_DELAY_TAPS;
				start_invalid = FPGA_ADC_DELAY_TAPS;
			}
			cnt_valid[interval]++;
		}
		if (err_field[val] == 1 || val == FPGA_ADC_DELAY_TAPS - 1U) {
			if (start_invalid == FPGA_ADC_DELAY_TAPS)
				start_invalid = val;
			if (start_valid != FPGA_ADC_DELAY_TAPS &&
			    start_invalid != FPGA_ADC_DELAY_TAPS) {
				valid_range[interval] = start_valid;
				invalid_range[interval] = start_invalid;
				start_valid = FPGA_ADC_DELAY_TAPS;
				start_invalid = FPGA_ADC_DELAY_TAPS;
				interval++;
			}
		}
	}

	for (val = 0; val < 5U; val++) {
		if (cnt_valid[val] > max_valid_range) {
			max_valid_range = cnt_valid[val];
			max_interval = val;
		}
	}

	return (valid_range[max_interval] + invalid_range[max_interval] - 1U) / 2U;
}

int fpga_adc_core_delay_calibrate(struct capi_adc_handle *handle,
				  uint32_t num_lanes, enum fpga_adc_core_pn_sel sel,
				  uint32_t *delay)
{
	uint8_t err_field[FPGA_ADC_DELAY_TAPS] = {0};
	uint32_t d;

	if (!fpga_adc_core_ctx(handle))
		return -EINVAL;

	if (!fpga_adc_core_delay_scan(handle, num_lanes, sel, err_field)) {
		(void)fpga_adc_core_delay_set(handle, num_lanes, 0U);
		return -EIO;
	}

	d = fpga_adc_core_delay_pick(err_field);
	if (delay)
		*delay = d;
	(void)fpga_adc_core_delay_set(handle, num_lanes, d);

	return 0;
}

int fpga_adc_core_delay_cntrl_write(struct capi_adc_handle *handle,
				    uint8_t addr, uint8_t wdata)
{
	struct fpga_adc_core_priv *priv = fpga_adc_core_ctx(handle);

	if (!priv)
		return -EINVAL;
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_DELAY_CNTRL, 0U);
	fpga_adc_core_wr(priv->base, FPGA_ADC_REG_DELAY_CNTRL,
			 FPGA_ADC_DELAY_SEL | FPGA_ADC_DELAY_ADDRESS(addr) |
			 FPGA_ADC_DELAY_WDATA(wdata));

	return 0;
}

/**
 * @brief Write one IQ coefficient of a channel, the other one kept.
 * @note axi_adc_set_calib_phase_scale: slot (chan + phase) even = COEFF_1;
 *       IQCOR_ENB not touched.
 * @param handle - Channel handle.
 * @param phase - False: own-sample (scale), true: partner (phase).
 * @param val - Integer part, -1..1.
 * @param val2 - Micro part.
 * @return 0 on success, -EINVAL on a bad handle or value.
 */
static int fpga_adc_core_calib_set(struct capi_adc_chan_handle *handle,
				   bool phase, int32_t val, int32_t val2)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint32_t reg, idx;
	uint16_t coeff;
	int ret;

	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;
	ret = fpga_adc_core_iqcor_from_micro(val, val2, &coeff);
	if (ret)
		return ret;

	idx = fpga_adc_core_chan_idx(priv, handle->chan_id);
	reg = fpga_adc_core_chan_rd(priv, handle->chan_id,
				    FPGA_ADC_REG_CHAN_CNTRL_2(0));
	if (((idx + phase) % 2U) == 0U)
		reg = (reg & 0x0000FFFFU) | FPGA_ADC_IQCOR_COEFF_1(coeff);
	else
		reg = (reg & 0xFFFF0000U) | FPGA_ADC_IQCOR_COEFF_2(coeff);
	fpga_adc_core_chan_wr(priv, handle->chan_id,
			      FPGA_ADC_REG_CHAN_CNTRL_2(0), reg);

	return 0;
}

/**
 * @brief Read one IQ coefficient of a channel (see fpga_adc_core_calib_set).
 * @param handle - Channel handle.
 * @param phase - False: own-sample (scale), true: partner (phase).
 * @param val - Integer part.
 * @param val2 - Micro part.
 * @return 0 on success, -EINVAL on a bad handle or NULL output.
 */
static int fpga_adc_core_calib_get(struct capi_adc_chan_handle *handle,
				   bool phase, int32_t *val, int32_t *val2)
{
	struct fpga_adc_core_chan_priv *cp;
	struct fpga_adc_core_priv *priv;
	uint32_t reg;
	int ret;

	if (!val || !val2)
		return -EINVAL;
	ret = fpga_adc_core_chan_ctx(handle, &priv, &cp);
	if (ret)
		return ret;

	reg = fpga_adc_core_chan_rd(priv, handle->chan_id,
				    FPGA_ADC_REG_CHAN_CNTRL_2(0));
	fpga_adc_core_iqcor_to_micro(phase ?
				     FPGA_ADC_IQCOR_PHASE(fpga_adc_core_chan_idx(priv, handle->chan_id), reg) :
				     FPGA_ADC_IQCOR_GAIN(fpga_adc_core_chan_idx(priv, handle->chan_id), reg),
				     val, val2);

	return 0;
}

int fpga_adc_core_chan_set_calib_scale(struct capi_adc_chan_handle *handle,
				       int32_t val, int32_t val2)
{
	return fpga_adc_core_calib_set(handle, false, val, val2);
}

int fpga_adc_core_chan_get_calib_scale(struct capi_adc_chan_handle *handle,
				       int32_t *val, int32_t *val2)
{
	return fpga_adc_core_calib_get(handle, false, val, val2);
}

int fpga_adc_core_chan_set_calib_phase(struct capi_adc_chan_handle *handle,
				       int32_t val, int32_t val2)
{
	return fpga_adc_core_calib_set(handle, true, val, val2);
}

int fpga_adc_core_chan_get_calib_phase(struct capi_adc_chan_handle *handle,
				       int32_t *val, int32_t *val2)
{
	return fpga_adc_core_calib_get(handle, true, val, val2);
}

int fpga_adc_core_chan_set_calib_bias(struct capi_adc_chan_handle *handle,
				      int32_t val, int32_t val2)
{
	(void)val2;

	return fpga_capi_adc_core_chan_set_calibbias(handle, val);
}

int fpga_adc_core_chan_get_calib_bias(struct capi_adc_chan_handle *handle,
				      int32_t *val, int32_t *val2)
{
	if (!val2)
		return -EINVAL;
	*val2 = 0;

	return fpga_capi_adc_core_chan_get_calibbias(handle, val);
}

const struct capi_adc_ops fpga_capi_adc_core_ops = {
	.init = fpga_capi_adc_core_init,
	.deinit = fpga_capi_adc_core_deinit,
	.power_on = fpga_capi_adc_core_power_on,
	.power_off = fpga_capi_adc_core_power_off,
	.is_power_on = fpga_capi_adc_core_is_power_on,
	.chan_init = fpga_capi_adc_core_chan_init,
	.chan_deinit = fpga_capi_adc_core_chan_deinit,
	.chan_set_calibbias = fpga_capi_adc_core_chan_set_calibbias,
	.chan_get_calibbias = fpga_capi_adc_core_chan_get_calibbias,
	.chan_set_calibscale = fpga_capi_adc_core_chan_set_calibscale,
	.chan_get_calibscale = fpga_capi_adc_core_chan_get_calibscale,
	.chan_read = fpga_capi_adc_core_chan_read,
	.chan_read_async = fpga_capi_adc_core_chan_read_async,
	.chan_set_calibration = fpga_capi_adc_core_chan_set_calibration,
	.chan_get_calibration = fpga_capi_adc_core_chan_get_calibration,
	.get_samples_hz = fpga_capi_adc_core_get_samples_hz,
	.stream_enable = fpga_capi_adc_core_stream_enable,
	.stream_disable = fpga_capi_adc_core_stream_disable,
	.stream_get_format = fpga_capi_adc_core_stream_get_format,
	.read_samples = fpga_capi_adc_core_read_samples,
	.reg_read = fpga_capi_adc_core_reg_read,
	.reg_write = fpga_capi_adc_core_reg_write,
};
