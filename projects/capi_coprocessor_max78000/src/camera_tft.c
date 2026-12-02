/***************************************************************************//**
 *   @file   camera_tft.c
 *   @brief  Stock SSD2119 driver used by the QVGA camera demo.
 *   @author Victor Pascu (victor.pascu@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "camera_ipc.h"
#include "camera_tft.h"

/* Keep the MSDK implementation and its private transfer framing unmodified. */
#include "tft_ssd2119.c"

/**
 * @brief Draw an RGB565 image from the camera on the TFT.
 * @param x0 - Horizontal position of the image on the panel.
 * @param y0 - Vertical position of the image on the panel.
 * @param image - RGB565 pixel data.
 * @param width - Image width in pixels.
 * @param height - Image height in pixels.
 */
void camera_tft_show_rgb565(int x0, int y0, uint8_t *image,
			    int width, int height)
{
	MXC_TFT_ShowImageCameraRGB565(x0, y0, image, width, height);
}

/**
 * @brief Hold the SSD2119 reset line low for 20 ms and wait for it to restart.
 */
void camera_tft_hard_reset(void)
{
	if (!reset_pin.port)
		return;

	/*
	 * The panel's analog state can collapse (washed-out picture, flicker) and
	 * survive the stock 20 us reset pulse, but not the board reset. Hold the
	 * reset line low for milliseconds, then give the boosters time to start.
	 */
	MXC_GPIO_OutClr(reset_pin.port, reset_pin.mask);
	MXC_Delay(20000);
	MXC_GPIO_OutSet(reset_pin.port, reset_pin.mask);
	MXC_Delay(150000);
}

/**
 * @brief Hard reset and reprogram the SSD2119 without touching its SPI setup.
 *
 * The panel is black until the next frame is drawn.
 */
void camera_tft_reinit(void)
{
	camera_tft_hard_reset();
	displayInit();
	/* The reset leaves undefined (white) memory; show black until redraw. */
	MXC_TFT_SetBackGroundColor(0);
}
