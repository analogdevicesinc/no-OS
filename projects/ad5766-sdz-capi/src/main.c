/***************************************************************************//**
 *   @file   main.c
 *   @brief  ad5766-sdz on CAPI: AD5766 over the SPI Engine, 16-channel sine
 *           streamed by the axi_ad5766 sequencer + SPI Engine offload + AXI
 *           DMAC. Port of projects/ad5766-sdz; no drivers/axi_core calls.
 *   @details Steps, each printed as [PASS]/[FAIL]:
 *            1. SPI Engine controller up (fpga_capi_spi_engine).
 *            2. AD5766 init (reset pin via Xilinx PS GPIO, soft reset, span).
 *            3. Readback of all 16 channels (checks SPI both ways).
 *            4. DC levels held for AD5766_DC_HOLD_MS: measure on J2/J3.
 *            5. AXI CLKGEN set_rate / enable / get_rate (HDMI clkgen).
 *            6. Cyclic DMA sine on all channels (scope on J2/J3).
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include <xil_cache.h>

#include "parameters.h"
#include "ad5766_capi.h"
#include "ad5766_core.h"
#include "stress.h"

#include "capi_spi.h"
#include "capi_gpio.h"
#include "capi_dma.h"
#include "capi_clk.h"
#include "capi_time.h"

#include "fpga_capi_spi_engine.h"
#include "fpga_capi_dmac.h"
#include "fpga_capi_clkgen.h"
#include "xilinx_capi_gpio.h"

/* Span used by the example. ADP5071 rails (+8 V / -22 V) allow -5..+5 V. */
#define AD5766_SPAN		AD5766_CAPI_M_5V_TO_P_5V
#define AD5766_SPAN_MIN_MV	(-5000)
#define AD5766_SPAN_MAX_MV	(5000)

/*
 * ADALM2000-safe loop: every output stays inside +/-2.4 V (M2K scope low-gain
 * range is +/-2.5 V; its inputs tolerate +/-25 V, so the -5..+5 V span is
 * safe even on a fault). Each cycle: DC levels, sine stream, stop, check.
 */
#define AD5766_SAFE_MV		2400
#define AD5766_DC_HOLD_MS	10000U
#define AD5766_SINE_HOLD_MS	10000U
/* Sine amplitude in codes: 2.4 V of a 10 V span = 0.24 * 65536. */
#define AD5766_SINE_AMPL	15728

/* Sine: 512 points per period on every channel, phase step 1/16 period. */
#define AD5766_SINE_POINTS	512U

/* Interleaved DMA buffer: 512 frames x 16 channels x 16 bit = 16 KiB. */
static uint16_t dac_buf[AD5766_SINE_POINTS * AD5766_CAPI_NUM_CH]
__attribute__((aligned(64)));
static uint16_t sine_lut[AD5766_SINE_POINTS];

/* Streaming state must outlive main()'s setup path. */
static struct ad5766_core stream;

static int n_pass;
static int n_fail;

static void report(const char *what, int ret)
{
	if (ret) {
		n_fail++;
		printf("[FAIL] %s (%d)\r\n", what, ret);
	} else {
		n_pass++;
		printf("[PASS] %s\r\n", what);
	}
}

/*
 * Cache hooks of fpga_capi_dmac (weak no-ops in the backend). PS DDR is
 * cached on Zynq, so the DMAC only sees the samples after a flush.
 */
void fpga_dmac_cache_flush(uintptr_t addr, size_t len)
{
	Xil_DCacheFlushRange((INTPTR)addr, (u32)len);
}

void fpga_dmac_cache_invalidate(uintptr_t addr, size_t len)
{
	Xil_DCacheInvalidateRange((INTPTR)addr, (u32)len);
}

/*
 * Sine table (+/-AD5766_SINE_AMPL codes around mid-scale) by rotation (no libm): (c, s) advances by
 * 2*pi/AD5766_SINE_POINTS each step.
 */
static void build_sine(void)
{
	const double cs = 0.99992470183914454; /* cos(2*pi/512) */
	const double sn = 0.01227153828571993; /* sin(2*pi/512) */
	double c = 1.0, s = 0.0, t;
	int32_t v;
	uint32_t i;

	for (i = 0; i < AD5766_SINE_POINTS; i++) {
		v = 32768 + (int32_t)(s * (double)AD5766_SINE_AMPL);
		if (v < 0)
			v = 0;
		if (v > 65535)
			v = 65535;
		sine_lut[i] = (uint16_t)v;
		t = c * cs - s * sn;
		s = s * cs + c * sn;
		c = t;
	}
}

/* Interleave: frame i, channel ch = sine shifted by ch/16 of a period. */
static void build_dac_buf(void)
{
	const uint32_t phase = AD5766_SINE_POINTS / AD5766_CAPI_NUM_CH;
	uint32_t i, ch;

	for (i = 0; i < AD5766_SINE_POINTS; i++)
		for (ch = 0; ch < AD5766_CAPI_NUM_CH; ch++)
			dac_buf[i * AD5766_CAPI_NUM_CH + ch] =
				sine_lut[(i + ch * phase) % AD5766_SINE_POINTS];
}

static int clkgen_check(void)
{
#if AD5766_CLKGEN_CHECK
	struct fpga_clkgen_config clk_extra = {
		.base = AD5766_CLKGEN_BASEADDR,
		.parent_rate_hz = AD5766_CLKGEN_PARENT_HZ,
	};
	struct capi_clk_config clk_cfg = {
		.ops = &fpga_capi_clkgen_ops,
		.name = "hdmi_clkgen",
		.chan_num = 0,
		.priv = &clk_extra,
	};
	struct capi_clk_handle *clk = NULL;
	uint64_t rate = 0, err;
	int ret;

	ret = capi_clk_init(&clk, &clk_cfg);
	if (ret)
		return ret;

	ret = capi_clk_set_rate(clk, AD5766_CLKGEN_TEST_HZ);
	if (!ret)
		ret = capi_clk_enable(clk);
	if (!ret)
		ret = capi_clk_get_rate(clk, &rate);
	if (!ret) {
		printf("       clkgen: requested %" PRIu32 " Hz, got %" PRIu64
		       " Hz\r\n", (uint32_t)AD5766_CLKGEN_TEST_HZ, rate);
		err = rate > AD5766_CLKGEN_TEST_HZ ?
		      rate - AD5766_CLKGEN_TEST_HZ :
		      AD5766_CLKGEN_TEST_HZ - rate;
		/* MMCM dividers: accept 1 %. */
		if (err * 100U > AD5766_CLKGEN_TEST_HZ)
			ret = -ERANGE;
	}

	(void)capi_clk_deinit(&clk);

	return ret;
#else
	return 0;
#endif
}

/*
 * Link diagnostic, independent of the DAC register logic. At each SCLK:
 *  - raw readback of DAC0 (select frame, then NOP frame; print both RX);
 *  - daisy-chain echo: DC_EN = 1, one 48-clock frame {pattern, NOP}; SDO
 *    must return the previous shift register (24 bits) then the pattern.
 *    The last 24 bits (NOP) are what the DAC executes. DC_EN = 0 after.
 * Readback above 10 MHz is outside the data sheet; it shows where it breaks.
 */
static int spi_raw(struct capi_spi_device *dev, const uint8_t *tx,
		   uint8_t *rx, uint32_t n)
{
	struct capi_spi_transfer x = {
		.tx_buf = tx, .rx_buf = rx, .tx_size = n, .rx_size = rx ? n : 0,
	};

	return capi_spi_transceive(dev, &x);
}

static int diag_link(struct capi_spi_device *dev)
{
	bool ok_rb, ok_echo;
	static const uint32_t hz[] = {
		1000000U, 5000000U, 10000000U, 25000000U, 50000000U
	};
	const uint8_t sel[3] = { 0x80, 0x00, 0x00 };	/* readback DAC0 */
	const uint8_t nop[3] = { 0x00, 0x00, 0x00 };
	const uint8_t dc_on[3] = { 0x01, 0x00, 0x01 };
	const uint8_t dc_off[3] = { 0x01, 0x00, 0x00 };
	const uint8_t echo_tx[6] = { 0xA5, 0x5A, 0xC3, 0x00, 0x00, 0x00 };
	uint32_t saved = dev->max_speed_hz, i;
	uint8_t r1[3], r2[3], e[6];
	int ret = 0, bad = 0;

	for (i = 0; i < sizeof(hz) / sizeof(hz[0]); i++) {
		dev->max_speed_hz = hz[i];
		memset(r1, 0xEE, sizeof(r1));
		memset(r2, 0xEE, sizeof(r2));
		memset(e, 0xEE, sizeof(e));
		ret = spi_raw(dev, sel, r1, 3);
		if (!ret)
			ret = spi_raw(dev, nop, r2, 3);
		if (!ret)
			ret = spi_raw(dev, dc_on, NULL, 3);
		if (!ret)
			ret = spi_raw(dev, echo_tx, e, 6);
		if (!ret)
			ret = spi_raw(dev, dc_off, NULL, 3);
		if (ret) {
			printf("[DIAG] %2" PRIu32 " MHz SPI error %d\r\n",
			       hz[i] / 1000000U, ret);
			break;
		}
		ok_rb = (r2[0] == 0x80 && (r2[2] & 0x7U) == (uint8_t)AD5766_SPAN);
		ok_echo = (e[3] == 0xA5 && e[4] == 0x5A && e[5] == 0xC3);
		/* Readback is specified up to 10 MHz; faster rows are info. */
		if ((!ok_rb || !ok_echo) && hz[i] <= 10000000U)
			bad++;
		printf("[DIAG] %2" PRIu32 " MHz rb sel %02x%02x%02x nop "
		       "%02x%02x%02x %s | echo %02x%02x%02x %02x%02x%02x %s\r\n",
		       hz[i] / 1000000U, r1[0], r1[1], r1[2], r2[0], r2[1], r2[2],
		       ok_rb ? "ok" : "BAD", e[0], e[1], e[2], e[3], e[4], e[5],
		       ok_echo ? "ok" : "BAD");
	}
	dev->max_speed_hz = saved;

	return ret ? ret : (bad ? -EIO : 0);
}

int main(void)
{
	struct capi_gpio_xilinx_ps_config gpio_extra = {
		.base_pin = AD5766_GPIO_RESET_PIN,
	};
	struct capi_gpio_port_config gpio_cfg = {
		.ops = &capi_gpio_xilinx_ps_ops,
		.identifier = AD5766_GPIO_IDENTIFIER,
		.num_pins = 1,
		.extra = &gpio_extra,
	};
	struct capi_gpio_port_handle *gpio_port = NULL;
	struct capi_gpio_pin reset_pin = { .number = 0 };

	struct fpga_spi_engine_config spi_extra = {
		.regmap_baseaddr = AD5766_SPI_ENGINE_BASEADDR,
		.clkgen = NULL,	/* SCLK domain is sys_cpu_clk, always running */
		.ref_clk_hz = AD5766_SPI_ENGINE_REF_CLK_HZ,
		.data_width = 8,	/* core DATA_WIDTH; a frame is 3 words */
		.cs_delay = 0,
		.sdo_idle_state = 0,
		.offload_config = FPGA_SPI_ENGINE_OFFLOAD_DISABLED,
	};
	struct capi_spi_config spi_cfg = {
		.ops = &fpga_capi_spi_engine_ops,
		.identifier = AD5766_SPI_ENGINE_BASEADDR,
		.clk_freq_hz = AD5766_SPI_ENGINE_REF_CLK_HZ,
		.extra = &spi_extra,
	};
	struct capi_spi_controller_handle *spi = NULL;
	struct capi_spi_device spi_dev = {
		.max_speed_hz = AD5766_SPI_SPEED_HZ,
		.mode = CAPI_SPI_MODE_1,	/* data in on SCLK falling edge */
		.native_cs = 1U << AD5766_SPI_CS,
	};

	struct capi_dma_config dma_cfg = {
		.ops = &fpga_capi_dmac_ops,
		.id = AD5766_DMA_BASEADDR,
		.num_chans = 1,
		.extra = NULL,	/* polled: hardware cyclic needs no IRQ */
	};
	struct capi_dma_handle *dma = NULL;
	struct capi_dma_chan *dma_chan = NULL;

	struct ad5766_capi_init_param dac_param = {
		.spi = &spi_dev,
		.reset = &reset_pin,
		.daisy_chain_en = false,
		.clr = AD5766_CAPI_ZERO,
		.span = AD5766_SPAN,
	};
	struct ad5766_capi_dev *dac = NULL;
	struct ad5766_core_init_param core_param;
	uint32_t rb, src_w = 0, dst_w = 0, burst = 0, feat = 0;
	uint16_t code;
	int ret, ok;
	uint32_t ch, cycle, cycles_ok = 0, cycles_fail = 0;

	Xil_ICacheEnable();
	Xil_DCacheEnable();

	printf("\r\n[RUN:START] ad5766-sdz-capi\r\n");

	/* 1. SPI Engine controller. */
	ret = capi_spi_init(&spi, &spi_cfg);
	report("SPI Engine init", ret);
	if (ret)
		goto out;
	spi_dev.controller = spi;
	printf("       SPI Engine version 0x%08" PRIx32 ", data width %u, "
	       "sdi %u\r\n", fpga_spi_engine_get_version(spi),
	       fpga_spi_engine_get_max_data_width(spi),
	       fpga_spi_engine_get_num_sdi(spi));

	/* 2. Reset pin + AD5766 init. */
	ret = capi_gpio_port_init(&gpio_port, &gpio_cfg);
	report("GPIO (RESET) init", ret);
	if (ret)
		goto out;
	reset_pin.port_handle = gpio_port;

	ret = ad5766_capi_init(&dac, &dac_param);
	report("AD5766 init (reset, soft reset, span -5..+5 V)", ret);
	if (ret)
		goto out;

	printf("       RESET pin: EMIO %u\r\n", AD5766_GPIO_RESET_PIN);
	report("SPI link diagnostic (rb + daisy-chain echo, 1..50 MHz)",
	       diag_link(&spi_dev));

	/* 3. Readback: 0x8 | DAC address | span on every channel. */
	ok = 0;
	for (ch = 0; ch < AD5766_CAPI_NUM_CH; ch++) {
		ret = ad5766_capi_readback_reg(dac, ch, &rb);
		if (ret)
			break;
		if (AD5766_CAPI_RB_CMD(rb) == 0x8U &&
		    AD5766_CAPI_RB_DAC(rb) == ch &&
		    AD5766_CAPI_RB_SPAN(rb) == (uint32_t)AD5766_SPAN)
			ok++;
		else
			printf("       DAC%" PRIu32 " readback 0x%06" PRIx32
			       "\r\n", ch, rb);
	}
	if (!ret && ok != (int)AD5766_CAPI_NUM_CH)
		ret = -EIO;
	printf("       readback ok on %d/16 channels\r\n", ok);
	report("AD5766 readback (SPI SDI path)", ret);

	/* 5. AXI CLKGEN. */
	report("AXI CLKGEN set_rate/enable/get_rate", clkgen_check());

	/* 6. DMA. */
	ret = capi_dma_init(&dma, &dma_cfg);
	if (!ret)
		ret = capi_dma_init_chan(dma, &dma_chan, 0);
	report("AXI DMAC init", ret);
	if (ret)
		goto out;
	(void)fpga_dmac_get_width(dma_chan, &src_w, &dst_w);
	(void)fpga_dmac_get_max_burst(dma_chan, &burst);
	(void)fpga_dmac_get_features(dma_chan, &feat);
	printf("       DMAC width src %" PRIu32 " B / dst %" PRIu32
	       " B, max burst %" PRIu32 " B, cyclic %s\r\n", src_w, dst_w,
	       burst, (feat & FPGA_DMAC_FEAT_CYCLIC) ? "hw" : "sw");

	build_sine();
	build_dac_buf();

	core_param.core_baseaddr = AD5766_CORE_BASEADDR;
	core_param.core_clk_hz = AD5766_SPI_ENGINE_REF_CLK_HZ;
	core_param.spi = &spi_dev;
	core_param.dma = dma_chan;
	core_param.samples = dac_buf;
	core_param.length = sizeof(dac_buf);
	core_param.rate_hz = AD5766_FRAME_RATE_HZ;

	/* Stress of the fpga backends (SPI Engine, DMAC, CLKGEN). */
	report("STRESS SPI Engine PIO echo (random len/data/SCLK)",
	       stress_spi_echo(&spi_dev));
	report("STRESS SPI Engine PIO timing", stress_spi_timing(&spi_dev));
	report("STRESS offload + DMAC start/stop (random len/rate)",
	       stress_offload(&stream, &core_param, dac));
	report("STRESS AXI CLKGEN rate sweep", stress_clkgen());

	printf("[RUN:END] PASS=%d FAIL=%d (setup)\r\n", n_pass, n_fail);
	printf("M2K: 1+ = J2-1 (VOUT0), 2+ = J2-3 (VOUT1), 1-/2-/GND = J2-2\r\n");

	/* 7. Loop: DC (PIO) -> sine (offload + DMA) -> stop -> readback. */
	for (cycle = 1;; cycle++) {
		int c_fail = 0;

		/* DC: VOUTn = -2.4 V + n * 0.32 V -> VOUT0 -2.40 V, VOUT1 -2.08 V. */
		ret = 0;
		for (ch = 0; ch < AD5766_CAPI_NUM_CH && !ret; ch++) {
			int32_t mv = -AD5766_SAFE_MV + (int32_t)ch * 320;

			code = (uint16_t)(((int64_t)(mv - AD5766_SPAN_MIN_MV) *
					   65536) / (AD5766_SPAN_MAX_MV -
						     AD5766_SPAN_MIN_MV));
			ret = ad5766_capi_set_dac_reg(dac, ch, code);
		}
		c_fail += !!ret;
		printf("[CYCLE %" PRIu32 "] DC   %s: VOUT0 %" PRId32 " mV, VOUT1 %"
		       PRId32 " mV, VOUT15 %" PRId32 " mV, %u s\r\n", cycle,
		       ret ? "FAIL" : "ok", (int32_t) - AD5766_SAFE_MV,
		       (int32_t)(-AD5766_SAFE_MV + 320),
		       (int32_t)AD5766_SAFE_MV, AD5766_DC_HOLD_MS / 1000U);
		capi_wait_ms(AD5766_DC_HOLD_MS);

		/* Sine stream. */
		ret = ad5766_core_setup(&stream, &core_param);
		c_fail += !!ret;
		printf("[CYCLE %" PRIu32 "] SINE %s: +/-%d mV, %" PRIu32
		       " Hz, VOUT1 lags VOUT0 by 22.5 deg, %u s\r\n", cycle,
		       ret ? "FAIL" : "ok", AD5766_SAFE_MV,
		       AD5766_FRAME_RATE_HZ / AD5766_CAPI_NUM_CH /
		       AD5766_SINE_POINTS, AD5766_SINE_HOLD_MS / 1000U);
		if (ret)
			printf("       setup error %d\r\n", ret);
		capi_wait_ms(AD5766_SINE_HOLD_MS);

		/* Stop, then prove PIO works again (offload released the bus). */
		rb = 0;
		ret = ad5766_core_stop(&stream);
		if (!ret)
			ret = ad5766_capi_readback_reg(dac, 0, &rb);
		/* Debug: a second readback shows whether the first was stale. */
		if (!ret) {
			uint32_t rb1 = rb;

			ret = ad5766_capi_readback_reg(dac, 0, &rb);
			printf("       readback #1 0x%06" PRIx32 " #2 0x%06"
			       PRIx32 "\r\n", rb1, rb);
		}
		if (!ret && (AD5766_CAPI_RB_CMD(rb) != 0x8U ||
			     AD5766_CAPI_RB_SPAN(rb) != (uint32_t)AD5766_SPAN))
			ret = -EIO;
		c_fail += !!ret;
		printf("[CYCLE %" PRIu32 "] STOP %s (readback 0x%06" PRIx32
		       ")\r\n", cycle, ret ? "FAIL" : "ok", rb);

		if (c_fail)
			cycles_fail++;
		else
			cycles_ok++;
		printf("[CYCLE %" PRIu32 "] %s  total ok=%" PRIu32 " fail=%"
		       PRIu32 "\r\n", cycle, c_fail ? "FAIL" : "PASS",
		       cycles_ok, cycles_fail);
	}

out:
	printf("[RUN:END] PASS=%d FAIL=%d\r\n", n_pass, n_fail);

	while (1)
		capi_wait_ms(1000);

	return 0;
}
