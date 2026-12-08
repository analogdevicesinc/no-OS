/***************************************************************************//**
*   @file   iio_adg2128.h
*   @brief  Header file of iio_adg2128
*   @author Darius Berghe (darius.berghe@analog.com)
********************************************************************************
* Copyright (c) 2020-2026 Analog Devices, Inc.
*
* SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef IIO_ADG2128_H_
#define IIO_ADG2128_H_

#include "iio.h"

struct adg2128_iio_dev {
	struct iio_device *iio_dev;
	struct no_os_i2c_desc *i2c_desc;
};

int32_t adg2128_iio_init(struct adg2128_iio_dev **iio_dev,
			 struct no_os_i2c_desc *i2c_desc);
int32_t adg2128_iio_remove(struct adg2128_iio_dev *desc);

#endif /** IIO_ADG2128_H_ */
