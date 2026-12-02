/***************************************************************************//**
 *   @file   sim_fpga_jesd.h
 *   @brief  GPIO-driven stand-in for the FPGA JESD204 link cores (simulation
 *           test of a design whose link cores are not on the processor bus).
 *   @author Analog Devices, Inc.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef SIM_FPGA_JESD_H_
#define SIM_FPGA_JESD_H_

#include <stdbool.h>
#include "jesd204.h"

/*
 * GPIO lines of the stand-in, per direction: outputs drive the transceiver
 * reset and the link enable; inputs report transceiver ready and link up.
 * The simulation's GPIO model makes the inputs follow the outputs.
 */
#define SIM_FPGA_GPIO_RX_XCVR_RST	64
#define SIM_FPGA_GPIO_RX_XCVR_READY	65
#define SIM_FPGA_GPIO_RX_LINK_EN	66
#define SIM_FPGA_GPIO_RX_LINK_UP	67
#define SIM_FPGA_GPIO_TX_XCVR_RST	68
#define SIM_FPGA_GPIO_TX_XCVR_READY	69
#define SIM_FPGA_GPIO_TX_LINK_EN	70
#define SIM_FPGA_GPIO_TX_LINK_UP	71

/* Register one direction (tx = FPGA transmit, the DEFRAMER links). */
int sim_fpga_jesd_init(struct jesd204_dev **jdev, bool tx);

#endif /* SIM_FPGA_JESD_H_ */
