/***************************************************************************//**
 *   @file   stress.c
 *   @brief  Stress tests of the CAPI fpga backends, using the AD5766 as the
 *           SPI target:
 *            1. SPI Engine PIO: daisy-chain echo, random data and lengths,
 *               SCLK switched on every transfer (clk_div recomputation,
 *               transfers longer than the SDO FIFO).
 *            2. SPI Engine PIO timing (capi_uptime).
 *            3. Offload + DMAC: repeated start/stop, varying buffer length
 *               and frame rate; PIO readback + echo after every stop.
 *            4. AXI CLKGEN: rate sweep, enable/disable, lock.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>

#include "parameters.h"
#include "stress.h"
#include "capi_clk.h"
#include "capi_time.h"
#include "fpga_capi_clkgen.h"

#define STRESS_ECHO_ITERS	2000U
#define STRESS_ECHO_MAX_LEN	252U	/* multiple of 3, <= 256 B transfer */
#define STRESS_TIMING_ITERS	2000U
#define STRESS_OFFLOAD_CYCLES	60U
#define STRESS_OFFLOAD_RUN_MS	30U
#define STRESS_CLK_ROUNDS	3U
#define STRESS_SDO_MAX_HZ	10000000U	/* readback/daisy-chain max */

static uint32_t rng = 0x1234567U;

static uint32_t xorshift(void)
{
	rng ^= rng << 13;
	rng ^= rng >> 17;
	rng ^= rng << 5;

	return rng;
}

static int xfer(struct capi_spi_device *spi, const uint8_t *tx, uint8_t *rx,
		uint32_t n)
{
	struct capi_spi_transfer x = {
		.tx_buf = tx, .rx_buf = rx, .tx_size = n, .rx_size = rx ? n : 0,
	};

	return capi_spi_transceive(spi, &x);
}

static int dc_en(struct capi_spi_device *spi, int on)
{
	const uint8_t f[3] = { 0x01, 0x00, on ? 0x01 : 0x00 };

	return xfer(spi, f, NULL, 3);
}

/*
 * One echo frame of n bytes (n % 3 == 0, n >= 6): random bytes, last 24 bits
 * NOP (the only word the DAC executes). In daisy-chain mode SDO is SDIN
 * delayed by 24 clocks, so rx[k] must equal tx[k - 3].
 */
static int echo_once(struct capi_spi_device *spi, uint32_t n, uint32_t *bad)
{
	static uint8_t tx[STRESS_ECHO_MAX_LEN], rx[STRESS_ECHO_MAX_LEN];
	uint32_t k;
	int ret;

	for (k = 0; k < n - 3; k++)
		tx[k] = (uint8_t)xorshift();
	tx[n - 3] = tx[n - 2] = tx[n - 1] = 0;
	memset(rx, 0xEE, n);

	ret = xfer(spi, tx, rx, n);
	if (ret)
		return ret;
	for (k = 3; k < n; k++)
		if (rx[k] != tx[k - 3]) {
			if (*bad < 3)
				printf("       echo n=%" PRIu32 " @%" PRIu32 " %"
				       PRIu32 " Hz: rx %02x != tx %02x\r\n", n,
				       k, spi->max_speed_hz, rx[k], tx[k - 3]);
			(*bad)++;
			break;
		}

	return 0;
}

int stress_spi_echo(struct capi_spi_device *spi)
{
	/*
	 * Daisy-chain SDO is specified to 10 MHz (same as readback); 25/50 MHz
	 * run as info only (single-bit errors there are the DAC, not the link).
	 */
	static const uint32_t hz[] = {
		1000000U, 5000000U, 10000000U, 12500000U, 16666667U,
		25000000U, 50000000U
	};
	const uint32_t nhz = sizeof(hz) / sizeof(hz[0]);
	uint32_t bad[sizeof(hz) / sizeof(hz[0])] = { 0 };
	uint32_t cnt[sizeof(hz) / sizeof(hz[0])] = { 0 };
	uint32_t saved = spi->max_speed_hz, i, s, n, fails = 0;
	int ret;

	ret = dc_en(spi, 1);
	for (i = 0; i < STRESS_ECHO_ITERS && !ret; i++) {
		s = xorshift() % nhz;
		n = 3U * (2U + xorshift() % (STRESS_ECHO_MAX_LEN / 3U - 1U));
		spi->max_speed_hz = hz[s];
		cnt[s]++;
		ret = echo_once(spi, n, &bad[s]);
	}
	spi->max_speed_hz = saved;
	if (dc_en(spi, 0) && !ret)
		ret = -EIO;

	for (s = 0; s < nhz; s++) {
		printf("       echo %5" PRIu32 " kHz: %" PRIu32 "/%" PRIu32
		       " ok%s\r\n", hz[s] / 1000U, cnt[s] - bad[s], cnt[s],
		       hz[s] > STRESS_SDO_MAX_HZ ? " (info, > 10 MHz spec)" : "");
		if (hz[s] <= STRESS_SDO_MAX_HZ)
			fails += bad[s];
	}

	return ret ? ret : (fails ? -EIO : 0);
}

int stress_spi_timing(struct capi_spi_device *spi)
{
	static const uint32_t len[] = { 3U, 24U, 96U, 252U };
	static uint8_t tx[STRESS_ECHO_MAX_LEN];
	uint64_t t0, t1;
	uint32_t i, j;
	int ret = 0;

	/* All zero = NOP words; the DAC ignores them. */
	memset(tx, 0, sizeof(tx));
	for (j = 0; j < sizeof(len) / sizeof(len[0]) && !ret; j++) {
		ret = capi_uptime(&t0);
		for (i = 0; i < STRESS_TIMING_ITERS && !ret; i++)
			ret = xfer(spi, tx, NULL, len[j]);
		if (!ret)
			ret = capi_uptime(&t1);
		if (ret)
			break;
		printf("       PIO %3" PRIu32 " B @ %" PRIu32 " MHz: %" PRIu32
		       " ns/xfer, %" PRIu32 " kB/s (wire %" PRIu32 " kB/s)\r\n",
		       len[j], spi->max_speed_hz / 1000000U,
		       (uint32_t)((t1 - t0) * 1000U / STRESS_TIMING_ITERS),
		       (uint32_t)((uint64_t)len[j] * STRESS_TIMING_ITERS *
				  1000U / ((t1 - t0) ? (t1 - t0) : 1U)),
		       spi->max_speed_hz / 8000U);
	}

	return ret;
}

static int readback_ok(struct ad5766_capi_dev *dac, uint32_t *rb)
{
	int ret;

	ret = ad5766_capi_readback_reg(dac, 0, rb);
	if (ret)
		return ret;
	if (AD5766_CAPI_RB_CMD(*rb) != 0x8U || AD5766_CAPI_RB_DAC(*rb) != 0 ||
	    AD5766_CAPI_RB_SPAN(*rb) != (uint32_t)AD5766_CAPI_M_5V_TO_P_5V)
		return -EIO;

	return 0;
}

int stress_offload(struct ad5766_core *core,
		   const struct ad5766_core_init_param *base,
		   struct ad5766_capi_dev *dac)
{
	static const uint32_t frames[] = { 16U, 48U, 128U, 256U, 512U };
	static const uint32_t rates[] = {
		50000U, 100000U, 200000U, 400000U
	};
	struct ad5766_core_init_param p = *base;
	const uint32_t max_frames = base->length / (AD5766_CAPI_NUM_CH * 2U);
	uint64_t t0, t1, t_setup = 0, t_stop = 0;
	uint32_t c, f, rb = 0, bad = 0, echo_bad = 0, saved;
	int ret = 0, r;

	for (c = 0; c < STRESS_OFFLOAD_CYCLES; c++) {
		f = frames[xorshift() % (sizeof(frames) / sizeof(frames[0]))];
		if (f > max_frames)
			f = max_frames;
		p.length = f * AD5766_CAPI_NUM_CH * 2U;
		p.rate_hz = rates[xorshift() % (sizeof(rates) / sizeof(rates[0]))];

		(void)capi_uptime(&t0);
		ret = ad5766_core_setup(core, &p);
		(void)capi_uptime(&t1);
		t_setup += t1 - t0;
		if (ret) {
			printf("       cycle %" PRIu32 " setup %d (len %" PRIu32
			       ", %" PRIu32 " Hz)\r\n", c, ret,
			       (uint32_t)p.length, p.rate_hz);
			break;
		}
		capi_wait_ms(STRESS_OFFLOAD_RUN_MS);

		(void)capi_uptime(&t0);
		ret = ad5766_core_stop(core);
		(void)capi_uptime(&t1);
		t_stop += t1 - t0;
		if (ret) {
			printf("       cycle %" PRIu32 " stop %d\r\n", c, ret);
			break;
		}

		/* The bus must be clean for PIO right after the stop. */
		r = readback_ok(dac, &rb);
		if (r) {
			if (bad < 3)
				printf("       cycle %" PRIu32 " (len %" PRIu32
				       ", %" PRIu32 " Hz) readback 0x%06" PRIx32
				       " (%d)\r\n", c, (uint32_t)p.length,
				       p.rate_hz, rb, r);
			bad++;
		}
		saved = core->spi->max_speed_hz;
		core->spi->max_speed_hz = STRESS_SDO_MAX_HZ;
		r = dc_en(core->spi, 1);
		if (!r)
			r = echo_once(core->spi, 24U, &echo_bad);
		if (dc_en(core->spi, 0) && !r)
			r = -EIO;
		core->spi->max_speed_hz = saved;
		if (r) {
			ret = r;
			break;
		}
	}

	printf("       %" PRIu32 " start/stop cycles: readback bad %" PRIu32
	       ", echo bad %" PRIu32 ", setup avg %" PRIu32 " us, stop avg %"
	       PRIu32 " us\r\n", c, bad, echo_bad,
	       (uint32_t)(t_setup / (c ? c : 1U)),
	       (uint32_t)(t_stop / (c ? c : 1U)));

	return ret ? ret : ((bad || echo_bad) ? -EIO : 0);
}

int stress_clkgen(void)
{
#if AD5766_CLKGEN_CHECK
	static const uint32_t rates[] = {
		25000000U, 40000000U, 65000000U, 74250000U, 100000000U,
		108000000U, 148500000U, 162000000U
	};
	struct fpga_clkgen_config extra = {
		.base = AD5766_CLKGEN_BASEADDR,
		.parent_rate_hz = AD5766_CLKGEN_PARENT_HZ,
	};
	struct capi_clk_config cfg = {
		.ops = &fpga_capi_clkgen_ops,
		.name = "hdmi_clkgen",
		.chan_num = 0,
		.priv = &extra,
	};
	struct capi_clk_handle *clk = NULL;
	uint64_t rate, err, t0, t1, t_max = 0;
	uint32_t r, i, n = 0, bad = 0;
	int ret;

	ret = capi_clk_init(&clk, &cfg);
	if (ret)
		return ret;

	for (r = 0; r < STRESS_CLK_ROUNDS && !ret; r++)
		for (i = 0; i < sizeof(rates) / sizeof(rates[0]) && !ret; i++) {
			rate = 0;
			(void)capi_uptime(&t0);
			ret = capi_clk_set_rate(clk, rates[i]);
			if (!ret)
				ret = capi_clk_enable(clk);
			(void)capi_uptime(&t1);
			if (!ret)
				ret = capi_clk_get_rate(clk, &rate);
			if (ret) {
				printf("       clkgen %" PRIu32 " Hz: error %d\r\n",
				       rates[i], ret);
				break;
			}
			if (t1 - t0 > t_max)
				t_max = t1 - t0;
			err = rate > rates[i] ? rate - rates[i] : rates[i] - rate;
			if (err * 100U > rates[i]) {
				bad++;
				printf("       clkgen %" PRIu32 " Hz -> %" PRIu64
				       " Hz (out of 1 %%)\r\n", rates[i], rate);
			} else if (r == 0) {
				printf("       clkgen %" PRIu32 " Hz -> %" PRIu64
				       " Hz\r\n", rates[i], rate);
			}
			n++;
			ret = capi_clk_disable(clk);
		}

	printf("       clkgen %" PRIu32 " set/enable/disable, %" PRIu32
	       " out of tolerance, worst set+lock %" PRIu32 " us\r\n", n, bad,
	       (uint32_t)t_max);

	/* Leave it as the setup check left it. */
	if (!ret)
		ret = capi_clk_set_rate(clk, AD5766_CLKGEN_TEST_HZ);
	if (!ret)
		ret = capi_clk_enable(clk);
	(void)capi_clk_deinit(&clk);

	return ret ? ret : (bad ? -ERANGE : 0);
#else
	return 0;
#endif
}
