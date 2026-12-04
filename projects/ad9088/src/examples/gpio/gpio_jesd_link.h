/***************************************************************************//**
 *   @file   gpio_jesd_link.h
 *   @brief  JESD204 FSM device for a static FPGA link driven through GPIOs.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of Analog Devices, Inc. nor the names of its
 *    contributors may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY ANALOG DEVICES, INC. “AS IS” AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO
 * EVENT SHALL ANALOG DEVICES, INC. BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*******************************************************************************/

#ifndef __GPIO_JESD_LINK_H__
#define __GPIO_JESD_LINK_H__

#include <stdbool.h>
#include <stdint.h>
#include "no_os_gpio.h"
#include "jesd204.h"

#define GPIO_JESD_LINK_STATE_DATA	3

/**
 * @struct gpio_jesd_link_hdl
 * @brief Link parameters of the bitstream; LINK_SETUP fails on a mismatch.
 */
struct gpio_jesd_link_hdl {
	uint32_t lane_rate_khz;
	uint8_t encoder;		/* JESD204_ENCODER_8B10B / _64B66B */
	uint8_t lanes_per_link;		/* L */
	uint8_t converters_per_link;	/* M */
	uint8_t octets_per_frame;	/* F */
	uint16_t frames_per_multiframe;	/* K */
	uint8_t converter_resolution;	/* N */
	uint8_t bits_per_sample;	/* NP */
	uint8_t samples_per_frame;	/* S */
	uint8_t scrambling;
	uint8_t high_density;
	uint8_t subclass;
};

/**
 * @struct gpio_jesd_link_init
 * @brief Initialization parameters for one direction.
 */
struct gpio_jesd_link_init {
	const char *name;
	bool tx;
	/* Both are needed: the HDL ANDs them into one GTS refclk request. */
	struct no_os_gpio_init_param *refclk_ready[2];
	/* 0 skips the GTS PLL refclk buffer request */
	uint32_t gts_pll_base;
	struct no_os_gpio_init_param *xcvr_resetn;
	struct no_os_gpio_init_param *xcvr_ready;
	struct no_os_gpio_init_param *link_en;
	struct no_os_gpio_init_param *link_state[2];
	struct gpio_jesd_link_hdl hdl;
};

/**
 * @struct gpio_jesd_link
 * @brief Device descriptor.
 */
struct gpio_jesd_link {
	const char *name;
	bool tx;
	struct no_os_gpio_desc *refclk_ready[2];
	uint32_t gts_pll_base;
	struct no_os_gpio_desc *xcvr_resetn;
	struct no_os_gpio_desc *xcvr_ready;
	struct no_os_gpio_desc *link_en;
	struct no_os_gpio_desc *link_state[2];
	struct gpio_jesd_link_hdl hdl;
	struct jesd204_dev *jdev;
};

int gpio_jesd_link_init(struct gpio_jesd_link **link,
			const struct gpio_jesd_link_init *init);
int gpio_jesd_link_remove(struct gpio_jesd_link *link);

int gpio_jesd_link_get_state(struct gpio_jesd_link *link, uint8_t *state);
const char *gpio_jesd_link_state_str(struct gpio_jesd_link *link,
				     uint8_t state);
int gpio_jesd_link_wait_data(struct gpio_jesd_link *link, uint32_t polls,
			     uint8_t *state);
int gpio_jesd_link_restart(struct gpio_jesd_link *link);
int gpio_jesd_link_xcvr_ready(struct gpio_jesd_link *link, uint8_t *ready);

#endif /* __GPIO_JESD_LINK_H__ */
