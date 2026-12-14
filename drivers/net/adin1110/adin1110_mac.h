/***************************************************************************//**
 *   @file   adin1110_mac.h
 *   @brief  Header file of the ADIN1110 MAC module.
 *   @author Christine Joy Murillo (christinejoy.murillo@analog.com)
********************************************************************************
 * Copyright 2023(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef ADIN1110_MAC_H
#define ADIN1110_MAC_H

#include <stdbool.h>
#include <stdint.h>
#include "capi_spi.h"

/** Device variant: ADIN1110 has one port, ADIN2111 has two. */
enum macphy_device_type {
	ADIN1110_DEV = 0,
	ADIN2111_DEV,
};

/** OA chunk payload size, 8 to 64 bytes, as encoded in CONFIG0.CPS. */
enum adin1110_mac_oa_cps {
	ADIN1110_MAC_OA_CPS_8BYTE = 3,
	ADIN1110_MAC_OA_CPS_16BYTE,
	ADIN1110_MAC_OA_CPS_32BYTE,
	ADIN1110_MAC_OA_CPS_64BYTE,
};

/** FIFO selection bitmask for adin1110_mac_clear_fifo(). */
enum adin1110_mac_fifo_clr_mode {
	ADIN1110_MAC_CLEAR_RX_FIFO = 1,
	ADIN1110_MAC_CLEAR_TX_FIFO = 2,
	ADIN1110_MAC_CLEAR_ALL_FIFOS = 4,
	ADIN1110_MAC_CLEAR_P2P_FIFOS = 8,
};

/** RX FIFO size, in 2 KB steps. */
enum adin1110_mac_rx_fifo_size {
	ADIN1110_MAC_RX_FIFO_SIZE_0K = 0,
	ADIN1110_MAC_RX_FIFO_SIZE_2K,
	ADIN1110_MAC_RX_FIFO_SIZE_4K,
	ADIN1110_MAC_RX_FIFO_SIZE_6K,
	ADIN1110_MAC_RX_FIFO_SIZE_8K,
	ADIN1110_MAC_RX_FIFO_SIZE_10K,
	ADIN1110_MAC_RX_FIFO_SIZE_12K,
	ADIN1110_MAC_RX_FIFO_SIZE_14K,
	ADIN1110_MAC_RX_FIFO_SIZE_16K,
};

/** High priority TX FIFO size, in 2 KB steps. */
enum adin1110_mac_htx_fifo_size {
	ADIN1110_MAC_HTX_FIFO_SIZE_0K = 0,
	ADIN1110_MAC_HTX_FIFO_SIZE_2K,
	ADIN1110_MAC_HTX_FIFO_SIZE_4K,
	ADIN1110_MAC_HTX_FIFO_SIZE_6K,
	ADIN1110_MAC_HTX_FIFO_SIZE_8K,
	ADIN1110_MAC_HTX_FIFO_SIZE_10K,
	ADIN1110_MAC_HTX_FIFO_SIZE_12K,
	ADIN1110_MAC_HTX_FIFO_SIZE_14K,
	ADIN1110_MAC_HTX_FIFO_SIZE_16K,
};

/** Priority TX FIFO size, in 2 KB steps. */
enum adin1110_mac_ptx_fifo_size {
	ADIN1110_MAC_PTX_FIFO_SIZE_0K = 0,
	ADIN1110_MAC_PTX_FIFO_SIZE_2K,
	ADIN1110_MAC_PTX_FIFO_SIZE_4K,
	ADIN1110_MAC_PTX_FIFO_SIZE_6K,
	ADIN1110_MAC_PTX_FIFO_SIZE_8K,
	ADIN1110_MAC_PTX_FIFO_SIZE_10K,
	ADIN1110_MAC_PTX_FIFO_SIZE_12K,
	ADIN1110_MAC_PTX_FIFO_SIZE_14K,
	ADIN1110_MAC_PTX_FIFO_SIZE_16K,
};

/** MAC FIFO sizes per port and queue. */
struct adin1110_mac_fifo_size {
	enum adin1110_mac_htx_fifo_size htx_size;
	enum adin1110_mac_rx_fifo_size p1_rx_lo_size;
	enum adin1110_mac_rx_fifo_size p1_rx_hi_size;
	enum adin1110_mac_rx_fifo_size p2_rx_lo_size;
	enum adin1110_mac_rx_fifo_size p2_rx_hi_size;
	enum adin1110_mac_ptx_fifo_size p1_tx_size;
	enum adin1110_mac_ptx_fifo_size p2_tx_size;
	/* Size of the Tx FIFO. */
	enum adin1110_mac_htx_fifo_size tx_size;
	/* Size of the low-priority Rx FIFO. */
	enum adin1110_mac_rx_fifo_size rx_lo_size;
	/* Size of the high-priority Rx FIFO. */
	enum adin1110_mac_rx_fifo_size rx_hi_size;
};

/** Time stamp format of received frames and captures. */
enum adin1110_mac_ts_format {
	ADIN1110_MAC_TS_FORMAT_NONE = 0,
	ADIN1110_MAC_TS_FORMAT_32B_FREE,
	ADIN1110_MAC_TS_FORMAT_32B_1588,
	ADIN1110_MAC_TS_FORMAT_64B_1588,
};

/** Egress time stamp capture register set (TTSCA, TTSCB, TTSCC). */
enum adin1110_mac_egress_capture {
	ADIN1110_MAC_EGRESS_CAPTURE_NONE = 0,
	ADIN1110_MAC_EGRESS_CAPTURE_A,
	ADIN1110_MAC_EGRESS_CAPTURE_B,
	ADIN1110_MAC_EGRESS_CAPTURE_C,
};

/** Unknown-destination forwarding flags. The P2 flags are ADIN2111 only. */
struct adin1110_mac_forward_mode {
	bool P1_FWD_UNK_TO_HOST;
	bool P2_FWD_UNK_TO_HOST;
	bool P1_FWD_UNK_TO_P2;
	bool P2_FWD_UNK_TO_P1;
};

/** Periodic time stamp timer settings. */
struct adin1110_mac_ts_timer_cfg {
	uint32_t period_ns;
	float duty_cycle;
	bool idle_state;
	uint32_t start_time_ns;
};

/** Time stamp as whole seconds and nanoseconds. */
struct adin1110_mac_ts_timespec {
	uint32_t sec;
	uint32_t nsec;
};

/** MAC statistics in register order, 0xA0 through 0xAD. */
struct adin1110_mac_stat_counter {
	uint32_t RX_FRM_CNT;
	uint32_t RX_BCAST_CNT;
	uint32_t RX_MCAST_CNT;
	uint32_t RX_UCAST_CNT;
	uint32_t RX_CRC_ERR_CNT;
	uint32_t RX_ALGN_ERR_CNT;
	uint32_t RX_LS_ERR_CNT;
	uint32_t RX_PHY_ERR_CNT;
	uint32_t TX_FRM_CNT;
	uint32_t TX_BCAST_CNT;
	uint32_t TX_MCAST_CNT;
	uint32_t TX_UCAST_CNT;
	uint32_t RX_DROP_FULL_CNT;
	uint32_t RX_DROP_FILT_CNT;
};

struct oa_tc6_desc;

/** MAC event identifiers. */
enum adin1110_mac_event {
	ADIN1110_MAC_EVT_LINK_CHANGE = 0,
	ADIN1110_MAC_EVT_TX_RDY,
	ADIN1110_MAC_EVT_P1_RX_RDY,
	ADIN1110_MAC_EVT_STATUS,
	ADIN1110_MAC_EVT_DYN_TBL_UPDATE,
	ADIN1110_MAC_EVT_RX_FRAME_RDY,
	ADIN1110_MAC_EVT_TIMESTAMP_RDY,
	ADIN1110_MAC_EVT_MAX,
};

/** Link state reported by the MAC. */
enum adin1110_mac_link_status {
	ADIN1110_MAC_LINK_STATUS_DOWN = 0,
	ADIN1110_MAC_LINK_STATUS_UP = 1,
};

/** Allocated by adin1110_mac_init(); does not initialize or own the transport.
 * Serialize control calls with any datapath using the same SPI device.
 * OA requires CONFIG_OA_TC6 and an initialized oa_desc. Its chunk size must
 * already match the requested CPS because transport buffers are sized at init.
 * config_sync must track the device's CONFIG0.SYNC state.
 */
struct adin1110_mac_desc {
	enum macphy_device_type device_type;
	struct capi_spi_device *comm_desc;
	struct oa_tc6_desc *oa_desc;
	bool is_oa_spi_enabled;
	bool append_crc;
	bool config_sync;
	enum adin1110_mac_ts_format timestamp_format;
};

/** Parameters for adin1110_mac_init(). */
struct adin1110_mac_init_param {
	enum macphy_device_type device_type;
	struct capi_spi_device *comm_desc;
	struct oa_tc6_desc *oa_desc;
	bool is_oa_spi_enabled;
	bool append_crc;
};

/** Allocate a MAC descriptor and initialize defaults without hardware I/O. */
int adin1110_mac_init(struct adin1110_mac_desc **desc,
		const struct adin1110_mac_init_param *param);
		
/** Free the MAC descriptor; borrowed SPI/OA handles remain owned by the caller. */
int adin1110_mac_remove(struct adin1110_mac_desc *desc);

/** Enable interrupt sources without storing application callbacks.
 * Mask outputs track each successfully written hardware register.
 */
int adin1110_mac_configure_event_irq(struct adin1110_mac_desc *desc,
		bool link_change, bool timestamp_ready,
		uint32_t *irq_mask0, uint32_t *irq_mask1);

/** Set CONFIG0.SYNC and record success in the MAC descriptor. */
int adin1110_mac_sync_config(struct adin1110_mac_desc *desc);

/* Read the MAC statistics counters of a port. */
int adin1110_mac_get_stat_counters(struct adin1110_mac_desc *desc,
		uint32_t port, struct adin1110_mac_stat_counter *stat);
		
/* Set the unknown-destination forwarding flags selected by mask. */
int adin1110_mac_set_forward_mode(struct adin1110_mac_desc *desc,
		struct adin1110_mac_forward_mode mode, uint32_t mask);
		
/* Read the unknown-destination forwarding flags. */
int adin1110_mac_get_forward_mode(struct adin1110_mac_desc *desc,
		struct adin1110_mac_forward_mode *mode);
		
/* Check the chunk payload size against oa_tc6_init(). A different size returns -ENOTSUP. */
int adin1110_mac_set_chunk_size(struct adin1110_mac_desc *desc,
		enum adin1110_mac_oa_cps cps);
		
/* Read the hardware chunk payload size, -EIO if it disagrees with OA framing. */
int adin1110_mac_get_chunk_size(struct adin1110_mac_desc *desc,
		enum adin1110_mac_oa_cps *cps);
		
/* Enable or disable cut-through forwarding for TX and RX. */
int adin1110_mac_set_cut_through_mode(struct adin1110_mac_desc *desc,
		bool tx_cte, bool rx_cte);
		
/* Read the cut-through forwarding settings for TX and RX. */
int adin1110_mac_get_cut_through_mode(struct adin1110_mac_desc *desc,
		bool *tx_cte, bool *rx_cte);
		
/* Write the raw MAC FIFO size register. Fails once the config is synced. */
int adin1110_mac_set_fifo_size(struct adin1110_mac_desc *desc, uint32_t value);

/* Read the raw MAC FIFO size register. */
int adin1110_mac_get_fifo_size(struct adin1110_mac_desc *desc, uint32_t *value);

/* Clear the FIFOs selected by mode. The ALL and P2P modes need ADIN2111. */
int adin1110_mac_clear_fifo(struct adin1110_mac_desc *desc,
		enum adin1110_mac_fifo_clr_mode mode);
		
/* Enable time stamps in the given format. NONE turns them off. */
int adin1110_mac_ts_enable(struct adin1110_mac_desc *desc,
		enum adin1110_mac_ts_format format);
		
/* Clear the time stamp capture registers. */
int adin1110_mac_ts_clear(struct adin1110_mac_desc *desc);

/* Start the periodic time stamp timer. Needs time stamps enabled. */
int adin1110_mac_ts_timer_start(struct adin1110_mac_desc *desc,
		struct adin1110_mac_ts_timer_cfg *config);
		
/* Stop the periodic time stamp timer. */
int adin1110_mac_ts_timer_stop(struct adin1110_mac_desc *desc);

/* Set the time stamp counter to an absolute time. */
int adin1110_mac_ts_set_timer_abs(struct adin1110_mac_desc *desc,
		uint32_t seconds, uint32_t nanoseconds);
		
/* Adjust the time stamp addend from a clock sync measurement. */
int adin1110_mac_ts_sync_clock(struct adin1110_mac_desc *desc,
		int64_t error, uint64_t reference_diff, uint64_t local_diff);
		
/* Read the external capture time stamp in the configured format. */
int adin1110_mac_ts_get_ext_capt_timestamp(struct adin1110_mac_desc *desc,
		struct adin1110_mac_ts_timespec *timestamp);
		
/* Read the egress time stamp of a capture register pair. */
int adin1110_mac_ts_get_egress_timestamp(struct adin1110_mac_desc *desc,
		enum adin1110_mac_egress_capture capture,
		struct adin1110_mac_ts_timespec *timestamp);
		
/* Convert raw time stamp register values to seconds and nanoseconds. */
int adin1110_mac_ts_convert(uint32_t low, uint32_t high,
		enum adin1110_mac_ts_format format,
		struct adin1110_mac_ts_timespec *timestamp);
		
/* Subtract two time stamps. */
int64_t adin1110_mac_ts_subtract(struct adin1110_mac_ts_timespec *first,
		struct adin1110_mac_ts_timespec *second);

#endif