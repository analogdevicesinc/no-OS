/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  Board parameters of the ad5766-sdz-capi project (ZedBoard,
 *           hdl/projects/ad5766_sdz/zed).
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include <xparameters.h>

/*
 * Base addresses. The XPAR_* names are the SDT ones for the ad5766_sdz block
 * design; the fallbacks are the addresses of hdl/projects/ad5766_sdz/zed.
 */
#ifdef XPAR_SPI_AXI_BASEADDR
#define AD5766_SPI_ENGINE_BASEADDR	XPAR_SPI_AXI_BASEADDR
#else
#define AD5766_SPI_ENGINE_BASEADDR	0x44A00000U
#endif

#ifdef XPAR_SPI_AXI_AD5766_BASEADDR
#define AD5766_CORE_BASEADDR		XPAR_SPI_AXI_AD5766_BASEADDR
#else
#define AD5766_CORE_BASEADDR		0x44A10000U
#endif

#ifdef XPAR_AXI_AD5766_DAC_DMA_BASEADDR
#define AD5766_DMA_BASEADDR		XPAR_AXI_AD5766_DAC_DMA_BASEADDR
#else
#define AD5766_DMA_BASEADDR		0x44A20000U
#endif

/* HDMI pixel clock CLKGEN of the ZedBoard base design (unused by the DAC). */
#ifdef XPAR_AXI_HDMI_CLKGEN_BASEADDR
#define AD5766_CLKGEN_BASEADDR		XPAR_AXI_HDMI_CLKGEN_BASEADDR
#else
#define AD5766_CLKGEN_BASEADDR		0x79000000U
#endif
/* axi_hdmi_clkgen/clk = sys_200m_clk (FCLK_CLK1). */
#define AD5766_CLKGEN_PARENT_HZ		200000000U
/* 1080p60 pixel clock, the rate the HDMI core is normally run at. */
#define AD5766_CLKGEN_TEST_HZ		148500000U
/* Set to 0 to skip the CLKGEN check. */
#define AD5766_CLKGEN_CHECK		1

/* SPI Engine, sequencer and DMA all run on sys_cpu_clk (FCLK_CLK0). */
#define AD5766_SPI_ENGINE_REF_CLK_HZ	100000000U
#define AD5766_SPI_CS			0U
/*
 * 25 MHz: 50 MHz (the data sheet write maximum) corrupts frames through the
 * SDP-I-FMC on hardware (span/command bits flip during streaming). The legacy
 * project also ran at 25 MHz (its clk_div formula halves the request).
 */
#define AD5766_SPI_SPEED_HZ		25000000U

/* RESET: EMIO gpio_o[32] -> global XGpioPs pin 54 + 32. */
#define AD5766_GPIO_IDENTIFIER		XPAR_XGPIOPS_0_BASEADDR
#define AD5766_GPIO_RESET_PIN		(54U + 32U)

/*
 * Sequencer frame rate: one 24-bit DAC write per pulse, the 16 channels in
 * turn, so each channel updates at AD5766_FRAME_RATE_HZ / 16 (25 kHz). A
 * 24-bit frame at 25 MHz plus CS overhead fits the 2.5 us period. Data sheet t15 (SYNC to SYNC for DAC
 * register updates) is 5 us typ; lower this if outputs look under-settled.
 */
#define AD5766_FRAME_RATE_HZ		400000U

#endif /* PARAMETERS_H_ */
