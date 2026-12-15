/***************************************************************************//**
 *   @file   frame_gen_chk_example.c
 *   @brief  Implementation of the ADIN1110 frame generator/checker example.
 *   @author Christine Joy Murillo (christinejoy.murillo@analog.com)
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "adin1110.h"
#include "common_data.h"
#include "no_os_delay.h"

#define FRAME_COUNT		20000U
#define INIT_ATTEMPTS		5U
#define GEN_TIMEOUT_MS		10000U

#ifdef CONFIG_ADIN1110_FRAME_GEN_CHK_ADIN2111
#define FRAME_GEN_CHK_CHIP	ADIN2111
#define FIRST_PORT		(CONFIG_ADIN1110_FRAME_GEN_CHK_PORT == 2 ? ADIN2111_PORT_2 : ADIN2111_PORT_1)
#define LAST_PORT		(CONFIG_ADIN1110_FRAME_GEN_CHK_PORT == 1 ? ADIN2111_PORT_1 : ADIN2111_PORT_2)
#else
#define FRAME_GEN_CHK_CHIP	ADIN1110
#define FIRST_PORT		ADIN2111_PORT_1
#define LAST_PORT		ADIN2111_PORT_1
#endif

static uint8_t mac_addr[2][ADIN1110_ETH_ALEN] = {
	{0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xC9},
	{0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xCA},
};

static int wait_for_generator(struct adin1110_desc *desc, uint32_t port)
{
	bool is_done;
	int ret;

	for (uint32_t elapsed = 0; elapsed < GEN_TIMEOUT_MS; elapsed++) {
		ret = adin1110_frame_gen_done(desc, port, &is_done);
		if (ret || is_done)
			return ret;
		no_os_mdelay(1);
	}

	return -ETIMEDOUT;
}

static int run_port(struct adin1110_desc *desc, uint32_t port)
{
	struct adin1110_phy_frame_chk_error_counters errors;
	uint32_t received;
	uint16_t rx_errors;
	int cleanup_ret;
	int ret;

	ret = adin1110_frame_chk_en(desc, port, true);
	if (ret)
		return ret;
	ret = adin1110_frame_chk_source_select(desc, port,
					     ADIN1110_PHY_FRAME_CHK_SOURCE_PHY);
	if (ret)
		goto disable_checker;
	ret = adin1110_frame_chk_read_rx_err_cnt(desc, port, &rx_errors);
	if (ret)
		goto disable_checker;
	ret = adin1110_set_loopback_mode(desc, port, ADIN1110_PHY_LOOPBACK_PCS);
	if (ret)
		goto clear_loopback;

	ret = adin1110_frame_gen_en(desc, port, true);
	if (!ret)
		ret = adin1110_frame_gen_set_mode(desc, port, ADIN1110_PHY_FRAME_GEN_MODE_BURST);
	if (!ret)
		ret = adin1110_frame_gen_set_frame_cnt(desc, port, FRAME_COUNT);
	if (!ret)
		ret = adin1110_frame_gen_restart(desc, port);
	if (!ret)
		ret = wait_for_generator(desc, port);
	if (!ret)
		ret = adin1110_frame_chk_read_rx_err_cnt(desc, port, &rx_errors);
	if (!ret)
		ret = adin1110_frame_chk_read_frame_cnt(desc, port, &received);
	if (!ret)
		ret = adin1110_frame_chk_read_error_cnt(desc, port, &errors);
	if (!ret) {
		printf(" Sent: %u\n Received: %u\n RX errors: %u\n",
		       FRAME_COUNT, received, (unsigned int)rx_errors);
		printf("  RX_LEN_ERR_CNT: %u\n  RX_ALGN_ERR_CNT: %u\n  RX_SYMB_ERR_CNT: %u\n  RX_OSZ_ERR_CNT: %u\n"
		       "  RX_USZ_ERR_CNT: %u\n  RX_ODD_ERR_CNT: %u\n  RX_ODD_PRE_ERR_CNT: %u\n  RX_FALSE_CARRIER_ERR_CNT: %u\n",
		       (unsigned int)errors.LEN_ERR_CNT, (unsigned int)errors.ALGN_ERR_CNT,
		       (unsigned int)errors.SYMB_ERR_CNT, (unsigned int)errors.OSZ_CNT,
		       (unsigned int)errors.USZ_CNT, (unsigned int)errors.ODD_CNT,
		       (unsigned int)errors.ODD_PRE_CNT, (unsigned int)errors.FALSE_CARRIER_CNT);
		if (received != FRAME_COUNT || rx_errors || errors.LEN_ERR_CNT ||
		    errors.ALGN_ERR_CNT || errors.SYMB_ERR_CNT || errors.OSZ_CNT ||
		    errors.USZ_CNT || errors.ODD_CNT || errors.ODD_PRE_CNT ||
		    errors.FALSE_CARRIER_CNT)
			ret = -EIO;
	}

	cleanup_ret = adin1110_frame_gen_en(desc, port, false);
	if (!ret)
		ret = cleanup_ret;
clear_loopback:
	cleanup_ret = adin1110_set_loopback_mode(desc, port, ADIN1110_PHY_LOOPBACK_NONE);
	if (!ret)
		ret = cleanup_ret;
disable_checker:
	cleanup_ret = adin1110_frame_chk_en(desc, port, false);
	return ret ? ret : cleanup_ret;
}

int example_main(void)
{
	struct adin1110_desc *desc;
	struct adin1110_init_param param = {
		.chip_type = FRAME_GEN_CHK_CHIP,
		.reset_gpio = &adin1110_reset_gpio,
		.append_crc = true,
		.oa_tc6_spi = false,
		.oa_tc6_async = false,
		.std_spi_async = true,
		.ts_timer_pin = ADIN2111_TS_TIMER_MUX_NA,
		.ts_capt_pin = ADIN2111_TS_CAPT_MUX_NA,
	};
	int result;
	int ret;

	memcpy(param.mac_address, mac_addr[0], ADIN1110_ETH_ALEN);
	ret = adin1110_spi_init(&param);
	if (ret) {
		printf("FrameGenChk: SPI initialization failed (%d)\n", ret);
		return ret;
	}

	for (uint32_t attempt = 0; attempt < INIT_ATTEMPTS; attempt++) {
		ret = adin1110_init(&desc, &param);
		if (!ret)
			break;
		if (attempt + 1 < INIT_ATTEMPTS)
			no_os_mdelay(10);
	}
	if (ret) {
		printf("FrameGenChk: device initialization failed (%d)\n", ret);
		return ret;
	}

	result = adin1110_sync_config(desc);
	if (result) {
		printf("FrameGenChk: SyncConfig failed (%d)\n", result);
	} else {
		for (uint32_t port = FIRST_PORT; port <= LAST_PORT; port++) {
			printf("FrameGenChk: Port %" PRIu32 " PCS loopback\n", port + 1);
			ret = run_port(desc, port);
			if (ret)
				printf(" SUMMARY: FAIL (%d)\n", ret);
			else
				printf(" SUMMARY: PASS\n");
			if (!result)
				result = ret;
		}
	}

	ret = adin1110_remove(desc);
	return result ? result : ret;
}