/***************************************************************************//**
 *   @file   iio_ltc2983.h
 *   @brief  Header file of IIO LTC2983 driver.
 *   @author John Erasmus Mari Geronimo (johnerasmusmari.geronimo@analog.com)
********************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef IIO_LTC2983_H_
#define IIO_LTC2983_H_

#include "iio.h"

struct ltc2983_iio_desc {
	struct ltc2983_desc *ltc2983_dev;
	struct iio_device *iio_dev;
};

struct ltc2983_iio_desc_init_param {
	struct ltc2983_init_param *ltc2983_desc_init_param;
};

int ltc2983_iio_init(struct ltc2983_iio_desc **,
		     struct ltc2983_iio_desc_init_param *);
int ltc2983_iio_remove(struct ltc2983_iio_desc *);

#endif
