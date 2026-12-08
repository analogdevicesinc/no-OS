/***************************************************************************//**
 *   @file   iio_trigger_example.c
 *   @brief  Implementation of IIO trigger example for eval-adis1657x project.
 *   @author RBolboac (ramona.bolboaca@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "common_data.h"
#include "iio_app.h"
#include "parameters.h"
#include "iio_trigger.h"
#include "iio_adis1657x.h"
#include "no_os_print_log.h"

#define DATA_BUFFER_SIZE 400
#define ADIS1657X_GPIO_TRIG_NAME "adis16577-3-dev0"

uint8_t iio_data_buffer[DATA_BUFFER_SIZE * 13 * sizeof(int)];

/* GPIO trigger */
struct no_os_irq_init_param adis1657x_gpio_irq_ip = {
	.irq_ctrl_id = GPIO_IRQ_ID,
	.platform_ops = GPIO_IRQ_OPS,
	.extra = GPIO_IRQ_EXTRA,
};

struct iio_hw_trig_init_param adis1657x_gpio_trig_ip = {
	.irq_id = ADIS1657X_GPIO_TRIG_IRQ_ID,
	.irq_trig_lvl = NO_OS_IRQ_EDGE_RISING,
	.cb_info = {
		.event = NO_OS_EVT_GPIO,
		.peripheral = NO_OS_GPIO_IRQ,
		.handle = ADIS1657X_GPIO_CB_HANDLE,
	},
	.name = ADIS1657X_GPIO_TRIG_NAME,
};

/***************************************************************************//**
 * @brief IIO trigger example main execution.
 *
 * @return ret - Result of the example execution. If working correctly, will
 *               execute continuously function iio_app_run_with_trigs and will
 * 				 not return.
 ********************************************************************************/
int example_main()
{
	int ret;
	struct adis_iio_dev *adis1657x_iio_desc;
	struct iio_data_buffer data_buff = {
		.buff = (void *)iio_data_buffer,
		.size = DATA_BUFFER_SIZE * 13 * sizeof(int)
	};

	struct iio_hw_trig *adis1657x_trig_desc;
	struct no_os_irq_ctrl_desc *adis1657x_irq_desc;
	struct iio_app_desc *app;
	struct iio_app_init_param app_init_param = { 0 };

	/* Initialize interrupt controller */
	ret = no_os_irq_ctrl_init(&adis1657x_irq_desc, &adis1657x_gpio_irq_ip);
	if (ret)
		goto exit;

	ret = no_os_irq_set_priority(adis1657x_irq_desc, adis1657x_gpio_trig_ip.irq_id,
				     1);
	if (ret)
		goto exit;

	adis1657x_gpio_trig_ip.irq_ctrl = adis1657x_irq_desc;

	/* Initialize hardware trigger */
	ret = iio_hw_trig_init(&adis1657x_trig_desc, &adis1657x_gpio_trig_ip);
	if (ret)
		goto exit;

	ret = adis1657x_iio_init(&adis1657x_iio_desc, &adis1657x_ip,
				 adis1657x_trig_desc);
	if (ret)
		goto exit;

	/* List of devices */
	struct iio_app_device iio_devices[] = {
		{
			.name = "adis16577-3",
			.dev = adis1657x_iio_desc,
			.dev_descriptor = adis1657x_iio_desc->iio_dev,
			.read_buff = &data_buff,
		}
	};

	/* List of triggers */
	struct iio_trigger_init trigs[] = {
		IIO_APP_TRIGGER(ADIS1657X_GPIO_TRIG_NAME, adis1657x_trig_desc,
				&adis_iio_trig_desc)
	};

	app_init_param.devices = iio_devices;
	app_init_param.nb_devices = NO_OS_ARRAY_SIZE(iio_devices);
	app_init_param.uart_init_params = adis1657x_uart_ip;
	app_init_param.trigs = trigs;
	app_init_param.nb_trigs = NO_OS_ARRAY_SIZE(trigs);
	app_init_param.irq_desc = adis1657x_irq_desc;

	ret = iio_app_init(&app, app_init_param);
	if (ret)
		goto exit;

	/* Update the reference to iio_desc */
	adis1657x_trig_desc->iio_desc = app->iio_desc;

	ret = iio_app_run(app);

	iio_app_remove(app);

exit:
	adis1657x_iio_remove(adis1657x_iio_desc);
	iio_hw_trig_remove(adis1657x_trig_desc);
	no_os_irq_ctrl_remove(adis1657x_irq_desc);
	if (ret)
		pr_info("Error!\n");
	return ret;
}
