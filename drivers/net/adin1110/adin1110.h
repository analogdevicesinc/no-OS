/******************************************************************************
 *   @file   adin1110.h
 *   @brief  Header file of the ADIN1110 driver.
 *   @author Ciprian Regus (ciprian.regus@analog.com)
********************************************************************************
 * Copyright 2023(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef _ADIN1110_H
#define _ADIN1110_H

#include <stdbool.h>
#include "capi_spi.h"
#include "capi_gpio.h"
#include "no_os_util.h"

#if defined(CONFIG_OA_TC6)
#include "oa_tc6.h"
#else
struct oa_tc6_desc;
struct oa_tc6_frame_buffer;
struct capi_spi_device;
#endif

#include "adin1110_mac.h"
#include "adin1110_phy.h"

#define ADIN1110_BUFF_LEN			1530
#define ADIN1110_OA_TX_BUFF_NUM			2
#define ADIN1110_OA_RX_BUFF_NUM			5
/* Most Generic SPI FIFO bursts one datapath poll may clock */
#define ADIN1110_STD_SPI_POLL_BURSTS		4
/* Generic SPI frame buffers the driver can hold queued per direction */
#define ADIN1110_TX_QUEUE_LEN			4
#define ADIN1110_RX_QUEUE_LEN			8
/* High priority RX queue entries (rx_hi_prio) */
#ifndef ADIN1110_RX_HP_QUEUE_LEN
#define ADIN1110_RX_HP_QUEUE_LEN		4
#endif
/* ADIN2111 forwarding table for ADIN2111_TX_PORT_AUTO, and its entry lifetime in age ticks */
#ifndef ADIN2111_FWD_TABLE_SIZE
#define ADIN2111_FWD_TABLE_SIZE			16
#endif
#ifndef ADIN2111_FWD_MAX_AGE
#define ADIN2111_FWD_MAX_AGE			16
#endif
/* Headroom for the SPI header, TA, CRC, frame header and RX time stamp ahead of a frame */
#define ADIN1110_FRAME_HDR_ROOM			16
/* Largest frame with FCS (1518 + 4), plus an 8 byte RX time stamp and the 4 byte read alignment */
#define ADIN1110_FRAME_BUFF_SIZE		1536
/* Longest RX time stamp, the 64-bit 1588 format */
#define ADIN1110_RX_TS_MAX_LEN			8
#define ADIN1110_ETH_ALEN			6
#define ADIN1110_ETHERTYPE_LEN			2
#define ADIN1110_ETH_HDR_LEN			14
#define ADIN1110_ADDR_FILT_LEN			16

#define ADIN1110_FCS_LEN			4
#define ADIN1110_MAC_LEN			6
#define ADIN1110_ETH_MIN_LEN			60
#define ADIN1110_ETH_MAX_LEN			1518
/* TX FIFO bytes the MAC uses per frame on top of the frame and its header */
#define ADIN1110_INTERNAL_SIZE_HEADER_LEN	2

/*
 * Generic SPI transfer buffer: read header and CRC (4) plus the longest frame
 * burst, 1536 bytes (frame header, 8 byte time stamp, 1518 byte frame and FCS,
 * 4 byte aligned).
 */
#define ADIN1110_BUFF_LEN			1540
/* Most registers one adin1110_reg_read_burst() call may read */
#define ADIN1110_MAX_BURST_REGS			16
/* Read header, TA/CRC byte, then 4 data + 1 CRC bytes per register */
#define ADIN1110_CTRL_BUFF_LEN			(4 + 5 * ADIN1110_MAX_BURST_REGS)


#define ADIN1110_ADDR_MASK			NO_OS_GENMASK(12, 0)
#define ADIN1110_RD_FRAME_SIZE			7
#define ADIN1110_WR_FRAME_SIZE			6
#define ADIN1110_RD_HDR_SIZE			3
#define ADIN1110_WR_HDR_SIZE			2
#define ADIN1110_PHY_ID_REG			1
#define ADIN1110_PHY_ID_OUI_MASK	NO_OS_GENMASK(31, 10)
#define ADIN1110_PHY_ID_MODEL_MASK	NO_OS_GENMASK(9, 4)
#define ADIN1110_PHY_ID_REV_MASK	NO_OS_GENMASK(3, 0)
#define ADIN1110_IDVER_REG			0x00

/* PHY vendor specific MMD 1 (0x1E) registers */
#define ADIN1110_MMD1_DEV_ID1_REG		0x0002
#define ADIN1110_MMD1_DEV_ID2_REG		0x0003
#define ADIN1110_MGMT_PRT_PKG_REG		0x8C22
#define ADIN1110_DIG_REV_REG			0x900E

#define ADIN1110_PHY_ID				0x0283BC91
#define ADIN2111_PHY_ID				0x0283BCA1

#define ADIN1110_PORTS				1
#define ADIN2111_PORTS				2

#define ADIN1110_CD_MASK			NO_OS_BIT(15)
#define ADIN1110_RW_MASK			NO_OS_BIT(13)

#define ADIN1110_SOFT_RST_REG			0x3C
#define ADIN1110_RESET_REG			0x03
#define ADIN1110_SWRESET			NO_OS_BIT(0)
#define ADIN1110_SWRESET_KEY1			0x4F1C
#define ADIN1110_SWRESET_KEY2			0xC1F4
#define ADIN1110_SWRELEASE_KEY1			0x6F1A
#define ADIN1110_SWRELEASE_KEY2			0xA1F6

#define ADIN1110_SPI_CD				NO_OS_BIT(7)
#define ADIN1110_SPI_RW             		NO_OS_BIT(5)

#define ADIN1110_CONFIG1_REG			0x04
#define ADIN1110_CONFIG1_SYNC			NO_OS_BIT(15)
#define ADIN1110_TXFCSVE				NO_OS_BIT(14)

#define ADIN1110_CONFIG2_REG			0x06
#define ADIN2111_P1_FWD_UNK2P2_MASK		NO_OS_BIT(13)
#define ADIN2111_P2_FWD_UNK2P1_MASK		NO_OS_BIT(14)
#define ADIN2111_P2_FWD_UNK2HOST_MASK		NO_OS_BIT(12)
#define ADIN2111_PORT_CUT_THRU_EN		NO_OS_BIT(11)
#define ADIN1110_CRC_APPEND			NO_OS_BIT(5)
#define ADIN1110_FWD_UNK2HOST_MASK		NO_OS_BIT(2)

#define ADIN1110_STATUS0_REG			0x08
#define ADIN1110_STATUS0_TXPE_MASK		NO_OS_BIT(0)
#define ADIN1110_RESETC_MASK			NO_OS_BIT(6)
#define ADIN1110_STATUS0_PHYINT			NO_OS_BIT(7)
#define ADIN1110_STATUS0_TTSCA_MASK		NO_OS_GENMASK(10, 8)
/* TXPE, TXBOE, TXBUE, RXBOE, LOFE, HDRE, RESETC, TXFCSE, CDPE */
#define ADIN1110_STATUS0_ERR_MASK		(NO_OS_GENMASK(6, 0) | \
						NO_OS_GENMASK(12, 11))

#define ADIN1110_STATUS1_REG			0x09
#define ADIN1110_LINK_STATE_MASK		NO_OS_BIT(0)
#define ADIN1110_LINK_CHANGE			NO_OS_BIT(1)
#define ADIN2111_P2_RX_RDY			NO_OS_BIT(17)
#define ADIN1110_SPI_ERR			NO_OS_BIT(10)
#define ADIN1110_RX_RDY				NO_OS_BIT(4)
#define ADIN1110_RX_RDY_HI			NO_OS_BIT(5)
#define ADIN1110_RX_IFG_ERR			NO_OS_BIT(8)
#define ADIN1110_RX_ECC_ERR			NO_OS_BIT(11)
#define ADIN1110_TX_ECC_ERR			NO_OS_BIT(12)
#define ADIN2111_P2_RX_RDY_HI			NO_OS_BIT(18)
#define ADIN2111_P2_PHYINT			NO_OS_BIT(19)
#define ADIN2111_P2_TTSCA_MASK			NO_OS_GENMASK(22, 20)
#define ADIN2111_P2_RX_IFG_ERR			NO_OS_BIT(23)
#define ADIN2111_P2_TXFCSE			NO_OS_BIT(24)

/* TTSCxH, TTSCxL pairs for capture A, B and C follow */
#define ADIN1110_TTSCAH_REG			0x10
#define ADIN2111_P2_TTSCAH_REG			0xF0
#define ADIN1110_TTSCAL_REG			0x11
#define ADIN2111_P2_TTSCAL_REG			0xF1

/* OA polls of STATUS0 for an egress capture before giving up */
#define ADIN1110_OA_TS_POLLS			1000

/* PHY interrupt status, cleared on read (MMD 0x1E / 0x1F) */
#define ADIN1110_CRSM_IRQ_STATUS_REG		0x0010
#define ADIN1110_PHY_SUBSYS_IRQ_STATUS_REG	0x0011
#define ADIN1110_PHY_SUBSYS_MMD		0x1F
#define ADIN1110_PHY_SUBSYS_IRQ_MASK_REG	0x0021
#define ADIN1110_PHY_LINK_STAT_CHNG		NO_OS_BIT(1)

#define ADIN1110_IMASK0_REG			0x0C
#define ADIN1110_IMASK1_REG			0x0D
#define ADIN2111_RX_RDY_IRQ			NO_OS_BIT(17)
#define ADIN1110_SPI_ERR_IRQ			NO_OS_BIT(10)
#define ADIN1110_PHYINT_IRQ			NO_OS_BIT(7)
#define ADIN1110_RX_RDY_IRQ			NO_OS_BIT(4)
#define ADIN1110_TX_RDY_IRQ			NO_OS_BIT(3)

#define ADIN1110_MDIOACC(x)			(0x20 + (x))
#define ADIN1110_MDIO_TRDONE			NO_OS_BIT(31)
#define ADIN1110_MDIO_TAERR			NO_OS_BIT(30)
#define ADIN1110_MDIO_ST			NO_OS_GENMASK(29, 28)
#define ADIN1110_MDIO_OP			NO_OS_GENMASK(27, 26)
#define ADIN1110_MDIO_PRTAD			NO_OS_GENMASK(25, 21)
#define ADIN1110_MDIO_DEVAD			NO_OS_GENMASK(20, 16)
#define ADIN1110_MDIO_DATA			NO_OS_GENMASK(15, 0)

#define ADIN1110_MMD_ACR_DEVAD_MASK		NO_OS_GENMASK(4, 0)
#define ADIN1110_MMD_ACR_FUNCTION_MASK		NO_OS_GENMASK(15, 14)
#define ADIN1110_MMD_ACCESS_MASK		NO_OS_GENMASK(15, 0)
#define ADIN1110_MMD_ACCESS_CTRL_REG		0x0D
#define ADIN1110_MMD_ACCESS_REG			0x0E

#define ADIN1110_MI_SFT_PD_MASK			NO_OS_BIT(11)
#define ADIN1110_MDIO_PHY_ID(x)			((x) + 1)
#define ADIN1110_MI_CONTROL_REG			0x0

#define ADIN1110_CRSM_SFT_PD_CNTRL_REG		0x8812
#define ADIN1110_CRSM_SFT_PD_MASK		NO_OS_BIT(0)

#define ADIN2111_DIGIO_PINMUX_TS_TIMER_MASK	NO_OS_GENMASK(7, 6)
#define ADIN2111_DIGIO_PINMUX_TS_CAPT_MASK	NO_OS_GENMASK(5, 4)

#define ADIN1110_TX_FSIZE_REG			0x30
#define ADIN1110_TX_REG				0x31
#define ADIN1110_TX_SPACE_REG			0x32

#define ADIN1110_FIFO_CLR_REG			0x36
#define ADIN1110_FIFO_CLR_RX_MASK		NO_OS_BIT(0)
#define ADIN1110_FIFO_CLR_TX_MASK		NO_OS_BIT(1)

#define ADIN1110_FIFO_MAX_SIZE_KB			28u
#define ADIN1110_FIFO_SIZE_UNIT_KB			2u
#define ADIN1110_FIFO_SIZE_FIELD_COUNT		7u
#define ADIN1110_FIFO_HTX_SIZE_MASK			NO_OS_GENMASK(3, 0)
#define ADIN1110_FIFO_P1_RX_LO_SIZE_MASK	NO_OS_GENMASK(7, 4)
#define ADIN1110_FIFO_P1_RX_HI_SIZE_MASK	NO_OS_GENMASK(11, 8)
#define ADIN2111_FIFO_P2_RX_LO_SIZE_MASK	NO_OS_GENMASK(15, 12)
#define ADIN2111_FIFO_P2_RX_HI_SIZE_MASK	NO_OS_GENMASK(19, 16)
#define ADIN2111_FIFO_P1_TX_SIZE_MASK		NO_OS_GENMASK(23, 20)
#define ADIN2111_FIFO_P2_TX_SIZE_MASK		NO_OS_GENMASK(27, 24)

#define ADIN1110_MAC_RST_STATUS_REG		0x3B

#define ADIN2111_MAC_ADDR_APPLY2PORT2		NO_OS_BIT(31)
#define ADIN1110_MAC_ADDR_APPLY2PORT		NO_OS_BIT(30)
#define ADIN2111_MAC_ADDR_TO_OTHER_PORT		NO_OS_BIT(17)
#define ADIN1110_MAC_ADDR_TO_HOST		NO_OS_BIT(16)

#define ADIN1110_MAC_ADDR_FILT_UPR_REG(x)	(0x50 + 2 * (x))
#define ADIN1110_MAC_ADDR_FILT_LWR_REG(x)	(0x51 + 2 * (x))

#define ADIN1110_MAC_ADDR_UPR_MASK		NO_OS_GENMASK(15, 0)
#define ADIN1110_MAC_ADDR_LWR_MASK		NO_OS_GENMASK(31, 0)

#define ADIN1110_MAC_ADDR_MASK_UPR_REG		0x70
#define ADIN1110_MAC_ADDR_MASK_LWR_REG		0x71

#define ADIN1110_RX_FRM_CNT_REG			0xA0
#define ADIN1110_RX_CRC_ERR_CNT_REG		0xA4
#define ADIN1110_RX_ALGN_ERR_CNT_REG		0xA5
#define ADIN1110_RX_LS_ERR_CNT_REG		0xA6
#define ADIN1110_RX_PHY_ERR_CNT_REG		0xA7
#define ADIN1110_TX_FRM_CNT_REG			0xA8
#define ADIN1110_TX_BCAST_CNT_REG		0xA9
#define ADIN1110_TX_MCAST_CNT_REG		0xAA
#define ADIN1110_TX_UCAST_CNT_REG		0xAB
#define ADIN1110_RX_BCAST_CNT_REG		0xA1
#define ADIN1110_RX_MCAST_CNT_REG		0xA2
#define ADIN1110_RX_UCAST_CNT_REG		0xA3

#define ADIN1110_RX_DROP_FULL_CNT_REG		0xAC
#define ADIN1110_RX_DROP_FILT_CNT_REG		0xAD
/* Port 2 copy of the 0xA0-0xAD counters */
#define ADIN2111_P2_STAT_CNT_OFFSET		0x30

#define ADIN1110_RX_FSIZE_REG			0x90
#define ADIN1110_RX_REG				0x91

#define ADIN2111_RX_P2_FSIZE_REG		0xC0
#define ADIN2111_RX_P2_REG			0xC1

#define ADIN1110_CLEAR_STATUS0			0xFFF

/* MDIO_OP codes */
#define ADIN1110_MDIO_OP_ADDR			0x0
#define ADIN1110_MDIO_OP_WR			0x1
#define ADIN1110_MDIO_OP_RD			0x3

#define ADIN1110_WR_HEADER_LEN			2
#define ADIN1110_FRAME_HEADER_LEN		2

/* Generic SPI frame header, sent big-endian ahead of each FIFO frame */
#define ADIN1110_FRAME_HDR_PORT			NO_OS_BIT(0)
#define ADIN1110_FRAME_HDR_TS_PRESENT		NO_OS_BIT(2)
#define ADIN1110_FRAME_HDR_TS_PARITY		NO_OS_BIT(3)
#define ADIN1110_FRAME_HDR_EGRESS_CAPT		NO_OS_GENMASK(7, 6)
#define ADIN1110_FRAME_HDR_PRIO			NO_OS_BIT(10)
#define ADIN1110_RD_HEADER_LEN			3
#define ADIN1110_REG_LEN			4
#define ADIN1110_CRC_LEN			1
#define ADIN1110_FEC_LEN			4

#define ADIN1110_TS_ADDEND 			0x80
#define ADIN1110_TS_TS_CFG			0x84

#define ADIN_MAC_MULTICAST_ADDR_SLOT		0
#define ADIN_MAC_BROADCAST_ADDR_SLOT		1
#define ADIN_MAC_P1_ADDR_SLOT			2
#define ADIN_MAC_P2_ADDR_SLOT			3
#define ADIN_MAC_FDB_ADDR_SLOT			4

/**
 * @brief The chips supported by this driver.
 */
enum adin1110_chip_id {
	ADIN1110,
	ADIN2111,
};

/**
 * @brief Generic SPI FIFO burst in flight.
 */
enum adin1110_std_spi_xfer {
	ADIN1110_STD_SPI_XFER_NONE,
	ADIN1110_STD_SPI_XFER_RX,
	ADIN1110_STD_SPI_XFER_TX,
	/* A chunk of a frame too big for a frame buffer, read out and dropped */
	ADIN1110_STD_SPI_XFER_DRAIN,
};

/**
 * @brief Generic SPI frame events reported to the application callback.
 */
enum adin1110_event {
	/* A TX frame was written to the TX FIFO, data: struct adin1110_eth_buff */
	ADIN1110_EVT_TX_DONE,
	/* A frame was received into the driver RX queue, data: struct adin1110_eth_buff */
	ADIN1110_EVT_RX_DONE,
	/* The SPI write of a TX frame failed, it was dropped. data: struct adin1110_eth_buff */
	ADIN1110_EVT_TX_ERROR,
	/* The SPI read of an RX frame failed, it was dropped. data: struct adin1110_eth_buff */
	ADIN1110_EVT_RX_ERROR,
	/*
	 * Link status changed, data: struct adin1110_status. ADIN1110: from
	 * STATUS1.LINK_CHANGE, ADIN2111: from a port's PHY interrupt.
	 */
	ADIN1110_EVT_LINK_CHANGE,
	/* A TX timestamp was captured (TTSCAx), data: struct adin1110_status */
	ADIN1110_EVT_TIMESTAMP_RDY,
	/*
	 * Any other unmasked nINT source: errors, reset complete, PHY interrupt.
	 * Fires after the specific events, data: struct adin1110_status
	 */
	ADIN1110_EVT_STATUS,
	ADIN1110_EVT_MAX,
};

/**
 * @brief Interrupt status information  passed to the status event callbacks.
 */
struct adin1110_status {
	/* STATUS0 and STATUS1 as read, before being cleared */
	uint32_t status0;
	uint32_t status1;
	/*
	 * Per port PHY interrupt status, read when PHYINT is set: CRSM_IRQ_STATUS
	 * in bits 15:0, PHY_SUBSYS_IRQ_STATUS in bits 31:16. 0 if not read.
	 */
	uint32_t phy_status[2];
	/* OA LINK_CHANGE: interface link state (either port up on ADIN2111). */
	bool link_up;
	/* TIMESTAMP_RDY: captures A/B/C for Port 1 (STATUS0) and Port 2 (STATUS1) */
	struct adin1110_mac_ts_timespec egress_ts[3];
	struct adin1110_mac_ts_timespec p2_egress_ts[3];
};

struct adin1110_frame_buffer;

/**
 * @brief Circular queue for storing TX and RX frames.
 *        Frame insertion and removal are managed independently,
 *        allowing one operation to run in an interrupt context.
 */
struct adin1110_queue {
	void *entries;
	uint32_t entry_size;
	/* Number of entries, a power of two so the counters can wrap */
	uint32_t len;
	volatile uint32_t head;
	volatile uint32_t tail;
};

/*
 * Application callback set by adin1110_register_callback(). data is the
 * struct adin1110_eth_buff for the TX/RX done and error events, the struct
 * adin1110_status for the other events. In Generic SPI with DMA it runs in
 * the SPI DMA interrupt, otherwise from adin1110_poll(): keep it short.
 */
typedef void (*adin1110_event_cb_t)(void *arg, enum adin1110_event event,
				    void *data);

struct adin1110_frame;

/**
 * @brief ADIN1110 Standard SPI device descriptor.
 *
 * Queue entries hold frame pointers, not frame data.
 */
struct adin1110_std_spi {
	/* Filled TX buffers waiting for a write to the TX FIFO. */
	struct adin1110_queue tx_pending_q;
	/* Supplies reusable buffers from the normal-priority RX pool. */
	struct adin1110_queue rx_empty_q;
	/* Current TX frame, retained while waiting for TX FIFO space. */
	struct adin1110_frame *tx_cur;
	/* Destination frame for the current RX FIFO burst. */
	struct adin1110_frame *rx_cur;
	/* Reusable TX buffers available to adin1110_write_fifo(). */
	struct adin1110_queue tx_available_q;
	/* Number of failed TX bursts; their frames are dropped without retry. */
	volatile uint32_t tx_errors;
	/* Delivers received normal-priority frames to the application. */
	struct adin1110_queue rx_received_q[ADIN2111_PORTS];
	/* Number of failed RX bursts; their frames are dropped. */
	volatile uint32_t rx_errors;
	/* Number of delivered RX frames that failed the software FCS check. */
	volatile uint32_t rx_fcs_errors;
	/* Supplies reusable buffers from the high-priority RX pool. */
	struct adin1110_queue rx_hp_empty_q;
	/* Delivers received high-priority frames to the application. */
	struct adin1110_queue rx_hp_received_q[ADIN2111_PORTS];
	/* Number of RX frames dropped because no buffer of their priority was free. */
	volatile uint32_t rx_prio_dropped;
	/* Whether rx_cur came from the high-priority RX queue. */
	bool rx_cur_hp;
	/* Number of RX frames too large for a buffer, drained and dropped. */
	volatile uint32_t rx_oversize;
	/* Bytes of the oversized frame still to drain from the RX FIFO. */
	uint32_t drain_left;
	/* Number of bytes in the current drain burst. */
	uint32_t drain_chunk;
	/* Port index of the RX FIFO being drained. */
	uint8_t drain_port;
	/* Registered application callbacks, indexed by enum adin1110_event. */
	adin1110_event_cb_t cb[ADIN1110_EVT_MAX];
	/* Application argument for each callback, indexed by the same event. */
	void *cb_arg[ADIN1110_EVT_MAX];
	/* Last value written to IMASK0; set bits mask their nINT sources. */
	uint32_t imask0;
	/* Last value written to IMASK1; set bits mask their nINT sources. */
	uint32_t imask1;
	/* Last serviced interrupt status, passed to status event callbacks. */
	struct adin1110_status status;
	/* Cached free TX FIFO bytes, refreshed from TX_SPACE when insufficient. */
	uint32_t tx_space;
	/* Bitmask of ports whose RX FIFO may hold frames. */
	uint8_t rx_rdy;
	/* Bitmask of ports whose RX_RDY was cleared since their last frame. */
	uint8_t rx_cleared;
	/* Whether the last frame burst was RX rather than TX. */
	bool last_rx;
	/* Whether frame bursts use non-blocking DMA with an SPI callback. */
	bool dma;
	/* Whether nINT has been observed; RX FIFOs are polled until then. */
	bool irq_driven;
	/* Set when nINT is seen and interrupt service is pending. */
	volatile bool irq_pending;
	/* Whether STATUS0/1 still need to be read and cleared after nINT. */
	bool status_owed;
	/* Whether the cached link state has been initialized. */
	bool link_valid;
	/* Most recently observed link state. */
	bool link_up;
	/* Timestamp in microseconds used to schedule link checks. */
	uint64_t link_check_us;
	/* Counter used by the link polling logic. */
	uint32_t link_polls;

	/* Current FIFO burst type: RX, TX, drain, or none. */
	enum adin1110_std_spi_xfer xfer;
	/* CAPI SPI transfer descriptor for the current burst. */
	struct capi_spi_transfer spi_xfer;
	/* Whether completion of the current non-blocking SPI burst was reported. */
	volatile bool xfer_done;
	/* Whether the current non-blocking SPI burst reported an error. */
	volatile bool xfer_error;
	/* Size in bytes of the frame for the current RX FIFO burst. */
	uint32_t rx_frame_size;
	/* Source port index for the current RX FIFO burst. */
	uint8_t rx_port;
	/* Whether RX timestamps are enabled via FTSE by adin1110_ts_enable(). */
	bool ts_expect;
	/* RX timestamp width (4 or 8 bytes), retained after disabling for queued frames. */
	uint8_t ts_width;
	/* Number of timestamp bytes reserved in the current RX FIFO burst. */
	uint8_t rx_ts_len;
};

/**
 * @brief Optional callbacks for scheduling deferred driver service.
 *
 * request() queues service when the driver cannot poll inline. A zero delay
 * queues it without a timer; a nonzero delay requests a wakeup in microseconds.
 * Return 0 if accepted or a negative error. Never run poll or service inline.
 * cancel() must ensure queued wakeups can no longer run before context is freed.
 * The driver passes context to both callbacks. The callbacks must be safe in
 * every execution context from which they are called.
 */
struct adin1110_service_scheduler {
	int (*request)(void *context, uint32_t delay_us);
	void (*cancel)(void *context);
	void *context;
};

/** OPEN Alliance TX frame record: length, egress port and whether TX done is reported. */
struct adin1110_oa_tx_info {
	uint32_t len;
	uint32_t port;
	/* False for the port 1 copy of a frame sent to both ports */
	bool report_tx_done;
};

/**
 * @brief ADIN1110 device descriptor.
 */
struct adin1110_desc {
	enum adin1110_chip_id chip_type;
	struct capi_spi_device *comm_desc;
	struct adin1110_mac_desc *mac_desc;
	/* PHY driver of each port, MDIO access through this descriptor */
	struct adin1110_phy_desc *phy_desc[ADIN2111_PORTS];
	uint8_t mac_address[ADIN1110_ETH_ALEN];
	uint8_t *data;
	/* Register access buffer, separate so a FIFO burst may be in flight */
	uint8_t ctrl_buf[ADIN1110_CTRL_BUFF_LEN];
	struct capi_gpio_pin *reset_gpio;
	struct capi_gpio_pin *int_gpio;
	bool oa_tc6_spi;
	/* Use the non-blocking DMA datapath of the OPEN Alliance protocol */
	bool oa_tc6_async;
	/* Use the non-blocking DMA datapath of the Generic SPI protocol */
	bool std_spi_async;
	bool append_crc;
	/* The host appends the TX FCS and checks the RX FCS */
	bool sw_fcs;
	/* Separate high priority RX queue (Generic SPI async only) */
	bool rx_hi_prio;
	/* ADIN2111 TS pin assignment, re-applied after adin1110_sw_reset() */
	enum adin2111_ts_timer_pin ts_timer_pin;
	enum adin2111_ts_capt_pin ts_capt_pin;
	/* ADIN2111 forwarding table; the next entry replaced when it is full */
	struct adin2111_dynamic_table_entry fwd[ADIN2111_FWD_TABLE_SIZE];
	uint32_t fwd_next;
	
	/* Configuration has been synchronized.*/
	bool config_sync;

	struct oa_tc6_desc *oa_desc;
	struct oa_tc6_frame_buffer *oa_tx_pool;
	struct oa_tc6_frame_buffer *oa_rx_pool;
	/* OA TX frames handed to oa_tc6, oldest first, for their TX done report */
	struct adin1110_oa_tx_info oa_tx_buf[ADIN1110_OA_TX_BUFF_NUM];
	struct adin1110_queue oa_tx_q;
	/* oa_tc6 TX frame count already reported */
	uint64_t oa_tx_frames;
	/* Passed to OA TX done callbacks: len and port only, no frame data */
	struct adin1110_eth_buff *oa_tx_report;
	/* An OA frame requested an egress time stamp not reported yet */
	bool oa_ts_wait;
	/* STATUS0 polls made for that time stamp */
	uint32_t oa_ts_polls;
	/* Storage of the TX queue frames, Generic SPI async mode */
	struct adin1110_frame *tx_frames;
	/* Storage of the RX queue frames, Generic SPI async mode */
	struct adin1110_frame *rx_frames;
	struct adin1110_std_spi std_spi;
	/* Application pointer, see adin1110_set_user_context() */
	void *user_context;
	struct adin1110_service_scheduler service_scheduler;
	volatile bool service_pending;
	volatile bool service_active;
	volatile uint32_t ongoing_transfer;
	/* Last datapath SPI error, and a count so a reader never clears a newer one */
	volatile int datapath_err;
	volatile uint32_t datapath_err_cnt;
	uint32_t datapath_err_seen;
};

/**
 * @brief Device identification, read by adin1110_get_device_id().
 */
struct adin_device_id {
	/* PHY 1 MMD1 device identifier: OUI, model and revision */
	uint32_t phy_id;
	uint32_t oui;
	uint8_t model_num;
	uint8_t rev_num;
	uint16_t dig_rev_num;
	uint8_t pkg_type;
	/* MAC IDVER register */
	uint32_t mac_id;
};

/**
 * @brief Initialization parameter for the device descriptor.
 */
struct adin1110_init_param {
	enum adin1110_chip_id chip_type;
	/* CAPI SPI device, used by both SPI protocols */
	struct capi_spi_device *comm_desc;
	/* Optional, NULL to reset over SPI. Owned by the caller */
	struct capi_gpio_pin *reset_gpio;
	struct capi_gpio_pin *int_gpio;
	uint8_t mac_address[ADIN1110_ETH_ALEN];
	bool append_crc;
	bool oa_tc6_spi;
	/* Use the non-blocking DMA datapath of the OPEN Alliance protocol */
	bool oa_tc6_async;
	/* Use the non-blocking DMA datapath of the Generic SPI protocol */
	bool std_spi_async;
	/* ADIN2111 only, set through the port 1 PHY; ignored on ADIN1110 */
	enum adin2111_ts_timer_pin ts_timer_pin;
	enum adin2111_ts_capt_pin ts_capt_pin;
	/*
	 * Host FCS, to catch SPI corruption: the host appends the TX FCS
	 * (CRC_APPEND cleared, TXFCSVE set) and checks the RX FCS. OA SPI:
	 * passed to oa_tc6, which drops bad RX frames
	 */
	bool sw_fcs;
	/*
	 * Generic SPI async only: high priority frames get their own RX queue,
	 * read with adin1110_read_fifo_prio(). A frame with no free RX frame
	 * of its priority is dropped. Ignored otherwise: frames are processed
	 * in arrival order whatever their RX FIFO.
	 */
	bool rx_hi_prio;
};

/** Port index for the ADIN2111 forwarding API. ADIN2111_PORT_NOP means no port. */
enum adin2111_port {
	ADIN2111_PORT_NOP = -1,
	ADIN2111_PORT_1 = 0,
	ADIN2111_PORT_2 = 1,
	ADIN2111_PORT_NUM = 2,
};

/**
 * @brief ADIN2111 TS_TIMER pin, DIGIO_PINMUX.DIGIO_TSTIMER_PINMUX values.
 */
enum adin2111_ts_timer_pin {
	ADIN2111_TS_TIMER_MUX_LED_0 = (ENUM_DIGIO_PINMUX_DIGIO_TSTIMER_PINMUX_LED_0),
	ADIN2111_TS_TIMER_MUX_INT_N = (ENUM_DIGIO_PINMUX_DIGIO_TSTIMER_PINMUX_INT_N),
	ADIN2111_TS_TIMER_MUX_NA = (ENUM_DIGIO_PINMUX_DIGIO_TSTIMER_PINMUX_TS_TIMER_NA),
};

/**
 * @brief ADIN2111 TS_CAPT pin, DIGIO_PINMUX.DIGIO_TSCAPT_PINMUX values.
 */
enum adin2111_ts_capt_pin {
	/*!< TS_CAPT assigned to LED_1. */
    ADIN2111_TS_CAPT_MUX_LED_1  =  (0X0001U),
	/*!< TS_CAPT assigned to TEST_1. */
    ADIN2111_TS_CAPT_MUX_TEST_1 =  (0X0002U),
	/*!< TS_CAPT not assigned to any pin. */
    ADIN2111_TS_CAPT_MUX_NA     =  (0X0003U),
};

/**
 * @brief ADIN2111 Dynamic forwarding table entry.
 */
struct adin2111_dynamic_table_entry {
	/* Age of the entry, if 0 the entry is not valid. */
	uint8_t age;
	/* Frames with the MAC address source were received from this port. */
	uint8_t from_port;
	/* MAC address. */
	uint8_t mac_address[ADIN1110_ETH_ALEN];
	/* The entry has been refreshed by another frame arriving from the
	 * same source address. */
	uint8_t refresh;
};

/**
 * @brief ADIN2111 TX destination for adin2111_submit_tx_frame().
 */
enum adin2111_tx_port {
	ADIN2111_TX_PORT_1,
	ADIN2111_TX_PORT_2,
	/* Transmit frames based on dynamic forwarding table. */
	ADIN2111_TX_PORT_AUTO,
	/* Transmit frames on both ports. */
	ADIN2111_TX_PORT_FLOOD,
};

/**
 * @brief Buffer structure used for frame RX and TX transactions.
 */
struct adin1110_eth_buff {
	/* Frame length: MAC addresses, EtherType and payload, without FCS */
	uint32_t len;
	/* Destination MAC address */
	uint8_t mac_dest[ADIN1110_ETH_ALEN];
	/* Source MAC address */
	uint8_t mac_source[ADIN1110_ETH_ALEN];
	/* EtherType, in network byte order */
	uint8_t ethertype[ADIN1110_ETHERTYPE_LEN];
	/* Payload, len - ADIN1110_ETH_HDR_LEN bytes. RX: needs room for 1508 bytes */
	uint8_t *payload;
	/* Set by the driver: RX ingress port; TX done: the port written last */
	uint32_t port;
	/* Set by the driver: RX only, the frame came from the high priority RX FIFO */
	bool prio;
	/* Set by the driver: RX only, timestamp and timestamp_ext hold a valid time stamp */
	bool timestamp_valid;
	/* Set by the driver: RX only, the 32-bit time stamp, or the nanoseconds of the 64-bit one */
	uint32_t timestamp;
	/* Set by the driver: RX only, the seconds of the 64-bit 1588 time stamp */
	uint32_t timestamp_ext;
	/* Set by the driver: RX only, sw_fcs: the FCS did not match, the frame is delivered anyway */
	bool fcs_error;
};

/* Functions for both ADIN1110 and ADIN2111. */

/*  Initialize an empty queue over a caller-provided entry array. */
int adin1110_queue_init(struct adin1110_queue *, void *, uint32_t, uint32_t);

/* Get the number of entries in a queue. */
uint32_t adin1110_queue_count(const struct adin1110_queue *);

/*  Get the number of free entries in a queue. */
uint32_t adin1110_queue_available(const struct adin1110_queue *);

/* Check whether a queue has no free entries. */
bool adin1110_queue_full(const struct adin1110_queue *);

/* Check whether a queue has no entries. */
bool adin1110_queue_empty(const struct adin1110_queue *);

/* Add a frame at the head of a queue.*/
int adin1110_queue_add(struct adin1110_queue *, const void *);

/* Remove the oldest frame of a queue. */
int adin1110_queue_remove(struct adin1110_queue *, void *);

/* Reset both the MAC and PHY. */
int adin1110_sw_reset(struct adin1110_desc *);

/* Update a register's value based on a mask */
int adin1110_reg_update(struct adin1110_desc *, uint16_t, uint32_t, uint32_t);

/* Write a register's value */
int adin1110_reg_write(struct adin1110_desc *, uint16_t, uint32_t);

/* Read a register's value */
int adin1110_reg_read(struct adin1110_desc *, uint16_t, uint32_t *);

/* Notify the driver of an interrupt from the device, ISR safe */
int adin1110_irq(struct adin1110_desc *);

/* Write a frame to the TX FIFO */
int adin1110_write_fifo(struct adin1110_desc *, uint32_t,
			struct adin1110_eth_buff *);

/* Write a frame and capture its egress time stamp into a TTSCx register pair. */
int adin1110_write_fifo_egress(struct adin1110_desc *, uint32_t,
				struct adin1110_eth_buff *,
				enum adin1110_mac_egress_capture);

/* Read a frame from the RX FIFO */
int adin1110_read_fifo(struct adin1110_desc *, uint32_t,
		       struct adin1110_eth_buff *);

		       /* Read a frame of one priority from the RX FIFO. */
int adin1110_read_fifo_prio(struct adin1110_desc *, uint32_t, bool,
			    struct adin1110_eth_buff *);
			    
/* Get a TX frame buffer to fill in place (OPEN Alliance mode only) */
int adin1110_get_tx_frame(struct adin1110_desc *,
			  struct oa_tc6_frame_buffer **);

/* Check whether a TX frame buffer is free (OPEN Alliance mode) */
bool adin1110_tx_ready(struct adin1110_desc *);

/* Queue a frame from adin1110_get_tx_frame() for transmission */
int adin1110_send_frame(struct adin1110_desc *, uint32_t,
			struct oa_tc6_frame_buffer *);

/* Take the next received frame in place (OPEN Alliance mode only) */
int adin1110_get_rx_frame(struct adin1110_desc *, uint32_t,
			  struct oa_tc6_frame_buffer **);

/* Return a frame from adin1110_get_rx_frame() */
int adin1110_put_rx_frame(struct adin1110_desc *,
			  struct oa_tc6_frame_buffer *);

/* Set the application callback for a frame or status event. */
int adin1110_register_callback(struct adin1110_desc *, enum adin1110_event,
			       adin1110_event_cb_t, void *);

/* Run the frame datapath once; deferred while a DMA transfer is in flight. */
int adin1110_poll(struct adin1110_desc *);

/* Check whether a datapath DMA transfer is still in flight. */
bool adin1110_xfer_in_flight(struct adin1110_desc *);

/* Write a PHY register using clause 22 */
int adin1110_mdio_write(struct adin1110_desc *, uint32_t, uint32_t, uint16_t);

/* Read a PHY register using clause 22 */
int adin1110_mdio_read(struct adin1110_desc *, uint32_t, uint32_t, uint16_t *);

/* Write a PHY register using clause 45 */
int adin1110_mdio_write_c45(struct adin1110_desc *, uint32_t, uint32_t,
			    uint32_t,
			    uint16_t);

/* Read a PHY register using clause 45 */
int adin1110_mdio_read_c45(struct adin1110_desc *, uint32_t, uint32_t, uint16_t,
			   uint16_t *);

/* Get the link state for a given port */
int adin1110_link_state(struct adin1110_desc *, uint32_t *);

/* Set a port in promiscuous mode. All MAC filters are dropped */
int adin1110_set_promisc(struct adin1110_desc *, uint32_t, bool);

/* Read a port's promiscuous mode setting. */
int adin1110_get_promisc(struct adin1110_desc *, uint32_t, bool *);

/* Read a port's MAC statistics counters. */
int adin1110_get_stat_counters(struct adin1110_desc *, uint32_t,
			       struct adin1110_mac_stat_counter *);

/* Set CONFIG0.SYNC to signal that the MAC configuration is complete. Required after init and reset. */
int adin1110_sync_config(struct adin1110_desc *);

/* Set the OPEN Alliance chunk payload size. */
int adin1110_set_chunk_size(struct adin1110_desc *, enum adin1110_mac_oa_cps);

/* Read the OPEN Alliance chunk payload size. */
int adin1110_get_chunk_size(struct adin1110_desc *, enum adin1110_mac_oa_cps *);

/* Enable or disable cut-through forwarding for TX, RX and, on ADIN2111, port to port. */
int adin1110_set_cut_through_mode(struct adin1110_desc *, bool, bool, bool);

/* Read the cut-through forwarding settings. */
int adin1110_get_cut_through_mode(struct adin1110_desc *, bool *, bool *, bool *);

/* Set the MAC FIFO sizes. The combined allocation must not exceed 28 KB. */
int adin1110_set_fifo_size(struct adin1110_desc *, struct adin1110_mac_fifo_size);

/* Read the MAC FIFO sizes. */
int adin1110_get_fifo_size(struct adin1110_desc *, struct adin1110_mac_fifo_size *);

/* Clear the MAC FIFOs. */
int adin1110_clear_fifo(struct adin1110_desc *, enum adin1110_mac_fifo_clr_mode);

/* Enable RX and TX time stamps in the given format. */
int adin1110_ts_enable(struct adin1110_desc *, enum adin1110_mac_ts_format);

/* Clear the time stamp capture registers. */
int adin1110_ts_clear(struct adin1110_desc *);

/* Start the time stamp timer. */
int adin1110_ts_timer_start(struct adin1110_desc *,
		struct adin1110_mac_ts_timer_cfg *);

/* Stop the time stamp timer. */
int adin1110_ts_timer_stop(struct adin1110_desc *);

/* Set the time stamp timer to an absolute time. */
int adin1110_ts_set_timer_abs(struct adin1110_desc *, uint32_t, uint32_t);

/* Sync the time stamp clock from a clock measurement. */
int adin1110_ts_sync_clock(struct adin1110_desc *, int64_t, uint64_t, uint64_t);

/* Read the egress time stamp of a TTSCx register pair. */
int adin1110_ts_get_egress_timestamp(struct adin1110_desc *,
		enum adin1110_mac_egress_capture, struct adin1110_mac_ts_timespec *);

/* Read the external capture time stamp. */
int adin1110_ts_get_ext_capt_timestamp(struct adin1110_desc *,
		struct adin1110_mac_ts_timespec *);

/* Convert a raw time stamp to seconds and nanoseconds. */
int adin1110_ts_convert(uint32_t, uint32_t, enum adin1110_mac_ts_format,
		struct adin1110_mac_ts_timespec *);

/* Subtract two time stamps. */
int64_t adin1110_ts_subtract(struct adin1110_mac_ts_timespec *,
		struct adin1110_mac_ts_timespec *);

/* Read the device identification from PHY 1 and the MAC. */
int adin1110_get_device_id(struct adin1110_desc *, struct adin_device_id *);

/* Copy the optional scheduling hooks; NULL clears them. */
int adin1110_set_service_scheduler(struct adin1110_desc *,
		const struct adin1110_service_scheduler *);

/* Latch a service request without SPI access. */
int adin1110_service_request(struct adin1110_desc *);

/* Consume pending work with at most one datapath poll. */
int adin1110_service_run(struct adin1110_desc *);

/* Check whether service work is pending. Does not acknowledge requests. */
bool adin1110_service_pending(struct adin1110_desc *);

/* Get the last datapath SPI error since the previous call, 0 if none. */
int adin1110_get_datapath_error(struct adin1110_desc *);

/* Store an application pointer in the descriptor. */
int adin1110_set_user_context(struct adin1110_desc *, void *);

/* Get the application pointer stored by adin1110_set_user_context(). */
void *adin1110_get_user_context(struct adin1110_desc *);

/* Set the auto-negotiation advertised TX mode of a port's PHY. */
int adin1110_an_adv_tx_mode(struct adin1110_desc *, uint32_t,
			    enum adin1110_phy_an_adv_tx_mode);

/* Set the auto-negotiation advertised master/slave configuration of a port's PHY. */
int adin1110_an_adv_mst_slv_cfg(struct adin1110_desc *, uint32_t,
				enum adin1110_phy_an_adv_master_slave_cfg);

/* Enable or disable auto-negotiation on a port's PHY. */
int adin1110_an_enable(struct adin1110_desc *, uint32_t, bool);

/* Put a port's PHY into software power-down. */
int adin1110_enter_software_powerdown(struct adin1110_desc *, uint32_t);

/* Take a port's PHY out of software power-down. */
int adin1110_exit_software_powerdown(struct adin1110_desc *, uint32_t);

/* Read whether a port's PHY is in software power-down. */
int adin1110_get_software_powerdown(struct adin1110_desc *, uint32_t, bool *);

/* Read the link status of a port's PHY. */
int adin1110_get_link_status(struct adin1110_desc *, uint32_t,
			     enum adin1110_phy_link_status *);

/* Restart auto-negotiation on a port's PHY. */
int adin1110_renegotiate(struct adin1110_desc *, uint32_t);

/* Read the auto-negotiation status of a port's PHY. */
int adin1110_get_an_status(struct adin1110_desc *, uint32_t,
			   struct adin1110_phy_an_status *);

/* Reset a port's PHY. */
int adin1110_reset_phy(struct adin1110_desc *, uint32_t,
		       enum adin1110_phy_reset_type);

/* Set the loopback mode of a port's PHY. */
int adin1110_set_loopback_mode(struct adin1110_desc *, uint32_t,
			       enum adin1110_phy_loopback_mode);

/* Set the test mode of a port's PHY. */
int adin1110_set_test_mode(struct adin1110_desc *, uint32_t,
			   enum adin1110_phy_test_mode);

/* Enable or disable a PHY LED. */
int adin1110_led_en(struct adin1110_desc *, uint32_t,
		    enum adin1110_phy_led_port, bool);

/* Set the on and off blink times of a PHY LED. */
int adin1110_led_blink_time(struct adin1110_desc *, uint32_t,
			    enum adin1110_phy_led_port, uint32_t, uint32_t);

/* Read the capabilities of a port's PHY. */
int adin1110_get_capabilities(struct adin1110_desc *, uint32_t, uint16_t *);

/* Read the MSE link quality of a port's PHY. */
int adin1110_get_mse_link_quality(struct adin1110_desc *, uint32_t,
				  struct adin1110_phy_mse_link_quality *);

/* Enable or disable the frame generator of a port's PHY. */
int adin1110_frame_gen_en(struct adin1110_desc *, uint32_t, bool);

/* Set the frame generator mode of a port's PHY. */
int adin1110_frame_gen_set_mode(struct adin1110_desc *, uint32_t,
				enum adin1110_phy_frame_gen_mode);

/* Set the number of frames the frame generator sends. */
int adin1110_frame_gen_set_frame_cnt(struct adin1110_desc *, uint32_t, uint32_t);

/* Set the payload pattern of the frames the frame generator sends. */
int adin1110_frame_gen_set_frame_payload(struct adin1110_desc *, uint32_t,
					 enum adin1110_phy_frame_gen_payload);

/* Set the length of the frames the frame generator sends. */
int adin1110_frame_gen_set_frame_len(struct adin1110_desc *, uint32_t, uint16_t);

/* Set the inter-frame gap of the frame generator. */
int adin1110_frame_gen_set_ifg_len(struct adin1110_desc *, uint32_t, uint16_t);

/* Restart the frame generator of a port's PHY. */
int adin1110_frame_gen_restart(struct adin1110_desc *, uint32_t);

/* Read whether the frame generator of a port's PHY has finished. */
int adin1110_frame_gen_done(struct adin1110_desc *, uint32_t, bool *);

/* Enable or disable the frame checker of a port's PHY. */
int adin1110_frame_chk_en(struct adin1110_desc *, uint32_t, bool);

/* Select the source the frame checker counts frames from. */
int adin1110_frame_chk_source_select(struct adin1110_desc *, uint32_t,
				     enum adin1110_phy_frame_chk_source);

/* Read the frame count of the frame checker. */
int adin1110_frame_chk_read_frame_cnt(struct adin1110_desc *, uint32_t, uint32_t *);

/* Read the RX error count of the frame checker. */
int adin1110_frame_chk_read_rx_err_cnt(struct adin1110_desc *, uint32_t, uint16_t *);

/* Read all error counters of the frame checker. */
int adin1110_frame_chk_read_error_cnt(struct adin1110_desc *, uint32_t,
				      struct adin1110_phy_frame_chk_error_counters *);

/*
 * Set a MAC filter. The frames with destination MAC addresses matching this will be
 * forwarded to the host.
 */
int adin1110_set_mac_addr(struct adin1110_desc *desc,
			  uint8_t mac_address[ADIN1110_ETH_ALEN]);

/* Enable/disable the forwarding (to host) of broadcast frames */
int adin1110_broadcast_filter(struct adin1110_desc *, bool);

/* Reset the MAC device */
int adin1110_mac_reset(struct adin1110_desc *);

/* Reset the PHY device */
int adin1110_phy_reset(struct adin1110_desc *);

/* Initialize the device */
int adin1110_init(struct adin1110_desc **, struct adin1110_init_param *);

/* Free a device descriptor */
int adin1110_remove(struct adin1110_desc *);

/* Functions for ADIN2111 only. */

/* Send a TX frame to either port 1 or port 2, the auto-selected port, or both ports */
int adin2111_submit_tx_frame(struct adin1110_desc *, enum adin2111_tx_port,
			     struct adin1110_eth_buff *,
			     enum adin1110_mac_egress_capture);

/* Get the port a destination MAC address was last received on (ADIN2111). */
int adin2111_fwd_lookup(struct adin1110_desc *, const uint8_t *, uint32_t *);

/* Age the forwarding table (ADIN2111). */
int adin2111_fwd_age_tick(struct adin1110_desc *);

/* Empty the forwarding table (ADIN2111). */
int adin2111_fwd_clear(struct adin1110_desc *);

/* Enable or disable forwarding of unknown-destination frames from a port to the other port (ADIN2111). */
int adin2111_set_port_forward_mode(struct adin1110_desc *, enum adin2111_port,
				 bool);
/* Read whether unknown-destination frames are forwarded from a port to the other port (ADIN2111). */
int adin2111_get_port_forward_mode(struct adin1110_desc *, enum adin2111_port,
				 bool *);

#endif
