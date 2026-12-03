/***************************************************************************//**
 *   @file   adrv910x/src/examples/dma_example/dma_example.c
 *   @brief  DMA example for the adrv910x project: transmit and capture
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2020-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include "common_data.h"
#include "dma_example.h"
#include "adi_adrv910x_ssi.h"

#include "no_os_print_log.h"
#include "no_os_error.h"
#include "no_os_util.h"
#include "no_os_delay.h"

static uint16_t adc_buffers[ADRV910X_RX_MAX][ADC_BUFFER_SAMPLES *
		ADRV910X_I_Q_CHANNELS]
__attribute__((aligned(1024)));

/*
 * TX keeps the data source set up by adrv910x_common_init(): the DDS tone of
 * tx_dac_channels. Nothing is pushed through the TX DMA.
 */
static void adrv910x_tx_dds(struct adrv910x_rf_phy *phy)
{
	printf("DMA_EXAMPLE %s: transmitting the DDS tone\n",
	       axi_tx.dac_init.name);

	/* Let the signal settle before any capture */
	no_os_mdelay(1000);
}

#ifdef ADRV910X_SSI_RAMP_TEST
/*
 * Check the RX SSI of one port with a known pattern: the device sends a 16-bit
 * ramp on the SSI and the AXI ADC core checks it on every sample (PN monitor).
 * This verifies the data interface bit by bit, independently of the RF path.
 */
static int adrv910x_ssi_ramp_test(struct adrv910x_rf_phy *phy, uint32_t port)
{
	const deviceProfile_t *profile = &phy->device_profile->profilePS1;
	const ssiConfig_t *ssi = &profile->rxConfig[port].rxSsiConfig;
	struct axi_adc *adc = *adrv910x_rx_adc(phy, port);
	adi_adrv910x_RxSsiTestModeCfg_t cfg = {
		.testData = ADI_ADRV910X_SSI_TESTMODE_DATA_RAMP_16_BIT,
	};
	uint32_t cntrl_3[ADRV910X_I_Q_CHANNELS];
	uint32_t status;
	uint32_t ch;
	int ret, err;

	for (ch = 0; ch < adc->num_channels; ch++)
		axi_adc_read(adc, AXI_ADC_REG_CHAN_CNTRL_3(ch), &cntrl_3[ch]);

	ret = api_call(phy, adi_adrv910x_ssi_Rx_TestMode_Configure,
		       phy->channels[port]->number, ssi->ssiType,
		       ssi->ssiDataFormatSel, &cfg);
	if (ret)
		return ret;

	err = axi_adc_pn_mon(adc, AXI_ADC_PN_RAMP_16, 10);
	printf("SSI_RAMP_TEST %s (%s, %u lane(s), %s): %s\n",
	       axi_rx[port].adc_init.name,
	       ssi->ssiType == SSI_TYPE_CMOS ? "CMOS" : "LVDS",
	       ssi->numLaneSel == SSI_4_LANE ? 4 :
	       ssi->numLaneSel == SSI_2_LANE ? 2 : 1,
	       ssi->ddrEn ? "DDR" : "SDR", err ? "FAIL" : "PASS");
	for (ch = 0; err && ch < adc->num_channels; ch++) {
		axi_adc_read(adc, AXI_ADC_REG_CHAN_STATUS(ch), &status);
		printf("  channel %lu: status 0x%02lx%s%s\n", (unsigned long)ch,
		       (unsigned long)status,
		       (status & AXI_ADC_PN_OOS) ? " PN_OOS" : "",
		       (status & AXI_ADC_PN_ERR) ? " PN_ERR" : "");
	}

	/* Back to normal data */
	cfg.testData = ADI_ADRV910X_SSI_TESTMODE_DATA_NORMAL;
	ret = api_call(phy, adi_adrv910x_ssi_Rx_TestMode_Configure,
		       phy->channels[port]->number, ssi->ssiType,
		       ssi->ssiDataFormatSel, &cfg);
	for (ch = 0; ch < adc->num_channels; ch++)
		axi_adc_write(adc, AXI_ADC_REG_CHAN_CNTRL_3(ch), cntrl_3[ch]);

	return ret ? ret : (err ? -EIO : 0);
}
#endif

/* Capture ADC_BUFFER_SAMPLES I/Q pairs of one RX port into its buffer */
static int adrv910x_capture(struct adrv910x_rf_phy *phy, uint32_t port)
{
	struct adrv910x_axi_rx *rx = &axi_rx[port];
	struct axi_adc *adc = *adrv910x_rx_adc(phy, port);
	struct axi_dmac *dmac = *adrv910x_rx_dmac(phy, port);
	struct axi_dma_transfer transfer = {
		.size = ADC_BUFFER_SIZE,
		.transfer_done = 0,
		.cyclic = NO,
		.src_addr = 0,
		.dest_addr = (uintptr_t)adc_buffers[port],
	};
	uint32_t timeout_ms;
	int ret;

	/* The narrowband rates are low: wait for the capture time plus margin */
	timeout_ms = (uint64_t)ADC_BUFFER_SAMPLES * 1000 / rx->rate + 500;

	ret = axi_adc_update_active_channels(adc,
					     NO_OS_GENMASK(ADRV910X_I_Q_CHANNELS - 1, 0));
	if (ret)
		return ret;

#ifdef XILINX_PLATFORM
	/* No dirty cache lines may be written back over the captured samples */
	Xil_DCacheInvalidateRange((uintptr_t)adc_buffers[port], ADC_BUFFER_SIZE);
#endif /* XILINX_PLATFORM */

	ret = axi_dmac_transfer_start(dmac, &transfer);
	if (ret)
		return ret;

	ret = axi_dmac_transfer_wait_completion(dmac, timeout_ms);
	if (ret)
		return ret;

#ifdef XILINX_PLATFORM
	Xil_DCacheInvalidateRange((uintptr_t)adc_buffers[port], ADC_BUFFER_SIZE);
#endif /* XILINX_PLATFORM */

	printf("DMA_EXAMPLE %s: address=%#lx samples=%lu channels=%u bits=%lu\n",
	       rx->adc_init.name, (uintptr_t)adc_buffers[port],
	       (unsigned long)ADC_BUFFER_SAMPLES * rx->adc_init.num_channels,
	       rx->adc_init.num_channels, 8 * sizeof(adc_buffers[port][0]));

	return 0;
}

/***************************************************************************//**
 * @brief DMA example: transmit the DDS tone and capture every RX port.
 *
 * @return ret - Result of the example execution.
*******************************************************************************/
int example_main(void)
{
	struct adrv910x_rf_phy phy = { 0 };
	uint32_t c;
	int ret;

	ret = adrv910x_common_init(&phy);
	if (ret)
		return ret;

	if (phy.channels[ADRV910X_TX]->enabled)
		adrv910x_tx_dds(&phy);

	for (c = 0; c < ADRV910X_RX_MAX; c++) {
		if (!phy.channels[c]->enabled)
			continue;

#ifdef ADRV910X_SSI_RAMP_TEST
		/* A failure is reported but the capture still runs */
		adrv910x_ssi_ramp_test(&phy, c);
#endif

		ret = adrv910x_capture(&phy, c);
		if (ret) {
			pr_err("%s: capture failed: %d\n",
			       axi_rx[c].adc_init.name, ret);
			goto out;
		}
	}

	printf("Bye\n");

out:
	if (ret)
		printf("Stopped with status %d\n", ret);
	adrv910x_common_remove(&phy);

	return ret;
}
