/***************************************************************************//**
 *   @file   iio_adxl367.h
 *   @brief  Header file of IIO ADXL367 Driver.
 *   @author Andrei Porumb (andrei.porumb@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef IIO_ADXL367_H_
#define IIO_ADXL367_H_

#include "iio.h"

struct adxl367_iio_dev {
	struct adxl367_dev *adxl367_dev;
	struct iio_device *iio_dev;
	uint32_t active_channels;
	uint8_t no_of_active_channels;
};

struct adxl367_iio_init_param {
	struct adxl367_init_param *adxl367_initial_param;
};

int adxl367_iio_init(struct adxl367_iio_dev **iio_dev,
		     struct adxl367_iio_init_param *init_param);

int adxl367_iio_remove(struct adxl367_iio_dev *desc);

#endif /** IIO_ADXL367_H_ */
