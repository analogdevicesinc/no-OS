/***************************************************************************//**
 *   @file   sim_fpga_jesd.c
 *   @brief  GPIO-driven stand-in for the FPGA JESD204 link cores.
 *
 *           Simulation test for a design whose link cores are not on the
 *           processor bus (configuration tied off in the HDL, control through
 *           GPIO). Each direction is one JESD204 device that does through GPIO
 *           what axi_jesd204_rx / _tx do through registers, in the same
 *           states:
 *             TX: transceiver reset in LINK_PRE_SETUP, link enable in
 *                 CLOCKS_ENABLE
 *             RX: transceiver reset in LINK_SETUP, link enable in LINK_ENABLE
 *             both: link status in LINK_RUNNING
 *           Built only with -DAD9088_SIM_GPIO_JESD=ON.
 *   @author Analog Devices, Inc.
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include "sim_fpga_jesd.h"
#include "no_os_delay.h"
#include "no_os_error.h"
#include "no_os_gpio.h"
#include "no_os_print_log.h"
#include "parameters.h"

struct fpga_jesd_priv {
	bool tx;
	struct no_os_gpio_desc *xcvr_rst;
	struct no_os_gpio_desc *xcvr_ready;
	struct no_os_gpio_desc *link_en;
	struct no_os_gpio_desc *link_up;
};

static const char *fpga_jesd_name(struct fpga_jesd_priv *priv)
{
	return priv->tx ? "fpga_tx" : "fpga_rx";
}

/* Transceiver reset: assert, release, wait for ready. */
static int fpga_jesd_xcvr_reset(struct fpga_jesd_priv *priv)
{
	uint8_t ready = 0;
	int retry = 1000;

	no_os_gpio_set_value(priv->xcvr_rst, NO_OS_GPIO_HIGH);
	no_os_mdelay(1);
	no_os_gpio_set_value(priv->xcvr_rst, NO_OS_GPIO_LOW);
	do {
		no_os_mdelay(1);
		no_os_gpio_get_value(priv->xcvr_ready, &ready);
	} while (!ready && retry--);

	pr_info("%s: transceiver reset, ready=%u\n", fpga_jesd_name(priv),
		ready);

	return ready ? 0 : -ETIMEDOUT;
}

static int fpga_jesd_pre_setup(struct jesd204_dev *jdev,
			       enum jesd204_state_op_reason reason,
			       struct jesd204_link *lnk)
{
	struct fpga_jesd_priv *priv = jesd204_dev_priv(jdev);

	if (reason != JESD204_STATE_OP_REASON_INIT || !priv->tx)
		return JESD204_STATE_CHANGE_DONE;

	return fpga_jesd_xcvr_reset(priv) ? JESD204_STATE_CHANGE_ERROR :
	       JESD204_STATE_CHANGE_DONE;
}

static int fpga_jesd_setup(struct jesd204_dev *jdev,
			   enum jesd204_state_op_reason reason,
			   struct jesd204_link *lnk)
{
	struct fpga_jesd_priv *priv = jesd204_dev_priv(jdev);

	if (reason != JESD204_STATE_OP_REASON_INIT || priv->tx)
		return JESD204_STATE_CHANGE_DONE;

	return fpga_jesd_xcvr_reset(priv) ? JESD204_STATE_CHANGE_ERROR :
	       JESD204_STATE_CHANGE_DONE;
}

static int fpga_jesd_enable(struct fpga_jesd_priv *priv, bool tx_state,
			    enum jesd204_state_op_reason reason,
			    struct jesd204_link *lnk)
{
	if (reason != JESD204_STATE_OP_REASON_INIT || priv->tx != tx_state)
		return JESD204_STATE_CHANGE_DONE;

	no_os_gpio_set_value(priv->link_en, NO_OS_GPIO_HIGH);
	pr_info("%s: Link%u enabled\n", fpga_jesd_name(priv), lnk->link_id);

	return JESD204_STATE_CHANGE_DONE;
}

static int fpga_jesd_enable_tx(struct jesd204_dev *jdev,
			       enum jesd204_state_op_reason reason,
			       struct jesd204_link *lnk)
{
	return fpga_jesd_enable(jesd204_dev_priv(jdev), true, reason, lnk);
}

static int fpga_jesd_enable_rx(struct jesd204_dev *jdev,
			       enum jesd204_state_op_reason reason,
			       struct jesd204_link *lnk)
{
	return fpga_jesd_enable(jesd204_dev_priv(jdev), false, reason, lnk);
}

/* Same budget as the ADI driver: every 4 ms, up to 21 times. */
static int fpga_jesd_running(struct jesd204_dev *jdev,
			     enum jesd204_state_op_reason reason,
			     struct jesd204_link *lnk)
{
	struct fpga_jesd_priv *priv = jesd204_dev_priv(jdev);
	uint8_t up = 0;
	int retry = 20;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	do {
		no_os_mdelay(4);
		no_os_gpio_get_value(priv->link_up, &up);
	} while (!up && retry--);

	pr_info("%s: Link%u %s\n", fpga_jesd_name(priv), lnk->link_id,
		up ? "up (DATA)" : "DOWN");

	return up ? JESD204_STATE_CHANGE_DONE : JESD204_STATE_CHANGE_ERROR;
}

static const struct jesd204_dev_data fpga_jesd_data = {
	.state_ops = {
		[JESD204_OP_LINK_PRE_SETUP] = { .per_link = fpga_jesd_pre_setup },
		[JESD204_OP_LINK_SETUP] = { .per_link = fpga_jesd_setup },
		[JESD204_OP_CLOCKS_ENABLE] = { .per_link = fpga_jesd_enable_tx },
		[JESD204_OP_LINK_ENABLE] = { .per_link = fpga_jesd_enable_rx },
		[JESD204_OP_LINK_RUNNING] = { .per_link = fpga_jesd_running },
	},
	.sizeof_priv = sizeof(struct fpga_jesd_priv),
};

static int fpga_jesd_gpio(struct no_os_gpio_desc **desc, uint32_t number,
			  bool output)
{
	struct no_os_gpio_init_param ip = {
		.number = number,
		.platform_ops = GPIO_OPS,
		.extra = GPIO_EXTRA,
	};
	int ret;

	ret = no_os_gpio_get(desc, &ip);
	if (ret)
		return ret;

	return output ? no_os_gpio_direction_output(*desc, NO_OS_GPIO_LOW) :
	       no_os_gpio_direction_input(*desc);
}

int sim_fpga_jesd_init(struct jesd204_dev **jdev, bool tx)
{
	struct fpga_jesd_priv *priv;
	uint32_t base = tx ? SIM_FPGA_GPIO_TX_XCVR_RST :
			SIM_FPGA_GPIO_RX_XCVR_RST;
	int ret;

	ret = jesd204_dev_register(jdev, &fpga_jesd_data);
	if (ret)
		return ret;

	priv = jesd204_dev_priv(*jdev);
	priv->tx = tx;

	ret = fpga_jesd_gpio(&priv->xcvr_rst, base, true);
	if (!ret)
		ret = fpga_jesd_gpio(&priv->xcvr_ready, base + 1, false);
	if (!ret)
		ret = fpga_jesd_gpio(&priv->link_en, base + 2, true);
	if (!ret)
		ret = fpga_jesd_gpio(&priv->link_up, base + 3, false);

	return ret;
}
