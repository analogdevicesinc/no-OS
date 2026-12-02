/***************************************************************************//**
 *   @file   camera_tft.h
 *   @brief  Lossless row-batched SSD2119 RGB565 camera writer.
 *   @author Victor Pascu (victor.pascu@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef CAMERA_TFT_H_
#define CAMERA_TFT_H_

#include <stdint.h>

void camera_tft_show_rgb565(int x0, int y0, uint8_t *image,
			    int width, int height);

void camera_tft_hard_reset(void);

void camera_tft_reinit(void);

#endif /* CAMERA_TFT_H_ */
