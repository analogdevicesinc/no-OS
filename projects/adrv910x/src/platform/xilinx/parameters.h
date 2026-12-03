/***************************************************************************//**
 *   @file   adrv910x/src/platform/xilinx/parameters.h
 *   @brief  Platform dependent parameters.
 *   @author Ramona Alexandra Nechita (ramona.nechita@analog.com)
 *   @author George Mois (george.mois@analog.com)
********************************************************************************
 * Copyright 2020~2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#include "xparameters.h"

#ifndef ADRV9002_RX2TX2
#define IIO_DEV_COUNT 		2
#define IIO_DEV_CHANNELS	1
#else
#define IIO_DEV_COUNT 		1
#define IIO_DEV_CHANNELS	2
#endif

#define ADRV9001_I_Q_CHANNELS			(IIO_DEV_CHANNELS * 2)

#define DAC_BUFFER_SAMPLES 1024
#define ADC_BUFFER_SAMPLES 16384

#ifdef XPS_BOARD_ZCU102
#define GPIO_OFFSET			78
#else
#define GPIO_OFFSET			54
#endif

/* GPIO */
#define GPIO_RESET			(54 + GPIO_OFFSET)

/* SPI */
#define SPI_CS				0

#ifdef XPS_BOARD_ZCU102
#define SPI_DEVICE_ID			XPAR_PSU_SPI_0_DEVICE_ID
#define GPIO_DEVICE_ID			XPAR_PSU_GPIO_0_DEVICE_ID
#else
#define SPI_DEVICE_ID			XPAR_PS7_SPI_0_DEVICE_ID
#define GPIO_DEVICE_ID			XPAR_PS7_GPIO_0_DEVICE_ID
#endif

/* UART */
#define UART_DEVICE_ID			XPAR_XUARTPS_0_DEVICE_ID
#define UART_BAUDRATE			921600
#ifdef SDT
/*
 * SDT BSPs (Vitis 2025+) export the raw devicetree interrupt cell (e.g. 0x4015)
 * instead of the GIC interrupt ID. Convert it: ID field plus the SPI/PPI offset.
 */
#include "xinterrupt_wrap.h"
#define UART_IRQ_ID			(XGet_IntrId(XPAR_XUARTPS_0_INTERRUPTS) + \
					 XGet_IntrOffset(XPAR_XUARTPS_0_INTERRUPTS))
#elif defined(XPS_BOARD_ZCU102)
#define UART_IRQ_ID			XPAR_XUARTPS_0_INTR
#else
#define UART_IRQ_ID			XPAR_XUARTPS_1_INTR
#endif

/* Interrupt */
#define INTC_DEVICE_ID			XPAR_SCUGIC_SINGLE_DEVICE_ID

/* DMA Controller: axi_adrv910x_* in the ADRV910x HDL, axi_adrv9001_* in the
 * ADRV9001 HDL */
#ifdef XPAR_AXI_ADRV910X_RX1_DMA_BASEADDR
#define RX1_DMA_BASEADDR		XPAR_AXI_ADRV910X_RX1_DMA_BASEADDR
#define RX2_DMA_BASEADDR		XPAR_AXI_ADRV910X_RX2_DMA_BASEADDR
#define TX1_DMA_BASEADDR		XPAR_AXI_ADRV910X_TX1_DMA_BASEADDR
#else
#define RX1_DMA_BASEADDR		XPAR_AXI_ADRV9001_RX1_DMA_BASEADDR
#define RX2_DMA_BASEADDR		XPAR_AXI_ADRV9001_RX2_DMA_BASEADDR
#define TX1_DMA_BASEADDR		XPAR_AXI_ADRV9001_TX1_DMA_BASEADDR
#endif

/* AXI ADC/DAC */
#define RX1_ADC_BASEADDR		XPAR_AXI_ADRV9001_BASEADDR
#define RX2_ADC_BASEADDR		(XPAR_AXI_ADRV9001_BASEADDR + 0x1000)
#define TX1_DAC_BASEADDR		(XPAR_AXI_ADRV9001_BASEADDR + 0x2000)

#endif
