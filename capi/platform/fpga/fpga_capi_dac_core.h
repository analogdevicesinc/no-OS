/*
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief CAPI DAC backend for the ADI AXI DAC common core (up_dac_common +
 *        up_dac_channel: ad_ip_jesd204_tpl_dac, axi_ad9xxx and alike).
 *
 * Mirrors no-OS drivers/axi_core/axi_dac_core step for step, but accesses the
 * core only through CAPI_PLATFORM_IO_READ32/WRITE32. DMA samples come from the
 * AXI DMAC in front of the core, so the backend takes an initialized
 * fpga_capi_dmac MEM_TO_DEV channel as a peer handle.
 *
 * Configuration:
 *   - capi_dac_config.identifier : core base address
 *   - capi_dac_config.extra      : struct fpga_dac_core_config * (required);
 *                                  dma_chan / buf may be NULL for DDS /
 *                                  pattern only use (stream_enable and
 *                                  write_samples then return -ENOTSUP)
 *   - capi_dac_chan_config.extra : struct fpga_dac_core_chan_config * or NULL
 *
 * Data layout: the DMAC sends one beat per sample time holding every channel,
 * channel n in bits [16n+15:16n] (no channel unpacking).
 *
 * Contract mapping:
 *   - power_on/off              : RSTN (MMCM_RSTN | RSTN)
 *   - chan resolution           : 0 or up to 16 (the lane width); codes
 *                                 are two's complement, MSB-aligned in the
 *                                 lane (offset 0: no chan_get_offset)
 *   - chan calibscale           : IQ correction own-sample coefficient on
 *                                 the DMA path, CHAN_CNTRL_8 [31:16] on even
 *                                 and [15:0] on odd channels
 *                                 (axi_dac_dds_set_calib_phase_scale),
 *                                 sign-magnitude Q1.14, |scale| < 2;
 *                                 IQCOR_ENB is set while it is not 1
 *   - chan calibbias            : the core has none (-ENOSYS; in
 *                                 chan_set_calibration only 0 is accepted)
 *   - chan_write / chan_read    : one constant code, through the pattern
 *                                 source (both DATA_PATTERN words = code)
 *   - stream_enable             : channels in ascending order take the DMA
 *                                 as data source; a scan is one DMA beat,
 *                                 channel n in bits [16n+15:16n]
 *   - write_samples             : scans copied into the DMA buffer, one
 *                                 one-shot DMA pass per buf_beats scans,
 *                                 each started once the previous one ended.
 *                                 The link underflows between passes; that
 *                                 is not reported as -EPIPE. Hardware
 *                                 cyclic replay stays in
 *                                 fpga_dac_core_write_frames /
 *                                 fpga_dac_core_play_custom_data
 *   - stream_disable            : stream channels output zero (the core
 *                                 cannot hold the last code)
 *   - get_samples_hz            : measured interface clock
 *   - reg_read / reg_write      : core registers
 *   - attach_callback           : CAPI_DAC_BUFFER_DONE_EVT at the end of
 *                                 every write_samples pass (DMAC interrupt;
 *                                 the stream's first channel's callback).
 *                                 CAPI_DAC_UNDERRUN_EVT: an underflow while
 *                                 idle is reported when the next transfer
 *                                 starts
 *   - vref, set_calibration, samples_hz set, scale, powerdown: not
 *     implemented (-ENOSYS from the dispatcher)
 *
 * init leaves every channel on a 3 MHz DDS tone (fpga_dac_core_data_setup,
 * axi_dac_init without a channel table). The channel data source (DDS,
 * pattern, DMA, zero, PN) and the DDS tones are then set through
 * fpga_dac_core_chan_config, as axi_dac_init does through its channel
 * table, and at run time through the fpga_dac_core_* helpers below.
 *
 * DDS amplitude: each channel has two tones that ad_dds sums. In single
 * tone mode (dual_tone false) tone 1 is copied into tone 2, so the output
 * is twice tone 1: scale_micro 500000 (0.5) already gives a full-scale
 * peak. Use 250000 per tone for half scale.
 */

#ifndef FPGA_CAPI_DAC_CORE_H_
#define FPGA_CAPI_DAC_CORE_H_

#include <stdbool.h>
#include <stdint.h>
#include "capi_dac.h"
#include "capi_dma.h"

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/**
 * @enum fpga_dac_core_data_sel
 * @brief Channel data source, CHAN_CNTRL_7.DAC_DDS_SEL (4 bits).
 *
 * Values 0-3 mean the same on every up_dac_channel based core. Values 4-9
 * are core specific; the backend writes the number and the core decides.
 * The plain names are axi_dac_core's (enum axi_dac_data_sel, same values):
 * 4-9 = PN7, PN15, PN23, PN31, LB, PNXX (axi_ad9144/9152-style cores;
 * axi_ad9361 TX: 8 = RX loopback, 9 = PN).
 * ad_ip_jesd204_tpl_dac_channel.v gives 4-7 other meanings, named TPL_*:
 * 4 = ~PN7, 5 = ~PN15, 6 = PN7, 7 = PN15; 8 and 9 fall through to DDS.
 */
enum fpga_dac_core_data_sel {
	FPGA_DAC_DATA_SEL_DDS = 0,
	FPGA_DAC_DATA_SEL_SED = 1,	/* pattern: pat1, pat2, pat1, ... */
	FPGA_DAC_DATA_SEL_DMA = 2,
	FPGA_DAC_DATA_SEL_ZERO = 3,
	FPGA_DAC_DATA_SEL_PN7 = 4,
	FPGA_DAC_DATA_SEL_PN15 = 5,
	FPGA_DAC_DATA_SEL_PN23 = 6,
	FPGA_DAC_DATA_SEL_PN31 = 7,
	FPGA_DAC_DATA_SEL_LB = 8,
	FPGA_DAC_DATA_SEL_PNXX = 9,
	/* TPL DAC meaning of 4-7. */
	FPGA_DAC_DATA_SEL_TPL_PN7_INV = 4,
	FPGA_DAC_DATA_SEL_TPL_PN15_INV = 5,
	FPGA_DAC_DATA_SEL_TPL_PN7 = 6,
	FPGA_DAC_DATA_SEL_TPL_PN15 = 7,
};

/**
 * @enum fpga_dac_core_bus_type
 * @brief Interface of the core (axi_dac_core enum axi_iface).
 */
enum fpga_dac_core_bus_type {
	/** Parallel / JESD link core (TPL, axi_ad9xxx). */
	FPGA_DAC_BUS_NONE = 0,
	/** AD3552R-style QSPI bus core (axi_ad3552r): 0x80-0x8C exist. */
	FPGA_DAC_BUS_QSPI = 1,
};

/**
 * @enum fpga_dac_core_io_mode
 * @brief Bus lane mode, CUSTOM_CTRL.IO_MODE (axi_dac_core enum axi_io_mode).
 */
enum fpga_dac_core_io_mode {
	FPGA_DAC_IO_MODE_SPI = 0,
	FPGA_DAC_IO_MODE_DSPI = 1,
	FPGA_DAC_IO_MODE_QSPI = 2,
};

/**
 * @struct fpga_dac_core_tone
 * @brief One DDS tone, in axi_dac_core units.
 */
struct fpga_dac_core_tone {
	/** Frequency in Hz (below half the interface clock). */
	uint32_t freq_hz;
	/** Phase in millidegrees (0..359999). */
	uint32_t phase_mdeg;
	/** Scale in micro-units: 1000000 = full scale, negative inverts. */
	int32_t scale_micro;
};

/**
 * @struct fpga_dac_core_config
 * @brief Controller config, passed via capi_dac_config.extra.
 */
struct fpga_dac_core_config {
	/** Initialized fpga_capi_dmac MEM_TO_DEV channel in front of the core. */
	struct capi_dma_chan *dma_chan;
	/** Number of channels the core has (1..16). */
	uint8_t num_channels;
	/** RATECNTRL value (axi_dac_init rate; the register is 16 bits). */
	uint16_t rate;
	/**
	 * DMA buffer for write_samples / frames helpers: buf_beats beats of every
	 * channel, 64-byte aligned, a multiple of 64 bytes long.
	 */
	uint32_t *buf;
	uint32_t buf_beats;
	/**
	 * Stop after the axi_dac_init_begin part (no register access): the
	 * caller brings the link / reset up, then calls fpga_dac_core_init_finish.
	 */
	bool defer_finish;
	/**
	 * Core interface. FPGA_DAC_BUS_QSPI enables the fpga_dac_core_bus_* helpers
	 * and skips the STATUS check (axi_ad3552r leaves it 0).
	 */
	enum fpga_dac_core_bus_type bus_type;
};

/**
 * @struct fpga_dac_core_chan_config
 * @brief Channel config, passed via capi_dac_chan_config.extra. NULL leaves
 *        the channel as init left it (fpga_dac_core_data_setup defaults).
 */
struct fpga_dac_core_chan_config {
	/** Data source. */
	enum fpga_dac_core_data_sel source;
	/** DDS tones (source DDS); tone[1] is ignored unless dual_tone. */
	struct fpga_dac_core_tone tone[2];
	/** Two independent tones; otherwise tone 2 copies tone 1 (driver). */
	bool dual_tone;
	/** Pattern words for source SED. */
	uint16_t pat_data_1;
	uint16_t pat_data_2;
};

/** CAPI DAC ops for the ADI AXI DAC common core. */
extern const struct capi_dac_ops fpga_capi_dac_core_ops;

/**
 * @brief 1024 packed I/Q samples of one sine period, I in [31:16], Q in
 *        [15:0] (axi_dac_core sine_lut_iq, same values), for
 *        fpga_dac_core_load_custom_data.
 */
extern const uint32_t fpga_dac_core_sine_lut_iq[1024];

/**
 * @brief Finish a deferred init (fpga_dac_core_config.defer_finish): STATUS
 *        check (skipped on bus cores), interface clock from CLK_FREQ *
 *        CLK_RATIO, SYNC.
 * @note AXI DAC: axi_dac_init_finish.
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle, -EIO if STATUS reads 0.
 */
int fpga_dac_core_init_finish(struct capi_dac_handle *handle);

/**
 * @brief Default data setup: every channel on DDS, both tones 3 MHz at
 *        scale 0.05, phase 90 degrees on even and 0 on odd channels.
 * @note AXI DAC: axi_dac_data_setup without a channel table; init runs it,
 *       a deferred init runs it after fpga_dac_core_init_finish.
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_dac_core_data_setup(struct capi_dac_handle *handle);

/*
 * DDS tone fields, one at a time (axi_dac_dds_set_* / _get_*). tone is the
 * DDS tone index, channel * 2 + k (k = 0, 1). Each call holds SYNC low around
 * its access and then pulses SYNC, getters included (as the driver).
 * Setters return -EINVAL on a bad handle or tone, set_frequency also before
 * the interface clock is known; -ENOTSUP when the data path is compiled out.
 */

/** @brief INCR = freq_hz * 0xFFFF / clock (truncated), bit 0 set. */
int fpga_dac_core_dds_set_frequency(struct capi_dac_handle *handle,
				    uint32_t tone, uint32_t freq_hz);
/** @brief freq_hz = INCR * clock / 0xFFFF (truncated). */
int fpga_dac_core_dds_get_frequency(struct capi_dac_handle *handle,
				    uint32_t tone, uint32_t *freq_hz);
/** @brief INIT = phase_mdeg * 0x10000 / 360000 (rounded); millidegrees. */
int fpga_dac_core_dds_set_phase(struct capi_dac_handle *handle,
				uint32_t tone, uint32_t phase_mdeg);
/** @brief phase_mdeg = INIT * 360000 / 0x10000 (rounded). */
int fpga_dac_core_dds_get_phase(struct capi_dac_handle *handle,
				uint32_t tone, uint32_t *phase_mdeg);
/**
 * @brief Scale in micro-units (1000000 = 1.0, negative inverts), clamped to
 *        +/-1999000, written sign-magnitude Q1.14.
 */
int fpga_dac_core_dds_set_scale(struct capi_dac_handle *handle,
				uint32_t tone, int32_t scale_micro);
/** @brief Read the scale back in micro-units. */
int fpga_dac_core_dds_get_scale(struct capi_dac_handle *handle,
				uint32_t tone, int32_t *scale_micro);

/**
 * @brief Interface clock the DDS math uses (sampling frequency).
 * @param handle - DAC handle.
 * @param hz - Out: clock in Hz (0 before init_finish).
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_get_clock_hz(struct capi_dac_handle *handle, uint64_t *hz);

/**
 * @brief Override the interface clock (the transceiver drivers' write of
 *        tx_dac->clock_hz after link up). Only the backend's DDS math uses
 *        it; no register is written.
 * @param handle - DAC handle.
 * @param hz - Clock in Hz, non-zero.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_set_clock_hz(struct capi_dac_handle *handle, uint64_t hz);

/**
 * @name CNTRL_2 fields (up_dac_common 0x48) for fpga_dac_core_set_cntrl_2()
 * @{
 */
#define FPGA_DAC_CNTRL_2_SDR_DDR_N		(1U << 16)
#define FPGA_DAC_CNTRL_2_SYMB_OP		(1U << 15) /* up_dac_symb_op */
/* up_dac_symb_8_16b. */
#define FPGA_DAC_CNTRL_2_SYMB_8_16B		(1U << 14)
/* up_dac_num_lanes [12:8]. */
#define FPGA_DAC_CNTRL_2_NUM_LANES(x)		(((uint32_t)(x) & 0x1FU) << 8)
#define FPGA_DAC_CNTRL_2_PAR_TYPE		(1U << 7) /* up_dac_par_type */
#define FPGA_DAC_CNTRL_2_PAR_ENB		(1U << 6) /* up_dac_par_enb */
#define FPGA_DAC_CNTRL_2_R1_MODE		(1U << 5) /* up_dac_r1_mode */
#define FPGA_DAC_CNTRL_2_DATAFMT		(1U << 4) /* up_dac_datafmt */
/* all writable bits above. */
#define FPGA_DAC_CNTRL_2_MASK			0x0001DFF0U
/** @} */

/**
 * @brief Measure the interface clock now (CLK_FREQ * CLK_RATIO) and update
 *        the value fpga_dac_core_get_clock_hz() returns.
 * @param handle - DAC handle.
 * @param hz - Clock in Hz.
 * @return 0 on success, -EINVAL on a bad argument.
 */
int fpga_dac_core_measure_clock_hz(struct capi_dac_handle *handle,
				   uint64_t *hz);

/**
 * @brief Read a raw core register (escape hatch for the *_conv.c drivers,
 *        e.g. ad9361 CHAN_CNTRL_6 PN_ENB / IQCOR_ENB save and restore).
 * @param handle - DAC handle.
 * @param reg - Register byte offset from the DAC base.
 * @param val - Register value.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_reg_read(struct capi_dac_handle *handle, uint32_t reg,
			   uint32_t *val);

/**
 * @brief Write a raw core register.
 * @param handle - DAC handle.
 * @param reg - Register byte offset from the DAC base.
 * @param val - Value.
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_dac_core_reg_write(struct capi_dac_handle *handle, uint32_t reg,
			    uint32_t val);

/**
 * @brief Release the core reset at runtime: MMCM_RSTN only, then
 *        MMCM_RSTN | RSTN, then SYNC.
 * @note ad9361 digital tuning writes 0x4040 = RSTN | MMCM_RSTN.
 * @param handle - DAC handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_dac_core_reset(struct capi_dac_handle *handle);

/**
 * @brief Read-modify-write CNTRL_2 (R1 mode, lanes, DDR, parity, format).
 * @note ad9361_dig_tune saves/restores 0x4048 and sets R1_MODE (bit 5).
 * @param handle - DAC handle.
 * @param mask - Bits to change (inside FPGA_DAC_CNTRL_2_MASK).
 * @param val - New value of those bits.
 * @return 0 on success, -EINVAL on a bad handle or mask.
 */
int fpga_dac_core_set_cntrl_2(struct capi_dac_handle *handle, uint32_t mask,
			      uint32_t val);

/**
 * @brief Read CNTRL_2.
 * @param handle - DAC handle.
 * @param val - CNTRL_2 value.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_get_cntrl_2(struct capi_dac_handle *handle, uint32_t *val);

/**
 * @brief Set RATECNTRL at runtime (ad9361 writes 0x404C on every bus mode
 *        change). Applies a SYNC so the new rate takes effect.
 * @param handle - DAC handle.
 * @param rate - Data rate divider (16 bits).
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_dac_core_set_rate(struct capi_dac_handle *handle, uint16_t rate);

/**
 * @brief Read RATECNTRL.
 * @param handle - DAC handle.
 * @param rate - Data rate divider.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_get_rate(struct capi_dac_handle *handle, uint16_t *rate);

/**
 * @brief Read the interface STATUS register (0x5C).
 * @param handle - DAC handle.
 * @param status - STATUS value.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_get_status(struct capi_dac_handle *handle, uint32_t *status);

/**
 * @brief Set the TX IODELAY of one lane (ad9361_iodelay_set, tx).
 * @param handle - DAC handle.
 * @param lane - Lane index.
 * @param val - Tap value.
 * @return 0 on success, -ENOTSUP when the core has no delay control
 *         (CONFIG bit 5 or VERSION major < 9), -EINVAL on a bad handle.
 */
int fpga_dac_core_idelay_set(struct capi_dac_handle *handle, uint32_t lane,
			     uint32_t val);

/**
 * @brief Set the same TX IODELAY on lanes 0..num_lanes-1 and read it back.
 * @param handle - DAC handle.
 * @param num_lanes - Number of lanes.
 * @param delay - Tap value.
 * @return 0 on success, -EIO on a read-back mismatch, -ENOTSUP without
 *         delay control, -EINVAL on a bad handle.
 */
int fpga_dac_core_delay_set(struct capi_dac_handle *handle, uint32_t num_lanes,
			    uint32_t delay);

/**
 * @brief Program one DDS tone of a channel at run time. Only the indexed
 *        tone changes (no copy into tone 2 as at chan_init).
 * @note AXI DAC: axi_dac_dds_set_frequency / _phase / _scale on tone
 *       chan * 2 + idx.
 * @param handle - Channel handle.
 * @param idx - Tone 0 or 1.
 * @param tone - Tone settings.
 * @return 0 on success, -EINVAL on bad arguments or before the clock is
 *         known, -ENOTSUP when the data path is compiled out.
 */
int fpga_dac_core_chan_set_tone(struct capi_dac_chan_handle *handle,
				uint8_t idx,
				const struct fpga_dac_core_tone *tone);

/**
 * @brief Read one DDS tone back from the core.
 * @note AXI DAC: axi_dac_dds_get_frequency / _phase / _scale.
 * @param handle - Channel handle.
 * @param idx - Tone 0 or 1.
 * @param tone - Out: tone settings (frequency rounded down).
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP when the data
 *         path is compiled out.
 */
int fpga_dac_core_chan_get_tone(struct capi_dac_chan_handle *handle,
				uint8_t idx,
				struct fpga_dac_core_tone *tone);

/**
 * @brief Select a channel's data source at run time and SYNC. A running
 *        DMA is not touched (the core only stops reading it).
 * @note AXI DAC: axi_dac_set_datasel(chan).
 * @param handle - Channel handle.
 * @param sel - Data source, 0..FPGA_DAC_DATA_SEL_PNXX.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP for DDS when
 *         the data path is compiled out.
 */
int fpga_dac_core_chan_set_source(struct capi_dac_chan_handle *handle,
				  enum fpga_dac_core_data_sel sel);

/**
 * @brief Select the data source of every channel of the core and SYNC.
 * @note AXI DAC: axi_dac_set_datasel(chan < 0).
 * @param handle - DAC handle.
 * @param sel - Data source, 0..FPGA_DAC_DATA_SEL_PNXX.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP for DDS when
 *         the data path is compiled out.
 */
int fpga_dac_core_set_source_all(struct capi_dac_handle *handle,
				 enum fpga_dac_core_data_sel sel);

/**
 * @brief Read back a channel's data source register.
 * @param handle - Channel handle.
 * @param sel - Out: CHAN_CNTRL_7 data select.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_chan_get_source(struct capi_dac_chan_handle *handle,
				  enum fpga_dac_core_data_sel *sel);

/**
 * @brief Program both IQ correction coefficients of a channel and enable
 *        the correction (out = own * d_ch + partner * d_pair). The own
 *        coefficient is COEFF_1 on even and COEFF_2 on odd channels.
 * @note AXI DAC: axi_dac_dds_set_calib_phase_scale with phase 0 (own) and
 *       1 (partner), masked, then IQCOR_ENB.
 * @param handle - Channel handle.
 * @param own - Own-sample coefficient (Q1.14 sign-magnitude, 0x4000 = 1.0).
 * @param partner - Partner-sample coefficient (same format).
 * @return 0 on success, -EINVAL on a bad handle, -ENOTSUP when IQ
 *         correction is compiled out.
 */
int fpga_dac_core_chan_set_iqcor(struct capi_dac_chan_handle *handle,
				 uint16_t own, uint16_t partner);

/**
 * @brief Read both IQ correction coefficients of a channel.
 * @note AXI DAC: axi_dac_dds_get_calib_phase_scale.
 * @param handle - Channel handle.
 * @param own - Out: own-sample coefficient.
 * @param partner - Out: partner-sample coefficient.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_chan_get_iqcor(struct capi_dac_chan_handle *handle,
				 uint16_t *own, uint16_t *partner);

/*
 * IQ correction in IIO units (axi_dac_dds_set/get_calib_scale and
 * _calib_phase, used by iio_axi_dac): value = val + val2 / 1000000, val in
 * -1..1, written sign-magnitude Q1.14 (rounded). calib_scale is the own
 * coefficient, calib_phase the partner one. Every set writes IQCOR_ENB.
 * -EINVAL on a bad handle or NULL output.
 */

/** @brief Own-sample coefficient (axi_dac_dds_set_calib_scale). */
int fpga_dac_core_chan_set_calib_scale(struct capi_dac_chan_handle *handle,
				       int32_t val, int32_t val2);
/** @brief Read the own-sample coefficient back. */
int fpga_dac_core_chan_get_calib_scale(struct capi_dac_chan_handle *handle,
				       int32_t *val, int32_t *val2);
/** @brief Partner-sample coefficient (axi_dac_dds_set_calib_phase). */
int fpga_dac_core_chan_set_calib_phase(struct capi_dac_chan_handle *handle,
				       int32_t val, int32_t val2);
/** @brief Read the partner-sample coefficient back. */
int fpga_dac_core_chan_get_calib_phase(struct capi_dac_chan_handle *handle,
				       int32_t *val, int32_t *val2);

/**
 * @brief Copy whole frames (every channel of one sample time,
 *        (num_channels + 1) / 2 words each, channel n in bits
 *        [16n+15:16n]) into the DMA buffer, select DMA on every channel and
 *        send them once or cyclic. Replaces any running transfer.
 * @param handle - DAC handle.
 * @param frames - n_frames * words-per-frame words.
 * @param n_frames - Frames, 1..buf_beats.
 * @param cyclic - Hardware cyclic replay.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP without a DMA
 *         channel, or the DMA error.
 */
int fpga_dac_core_write_frames(struct capi_dac_handle *handle,
			       const uint32_t *frames, uint32_t n_frames,
			       bool cyclic);

/**
 * @brief Write packed I/Q samples to a caller buffer, the same word for
 *        every channel pair ((num_channels + 1) / 2 words per frame), then
 *        select DMA on every channel and SYNC. Starting the DMA from that
 *        buffer is left to the caller.
 * @note AXI DAC: axi_dac_load_custom_data.
 * @param handle - DAC handle.
 * @param iq - n packed I/Q words (e.g. fpga_dac_core_sine_lut_iq).
 * @param n - Samples.
 * @param address - Destination buffer, n * words-per-frame words.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_dac_core_load_custom_data(struct capi_dac_handle *handle,
				   const uint32_t *iq, uint32_t n,
				   uintptr_t address);

/**
 * @brief fpga_dac_core_load_custom_data into the backend's DMA buffer
 *        (fpga_dac_core_config.buf), then send it once or cyclic. Replaces
 *        any running transfer.
 * @note AXI DAC: axi_dac_load_custom_data + the projects' axi_dmac CYCLIC
 *       transfer.
 * @param handle - DAC handle.
 * @param iq - n packed I/Q words.
 * @param n - Samples, 1..buf_beats.
 * @param cyclic - Hardware cyclic replay.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP without a DMA
 *         channel, or the DMA error.
 */
int fpga_dac_core_play_custom_data(struct capi_dac_handle *handle,
				   const uint32_t *iq, uint32_t n, bool cyclic);

/*
 * AD3552R-style bus cores (fpga_dac_core_config.bus_type FPGA_DAC_BUS_QSPI):
 * registers 0x80-0x8C. Every helper returns -ENOTSUP on other cores, where
 * those offsets do not exist.
 */

/**
 * @brief Write a register of the DAC chip behind the bus core.
 * @note AXI DAC: axi_dac_bus_write.
 * @param handle - DAC handle.
 * @param reg - Chip register address (8 bit).
 * @param val - Data.
 * @param size - 1 or 2 bytes.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP on a non-bus
 *         core, -ETIMEDOUT if the transfer does not complete.
 */
int fpga_dac_core_bus_write(struct capi_dac_handle *handle, uint8_t reg,
			    uint32_t val, uint8_t size);

/**
 * @brief Read a register of the DAC chip behind the bus core.
 * @note AXI DAC: axi_dac_bus_read.
 * @param handle - DAC handle.
 * @param reg - Chip register address (7 bit; bit 7 is the read flag).
 * @param val - Out: data.
 * @param size - 1 or 2 bytes.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP on a non-bus
 *         core, -ETIMEDOUT if the core stays busy.
 */
int fpga_dac_core_bus_read(struct capi_dac_handle *handle, uint8_t reg,
			   uint32_t *val, uint8_t size);

/**
 * @brief Bus DDR (enable) or SDR mode, CNTRL_2.SDR_DDR_N.
 * @note AXI DAC: axi_dac_set_ddr.
 * @return 0 on success, -EINVAL on a bad handle, -ENOTSUP on a non-bus core.
 */
int fpga_dac_core_bus_set_ddr(struct capi_dac_handle *handle, bool enable);

/**
 * @brief Bus lane mode, CUSTOM_CTRL.IO_MODE.
 * @note AXI DAC: axi_dac_set_io_mode.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP on a non-bus
 *         core.
 */
int fpga_dac_core_bus_set_io_mode(struct capi_dac_handle *handle,
				  enum fpga_dac_core_io_mode mode);

/**
 * @brief DMA data streaming over the bus, CUSTOM_CTRL.STREAM |
 *        TRANSFER_DATA.
 * @note AXI DAC: axi_dac_set_data_stream.
 * @return 0 on success, -EINVAL on a bad handle, -ENOTSUP on a non-bus core.
 */
int fpga_dac_core_bus_set_data_stream(struct capi_dac_handle *handle,
				      bool enable);

/**
 * @brief Chip register the stream starts at, CUSTOM_CTRL.ADDRESS.
 * @note AXI DAC: axi_dac_data_transfer_addr.
 * @return 0 on success, -EINVAL on a bad handle, -ENOTSUP on a non-bus core.
 */
int fpga_dac_core_bus_set_transfer_addr(struct capi_dac_handle *handle,
					uint8_t addr);

/**
 * @brief Width of the samples sent over DMA, CNTRL_2.SYMB_8B.
 * @note AXI DAC: axi_dac_data_format_set.
 * @param handle - DAC handle.
 * @param bits - 8 or 16.
 * @return 0 on success, -EINVAL on bad arguments, -ENOTSUP on a non-bus
 *         core.
 */
int fpga_dac_core_bus_set_data_format(struct capi_dac_handle *handle,
				      uint8_t bits);

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* FPGA_CAPI_DAC_CORE_H_ */
