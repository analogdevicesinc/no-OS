/***************************************************************************//**
 *   @file   iio_adis1654x.h
 *   @brief  Implementation of iio_adis1654x.h
 *   @author RBolboac (ramona.gradinariu@analog.com)
 *******************************************************************************
 * Copyright (c) 2024-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IIO_ADIS1654X_H_
#define IIO_ADIS1654X_H_

#include "iio_adis_internals.h"
#include "adis1654x.h"

/*! Initialize adis1654x iio device. */
int adis1654x_iio_init(struct adis_iio_dev **iio_dev,
		       struct adis_init_param *init_param);

/*! Remove adis1654x iio device. */
void adis1654x_iio_remove(struct adis_iio_dev *desc);

#endif
