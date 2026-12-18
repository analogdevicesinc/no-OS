/***************************************************************************//**
 *   @file   iio_adrv910x.h
 *   @brief  Header file of iio_adrv910x
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef IIO_ADRV910X_H_
#define IIO_ADRV910X_H_

#include <stdio.h>
#include <stdbool.h>
#include "iio.h"
#include "iio_types.h"
#include "adrv910x.h"

/**
 * @struct iio_adrv910x_init_param
 * @brief Configuration structure.
 */
struct iio_adrv910x_init_param {
	/** adrv910x device instance pointer */
	struct adrv910x_rf_phy *adrv910x_phy;
};

/**
 * @struct iio_adrv910x_desc
 * @brief Structure holding iio descriptor.
 */
struct iio_adrv910x_desc {
	/** iio device descriptor */
	struct iio_device dev_descriptor;
	/** debug attributes, built at init as one name depends on the profile */
	struct iio_attribute *debug_attributes;
	/** name of the TX carrier debug attribute: tx0 or tx1, as in Linux */
	char tx_carrier_name[16];
};

int32_t iio_adrv910x_init(struct iio_adrv910x_desc **desc,
			  struct iio_adrv910x_init_param *init);
void iio_adrv910x_get_dev_descriptor(struct iio_adrv910x_desc *desc,
				     struct iio_device **dev_descriptor);
int32_t iio_adrv910x_remove(struct iio_adrv910x_desc *desc);

#endif /* IIO_ADRV910X_H_ */
