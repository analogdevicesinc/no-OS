/***************************************************************************//**
 *   @file   adrv910x_conv.c
 *   @brief  adrv910x AXI cores (axi_adrv9001) interface configuration.
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "no_os_error.h"
#include "no_os_print_log.h"
#include "no_os_delay.h"
#include "no_os_util.h"

#include "axi_adc_core.h"
#include "adrv910x.h"
#include "adi_adrv910x_ssi.h"

/*
 * The RX1, RX2 and TX cores are register windows of the same axi_adrv9001 IP,
 * so all of them are reached through phy->rx1_adc.
 */
#define ADI_RX2_REG_OFF			0x1000
#define ADI_TX1_REG_OFF			0x2000
#define ADI_TX_REG_RATE			0x4c
#define ADI_TX_REG_CTRL_2		0x48
#define ADI_TX_REG_CTRL_1		0x44
#define ADI_TX_REG_CHAN_CTRL_7(c)	(0x0418 + (c) * 0x40)
#define R1_MODE				NO_OS_BIT(2)
#define TX_R1_MODE			NO_OS_BIT(5)

#define AIM_AXI_REG(off, addr)		((off) + (addr))
#define NUM_LANES_MASK			NO_OS_GENMASK(12, 8)
#define NUM_LANES(x)			no_os_field_prep(NUM_LANES_MASK, x)
/* 1 selects SDR, 0 selects DDR. Only used in CMOS, LVDS is always DDR. */
#define SDR_DDR_MASK			NO_OS_BIT(16)
#define SDR_DDR(x)			no_os_field_prep(SDR_DDR_MASK, x)
#define IS_CMOS(cfg)			((cfg) & (AXI_ADC_CMOS_OR_LVDS_N))
#define TX_REF_CLK_MASK			NO_OS_GENMASK(11, 10)
#define TX_REF_CLK(x)			no_os_field_get(TX_REF_CLK_MASK, x)
#define TX_FLEX_REF_CLK_MASK		NO_OS_BIT(14)
#define TX_FLEX_REF_CLK(x)		no_os_field_get(TX_FLEX_REF_CLK_MASK, x)

static const char * const adrv910x_tx_clk[] = {
	"OWN REF", "RX1 REF", "RX2 REF"
};

/*
 * Find out which clock drives the TX SSI in the HDL. When it is the SSI clock
 * of an RX port, TX only works if both interfaces run at the same rate.
 */
static int adrv910x_axi_tx_ref_clk_check(const struct adrv910x_rf_phy *phy)
{
	const deviceProfile_t *profile = &phy->device_profile->profilePS1;
	const struct adrv910x_chan *tx = &phy->tx_channel.channel;
	uint32_t axi_config = 0, ref_clk, tx_rate, rx_rate;

	axi_adc_read(phy->rx1_adc,
		     AIM_AXI_REG(ADI_TX1_REG_OFF, AXI_ADC_REG_CONFIG),
		     &axi_config);

	if (TX_FLEX_REF_CLK(axi_config))
		ref_clk = TX_REF_CLK(axi_config);
	else
		/* only bit 10 matters in legacy designs */
		ref_clk = TX_REF_CLK(axi_config) & NO_OS_BIT(0);

	if (ref_clk >= NO_OS_ARRAY_SIZE(adrv910x_tx_clk))
		return -EINVAL;

	pr_info("TX SSI clk driven by %s (TX core config 0x%08lx)\n",
		adrv910x_tx_clk[ref_clk], (unsigned long)axi_config);

	if (!ref_clk)
		return 0;

	tx_rate = profile->txConfig[tx->idx].txInterfaceSampleRate;
	rx_rate = profile->rxConfig[ref_clk - 1].rxInterfaceSampleRate;

	if (!phy->rx_channels[ref_clk - 1].channel.enabled) {
		pr_err("TX SSI clk is driven by RX%lu, which the profile does not enable\n",
		       (unsigned long)ref_clk);
		return -EINVAL;
	}

	if (tx_rate != rx_rate) {
		pr_err("TX SSI clk is driven by RX%lu: TX rate %lu Hz and RX rate %lu Hz must match\n",
		       (unsigned long)ref_clk, (unsigned long)tx_rate,
		       (unsigned long)rx_rate);
		return -EINVAL;
	}

	return 0;
}

static uint32_t adrv910x_axi_port_off(uint32_t port)
{
	switch (port) {
	case ADRV910X_RX2:
		return ADI_RX2_REG_OFF;
	case ADRV910X_TX:
		return ADI_TX1_REG_OFF;
	default:
		return 0;
	}
}

/**
 * @brief Configure the SSI of the AXI core of a port.
 * @param phy - The device structure.
 * @param n_lanes - Number of lanes, as in the profile (ssiNumLane_e).
 * @param cmos_ddr - CMOS DDR enable, as in the profile.
 * @param port - ADRV910X_RX1, ADRV910X_RX2 or ADRV910X_TX.
 * @return 0 in case of success, negative error code otherwise.
 */
int adrv910x_axi_interface_set(const struct adrv910x_rf_phy *phy,
			       const uint8_t n_lanes, const bool cmos_ddr,
			       const uint32_t port)
{
	uint32_t reg_ctrl, reg_value = 0, off, divider = 0, lanes, div;
	const bool tx = port == ADRV910X_TX;

	if (!phy || port >= ADRV910X_CHAN_MAX)
		return -EINVAL;

	off = adrv910x_axi_port_off(port);
	reg_ctrl = tx ? ADI_TX_REG_CTRL_2 : AXI_ADC_REG_CNTRL;

	axi_adc_read(phy->rx1_adc, AIM_AXI_REG(off, reg_ctrl), &reg_value);
	reg_value &= ~(NUM_LANES_MASK | SDR_DDR_MASK);

	switch (n_lanes) {
	case SSI_1_LANE:
		lanes = 1;
		if (phy->ssi_type == SSI_TYPE_CMOS)
			reg_value |= SDR_DDR(!cmos_ddr);
		break;
	case SSI_2_LANE:
		if (phy->ssi_type == SSI_TYPE_CMOS)
			return -EINVAL;

		lanes = 2;
		break;
	case SSI_4_LANE:
		if (phy->ssi_type == SSI_TYPE_LVDS)
			return -EINVAL;

		lanes = 4;
		reg_value |= SDR_DDR(!cmos_ddr);
		break;
	default:
		return -EINVAL;
	}

	reg_value |= NUM_LANES(lanes);
	axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, reg_ctrl), reg_value);

	if (tx) {
		uint32_t ddr = cmos_ddr;

		axi_adc_read(phy->rx1_adc,
			     AIM_AXI_REG(off, AXI_ADC_REG_CLK_RATIO), &divider);
		/* in LVDS, data type is always DDR */
		if (phy->ssi_type == SSI_TYPE_LVDS)
			ddr = 1;

		div = lanes * (1 + ddr) * divider;
		if (!div || div > 32) {
			pr_err("TX: invalid AXI clock ratio %lu\n",
			       (unsigned long)divider);
			return -EINVAL;
		}

		axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, ADI_TX_REG_RATE),
			      32 / div - 1);
	}

	return 0;
}

/**
 * @brief Take the AXI core of a port out of reset or put it in reset.
 * @param phy - The device structure.
 * @param port - ADRV910X_RX1, ADRV910X_RX2 or ADRV910X_TX.
 * @param en - true to bring the core out of reset, false to reset it.
 */
void adrv910x_axi_interface_enable(const struct adrv910x_rf_phy *phy,
				   const uint32_t port, const bool en)
{
	uint32_t off = adrv910x_axi_port_off(port);

	if (en)
		/* bring axi core out of reset */
		axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, AXI_ADC_REG_RSTN),
			      AXI_ADC_RSTN | AXI_ADC_MMCM_RSTN);
	else
		/* reset axi core */
		axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, AXI_ADC_REG_RSTN), 0);
}

/**
 * @brief Configure the AXI cores of the ports the profile enables, as the
 *        profile says, and take them out of reset. Called by the driver at
 *        the end of the device initialization.
 * @param phy - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adrv910x_axi_ssi_configure(struct adrv910x_rf_phy *phy)
{
	const deviceProfile_t *profile;
	uint32_t axi_config = 0;
	uint32_t num_chan, port, off;
	uint32_t i;
	int ret;

	if (!phy || !phy->device_profile)
		return -EINVAL;

	profile = &phy->device_profile->profilePS1;
	num_chan = phy->rx1_adc->num_channels;

	/* set R1_MODE to 1 rf channel in all cores */
	axi_adc_write(phy->rx1_adc, AXI_ADC_REG_CNTRL, R1_MODE);
	axi_adc_write(phy->rx1_adc, AIM_AXI_REG(ADI_RX2_REG_OFF, AXI_ADC_REG_CNTRL),
		      R1_MODE);
	axi_adc_write(phy->rx1_adc, AIM_AXI_REG(ADI_TX1_REG_OFF, ADI_TX_REG_CTRL_2),
		      TX_R1_MODE);

	for (port = 0; port < ADRV910X_CHAN_MAX; port++) {
		const struct adrv910x_chan *chan = phy->channels[port];
		const ssiConfig_t *ssi;

		if (!chan || !chan->enabled)
			continue;

		if (port == ADRV910X_TX) {
			/*
			 * Reported but not fatal: RX still works with a TX
			 * clocked at the wrong rate.
			 */
			adrv910x_axi_tx_ref_clk_check(phy);
		}

		if (port == ADRV910X_TX)
			ssi = &profile->txConfig[chan->idx].txSsiConfig;
		else
			ssi = &profile->rxConfig[chan->idx].rxSsiConfig;

		/*
		 * The SSI type is set per core in the HDL: in the CMOS design,
		 * for instance, RX1 stays LVDS while RX2 and TX are CMOS. So
		 * check every enabled port against its own core.
		 */
		axi_adc_read(phy->rx1_adc,
			     AIM_AXI_REG(adrv910x_axi_port_off(port),
					 AXI_ADC_REG_CONFIG), &axi_config);
		if (!!IS_CMOS(axi_config) != (ssi->ssiType == SSI_TYPE_CMOS)) {
			pr_err("%s: HDL is built for %s, the profile is not\n",
			       port == ADRV910X_TX ? "TX" : (port ? "RX2" : "RX1"),
			       IS_CMOS(axi_config) ? "CMOS" : "LVDS");
			return -EINVAL;
		}

		ret = adrv910x_axi_interface_set(phy, ssi->numLaneSel,
						 ssi->ddrEn, port);
		if (ret)
			return ret;

		adrv910x_axi_interface_enable(phy, port, true);

		if (port == ADRV910X_TX)
			continue;

		off = adrv910x_axi_port_off(port);
		for (i = 0; i < num_chan; i++)
			axi_adc_write(phy->rx1_adc,
				      AIM_AXI_REG(off, AXI_ADC_REG_CHAN_CNTRL(i)),
				      AXI_ADC_FORMAT_SIGNEXT |
				      AXI_ADC_FORMAT_ENABLE | AXI_ADC_ENABLE);
	}

	no_os_mdelay(100);

	return 0;
}

/*
 * SSI interface tuning, ported from the navassa (ADRV9002) driver. For each
 * enabled port, a test pattern is sent over the SSI while sweeping the clock
 * and data delays of the port: the device generates it for RX and the AXI ADC
 * core checks it, the AXI DAC core generates it for TX and the device checks
 * it. The clock delay with the widest passing data delay window is kept, with
 * the data delay in the middle of that window.
 */
#define ADRV910X_SSI_DELAYS		8
/* AXI channels per core: I and Q */
#define ADRV910X_AXI_IQ_CHANNELS	2

static const char *adrv910x_port_name(uint32_t port)
{
	if (port == ADRV910X_TX)
		return "TX";

	return port ? "RX2" : "RX1";
}

static const ssiConfig_t *adrv910x_port_ssi(const struct adrv910x_rf_phy *phy,
		uint32_t port)
{
	const deviceProfile_t *profile = &phy->device_profile->profilePS1;
	const struct adrv910x_chan *chan = phy->channels[port];

	if (port == ADRV910X_TX)
		return &profile->txConfig[chan->idx].txSsiConfig;

	return &profile->rxConfig[chan->idx].rxSsiConfig;
}

/* Same choice as navassa: nibble ramp in CMOS, PRBS in LVDS */
static adi_adrv910x_SsiTestModeData_e
adrv910x_intf_test_pattern(const struct adrv910x_rf_phy *phy, uint32_t port)
{
	if (adrv910x_port_ssi(phy, port)->ssiType == SSI_TYPE_CMOS)
		return ADI_ADRV910X_SSI_TESTMODE_DATA_RAMP_NIBBLE;
	if (port != ADRV910X_TX)
		return ADI_ADRV910X_SSI_TESTMODE_DATA_PRBS15;
	/* low rate profiles do not play well with PRBS15 in the TX checker */
	if (phy->channels[port]->rate < 1000000)
		return ADI_ADRV910X_SSI_TESTMODE_DATA_PRBS7;

	return ADI_ADRV910X_SSI_TESTMODE_DATA_PRBS15;
}

static int adrv910x_intf_test_cfg(const struct adrv910x_rf_phy *phy,
				  uint32_t port, bool stop)
{
	const ssiConfig_t *ssi = adrv910x_port_ssi(phy, port);
	const struct adrv910x_chan *chan = phy->channels[port];
	adi_adrv910x_SsiTestModeData_e data = stop ?
					      ADI_ADRV910X_SSI_TESTMODE_DATA_NORMAL :
					      adrv910x_intf_test_pattern(phy, port);

	if (port == ADRV910X_TX) {
		adi_adrv910x_TxSsiTestModeCfg_t cfg = { .testData = data };

		return api_call(phy, adi_adrv910x_Ssi_Tx_TestMode_Configure,
				chan->number, ssi->ssiType,
				ssi->ssiDataFormatSel, &cfg);
	} else {
		adi_adrv910x_RxSsiTestModeCfg_t cfg = { .testData = data };

		return api_call(phy, adi_adrv910x_ssi_Rx_TestMode_Configure,
				chan->number, ssi->ssiType,
				ssi->ssiDataFormatSel, &cfg);
	}
}

/* Set the clock and data delays of one port, leaving the other ports as is */
static void adrv910x_intf_port_delays(const struct adrv910x_rf_phy *phy,
				      adi_adrv910x_SsiCalibrationCfg_t *delays,
				      uint32_t port, uint8_t clk, uint8_t data)
{
	const struct adrv910x_chan *chan = phy->channels[port];

	if (port == ADRV910X_TX) {
		delays->txClkDelay = clk;
		delays->txIDataDelay = data;
		delays->txQDataDelay = data;
		delays->txStrobeDelay = data;
	} else {
		delays->rxClkDelay[chan->idx] = clk;
		delays->rxIDataDelay[chan->idx] = data;
		delays->rxQDataDelay[chan->idx] = data;
		delays->rxStrobeDelay[chan->idx] = data;
	}
}

static int adrv910x_intf_change_delay(const struct adrv910x_rf_phy *phy,
				      uint32_t port, uint8_t clk, uint8_t data,
				      const adi_adrv910x_SsiCalibrationCfg_t *curr)
{
	/* Only the delays of this port change */
	adi_adrv910x_SsiCalibrationCfg_t delays = *curr;

	adrv910x_intf_port_delays(phy, &delays, port, clk, data);

	return api_call(phy, adi_adrv910x_Ssi_Delay_Configure,
			adrv910x_port_ssi(phy, port)->ssiType, &delays);
}

/*
 * Resynchronize the TX SSI after a delay change, as navassa does: reading the
 * TX SSI status with the fixed pattern keeps the HDL in sync on LVDS. In CMOS
 * the same call runs a debug capture that does not complete here, so it is
 * only done for LVDS.
 */
static int adrv910x_tx_fixup(const struct adrv910x_rf_phy *phy)
{
	const struct adrv910x_chan *chan = phy->channels[ADRV910X_TX];
	const ssiConfig_t *ssi = adrv910x_port_ssi(phy, ADRV910X_TX);
	adi_adrv910x_TxSsiTestModeCfg_t cfg = {
		.testData = ADI_ADRV910X_SSI_TESTMODE_DATA_FIXED_PATTERN,
	};
	adi_adrv910x_TxSsiTestModeStatus_t dummy;

	if (ssi->ssiType != SSI_TYPE_LVDS)
		return 0;

	return api_call(phy, adi_adrv910x_Ssi_Tx_TestMode_Status_Inspect,
			chan->number, ssi->ssiType, ssi->ssiDataFormatSel,
			&cfg, &dummy);
}

/* Returns 1 if the pattern was received with errors, 0 if not */
static int adrv910x_intf_check(const struct adrv910x_rf_phy *phy,
			       uint32_t port)
{
	uint32_t off = adrv910x_axi_port_off(port);
	uint32_t reg, c;
	int ret;

	if (port == ADRV910X_TX) {
		const struct adrv910x_chan *chan = phy->channels[port];
		const ssiConfig_t *ssi = adrv910x_port_ssi(phy, port);
		adi_adrv910x_TxSsiTestModeCfg_t cfg = {
			.testData = adrv910x_intf_test_pattern(phy, port),
		};
		adi_adrv910x_TxSsiTestModeStatus_t status = { 0 };

		ret = api_call(phy, adi_adrv910x_Ssi_Tx_TestMode_Status_Inspect,
			       chan->number, ssi->ssiType,
			       ssi->ssiDataFormatSel, &cfg, &status);
		if (ret)
			return ret;

		return status.dataError ? 1 : 0;
	}

	for (c = 0; c < ADRV910X_AXI_IQ_CHANNELS; c++)
		axi_adc_write(phy->rx1_adc,
			      AIM_AXI_REG(off, AXI_ADC_REG_CHAN_STATUS(c)),
			      AXI_ADC_PN_ERR | AXI_ADC_PN_OOS);

	no_os_udelay(5000);

	for (c = 0; c < ADRV910X_AXI_IQ_CHANNELS; c++) {
		axi_adc_read(phy->rx1_adc,
			     AIM_AXI_REG(off, AXI_ADC_REG_CHAN_STATUS(c)), &reg);
		if (reg)
			return 1;
	}

	return 0;
}

/* Select the test pattern in the AXI core of the port */
static void adrv910x_axi_test_pattern_set(const struct adrv910x_rf_phy *phy,
		uint32_t port, uint32_t *saved)
{
	adi_adrv910x_SsiTestModeData_e data = adrv910x_intf_test_pattern(phy,
					      port);
	uint32_t off = adrv910x_axi_port_off(port);
	uint32_t c, sel;

	for (c = 0; c < ADRV910X_AXI_IQ_CHANNELS; c++) {
		if (port == ADRV910X_TX) {
			/* DAC data source: 10 ramp nibble, 7 PN15, 6 PN7 */
			sel = data == ADI_ADRV910X_SSI_TESTMODE_DATA_RAMP_NIBBLE ?
			      10 : (data == ADI_ADRV910X_SSI_TESTMODE_DATA_PRBS7 ?
				    6 : 7);
			axi_adc_read(phy->rx1_adc,
				     AIM_AXI_REG(off, ADI_TX_REG_CHAN_CTRL_7(c)),
				     &saved[c]);
			axi_adc_write(phy->rx1_adc,
				      AIM_AXI_REG(off, ADI_TX_REG_CHAN_CTRL_7(c)),
				      sel);
		} else {
			sel = data == ADI_ADRV910X_SSI_TESTMODE_DATA_RAMP_NIBBLE ?
			      AXI_ADC_PN_RAMP_NIBBLE : AXI_ADC_PN15;
			axi_adc_read(phy->rx1_adc,
				     AIM_AXI_REG(off, AXI_ADC_REG_CHAN_CNTRL_3(c)),
				     &saved[c]);
			axi_adc_write(phy->rx1_adc,
				      AIM_AXI_REG(off, AXI_ADC_REG_CHAN_CNTRL_3(c)),
				      AXI_ADC_ADC_PN_SEL(sel));
		}
	}

	if (port == ADRV910X_TX)
		axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, ADI_TX_REG_CTRL_1), 1);
}

static void adrv910x_axi_test_pattern_restore(const struct adrv910x_rf_phy *phy,
		uint32_t port, const uint32_t *saved)
{
	uint32_t off = adrv910x_axi_port_off(port);
	uint32_t reg = port == ADRV910X_TX ? ADI_TX_REG_CHAN_CTRL_7(0) :
		       AXI_ADC_REG_CHAN_CNTRL_3(0);
	uint32_t c;

	for (c = 0; c < ADRV910X_AXI_IQ_CHANNELS; c++)
		axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, reg + c * 0x40),
			      saved[c]);

	if (port == ADRV910X_TX)
		axi_adc_write(phy->rx1_adc, AIM_AXI_REG(off, ADI_TX_REG_CTRL_1), 1);
}

/* Longest run of passing points in a row of the sweep */
static int adrv910x_intf_find_window(const uint8_t *field, uint8_t *start)
{
	int i, cnt = 0, begin = -1, max_cnt = 0;

	for (i = 0; i < ADRV910X_SSI_DELAYS; i++) {
		if (!field[i]) {
			if (begin == -1)
				begin = i;
			cnt++;
			continue;
		}

		if (cnt > max_cnt) {
			max_cnt = cnt;
			*start = begin;
		}
		begin = -1;
		cnt = 0;
	}

	if (cnt > max_cnt) {
		max_cnt = cnt;
		*start = begin;
	}

	return max_cnt;
}

static int adrv910x_intf_tune_port(const struct adrv910x_rf_phy *phy,
				   uint32_t port, uint8_t *clk_delay,
				   uint8_t *data_delay,
				   const adi_adrv910x_SsiCalibrationCfg_t *curr)
{
	uint8_t field[ADRV910X_SSI_DELAYS][ADRV910X_SSI_DELAYS] = { 0 };
	uint32_t saved[ADRV910X_AXI_IQ_CHANNELS];
	const bool tx = port == ADRV910X_TX;
	uint8_t clk, data, start = 0;
	int ret, cnt, max_cnt = 0;

	adrv910x_axi_test_pattern_set(phy, port, saved);

	if (!tx) {
		ret = adrv910x_intf_test_cfg(phy, port, false);
		if (ret)
			goto restore;
	}

	for (clk = 0; clk < ADRV910X_SSI_DELAYS; clk++) {
		for (data = 0; data < ADRV910X_SSI_DELAYS; data++) {
			ret = adrv910x_intf_change_delay(phy, port, clk, data,
							 curr);
			if (ret)
				goto restore;

			if (tx) {
				ret = adrv910x_tx_fixup(phy);
				if (ret)
					goto restore;
				/* restarting the test resets its counters */
				ret = adrv910x_intf_test_cfg(phy, port, false);
				if (ret)
					goto restore;
			}

			ret = adrv910x_intf_check(phy, port);
			if (ret < 0)
				goto restore;

			field[clk][data] = ret;
		}
	}

	pr_info("%s SSI tuning (clk delay rows, data delay columns, o = pass):\n",
		adrv910x_port_name(port));
	for (clk = 0; clk < ADRV910X_SSI_DELAYS; clk++) {
		char row[ADRV910X_SSI_DELAYS + 1];

		for (data = 0; data < ADRV910X_SSI_DELAYS; data++)
			row[data] = field[clk][data] ? '#' : 'o';
		row[ADRV910X_SSI_DELAYS] = '\0';
		pr_info("  clk %u: %s\n", clk, row);

		cnt = adrv910x_intf_find_window(field[clk], &start);
		if (cnt > max_cnt) {
			max_cnt = cnt;
			*clk_delay = clk;
			*data_delay = start + cnt / 2;
		}
	}

	ret = max_cnt ? 0 : -EIO;

restore:
	adrv910x_intf_test_cfg(phy, port, true);
	adrv910x_axi_test_pattern_restore(phy, port, saved);

	return ret;
}

/**
 * @brief Tune the SSI clock and data delays of every enabled port and apply
 *        the result. Called by the driver once the AXI cores are configured.
 * @param phy - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adrv910x_intf_tuning(struct adrv910x_rf_phy *phy)
{
	adi_adrv910x_SsiCalibrationCfg_t delays;
	uint8_t clk_delay = 0, data_delay = 0;
	uint32_t port;
	int ret;

	/* Start from the current delays: a port that is not tuned keeps its own */
	ret = api_call(phy, adi_adrv910x_Ssi_Delay_Inspect, phy->ssi_type,
		       &delays);
	if (ret)
		return ret;

	for (port = 0; port < ADRV910X_CHAN_MAX; port++) {
		const struct adrv910x_chan *chan = phy->channels[port];

		if (!chan || !chan->enabled)
			continue;

		/*
		 * A port that cannot be tuned keeps the default delays: the
		 * interface may still work, so this is not fatal.
		 */
		ret = adrv910x_intf_tune_port(phy, port, &clk_delay, &data_delay,
					      &delays);
		if (ret) {
			pr_warning("%s SSI tuning failed (%d), keeping the default delays\n",
				   adrv910x_port_name(port), ret);
			continue;
		}

		pr_info("%s SSI tuning: clk delay %u, data delay %u\n",
			adrv910x_port_name(port), clk_delay, data_delay);

		adrv910x_intf_port_delays(phy, &delays, port, clk_delay,
					  data_delay);
	}

	ret = api_call(phy, adi_adrv910x_Ssi_Delay_Configure, phy->ssi_type,
		       &delays);
	if (ret)
		return ret;

	if (phy->channels[ADRV910X_TX]->enabled)
		return adrv910x_tx_fixup(phy);

	return 0;
}

static int adrv910x_ssi_port_check(const struct adrv910x_rf_phy *phy,
				   uint32_t port)
{
	if (!phy || port >= ADRV910X_CHAN_MAX || !phy->channels[port])
		return -EINVAL;

	if (!phy->channels[port]->enabled)
		return -ENODEV;

	return 0;
}

int adrv910x_ssi_test_mode_set(struct adrv910x_rf_phy *phy, uint32_t port,
			       adi_adrv910x_SsiTestModeData_e mode,
			       uint32_t pattern)
{
	const struct adrv910x_chan *chan;
	const ssiConfig_t *ssi;
	int ret;

	ret = adrv910x_ssi_port_check(phy, port);
	if (ret)
		return ret;

	chan = phy->channels[port];
	ssi = adrv910x_port_ssi(phy, port);

	if (port == ADRV910X_TX) {
		adi_adrv910x_TxSsiTestModeCfg_t cfg = {
			.testData = mode,
			.fixedDataPatternToCheck = pattern,
		};

		ret = api_call(phy, adi_adrv910x_Ssi_Tx_TestMode_Configure,
			       chan->number, ssi->ssiType,
			       ssi->ssiDataFormatSel, &cfg);
		if (ret)
			return ret;

		phy->tx_channel.ssi_test_cfg = cfg;
	} else {
		adi_adrv910x_RxSsiTestModeCfg_t cfg = {
			.testData = mode,
			.fixedDataPatternToTransmit = pattern,
		};

		ret = api_call(phy, adi_adrv910x_ssi_Rx_TestMode_Configure,
			       chan->number, ssi->ssiType,
			       ssi->ssiDataFormatSel, &cfg);
		if (ret)
			return ret;
	}

	phy->channels[port]->ssi_test_mode = mode;
	phy->channels[port]->ssi_test_pattern = pattern;

	return 0;
}

int adrv910x_ssi_test_mode_status_get(struct adrv910x_rf_phy *phy,
				      adi_adrv910x_TxSsiTestModeStatus_t *status)
{
	const struct adrv910x_chan *chan;
	const ssiConfig_t *ssi;
	int ret;

	if (!status)
		return -EINVAL;

	ret = adrv910x_ssi_port_check(phy, ADRV910X_TX);
	if (ret)
		return ret;

	chan = phy->channels[ADRV910X_TX];
	ssi = adrv910x_port_ssi(phy, ADRV910X_TX);

	return api_call(phy, adi_adrv910x_Ssi_Tx_TestMode_Status_Inspect,
			chan->number, ssi->ssiType, ssi->ssiDataFormatSel,
			&phy->tx_channel.ssi_test_cfg, status);
}

int adrv910x_ssi_loopback_set(struct adrv910x_rf_phy *phy, uint32_t port,
			      bool enable)
{
	int ret;

	ret = adrv910x_ssi_port_check(phy, port);
	if (ret)
		return ret;

	ret = api_call(phy, adi_adrv910x_Ssi_Loopback_Set,
		       phy->channels[port]->number,
		       &phy->device_profile->profilePS1, enable);
	if (ret)
		return ret;

	phy->channels[port]->ssi_loopback = enable;

	return 0;
}
