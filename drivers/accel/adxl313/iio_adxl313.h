/***************************************************************************//**
 *   @file   iio_adxl313.h
 *   @brief  Header file of IIO ADXL355 Driver.
 *   @author GMois (george.mois@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef IIO_ADXL313_H_
#define IIO_ADXL313_H_

#include "iio.h"

struct adxl313_iio_dev {
	struct adxl313_dev *adxl313_dev;
	struct iio_device *iio_dev;
	uint32_t active_channels;
	uint8_t no_of_active_channels;
};

struct adxl313_iio_dev_init_param {
	struct adxl313_init_param *adxl313_dev_init;
};

int adxl313_iio_init(struct adxl313_iio_dev **iio_dev,
		     struct adxl313_iio_dev_init_param *init_param);

int adxl313_iio_remove(struct adxl313_iio_dev *desc);

#endif /** IIO_ADXL313_H_ */
