/*
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief CAPI ADC backend for the ADI AXI ADC common core (up_adc_common +
 *        up_adc_channel: axi_ad*, ad_ip_jesd204_tpl_adc and alike).
 *
 * Mirrors no-OS drivers/axi_core/axi_adc_core step for step, but accesses the
 * core only through CAPI_PLATFORM_IO_READ32/WRITE32. Samples reach memory only
 * through the AXI DMAC behind the core (the core has no sample register), so
 * the backend takes an initialized fpga_capi_dmac channel as a peer handle.
 *
 * Configuration:
 *   - capi_adc_config.identifier : core base address
 *   - capi_adc_config.extra      : struct fpga_adc_core_config * (required)
 *   - capi_adc_chan_config.extra : struct fpga_adc_core_chan_config * or NULL
 *
 * Data layout (fpga_adc_core_config.sample_bits / packed): one frame per sample
 * time. Unpacked (default, no cpack): every channel has a slot, channel n at
 * byte n * sample_bits / 8, the frame rounded up to whole 32-bit words; with
 * the 16-bit default that is channel n in bits [16n+15:16n] of word n / 2.
 * Packed (util_cpack): only the channels enabled in CHAN_CNTRL, in channel
 * order, back to back. chan_read, read_samples, fpga_adc_core_capture and
 * fpga_adc_core_buf_sample use that layout.
 *
 * Contract mapping:
 *   - power_on/off, is_power_on : RSTN (MMCM_RSTN | RSTN)
 *   - codes                    : the core's sign-extended samples
 *                                (FORMAT_SIGNEXT): is_signed, resolution =
 *                                chan config resolution or the slot width;
 *                                no offset, no scale (the core does not know
 *                                the converter's full scale: chan_get_scale
 *                                is -ENOSYS)
 *   - chan calibbias           : DC filter offset, CHAN_CNTRL_1[31:16]
 *                                (int16, clamped)
 *   - chan calibscale          : IQ correction own-sample coefficient,
 *                                CHAN_CNTRL_2 [31:16] on even and [15:0] on
 *                                odd channels (ad_iqcor I/Q), Q1.14 in
 *                                (-2, 2); IQCOR_ENB is set while it is not 1
 *                                or the phase is not 0
 *   - chan calibration         : calibbias, calibscale and phase (the raw
 *                                Q1.14 partner coefficient, the other
 *                                CHAN_CNTRL_2 half)
 *   - chan_read                : one short DMA capture, the channel's last
 *                                code
 *   - chan_read_async          : the same capture with the DMAC interrupt;
 *                                CAPI_ADC_EVENT_DATA_RDY with the code in
 *                                *data (int32_t) and event_extra = 0
 *   - get_samples_hz           : the measured interface clock
 *   - stream_enable / _disable : CHAN_CNTRL.ENABLE of the stream's channels
 *                                (ascending order); stream_get_format: the
 *                                frame layout; read_samples: one DMA block
 *                                capture per call (scans between calls are
 *                                not kept)
 *   - reg_read / reg_write     : core registers
 *   - vref, oversampling, set_calibration, set_samples_hz, scale: not
 *     implemented (-ENOSYS from the dispatcher)
 *
 * Features compiled out of the core (CONFIG register disable bits) return
 * -ENOTSUP.
 */

#ifndef FPGA_CAPI_ADC_CORE_H_
#define FPGA_CAPI_ADC_CORE_H_

#include <stdbool.h>
#include <stdint.h>
#include "capi_adc.h"
#include "capi_dma.h"

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/** Number of 32-bit beats chan_read captures (64 bytes, one cache line). */
#define FPGA_ADC_READ_BEATS		16U

/**
 * @enum fpga_adc_core_pn_sel
 * @brief PN monitor sequence, CHAN_CNTRL_3.ADC_PN_SEL (axi_adc_core values).
 */
enum fpga_adc_core_pn_sel {
	FPGA_ADC_PN9 = 0,
	FPGA_ADC_PN23A = 1,
	FPGA_ADC_PN7 = 4,
	FPGA_ADC_PN15 = 5,
	FPGA_ADC_PN23 = 6,
	FPGA_ADC_PN31 = 7,
	FPGA_ADC_PN_CUSTOM = 9,
	FPGA_ADC_PN_RAMP_NIBBLE = 10,
	FPGA_ADC_PN_RAMP_16 = 11,
};

/** REG_CNTRL interface bits (fpga_adc_core_set_cntrl, axi_adc_core names). */
#define FPGA_ADC_CNTRL_R1_MODE		(1U << 2)
#define FPGA_ADC_CNTRL_DDR_EDGESEL	(1U << 1) /* up_adc_ddr_edgesel */
#define FPGA_ADC_CNTRL_PIN_MODE		(1U << 0) /* up_adc_pin_mode */
#define FPGA_ADC_CNTRL_MASK		0x7U /* bits [2:0] above */

/** Number of IDELAY taps axi_adc_delay_calibrate sweeps. */
#define FPGA_ADC_DELAY_TAPS		32U

/**
 * CONFIG register bits (fpga_adc_core_get_config; axi_adc_core.h names):
 * features compiled out of the core and interface properties.
 */
#define FPGA_ADC_IQCORRECTION_DISABLE	(1U << 0)
/* DCFILTER_DISABLE * 2. */
#define FPGA_ADC_DCFILTER_DISABLE		(1U << 1)
/* DATAFORMAT_DISABLE * 4. */
#define FPGA_ADC_DATAFORMAT_DISABLE	(1U << 2)
/* delay control compiled out. */
#define FPGA_ADC_DELAY_CONTROL_DISABLE	(1U << 5)
/** Interface is CMOS (1) or LVDS (0). */
#define FPGA_ADC_CMOS_OR_LVDS_N		(1U << 7)
/* PPS_RECEIVER_ENABLE * 256. */
#define FPGA_ADC_PPS_RECEIVER_ENABLE	(1U << 8)
/** ad_iqcor SCALE_ONLY: no partner multiply, so phase has no effect. */
#define FPGA_ADC_SCALECORRECTION_ONLY	(1U << 9)

/**
 * REG_DELAY_CNTRL (axi_adc_core AXI_ADC_REG_DELAY_CNTRL): indirect delay
 * port of the older delay cores (ad9467-style), see
 * fpga_adc_core_delay_cntrl_write.
 */
#define FPGA_ADC_REG_DELAY_CNTRL		0x0060U
/* delay access strobe. */
#define FPGA_ADC_DELAY_SEL			(1U << 17)
/* 1 = read, 0 = write. */
#define FPGA_ADC_DELAY_RWN			(1U << 16)
/* lane address [15:8]. */
#define FPGA_ADC_DELAY_ADDRESS(x)		(((x) & 0xFFU) << 8)
/* extract [15:8]. */
#define FPGA_ADC_TO_DELAY_ADDRESS(x)	(((x) >> 8) & 0xFFU)
/* tap value [4:0]. */
#define FPGA_ADC_DELAY_WDATA(x)		((x) & 0x1FU)
/* extract [4:0]. */
#define FPGA_ADC_TO_DELAY_WDATA(x)		((x) & 0x1FU)

/** Channel status bits returned by fpga_adc_core_chan_get_status(). */
#define FPGA_ADC_CHAN_STATUS_OVER_RANGE	(1U << 0)
#define FPGA_ADC_CHAN_STATUS_PN_OOS	(1U << 1) /* up_adc_pn_oos */
#define FPGA_ADC_CHAN_STATUS_PN_ERR	(1U << 2) /* up_adc_pn_err */

/**
 * @struct fpga_adc_core_config
 * @brief Controller config, passed via capi_adc_config.extra.
 */
struct fpga_adc_core_config {
	/**
	 * Initialized fpga_capi_dmac DEV_TO_MEM channel behind the core, or
	 * NULL (register-only use, as axi_adc_init: chan_read, read_async,
	 * stream_enable and fpga_adc_core_capture then return -ENOTSUP).
	 */
	struct capi_dma_chan *dma_chan;
	/** Number of channels the core has (1..16). */
	uint8_t num_channels;
	/**
	 * DMA bounce buffer for chan_read / chan_read_async:
	 * FPGA_ADC_READ_BEATS 32-bit words, 64-byte aligned (cache line).
	 * NULL: chan_read / chan_read_async return -ENOTSUP.
	 */
	uint32_t *read_buf;
	/**
	 * true: init only reads CONFIG and leaves RSTN and the channels alone
	 * (axi_adc_init_begin); the caller releases the core (power_on) and
	 * calls fpga_adc_core_init_finish() once its link / clock is up.
	 * false: the full axi_adc_init.
	 */
	bool defer_reset_release;
	/**
	 * Second (slave) core, 0 = none (axi_adc_init.slave_base). Channels
	 * 0 .. num_slave_channels - 1 live on the main core, the rest on the
	 * slave core at index ch - num_slave_channels (the axi_adc_core
	 * update_active_channels split). 0 slave channels = all on the main.
	 */
	uint32_t slave_base;
	uint8_t num_slave_channels;
	/** Bits per sample slot in memory: 16 (0 = 16) or 32 (storagebits). */
	uint8_t sample_bits;
	/** true: util_cpack between core and DMAC (see the data layout). */
	bool packed;
};

/**
 * @struct fpga_adc_core_chan_config
 * @brief Channel config, passed via capi_adc_chan_config.extra. NULL keeps
 *        the axi_adc_init default (2's complement, sign extension, PN9,
 *        DC filter off).
 */
struct fpga_adc_core_chan_config {
	/** PN monitor sequence. */
	enum fpga_adc_core_pn_sel pn_sel;
	/** Data format: true = offset binary in (FORMAT_TYPE). */
	bool offset_binary;
	/** DC filter (DCFILT_ENB) with its coefficient. */
	bool dcfilt_enable;
	uint16_t dcfilt_coeff;
	/** CHAN_CNTRL_3.ADC_DATA_SEL (core specific source select, 0..15). */
	uint8_t data_sel;
};

/**
 * @brief Read and clear the channel status: PN monitor and over-range.
 *
 * Mirrors axi_adc_pn_mon: the sticky bits are cleared first, then the
 * monitor runs for delay_ms and the bits are read back.
 * @param handle - ADC channel handle.
 * @param delay_ms - Monitor window in milliseconds.
 * @param status - FPGA_ADC_CHAN_STATUS_* bits seen in the window.
 * @return 0 on success, negative errno on failure.
 */
int fpga_adc_core_chan_get_status(struct capi_adc_chan_handle *handle,
				  uint32_t delay_ms, uint32_t *status);

/**
 * @brief Interface clock the core measured at init (axi_adc_init_finish:
 *        CLK_FREQ * CLK_RATIO).
 * @param handle - ADC controller handle.
 * @param hz - Clock in Hz.
 * @return 0 on success, -EINVAL on a bad argument.
 */
int fpga_adc_core_get_clock_hz(struct capi_adc_handle *handle, uint64_t *hz);

/**
 * @brief Measure the interface clock now (CLK_FREQ * CLK_RATIO) and update
 *        the value fpga_adc_core_get_clock_hz() returns.
 * @note axi_adc_init_finish clock read, at runtime (after a rate change or
 *       an interface retune).
 * @param handle - ADC controller handle.
 * @param hz - Clock in Hz (0 while the interface clock is stopped).
 * @return 0 on success, -EINVAL on a bad argument.
 */
int fpga_adc_core_measure_clock_hz(struct capi_adc_handle *handle,
				   uint64_t *hz);

/**
 * @brief Pulse the core reset at runtime: MMCM_RSTN only, then
 *        MMCM_RSTN | RSTN.
 * @note ad9361_dig_tune / adrv9009 main sequence on AXI_ADC_REG_RSTN.
 *       Channel settings are kept (the reset clears the datapath only).
 * @param handle - ADC controller handle.
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_adc_core_reset(struct capi_adc_handle *handle);

/**
 * @brief Read the interface STATUS register (AXI_ADC_REG_STATUS, 0x5C).
 * @note ad9361_check_pn checks it before the per-channel PN status.
 * @param handle - ADC controller handle.
 * @param status - STATUS value (bit 0 = interface status OK).
 * @return 0 on success, -EINVAL on a bad argument.
 */
int fpga_adc_core_get_status(struct capi_adc_handle *handle, uint32_t *status);

/**
 * @brief Convert an IIO-style calibration value (val + val2 / 1e6, range
 *        -2 < v < 2) to an IQ correction coefficient (Q1.14, sign bit 15).
 * @note axi_adc_set_calib_phase_scale arithmetic.
 * @param val - Integer part: -1, 0 or 1.
 * @param val2 - Micro part (negative only when val is 0).
 * @param coeff - Coefficient for chan_set_calibscale / chan_set_calibration.
 * @return 0 on success, -EINVAL when val is out of range.
 */
int fpga_adc_core_iqcor_from_micro(int32_t val, int32_t val2, uint16_t *coeff);

/**
 * @brief Inverse of fpga_adc_core_iqcor_from_micro().
 * @note axi_adc_get_calib_phase_scale arithmetic.
 * @param coeff - Q1.14 coefficient.
 * @param val - Integer part.
 * @param val2 - Micro part.
 */
void fpga_adc_core_iqcor_to_micro(uint16_t coeff, int32_t *val, int32_t *val2);

/**
 * @brief Read a raw core register (escape hatch for the *_conv.c drivers).
 * @note axi_adc_read.
 * @param handle - ADC controller handle.
 * @param reg - Register byte offset (AXI_ADC_REG_* values).
 * @param val - Register value.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_reg_read(struct capi_adc_handle *handle, uint32_t reg,
			   uint32_t *val);

/**
 * @brief Write a raw core register.
 * @note axi_adc_write. Bypasses the backend's cached state.
 * @param handle - ADC controller handle.
 * @param reg - Register byte offset.
 * @param val - Value to write.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_reg_write(struct capi_adc_handle *handle, uint32_t reg,
			    uint32_t val);

/**
 * @brief Read a raw register of the slave core.
 * @note axi_slave_adc_read.
 * @return 0 on success, -EINVAL on bad arguments, -ENODEV without a slave.
 */
int fpga_adc_core_slave_reg_read(struct capi_adc_handle *handle, uint32_t reg,
				 uint32_t *val);

/**
 * @brief Write a raw register of the slave core.
 * @note axi_slave_adc_write.
 * @return 0 on success, -EINVAL on bad arguments, -ENODEV without a slave.
 */
int fpga_adc_core_slave_reg_write(struct capi_adc_handle *handle, uint32_t reg,
				  uint32_t val);

/**
 * @brief CONFIG register (features of the core) as read at init.
 * @param handle - ADC controller handle.
 * @param config - CONFIG value (AXI_ADC_CMOS_OR_LVDS_N, ... bits).
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_get_config(struct capi_adc_handle *handle, uint32_t *config);

/**
 * @brief Finish an init done with defer_reset_release: check STATUS and
 *        measure the interface clock. Reset and channel registers are not
 *        touched (the caller set them up between init and finish).
 * @note axi_adc_init_finish. Also allowed after a full init (re-measures
 *       the clock).
 * @param handle - ADC controller handle.
 * @return 0 on success, -EINVAL on a bad handle, -EIO if STATUS reads 0.
 */
int fpga_adc_core_init_finish(struct capi_adc_handle *handle);

/**
 * @brief Read-modify-write REG_CNTRL (R1_MODE / DDR_EDGESEL / PIN_MODE).
 * @param handle - ADC controller handle.
 * @param mask - FPGA_ADC_CNTRL_* bits to change.
 * @param val - New value of the masked bits.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_set_cntrl(struct capi_adc_handle *handle, uint32_t mask,
			    uint32_t val);

/**
 * @brief Read REG_CNTRL.
 * @param handle - ADC controller handle.
 * @param val - Register value (FPGA_ADC_CNTRL_* in the low bits).
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_get_cntrl(struct capi_adc_handle *handle, uint32_t *val);

/**
 * @brief Enable / disable the interface CRC check (REG_CNTRL_3.CRC_EN).
 * @note ad7768-evb raw write; keeps CUSTOM_CONTROL[7:0].
 * @param handle - ADC controller handle.
 * @param enable - true to set CRC_EN.
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_adc_core_set_crc(struct capi_adc_handle *handle, bool enable);

/**
 * @brief Set the active channel mask: CHAN_CNTRL.ENABLE of channel n
 *        follows bit n (main and slave core).
 * @note axi_adc_update_active_channels, without the "same mask" shortcut
 *       (chan_init/deinit also change ENABLE).
 * @param handle - ADC controller handle.
 * @param mask - Channel bit mask.
 * @return 0 on success, -EINVAL on a bad handle, -EBUSY while capturing.
 */
int fpga_adc_core_set_active_mask(struct capi_adc_handle *handle,
				  uint32_t mask);

/**
 * @brief Read the active channel mask back from CHAN_CNTRL.ENABLE.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_get_active_mask(struct capi_adc_handle *handle,
				  uint32_t *mask);

/**
 * @brief Change the channel's PN monitor sequence at run time.
 * @note axi_adc_set_pnsel (ADC_DATA_SEL kept).
 * @param handle - ADC channel handle.
 * @param sel - Sequence.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_chan_set_pn_sel(struct capi_adc_chan_handle *handle,
				  enum fpga_adc_core_pn_sel sel);

/**
 * @brief Change the channel's CHAN_CNTRL_3.ADC_DATA_SEL at run time
 *        (ADC_PN_SEL kept).
 * @param handle - ADC channel handle.
 * @param sel - Data select, 0..15.
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_chan_set_data_sel(struct capi_adc_chan_handle *handle,
				    uint8_t sel);

/**
 * @brief Bytes one sample time (frame) occupies in a capture buffer, for
 *        the current layout and (packed) channel enables.
 * @param handle - ADC controller handle.
 * @param bytes - Frame size in bytes (0 if packed and no channel enabled).
 * @return 0 on success, -EINVAL on bad arguments.
 */
int fpga_adc_core_frame_bytes(struct capi_adc_handle *handle, uint32_t *bytes);

/**
 * @brief Extract one sample from a capture buffer.
 * @param handle - ADC controller handle.
 * @param buf - Buffer filled by fpga_adc_core_capture / a stream.
 * @param frame - Sample time index.
 * @param chan - Channel; must be enabled when packed.
 * @param val - Sample, sign-extended to 32 bit.
 * @return 0 on success, -EINVAL on bad arguments or a disabled channel.
 */
int fpga_adc_core_buf_sample(struct capi_adc_handle *handle, const void *buf,
			     uint32_t frame, uint32_t chan, int32_t *val);

/**
 * @brief Capture bytes into a caller buffer through the peer DMA channel
 *        and wait for it (iio_axi_adc_read_dev: one DEV_TO_MEM transfer).
 * @param handle - ADC controller handle.
 * @param buf - Destination, 64-byte aligned (cache line).
 * @param bytes - Length, a non-zero multiple of 4.
 * @param timeout_ms - Completion wait (0 = 1000 ms); on expiry the
 *                     transfer is aborted.
 * @return 0 on success, -EINVAL on bad arguments, -EBUSY while another
 *         capture runs, -ETIMEDOUT, or the DMA error.
 */
int fpga_adc_core_capture(struct capi_adc_handle *handle, void *buf,
			  uint32_t bytes, uint32_t timeout_ms);

/**
 * @brief Write one lane's IDELAY tap (REG_DELAY window at 0x800).
 * @note axi_adc_idelay_set.
 * @param handle - ADC controller handle.
 * @param lane - Interface lane.
 * @param val - Tap value.
 * @note axi_adc_idelay_set: written unchecked.
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_adc_core_idelay_set(struct capi_adc_handle *handle, uint32_t lane,
			     uint32_t val);

/**
 * @brief Set the same IDELAY tap on lanes 0 .. num_lanes - 1 and read each
 *        back.
 * @note axi_adc_delay_set: refused below pcore VERSION major 9; a
 *       read-back mismatch (no IDELAY on that lane) is not an error.
 * @param handle - ADC controller handle.
 * @param num_lanes - Number of lanes.
 * @param delay - Tap value.
 * @return 0 on success, -EINVAL on a bad handle, -ENOTSUP below VERSION 9.
 */
int fpga_adc_core_delay_set(struct capi_adc_handle *handle, uint32_t num_lanes,
			    uint32_t delay);

/**
 * @brief PN eye sweep: try every tap 0..31 on all lanes, monitor sel on
 *        every channel of the main core, then set the centre of the widest
 *        error-free window.
 * @note axi_adc_delay_calibrate (with axi_adc_pn_mon: ENABLE and PN_SEL
 *       are left set on every channel, as in the driver). About 32 * 121 ms.
 * @param handle - ADC controller handle.
 * @param num_lanes - Number of lanes.
 * @param sel - PN sequence the source transmits.
 * @param delay - Chosen tap (may be NULL).
 * @return 0 on success, -EINVAL on a bad handle, -EIO when no tap is
 *         error-free (the delay is reset to 0).
 */
int fpga_adc_core_delay_calibrate(struct capi_adc_handle *handle,
				  uint32_t num_lanes, enum fpga_adc_core_pn_sel sel,
				  uint32_t *delay);

/**
 * @brief Run the PN monitor on every channel.
 * @note axi_adc_pn_mon: ENABLE and PN_SEL set on each channel (left set),
 *       1 ms, CHAN_STATUS cleared, delay_ms, any status bit = error.
 * @param handle - ADC controller handle.
 * @param sel - PN sequence the source transmits.
 * @param delay_ms - Monitor window.
 * @return 0 when every channel is locked and error-free, -EINVAL on a bad
 *         handle, -EIO otherwise.
 */
int fpga_adc_core_pn_mon(struct capi_adc_handle *handle,
			 enum fpga_adc_core_pn_sel sel, uint32_t delay_ms);

/**
 * @brief Write the indirect delay port: REG_DELAY_CNTRL = 0, then
 *        DELAY_SEL | ADDRESS(addr) | WDATA(wdata) (write, RWN = 0).
 * @note ad9467_fmc sequence (0, then 0x20F1F for address 0x0F, data 0x1F).
 * @param handle - ADC controller handle.
 * @param addr - Delay element address (8 bits).
 * @param wdata - Tap value (5 bits).
 * @return 0 on success, -EINVAL on a bad handle.
 */
int fpga_adc_core_delay_cntrl_write(struct capi_adc_handle *handle,
				    uint8_t addr, uint8_t wdata);

/*
 * IQ correction and DC offset in IIO units (axi_adc_set/get_calib_scale,
 * _calib_phase, _calib_bias; ad9361 IIO, iio_axi_adc). value = val +
 * val2 / 1000000 with val in -1..1, sign-magnitude Q1.14 (rounded).
 * calib_scale is the channel's own coefficient, calib_phase the partner
 * one; each set rewrites only its half of CHAN_CNTRL_2 and leaves
 * IQCOR_ENB as it is. calib_bias is DCFILT_OFFSET (val, 16 bit).
 * -EINVAL on a bad handle, val out of range or a NULL output.
 */

/** @brief Own-sample coefficient (axi_adc_set_calib_scale). */
int fpga_adc_core_chan_set_calib_scale(struct capi_adc_chan_handle *handle,
				       int32_t val, int32_t val2);
/** @brief Read the own-sample coefficient back. */
int fpga_adc_core_chan_get_calib_scale(struct capi_adc_chan_handle *handle,
				       int32_t *val, int32_t *val2);
/** @brief Partner-sample coefficient (axi_adc_set_calib_phase). */
int fpga_adc_core_chan_set_calib_phase(struct capi_adc_chan_handle *handle,
				       int32_t val, int32_t val2);
/** @brief Read the partner-sample coefficient back. */
int fpga_adc_core_chan_get_calib_phase(struct capi_adc_chan_handle *handle,
				       int32_t *val, int32_t *val2);
/** @brief DC filter offset (axi_adc_set_calib_bias); val2 unused. */
int fpga_adc_core_chan_set_calib_bias(struct capi_adc_chan_handle *handle,
				      int32_t val, int32_t val2);
/** @brief Read the DC filter offset (16 bit, not sign-extended); val2 = 0. */
int fpga_adc_core_chan_get_calib_bias(struct capi_adc_chan_handle *handle,
				      int32_t *val, int32_t *val2);

/** CAPI ADC ops for the ADI AXI ADC common core. */
extern const struct capi_adc_ops fpga_capi_adc_core_ops;

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* FPGA_CAPI_ADC_CORE_H_ */
