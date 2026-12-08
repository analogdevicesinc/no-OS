/***************************************************************************//**
* @file iio_example.c
* @brief Implementation of an example with the IIO interface
* @author Alexandru Ardelean (aardelean@baylibre.com)
********************************************************************************
* Copyright (c) 2024-2026 Analog Devices, Inc.
*
* SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <xil_cache.h>

#include "parameters.h"
#include "common_data.h"

#include "iio.h"
#include "ad7606.h"
#include "iio_ad7606.h"
#include "no_os_print_log.h"
#include "no_os_uart.h"
#include "xilinx_uart.h"
#include "iio_app.h"

#define AD7606X_FMC_SAMPLE_NO		(1000)
#define MAX_SIZE_BASE_ADDR		(AD7606X_FMC_SAMPLE_NO)

static struct xil_uart_init_param uart_extra_ip = {
#ifdef XPAR_XUARTLITE_NUM_INSTANCES
	.type = UART_PL,
#ifdef SDT
	.base_addr = XPAR_XUARTLITE_0_BASEADDR,
#endif
#else
	.type = UART_PS,
#ifdef SDT
	.base_addr = XPAR_XUARTPS_0_BASEADDR,
#endif
	.irq_id = UART_IRQ_ID
#endif
};

static struct no_os_uart_init_param iio_uart_ip = {
	.device_id = UART_DEVICE_ID,
	.irq_id = UART_IRQ_ID,
	.asynchronous_rx = true,
	.baud_rate = UART_BAUDRATE,
	.size = NO_OS_UART_CS_8,
	.parity = NO_OS_UART_PAR_NO,
	.stop = NO_OS_UART_STOP_1_BIT,
	.extra = &uart_extra_ip,
	.platform_ops = UART_OPS,
};

/***************************************************************************//**
* @brief main
*******************************************************************************/
int main(void)
{
	struct ad7606_init_param *init_param;
	struct ad7606_iio_dev *dev;
	struct iio_app_init_param app_init_param = {0};
	struct iio_app_desc *app;
	int ret;

	struct iio_data_buffer adc_buff = {
		.buff = (void *)ADC_DDR_BASEADDR,
		.size = MAX_SIZE_BASE_ADDR,
	};

	Xil_ICacheEnable();
	Xil_DCacheEnable();

	if (AD7606X_MODE == AD7606X_MODE_PARALLEL) {
		pr_info("AD7606X Reference Design - Parallel interface.\n");
		init_param = &ad7606x_init_param_parallel;
	} else {
		pr_info("AD7606X Reference Design - Serial interface.\n");
		init_param = &ad7606x_init_param_serial;
	}

	ret = ad7606_iio_init(&dev, init_param);
	if (ret) {
		pr_err("Error initializing.\n");
		return ret;
	}

	struct iio_app_device iio_devices[] = {
		IIO_APP_DEVICE("ad7606x", dev,
			       dev->iio_dev, &adc_buff, NULL, NULL)
	};

	app_init_param.devices = iio_devices;
	app_init_param.nb_devices = NO_OS_ARRAY_SIZE(iio_devices);
	app_init_param.uart_init_params = iio_uart_ip;

	ret = iio_app_init(&app, app_init_param);
	if (ret) {
		pr_err("Error: iio_app_init: %d\n", ret);
		goto err_ad7606_remove;
	}

	ret = iio_app_run(app);
	if (ret) {
		pr_err("Error: iio_app_run: %d\n", ret);
		goto error;
	}

error:
	iio_app_remove(app);

err_ad7606_remove:
	ad7606_iio_remove(dev);

	return ret;
}
