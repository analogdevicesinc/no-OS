/***************************************************************************//**
 *   @file   adis1650x.h
 *   @brief  Implementation of adis1650x.h
 *   @author RBolboac (ramona.bolboaca@analog.com)
 *******************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef ADIS1650X_H_
#define ADIS1650X_H_

#include "adis.h"

#define ADIS1650X_ID_NO_OFFSET(x) ((x) - ADIS16500)

extern const struct adis_chip_info adis1650x_chip_info;

#endif
