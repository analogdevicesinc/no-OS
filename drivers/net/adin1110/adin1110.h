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
#define ADIN1110_std_spi_POLL_BURSTS		4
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
	/* A submitted TX buffer was written to the TX FIFO (or failed) */
	ADIN1110_EVT_TX_DONE,
	/* A frame was received into the driver RX ring (or failed) */
	ADIN1110_EVT_RX_DONE,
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
 * @brief Interrupt status snapshot passed to the status event callbacks.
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
};

struct adin1110_frame_buffer;

/**
 * @brief Ring of fixed size entries, copied in and out. Only the producer
 *        writes head and only the consumer writes tail, so one side may run
 *        in an interrupt.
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
 * Application callback for frame events. In Generic SPI with DMA it runs in the
 * SPI DMA interrupt, otherwise from adin1110_poll(): keep it short, and do not
 * submit buffers from it if the main loop submits too.
 */
typedef void (*adin1110_frame_cb_t)(void *arg, enum adin1110_event event,
				    struct adin1110_frame_buffer *frame);

/*
 * Application callback set by adin1110_register_callback(). data is the
 * struct adin1110_frame_buffer for TX/RX done, the struct adin1110_status
 * for the other events. Same context rules as adin1110_frame_cb_t.
 */
typedef void (*adin1110_event_cb_t)(void *arg, enum adin1110_event event,
				    void *data);

/**
 * @brief Generic SPI frame buffer, owned by the application and lent to the
 *        driver from submit until its callback.
 */
struct adin1110_frame_buffer {
	/* The FIFO access header is built here, so data[] is DMA'd in place */
	uint8_t hdr[ADIN1110_FRAME_HDR_ROOM];
	uint8_t data[ADIN1110_FRAME_BUFF_SIZE];
	/* TX: bytes to send. RX: bytes received, without FCS */
	uint32_t len;
	/* TX: egress port. RX: ingress port */
	uint32_t port;
	/* TX: the TX_FSIZE value, set by the driver when the frame is queued */
	uint32_t fsize;
	/* TX: TTSCx register pair to capture the egress time stamp into */
	enum adin1110_mac_egress_capture egress_capt;
	/* TX, ADIN2111: written to port 1, then port 2, with a single TX done */
	bool tx_flood_mode;
	/* RX: Priority bit, the frame was read from the high priority RX FIFO; valid unless status is -EIO */
	bool prio;
	/*
	 * RX, Generic SPI: time stamp the MAC added (TIME_STAMP_PRESENT). 32-bit
	 * formats fill timestamp only, 64-bit 1588 puts the seconds in
	 * timestamp_ext. timestamp_valid is false without one or on a parity error.
	 */
	bool timestamp_valid;
	uint32_t timestamp;
	uint32_t timestamp_ext;
	/*
	 * 0, or a negative error code once the callback runs. RX -EBADMSG: the
	 * sw_fcs check failed, the frame is delivered anyway.
	 */
	int status;
	/* Per buffer callback, NULL to use adin1110_register_callback()'s */
	adin1110_frame_cb_t cb;
	void *cb_arg;
};


/**
 * @brief ADIN1110 Standard SPI device descriptor
 */
struct adin1110_std_spi {
	/* Submitted buffers waiting for a FIFO burst */
	struct adin1110_frame_buffer *tx_q_buf[ADIN1110_TX_QUEUE_LEN];
	struct adin1110_frame_buffer *rx_q_buf[ADIN1110_RX_QUEUE_LEN];
	struct adin1110_queue tx_q;
	struct adin1110_queue rx_q;
	/* Taken from tx_q/rx_q for the burst in flight; TX waits here for room */
	struct adin1110_frame_buffer *tx_cur;
	struct adin1110_frame_buffer *rx_cur;
	/* Free driver TX ring slots, for adin1110_write_fifo() */
	struct adin1110_frame_buffer *tx_free_buf[ADIN1110_TX_QUEUE_LEN];
	struct adin1110_queue tx_free;
	/* TX bursts that failed; their frames were dropped, not retried */
	volatile uint32_t tx_errors;
	/* Filled driver RX ring slots per port, for adin1110_read_fifo() */
	struct adin1110_frame_buffer *rx_done_buf[ADIN2111_PORTS][ADIN1110_RX_QUEUE_LEN];
	struct adin1110_queue rx_done[ADIN2111_PORTS];
	/* RX bursts that failed; their frames were dropped */
	volatile uint32_t rx_errors;
	/* RX frames whose sw_fcs check failed; they were delivered */
	volatile uint32_t rx_fcs_errors;
	/* rx_hi_prio: free high priority ring slots, and the filled ones per port */
	struct adin1110_frame_buffer *rx_hp_q_buf[ADIN1110_RX_HP_QUEUE_LEN];
	struct adin1110_queue rx_hp_q;
	struct adin1110_frame_buffer *rx_done_hp_buf[ADIN2111_PORTS][ADIN1110_RX_HP_QUEUE_LEN];
	struct adin1110_queue rx_done_hp[ADIN2111_PORTS];
	/* rx_hi_prio: frames dropped, no free ring slot of their priority */
	volatile uint32_t rx_prio_dropped;
	/* The RX burst in flight lands in a high priority slot */
	bool rx_cur_hp;
	/* Frames too big for a frame buffer, drained from the RX FIFO and dropped */
	volatile uint32_t rx_oversize;
	/* Bytes of the oversized frame still in the RX FIFO, and the chunk in flight */
	uint32_t drain_left;
	uint32_t drain_chunk;
	uint8_t drain_port;
	/* Application callbacks, indexed by enum adin1110_event */
	adin1110_event_cb_t cb[ADIN1110_EVT_MAX];
	void *cb_arg[ADIN1110_EVT_MAX];
	/* IMASK0/IMASK1 as written: a set bit masks its nINT source */
	uint32_t imask0;
	uint32_t imask1;
	/* Last serviced interrupt status, passed to the status events */
	struct adin1110_status status;
	/* Free TX FIFO bytes, refreshed from TX_SPACE only when short */
	uint32_t tx_space;
	/* Bitmask of ports whose RX FIFO may hold frames */
	uint8_t rx_rdy;
	/* Bitmask of ports whose RX_RDY was cleared since their last frame */
	uint8_t rx_cleared;
	bool last_rx;
	/* Frame bursts run over non-blocking DMA (SPI callback registered) */
	bool dma;
	/* Set once nINT is seen; until then the RX FIFOs are polled */
	bool irq_driven;
	volatile bool irq_pending;
	/* nINT was seen but STATUS0/1 not yet read and cleared */
	bool status_owed;
	bool link_valid;
	bool link_up;
	uint64_t link_check_us;
	uint32_t link_polls;

	enum adin1110_std_spi_xfer xfer;
	struct capi_spi_transfer spi_xfer;
	volatile bool xfer_done;
	volatile bool xfer_error;
	uint32_t rx_frame_size;
	uint8_t rx_port;
	/* RX frames carry a time stamp (FTSE set by adin1110_ts_enable()) */
	bool ts_expect;
	/* Its width, 4 or 8 bytes, kept after ts_enable(NONE) for frames still queued */
	uint8_t ts_width;
	/* Time stamp bytes the RX burst in flight made room for */
	uint8_t rx_ts_len;
};

/**
 * @brief ADIN1110 device descriptor.
 */
struct adin1110_desc {
	enum adin1110_chip_id chip_type;
	struct capi_spi_device *comm_desc;
	/* no-OS SPI, used in the generic SPI mode when comm_desc is not set */
	struct no_os_spi_desc *no_os_comm_desc;
	uint8_t mac_address[ADIN1110_ETH_ALEN];
	uint8_t *data;
	struct no_os_gpio_desc *reset_gpio;
	struct no_os_gpio_desc *int_gpio;
	bool oa_tc6_spi;
	/* Use the non-blocking DMA datapath of the OPEN Alliance protocol */
	bool oa_tc6_async;
	bool append_crc;

	struct oa_tc6_desc *oa_desc;
	struct oa_tc6_frame_buffer *oa_tx_pool;
	struct oa_tc6_frame_buffer *oa_rx_pool;
};

/**
 * @brief Initialization parameter for the device descriptor.
 */
struct adin1110_init_param {
	enum adin1110_chip_id chip_type;
	/* CAPI SPI device, used by both SPI protocols */
	struct capi_spi_device *comm_desc;
	/* no-OS SPI, used in the generic SPI mode when comm_desc is not set */
	struct no_os_spi_init_param comm_param;
	struct no_os_gpio_init_param reset_param;
	struct no_os_gpio_init_param int_param;
	uint8_t mac_address[ADIN1110_ETH_ALEN];
	bool append_crc;
	bool oa_tc6_spi;
	/* Use the non-blocking DMA datapath of the OPEN Alliance protocol */
	bool oa_tc6_async;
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
	uint32_t len;
	uint8_t mac_dest[ADIN1110_ETH_ALEN];
	uint8_t mac_source[ADIN1110_ETH_ALEN];
	uint8_t ethertype[2];
	uint8_t *payload;
};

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

/* Read a frame from the RX FIFO */
int adin1110_read_fifo(struct adin1110_desc *, uint32_t,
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

#endif
