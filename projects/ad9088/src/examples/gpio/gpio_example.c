/***************************************************************************//**
 *   @file   gpio_example.c
 *   @brief  DMA loopback example for a bitstream whose JESD204 link, transport
 *           layers and data offloads are controlled through GPIOs.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of Analog Devices, Inc. nor the names of its
 *    contributors may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY ANALOG DEVICES, INC. “AS IS” AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO
 * EVENT SHALL ANALOG DEVICES, INC. BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*******************************************************************************/

/*
 * dma_example.c for the nios_a5e bitstream built with JESD_STATIC_CONFIG,
 * TPL_EXT_CTRL and DO_EXT_CTRL: the JESD204 link, transceivers, transport
 * layers and data offloads are controlled through GPIOs, only the DMACs are
 * on the bus.
 */

#include "gpio_example.h"
#include "gpio_jesd_link.h"
#include "common_data.h"
#include "no_os_delay.h"
#include "no_os_gpio.h"
#include "no_os_print_log.h"
#include "no_os_util.h"
#include "no_os_axi_io.h"
#include "ad9088.h"
#include "adi_apollo_clk_mcs.h"
#include "jesd204.h"
#include "axi_dmac.h"
#include "axi_dac_core.h"
#include "parameters.h"

#ifndef CONFIG_ALTERA_PLATFORM_NIOSV
#error "gpio_example needs the nios_a5e GPIO-controlled bitstream"
#endif

#define LOOPBACK_SIDES		2
#define LOOPBACK_SIDE		0
#define LOOPBACK_CONVERTERS	4
#define CAPTURE_CONVERTERS	(LOOPBACK_CONVERTERS * LOOPBACK_SIDES)

#define DEFAULT_CNCO_RATE_DIV	8
#define DEFAULT_FNCO_HZ		0

#define TX_OFFLOAD_BYPASS	0
#define TX_TONE_PERIODS		617

#define DMA_SRC_WIDTH_BYTES	16
#define DMA_BUFFER_ALIGN	1024

#define RX_LINK_RECOVER		1
#define RX_LINK_ATTEMPTS	3

/* GTS PLL refclk buffer request, a write to the PHY reconfig window. */
#define GPIO_EXAMPLE_GTS_PLL_REQUEST	0

/* Must match the link parameters the nios_a5e bitstream was built with. */
#define GPIO_EXAMPLE_HDL_LINK {				\
	.lane_rate_khz = AD9088_LANE_RATE_KHZ,		\
	.encoder = JESD204_ENCODER_8B10B,		\
	.lanes_per_link = 2,				\
	.converters_per_link = 4,			\
	.octets_per_frame = 4,				\
	.frames_per_multiframe = 32,			\
	.converter_resolution = 16,			\
	.bits_per_sample = 16,				\
	.samples_per_frame = 1,				\
	.scrambling = 1,				\
	.high_density = 0,				\
	.subclass = AD9088_JESD_SUBCLASS,		\
}

static uint16_t adc_buffer_dma[ADC_BUFFER_SAMPLES * CAPTURE_CONVERTERS]
__attribute__((aligned(DMA_BUFFER_ALIGN)));

/* TX_OFFLOAD_MAX_BYTES must match the TX offload memory size. */
static uint32_t dac_buffer_dma[TX_OFFLOAD_MAX_BYTES / sizeof(uint32_t)]
__attribute__((aligned(DMA_BUFFER_ALIGN)));

static const unsigned int framer_link_id[LOOPBACK_SIDES] = {
	FRAMER_LINK_A0_RX,
	FRAMER_LINK_B0_RX,
};

static const unsigned int deframer_link_id[LOOPBACK_SIDES] = {
	DEFRAMER_LINK_A0_TX,
	DEFRAMER_LINK_B0_TX,
};

#define GPIO_IP(name, num, ex)			\
	static struct no_os_gpio_init_param name = {	\
		.number = (num),			\
		.platform_ops = GPIO_OPS,		\
		.extra = (ex),				\
	}

GPIO_IP(refclk_ready_rx_ip, GPIO_REFCLK_READY_RX, GPIO_EXTRA);
GPIO_IP(refclk_ready_tx_ip, GPIO_REFCLK_READY_TX, GPIO_EXTRA);
GPIO_IP(rx_xcvr_resetn_ip, GPIO_RX_XCVR_RESETN, GPIO_EXTRA);
GPIO_IP(tx_xcvr_resetn_ip, GPIO_TX_XCVR_RESETN, GPIO_EXTRA);
GPIO_IP(rx_link_en_ip, GPIO_RX_LINK_EN, GPIO_EXTRA);
GPIO_IP(tx_link_en_ip, GPIO_TX_LINK_EN, GPIO_EXTRA);
GPIO_IP(rx_xcvr_ready_ip, GPIO_RX_XCVR_READY, GPIO_IN_EXTRA);
GPIO_IP(tx_xcvr_ready_ip, GPIO_TX_XCVR_READY, GPIO_IN_EXTRA);
GPIO_IP(rx_link_state0_ip, GPIO_RX_LINK_STATE_0, GPIO_IN_EXTRA);
GPIO_IP(rx_link_state1_ip, GPIO_RX_LINK_STATE_1, GPIO_IN_EXTRA);
GPIO_IP(tx_link_state0_ip, GPIO_TX_LINK_STATE_0, GPIO_IN_EXTRA);
GPIO_IP(tx_link_state1_ip, GPIO_TX_LINK_STATE_1, GPIO_IN_EXTRA);
GPIO_IP(rx_do_resetn_ip, GPIO_RX_DO_RESETN, GPIO_BD_EXTRA);
GPIO_IP(tx_do_resetn_ip, GPIO_TX_DO_RESETN, GPIO_BD_EXTRA);
GPIO_IP(rx_do_bypass_ip, GPIO_RX_DO_BYPASS, GPIO_BD_EXTRA);
GPIO_IP(tx_do_bypass_ip, GPIO_TX_DO_BYPASS, GPIO_BD_EXTRA);
GPIO_IP(rx_do_overflow_ip, GPIO_RX_DO_OVERFLOW, GPIO_IN_EXTRA);
GPIO_IP(tx_do_underflow_ip, GPIO_TX_DO_UNDERFLOW, GPIO_IN_EXTRA);

static const struct gpio_jesd_link_init rx_link_ip = {
	.name = "rx_link",
	.tx = false,
	.refclk_ready = {&refclk_ready_rx_ip, &refclk_ready_tx_ip},
#if GPIO_EXAMPLE_GTS_PLL_REQUEST
	.gts_pll_base = GTS_PLL_RX_BASEADDR,
#endif
	.xcvr_resetn = &rx_xcvr_resetn_ip,
	.xcvr_ready = &rx_xcvr_ready_ip,
	.link_en = &rx_link_en_ip,
	.link_state = {&rx_link_state0_ip, &rx_link_state1_ip},
	.hdl = GPIO_EXAMPLE_HDL_LINK,
};

static const struct gpio_jesd_link_init tx_link_ip = {
	.name = "tx_link",
	.tx = true,
	.refclk_ready = {&refclk_ready_rx_ip, &refclk_ready_tx_ip},
#if GPIO_EXAMPLE_GTS_PLL_REQUEST
	.gts_pll_base = GTS_PLL_TX_BASEADDR,
#endif
	.xcvr_resetn = &tx_xcvr_resetn_ip,
	.xcvr_ready = &tx_xcvr_ready_ip,
	.link_en = &tx_link_en_ip,
	.link_state = {&tx_link_state0_ip, &tx_link_state1_ip},
	.hdl = GPIO_EXAMPLE_HDL_LINK,
};

/**
 * @struct gpio_example_offload
 * @brief GPIOs of one data offload.
 */
struct gpio_example_offload {
	struct no_os_gpio_desc *resetn;
	struct no_os_gpio_desc *bypass;
	struct no_os_gpio_desc *flag;	/* RX overflow / TX underflow */
};

/**
 * @brief Write a field of sys_gpio_bd in one store, so the transport layer
 *        never sees an intermediate channel mask.
 * @param shift - LSB of the field.
 * @param value - Field value, GPIO_BD_TPL_ENABLE_WIDTH bits.
 */
static void gpio_example_bd_field_write(uint32_t shift, uint32_t value)
{
	uint32_t mask = NO_OS_GENMASK(GPIO_BD_TPL_ENABLE_WIDTH - 1, 0) << shift;
	uint32_t data;

	no_os_axi_io_read(GPIO_BD_BASEADDR, 0, &data);
	data = (data & ~mask) | ((value << shift) & mask);
	no_os_axi_io_write(GPIO_BD_BASEADDR, 0, data);
}

/**
 * @brief Set the transport layer channel enables.
 * @param rx_mask - RX channels to capture.
 * @param tx_mask - TX channels to play from the DMA, the others send zero.
 */
static void gpio_example_tpl_enable(uint32_t rx_mask, uint32_t tx_mask)
{
	gpio_example_bd_field_write(GPIO_BD_RX_TPL_ENABLE_SHIFT, rx_mask);
	gpio_example_bd_field_write(GPIO_BD_TX_TPL_ENABLE_SHIFT, tx_mask);
}

static int gpio_example_get_output(struct no_os_gpio_desc **desc,
				   struct no_os_gpio_init_param *ip)
{
	int ret;

	ret = no_os_gpio_get(desc, ip);
	if (ret)
		return ret;

	return no_os_gpio_direction_output(*desc, NO_OS_GPIO_LOW);
}

static void gpio_example_offload_remove(struct gpio_example_offload *offload)
{
	no_os_gpio_remove(offload->resetn);
	no_os_gpio_remove(offload->bypass);
	no_os_gpio_remove(offload->flag);
	offload->resetn = NULL;
	offload->bypass = NULL;
	offload->flag = NULL;
}

/* The offload stays in reset until the first gpio_example_offload_rearm(). */
static int gpio_example_offload_init(struct gpio_example_offload *offload,
				     struct no_os_gpio_init_param *resetn_ip,
				     struct no_os_gpio_init_param *bypass_ip,
				     struct no_os_gpio_init_param *flag_ip)
{
	int ret;

	ret = gpio_example_get_output(&offload->resetn, resetn_ip);
	if (ret)
		goto error;

	ret = gpio_example_get_output(&offload->bypass, bypass_ip);
	if (ret)
		goto error;

	ret = no_os_gpio_get(&offload->flag, flag_ip);
	if (ret)
		goto error;

	ret = no_os_gpio_direction_input(offload->flag);
	if (ret)
		goto error;

	return 0;

error:
	gpio_example_offload_remove(offload);

	return ret;
}

/**
 * @brief Re-arm an offload: restart the store and clear its flow-error flag.
 * @param offload - Offload to re-arm.
 * @param bypass - Stream straight through instead of storing and replaying.
 * @return 0 on success, negative error code otherwise.
 */
static int gpio_example_offload_rearm(struct gpio_example_offload *offload,
				      bool bypass)
{
	int ret;

	ret = no_os_gpio_set_value(offload->resetn, NO_OS_GPIO_LOW);
	if (ret)
		return ret;

	ret = no_os_gpio_set_value(offload->bypass,
				   bypass ? NO_OS_GPIO_HIGH : NO_OS_GPIO_LOW);
	if (ret)
		return ret;

	no_os_udelay(10);

	return no_os_gpio_set_value(offload->resetn, NO_OS_GPIO_HIGH);
}

static bool gpio_example_offload_flag(struct gpio_example_offload *offload)
{
	uint8_t value = 0;

	no_os_gpio_get_value(offload->flag, &value);

	return value;
}

static void gpio_example_link_report(struct gpio_jesd_link *link)
{
	uint8_t state = 0;
	uint8_t ready = 0;

	gpio_jesd_link_get_state(link, &state);
	gpio_jesd_link_xcvr_ready(link, &ready);

	pr_info("%s: link %s, transceiver %s\n", link->name,
		gpio_jesd_link_state_str(link, state),
		ready ? "ready" : "NOT ready");
}

#if RX_LINK_RECOVER
/**
 * @brief Get the receive link back to DATA if MCS calibration dropped it,
 *        as dma_example_rx_link_recover() does.
 * @param phy - AD9088 device, for the Apollo side of the re-sync.
 * @param rx_link - Receive link device.
 * @return 0 if the link is in DATA, negative error code otherwise.
 */
static int gpio_example_rx_link_recover(struct ad9088_phy *phy,
					struct gpio_jesd_link *rx_link)
{
	uint32_t attempt;
	uint8_t state = 0;
	int ret;

	ret = gpio_jesd_link_restart(rx_link);
	if (ret)
		return ret;

	ret = gpio_jesd_link_wait_data(rx_link, 50, &state);
	pr_info("rx_link: re-CGS reached %s\n",
		gpio_jesd_link_state_str(rx_link, state));
	if (!ret)
		return 0;

	pr_info("rx_link: link is %s after the re-CGS, recovering\n",
		gpio_jesd_link_state_str(rx_link, state));

	for (attempt = 1; attempt <= RX_LINK_ATTEMPTS; attempt++) {
		ret = adi_apollo_clk_mcs_dyn_sync_rxtxlinks_sequence_run(
			      &phy->ad9088);
		if (ret)
			pr_err("Apollo link re-sync failed (%d)\n", ret);

		ret = gpio_jesd_link_restart(rx_link);
		if (ret)
			return ret;

		if (!gpio_jesd_link_wait_data(rx_link, 20, &state)) {
			pr_info("rx_link: link is DATA after %lu attempt%s\n",
				(unsigned long)attempt,
				(attempt == 1) ? "" : "s");
			return 0;
		}
	}

	pr_err("rx_link: link stuck at %s after %u attempts\n",
	       gpio_jesd_link_state_str(rx_link, state), RX_LINK_ATTEMPTS);

	return -EIO;
}
#endif

/**
 * @brief Put one side's NCOs on a known default frequency.
 * @param phy - AD9088 device.
 * @param side - Side to tune.
 * @return 0 on success, negative error code otherwise.
 */
static int gpio_example_set_default_nco(struct ad9088_phy *phy, uint8_t side)
{
	uint64_t dac_rate = phy->profile.dac_cfg[side].dac_sampling_rate_Hz;
	int64_t tx_cnco = 0;
	int64_t tx_fnco = 0;
	int64_t rx_cnco = 0;
	int64_t rx_fnco = 0;
	int64_t cnco_hz;
	uint8_t cddc;
	uint8_t fddc;
	int ret;

	cnco_hz = (int64_t)no_os_div_u64(dac_rate, DEFAULT_CNCO_RATE_DIV);

	for (cddc = 0; cddc < ADI_APOLLO_CDDCS_PER_SIDE; cddc++) {
		ret = ad9088_set_cnco_freq(phy, ADI_APOLLO_TX, side, cddc,
					   cnco_hz);
		if (!ret)
			ret = ad9088_set_cnco_freq(phy, ADI_APOLLO_RX, side,
						   cddc, cnco_hz);
		if (ret) {
			pr_err("Side %u: tuning CDDC/CDUC %u failed (%d)\n",
			       side, cddc, ret);
			return ret;
		}
	}

	for (fddc = 0; fddc < ADI_APOLLO_FDDCS_PER_SIDE; fddc++) {
		ret = ad9088_set_fnco_freq(phy, ADI_APOLLO_TX, side, fddc,
					   DEFAULT_FNCO_HZ);
		if (!ret)
			ret = ad9088_set_fnco_freq(phy, ADI_APOLLO_RX, side,
						   fddc, DEFAULT_FNCO_HZ);
		if (ret) {
			pr_err("Side %u: tuning FDDC/FDUC %u failed (%d)\n",
			       side, fddc, ret);
			return ret;
		}
	}

	for (fddc = 0; fddc < ADI_APOLLO_FDDCS_PER_SIDE; fddc++) {
		cddc = (fddc / 2) % ADI_APOLLO_CDDCS_PER_SIDE;

		ret = ad9088_get_cnco_freq(phy, ADI_APOLLO_TX, side, cddc,
					   &tx_cnco);
		if (!ret)
			ret = ad9088_get_fnco_freq(phy, ADI_APOLLO_TX, side,
						   fddc, &tx_fnco);
		if (!ret)
			ret = ad9088_get_cnco_freq(phy, ADI_APOLLO_RX, side,
						   cddc, &rx_cnco);
		if (!ret)
			ret = ad9088_get_fnco_freq(phy, ADI_APOLLO_RX, side,
						   fddc, &rx_fnco);
		if (ret) {
			pr_err("Side %u: reading back the NCOs failed (%d)\n",
			       side, ret);
			return ret;
		}

		if (tx_cnco != cnco_hz || rx_cnco != cnco_hz)
			pr_info("  Warning: side %u CDDC%u asked %ld Hz, tuned "
				"tx %ld rx %ld\n", side, cddc, (long)cnco_hz,
				(long)tx_cnco, (long)rx_cnco);

		if ((tx_cnco + tx_fnco) != (rx_cnco + rx_fnco)) {
			pr_err("Side %u CDDC%u/FDDC%u did not take the default "
			       "tuning: tx c/f %ld/%ld kHz  rx c/f %ld/%ld "
			       "kHz\n", side, cddc, fddc,
			       (long)no_os_div_s64(tx_cnco, 1000),
			       (long)no_os_div_s64(tx_fnco, 1000),
			       (long)no_os_div_s64(rx_cnco, 1000),
			       (long)no_os_div_s64(rx_fnco, 1000));
			return -EIO;
		}
	}

	pr_info("  Side %u NCOs: %u coarse at %ld kHz, %u fine at %ld Hz, tx "
		"and rx matched\n", side, (unsigned)ADI_APOLLO_CDDCS_PER_SIDE,
		(long)no_os_div_s64(cnco_hz, 1000),
		(unsigned)ADI_APOLLO_FDDCS_PER_SIDE, (long)DEFAULT_FNCO_HZ);

	return 0;
}

/* See dma_example_tone_sample(). */
static uint32_t gpio_example_tone_sample(uint32_t phase)
{
	uint32_t j = phase >> 25;
	int32_t frac = (int32_t)((phase >> 17) & 0xFF);
	int32_t i0 = (int16_t)(sine_lut_iq[j] & 0xFFFF);
	int32_t q0 = (int16_t)(sine_lut_iq[j] >> 16);
	int32_t i1 = (int16_t)(sine_lut_iq[j + 1] & 0xFFFF);
	int32_t q1 = (int16_t)(sine_lut_iq[j + 1] >> 16);
	int32_t iv = i0 + (((i1 - i0) * frac) >> 8);
	int32_t qv = q0 + (((q1 - q0) * frac) >> 8);

	return ((uint32_t)(uint16_t)qv << 16) | (uint16_t)iv;
}

static void gpio_example_fill_tone(uint8_t num_conv, uint32_t size)
{
	uint32_t words = size / sizeof(dac_buffer_dma[0]);
	uint32_t stride = num_conv / 2;
	uint32_t samples = stride ? words / stride : 0;
	uint32_t step;
	uint32_t i;

	if (!samples)
		return;

	step = (uint32_t)(((uint64_t)TX_TONE_PERIODS << 32) / samples);

	for (i = 0; i < words; i++)
		dac_buffer_dma[i] =
			gpio_example_tone_sample(step * (i / stride));
}

/**
 * @brief Start the transmit tone from memory, over the DMA.
 * @param tx_dmac - The transmit DMA controller.
 * @param tx_offload - The transmit data offload.
 * @param tx_num_conv - Converters the transmit link carries.
 * @param rx_mask - RX channel enables, rewritten alongside the TX ones.
 * @return 0 on success, negative error code otherwise.
 */
static int gpio_example_start_tx_dma(struct axi_dmac *tx_dmac,
				     struct gpio_example_offload *tx_offload,
				     uint8_t tx_num_conv, uint32_t rx_mask)
{
	struct axi_dma_transfer tx_transfer = {
		.cyclic = TX_OFFLOAD_BYPASS ? CYCLIC : NO,
		.src_addr = (uintptr_t)dac_buffer_dma,
	};
	uint32_t tx_lut_bytes;
	uint32_t tx_samples;
	uint32_t tx_size;
	int ret;

	tx_size = sizeof(dac_buffer_dma);
	tx_lut_bytes = NO_OS_ARRAY_SIZE(sine_lut_iq) * tx_num_conv *
		       sizeof(uint16_t);
	tx_size -= tx_size % tx_lut_bytes;

	if (!tx_size || tx_size % DMA_SRC_WIDTH_BYTES) {
		pr_err("TX size %lu is not a usable multiple of the %u byte "
		       "DMAC source width\n", (unsigned long)tx_size,
		       DMA_SRC_WIDTH_BYTES);
		return -EINVAL;
	}

	tx_samples = tx_size / (tx_num_conv * sizeof(uint16_t));

	gpio_example_fill_tone(tx_num_conv, tx_size);

	/* The DMA does not snoop the data cache. */
	alt_dcache_flush(dac_buffer_dma, tx_size);

	gpio_example_tpl_enable(rx_mask, NO_OS_GENMASK(tx_num_conv - 1, 0));

	ret = gpio_example_offload_rearm(tx_offload, TX_OFFLOAD_BYPASS);
	if (ret)
		return ret;

	pr_info("TX data offload: bypass %s\n",
		TX_OFFLOAD_BYPASS ? "enabled" : "disabled, replaying from "
		"offload memory");

	tx_transfer.size = tx_size;
	ret = axi_dmac_transfer_start(tx_dmac, &tx_transfer);
	if (ret) {
		pr_err("TX DMA transfer start failed (%d)\n", ret);
		return ret;
	}

	if (!TX_OFFLOAD_BYPASS) {
		ret = axi_dmac_transfer_wait_completion(tx_dmac, 1000);
		if (ret) {
			pr_err("TX DMA fill did not complete (%d)\n", ret);
			return ret;
		}
	}

	pr_info("GPIO_EXAMPLE Tx: address=%#lx samples=%lu channels=%u "
		"bits=%lu\n", (unsigned long)(uintptr_t)dac_buffer_dma,
		(unsigned long)tx_samples, tx_num_conv,
		(unsigned long)(8 * sizeof(uint16_t)));

	return 0;
}

int gpio_example_main(void)
{
	struct gpio_example_offload rx_offload = {0};
	struct gpio_example_offload tx_offload = {0};
	struct gpio_jesd_link *rx_link = NULL;
	struct gpio_jesd_link *tx_link = NULL;
	struct adf4382_dev *adf4382_dev;
	struct hmc7044_dev *hmc7044_dev;
	struct adf4030_dev *adf4030_dev;
	struct ad9088_phy *ad9088_phy;
	struct axi_dmac *rx_dmac;
	struct axi_dmac *tx_dmac;
	uint32_t rx_size;
	uint32_t rx_mask;
	uint8_t side_conv[LOOPBACK_SIDES] = {0};
	uint8_t side_first_conv[LOOPBACK_SIDES] = {0};
	unsigned int link_ids[2 * LOOPBACK_SIDES];
	unsigned int links_number = 0;
	unsigned int dev_idx;
	unsigned int link_idx;
	uint8_t link_conv;
	uint8_t tx_num_conv;
	uint8_t rx_num_conv;
	uint8_t side;
	uint8_t np;
	int ret = 0;

	struct jesd204_topology *topology;

	struct axi_dma_transfer rx_transfer = {
		.cyclic = NO,
		.dest_addr = (uintptr_t)adc_buffer_dma,
	};

	pr_info("Enter GPIO example\n");

	gpio_example_tpl_enable(0, 0);

	ret = adf4382_init(&adf4382_dev, &adf4382_ip);
	if (ret) {
		pr_info("ADF4382 initialization failed\n");
		goto error;
	}

	ret = hmc7044_init(&hmc7044_dev, &hmc7044_ip);
	if (ret) {
		pr_info("HMC7044 initialization failed\n");
		goto error_adf4382;
	}

	ret = adf4030_init(&adf4030_dev, &adf4030_ip);
	if (ret) {
		pr_info("ADF4030 initialization failed\n");
		goto error_hmc7044;
	}

	ret = ad9088_mcs_ops_bind(adf4030_dev, adf4382_dev);
	if (ret) {
		pr_info("MCS ops bind failed\n");
		goto error_adf4030;
	}

	ret = axi_dmac_init(&rx_dmac, &rx_dmac_ip);
	if (ret) {
		pr_info("RX DMAC initialization failed\n");
		goto error_adf4030;
	}

	ret = axi_dmac_init(&tx_dmac, &tx_dmac_ip);
	if (ret) {
		pr_info("TX DMAC initialization failed\n");
		goto error_rx_dmac;
	}

	ret = gpio_example_offload_init(&rx_offload,
					&rx_do_resetn_ip, &rx_do_bypass_ip,
					&rx_do_overflow_ip);
	if (ret) {
		pr_info("RX data offload GPIOs failed\n");
		goto error_tx_dmac;
	}

	ret = gpio_example_offload_init(&tx_offload,
					&tx_do_resetn_ip, &tx_do_bypass_ip,
					&tx_do_underflow_ip);
	if (ret) {
		pr_info("TX data offload GPIOs failed\n");
		goto error_offloads;
	}

	ret = gpio_jesd_link_init(&rx_link, &rx_link_ip);
	if (ret) {
		pr_info("RX link GPIOs failed\n");
		goto error_offloads;
	}

	ret = gpio_jesd_link_init(&tx_link, &tx_link_ip);
	if (ret) {
		pr_info("TX link GPIOs failed\n");
		goto error_rx_link;
	}

	ret = ad9088_init(&ad9088_phy, &ad9088_ip);
	if (ret) {
		pr_info("AD9088 initialization failed\n");
		goto error_tx_link;
	}

	for (side = 0; side < LOOPBACK_SIDES; side++) {
		if (ad9088_phy->profile.jtx[side].tx_link_cfg[0].link_in_use)
			link_ids[links_number++] = framer_link_id[side];
		if (ad9088_phy->profile.jrx[side].rx_link_cfg[0].link_in_use)
			link_ids[links_number++] = deframer_link_id[side];
	}

	if (!links_number) {
		pr_err("The profile has no JESD204 link in use\n");
		ret = -EINVAL;
		goto error_ad9088;
	}

	/* As in dma_example.c: provider first, link cores on side A only. */
	struct jesd204_topology_dev devs[] = {
		{
			.jdev = adf4030_dev->jdev,
			.is_sysref_provider = true,
		},
		{
			.jdev = hmc7044_dev->jdev,
		},
		{
			.jdev = rx_link->jdev,
			.link_ids = {FRAMER_LINK_A0_RX},
			.links_number = 1,
		},
		{
			.jdev = tx_link->jdev,
			.link_ids = {DEFRAMER_LINK_A0_TX},
			.links_number = 1,
		},
		{
			.jdev = ad9088_phy->jdev,
			.is_top_device = true,
		},
	};

	for (dev_idx = 0; dev_idx < NO_OS_ARRAY_SIZE(devs); dev_idx++) {
		if (devs[dev_idx].links_number)
			continue;

		for (link_idx = 0; link_idx < links_number; link_idx++)
			devs[dev_idx].link_ids[link_idx] = link_ids[link_idx];

		devs[dev_idx].links_number = links_number;
	}

	ret = jesd204_topology_init(&topology, devs, NO_OS_ARRAY_SIZE(devs));
	if (ret) {
		pr_info("JESD204 topology init failed\n");
		goto error_ad9088;
	}

	ret = jesd204_fsm_start(topology, JESD204_LINKS_ALL);
	if (ret) {
		pr_info("JESD204 FSM start failed\n");
		goto error_topology;
	}

#if RX_LINK_RECOVER
	ret = gpio_example_rx_link_recover(ad9088_phy, rx_link);
	if (ret)
		goto error_topology;
#endif

	np = ad9088_phy->profile.jtx[LOOPBACK_SIDE]
	     .tx_link_cfg[0].np_minus1 + 1;

	rx_num_conv = 0;

	for (side = 0; side < LOOPBACK_SIDES; side++) {
		if (!ad9088_phy->profile.jtx[side].tx_link_cfg[0].link_in_use)
			continue;

		link_conv = ad9088_phy->profile.jtx[side]
			    .tx_link_cfg[0].m_minus1 + 1;

		if (!link_conv || link_conv > LOOPBACK_CONVERTERS) {
			pr_err("Side %u converter count M=%u, this example "
			       "covers up to %u per side\n", side, link_conv,
			       LOOPBACK_CONVERTERS);
			ret = -EINVAL;
			goto error_topology;
		}

		side_first_conv[side] = rx_num_conv;
		side_conv[side] = link_conv;
		rx_num_conv += link_conv;
	}

	if (!rx_num_conv) {
		pr_err("No receive link in use, nothing to capture\n");
		ret = -EINVAL;
		goto error_topology;
	}

	tx_num_conv = 0;

	for (side = 0; side < LOOPBACK_SIDES; side++) {
		if (!ad9088_phy->profile.jrx[side].rx_link_cfg[0].link_in_use)
			continue;

		link_conv = ad9088_phy->profile.jrx[side]
			    .rx_link_cfg[0].m_minus1 + 1;

		if (!link_conv || link_conv > LOOPBACK_CONVERTERS ||
		    link_conv % 2) {
			pr_err("Side %u transmit converter count M=%u, this "
			       "example covers up to %u per side, in I/Q "
			       "pairs\n", side, link_conv, LOOPBACK_CONVERTERS);
			ret = -EINVAL;
			goto error_topology;
		}

		tx_num_conv += link_conv;
	}

	if (!tx_num_conv) {
		pr_err("No transmit link in use, nothing to replay\n");
		ret = -EINVAL;
		goto error_topology;
	}

	if (rx_num_conv > GPIO_BD_TPL_ENABLE_WIDTH ||
	    tx_num_conv > GPIO_BD_TPL_ENABLE_WIDTH) {
		pr_err("%u RX / %u TX converters, the enable fields hold %u\n",
		       rx_num_conv, tx_num_conv, GPIO_BD_TPL_ENABLE_WIDTH);
		ret = -EINVAL;
		goto error_topology;
	}

	rx_size = ADC_BUFFER_SAMPLES * rx_num_conv * sizeof(adc_buffer_dma[0]);

	pr_info("Capture geometry: M=%u NP=%u samples/conv=%lu bytes=%lu\n",
		rx_num_conv, np, (unsigned long)ADC_BUFFER_SAMPLES,
		(unsigned long)rx_size);

	for (side = 0; side < LOOPBACK_SIDES; side++) {
		if (!side_conv[side])
			continue;

		pr_info("  Side %u: converters %u..%u%s\n", side,
			side_first_conv[side],
			side_first_conv[side] + side_conv[side] - 1,
			(side == LOOPBACK_SIDE) ? "  <- reported window" : "");
	}

	if (!side_conv[LOOPBACK_SIDE])
		pr_info("  Warning: side %u is not in use in this profile, so "
			"its window is empty\n", LOOPBACK_SIDE);

	rx_mask = NO_OS_GENMASK(rx_num_conv - 1, 0);
	gpio_example_tpl_enable(rx_mask, 0);

	gpio_example_link_report(tx_link);
	gpio_example_link_report(rx_link);

	ad9088_link_status_dump(ad9088_phy);

	pr_info("Project configured\n\n");

	for (side = 0; side < LOOPBACK_SIDES; side++) {
		if (!ad9088_phy->profile.jtx[side].tx_link_cfg[0].link_in_use &&
		    !ad9088_phy->profile.jrx[side].rx_link_cfg[0].link_in_use)
			continue;

		ret = gpio_example_set_default_nco(ad9088_phy, side);
		if (ret)
			goto error_tpl;
	}

	ret = gpio_example_start_tx_dma(tx_dmac, &tx_offload, tx_num_conv,
					rx_mask);
	if (ret)
		goto error_tx_stream;

	no_os_mdelay(10);

	/* Right before the DMAC starts, so the store holds live data. */
	ret = gpio_example_offload_rearm(&rx_offload, false);
	if (ret)
		goto error_tx_stream;

	rx_transfer.size = rx_size;
	ret = axi_dmac_transfer_start(rx_dmac, &rx_transfer);
	if (ret) {
		pr_err("RX DMA transfer start failed (%d)\n", ret);
		goto error_tx_stream;
	}

	ret = axi_dmac_transfer_wait_completion(rx_dmac, 1000);

	alt_dcache_flush_no_writeback(adc_buffer_dma, rx_size);

	if (gpio_example_offload_flag(&tx_offload))
		pr_err("TX data offload underflowed: the DMA did not keep the DAC fed\n");
	if (gpio_example_offload_flag(&rx_offload))
		pr_err("RX data offload overflowed: converter data outran its store\n");

	if (ret) {
		pr_err("RX DMA transfer timed out (%d)\n", ret);
		goto error_tx_stream;
	}

	pr_info("GPIO_EXAMPLE Rx: address=%#lx samples=%lu channels=%u "
		"bits=%u\n", (unsigned long)(uintptr_t)adc_buffer_dma,
		(unsigned long)ADC_BUFFER_SAMPLES, rx_num_conv, np);

	pr_info("GPIO_EXAMPLE Rx side %u: first sample at byte %lu, stride %lu "
		"bytes, %u converters\n", LOOPBACK_SIDE,
		(unsigned long)(side_first_conv[LOOPBACK_SIDE] *
				sizeof(adc_buffer_dma[0])),
		(unsigned long)(rx_num_conv * sizeof(adc_buffer_dma[0])),
		side_conv[LOOPBACK_SIDE]);

	/* Park with the link up so the capture can be read from a debugger. */
	while (1);

error_tx_stream:
	axi_dmac_transfer_stop(tx_dmac);
error_tpl:
	gpio_example_tpl_enable(0, 0);
error_topology:
	jesd204_topology_remove(topology);
error_ad9088:
	ad9088_remove(ad9088_phy);
error_tx_link:
	gpio_jesd_link_remove(tx_link);
error_rx_link:
	gpio_jesd_link_remove(rx_link);
error_offloads:
	gpio_example_offload_remove(&tx_offload);
	gpio_example_offload_remove(&rx_offload);
error_tx_dmac:
	axi_dmac_remove(tx_dmac);
error_rx_dmac:
	axi_dmac_remove(rx_dmac);
error_adf4030:
	adf4030_remove(adf4030_dev);
error_hmc7044:
	hmc7044_remove(hmc7044_dev);
error_adf4382:
	adf4382_remove(adf4382_dev);
error:
	if (ret)
		pr_info("Error!\n");

	return ret;
}
