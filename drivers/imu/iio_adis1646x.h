/***************************************************************************//**
 *   @file   iio_adis1646x.h
 *   @brief  Implementation of iio_adis1646x.h
 *   @author RBolboac (ramona.gradinariu@analog.com)
 *******************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IIO_ADIS1646X_H_
#define IIO_ADIS1646X_H_

#include "iio_adis_internals.h"
#include "adis1646x.h"

/*! Initialize adis1646x iio device. */
int adis1646x_iio_init(struct adis_iio_dev **iio_dev,
		       struct adis_init_param *init_param);

/*! Remove adis1646x iio device. */
void adis1646x_iio_remove(struct adis_iio_dev *desc);

#endif
