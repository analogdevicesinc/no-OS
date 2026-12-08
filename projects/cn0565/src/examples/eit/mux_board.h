/***************************************************************************//**
 *   @file   mux_board.h
 *   @brief  Cross-point switch handling code.
 *   @author Kister Jimenez (kister.jimenez@analog.com)
 *   @author Darius Berghe (darius.berghe@analog.com)
********************************************************************************
 * Copyright (c) 2022-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef MUX_BOARD_H_
#define MUX_BOARD_H_
#include <stdint.h>
#include "no_os_i2c.h"
#include "ad5940.h"
#define ADG2128_MUX_SIZE 16
#define MUXBOARD_SIZE ADG2128_MUX_SIZE
enum muxbrd_variant {
	ADG2128MUXBOARD,
	ADG731MUXBOARD,
};

//Structure for electrode combinations. Each variable corresponds to each of the 4-pin measurement electrodes.
//example, if F_plus=0,  S_plus=1, S_minus=2, F_minus=3,means that F+, S+, S-, and F-are connected to electrodes
//0, 1, 2, and 3 respectively

struct electrode_combo {
	uint16_t F_plus;
	uint16_t S_plus;
	uint16_t S_minus;
	uint16_t F_minus;
};

void setMuxSwitch(struct no_os_i2c_desc *i2c, struct ad5940_dev *dev,
		  struct electrode_combo sw, uint16_t nElCount);

#endif /* MUX_BOARD_H_ */
