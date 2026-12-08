/********************************************************************************
 *   @file   iio_example.c
 *   @brief  IIO example code for the max31827 project
 *   @author John Erasmus Mari Geronimo (johnerasmusmari.geronimo@analog.com)
 ********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/
#include "common_data.h"
#include "no_os_print_log.h"
#include "iio_app.h"

/*******************************************************************************
 * @brief IIO example main execution.
 *
 * @return ret - Result of the example execution. If working correctly, will
 *               execute continuously function iio_app_run and will not return.
 *******************************************************************************/
int example_main()
{
	int ret;
	struct max31827_iio_device *max31827_iio_dev;
	struct max31827_iio_init_param max31827_iio_ip;
	struct iio_app_desc *app;
	struct iio_app_init_param app_init_param = {0};

	max31827_iio_ip.init_param = &max31827_ip;
	ret = max31827_iio_init(&max31827_iio_dev, &max31827_iio_ip);
	if (ret)
		return ret;

	struct iio_app_device iio_devices[] = {
		{
			.name = "max31827",
			.dev = max31827_iio_dev,
			.dev_descriptor = max31827_iio_dev->iio_dev,
		},
	};

	app_init_param.devices = iio_devices;
	app_init_param.nb_devices = NO_OS_ARRAY_SIZE(iio_devices);
	app_init_param.uart_init_params = uip;

	ret = iio_app_init(&app, app_init_param);
	if (ret)
		goto error;

	ret = iio_app_run(app);
	if (ret)
		pr_err("Error: iio_app_run: %d\r\n", ret);

	iio_app_remove(app);
error:
	max31827_iio_remove(max31827_iio_dev);
	return ret;
}
