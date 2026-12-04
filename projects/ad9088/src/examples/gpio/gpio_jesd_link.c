/***************************************************************************//**
 *   @file   gpio_jesd_link.c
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

/*
 * Replaces axi_jesd204_rx/tx in the topology for a static link layer with
 * axi_adxcvr in EXT_CTRL mode. The TX transceiver release is requested at
 * LINK_PRE_SETUP, so its lanes run before the converter's CLOCKS_ENABLE
 * calibration. The TX link is checked after MCS, the first point it reaches
 * DATA on this board.
 */

#include "gpio_jesd_link.h"
#include "altera_gts_xcvr.h"
#include "no_os_alloc.h"
#include "no_os_delay.h"
#include "no_os_error.h"
#include "no_os_print_log.h"
#include "no_os_util.h"

#define GPIO_JESD_LINK_RESET_PULSE_MS	1
#define GPIO_JESD_LINK_READY_TIMEOUT_MS	1000
#define GPIO_JESD_LINK_REFCLK_SETTLE_MS	100
/* LINK_RUNNING budget, the same as axi_jesd204_rx/tx. */
#define GPIO_JESD_LINK_RUNNING_POLLS	20
#define GPIO_JESD_LINK_POLL_MS		4
#define GPIO_JESD_LINK_RESTART_MS	100

struct gpio_jesd_link_priv {
	struct gpio_jesd_link *link;
};

static const char * const gpio_jesd_rx_8b10b_states[] = {
	"RESET", "WAIT_FOR_PHY", "CGS", "DATA"
};
static const char * const gpio_jesd_rx_64b66b_states[] = {
	"RESET", "WAIT_BS", "BLOCK_SYNC", "DATA"
};
static const char * const gpio_jesd_tx_states[] = {
	"WAIT", "CGS", "ILAS", "DATA"
};

/**
 * @brief Name of a link state for this direction and encoder.
 * @param link - Link device.
 * @param state - Two-bit link state.
 * @return The state name.
 */
const char *gpio_jesd_link_state_str(struct gpio_jesd_link *link,
				     uint8_t state)
{
	state &= 0x3;

	if (link->tx)
		return gpio_jesd_tx_states[state];

	return (link->hdl.encoder == JESD204_ENCODER_64B66B) ?
	       gpio_jesd_rx_64b66b_states[state] :
	       gpio_jesd_rx_8b10b_states[state];
}

/**
 * @brief Read the link layer state.
 * @param link - Link device.
 * @param state - Two-bit link state, GPIO_JESD_LINK_STATE_DATA when up.
 * @return 0 on success, negative error code otherwise.
 */
int gpio_jesd_link_get_state(struct gpio_jesd_link *link, uint8_t *state)
{
	uint8_t b0, b1;
	int ret;

	ret = no_os_gpio_get_value(link->link_state[0], &b0);
	if (ret)
		return ret;

	ret = no_os_gpio_get_value(link->link_state[1], &b1);
	if (ret)
		return ret;

	*state = (b1 << 1) | b0;

	return 0;
}

/**
 * @brief Poll the link state until it is DATA.
 * @param link - Link device.
 * @param polls - Polls to allow, GPIO_JESD_LINK_POLL_MS apart.
 * @param state - Last state read.
 * @return 0 once in DATA, -ETIMEDOUT if it never got there.
 */
int gpio_jesd_link_wait_data(struct gpio_jesd_link *link, uint32_t polls,
			     uint8_t *state)
{
	int ret;

	do {
		no_os_mdelay(GPIO_JESD_LINK_POLL_MS);
		ret = gpio_jesd_link_get_state(link, state);
		if (ret)
			return ret;
		if (*state == GPIO_JESD_LINK_STATE_DATA)
			return 0;
	} while (polls--);

	return -ETIMEDOUT;
}

/**
 * @brief Take the link layer through reset and back (re-CGS).
 * @param link - Link device.
 * @return 0 on success, negative error code otherwise.
 */
int gpio_jesd_link_restart(struct gpio_jesd_link *link)
{
	int ret;

	ret = no_os_gpio_set_value(link->link_en, NO_OS_GPIO_LOW);
	if (ret)
		return ret;

	no_os_mdelay(GPIO_JESD_LINK_RESTART_MS);

	return no_os_gpio_set_value(link->link_en, NO_OS_GPIO_HIGH);
}

/**
 * @brief Read the transceiver ready bit (axi_adxcvr STATUS).
 * @param link - Link device.
 * @param ready - 1 when every PHY is out of reset and locked.
 * @return 0 on success, negative error code otherwise.
 */
int gpio_jesd_link_xcvr_ready(struct gpio_jesd_link *link, uint8_t *ready)
{
	return no_os_gpio_get_value(link->xcvr_ready, ready);
}

static int gpio_jesd_link_wait_xcvr_ready(struct gpio_jesd_link *link,
		uint32_t timeout_ms)
{
	uint8_t ready = 0;
	int ret;

	for (; timeout_ms; timeout_ms--) {
		ret = gpio_jesd_link_xcvr_ready(link, &ready);
		if (ret)
			return ret;
		if (ready)
			return 0;
		no_os_mdelay(1);
	}

	return -ETIMEDOUT;
}

static int gpio_jesd_link_xcvr_release(struct gpio_jesd_link *link)
{
	int ret;

	ret = no_os_gpio_set_value(link->xcvr_resetn, NO_OS_GPIO_LOW);
	if (ret)
		return ret;

	no_os_mdelay(GPIO_JESD_LINK_RESET_PULSE_MS);

	return no_os_gpio_set_value(link->xcvr_resetn, NO_OS_GPIO_HIGH);
}

static int gpio_jesd_link_refclk_on(struct gpio_jesd_link *link)
{
	bool raised = false;
	uint8_t value;
	unsigned int i;
	int ret;

	for (i = 0; i < NO_OS_ARRAY_SIZE(link->refclk_ready); i++) {
		ret = no_os_gpio_get_value(link->refclk_ready[i], &value);
		if (ret)
			return ret;
		if (value)
			continue;

		ret = no_os_gpio_set_value(link->refclk_ready[i],
					   NO_OS_GPIO_HIGH);
		if (ret)
			return ret;
		raised = true;
	}

	if (raised)
		no_os_mdelay(GPIO_JESD_LINK_REFCLK_SETTLE_MS);

	return altera_gts_refclk_setup(NULL, link->gts_pll_base);
}

#define GPIO_JESD_LINK_CHECK(link, lnk, field, hdl_value) \
	gpio_jesd_link_check(link, lnk, #field, (lnk)->field, hdl_value)

static int gpio_jesd_link_check(struct gpio_jesd_link *link,
				struct jesd204_link *lnk, const char *what,
				uint32_t profile, uint32_t hdl)
{
	if (profile == hdl)
		return 0;

	pr_err("%s: link%u %s is %lu in the profile, the HDL is built "
	       "for %lu\n", link->name, (unsigned int)lnk->link_id, what,
	       (unsigned long)profile, (unsigned long)hdl);

	return -EINVAL;
}

static int gpio_jesd_link_pre_setup(struct jesd204_dev *jdev,
				    enum jesd204_state_op_reason reason,
				    struct jesd204_link *lnk)
{
	struct gpio_jesd_link_priv *priv = jesd204_dev_priv(jdev);
	struct gpio_jesd_link *link = priv->link;
	unsigned long lane_rate_khz;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	ret = jesd204_link_get_rate_khz(lnk, &lane_rate_khz);
	if (ret)
		return ret;

	ret = gpio_jesd_link_check(link, lnk, "lane rate (kHz)", lane_rate_khz,
				   link->hdl.lane_rate_khz);
	if (ret)
		return ret;

	if (link->tx) {
		ret = gpio_jesd_link_xcvr_release(link);
		if (ret)
			return ret;
	}

	return JESD204_STATE_CHANGE_DONE;
}

static int gpio_jesd_link_setup(struct jesd204_dev *jdev,
				enum jesd204_state_op_reason reason,
				struct jesd204_link *lnk)
{
	struct gpio_jesd_link_priv *priv = jesd204_dev_priv(jdev);
	struct gpio_jesd_link *link = priv->link;
	const struct gpio_jesd_link_hdl *hdl = &link->hdl;
	int ret = 0;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	ret |= GPIO_JESD_LINK_CHECK(link, lnk, jesd_encoder, hdl->encoder);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, num_lanes, hdl->lanes_per_link);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, num_converters,
				    hdl->converters_per_link);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, octets_per_frame,
				    hdl->octets_per_frame);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, frames_per_multiframe,
				    hdl->frames_per_multiframe);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, converter_resolution,
				    hdl->converter_resolution);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, bits_per_sample,
				    hdl->bits_per_sample);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, samples_per_conv_frame,
				    hdl->samples_per_frame);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, scrambling, hdl->scrambling);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, high_density, hdl->high_density);
	ret |= GPIO_JESD_LINK_CHECK(link, lnk, subclass, hdl->subclass);
	if (ret)
		return -EINVAL;

	ret = gpio_jesd_link_refclk_on(link);
	if (ret) {
		pr_err("%s: GTS refclk setup failed (%d)\n", link->name, ret);
		return ret;
	}

	if (link->tx) {
		ret = gpio_jesd_link_wait_xcvr_ready(link,
				GPIO_JESD_LINK_READY_TIMEOUT_MS);
		if (ret) {
			pr_err("%s: transceiver not ready %u ms after the "
			       "refclk came on\n", link->name,
			       GPIO_JESD_LINK_READY_TIMEOUT_MS);
			return ret;
		}

		return JESD204_STATE_CHANGE_DONE;
	}

	/*
	 * Only after the reference is on, or the receiver adapts without one.
	 * Ready includes rx_is_lockedtodata, so LINK_ENABLE checks it.
	 */
	ret = gpio_jesd_link_xcvr_release(link);
	if (ret)
		return ret;

	return JESD204_STATE_CHANGE_DONE;
}

static int gpio_jesd_link_enable(struct jesd204_dev *jdev,
				 enum jesd204_state_op_reason reason,
				 struct jesd204_link *lnk)
{
	struct gpio_jesd_link_priv *priv = jesd204_dev_priv(jdev);
	struct gpio_jesd_link *link = priv->link;
	int ret;

	if (reason == JESD204_STATE_OP_REASON_UNINIT) {
		ret = no_os_gpio_set_value(link->link_en, NO_OS_GPIO_LOW);
		return ret ? ret : JESD204_STATE_CHANGE_DONE;
	}

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	if (!link->tx) {
		ret = gpio_jesd_link_wait_xcvr_ready(link,
				GPIO_JESD_LINK_READY_TIMEOUT_MS);
		if (ret) {
			pr_err("%s: link%u transceiver not ready (PHY reset or "
			       "rx_is_lockedtodata)\n", link->name,
			       (unsigned int)lnk->link_id);
			return ret;
		}
	}

	ret = no_os_gpio_set_value(link->link_en, NO_OS_GPIO_HIGH);
	if (ret)
		return ret;

	return JESD204_STATE_CHANGE_DONE;
}

static int gpio_jesd_link_check_data(struct gpio_jesd_link *link,
				     struct jesd204_link *lnk)
{
	uint8_t state = 0;
	int ret;

	ret = gpio_jesd_link_wait_data(link, GPIO_JESD_LINK_RUNNING_POLLS,
				       &state);
	if (ret) {
		pr_err("%s: link%u status failed (%s)\n", link->name,
		       (unsigned int)lnk->link_id,
		       gpio_jesd_link_state_str(link, state));
		return JESD204_STATE_CHANGE_ERROR;
	}

	return JESD204_STATE_CHANGE_DONE;
}

static int gpio_jesd_link_running(struct jesd204_dev *jdev,
				  enum jesd204_state_op_reason reason,
				  struct jesd204_link *lnk)
{
	struct gpio_jesd_link_priv *priv = jesd204_dev_priv(jdev);
	struct gpio_jesd_link *link = priv->link;

	if (reason != JESD204_STATE_OP_REASON_INIT || link->tx)
		return JESD204_STATE_CHANGE_DONE;

	return gpio_jesd_link_check_data(link, lnk);
}

static int gpio_jesd_link_post_running(struct jesd204_dev *jdev,
				       enum jesd204_state_op_reason reason,
				       struct jesd204_link *lnk)
{
	struct gpio_jesd_link_priv *priv = jesd204_dev_priv(jdev);
	struct gpio_jesd_link *link = priv->link;

	if (reason != JESD204_STATE_OP_REASON_INIT || !link->tx)
		return JESD204_STATE_CHANGE_DONE;

	return gpio_jesd_link_check_data(link, lnk);
}

static const struct jesd204_dev_data gpio_jesd_link_jesd204_data = {
	.state_ops = {
		[JESD204_OP_LINK_PRE_SETUP] = {
			.per_link = gpio_jesd_link_pre_setup,
		},
		[JESD204_OP_LINK_SETUP] = {
			.per_link = gpio_jesd_link_setup,
		},
		[JESD204_OP_LINK_ENABLE] = {
			.per_link = gpio_jesd_link_enable,
		},
		[JESD204_OP_LINK_RUNNING] = {
			.per_link = gpio_jesd_link_running,
		},
		[JESD204_OP_OPT_POST_RUNNING_STAGE] = {
			.per_link = gpio_jesd_link_post_running,
		},
	},
	.sizeof_priv = sizeof(struct gpio_jesd_link_priv),
};

static int gpio_jesd_link_get_output(struct no_os_gpio_desc **desc,
				     struct no_os_gpio_init_param *param)
{
	int ret;

	ret = no_os_gpio_get(desc, param);
	if (ret)
		return ret;

	return no_os_gpio_direction_output(*desc, NO_OS_GPIO_LOW);
}

static int gpio_jesd_link_get_input(struct no_os_gpio_desc **desc,
				    struct no_os_gpio_init_param *param)
{
	int ret;

	ret = no_os_gpio_get(desc, param);
	if (ret)
		return ret;

	return no_os_gpio_direction_input(*desc);
}

/**
 * @brief Free the device.
 * @param link - Link device.
 * @return 0 on success, negative error code otherwise.
 */
int gpio_jesd_link_remove(struct gpio_jesd_link *link)
{
	unsigned int i;

	if (!link)
		return -EINVAL;

	if (link->jdev)
		jesd204_dev_unregister(link->jdev);

	for (i = 0; i < NO_OS_ARRAY_SIZE(link->refclk_ready); i++)
		no_os_gpio_remove(link->refclk_ready[i]);
	for (i = 0; i < NO_OS_ARRAY_SIZE(link->link_state); i++)
		no_os_gpio_remove(link->link_state[i]);
	no_os_gpio_remove(link->xcvr_resetn);
	no_os_gpio_remove(link->xcvr_ready);
	no_os_gpio_remove(link->link_en);
	no_os_free(link);

	return 0;
}

/**
 * @brief Claim the GPIOs and register the JESD204 device. The shared
 *        refclk_ready GPIOs are not driven here.
 * @param link - Link device.
 * @param init - Initialization parameters.
 * @return 0 on success, negative error code otherwise.
 */
int gpio_jesd_link_init(struct gpio_jesd_link **link,
			const struct gpio_jesd_link_init *init)
{
	struct gpio_jesd_link_priv *priv;
	struct gpio_jesd_link *dev;
	unsigned int i;
	int ret;

	if (!link || !init)
		return -EINVAL;

	dev = no_os_calloc(1, sizeof(*dev));
	if (!dev)
		return -ENOMEM;

	dev->name = init->name;
	dev->tx = init->tx;
	dev->gts_pll_base = init->gts_pll_base;
	dev->hdl = init->hdl;

	for (i = 0; i < NO_OS_ARRAY_SIZE(dev->refclk_ready); i++) {
		ret = no_os_gpio_get(&dev->refclk_ready[i],
				     init->refclk_ready[i]);
		if (ret)
			goto error;
	}

	ret = gpio_jesd_link_get_output(&dev->xcvr_resetn, init->xcvr_resetn);
	if (ret)
		goto error;

	ret = gpio_jesd_link_get_output(&dev->link_en, init->link_en);
	if (ret)
		goto error;

	ret = gpio_jesd_link_get_input(&dev->xcvr_ready, init->xcvr_ready);
	if (ret)
		goto error;

	for (i = 0; i < NO_OS_ARRAY_SIZE(dev->link_state); i++) {
		ret = gpio_jesd_link_get_input(&dev->link_state[i],
					       init->link_state[i]);
		if (ret)
			goto error;
	}

	ret = jesd204_dev_register(&dev->jdev, &gpio_jesd_link_jesd204_data);
	if (ret)
		goto error;

	priv = jesd204_dev_priv(dev->jdev);
	priv->link = dev;

	*link = dev;

	return 0;

error:
	gpio_jesd_link_remove(dev);

	return ret;
}
