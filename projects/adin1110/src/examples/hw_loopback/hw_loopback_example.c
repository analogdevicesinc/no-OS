/***************************************************************************//**
 *   @file   hw_loopback_example.c
 *   @brief  Implementation of the ADIN1110 hardware loopback example.
 *   @author Christine Joy Murillo (christinejoy.murillo@analog.com)
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "common_data.h"
#include "no_os_delay.h"
#include "adin1110.h"

#define ADIN1110_INIT_ITER	5
#define LINK_POLL_MS		250

#if defined(CONFIG_ADIN1110_HW_LOOPBACK_ADIN2111)
#define LOOPBACK_CHIP		ADIN2111
#define LOOPBACK_PORTS		ADIN2111_PORTS
#else
#define LOOPBACK_CHIP		ADIN1110
#define LOOPBACK_PORTS		ADIN1110_PORTS
#endif

static uint8_t mac_addr[2][ADIN1110_ETH_ALEN] = {
	{0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xC9},
	{0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xCA},
};

/***************************************************************************//**
 * @brief Put each port's PHY in MAC interface remote loopback, so every frame
 *        received on a T1L port is sent back out of it, then report link
 *        changes. ADIN2111: both ports loop back independently.
 *
 * @return negative error code; does not return otherwise.
*******************************************************************************/
int example_main()
{
	struct adin1110_desc *adin1110;
	struct adin1110_init_param adin1110_ip = {
		.chip_type = LOOPBACK_CHIP,
		.reset_gpio = &adin1110_reset_gpio,
		.append_crc = false,
		.oa_tc6_spi = true,
		.oa_tc6_async = true,
		.std_spi_async = false,
		.sw_fcs = false,
		.ts_timer_pin = ADIN2111_TS_TIMER_MUX_NA,
		.ts_capt_pin = ADIN2111_TS_CAPT_MUX_NA,
	};
	enum adin1110_phy_link_status link;
	enum adin1110_phy_link_status last_link[LOOPBACK_PORTS] = {
		ADIN1110_PHY_LINK_STATUS_DOWN
	};
	uint32_t port;
	uint32_t i;
	int ret;

	memcpy(adin1110_ip.mac_address, mac_addr[0], ADIN1110_ETH_ALEN);

	ret = adin1110_spi_init(&adin1110_ip);
	if (ret) {
		printf("adin1110_spi_init failed (%d)\n", ret);
		return ret;
	}

	/* Retry init to cover slow MACPHY power-up */
	for (i = 0; i < ADIN1110_INIT_ITER; i++) {
		ret = adin1110_init(&adin1110, &adin1110_ip);
		if (!ret)
			break;
		no_os_mdelay(10);
	}
	if (ret) {
		printf("No MACPHY device found (%d)\n", ret);
		return ret;
	}
	printf("adin1110_init success\n");

	/* adin1110_init() already added the filter for mac_addr[0] */
	ret = adin1110_set_mac_addr(adin1110, mac_addr[1]);
	if (ret) {
		printf("adin1110_set_mac_addr failed (%d)\n", ret);
		goto out;
	}

	ret = adin1110_sync_config(adin1110);
	if (ret) {
		printf("adin1110_sync_config failed (%d)\n", ret);
		goto out;
	}

	/* Frames received are sent back out of the same port */
	for (port = 0; port < LOOPBACK_PORTS; port++) {
		ret = adin1110_set_loopback_mode(adin1110, port,
						 ADIN1110_PHY_LOOPBACK_MACIF_REMOTE);
		if (ret) {
			printf("adin1110_set_loopback_mode port %lu failed (%d)\n",
			       (unsigned long)port + 1, ret);
			goto out;
		}
	}
	printf("%s: MAC interface remote loopback enabled on %d port(s)\n",
	       LOOPBACK_CHIP == ADIN2111 ? "ADIN2111" : "ADIN1110", LOOPBACK_PORTS);

	while (1) {
		for (port = 0; port < LOOPBACK_PORTS; port++) {
			ret = adin1110_get_link_status(adin1110, port, &link);
			if (!ret && link != last_link[port]) {
				last_link[port] = link;
				printf("Port %lu link %s\n", (unsigned long)port + 1,
				       link == ADIN1110_PHY_LINK_STATUS_UP ? "up" : "down");
			}
		}

		no_os_mdelay(LINK_POLL_MS);
	}

out:
	adin1110_remove(adin1110);

	return ret;
}
