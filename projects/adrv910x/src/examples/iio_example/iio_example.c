/***************************************************************************//**
 *   @file   adrv910x/src/examples/iio_example/iio_example.c
 *   @brief  IIO example for the adrv910x project: expose the RX/TX ports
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
#include "iio_example.h"

#include "no_os_error.h"
#include "no_os_util.h"
#include "no_os_delay.h"

#include "iio_app.h"
#include "iio_axi_adc.h"
#include "iio_axi_dac.h"
#include "iio_adrv910x.h"
#include "xilinx_uart.h"

static uint16_t adc_buffers[ADRV910X_RX_MAX][ADC_BUFFER_SAMPLES *
		ADRV910X_I_Q_CHANNELS]
__attribute__((aligned(1024)));

static uint32_t dac_buffer[DAC_BUFFER_SAMPLES * ADRV910X_I_Q_CHANNELS]
__attribute__((aligned(1024)));

static int get_dac_sampling_frequency(struct axi_dac *dev, uint32_t chan,
				      uint64_t *sampling_freq_hz)
{
	if (!dev || dev->base != axi_tx.dac_init.base || !sampling_freq_hz)
		return -EINVAL;

	*sampling_freq_hz = axi_tx.rate;

	return 0;
}

/*
 * Expose every enabled RX port as an IIO device with a capture buffer and the
 * TX port, if enabled, as an IIO device with a transmit buffer.
 */
static int32_t iio_run(struct adrv910x_rf_phy *phy)
{
	struct iio_axi_adc_init_param adc_pars[ADRV910X_RX_MAX] = { 0 };
	struct iio_data_buffer iio_adc_buffers[ADRV910X_RX_MAX];
	/* One device per port, plus the transceiver itself */
	struct iio_app_device app_devices[ADRV910X_CHAN_MAX + 1] = { 0 };
	struct iio_adrv910x_init_param phy_par = { .adrv910x_phy = phy };
	struct iio_device *iio_descs[ADRV910X_CHAN_MAX + 1];
	struct iio_axi_adc_desc *adcs[ADRV910X_RX_MAX];
	struct iio_adrv910x_desc *phy_desc = NULL;
	struct iio_axi_dac_init_param dac_par = { 0 };
	struct iio_data_buffer iio_dac_buffer;
	struct iio_axi_dac_desc *dac = NULL;
	struct xil_uart_init_param platform_uart_init_par = {
		.type = UART_PS,
#ifdef SDT
		.base_addr = XPAR_XUARTPS_0_BASEADDR,
#endif
		.irq_id = UART_IRQ_ID
	};

	struct no_os_uart_init_param iio_uart_ip = {
		.device_id = UART_DEVICE_ID,
		.irq_id = UART_IRQ_ID,
		.baud_rate = UART_BAUDRATE,
		.size = NO_OS_UART_CS_8,
		.parity = NO_OS_UART_PAR_NO,
		.stop = NO_OS_UART_STOP_1_BIT,
		.extra = &platform_uart_init_par,
		.platform_ops = &xil_uart_ops
	};

	struct iio_app_desc *app;
	struct iio_app_init_param app_init_param = { 0 };
	uint32_t n = 0, n_adc = 0;
	int32_t c, ret;

	for (c = 0; c < ADRV910X_RX_MAX; c++) {
		if (!phy->channels[c]->enabled)
			continue;

		adc_pars[n].rx_adc = *adrv910x_rx_adc(phy, c);
		adc_pars[n].rx_dmac = *adrv910x_rx_dmac(phy, c);
#ifdef XILINX_PLATFORM
		adc_pars[n].dcache_invalidate_range =
			(void (*)(uint32_t, uint32_t))Xil_DCacheInvalidateRange;
#endif /* XILINX_PLATFORM */
		adc_pars[n].get_sampling_frequency = get_sampling_frequency;

		ret = iio_axi_adc_init(&adcs[n], &adc_pars[n]);
		if (ret < 0)
			goto error_adc;

		iio_adc_buffers[n].buff = adc_buffers[c];
		iio_adc_buffers[n].size = sizeof(adc_buffers[c]);
		iio_axi_adc_get_dev_descriptor(adcs[n], &iio_descs[n]);
		app_devices[n].name = (char *)axi_rx[c].adc_init.name;
		app_devices[n].dev = adcs[n];
		app_devices[n].dev_descriptor = iio_descs[n];
		app_devices[n].read_buff = &iio_adc_buffers[n];
		n++;
		n_adc++;
	}

	if (phy->channels[ADRV910X_TX]->enabled) {
		dac_par.tx_dac = phy->tx1_dac;
		dac_par.tx_dmac = phy->tx1_dmac;
#ifdef XILINX_PLATFORM
		dac_par.dcache_flush_range =
			(void (*)(uint32_t, uint32_t))Xil_DCacheFlushRange;
#endif /* XILINX_PLATFORM */
		dac_par.get_sampling_frequency = get_dac_sampling_frequency;

		ret = iio_axi_dac_init(&dac, &dac_par);
		if (ret < 0)
			goto error_adc;

		iio_dac_buffer.buff = dac_buffer;
		iio_dac_buffer.size = sizeof(dac_buffer);
		iio_axi_dac_get_dev_descriptor(dac, &iio_descs[n]);
		app_devices[n].name = (char *)axi_tx.dac_init.name;
		app_devices[n].dev = dac;
		app_devices[n].dev_descriptor = iio_descs[n];
		app_devices[n].write_buff = &iio_dac_buffer;
		n++;
	}

	ret = iio_adrv910x_init(&phy_desc, &phy_par);
	if (ret < 0)
		goto error_dac;

	iio_adrv910x_get_dev_descriptor(phy_desc, &iio_descs[n]);
	app_devices[n].name = (char *)"adrv9104";
	app_devices[n].dev = phy;
	app_devices[n].dev_descriptor = iio_descs[n];
	n++;

	app_init_param.devices = app_devices;
	app_init_param.nb_devices = n;
	app_init_param.uart_init_params = iio_uart_ip;

	ret = iio_app_init(&app, app_init_param);
	if (ret)
		goto error_phy;

	ret = iio_app_run(app);

	iio_app_remove(app);
error_phy:
	iio_adrv910x_remove(phy_desc);
error_dac:
	if (dac)
		iio_axi_dac_remove(dac);
error_adc:
	while (n_adc--)
		iio_axi_adc_remove(adcs[n_adc]);

	return ret;
}

/***************************************************************************//**
 * @brief IIO example: expose the RX/TX ports over the IIO UART backend.
 *
 * @return ret - Result of the example execution.
*******************************************************************************/
int example_main(void)
{
	struct adrv910x_rf_phy phy = { 0 };
	int ret;

	ret = adrv910x_common_init(&phy);
	if (ret)
		return ret;

	no_os_mdelay(100);

	ret = iio_run(&phy);
	if (ret < 0)
		printf("iio_run() failed with status %d\n", ret);
	else
		printf("Bye\n");

	adrv910x_common_remove(&phy);

	return ret;
}
