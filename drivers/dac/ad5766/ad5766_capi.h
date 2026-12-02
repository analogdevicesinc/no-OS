/***************************************************************************//**
 *   @file   ad5766_capi.h
 *   @brief  Header file of the AD5766 driver on CAPI (capi_spi, capi_gpio).
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef AD5766_CAPI_H_
#define AD5766_CAPI_H_

#include <stdint.h>
#include <stdbool.h>
#include "capi_spi.h"
#include "capi_gpio.h"

/* Commands (AD5766/AD5767 data sheet, Table 10). */
#define AD5766_CAPI_CMD_NOP_MUX_OUT		0x00U
#define AD5766_CAPI_CMD_SDO_CNTRL		0x01U
#define AD5766_CAPI_CMD_WR_IN_REG(x)		(0x10U | ((x) & 0xFU))
#define AD5766_CAPI_CMD_WR_DAC_REG(x)		(0x20U | ((x) & 0xFU))
#define AD5766_CAPI_CMD_SW_LDAC			0x30U
#define AD5766_CAPI_CMD_SPAN_REG		0x40U
#define AD5766_CAPI_CMD_WR_PWR_DAC		0x50U
#define AD5766_CAPI_CMD_WR_PWR_DITHER		0x51U
#define AD5766_CAPI_CMD_WR_DAC_REG_ALL		0x60U
#define AD5766_CAPI_CMD_SW_FULL_RESET		0x70U
#define AD5766_CAPI_CMD_READBACK_REG(x)		(0x80U | ((x) & 0xFU))
#define AD5766_CAPI_CMD_DITHER_SIG_1		0x90U
#define AD5766_CAPI_CMD_DITHER_SIG_2		0xA0U
#define AD5766_CAPI_CMD_INV_DITHER		0xB0U
#define AD5766_CAPI_CMD_DITHER_SCALE_1		0xC0U
#define AD5766_CAPI_CMD_DITHER_SCALE_2		0xD0U

/* Software full reset key (Table 10). */
#define AD5766_CAPI_RESET_KEY			0x1234U

/* Span register fields (Table 23). */
#define AD5766_CAPI_CFG_CLR(x)			(((x) & 0x3U) << 3)
#define AD5766_CAPI_SPAN(x)			(((x) & 0x7U) << 0)

/* SDO control. */
#define AD5766_CAPI_SDO_EN			0x1U

/* Readback data register (Table 32). */
#define AD5766_CAPI_RB_CMD(x)			(((x) >> 20) & 0xFU)
#define AD5766_CAPI_RB_DAC(x)			(((x) >> 16) & 0xFU)
#define AD5766_CAPI_RB_SPAN(x)			((x) & 0x7U)

/* Per-channel settings. */
#define AD5766_CAPI_LDAC(x)			(1U << ((x) & 0xFU))
#define AD5766_CAPI_PWDN(x)			(1U << ((x) & 0xFU))
#define AD5766_CAPI_N0(x)			(1U << (2 * ((x) & 0xFU)))
#define AD5766_CAPI_N1(x)			(2U << (2 * ((x) & 0xFU)))
#define AD5766_CAPI_INV_D(x)			(1U << ((x) & 0xFU))
#define AD5766_CAPI_75(x)			(1U << (2 * ((x) & 0xFU)))
#define AD5766_CAPI_50(x)			(2U << (2 * ((x) & 0xFU)))
#define AD5766_CAPI_25(x)			(3U << (2 * ((x) & 0xFU)))

/* SCLK limits (Table 4, note 1). */
#define AD5766_CAPI_MAX_WRITE_HZ		50000000U
#define AD5766_CAPI_MAX_READ_HZ			10000000U

/** Number of DAC channels. */
#define AD5766_CAPI_NUM_CH			16U

enum ad5766_capi_dac {
	AD5766_CAPI_DAC_0,
	AD5766_CAPI_DAC_1,
	AD5766_CAPI_DAC_2,
	AD5766_CAPI_DAC_3,
	AD5766_CAPI_DAC_4,
	AD5766_CAPI_DAC_5,
	AD5766_CAPI_DAC_6,
	AD5766_CAPI_DAC_7,
	AD5766_CAPI_DAC_8,
	AD5766_CAPI_DAC_9,
	AD5766_CAPI_DAC_10,
	AD5766_CAPI_DAC_11,
	AD5766_CAPI_DAC_12,
	AD5766_CAPI_DAC_13,
	AD5766_CAPI_DAC_14,
	AD5766_CAPI_DAC_15,
};

/**
 * Output span, S[2:0] codes of Table 24.
 * @note The legacy ad5766.h enum misses -10 V..+6 V, so its later names are
 *       shifted by one code (its M_10V_TO_P_10V programs -5 V..+5 V).
 */
enum ad5766_capi_span {
	AD5766_CAPI_M_20V_TO_0V = 0,
	AD5766_CAPI_M_16V_TO_0V = 1,
	AD5766_CAPI_M_10V_TO_0V = 2,
	AD5766_CAPI_M_12V_TO_P_14V = 3,
	AD5766_CAPI_M_16V_TO_P_10V = 4,
	AD5766_CAPI_M_10V_TO_P_6V = 5,
	AD5766_CAPI_M_5V_TO_P_5V = 6,
	AD5766_CAPI_M_10V_TO_P_10V = 7,
};

/** Power-up / clear condition, P[1:0] codes of Table 25. */
enum ad5766_capi_clr {
	AD5766_CAPI_ZERO = 0,
	AD5766_CAPI_MID = 1,
	AD5766_CAPI_FULL = 2,
};

/**
 * @struct ad5766_capi_dev
 * @brief AD5766 device. The SPI device and reset pin belong to the caller.
 */
struct ad5766_capi_dev {
	/** SPI device: mode 1, 24-bit frames, CS = SYNC. */
	struct capi_spi_device *spi;
	/** Active-low RESET pin, NULL if not wired. */
	struct capi_gpio_pin *reset;
	/** SDO enabled for daisy-chain. */
	bool daisy_chain_en;
	/** Span programmed at init. */
	enum ad5766_capi_span span;
};

/**
 * @struct ad5766_capi_init_param
 * @brief AD5766 init parameters.
 */
struct ad5766_capi_init_param {
	/** Initialized SPI device (controller already up). */
	struct capi_spi_device *spi;
	/** Reset pin (port already initialized), NULL if not wired. */
	struct capi_gpio_pin *reset;
	bool daisy_chain_en;
	enum ad5766_capi_clr clr;
	enum ad5766_capi_span span;
	uint16_t pwr_dac_setting;
	uint16_t pwr_dither_setting;
	uint32_t dither_signal_setting;
	uint16_t inv_dither_setting;
	uint32_t dither_scale_setting;
};

int ad5766_capi_cmd_write(struct ad5766_capi_dev *dev, uint8_t cmd,
			  uint16_t data);
int ad5766_capi_readback_reg(struct ad5766_capi_dev *dev,
			     enum ad5766_capi_dac dac, uint32_t *data);
int ad5766_capi_do_soft_reset(struct ad5766_capi_dev *dev);
int ad5766_capi_set_sw_ldac(struct ad5766_capi_dev *dev, uint16_t setting);
int ad5766_capi_set_clr_span(struct ad5766_capi_dev *dev,
			     enum ad5766_capi_clr clr,
			     enum ad5766_capi_span span);
int ad5766_capi_set_pwr_dac(struct ad5766_capi_dev *dev, uint16_t setting);
int ad5766_capi_set_pwr_dither(struct ad5766_capi_dev *dev, uint16_t setting);
int ad5766_capi_set_dither_signal(struct ad5766_capi_dev *dev,
				  uint32_t setting);
int ad5766_capi_set_inv_dither(struct ad5766_capi_dev *dev, uint16_t setting);
int ad5766_capi_set_dither_scale(struct ad5766_capi_dev *dev,
				 uint32_t setting);
int ad5766_capi_set_in_reg(struct ad5766_capi_dev *dev,
			   enum ad5766_capi_dac dac, uint16_t data);
int ad5766_capi_set_dac_reg(struct ad5766_capi_dev *dev,
			    enum ad5766_capi_dac dac, uint16_t data);
int ad5766_capi_set_dac_reg_all(struct ad5766_capi_dev *dev, uint16_t data);
int ad5766_capi_init(struct ad5766_capi_dev **device,
		     const struct ad5766_capi_init_param *init_param);
int ad5766_capi_remove(struct ad5766_capi_dev *dev);

#endif /* AD5766_CAPI_H_ */
