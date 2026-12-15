/***************************************************************************//**
 *   @file   frame_trx_example.c
 *   @brief  Implementation of the ADIN1110 frame transmit/receive example.
 *   @author Christine Joy Murillo (christinejoy.murillo@analog.com)
********************************************************************************
 * Copyright 2026(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "common_data.h"
#include "no_os_delay.h"
#include "no_os_util.h"
#include "adin1110.h"

/* Number of frames to transmit. If 0, it runs continuously. */
#define FRAME_COUNT		10000
/* Frame length without FCS, between 64 and 1518 bytes */
#define FRAME_SIZE		1518

/* Sent but not yet received frames, limited to avoid RX overruns */
#define MAX_OUTSTANDING_FRAMES	ADIN1110_RX_QUEUE_LEN

#define ADIN1110_INIT_ITER	5
/* Link wait, in 10 ms steps */
#define LINK_WAIT_LOOPS		1000
#define NO_PROGRESS_TIMEOUT_MS	10000
#define STATS_INTERVAL_MS	2000

#if defined(CONFIG_ADIN1110_FRAME_TRX_ADIN2111)
#define FRAME_TRX_CHIP		ADIN2111
#define FRAME_PORT		(CONFIG_ADIN1110_FRAME_TRX_PORT == 2 ? ADIN2111_PORT_2 : ADIN2111_PORT_1)
#else
#define FRAME_TRX_CHIP		ADIN1110
#define FRAME_PORT		ADIN2111_PORT_1
#endif
#define FRAME_IDX_OFFSET	0

static uint8_t mac_addr[2][ADIN1110_ETH_ALEN] = {
	{0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xC9},
	{0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xCA},
};

static uint8_t tx_payload[ADIN1110_ETH_MAX_LEN];
static uint8_t rx_payload[ADIN1110_ETH_MAX_LEN];

/* Updated from the TX callback, which runs in the SPI DMA interrupt */
static volatile uint32_t tx_cnt;
static volatile uint32_t expected_tx_idx;
static volatile uint32_t error_tx_idx;
static volatile uint32_t xfer_errors;

static uint32_t rx_cnt;
static uint32_t expected_rx_idx;
static uint32_t error_rx_idx;

static uint32_t elapsed_ms(const struct no_os_time *start)
{
	struct no_os_time now = no_os_get_time();

	return (now.s - start->s) * 1000 + (int32_t)(now.us - start->us) / 1000;
}

static int frame_trx_poll(struct adin1110_desc *adin1110)
{
#if defined(CONFIG_OA_TC6)
	if (!adin1110->oa_tc6_spi && !adin1110_xfer_in_flight(adin1110) &&
	    adin1110_int_asserted())
		adin1110_irq(adin1110);
#endif
	if (adin1110_service_pending(adin1110))
		return adin1110_service_run(adin1110);

	return adin1110_poll(adin1110);
}

static uint32_t frame_idx_get(const uint8_t *payload)
{
	uint32_t idx;

	memcpy(&idx, &payload[FRAME_IDX_OFFSET], sizeof(idx));

	return idx;
}

/* TX done: the frame was written to the TX FIFO */
static void tx_done_cb(void *arg, enum adin1110_event event, void *data)
{
	struct adin1110_desc *adin1110 = arg;
	struct adin1110_eth_buff *eth_buf = data;
	uint32_t idx;

	(void)event;

	tx_cnt++;
	if (adin1110->oa_tc6_spi)
		return;

	idx = frame_idx_get(eth_buf->payload);
	if (idx != expected_tx_idx)
		error_tx_idx++;
	expected_tx_idx = idx + 1;
}

/* Generic SPI frame errors and OA TC6 datapath errors. */
static void xfer_error_cb(void *arg, enum adin1110_event event, void *data)
{
	(void)arg;
	(void)event;
	(void)data;

	xfer_errors++;
}

/* Reported only when nINT is wired to adin1110_irq() */
static void link_change_cb(void *arg, enum adin1110_event event, void *data)
{
	(void)arg;
	(void)event;
	(void)data;
}

/* Take every frame the driver has received and check its index */
static int rx_drain(struct adin1110_desc *adin1110)
{
	uint32_t idx;
	int ret;

	while (1) {
		struct adin1110_eth_buff rx_buff = {
			.payload = rx_payload,
		};

		ret = adin1110_read_fifo(adin1110, FRAME_PORT, &rx_buff);
		if (ret == -ENOENT)
			return 0;
		if (ret || !rx_buff.len)
			return ret;

		rx_cnt++;
		idx = frame_idx_get(rx_buff.payload);
		if (idx != expected_rx_idx)
			error_rx_idx++;
		expected_rx_idx = idx + 1;
	}
}

static int print_stats(struct adin1110_desc *adin1110, bool is_final)
{
	struct adin1110_mac_stat_counter stats;
	bool fail;
	int ret;

	ret = adin1110_get_stat_counters(adin1110, FRAME_PORT, &stats);
	if (ret) {
		printf("adin1110_get_stat_counters failed (%d)\n", ret);
		return ret;
	}

	fail = error_tx_idx || error_rx_idx || xfer_errors ||
	       stats.RX_CRC_ERR_CNT || stats.RX_ALGN_ERR_CNT ||
	       stats.RX_LS_ERR_CNT || stats.RX_PHY_ERR_CNT ||
	       stats.RX_DROP_FULL_CNT || stats.RX_DROP_FILT_CNT;

	if (fail) {
		printf("Result: FAIL\n");
		printf("    Tx index errors: %lu\n", (unsigned long)error_tx_idx);
		printf("    Rx index errors: %lu\n", (unsigned long)error_rx_idx);
		printf("    SPI frame errors: %lu\n", (unsigned long)xfer_errors);
	} else if (is_final) {
		printf("Result: PASS\n");
	}

	printf("Summary:\n");
	printf("     Sent frames:        %lu\n", (unsigned long)tx_cnt);
	printf("     Received frames:    %lu\n", (unsigned long)rx_cnt);
	printf("     Statistics counters:\n");
	printf("         TX_FRM_CNT         = %lu\n", (unsigned long)stats.TX_FRM_CNT);
	printf("         TX_UCAST_CNT       = %lu\n", (unsigned long)stats.TX_UCAST_CNT);
	printf("         TX_MCAST_CNT       = %lu\n", (unsigned long)stats.TX_MCAST_CNT);
	printf("         TX_BCAST_CNT       = %lu\n", (unsigned long)stats.TX_BCAST_CNT);
	printf("         RX_FRM_CNT         = %lu\n", (unsigned long)stats.RX_FRM_CNT);
	printf("         RX_UCAST_CNT       = %lu\n", (unsigned long)stats.RX_UCAST_CNT);
	printf("         RX_MCAST_CNT       = %lu\n", (unsigned long)stats.RX_MCAST_CNT);
	printf("         RX_BCAST_CNT       = %lu\n", (unsigned long)stats.RX_BCAST_CNT);
	printf("         RX_CRC_ERR_CNT     = %lu\n", (unsigned long)stats.RX_CRC_ERR_CNT);
	printf("         RX_ALGN_ERR_CNT    = %lu\n", (unsigned long)stats.RX_ALGN_ERR_CNT);
	printf("         RX_LS_ERR_CNT      = %lu\n", (unsigned long)stats.RX_LS_ERR_CNT);
	printf("         RX_PHY_ERR_CNT     = %lu\n", (unsigned long)stats.RX_PHY_ERR_CNT);
	printf("         RX_DROP_FULL_CNT   = %lu\n", (unsigned long)stats.RX_DROP_FULL_CNT);
	printf("         RX_DROP_FILT_CNT   = %lu\n\n", (unsigned long)stats.RX_DROP_FILT_CNT);

	return fail ? -EIO : 0;
}

/***************************************************************************//**
 * @brief Send FRAME_COUNT indexed frames to the link partner, which loops them
 *        back, and check that every frame is sent and received in order.
 *
 * @return 0 in case of success, negative error code otherwise.
*******************************************************************************/
int example_main()
{
	struct adin1110_desc *adin1110;
	struct adin1110_eth_buff tx_buff = {
		.len = FRAME_SIZE,
		.ethertype = {0x08, 0x00},
		.payload = tx_payload,
	};
	struct adin1110_init_param adin1110_ip = {
		.chip_type = FRAME_TRX_CHIP,
		.reset_gpio = &adin1110_reset_gpio,
		.oa_tc6_spi = false,
		.oa_tc6_async = false,
		.std_spi_async = true,
		.append_crc = true,
		.sw_fcs = false,
		.ts_timer_pin = ADIN2111_TS_TIMER_MUX_NA,
		.ts_capt_pin = ADIN2111_TS_CAPT_MUX_NA,
	};

	bool uses_tx_callbacks = adin1110_ip.oa_tc6_spi || adin1110_ip.std_spi_async;
	enum adin1110_phy_link_status link = ADIN1110_PHY_LINK_STATUS_DOWN;
	struct no_os_time stats_time;
	struct no_os_time progress_time;
	uint32_t frame_idx = 0;
	uint32_t last_submitted = 0;
	uint32_t last_tx_cnt = tx_cnt;
	uint32_t last_rx_cnt = rx_cnt;
	uint32_t i;
	int ret;

	memcpy(adin1110_ip.mac_address, mac_addr[0], ADIN1110_ETH_ALEN);
	memcpy(tx_buff.mac_dest, mac_addr[0], ADIN1110_ETH_ALEN);
	memcpy(tx_buff.mac_source, mac_addr[1], ADIN1110_ETH_ALEN);
	for (i = 0; i < sizeof(tx_payload); i++)
		tx_payload[i] = (uint8_t)(i * 7 + 0x5A);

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

	ret = adin1110_register_callback(adin1110, ADIN1110_EVT_LINK_CHANGE,
					 link_change_cb, adin1110);
	if (!ret && uses_tx_callbacks)
		ret = adin1110_register_callback(adin1110, ADIN1110_EVT_TX_DONE,
						 tx_done_cb, adin1110);
	if (!ret && adin1110->oa_tc6_spi)
		ret = adin1110_register_callback(adin1110, ADIN1110_EVT_STATUS,
						 xfer_error_cb, adin1110);
	if (!ret && adin1110->std_spi_async && !adin1110->oa_tc6_spi)
		ret = adin1110_register_callback(adin1110, ADIN1110_EVT_TX_ERROR,
						 xfer_error_cb, adin1110);
	if (!ret && adin1110->std_spi_async && !adin1110->oa_tc6_spi)
		ret = adin1110_register_callback(adin1110, ADIN1110_EVT_RX_ERROR,
						 xfer_error_cb, adin1110);
	if (ret) {
		printf("adin1110_register_callback failed (%d)\n", ret);
		goto out;
	}

	for (i = 0; i < LINK_WAIT_LOOPS; i++) {
		ret = adin1110_get_link_status(adin1110, FRAME_PORT, &link);
		if (!ret && link == ADIN1110_PHY_LINK_STATUS_UP)
			break;
		no_os_mdelay(10);
	}
	if (ret) {
		printf("adin1110_get_link_status failed (%d)\n", ret);
		goto out;
	}
	if (link != ADIN1110_PHY_LINK_STATUS_UP) {
		printf("Link not up\n");
		ret = -ENETDOWN;
		goto out;
	}

#if defined(CONFIG_OA_TC6)
	if (uses_tx_callbacks) {
		ret = adin1110_int_init(adin1110);
		if (ret) {
			printf("adin1110_int_init failed (%d)\n", ret);
			goto out;
		}
		if (adin1110_int_asserted())
			adin1110_irq(adin1110);
	}
#endif

	stats_time = no_os_get_time();
	progress_time = stats_time;
	while (!FRAME_COUNT || frame_idx < FRAME_COUNT ||
	       rx_cnt < frame_idx || tx_cnt < frame_idx) {
		if (uses_tx_callbacks) {
			ret = frame_trx_poll(adin1110);
			if (ret) {
				printf("Datapath service failed (%d)\n", ret);
				goto out;
			}
		}

		ret = rx_drain(adin1110);
		if (ret) {
			printf("adin1110_read_fifo failed (%d)\n", ret);
			goto out;
		}
		if (xfer_errors) {
			printf("Result: FAIL (datapath errors): %lu\n",
			       (unsigned long)xfer_errors);
			ret = -EIO;
			goto out;
		}

		if ((!FRAME_COUNT || frame_idx < FRAME_COUNT) &&
		    frame_idx - rx_cnt < MAX_OUTSTANDING_FRAMES) {
			memcpy(&tx_payload[FRAME_IDX_OFFSET], &frame_idx, sizeof(frame_idx));

			/* The frame is copied: tx_payload can be reused on return */
			ret = adin1110_write_fifo(adin1110, FRAME_PORT, &tx_buff);
			if (!ret) {
				frame_idx++;
				if (!uses_tx_callbacks)
					tx_cnt++;
			} else if (ret != -EAGAIN && ret != -ENOBUFS) {
				printf("adin1110_write_fifo failed (%d)\n", ret);
				goto out;
			}
		}

		if (frame_idx != last_submitted || tx_cnt != last_tx_cnt ||
		    rx_cnt != last_rx_cnt) {
			last_submitted = frame_idx;
			last_tx_cnt = tx_cnt;
			last_rx_cnt = rx_cnt;
			progress_time = no_os_get_time();
		} else if (elapsed_ms(&progress_time) >= NO_PROGRESS_TIMEOUT_MS) {
			printf("Result: FAIL (no progress): submitted=%lu tx_done=%lu rx=%lu\n",
			       (unsigned long)frame_idx, (unsigned long)tx_cnt,
			       (unsigned long)rx_cnt);
			ret = -ETIMEDOUT;
			goto out;
		}

		if (elapsed_ms(&stats_time) >= STATS_INTERVAL_MS) {
			stats_time = no_os_get_time();
			print_stats(adin1110, false);
		}
	}

	ret = print_stats(adin1110, true);

out:
	adin1110_remove(adin1110);

	return ret;
}
