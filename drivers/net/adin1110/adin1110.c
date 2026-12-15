/***************************************************************************//**
 *   @file   adin1110.c
 *   @brief  Source file of the ADIN1110 driver.
 *   @author Ciprian Regus (ciprian.regus@analog.com)
********************************************************************************
 * Copyright 2023(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "adin1110.h"
#include "capi_alloc.h"
#include "no_os_crc8.h"
#include "no_os_delay.h"
#include "no_os_util.h"
#include "capi_spi.h"
#include "capi_time.h"

#define ADIN1110_CRC_POLYNOMIAL	0x7
/* A full ADIN1110_BUFF_LEN burst takes ~0.5 ms at 25 MHz */
#define ADIN1110_STD_SPI_BUS_TIMEOUT_US	10000
#define ADIN1110_LINK_POLL_INTERVAL_US 500000u
#define ADIN1110_LINK_POLL_INTERVAL_PASSES 256u
#define ADIN1110_MI_STATUS_REG 0x1
#define ADIN1110_MI_STATUS_LINK_MASK NO_OS_BIT(2)
#define ADIN1110_MAX_ONGOING_TRANSFER	200000u

/**
 * @brief Driver-internal: storage and state of one queued Generic SPI frame.
 */
struct adin1110_frame {
	/* SPI and FIFO headers are built here, so data[] is sent and received in place */
	uint8_t hdr[ADIN1110_FRAME_HDR_ROOM];
	/* Frame bytes, then the FCS and the 4 byte alignment padding */
	uint8_t data[ADIN1110_FRAME_BUFF_SIZE];
	/* Frame reported to the application; payload points to &data[ADIN1110_ETH_HDR_LEN] */
	struct adin1110_eth_buff eth_buf;
	/* TX: TTSCx register pair to capture the egress time stamp into */
	enum adin1110_mac_egress_capture egress_capt;
	/* TX: ports still to be written, 2 for a frame sent to both ports */
	uint8_t tx_ports_left;
	/* The SPI transfer of this frame failed: reported with the error event, not delivered */
	bool has_xfer_error;
};

struct adin1110_std_spi_device {
	struct adin1110_desc desc;
	struct adin1110_frame *tx_pending_entries[ADIN1110_TX_QUEUE_LEN];
	struct adin1110_frame *tx_available_entries[ADIN1110_TX_QUEUE_LEN];
	struct adin1110_frame *rx_empty_entries[ADIN1110_RX_QUEUE_LEN];
	struct adin1110_frame *rx_hp_empty_entries[ADIN1110_RX_HP_QUEUE_LEN];
	struct adin1110_frame *rx_received_entries[ADIN2111_PORTS][ADIN1110_RX_QUEUE_LEN];
	struct adin1110_frame *rx_hp_received_entries[ADIN2111_PORTS][ADIN1110_RX_HP_QUEUE_LEN];
};

_Static_assert(offsetof(struct adin1110_frame, data) ==
	       ADIN1110_FRAME_HDR_ROOM,
	       "frame data must directly follow its header room");
_Static_assert(ADIN1110_FRAME_HDR_ROOM >= ADIN1110_RD_HEADER_LEN +
	       ADIN1110_CRC_LEN + ADIN1110_FRAME_HEADER_LEN +
	       ADIN1110_RX_TS_MAX_LEN,
	       "no room for the FIFO header in front of the frame data");

static int adin1110_std_spi_poll(struct adin1110_desc *desc);
static int adin1110_mac_prepare(struct adin1110_desc *desc);

NO_OS_DECLARE_CRC8_TABLE(_crc_table);

struct _adin1110_priv {
	uint32_t phy_id;
	uint32_t num_ports;
};

static struct _adin1110_priv driver_data[2] = {
	[ADIN1110] = {
		.phy_id = ADIN1110_PHY_ID,
		.num_ports = 1,
	},
	[ADIN2111] = {
		.phy_id = ADIN2111_PHY_ID,
		.num_ports = 2,
	},
};

/* CRC-32 lookup table */
static const uint32_t adin1110_fcs_table[256] = {
	0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F,
	0xE963A535, 0x9E6495A3, 0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
	0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91, 0x1DB71064, 0x6AB020F2,
	0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
	0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9,
	0xFA0F3D63, 0x8D080DF5, 0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
	0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B, 0x35B5A8FA, 0x42B2986C,
	0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
	0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423,
	0xCFBA9599, 0xB8BDA50F, 0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
	0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D, 0x76DC4190, 0x01DB7106,
	0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
	0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D,
	0x91646C97, 0xE6635C01, 0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
	0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457, 0x65B0D9C6, 0x12B7E950,
	0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
	0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7,
	0xA4D1C46D, 0xD3D6F4FB, 0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
	0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9, 0x5005713C, 0x270241AA,
	0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
	0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81,
	0xB7BD5C3B, 0xC0BA6CAD, 0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
	0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683, 0xE3630B12, 0x94643B84,
	0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
	0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB,
	0x196C3671, 0x6E6B06E7, 0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
	0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5, 0xD6D6A3E8, 0xA1D1937E,
	0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
	0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55,
	0x316E8EEF, 0x4669BE79, 0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236,
	0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F, 0xC5BA3BBE, 0xB2BD0B28,
	0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
	0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F,
	0x72076785, 0x05005713, 0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38,
	0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21, 0x86D3D2D4, 0xF1D4E242,
	0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
	0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69,
	0x616BFFD3, 0x166CCF45, 0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2,
	0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB, 0xAED16A4A, 0xD9D65ADC,
	0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
	0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693,
	0x54DE5729, 0x23D967BF, 0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94,
	0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};

/**
 * @brief Compute the Ethernet FCS of a frame.
 * @param buf - the frame, without FCS
 * @param len - its length
 * @return the FCS, sent least significant byte first
 */
static uint32_t adin1110_calc_fcs(const uint8_t *buf, uint32_t len)
{
	uint32_t crc = 0xFFFFFFFF;

	while (len--)
		crc = adin1110_fcs_table[(crc ^ *buf++) & 0xFF] ^ (crc >> 8);

	return ~crc;
}

/**
 * @brief Check the FCS that follows the len frame bytes.
 * @param buf - the frame, followed by its FCS
 * @param len - the frame length, without FCS
 * @return true if the FCS matches the frame
 */
static bool adin1110_fcs_ok(uint8_t *buf, uint32_t len)
{
	return adin1110_calc_fcs(buf, len) == no_os_get_unaligned_le32(&buf[len]);
}

/**
 * @brief TX_FSIZE of a frame: padded to the minimum length, the host FCS
 *        with sw_fcs, and the frame header.
 * @param desc - the device descriptor
 * @param len - the frame length, without FCS
 * @return the TX_FSIZE value
 */
static uint32_t adin1110_tx_fsize(struct adin1110_desc *desc, uint32_t len)
{
	return no_os_max(len, (uint32_t)ADIN1110_ETH_MIN_LEN) +
	       (desc->sw_fcs ? ADIN1110_FCS_LEN : 0) + ADIN1110_FRAME_HEADER_LEN;
}

/**
 * @brief Check whether a frame is in the high priority part of rx_frames.
 * @param desc - the device descriptor
 * @param frame - the frame
 * @return true if the frame belongs to the high priority queue
 */
static bool adin1110_is_in_rx_hp_queue(struct adin1110_desc *desc,
				  struct adin1110_frame *frame)
{
	return desc->rx_hi_prio && desc->rx_frames &&
	       frame >= &desc->rx_frames[ADIN1110_RX_QUEUE_LEN];
}

/**
 * @brief Check whether a free RX buffer of either priority is available.
 * @param std_spi_desc - the Standard SPI state
 * @return true if a free buffer is available
 */
static bool adin1110_std_spi_rx_avail(struct adin1110_std_spi *std_spi_desc)
{
	return !adin1110_queue_empty(&std_spi_desc->rx_empty_q) ||
	       !adin1110_queue_empty(&std_spi_desc->rx_hp_empty_q);
}

/**
 * @brief ADIN2111: remember the port a source MAC was received on, for
 *        ADIN2111_TX_PORT_AUTO. A full table replaces its entries in turn.
 * @param desc - the device descriptor
 * @param src - the source MAC address of a received frame
 * @param port - the port it was received on
 */
static void dynamic_table_learn(struct adin1110_desc *desc, const uint8_t *src,
			       uint32_t port)
{
	int32_t first_empty = -1;
	uint32_t idx_table;

	/* Only ADIN2111 forwards, and group (multicast) sources are not learned */
	if (desc->chip_type != ADIN2111 || (src[0] & 1))
		return;

	for (idx_table = 0; idx_table < ADIN2111_FWD_TABLE_SIZE; idx_table++) {
		if (desc->fwd[idx_table].age) {
			if (!memcmp(desc->fwd[idx_table].mac_address, src,
				    ADIN1110_ETH_ALEN)) {
				desc->fwd[idx_table].from_port = port;
				desc->fwd[idx_table].refresh = 1;
				return;
			}
		} else if (first_empty < 0) {
			first_empty = idx_table;
		}
	}

	if (first_empty < 0) {
		first_empty = desc->fwd_next;
		desc->fwd_next = (desc->fwd_next + 1) % ADIN2111_FWD_TABLE_SIZE;
	}

	desc->fwd[first_empty].from_port = port;
	memcpy(desc->fwd[first_empty].mac_address, src, ADIN1110_ETH_ALEN);
	desc->fwd[first_empty].age = ADIN2111_FWD_MAX_AGE;
	desc->fwd[first_empty].refresh = 0;
}

/**
 * @brief ADIN2111: find the port a destination MAC was last received on.
 * @param desc - the device descriptor
 * @param dest - the destination MAC address
 * @param port - the port
 * @return 0 in case of success, -ENOENT if the address is not in the table
 */
int adin2111_fwd_lookup(struct adin1110_desc *desc, const uint8_t *dest,
			uint32_t *port)
{
	uint32_t idx_table;

	if (!desc || !dest || !port)
		return -EINVAL;

	/* Check every entry for this MAC */
	for (idx_table = 0; idx_table < ADIN2111_FWD_TABLE_SIZE; idx_table++) {
		/* Entry in use with this MAC: report its port */
		if (desc->fwd[idx_table].age &&
		    !memcmp(desc->fwd[idx_table].mac_address, dest, ADIN1110_ETH_ALEN)) {
			*port = desc->fwd[idx_table].from_port;
			return 0;
		}
	}

	/* Not in the table, or its age is 0 */
	return -ENOENT;
}

/**
 * @brief ADIN2111: age tick for the forwarding table. Call periodically.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin2111_fwd_age_tick(struct adin1110_desc *desc)
{
	uint32_t idx_table;

	if (!desc)
		return -EINVAL;

	/* Refreshed entries get a full age again, others count down */
	for (idx_table = 0; idx_table < ADIN2111_FWD_TABLE_SIZE; idx_table++) {
		if (desc->fwd[idx_table].refresh) {
			desc->fwd[idx_table].age = ADIN2111_FWD_MAX_AGE;
			desc->fwd[idx_table].refresh = 0;
		} else if (desc->fwd[idx_table].age > 0) {
			desc->fwd[idx_table].age--;
		}
	}

	return 0;
}

/**
 * @brief ADIN2111: empty the forwarding table.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin2111_fwd_clear(struct adin1110_desc *desc)
{
	if (!desc)
		return -EINVAL;

	/* Zero every entry: age 0 marks it free */
	memset(desc->fwd, 0, sizeof(desc->fwd));
	/* The next full-table overwrite starts at entry 0 */
	desc->fwd_next = 0;

	return 0;
}

/**
 * @brief Start of a FIFO transaction whose frame data is frame->data[0].
 * @param frame - the frame
 * @param hdr_len - length of the FIFO header in front of the data
 * @return pointer to the start of the transaction in the header room
 */
static uint8_t *adin1110_frame_xfer_start(struct adin1110_frame *frame,
					  uint32_t hdr_len)
{
	/* hdr sits right before data, so the hdr_len bytes end at data[0] */
	return &frame->hdr[ADIN1110_FRAME_HDR_ROOM - hdr_len];
}


/**
 * @brief Wait for an in-flight Standard SPI FIFO burst to release the bus.
 *        A burst whose completion never arrives is aborted and left marked
 *        done with an error, for adin1110_std_spi_complete() to finish.
 * @param desc - the device descriptor
 * @return 0 once the bus is free, -ETIMEDOUT if the burst was aborted
 */
static int adin1110_access_begin(struct adin1110_desc *desc)
{
	if (!desc)
		return -EINVAL;

	if (desc->ongoing_transfer == ADIN1110_MAX_ONGOING_TRANSFER)
		return -EBUSY;

	/* Mark one more register access in progress */
	desc->ongoing_transfer++;
	return 0;
}

/**
 * @brief End a register access started by adin1110_access_begin().
 * @param desc - the device descriptor
 */
static void adin1110_access_end(struct adin1110_desc *desc)
{
	/* One access done; if none are left, deferred poll work can run */
	desc->ongoing_transfer--;
	if (!desc->ongoing_transfer && desc->service_pending &&
	    desc->service_scheduler.request)
		desc->service_scheduler.request(desc->service_scheduler.context, 0);
}

/**
 * @brief Wait until the Standard SPI bus is free, aborting a stuck burst on timeout.
 * @param desc - the device descriptor
 * @return 0 once the bus is free, -ETIMEDOUT if the burst was aborted
 */
static int adin1110_std_spi_bus_wait(struct adin1110_desc *desc)
{
	uint32_t waited_us = 0;

	while (desc->std_spi.xfer != ADIN1110_STD_SPI_XFER_NONE &&
	       !desc->std_spi.xfer_done) {
		if (waited_us >= ADIN1110_STD_SPI_BUS_TIMEOUT_US) {
			capi_spi_abort_async(desc->comm_desc);
			return -ETIMEDOUT;
		}

		capi_wait_ms(1);
		waited_us++;
	}
	return 0;
}

/**
 * @brief Full duplex Standard SPI transfer of a buffer, in place.
 * @param desc - the device descriptor
 * @param buf - the buffer to transfer
 * @param len - number of bytes
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_spi_xfer(struct adin1110_desc *desc, uint8_t *buf,
			     uint32_t len)
{
	struct capi_spi_transfer xfer = {
		.tx_buf = buf,
		.rx_buf = buf,
		.tx_size = len,
		.rx_size = len,
	};
	int ret;

	ret = adin1110_std_spi_bus_wait(desc);
	if (ret)
		return ret;

	return capi_spi_transceive(desc->comm_desc, &xfer);
}

/**
 * @brief Write a register's value
 * @param desc - the device descriptor
 * @param addr - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_standard_spi_reg_write(struct adin1110_desc *desc,
		uint16_t addr, uint32_t data)
{
	uint32_t header_len = ADIN1110_WR_HDR_SIZE;
	uint32_t len = ADIN1110_WR_FRAME_SIZE;
	uint8_t *buf = desc->ctrl_buf;

	addr &= ADIN1110_ADDR_MASK;
	addr |= ADIN1110_CD_MASK | ADIN1110_RW_MASK;
	no_os_put_unaligned_be16(addr, buf);

	if (desc->append_crc) {
		buf[2] = no_os_crc8(_crc_table, buf, 2, 0);
		header_len++;
		len++;
	}

	no_os_put_unaligned_be32(data, &buf[header_len]);
	if (desc->append_crc) {
		buf[header_len + ADIN1110_REG_LEN] =
			no_os_crc8(_crc_table, &buf[header_len], ADIN1110_REG_LEN, 0);
		len++;
	}

	return adin1110_spi_xfer(desc, buf, len);
}

/**
 * @brief Set up an empty queue over a caller provided entry array.
 * @param q - the queue
 * @param entries - array of len entries
 * @param entry_size - size of one entry in bytes
 * @param len - number of entries, a power of two
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_queue_init(struct adin1110_queue *q, void *entries,
			uint32_t entry_size, uint32_t len)
{
	if (!q || !entries || !entry_size || !len || (len & (len - 1)))
		return -EINVAL;

	q->entries = entries;
	q->entry_size = entry_size;
	q->len = len;
	q->head = 0;
	q->tail = 0;

	return 0;
}

/**
 * @brief Get the number of entries in a queue.
 * @param q - the queue
 * @return the number of entries
 */
uint32_t adin1110_queue_count(const struct adin1110_queue *q)
{
	uint32_t tail = q->tail;

	return q->head - tail;
}

/**
 * @brief Get the number of free entries in a queue.
 * @param q - the queue
 * @return the number of free entries
 */
uint32_t adin1110_queue_available(const struct adin1110_queue *q)
{
	return q->len - adin1110_queue_count(q);
}

/**
 * @brief Check whether a queue has no free entries.
 * @param q - the queue
 * @return true if the queue is full
 */
bool adin1110_queue_full(const struct adin1110_queue *q)
{
	return adin1110_queue_count(q) >= q->len;
}

/**
 * @brief Check whether a queue has no entries.
 * @param q - the queue
 * @return true if the queue is empty
 */
bool adin1110_queue_empty(const struct adin1110_queue *q)
{
	uint32_t tail = q->tail;

	return q->head == tail;
}

/**
 * @brief Append an entry to a queue.
 * @param q - the queue
 * @param entry - the entry to copy into the queue
 * @return the index of the entry in the array, -ENOBUFS if the queue is full
 */
int adin1110_queue_add(struct adin1110_queue *q, const void *entry)
{
	uint32_t head = q->head;
	uint32_t idx = head & (q->len - 1);

	if (head - q->tail >= q->len)
		return -ENOBUFS;

	memcpy((uint8_t *)q->entries + idx * q->entry_size, entry, q->entry_size);
	/* The entry is in place before the consumer can see it */
	q->head = head + 1;

	return idx;
}

/**
 * @brief Remove the oldest entry from a queue.
 * @param q - the queue
 * @param entry - where to copy the entry, NULL to discard it
 * @return the index of the entry in the array, -EAGAIN if the queue is empty
 */
int adin1110_queue_remove(struct adin1110_queue *q, void *entry)
{
	uint32_t tail = q->tail;
	uint32_t idx = tail & (q->len - 1);

	if (q->head == tail)
		return -ENODATA;

	if (entry)
		memcpy(entry, (uint8_t *)q->entries + idx * q->entry_size,
		       q->entry_size);
	q->tail = tail + 1;

	return idx;
}

/**
 * @brief Write a register's value
 * @param desc - the device descriptor
 * @param addr - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_reg_write(struct adin1110_desc *desc, uint16_t addr, uint32_t data)
{
	int ret = adin1110_access_begin(desc);

	if (ret)
		return ret;
#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		uint8_t mms = 0;

		if (addr >= 0x30)
			mms = 1;

		ret = oa_tc6_reg_write(desc->oa_desc, OA_MMS_REG(mms, addr), data);
		adin1110_access_end(desc);
		return ret;
	}
#endif
	ret = adin1110_standard_spi_reg_write(desc, addr, data);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read a register's value
 * @param desc - the device descriptor
 * @param addr - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_standard_spi_reg_read(struct adin1110_desc *desc,
		uint16_t addr, uint32_t *data)
{
	uint8_t crc;
	uint8_t recv_crc;
	uint32_t header_len = ADIN1110_RD_HEADER_LEN;
	uint32_t len = ADIN1110_REG_LEN;
	uint8_t *buf = desc->ctrl_buf;
	int ret;

	no_os_put_unaligned_be16(addr, &buf[0]);
	buf[0] |= ADIN1110_SPI_CD;
	buf[2] = 0x0;

	if (desc->append_crc) {
		len += ADIN1110_CRC_LEN;
		buf[2] = no_os_crc8(_crc_table, buf, 2, 0);
		buf[3] = 0x0;
		header_len++;
	}

	len += header_len;
	ret = adin1110_spi_xfer(desc, buf, len);
	if (ret)
		return ret;

	if (desc->append_crc) {
		crc = no_os_crc8(_crc_table, &buf[header_len], 4, 0);
		recv_crc = buf[header_len + ADIN1110_REG_LEN];

		if (crc != recv_crc)
			return -EINVAL;
	}

	*data = no_os_get_unaligned_be32(&buf[header_len]);

	return 0;
}

/**
 * @brief Read a register's value
 * @param desc - the device descriptor
 * @param addr - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_reg_read(struct adin1110_desc *desc, uint16_t addr, uint32_t *data)
{
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		uint8_t mms = 0;

		if (addr >= 0x30)
			mms = 1;

		ret = oa_tc6_reg_read(desc->oa_desc, OA_MMS_REG(mms, addr), data);
		adin1110_access_end(desc);
		return ret;
	}
#endif
	ret = adin1110_standard_spi_reg_read(desc, addr, data);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read consecutive registers in one SPI transaction, the device
 *        auto-incrementing the address.
 * @param desc - the device descriptor
 * @param addr - address of the first register
 * @param data - the values, count entries
 * @param count - number of registers, 1 to ADIN1110_MAX_BURST_REGS
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_reg_read_burst(struct adin1110_desc *desc, uint16_t addr,
		uint32_t *data, uint32_t count)
{
	uint32_t header_len = ADIN1110_RD_HEADER_LEN;
	uint32_t word_len = ADIN1110_REG_LEN;
	uint8_t *buf;
	uint8_t *word;
	uint32_t i;
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	if (!data || !count || count > ADIN1110_MAX_BURST_REGS) {
		ret = -EINVAL;
		goto out;
	}

	/* Registers 0x30 and up are in MMS 1 in OA mode */
	if (addr < 0x30 && addr + count > 0x30) {
		ret = -EINVAL;
		goto out;
	}

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		ret = oa_tc6_reg_read_multiple(desc->oa_desc,
					       OA_MMS_REG(addr >= 0x30, addr),
					       data, count);
		goto out;
	}
#endif

	buf = desc->ctrl_buf;
	no_os_put_unaligned_be16(addr & ADIN1110_ADDR_MASK, &buf[0]);
	buf[0] |= ADIN1110_SPI_CD;
	buf[2] = 0x0;

	if (desc->append_crc) {
		buf[2] = no_os_crc8(_crc_table, buf, 2, 0);
		buf[3] = 0x0;
		header_len++;
		/* Each register is followed by its own CRC byte */
		word_len += ADIN1110_CRC_LEN;
	}

	ret = adin1110_spi_xfer(desc, buf, header_len + count * word_len);
	if (ret)
		goto out;

	for (i = 0; i < count; i++) {
		word = &buf[header_len + i * word_len];

		if (desc->append_crc &&
		    no_os_crc8(_crc_table, word, ADIN1110_REG_LEN, 0) !=
		    word[ADIN1110_REG_LEN]) {
			ret = -EINVAL;
			goto out;
		}

		data[i] = no_os_get_unaligned_be32(word);
	}

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Update a register's value based on a mask
 * @param desc - the device descriptor
 * @param addr - register's address
 * @param mask - the bits that may be modified
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_reg_update(struct adin1110_desc *desc, uint16_t addr,
			uint32_t mask, uint32_t data)
{
	uint32_t val;
	int ret = adin1110_access_begin(desc);

	if (ret)
		return ret;

	ret = adin1110_reg_read(desc, addr, &val);
	if (!ret) {
		val &= ~mask;
		val |= mask & data;
		ret = adin1110_reg_write(desc, addr, val);
	}

	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read a PHY register using clause 22
 * @param desc - the device descriptor
 * @param phy_id - the phy device's id
 * @param reg - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_mdio_read(struct adin1110_desc *desc, uint32_t phy_id,
		       uint32_t reg, uint16_t *data)
{
	uint32_t mdio_done = 0;
	uint32_t mdio_val;
	uint32_t val = 0;
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	/* Use clause 22 for the MDIO register addressing */
	val = no_os_field_prep(ADIN1110_MDIO_ST, 0x1) |
	      no_os_field_prep(ADIN1110_MDIO_OP, ADIN1110_MDIO_OP_RD) |
	      no_os_field_prep(ADIN1110_MDIO_PRTAD, phy_id) |
	      no_os_field_prep(ADIN1110_MDIO_DEVAD, reg);

	ret = adin1110_reg_write(desc, ADIN1110_MDIOACC(0), val);
	if (ret)
		goto out;

	/* The PHY will set the MDIO_TRDONE bit to 1 once a transaction completes */
	while (!mdio_done) {
		ret = adin1110_reg_read(desc, ADIN1110_MDIOACC(0), &mdio_val);
		if (ret)
			goto out;

		mdio_done = no_os_field_get(ADIN1110_MDIO_TRDONE, mdio_val);
	}

	*data = no_os_field_get(ADIN1110_MDIO_DATA, mdio_val);

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Write a PHY register using clause 22
 * @param desc - the device descriptor
 * @param phy_id - the phy device's id
 * @param reg - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_mdio_write(struct adin1110_desc *desc, uint32_t phy_id,
			uint32_t reg, uint16_t data)
{
	uint32_t mdio_done = 0;
	uint32_t mdio_val;
	uint32_t val;
	int ret = adin1110_access_begin(desc);

	if (ret)
		return ret;

	/* Use clause 22 for the MDIO register addressing */
	val = no_os_field_prep(ADIN1110_MDIO_ST, 0x1) |
	      no_os_field_prep(ADIN1110_MDIO_OP, ADIN1110_MDIO_OP_WR) |
	      no_os_field_prep(ADIN1110_MDIO_PRTAD, phy_id) |
	      no_os_field_prep(ADIN1110_MDIO_DEVAD, reg) |
	      no_os_field_prep(ADIN1110_MDIO_DATA, data);

	ret = adin1110_reg_write(desc, ADIN1110_MDIOACC(0), val);
	if (ret)
		goto out;

	/* The PHY will set the MDIO_TRDONE bit to 1 once a transaction completes */
	while (!mdio_done) {
		ret = adin1110_reg_read(desc, ADIN1110_MDIOACC(0), &mdio_val);
		if (ret)
			goto out;

		mdio_done = no_os_field_get(ADIN1110_MDIO_TRDONE, mdio_val);
	}

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Write a PHY register using clause 45
 * @param desc - the device descriptor
 * @param phy_id - the phy device's MDIO id
 * @param dev_id - the device id of the register
 * @param reg - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_mdio_write_c45(struct adin1110_desc *desc, uint32_t phy_id,
			    uint32_t dev_id, uint32_t reg, uint16_t data)
{
	uint32_t mdio_done = 0;
	uint32_t mdio_val;
	uint32_t val;
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	val = no_os_field_prep(ADIN1110_MDIO_ST, 0x0) |
	      no_os_field_prep(ADIN1110_MDIO_OP, ADIN1110_MDIO_OP_ADDR) |
	      no_os_field_prep(ADIN1110_MDIO_PRTAD, phy_id) |
	      no_os_field_prep(ADIN1110_MDIO_DEVAD, dev_id) |
	      no_os_field_prep(ADIN1110_MDIO_DATA, reg);

	ret = adin1110_reg_write(desc, ADIN1110_MDIOACC(0), val);
	if (ret)
		goto out;

	val = no_os_field_prep(ADIN1110_MDIO_ST, 0x0) |
	      no_os_field_prep(ADIN1110_MDIO_OP, ADIN1110_MDIO_OP_WR) |
	      no_os_field_prep(ADIN1110_MDIO_PRTAD, phy_id) |
	      no_os_field_prep(ADIN1110_MDIO_DEVAD, dev_id) |
	      no_os_field_prep(ADIN1110_MDIO_DATA, data);

	ret = adin1110_reg_write(desc, ADIN1110_MDIOACC(1), val);
	if (ret)
		goto out;

	/* The PHY will set the MDIO_TRDONE bit to 1 once a transaction completes */
	while (!mdio_done) {
		ret = adin1110_reg_read(desc, ADIN1110_MDIOACC(0), &mdio_val);
		if (ret)
			goto out;

		mdio_done = no_os_field_get(ADIN1110_MDIO_TRDONE, mdio_val);
	}

	mdio_done = 0;
	while (!mdio_done) {
		ret = adin1110_reg_read(desc, ADIN1110_MDIOACC(1), &mdio_val);
		if (ret)
			goto out;

		mdio_done = no_os_field_get(ADIN1110_MDIO_TRDONE, mdio_val);
	}

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read a PHY register using clause 45
 * @param desc - the device descriptor
 * @param phy_id - the phy device's MDIO id
 * @param dev_id - the device id of the register
 * @param reg - register's address
 * @param data - register's value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_mdio_read_c45(struct adin1110_desc *desc, uint32_t phy_id,
			   uint32_t dev_id, uint16_t reg, uint16_t *data)
{
	uint32_t mdio_done = 0;
	uint32_t mdio_val;
	uint32_t val;
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	val = no_os_field_prep(ADIN1110_MDIO_ST, 0x0) |
	      no_os_field_prep(ADIN1110_MDIO_OP, ADIN1110_MDIO_OP_ADDR) |
	      no_os_field_prep(ADIN1110_MDIO_PRTAD, phy_id) |
	      no_os_field_prep(ADIN1110_MDIO_DEVAD, dev_id) |
	      no_os_field_prep(ADIN1110_MDIO_DATA, reg);

	ret = adin1110_reg_write(desc, ADIN1110_MDIOACC(0), val);
	if (ret)
		goto out;

	while (!mdio_done) {
		ret = adin1110_reg_read(desc, ADIN1110_MDIOACC(0), &mdio_val);
		if (ret)
			goto out;

		mdio_done = no_os_field_get(ADIN1110_MDIO_TRDONE, mdio_val);
	}

	val = no_os_field_prep(ADIN1110_MDIO_ST, 0x0) |
	      no_os_field_prep(ADIN1110_MDIO_OP, ADIN1110_MDIO_OP_RD) |
	      no_os_field_prep(ADIN1110_MDIO_DEVAD, dev_id) |
	      no_os_field_prep(ADIN1110_MDIO_PRTAD, phy_id);

	ret = adin1110_reg_write(desc, ADIN1110_MDIOACC(1), val);
	if (ret)
		goto out;

	mdio_done = 0;
	while (!mdio_done) {
		ret = adin1110_reg_read(desc, ADIN1110_MDIOACC(1), &mdio_val);
		if (ret)
			goto out;

		mdio_done = no_os_field_get(ADIN1110_MDIO_TRDONE, mdio_val);
	}

	*data = no_os_field_get(ADIN1110_MDIO_DATA, mdio_val);

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Set a MAC address destination filter, frames who's DA doesn't match
 * 	  are dropped.
 * @param desc - the device descriptor
 * @param mac_address - the MAC filter to be set
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_mac_addr(struct adin1110_desc *desc,
			  uint8_t mac_address[ADIN1110_ETH_ALEN])
{
	uint32_t addr_upr;
	uint32_t addr_lwr;
	uint32_t temp;
	int ret;
	int i;

	if (!mac_address)
		return -EINVAL;
	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	addr_upr = no_os_get_unaligned_be16(&mac_address[0]);

	/* Forward frames from both ports to the host */
	addr_upr |= ADIN1110_MAC_ADDR_APPLY2PORT | ADIN1110_MAC_ADDR_TO_HOST;
	if (desc->chip_type == ADIN2111)
		addr_upr |= ADIN2111_MAC_ADDR_APPLY2PORT2;

	/* Look for a free slot. */
	for (i = 0; i < ADIN1110_ADDR_FILT_LEN; i++) {
		ret = adin1110_reg_read(desc, ADIN1110_MAC_ADDR_FILT_UPR_REG(i), &temp);
		if (ret)
			goto out;

		if (temp != 0)
			continue;

		ret = adin1110_reg_read(desc, ADIN1110_MAC_ADDR_FILT_LWR_REG(i), &temp);
		if (ret)
			goto out;

		if (temp == 0)
			break;
	}

	ret = adin1110_reg_write(desc, ADIN1110_MAC_ADDR_FILT_UPR_REG(i), addr_upr);
	if (ret)
		goto out;

	addr_lwr = no_os_get_unaligned_be32(&mac_address[2]);

	ret = adin1110_reg_write(desc, ADIN1110_MAC_ADDR_FILT_LWR_REG(i), addr_lwr);
out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Drop a MAC address filter.
 * @param desc - the device descriptor
 * @param mac_address - the MAC filter to be cleared
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_clear_mac_addr(struct adin1110_desc *desc,
			    uint8_t mac_address[ADIN1110_ETH_ALEN])
{
	uint32_t addr_upr;
	uint32_t addr_lwr;
	uint32_t temp;
	int ret;
	int i;

	if (!mac_address)
		return -EINVAL;
	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	addr_upr = no_os_get_unaligned_be16(&mac_address[0]);
	addr_lwr = no_os_get_unaligned_be32(&mac_address[2]);

	for (i = 0; i < ADIN1110_ADDR_FILT_LEN; i++) {
		ret = adin1110_reg_read(desc, ADIN1110_MAC_ADDR_FILT_UPR_REG(i), &temp);
		if (ret)
			goto out;

		temp &= ADIN1110_MAC_ADDR_UPR_MASK;
		if (addr_upr != temp)
			continue;

		ret = adin1110_reg_read(desc, ADIN1110_MAC_ADDR_FILT_LWR_REG(i), &temp);
		if (ret)
			goto out;

		if (addr_lwr == temp) {
			ret = adin1110_reg_write(desc, ADIN1110_MAC_ADDR_FILT_UPR_REG(i), 0);
			if (ret)
				goto out;

			ret = adin1110_reg_write(desc, ADIN1110_MAC_ADDR_FILT_LWR_REG(i), 0);
			if (ret)
				goto out;
		}
	}

	ret = 0;
out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Set/clear a broadcast filter. By enabling this, broadcast frames will
 * 	be forwarded to the host.
 * @param desc - the device descriptor
 * @param enabled - the set/clear option
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_broadcast_filter(struct adin1110_desc *desc, bool enabled)
{
	uint8_t broadcast_addr[ADIN1110_ETH_ALEN];

	memset(broadcast_addr, 0xFF, ADIN1110_ETH_ALEN);

	if (enabled)
		return adin1110_set_mac_addr(desc, broadcast_addr);

	return adin1110_clear_mac_addr(desc, broadcast_addr);
}

/**
 * @brief Build a Standard SPI FIFO access header.
 * @param desc - the device descriptor
 * @param buf - where the transaction starts
 * @param reg - the FIFO register
 * @param write - true for a TX FIFO write, false for an RX FIFO read
 * @param frame_hdr - the frame header, ADIN1110_FRAME_HDR_* fields
 * @return offset of the 2 byte frame header in buf
 */
static uint32_t adin1110_std_fifo_hdr(struct adin1110_desc *desc, uint8_t *buf,
				  uint16_t reg, bool write, uint16_t frame_hdr)
{
	uint32_t len = write ? ADIN1110_WR_HEADER_LEN : ADIN1110_RD_HEADER_LEN;

	no_os_put_unaligned_be16(reg, buf);
	buf[0] |= ADIN1110_SPI_CD;
	if (write)
		buf[0] |= ADIN1110_SPI_RW;
	else
		buf[2] = 0x0;

	if (desc->append_crc) {
		buf[2] = no_os_crc8(_crc_table, buf, 2, 0);
		if (!write)
			buf[3] = 0x0;
		len++;
	}

	no_os_put_unaligned_be16(frame_hdr, &buf[len]);

	return len;
}

/**
 * @brief Record a datapath SPI error for adin1110_get_datapath_error(): errors
 *        hit in interrupt context have no caller to be returned to.
 * @param desc - the device descriptor
 * @param err - the error code; 0, invalid argument and "try again later"
 *              codes are not recorded
 */
static void adin1110_record_error(struct adin1110_desc *desc, int err)
{
	if (!err || err == -EINVAL || err == -EAGAIN || err == -ENOBUFS ||
	    err == -EBUSY)
		return;

	desc->datapath_err = err;
	desc->datapath_err_cnt++;
}

/**
 * @brief Keep a poll for later and ask the integration to run the service.
 * @param desc - the device descriptor
 */
static void adin1110_service_defer(struct adin1110_desc *desc)
{
	desc->service_pending = true;
	if (desc->service_scheduler.request)
		desc->service_scheduler.request(desc->service_scheduler.context, 0);
}

/**
 * @brief SPI completion callback: runs in the DMA ISR and chains the next burst.
 * @param event - the SPI async event
 * @param arg - the device descriptor
 * @param event_extra - extra event data, unused
 */
static void adin1110_std_spi_spi_callback(enum capi_async_event event, void *arg,
				       int event_extra)
{
	struct adin1110_desc *desc = arg;

	(void)event_extra;

	if (event != CAPI_SPI_EVENT_XFR_DONE)
		desc->std_spi.xfer_error = true;

	desc->std_spi.xfer_done = true;

	if (desc->ongoing_transfer) {
		adin1110_service_defer(desc);
		return;
	}

	adin1110_record_error(desc, adin1110_std_spi_poll(desc));
}

/**
 * @brief Set up the Standard SPI datapath: frame bursts go over non-blocking
 *        DMA unless the controller has no async API.
 * @param desc - the device descriptor
 */
static void adin1110_std_spi_init(struct adin1110_desc *desc)
{
	if (desc->std_spi_async)
		desc->std_spi.dma = !capi_spi_register_callback(desc->comm_desc->controller,
				    adin1110_std_spi_spi_callback, desc);

	/* Drain whatever the RX FIFOs already hold */
	desc->std_spi.rx_rdy = NO_OS_GENMASK(driver_data[desc->chip_type].num_ports - 1,
					  0);
}

/**
 * @brief Start a FIFO burst over non-blocking DMA.
 * @param desc - the device descriptor
 * @param xfer_type - RX or TX burst
 * @param tx - MOSI buffer
 * @param rx - MISO buffer
 * @param len - number of bytes
 * @return 0 in case of success, negative error code otherwise. On error the
 *         burst is marked done with an error, for adin1110_std_spi_complete().
 */
static int adin1110_std_spi_burst(struct adin1110_desc *desc,
			       enum adin1110_std_spi_xfer xfer_type, uint8_t *tx,
			       uint8_t *rx, uint32_t len)
{
	struct adin1110_std_spi *std_spi = &desc->std_spi;
	int ret;

	std_spi->spi_xfer.tx_buf = tx;
	std_spi->spi_xfer.rx_buf = rx;
	std_spi->spi_xfer.tx_size = len;
	std_spi->spi_xfer.rx_size = len;
	std_spi->xfer_error = false;
	std_spi->xfer_done = false;
	std_spi->xfer = xfer_type;

	if (std_spi->dma) {
		ret = capi_spi_transceive_async(desc->comm_desc, &std_spi->spi_xfer);
		if (!ret)
			return 0;
	} else {
		ret = capi_spi_transceive(desc->comm_desc, &std_spi->spi_xfer);
	}

	if (ret)
		std_spi->xfer_error = true;

	std_spi->xfer_done = true;

	return ret;
}

/**
 * @brief Report a frame event to its application callback.
 * @param desc - the device descriptor
 * @param event - TX/RX done or error
 * @param eth_buf - the frame
 */
static void adin1110_frame_notify(struct adin1110_desc *desc,
				  enum adin1110_event event,
				  struct adin1110_eth_buff *eth_buf)
{
	if (desc->std_spi.cb[event])
		desc->std_spi.cb[event](desc->std_spi.cb_arg[event], event, eth_buf);
}

/**
 * @brief Report a written TX frame, then return it to the free TX frames.
 * @param desc - the device descriptor
 * @param frame - the TX frame
 */
static void adin1110_tx_queue_done(struct adin1110_desc *desc,
				   struct adin1110_frame *frame)
{
	if (frame->has_xfer_error)
		adin1110_record_error(desc, -EIO);

	adin1110_frame_notify(desc, frame->has_xfer_error ? ADIN1110_EVT_TX_ERROR :
			      ADIN1110_EVT_TX_DONE, &frame->eth_buf);
	adin1110_queue_add(&desc->std_spi.tx_available_q, &frame);
}

/**
 * @brief Report a received RX frame, then queue it for adin1110_read_fifo(),
 *        which also gives a failed one back to the RX queue.
 * @param desc - the device descriptor
 * @param frame - the RX frame
 */
static void adin1110_rx_queue_done(struct adin1110_desc *desc,
				   struct adin1110_frame *frame)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	uint32_t port = frame->eth_buf.port;

	if (frame->has_xfer_error) {
		std_spi_desc->rx_errors++;
		adin1110_record_error(desc, -EIO);
	}

	adin1110_frame_notify(desc, frame->has_xfer_error ? ADIN1110_EVT_RX_ERROR :
			      ADIN1110_EVT_RX_DONE, &frame->eth_buf);

	adin1110_queue_add(adin1110_is_in_rx_hp_queue(desc, frame) ?
			   &std_spi_desc->rx_hp_received_q[port] :
			   &std_spi_desc->rx_received_q[port], &frame);
}

/**
 * @brief Check a received time stamp against TIME_STAMP_PARITY, which makes
 *        the time stamp and parity bit together hold an odd number of ones.
 * @param ts - the time stamp bytes
 * @param len - 4 or 8
 * @param parity - the TIME_STAMP_PARITY bit of the frame header
 * @return true if the parity matches
 */
static bool adin1110_ts_parity_ok(const uint8_t *ts, uint32_t len, bool parity)
{
	uint8_t byte = 0;
	uint32_t i;

	for (i = 0; i < len; i++)
		byte ^= ts[i];

	byte ^= byte >> 4;
	byte ^= byte >> 2;
	byte ^= byte >> 1;

	return (byte & 1U) != (parity ? 1U : 0U);
}

static void adin1110_decode_rx_timestamp(struct adin1110_eth_buff *eth_buff,
				uint8_t *ts, uint32_t ts_len, uint16_t frame_hdr)
{
	if (ts_len == ADIN1110_RX_TS_MAX_LEN) {
		eth_buff->timestamp_ext = no_os_get_unaligned_be32(ts);
		eth_buff->timestamp = no_os_get_unaligned_be32(ts + 4);
	} else if (ts_len) {
		eth_buff->timestamp = no_os_get_unaligned_be32(ts);
	}
	eth_buff->timestamp_valid = ts_len &&
		adin1110_ts_parity_ok(ts, ts_len,
				      no_os_field_get(ADIN1110_FRAME_HDR_TS_PARITY,
						      frame_hdr));
}

/**
 * @brief Decode the frame header and time stamp of a received frame and set
 *        its length, leaving the frame at data[0].
 *
 * The RX burst was started rx_ts_len bytes early, so the frame header and a
 * time stamp of the expected width land in the header room in front of
 * data[0]:  hdr[] = ... | frame header (2) | time stamp (rx_ts_len) | data[0] = frame
 * Frames queued in the FIFO before adin1110_ts_enable() changed FTSE may not
 * match that width; they are moved to data[0].
 * @param desc - the device descriptor
 * @param frame - the received frame
 */
static void adin1110_std_spi_rx_parse(struct adin1110_desc *desc,
				      struct adin1110_frame *frame)
{
	struct adin1110_std_spi *std_spi_dev = &desc->std_spi;
	struct adin1110_eth_buff *eth_buf = &frame->eth_buf;
	uint32_t ts_len = std_spi_dev->rx_ts_len;
	uint8_t *start = adin1110_frame_xfer_start(frame,
						   ADIN1110_FRAME_HEADER_LEN + ts_len);
	uint8_t *ts = start + ADIN1110_FRAME_HEADER_LEN;
	uint16_t frame_hdr = no_os_get_unaligned_be16(start);
	/* Frame without FCS, as if no time stamp was added */
	uint32_t len = std_spi_dev->rx_frame_size - ADIN1110_FRAME_HEADER_LEN -
		       ADIN1110_FCS_LEN;

	eth_buf->prio = no_os_field_get(ADIN1110_FRAME_HDR_PRIO, frame_hdr);
	eth_buf->timestamp_valid = false;
	eth_buf->timestamp = 0;
	eth_buf->timestamp_ext = 0;

	if (!no_os_field_get(ADIN1110_FRAME_HDR_TS_PRESENT, frame_hdr)) {
		/* No time stamp although room was made: the frame starts at ts */
		if (ts_len)
			memmove(frame->data, ts, len + ADIN1110_FCS_LEN);
		eth_buf->len = len;
		return;
	}

	if (!ts_len) {
		/* A time stamp no room was made for: it is at data[0] */
		ts_len = std_spi_dev->ts_width;
		ts = frame->data;
	}

	/* Only a corrupted header gets here: no frame fits after the time stamp */
	if (len < ts_len) {
		eth_buf->len = 0;
		return;
	}

	adin1110_decode_rx_timestamp(eth_buf, ts, ts_len, frame_hdr);

	len -= ts_len;
	if (ts == frame->data)
		memmove(frame->data, &frame->data[ts_len], len + ADIN1110_FCS_LEN);
	eth_buf->len = len;
}

/**
 * @brief rx_hi_prio: hand a received frame over in an RX frame of its
 *        priority. The priority is only known once the frame was read, so a
 *        frame read into an RX frame of the other priority is copied.
 * @param desc - the device descriptor
 * @param frame - the received frame; replaced by the one it was copied to
 * @return false if no RX frame of its priority is free and the frame was dropped
 */
static bool adin1110_std_spi_rx_route(struct adin1110_desc *desc,
				      struct adin1110_frame **frame)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	struct adin1110_queue *own_q = std_spi_desc->rx_cur_hp ?
				       &std_spi_desc->rx_hp_empty_q : &std_spi_desc->rx_empty_q;
	struct adin1110_frame *burst_frame = *frame;
	struct adin1110_frame *free_frame;

	/* The frame's queue matches its priority (high or low): keep it. */
	if (burst_frame->eth_buf.prio == std_spi_desc->rx_cur_hp)
		return true;

	/* No free RX frame of its priority: drop the frame and reuse the burst's one. */
	if (adin1110_queue_remove(burst_frame->eth_buf.prio ?
				  &std_spi_desc->rx_hp_empty_q :
				  &std_spi_desc->rx_empty_q, &free_frame) < 0) {
		std_spi_desc->rx_prio_dropped++;
		adin1110_queue_add(own_q, &burst_frame);
		return false;
	}

	memcpy(free_frame->data, burst_frame->data,
	       burst_frame->eth_buf.len + ADIN1110_FCS_LEN);
	free_frame->eth_buf = burst_frame->eth_buf;
	free_frame->eth_buf.payload = &free_frame->data[ADIN1110_ETH_HDR_LEN];
	/* Frame copied: give the burst's RX frame back to its own queue. */
	adin1110_queue_add(own_q, &burst_frame);
	*frame = free_frame;

	return true;
}

/**
 * @brief Finish a FIFO burst and report its frame to the application.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_std_spi_complete(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi_dev = &desc->std_spi;
	struct adin1110_frame *frame;
	enum adin1110_std_spi_xfer xfer_type = std_spi_dev->xfer;
	int status = std_spi_dev->xfer_error ? -EIO : 0;

	/* Return success: the DMA transfer is already finished */
	if (xfer_type == ADIN1110_STD_SPI_XFER_NONE)
		return 0;

	/* Mark the bus idle, so this burst is not finished twice and the next one can start */
	std_spi_dev->xfer = ADIN1110_STD_SPI_XFER_NONE;

	if (xfer_type == ADIN1110_STD_SPI_XFER_DRAIN) {
		/* A failed chunk ends the drain; the FIFO is left mid frame */
		if (status) {
			/* Stop the drain, the rest of the frame stays in the FIFO */
			std_spi_dev->drain_left = 0;
			/* Count the failed chunk as an RX error */
			std_spi_dev->rx_errors++;
			return status;
		}

		/* drain_left: bytes of the dropped frame still in the RX FIFO */
		std_spi_dev->drain_left -= std_spi_dev->drain_chunk;
		/* All bytes read: count the oversized frame as dropped */
		if (!std_spi_dev->drain_left)
			std_spi_dev->rx_oversize++;

		/* Chunk done, no buffer to hand back */
		return 0;
	}

	if (xfer_type == ADIN1110_STD_SPI_XFER_TX) {
		/* TX_FSIZE was already written, so a failed burst is not retried */
		frame = std_spi_dev->tx_cur;
		/* Flood: port 1 is written, the same frame now goes to port 2 */
		if (!status && --frame->tx_ports_left) {
			frame->eth_buf.port = ADIN2111_PORT_2;
			return 0;
		}

		/* The TX burst no longer holds the frame */
		std_spi_dev->tx_cur = NULL;
		frame->has_xfer_error = status != 0;
		if (status)
			std_spi_dev->tx_errors++;
		adin1110_tx_queue_done(desc, frame);
	} else {
		/* The frame that was received into */
		frame = std_spi_dev->rx_cur;
		/* The RX burst no longer holds the frame */
		std_spi_dev->rx_cur = NULL;
		/* Read the frame header and time stamp from the frame */
		adin1110_std_spi_rx_parse(desc, frame);
		/* High priority mode: move the frame to an RX frame of its priority */
		if (desc->rx_hi_prio && !status &&
		    !adin1110_std_spi_rx_route(desc, &frame))
			/* Frame dropped, its RX frame was already reused */
			return 0;

		frame->has_xfer_error = status != 0;
		frame->eth_buf.fcs_error = false;
		if (status) {
			/* A failed burst has no valid data */
			frame->eth_buf.len = 0;
			frame->eth_buf.timestamp_valid = false;
		} else if (desc->sw_fcs &&
			   !adin1110_fcs_ok(frame->data, frame->eth_buf.len)) {
			/* Still delivered, but marked as bad */
			frame->eth_buf.fcs_error = true;
			std_spi_dev->rx_fcs_errors++;
		}
		frame->eth_buf.port = std_spi_dev->rx_port;
		if (frame->eth_buf.len >= ADIN1110_ETH_HDR_LEN) {
			memcpy((void *)&frame->eth_buf.mac_dest[0], frame->data,
			       ADIN1110_ETH_HDR_LEN);
			/* Learn the source MAC address for ADIN2111 forwarding */
			if (!frame->eth_buf.fcs_error)
				dynamic_table_learn(desc, frame->eth_buf.mac_source,
						   frame->eth_buf.port);
		}
		adin1110_rx_queue_done(desc, frame);
	}

	/* Return the result of the burst to the caller */
	return status;
}

/**
 * @brief Wait for and retire any in-flight FIFO burst, so the data buffer
 *        can be reused.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_std_spi_flush(struct adin1110_desc *desc)
{
	int wait_ret;
	int ret;

	wait_ret = adin1110_std_spi_bus_wait(desc);

	if (desc->std_spi.xfer == ADIN1110_STD_SPI_XFER_NONE)
		return wait_ret;

	/* An aborted burst is retired too, so the buffer can be reused */
	ret = adin1110_std_spi_complete(desc);

	return wait_ret ? wait_ret : ret;
}

/**
 * @brief Report a status event to its application callback.
 * @param desc - the device descriptor
 * @param event - the status event
 */
static void adin1110_notify_status(struct adin1110_desc *desc,
		enum adin1110_event event)
{
	if (desc->std_spi.cb[event])
		desc->std_spi.cb[event](desc->std_spi.cb_arg[event], event,
					&desc->std_spi.status);
}

/**
 * @brief Read a port's flagged egress time stamps before the flags are
 *        cleared.
 * @param desc - the device descriptor
 * @param flags - the port's status register capture flags
 * @param port - the port whose capture bank to read
 * @param status - takes the time stamps
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_read_egress_ts(struct adin1110_desc *desc, uint32_t flags,
				   uint32_t port,
				   struct adin1110_status *status)
{
	bool is_port2 = port == ADIN2111_PORT_2;
	uint32_t base = is_port2 ? ADIN2111_P2_TTSCAH_REG : ADIN1110_TTSCAH_REG;
	uint32_t captures = is_port2 ? no_os_field_get(ADIN2111_P2_TTSCA_MASK, flags) :
			    no_os_field_get(ADIN1110_STATUS0_TTSCA_MASK, flags);
	struct adin1110_mac_ts_timespec *timestamps = is_port2 ? status->p2_egress_ts :
		status->egress_ts;
	uint32_t ts_high;
	uint32_t ts_low;
	uint32_t capture_idx;
	int ret;

	for (capture_idx = 0; capture_idx < NO_OS_ARRAY_SIZE(status->egress_ts);
	     capture_idx++) {
		if (!(captures & NO_OS_BIT(capture_idx)))
			continue;

		ret = adin1110_reg_read(desc, base + 2 * capture_idx, &ts_high);
		if (ret)
			return ret;

		ret = adin1110_reg_read(desc, base + 2 * capture_idx + 1, &ts_low);
		if (ret)
			return ret;

		ret = adin1110_mac_ts_convert(ts_low, ts_high,
					      desc->mac_desc->timestamp_format,
					      &timestamps[capture_idx]);
		if (ret)
			return ret;
	}

	return 0;
}

/**
 * @brief Read and clear the interrupt status after nINT was asserted, and
 *        report the unmasked sources: link change, timestamp capture, errors,
 *        reset complete and PHY interrupts.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_std_spi_service_irq(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	struct adin1110_status *st = &std_spi_desc->status;
	uint32_t rx_bits = ADIN1110_RX_RDY | ADIN1110_RX_RDY_HI |
			   ADIN2111_P2_RX_RDY | ADIN2111_P2_RX_RDY_HI;
	uint32_t status0;
	uint32_t status1;
	uint32_t pending0;
	uint32_t pending1;
	uint16_t irq_status;
	uint16_t subsys_status;
	uint32_t port;
	int ret;

	ret = adin1110_reg_read(desc, ADIN1110_STATUS0_REG, &status0);
	if (ret)
		return ret;

	ret = adin1110_reg_read(desc, ADIN1110_STATUS1_REG, &status1);
	if (ret)
		return ret;

	pending0 = status0 & ~std_spi_desc->imask0;
	pending1 = status1 & ~std_spi_desc->imask1;

	st->status0 = status0;
	st->status1 = status1;
	st->phy_status[0] = 0;
	st->phy_status[1] = 0;

	/* The PHY status registers clear on read, which releases PHYINT */
	for (port = 0; port < driver_data[desc->chip_type].num_ports; port++) {
		if (!(port ? pending1 & ADIN2111_P2_PHYINT :
		      pending0 & ADIN1110_STATUS0_PHYINT))
			continue;

		ret = adin1110_mdio_read_c45(desc, ADIN1110_MDIO_PHY_ID(port), 0x1E,
					     ADIN1110_CRSM_IRQ_STATUS_REG,
					     &irq_status);
		if (ret)
			return ret;

		ret = adin1110_mdio_read_c45(desc, ADIN1110_MDIO_PHY_ID(port), 0x1F,
					     ADIN1110_PHY_SUBSYS_IRQ_STATUS_REG,
					     &subsys_status);
		if (ret)
			return ret;

		st->phy_status[port] = irq_status | ((uint32_t)subsys_status << 16);
	}

	if (pending0 & ADIN1110_STATUS0_TTSCA_MASK) {
		ret = adin1110_read_egress_ts(desc, pending0, ADIN2111_PORT_1, st);
		if (ret)
			return ret;
	}

	if (desc->chip_type == ADIN2111 && (pending1 & ADIN2111_P2_TTSCA_MASK)) {
		ret = adin1110_read_egress_ts(desc, pending1, ADIN2111_PORT_2, st);
		if (ret)
			return ret;
	}

	status0 &= ~(std_spi_desc->imask0 & ADIN1110_STATUS0_TTSCA_MASK);
	if (desc->chip_type == ADIN2111)
		status1 &= ~(std_spi_desc->imask1 & ADIN2111_P2_TTSCA_MASK);

	/* Write 1 to clear. RX_RDY follows the FIFO level, the drain clears it */
	if (status0) {
		ret = adin1110_reg_write(desc, ADIN1110_STATUS0_REG, status0);
		if (ret)
			return ret;
	}

	if (status1 & ~(rx_bits | ADIN1110_LINK_STATE_MASK)) {
		ret = adin1110_reg_write(desc, ADIN1110_STATUS1_REG,
					 status1 & ~rx_bits);
		if (ret)
			return ret;
	}

	/* RX_RDY is cleared once the drain finds the FIFO empty */
	if (status1 & ADIN1110_RX_RDY)
		std_spi_desc->rx_rdy |= NO_OS_BIT(0);
	if (desc->chip_type == ADIN2111 && (status1 & ADIN2111_P2_RX_RDY))
		std_spi_desc->rx_rdy |= NO_OS_BIT(1);

	if ((pending1 & ADIN1110_LINK_CHANGE) ||
	    (desc->chip_type == ADIN2111 &&
	     (((st->phy_status[0] | st->phy_status[1]) >> 16) &
	      ADIN1110_PHY_LINK_STAT_CHNG)))
		adin1110_notify_status(desc, ADIN1110_EVT_LINK_CHANGE);

	if ((pending0 & ADIN1110_STATUS0_TTSCA_MASK) ||
	    (pending1 & ADIN2111_P2_TTSCA_MASK))
		adin1110_notify_status(desc, ADIN1110_EVT_TIMESTAMP_RDY);

	/* Like the unofficial driver, fires even if a specific event did */
	if (pending0 || (pending1 & ~(rx_bits | ADIN1110_TX_RDY_IRQ)))
		adin1110_notify_status(desc, ADIN1110_EVT_STATUS);

	return 0;
}

/**
 * @brief Read the next chunk of an oversized frame into desc->data. The
 *        datasheet allows reading one frame in several bursts, each a multiple
 *        of 4 bytes; the MAC continues where the previous burst stopped.
 * @param desc - the device descriptor
 * @return 1 as a burst was started, negative error code otherwise
 */
static int adin1110_std_spi_start_drain(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	uint32_t hdr_len;
	int ret;

	hdr_len = adin1110_std_fifo_hdr(desc, desc->data,
				    std_spi_desc->drain_port ? ADIN2111_RX_P2_REG : ADIN1110_RX_REG,
				    false, 0);
	std_spi_desc->drain_chunk = no_os_min(std_spi_desc->drain_left,
					      (uint32_t)(ADIN1110_BUFF_LEN - hdr_len) & ~3u);

	ret = adin1110_std_spi_burst(desc, ADIN1110_STD_SPI_XFER_DRAIN, desc->data,
				     desc->data, hdr_len + std_spi_desc->drain_chunk);

	return ret ? ret : 1;
}

/**
 * @brief Start reading the next frame of a port's RX FIFO.
 * @param desc - the device descriptor
 * @param port - the port to read from
 * @return 1 if a burst was started, 0 if the FIFO is empty, negative error
 *         code otherwise
 */
static int adin1110_std_spi_start_rx(struct adin1110_desc *desc, uint32_t port)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	uint32_t fsize_reg = port ? ADIN2111_RX_P2_FSIZE_REG : ADIN1110_RX_FSIZE_REG;
	uint32_t rdy_mask = port ? ADIN2111_P2_RX_RDY : ADIN1110_RX_RDY;
	struct adin1110_frame *frame;
	uint32_t frame_size;
	uint32_t xfer_len;
	uint32_t offset;
	uint32_t ts_len;
	int ret;

	ret = adin1110_reg_read(desc, fsize_reg, &frame_size);
	if (ret)
		return ret;

	if (frame_size < ADIN1110_FRAME_HEADER_LEN + ADIN1110_FCS_LEN) {
		std_spi_desc->rx_rdy &= ~NO_OS_BIT(port);

		/* nINT was not (only) RX: read and clear the other sources */
		if (std_spi_desc->status_owed) {
			std_spi_desc->status_owed = false;
			return adin1110_std_spi_service_irq(desc);
		}

		/*
		 * RX_RDY follows the FIFO level, but one latched before polling
		 * started holds nINT low; clear it once so nINT edges start.
		 */
		if (!std_spi_desc->irq_driven &&
		    !(std_spi_desc->rx_cleared & NO_OS_BIT(port))) {
			std_spi_desc->rx_cleared |= NO_OS_BIT(port);
			return adin1110_reg_write(desc, ADIN1110_STATUS1_REG, rdy_mask);
		}

		return 0;
	}

	std_spi_desc->rx_cleared &= ~NO_OS_BIT(port);
	/* A frame accounts for nINT, so no STATUS read is owed */
	std_spi_desc->status_owed = false;

	xfer_len = ADIN1110_RD_HEADER_LEN + (desc->append_crc ? ADIN1110_CRC_LEN : 0) +
		   no_os_align(frame_size, 4);
	if (xfer_len > ADIN1110_BUFF_LEN ||
	    no_os_align(frame_size, 4) - ADIN1110_FRAME_HEADER_LEN >
	    ADIN1110_FRAME_BUFF_SIZE) {
		/*
		 * Left in the FIFO, it would block every frame behind it. Read it
		 * out in chunks and drop it; the RX frame stays queued.
		 */
		std_spi_desc->drain_left = no_os_align(frame_size, 4);
		std_spi_desc->drain_port = port;
		return adin1110_std_spi_start_drain(desc);
	}

	/* MOSI past the read header is ignored, so the buffer is not cleared */
	offset = adin1110_std_fifo_hdr(desc, desc->data,
				   port ? ADIN2111_RX_P2_REG : ADIN1110_RX_REG, false,
				   no_os_field_prep(ADIN1110_FRAME_HDR_PORT, port)) +
		 ADIN1110_FRAME_HEADER_LEN;

	/* Start early by the time stamp width too, so the frame lands at data[0] */
	ts_len = std_spi_desc->ts_expect ? std_spi_desc->ts_width : 0;
	offset += ts_len;

	std_spi_desc->rx_frame_size = frame_size;
	std_spi_desc->rx_port = port;
	std_spi_desc->rx_ts_len = ts_len;

	/* MISO lands in the RX frame, the frame starting at data[0] */
	std_spi_desc->rx_cur_hp = adin1110_queue_empty(&std_spi_desc->rx_empty_q);
	adin1110_queue_remove(std_spi_desc->rx_cur_hp ? &std_spi_desc->rx_hp_empty_q :
			      &std_spi_desc->rx_empty_q, &std_spi_desc->rx_cur);
	frame = std_spi_desc->rx_cur;
	ret = adin1110_std_spi_burst(desc, ADIN1110_STD_SPI_XFER_RX, desc->data,
				  adin1110_frame_xfer_start(frame, offset), xfer_len);

	return ret ? ret : 1;
}

/**
 * @brief Start writing the oldest queued TX frame into the TX FIFO.
 * @param desc - the device descriptor
 * @return 1 if a burst was started, 0 if the FIFO has no room, negative error
 *         code otherwise
 */
static int adin1110_std_spi_start_tx(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	struct adin1110_frame *frame;
	uint32_t padded_len;
	uint32_t round_len;
	uint32_t tx_space;
	uint32_t offset;
	uint32_t required_fifo_bytes;
	uint8_t *buf;
	int ret;

	if (!std_spi_desc->tx_cur)
		adin1110_queue_remove(&std_spi_desc->tx_pending_q, &std_spi_desc->tx_cur);
	frame = std_spi_desc->tx_cur;
	padded_len = adin1110_tx_fsize(desc, frame->eth_buf.len);
	required_fifo_bytes = padded_len + ADIN1110_INTERNAL_SIZE_HEADER_LEN;

	if (required_fifo_bytes > std_spi_desc->tx_space) {
		ret = adin1110_reg_read(desc, ADIN1110_TX_SPACE_REG, &tx_space);
		if (ret)
			return ret;

		/* TX_SPACE counts 16 bit words */
		std_spi_desc->tx_space = 2 * tx_space;
		if (required_fifo_bytes > std_spi_desc->tx_space)
			return 0;
	}

	ret = adin1110_reg_write(desc, ADIN1110_TX_FSIZE_REG, padded_len);
	if (ret)
		return ret;

	offset = ADIN1110_WR_HEADER_LEN + (desc->append_crc ? ADIN1110_CRC_LEN : 0) +
		 ADIN1110_FRAME_HEADER_LEN;
	round_len = no_os_align(padded_len, 4);

	/* Sent in place, the header built in the frame's header room */
	buf = adin1110_frame_xfer_start(frame, offset);
	adin1110_std_fifo_hdr(desc, buf, ADIN1110_TX_REG, true,
			  no_os_field_prep(ADIN1110_FRAME_HDR_PORT, frame->eth_buf.port) |
			  no_os_field_prep(ADIN1110_FRAME_HDR_EGRESS_CAPT,
					   frame->egress_capt));


	std_spi_desc->tx_space -= required_fifo_bytes;

	ret = adin1110_std_spi_burst(desc, ADIN1110_STD_SPI_XFER_TX, buf, desc->data,
				  offset - ADIN1110_FRAME_HEADER_LEN + round_len);

	return ret ? ret : 1;
}

/**
 * @brief Start the next FIFO burst, alternating RX and TX when both have work.
 * @param desc - the device descriptor
 * @return 1 if a burst was started, 0 if there is nothing to do, negative
 *         error code otherwise
 */
static int adin1110_std_spi_start(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	bool can_start_rx = adin1110_std_spi_rx_avail(std_spi_desc);
	bool has_pending_tx = std_spi_desc->tx_cur ||
			      !adin1110_queue_empty(&std_spi_desc->tx_pending_q);
	bool process_rx_first;
	bool is_rx_selected;
	int ret = 0;
	int i;

	/* Nothing else may touch that RX FIFO until the oversized frame is out */
	if (std_spi_desc->drain_left)
		return adin1110_std_spi_start_drain(desc);

	can_start_rx = can_start_rx && std_spi_desc->rx_rdy;
	process_rx_first = !has_pending_tx || !std_spi_desc->last_rx;

	for (i = 0; i < 2 && !ret; i++) {
		is_rx_selected = (i == 0) ? process_rx_first : !process_rx_first;
		if (is_rx_selected && can_start_rx)
			ret = adin1110_std_spi_start_rx(desc,
						     (std_spi_desc->rx_rdy & NO_OS_BIT(0)) ? 0 : 1);
		else if (!is_rx_selected && has_pending_tx)
			ret = adin1110_std_spi_start_tx(desc);

		if (ret > 0)
			std_spi_desc->last_rx = is_rx_selected;
	}

	return ret;
}

/**
 * @brief Run the Standard SPI datapath: retire the finished burst, service
 *        nINT and start the next bursts. Never blocks on a DMA burst.
 *
 * Runs from the main loop and, with DMA, from the transfer completion ISR.
 * The two never overlap: the ISR only fires while a burst is in flight, and
 * the main loop only touches the engine when none is.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_std_spi_poll(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi = &desc->std_spi;
	uint32_t i;
	int ret;

	for (i = 0; i < ADIN1110_STD_SPI_POLL_BURSTS; i++) {
		if (std_spi->xfer != ADIN1110_STD_SPI_XFER_NONE) {
			if (!std_spi->xfer_done)
				return 0;

			ret = adin1110_std_spi_complete(desc);
			if (ret)
				return ret;
		}

		if (!i && !std_spi->irq_driven)
			std_spi->rx_rdy = NO_OS_GENMASK(driver_data[desc->chip_type].num_ports - 1,
						  0);

		if (std_spi->irq_pending) {
			std_spi->irq_pending = false;
			/* nINT is almost always RX_RDY: look at the FIFOs first, STATUS only if they are empty */
			std_spi->rx_rdy = NO_OS_GENMASK(driver_data[desc->chip_type].num_ports - 1,
						  0);
			std_spi->status_owed = true;
		}

		/* No RX buffer to drain into: the FIFO check would never run */
		if (std_spi->status_owed && !adin1110_std_spi_rx_avail(std_spi)) {
			std_spi->status_owed = false;
			ret = adin1110_std_spi_service_irq(desc);
			if (ret)
				return ret;
		}

		ret = adin1110_std_spi_start(desc);
		if (ret <= 0)
			return ret;
	}

	if (std_spi->xfer != ADIN1110_STD_SPI_XFER_NONE && std_spi->xfer_done)
		return adin1110_std_spi_complete(desc);

	return 0;
}

/**
 * @brief Notify the driver that the device asserted its interrupt line.
 *
 * Safe to call from an ISR. In OPEN Alliance mode the next datapath poll
 * clocks a chunk, so RX data and credit are fetched even when there is
 * nothing to transmit. In Standard SPI mode the next poll reads the interrupt
 * status, and from then on RX FIFOs are only read when nINT reports a frame.
 * @param desc - the device descriptor.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_irq(struct adin1110_desc *desc)
{
	if (!desc)
		return -EINVAL;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi)
		desc->oa_desc->irq_pending = true;
#endif

	if (!desc->oa_tc6_spi) {
		desc->std_spi.irq_driven = true;
		desc->std_spi.irq_pending = true;
	}

	return 0;
}

#if defined(CONFIG_OA_TC6)
static int adin2111_read_current_phy_link(struct adin1110_desc *desc,
		uint32_t port, bool *is_link_up)
{
	uint32_t phy_id = ADIN1110_MDIO_PHY_ID(port);
	uint16_t latched_status;
	uint16_t current_status;
	int ret;

	ret = adin1110_mdio_read(desc, phy_id, ADIN1110_MI_STATUS_REG,
				&latched_status);
	if (ret)
		return ret;

	ret = adin1110_mdio_read(desc, phy_id, ADIN1110_MI_STATUS_REG,
				&current_status);
	if (ret)
		return ret;

	*is_link_up = (current_status & ADIN1110_MI_STATUS_LINK_MASK) != 0;
	return 0;
}

/**
 * @brief Poll and report OPEN Alliance link changes per port.
 *
 * The datapath poll reports newly valid or changed ports in one callback.
 * A failed link read leaves that port's last valid state unchanged.
 * @param desc - the device descriptor.
 */
static void adin1110_oa_poll_link(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *state = &desc->std_spi;
	struct adin1110_status *status = &state->status;
	uint64_t now;
	uint32_t port;
	uint32_t link_state;
	uint32_t valid_ports = state->link_valid ? status->link_valid_ports : 0;
	uint32_t up_ports = state->link_valid ? status->link_up_ports : 0;
	uint32_t link_state_change_mask = 0;
	uint16_t irq_status;
	uint16_t subsys_status;
	bool is_port_link_up;
	int ret;

	if (!state->cb[ADIN1110_EVT_LINK_CHANGE] || adin1110_xfer_in_flight(desc))
		return;

	if (!capi_uptime(&now)) {
		if (state->link_valid && now - state->link_check_us < ADIN1110_LINK_POLL_INTERVAL_US)
			return;
		state->link_check_us = now;
	} else if (state->link_valid && ++state->link_polls % ADIN1110_LINK_POLL_INTERVAL_PASSES) {
		return;
	}

	for (port = ADIN2111_PORT_1; port < driver_data[desc->chip_type].num_ports; port++) {
		ret = adin1110_mdio_read_c45(desc, ADIN1110_MDIO_PHY_ID(port), 0x1E,
				ADIN1110_CRSM_IRQ_STATUS_REG, &irq_status);
		if (ret)
			return;

		ret = adin1110_mdio_read_c45(desc, ADIN1110_MDIO_PHY_ID(port),
				ADIN1110_PHY_SUBSYS_MMD, ADIN1110_PHY_SUBSYS_IRQ_STATUS_REG,
				&subsys_status);
		if (ret)
			return;

		status->phy_status[port] = irq_status | ((uint32_t)subsys_status << 16);
		if (desc->chip_type == ADIN1110) {
			ret = adin1110_link_state(desc, &link_state);
			if (!ret)
				is_port_link_up = link_state != 0;
		} else {
			ret = adin2111_read_current_phy_link(desc, port, &is_port_link_up);
		}

		if (ret)
			continue;

		if (!(valid_ports & NO_OS_BIT(port)) ||
		    !!(up_ports & NO_OS_BIT(port)) != is_port_link_up)
			link_state_change_mask |= NO_OS_BIT(port);
			
		valid_ports |= NO_OS_BIT(port);
		if (is_port_link_up)
			up_ports |= NO_OS_BIT(port);
		else
			up_ports &= ~NO_OS_BIT(port);
	}

	if (!link_state_change_mask)
		return;

	state->link_valid = true;
	status->link_valid_ports = valid_ports;
	status->link_up_ports = up_ports;
	status->link_changed_ports = link_state_change_mask;
	status->link_up = up_ports != 0;
	
	adin1110_notify_status(desc, ADIN1110_EVT_LINK_CHANGE);
}

/**
 * @brief After a frame requested an egress time stamp, poll STATUS0/1 for its
 *        TTSCA flags, read the time stamp, clear the flags and report it.
 *        oa_tc6 leaves these flags to this layer.
 * @param desc - the device descriptor.
 */
static void adin1110_oa_poll_ts(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *state = &desc->std_spi;
	struct adin1110_status *status = &state->status;
	uint32_t status0;
	uint32_t status1 = 0;
	uint32_t capt0;
	uint32_t capt1 = 0;

	/* A transfer in flight reruns the poll when it completes */
	if (!desc->oa_ts_wait || !state->cb[ADIN1110_EVT_TIMESTAMP_RDY] ||
	    adin1110_xfer_in_flight(desc))
		return;

	if (adin1110_reg_read(desc, ADIN1110_STATUS0_REG, &status0))
		goto retry;
	capt0 = status0 & ADIN1110_STATUS0_TTSCA_MASK;

	if (desc->chip_type == ADIN2111) {
		if (adin1110_reg_read(desc, ADIN1110_STATUS1_REG, &status1))
			goto retry;
		capt1 = status1 & ADIN2111_P2_TTSCA_MASK;
	}

	/* The frame may not have left yet */
	if (!capt0 && !capt1)
		goto retry;

	if (capt0 && adin1110_read_egress_ts(desc, capt0, ADIN2111_PORT_1, status))
		goto retry;
	if (capt1 && adin1110_read_egress_ts(desc, capt1, ADIN2111_PORT_2, status))
		goto retry;

	/* Write 1 to clear only the capture flags, as the Generic SPI service does */
	if (capt0 && adin1110_reg_write(desc, ADIN1110_STATUS0_REG, capt0))
		goto retry;
	if (capt1 && adin1110_reg_write(desc, ADIN1110_STATUS1_REG, capt1))
		goto retry;

	desc->oa_ts_wait = false;
	status->status0 = status0;
	status->status1 = status1;
	adin1110_notify_status(desc, ADIN1110_EVT_TIMESTAMP_RDY);
	return;

retry:
	/* TTSCA raises no EXST, so nothing else would run this poll again */
	if (++desc->oa_ts_polls < ADIN1110_OA_TS_POLLS)
		adin1110_service_defer(desc);
	else
		desc->oa_ts_wait = false;
}

/**
 * @brief Run one OPEN Alliance datapath poll and check the link state.
 * @param desc - the device descriptor.
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_oa_poll(struct adin1110_desc *desc)
{
	int ret;

	if (desc->oa_tc6_async) {
		ret = oa_tc6_thread_async(desc->oa_desc);
		/* A finished transfer leaves the bus idle and nothing else restarts it */
		if (!ret && desc->oa_desc->async_state == OA_ASYNC_IDLE)
			ret = oa_tc6_thread_async(desc->oa_desc);
	} else {
		ret = oa_tc6_thread(desc->oa_desc);
	}

	if (!ret)
		adin1110_oa_poll_link(desc);

	if (!ret)
		adin1110_oa_poll_ts(desc);

	return ret;
}

/**
 * @brief Take the receive timestamp the MAC-PHY put in front of an OA frame
 *        (footer RTSA). Its width is the one set by adin1110_ts_enable().
 * @param desc - the device descriptor
 * @param rx_buf - the received OA frame
 * @param ts_valid - set if a timestamp was found and its parity (RTSP) is right
 * @param ts - nanoseconds, or the whole 32-bit timestamp
 * @param ts_ext - seconds of a 64-bit 1588 timestamp
 * @return the timestamp width, where the frame starts in slot->data
 */
static uint32_t adin1110_oa_rx_ts(struct adin1110_desc *desc,
				  const struct oa_tc6_frame_buffer *rx_buf,
				  bool *ts_valid, uint32_t *ts, uint32_t *ts_ext)
{
	uint32_t ts_len = desc->std_spi.ts_width;
	*ts_valid = false;
	*ts = 0;
	*ts_ext = 0;

	if (!rx_buf->rtsa || !ts_len || rx_buf->len < ts_len + ADIN1110_ETH_HDR_LEN)
		return 0;

	if (ts_len == ADIN1110_RX_TS_MAX_LEN) {
		/* 64-bit 1588: seconds, then nanoseconds */
		*ts_ext = no_os_get_unaligned_be32((uint8_t *)rx_buf->data);
		*ts = no_os_get_unaligned_be32((uint8_t *)&rx_buf->data[4]);
	} else {
		*ts = no_os_get_unaligned_be32((uint8_t *)rx_buf->data);
	}
	*ts_valid = adin1110_ts_parity_ok(rx_buf->data, ts_len, rx_buf->rtsp);

	return ts_len;
}

/**
 * @brief Copy received OA frames, in order, into the queued RX frames and
 *        report them as RX done.
 * @param desc - the device descriptor.
 */
static void adin1110_oa_rx_deliver(struct adin1110_desc *desc)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	struct adin1110_frame *frame;
	struct adin1110_eth_buff *eth_buf;
	struct oa_tc6_frame_buffer *slot;
	uint32_t off;

	while (!adin1110_queue_empty(&std_spi_desc->rx_empty_q) &&
	       !oa_tc6_get_rx_frame(desc->oa_desc, &slot)) {
		adin1110_queue_remove(&std_spi_desc->rx_empty_q, &frame);
		eth_buf = &frame->eth_buf;
		off = adin1110_oa_rx_ts(desc, slot, &eth_buf->timestamp_valid,
					&eth_buf->timestamp, &eth_buf->timestamp_ext);
		eth_buf->len = no_os_min(slot->len - off, (uint32_t)ADIN1110_FRAME_BUFF_SIZE);
		memcpy(frame->data, &slot->data[off], eth_buf->len);
		eth_buf->payload = &frame->data[ADIN1110_ETH_HDR_LEN];
		eth_buf->port = slot->vs & 0x1;
		eth_buf->prio = false;
		eth_buf->fcs_error = false;
		frame->has_xfer_error = false;
		if (eth_buf->len >= ADIN1110_ETH_HDR_LEN) {
			memcpy((void *)&eth_buf->mac_dest[0], frame->data,
			       ADIN1110_ETH_HDR_LEN);
			dynamic_table_learn(desc, eth_buf->mac_source, eth_buf->port);
		}
		oa_tc6_put_rx_frame(desc->oa_desc, slot);
		adin1110_frame_notify(desc, ADIN1110_EVT_RX_DONE, eth_buf);
	}
}

/**
 * @brief Report the OA frames the MAC-PHY took since the last report as TX
 *        done, oldest first.
 * @param desc - the device descriptor.
 */
static void adin1110_oa_tx_report(struct adin1110_desc *desc)
{
	struct adin1110_eth_buff *eth_buf = desc->oa_tx_report;
	struct adin1110_oa_tx_info info;
	struct oa_tc6_stats stats;

	oa_tc6_get_stats(desc->oa_desc, &stats);

	/* The single OA TX queue retires frames in submit order */
	while (desc->oa_tx_frames < stats.tx_frames &&
	       adin1110_queue_remove(&desc->oa_tx_q, &info) >= 0) {
		desc->oa_tx_frames++;
		if (!info.report_tx_done)
			continue;

		eth_buf->len = info.len;
		eth_buf->port = info.port;
		adin1110_frame_notify(desc, ADIN1110_EVT_TX_DONE, eth_buf);
	}

	if (adin1110_queue_empty(&desc->oa_tx_q))
		desc->oa_tx_frames = stats.tx_frames;
}

/**
 * @brief oa_tc6 event callback: runs from the OA datapath poll.
 * @param event - the oa_tc6 event
 * @param detail - the error detail, for error events, otherwise NULL
 * @param arg - the device descriptor
 */
static void adin1110_oa_event_cb(enum oa_tc6_event event, void *detail,
				 void *arg)
{
	struct adin1110_desc *desc = arg;

	if (event == OA_TC6_EVENT_TX)
		adin1110_oa_tx_report(desc);
	else if (event == OA_TC6_EVENT_RX)
		adin1110_oa_rx_deliver(desc);
	else if (detail) {
		struct oa_tc6_error_detail *status = detail;

		adin1110_record_error(desc, -EIO);
		desc->std_spi.status.status0 = status->status0;
		desc->std_spi.status.status1 = status->status1;
		adin1110_notify_status(desc, ADIN1110_EVT_STATUS);
	} else if (event == OA_TC6_EVENT_ERROR ||
		   event == OA_TC6_EVENT_ERR_RX_PARITY ||
		   event == OA_TC6_EVENT_ERR_RX_FRAME_DROP || event == OA_TC6_EVENT_RESET) {
		adin1110_record_error(desc, -EIO);
		desc->std_spi.status.status0 = 0;
		desc->std_spi.status.status1 = 0;
		adin1110_notify_status(desc, ADIN1110_EVT_STATUS);
	}
}
#endif

/**
 * @brief Get a frame buffer to fill in place for transmission (OPEN Alliance
 *        mode only). Fill ->data and ->len, then pass it to
 *        adin1110_send_frame().
 * @param desc - the device descriptor
 * @param frame - the frame buffer, owned by the caller until it is sent.
 * @return 0 in case of success, -ENOTSUP outside OPEN Alliance mode,
 *         negative error code otherwise (no free buffer)
 */
int adin1110_get_tx_frame(struct adin1110_desc *desc,
			  struct oa_tc6_frame_buffer **frame)
{
	int ret;

	if (!desc || !frame)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi)
		ret = oa_tc6_get_tx_frame(desc->oa_desc, frame, 0);
	else
#endif
		ret = -ENOTSUP;

	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Check whether a TX frame can be queued, so a caller can hold off
 *        building a frame that could not be.
 * @param desc - the device descriptor
 * @return true if adin1110_get_tx_frame() (OPEN Alliance) or
 *         adin1110_write_fifo() (Standard SPI) would accept a frame
 */
bool adin1110_tx_ready(struct adin1110_desc *desc)
{
	bool ready;
	int ret;
#if defined(CONFIG_OA_TC6)
	struct oa_tc6_queue *tx_queue;
#endif

	if (!desc)
		return false;
	ret = adin1110_access_begin(desc);
	if (ret)
		return false;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		tx_queue = &desc->oa_desc->tx_q[0];

		ready = tx_queue->count < tx_queue->pool_size &&
		       tx_queue->pool[tx_queue->head].state == OA_BUFF_FREE;
		adin1110_access_end(desc);
		return ready;
	}
#endif

	/* Blocking Standard SPI writes the FIFO directly, no queue to fill */
	ready = !desc->std_spi_async ||
		!adin1110_queue_empty(&desc->std_spi.tx_available_q);
	adin1110_access_end(desc);
	return ready;
}

#if defined(CONFIG_OA_TC6)
/**
 * @brief Hand a filled OA frame buffer to oa_tc6 and run the datapath.
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param frame - the filled frame buffer
 * @param report_tx_done - report TX done when the frame leaves
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_oa_send(struct adin1110_desc *desc, uint32_t port,
			    struct oa_tc6_frame_buffer *frame,
			    bool report_tx_done)
{
	struct adin1110_oa_tx_info info = {
		.len = no_os_max(frame->len, (uint32_t)64),
		.port = port,
		.report_tx_done = report_tx_done,
	};
	int ret;

	if (adin1110_queue_full(&desc->oa_tx_q))
		return -ENOBUFS;

	frame->len = info.len;
	frame->vs = port;

	ret = oa_tc6_put_tx_frame(desc->oa_desc, frame);
	if (ret)
		return ret;

	adin1110_queue_add(&desc->oa_tx_q, &info);

	return adin1110_oa_poll(desc);
}
#endif

/**
 * @brief Queue a frame obtained with adin1110_get_tx_frame() for
 *        transmission and run the datapath (OPEN Alliance mode only).
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param frame - the filled frame buffer. On error it stays owned by the
 *                caller.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_send_frame(struct adin1110_desc *desc, uint32_t port,
			struct oa_tc6_frame_buffer *frame)
{
	int ret;

	if (!desc || !frame)
		return -EINVAL;

	if (port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		ret = adin1110_oa_send(desc, port, frame, true);
		goto out;
	}
#endif

	ret = -ENOTSUP;
out:
	adin1110_access_end(desc);
	return ret;
}

#if defined(CONFIG_OA_TC6)
/**
 * @brief Copy a frame into a free OA frame buffer and send it.
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param eth_buff - the frame to be transmitted.
 * @param egress_capt - TTSCx register pair for the egress time stamp
 * @param report_tx_done - report TX done when the frame leaves
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_oa_write_frame(struct adin1110_desc *desc, uint32_t port,
				   struct adin1110_eth_buff *eth_buff,
				   enum adin1110_mac_egress_capture egress_capt,
				   bool report_tx_done)
{
	struct oa_tc6_frame_buffer *oa_frame_buffer;
	int ret;

	if (eth_buff->len > sizeof(oa_frame_buffer->data))
		return -EINVAL;

	/* Checked first: a buffer taken from oa_tc6 could not be given back */
	if (adin1110_queue_full(&desc->oa_tx_q))
		return -ENOBUFS;

	ret = adin1110_get_tx_frame(desc, &oa_frame_buffer);
	if (ret)
		return ret;

	memcpy(oa_frame_buffer->data, (void *)&eth_buff->mac_dest[0],
	       ADIN1110_ETH_HDR_LEN);
	memcpy(&oa_frame_buffer->data[ADIN1110_ETH_HDR_LEN], eth_buff->payload,
	       eth_buff->len - ADIN1110_ETH_HDR_LEN);

	oa_frame_buffer->len = eth_buff->len;

	/* Data chunk header TSC; always set, OA buffers are reused */
	oa_frame_buffer->tsc = egress_capt;
	if (egress_capt != ADIN1110_MAC_EGRESS_CAPTURE_NONE) {
		desc->oa_ts_wait = true;
		desc->oa_ts_polls = 0;
	}

	return adin1110_oa_send(desc, port, oa_frame_buffer, report_tx_done);
}
#endif

/**
 * @brief Run the datapath and take the next frame received on a port, in
 *        place (OPEN Alliance mode only). Return it with
 *        adin1110_put_rx_frame().
 * @param desc - the device descriptor
 * @param port - the port from which the frame shall be received.
 * @param frame - the received frame; ->data holds ->len bytes.
 * @return 0 in case of success, negative error code otherwise (no frame)
 */
int adin1110_get_rx_frame(struct adin1110_desc *desc, uint32_t port,
			  struct oa_tc6_frame_buffer **frame)
{
	int ret;

	if (!desc || !frame)
		return -EINVAL;

	if (port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		adin1110_oa_poll(desc);

		ret = oa_tc6_get_rx_frame_match_vs(desc->oa_desc, frame, port,
						    0x1);
		goto out;
	}
#endif

	ret = -ENOTSUP;
out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Return a frame obtained with adin1110_get_rx_frame() (OPEN Alliance
 *        mode only).
 * @param desc - the device descriptor
 * @param frame - the frame buffer.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_put_rx_frame(struct adin1110_desc *desc,
			  struct oa_tc6_frame_buffer *frame)
{
	int ret;

	if (!desc || !frame)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi)
		ret = oa_tc6_put_rx_frame(desc->oa_desc, frame);
	else
#endif
		ret = -ENOTSUP;

	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Pad a frame, add the host FCS and queue it for the burst engine.
 * @param desc - the device descriptor
 * @param frame - the frame, eth_buf.len bytes in ->data, without FCS
 * @return 0 in case of success, -ENOBUFS if the TX queue is full, negative
 *         error code otherwise
 */
static int adin1110_std_spi_queue_tx(struct adin1110_desc *desc,
				     struct adin1110_frame *frame)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	uint32_t len = frame->eth_buf.len;
	uint32_t data_len;
	uint32_t round_len;

	if (frame->tx_ports_left > 1 && desc->chip_type != ADIN2111)
		return -EINVAL;

	if (frame->eth_buf.port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	if (!len || len > ADIN1110_ETH_MAX_LEN)
		return -EMSGSIZE;

	if (adin1110_queue_full(&std_spi_desc->tx_pending_q))
		return -ENOBUFS;

	data_len = no_os_max(len, (uint32_t)ADIN1110_ETH_MIN_LEN);
	memset(&frame->data[len], 0, data_len - len);
	if (desc->sw_fcs) {
		no_os_put_unaligned_le32(adin1110_calc_fcs(frame->data, data_len),
					 &frame->data[data_len]);
		data_len += ADIN1110_FCS_LEN;
	}

	round_len = no_os_align(adin1110_tx_fsize(desc, len), 4);
	memset(&frame->data[data_len], 0,
	       round_len - ADIN1110_FRAME_HEADER_LEN - data_len);

	frame->has_xfer_error = false;
	adin1110_queue_add(&std_spi_desc->tx_pending_q, &frame);

	/* Queued: a datapath error now reaches the TX error callback */
	adin1110_record_error(desc, adin1110_std_spi_poll(desc));

	return 0;
}

/**
 * @brief Lend an empty frame to the receive datapath. It belongs to the
 *        driver until it is reported with ADIN1110_EVT_RX_DONE or
 *        ADIN1110_EVT_RX_ERROR.
 * @param desc - the device descriptor
 * @param frame - the empty frame
 * @return 0 in case of success, -ENOBUFS if the RX queue is full
 */
static int adin1110_queue_rx(struct adin1110_desc *desc,
			     struct adin1110_frame *frame)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	int ret;

	frame->eth_buf.len = 0;
	frame->has_xfer_error = false;
	ret = adin1110_queue_add(adin1110_is_in_rx_hp_queue(desc, frame) ?
				 &std_spi_desc->rx_hp_empty_q : &std_spi_desc->rx_empty_q,
				 &frame);
	if (ret < 0)
		return ret;

#if defined(CONFIG_OA_TC6)
	/* Frames that arrived while no RX frame was queued wait in the OA pool */
	if (desc->oa_tc6_spi)
		adin1110_oa_rx_deliver(desc);
#endif

	return 0;
}

/**
 * @brief Run the frame datapath once: retire finished transfers, reporting
 *        their buffers through the callbacks, and start the next ones.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_poll(struct adin1110_desc *desc)
{
	int ret;

	if (!desc)
		return -EINVAL;
	if (desc->ongoing_transfer) {
		adin1110_service_defer(desc);
		return 0;
	}
	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi)
		ret = adin1110_oa_poll(desc);
	else
#endif
		ret = adin1110_std_spi_poll(desc);

	adin1110_record_error(desc, ret);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Check whether a datapath DMA transfer is still in flight, so the
 *        caller can sleep until its completion interrupt.
 * @param desc - the device descriptor
 * @return true if a transfer is in flight
 */
bool adin1110_xfer_in_flight(struct adin1110_desc *desc)
{
#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi)
		return desc->oa_desc->async_state == OA_ASYNC_DATA_PENDING &&
		       !desc->oa_desc->async_xfer_done;
#endif

	return desc->std_spi.xfer != ADIN1110_STD_SPI_XFER_NONE && !desc->std_spi.xfer_done;
}

/**
 * @brief Copy a frame into a free TX frame and queue it (Generic SPI async
 *        mode). The caller's buffer is only read and can be reused on return.
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param eth_buff - the frame to be transmitted.
 * @param egress_capt - TTSCx register pair for the egress time stamp
 * @param flood - ADIN2111: write it to port 1, then port 2; port is ignored
 * @return 0 in case of success, -ENOBUFS if no TX frame is free, negative
 *         error code otherwise
 */
static int adin1110_std_spi_write_fifo_async(struct adin1110_desc *desc,
		uint32_t port,
		struct adin1110_eth_buff *eth_buff,
		enum adin1110_mac_egress_capture egress_capt, bool flood)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	struct adin1110_eth_buff *eth_buf;
	struct adin1110_frame *frame;
	int ret;

	if (eth_buff->len < ADIN1110_ETH_HDR_LEN)
		return -EINVAL;

	if (eth_buff->len > ADIN1110_ETH_MAX_LEN)
		return -EMSGSIZE;

	if (adin1110_queue_remove(&std_spi_desc->tx_available_q, &frame) < 0)
		return -ENOBUFS;

	eth_buf = &frame->eth_buf;
	memcpy(frame->data, (void *)&eth_buff->mac_dest[0], ADIN1110_ETH_HDR_LEN);
	memcpy(&frame->data[ADIN1110_ETH_HDR_LEN], eth_buff->payload,
	       eth_buff->len - ADIN1110_ETH_HDR_LEN);
	memcpy((void *)&eth_buf->mac_dest[0], frame->data, ADIN1110_ETH_HDR_LEN);
	eth_buf->len = eth_buff->len;
	eth_buf->port = flood ? ADIN2111_PORT_1 : port;
	eth_buf->prio = false;
	eth_buf->timestamp_valid = false;
	eth_buf->fcs_error = false;
	frame->egress_capt = egress_capt;
	frame->tx_ports_left = flood ? 2 : 1;

	ret = adin1110_std_spi_queue_tx(desc, frame);
	if (ret)
		adin1110_queue_add(&std_spi_desc->tx_available_q, &frame);

	return ret;
}

/**
 * @brief Allocate the TX frames and mark them all free (async mode).
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_tx_frames_init(struct adin1110_desc *desc)
{
	struct adin1110_frame *frame;
	uint32_t i;
	int ret;

	desc->tx_frames = capi_calloc(ADIN1110_TX_QUEUE_LEN, sizeof(*desc->tx_frames));
	if (!desc->tx_frames)
		return -ENOMEM;

	for (i = 0; i < ADIN1110_TX_QUEUE_LEN; i++) {
		frame = &desc->tx_frames[i];
		frame->eth_buf.payload = &frame->data[ADIN1110_ETH_HDR_LEN];
		ret = adin1110_queue_add(&desc->std_spi.tx_available_q, &frame);
		if (ret < 0)
			return ret;
	}

	return 0;
}

/**
 * @brief Allocate the RX frames and lend them all to the receive datapath
 *        (async mode).
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_rx_frames_init(struct adin1110_desc *desc)
{
	uint32_t len = ADIN1110_RX_QUEUE_LEN +
		       (desc->rx_hi_prio ? ADIN1110_RX_HP_QUEUE_LEN : 0);
	struct adin1110_frame *frame;
	uint32_t i;
	int ret;

	desc->rx_frames = capi_calloc(len, sizeof(*desc->rx_frames));
	if (!desc->rx_frames)
		return -ENOMEM;

	for (i = 0; i < len; i++) {
		frame = &desc->rx_frames[i];
		frame->eth_buf.payload = &frame->data[ADIN1110_ETH_HDR_LEN];
		ret = adin1110_queue_rx(desc, frame);
		if (ret)
			return ret;
	}

	return 0;
}

/**
 * @brief Write a frame to the TX FIFO.
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param eth_buff - the frame to be transmitted.
 * @return 0 in case of success, negative error code otherwise
 */
/**
 * @brief Write a frame to the TX FIFO. In Standard SPI async mode the frame is
 *        copied into a driver TX frame and sent over DMA after the call
 *        returns.
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param eth_buff - the frame to be transmitted.
 * @return 0 in case of success, -ENOBUFS if there is no room for the frame,
 *         negative error code otherwise
 */
int adin1110_write_fifo(struct adin1110_desc *desc, uint32_t port,
			struct adin1110_eth_buff *eth_buff)
{
	return adin1110_write_fifo_egress(desc, port, eth_buff,
					  ADIN1110_MAC_EGRESS_CAPTURE_NONE);
}

/**
 * @brief Write a frame to the TX FIFO, asking the MAC to capture its egress
 *        time stamp into a TTSCx register pair.
 * @param desc - the device descriptor
 * @param port - the port for the frame to be transmitted on.
 * @param eth_buff - the frame to be transmitted.
 * @param egress_capt - TTSCx register pair, ADIN1110_MAC_EGRESS_CAPTURE_NONE
 *                      for none
 * @return 0 in case of success, -ENOBUFS if there is no room for the frame,
 *         negative error code otherwise
 */
int adin1110_write_fifo_egress(struct adin1110_desc *desc, uint32_t port,
			       struct adin1110_eth_buff *eth_buff,
			       enum adin1110_mac_egress_capture egress_capt)
{
	uint32_t header_len;
	uint32_t frame_offset;
	uint32_t padding;
	uint32_t padded_len;
	uint32_t round_len;
	uint32_t tx_space;
	int ret;

	if (!desc || !eth_buff)
		return -EINVAL;
	if (port >= driver_data[desc->chip_type].num_ports ||
	    egress_capt > ADIN1110_MAC_EGRESS_CAPTURE_C)
		return -EINVAL;
	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		ret = adin1110_oa_write_frame(desc, port, eth_buff, egress_capt,
					      true);
		goto out;
	}
#endif

	if (desc->std_spi_async) {
		ret = adin1110_std_spi_write_fifo_async(desc, port, eth_buff,
							egress_capt, false);
		goto out;
	}

	/* The minimum frame length is 64 bytes, FCS included */
	padding = no_os_max(eth_buff->len, (uint32_t)ADIN1110_ETH_MIN_LEN) -
		  eth_buff->len;
	padded_len = adin1110_tx_fsize(desc, eth_buff->len);

	/** Align the frame length to 4 bytes */
	round_len = no_os_align(padded_len, 4);

	ret = adin1110_std_spi_flush(desc);
	if (ret)
		goto out;

	ret = adin1110_reg_read(desc, ADIN1110_TX_SPACE_REG, &tx_space);
	if (ret)
		goto out;

	/*
	 * Check if there is enough space for the frame in the TX FIFO.
	 * The tx_space value is expressed in 16 bit words.
	 */
	if (tx_space < ADIN1110_FRAME_HEADER_LEN ||
	    padded_len > 2 * (tx_space - ADIN1110_FRAME_HEADER_LEN)) {
		ret = -ENOBUFS;
		goto out;
	}

	ret = adin1110_reg_write(desc, ADIN1110_TX_FSIZE_REG, padded_len);
	if (ret)
		goto out;

	header_len = adin1110_std_fifo_hdr(desc, desc->data, ADIN1110_TX_REG, true,
				       no_os_field_prep(ADIN1110_FRAME_HDR_PORT, port) |
				       no_os_field_prep(ADIN1110_FRAME_HDR_EGRESS_CAPT,
							egress_capt));
	frame_offset = header_len + ADIN1110_FRAME_HEADER_LEN;

	memcpy(&desc->data[frame_offset], (void *)&eth_buff->mac_dest[0],
	       ADIN1110_ETH_HDR_LEN);
	frame_offset += ADIN1110_ETH_HDR_LEN;
	memcpy(&desc->data[frame_offset], eth_buff->payload,
	       eth_buff->len - ADIN1110_ETH_HDR_LEN);
	frame_offset += eth_buff->len - ADIN1110_ETH_HDR_LEN;
	memset(&desc->data[frame_offset], 0,
	       header_len + round_len - frame_offset);

	if (desc->sw_fcs) {
		frame_offset = header_len + ADIN1110_FRAME_HEADER_LEN;
		no_os_put_unaligned_le32(adin1110_calc_fcs(&desc->data[frame_offset],
						      eth_buff->len + padding),
					 &desc->data[frame_offset + eth_buff->len + padding]);
	}

	ret = adin1110_spi_xfer(desc, desc->data, round_len + header_len);
out:
	adin1110_record_error(desc, ret);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Take the oldest frame received on a port (async mode) and lend its
 *        RX frame back to the receive datapath. Failed frames are skipped.
 * @param desc - the device descriptor
 * @param port - the port from which the frame shall be received.
 * @param hp - take it from the high priority queue (rx_hi_prio)
 * @param eth_buff - the frame to be received; ->len is 0 if there is none.
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_read_fifo_async(struct adin1110_desc *desc, uint32_t port,
				    bool hp, struct adin1110_eth_buff *eth_buff)
{
	struct adin1110_std_spi *std_spi_desc = &desc->std_spi;
	struct adin1110_queue *done_q = hp ? &std_spi_desc->rx_hp_received_q[port] :
					&std_spi_desc->rx_received_q[port];
	uint8_t *payload = eth_buff->payload;
	struct adin1110_frame *frame;
	int ret;

	eth_buff->len = 0;
	eth_buff->prio = false;
	eth_buff->timestamp_valid = false;
	eth_buff->fcs_error = false;

	/* Datapath errors are counted and reach the RX error callback */
	adin1110_record_error(desc, adin1110_std_spi_poll(desc));

	while (adin1110_queue_remove(done_q, &frame) >= 0) {
		if (!frame->has_xfer_error &&
		    frame->eth_buf.len >= ADIN1110_ETH_HDR_LEN) {
			*eth_buff = frame->eth_buf;
			eth_buff->payload = payload;
			memcpy(payload, frame->eth_buf.payload,
			       frame->eth_buf.len - ADIN1110_ETH_HDR_LEN);
		}

		ret = adin1110_queue_rx(desc, frame);
		if (ret)
			return ret;

		if (eth_buff->len)
			return 0;
	}

	return 0;
}

/**
 * @brief Read an oversized frame out of an RX FIFO in chunks and drop it
 *        (blocking path).
 * @param desc - the device descriptor
 * @param fifo_reg - the RX FIFO register of the port
 * @param frame_size - RX_FSIZE of the frame
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_drain_frame(struct adin1110_desc *desc, uint16_t fifo_reg,
				uint32_t frame_size)
{
	uint32_t bytes_remaining = no_os_align(frame_size, 4);
	uint32_t hdr_len;
	uint32_t chunk;
	int ret;

	while (bytes_remaining) {
		hdr_len = adin1110_std_fifo_hdr(desc, desc->data, fifo_reg, false, 0);
		chunk = no_os_min(bytes_remaining,
				  (uint32_t)(ADIN1110_BUFF_LEN - hdr_len) & ~3u);
		ret = adin1110_spi_xfer(desc, desc->data, hdr_len + chunk);
		if (ret)
			return ret;

		bytes_remaining -= chunk;
	}

	desc->std_spi.rx_oversize++;

	return 0;
}

/**
 * @brief Read a frame from the RX FIFO.
 * @param desc - the device descriptor
 * @param port - the port from which the frame shall be received.
 * @param eth_buff - the frame to be received.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_read_fifo(struct adin1110_desc *desc, uint32_t port,
		       struct adin1110_eth_buff *eth_buff)
{
	uint32_t field_offset = ADIN1110_RD_HEADER_LEN;
	uint32_t payload_length;
	uint32_t fifo_fsize_reg;
	uint32_t rounded_len;
	uint32_t frame_size;
	uint32_t fifo_reg;
	uint32_t xfer_len;
	uint32_t ts_len = 0;
	uint16_t frame_hdr;
	int ret;

	if (!desc || !eth_buff)
		return -EINVAL;

	if (port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	eth_buff->port = port;
	eth_buff->prio = false;
	eth_buff->timestamp_valid = false;
	eth_buff->fcs_error = false;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi) {
		struct oa_tc6_frame_buffer *frame;

		ret = adin1110_get_rx_frame(desc, port, &frame);
		if (ret)
			goto out;

		field_offset = adin1110_oa_rx_ts(desc, frame, &eth_buff->timestamp_valid,
						 &eth_buff->timestamp,
						 &eth_buff->timestamp_ext);
		memcpy((void *)&eth_buff->mac_dest[0], &frame->data[field_offset],
		       ADIN1110_ETH_HDR_LEN);
		memcpy(eth_buff->payload, &frame->data[field_offset + ADIN1110_ETH_HDR_LEN],
		       frame->len - field_offset - ADIN1110_ETH_HDR_LEN);
		eth_buff->len = frame->len - field_offset;
		dynamic_table_learn(desc, eth_buff->mac_source, port);

		ret = adin1110_put_rx_frame(desc, frame);
		goto out;
	}
#endif

	if (desc->std_spi_async) {
		/* High priority frames first */
		ret = 0;
		if (desc->rx_hi_prio)
			ret = adin1110_read_fifo_async(desc, port, true, eth_buff);
		if (!ret && !(desc->rx_hi_prio && eth_buff->len))
			ret = adin1110_read_fifo_async(desc, port, false, eth_buff);
		goto out;
	}

	if (!port) {
		fifo_reg = ADIN1110_RX_REG;
		fifo_fsize_reg = ADIN1110_RX_FSIZE_REG;
	} else {
		fifo_reg = ADIN2111_RX_P2_REG;
		fifo_fsize_reg = ADIN2111_RX_P2_FSIZE_REG;
	}

	ret = adin1110_std_spi_flush(desc);
	if (ret)
		goto out;

	ret = adin1110_reg_read(desc, fifo_fsize_reg, &frame_size);
	if (ret)
		goto out;

	if (frame_size < ADIN1110_FRAME_HEADER_LEN + ADIN1110_FEC_LEN) {
		ret = 0;
		goto out;
	}

	/* The caller's payload holds ADIN1110_ETH_MAX_LEN + FCS: read out and drop */
		if (frame_size - ADIN1110_FRAME_HEADER_LEN > ADIN1110_ETH_MAX_LEN +
			ADIN1110_FCS_LEN + (desc->std_spi.ts_expect ? desc->std_spi.ts_width : 0)) {
		ret = adin1110_drain_frame(desc, fifo_reg, frame_size);
		goto out;
	}

	memset(desc->data, 0, ADIN1110_BUFF_LEN);
	field_offset = adin1110_std_fifo_hdr(desc, desc->data, fifo_reg, false,
					 no_os_field_prep(ADIN1110_FRAME_HDR_PORT, port));
	rounded_len = no_os_align(frame_size, 4);

	/* Can only read multiples of 4 bytes (the last bytes might be 0) */
	xfer_len = rounded_len + field_offset;
	if (xfer_len > ADIN1110_BUFF_LEN) {
		ret = adin1110_drain_frame(desc, fifo_reg, frame_size);
		goto out;
	}

	field_offset += ADIN1110_FRAME_HEADER_LEN;

	/** Burst read the whole frame */
	ret = adin1110_spi_xfer(desc, desc->data, xfer_len);
	if (ret)
		goto out;

	frame_hdr = no_os_get_unaligned_be16(&desc->data[field_offset -
							ADIN1110_FRAME_HEADER_LEN]);
	eth_buff->prio = no_os_field_get(ADIN1110_FRAME_HDR_PRIO, frame_hdr);
	if (no_os_field_get(ADIN1110_FRAME_HDR_TS_PRESENT, frame_hdr)) {
		ts_len = desc->std_spi.ts_width;
		if (!ts_len) {
			ret = 0;
			goto out;
		}
	}

	frame_size -= ADIN1110_FRAME_HEADER_LEN;
	if (frame_size < ts_len + ADIN1110_ETH_HDR_LEN + ADIN1110_FCS_LEN ||
	    frame_size - ts_len > ADIN1110_ETH_MAX_LEN + ADIN1110_FCS_LEN) {
		ret = 0;
		goto out;
	}

	if (ts_len) {
		adin1110_decode_rx_timestamp(eth_buff, &desc->data[field_offset],
					    ts_len, frame_hdr);
		field_offset += ts_len;
		frame_size -= ts_len;
	}

	payload_length = frame_size - ADIN1110_ETH_HDR_LEN;
	if (desc->sw_fcs &&
	    !adin1110_fcs_ok(&desc->data[field_offset], frame_size - ADIN1110_FCS_LEN)) {
		eth_buff->fcs_error = true;
		desc->std_spi.rx_fcs_errors++;
	}

	memcpy((void *)&eth_buff->mac_dest[0], &desc->data[field_offset],
	       ADIN1110_ETH_HDR_LEN);

	if (!eth_buff->fcs_error)
		dynamic_table_learn(desc, eth_buff->mac_source, port);

	field_offset += ADIN1110_ETH_HDR_LEN;
	memcpy(eth_buff->payload, &desc->data[field_offset], payload_length);
	eth_buff->len = frame_size;

	ret = 0;
out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read a frame of one priority. With rx_hi_prio each priority has its
 *        own RX queue; otherwise all frames are low priority ones and
 *        adin1110_read_fifo() is used.
 * @param desc - the device descriptor
 * @param port - the port from which the frame shall be received.
 * @param hp - read a high priority frame
 * @param eth_buff - the frame to be received; ->len is 0 if there is none.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_read_fifo_prio(struct adin1110_desc *desc, uint32_t port, bool hp,
			    struct adin1110_eth_buff *eth_buff)
{
	int ret;

	if (!desc || !eth_buff)
		return -EINVAL;

	if (!desc->rx_hi_prio) {
		if (!hp) {
			ret = adin1110_read_fifo(desc, port, eth_buff);
			adin1110_record_error(desc, ret);
			return ret;
		}

		eth_buff->len = 0;
		return 0;
	}

	if (port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	ret = adin1110_read_fifo_async(desc, port, hp, eth_buff);
	adin1110_record_error(desc, ret);
	adin1110_access_end(desc);

	return ret;
}

/**
 * @brief Set the application callback of an event. TX/RX done and error
 *        events work in both SPI modes. The
 *        link registration enables PHY interrupts on both ADIN2111 ports.
 *        Generic SPI services status through its IRQ dispatcher; OA reports
 *        error snapshots, polls link changes while idle and polls the egress
 *        capture flags after a frame requested a time stamp.
 * @param desc - the device descriptor
 * @param event - the event to report
 * @param cb - the callback, NULL to drop it
 * @param arg - passed to the callback
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_register_callback(struct adin1110_desc *desc,
			       enum adin1110_event event,
			       adin1110_event_cb_t cb, void *arg)
{
	struct adin1110_std_spi *std_spi;
	uint32_t port;
	uint16_t value;
	int ret;

	if (!desc || (unsigned int)event >= ADIN1110_EVT_MAX)
		return -EINVAL;
	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	std_spi = &desc->std_spi;

	if (event == ADIN1110_EVT_TX_DONE || event == ADIN1110_EVT_RX_DONE ||
	    event == ADIN1110_EVT_TX_ERROR || event == ADIN1110_EVT_RX_ERROR) {
		std_spi->cb[event] = cb;
		std_spi->cb_arg[event] = arg;
		ret = 0;
		goto out;
	}

	/* OA reports error snapshots; link changes are polled when its bus is idle. */
	if (!desc->mac_desc) {
		ret = -EINVAL;
		goto out;
	}

	if (!desc->oa_tc6_spi) {
		ret = adin1110_std_spi_bus_wait(desc);
		if (ret)
			goto out;
	}

	if (cb && event == ADIN1110_EVT_LINK_CHANGE && desc->chip_type == ADIN2111) {
		for (port = ADIN2111_PORT_1; port < ADIN2111_PORTS; port++) {
			ret = adin1110_mdio_read_c45(desc, ADIN1110_MDIO_PHY_ID(port),
					ADIN1110_PHY_SUBSYS_MMD,
					ADIN1110_PHY_SUBSYS_IRQ_MASK_REG, &value);
			if (ret)
				goto out;

			value |= ADIN1110_PHY_LINK_STAT_CHNG;
			ret = adin1110_mdio_write_c45(desc, ADIN1110_MDIO_PHY_ID(port),
					ADIN1110_PHY_SUBSYS_MMD,
					ADIN1110_PHY_SUBSYS_IRQ_MASK_REG, value);
			if (ret)
				goto out;
		}
	}
	/* OA leaves TTSCA masked: a capture flag would keep EXST set, it is polled instead */
	if (cb && (event == ADIN1110_EVT_LINK_CHANGE ||
		   (event == ADIN1110_EVT_TIMESTAMP_RDY && !desc->oa_tc6_spi))) {
		ret = adin1110_mac_configure_event_irq(desc->mac_desc,
				event == ADIN1110_EVT_LINK_CHANGE,
				event == ADIN1110_EVT_TIMESTAMP_RDY,
				&std_spi->imask0, &std_spi->imask1);
		if (ret)
			goto out;
	}

	std_spi->cb[event] = cb;
	std_spi->cb_arg[event] = arg;
	if (event == ADIN1110_EVT_LINK_CHANGE)
		std_spi->link_valid = false;

	ret = 0;
out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Forget a CONFIG0.SYNC that a reset just cleared, so the configuration
 *        calls are accepted again until adin1110_sync_config() runs.
 * @param desc - the device descriptor
 */
static void adin1110_config_unsync(struct adin1110_desc *desc)
{
	desc->config_sync = false;
	if (desc->mac_desc)
		desc->mac_desc->config_sync = false;
	/* The reset cleared CONFIG0.FTSE as well: no more RX time stamps */
	desc->std_spi.ts_expect = false;
#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi && desc->oa_desc)
		desc->oa_desc->rx_ts_len = 0;
#endif
}

/**
 * @brief Reset the MAC device.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_mac_reset(struct adin1110_desc *desc)
{
	uint32_t val;
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	ret = adin1110_reg_write(desc, ADIN1110_SOFT_RST_REG, ADIN1110_SWRESET_KEY1);
	if (ret)
		goto out;

	ret = adin1110_reg_write(desc, ADIN1110_SOFT_RST_REG, ADIN1110_SWRESET_KEY2);
	if (ret)
		goto out;

	ret = adin1110_reg_write(desc, ADIN1110_SOFT_RST_REG, ADIN1110_SWRELEASE_KEY1);
	if (ret)
		goto out;

	ret = adin1110_reg_write(desc, ADIN1110_SOFT_RST_REG, ADIN1110_SWRELEASE_KEY2);
	if (ret)
		goto out;

	ret = adin1110_reg_read(desc, ADIN1110_MAC_RST_STATUS_REG, &val);
	if (ret)
		goto out;

	if (!val) {
		ret = -EBUSY;
		goto out;
	}

	/* Reconfigure then call adin1110_sync_config() */
	adin1110_config_unsync(desc);

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Check that the reset completed (STATUS0.RESETC) and clear it. Does
 *        not set CONFIG0.SYNC. The application configures
 *        the device (time stamps, FIFO sizes, cut-through, ...) and then calls
 *        adin1110_sync_config().
 * @param desc - the device descriptor.
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_check_reset(struct adin1110_desc *desc)
{
	uint32_t reg_val;
	int ret;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	/* oa_tc6_init() has already handled RESETC. Its oa_tc6_setup_config0()
	 * programs CPS before setting CONFIG0.SYNC, as required by the datasheet.
	 * The datasheet's MAC initialization sequence also puts cut-through
	 * setup before SYNC. A later adin1110_mac_set_cut_through_mode() call
	 * is therefore out of that order. Clearing the software flags allows
	 * the setter until adin1110_mac_sync_config(); it does not clear SYNC.
	 */
	if (desc->oa_tc6_spi) {
		desc->config_sync = false;
		desc->mac_desc->config_sync = false;
		goto out;
	}

	ret = adin1110_reg_read(desc, ADIN1110_STATUS0_REG, &reg_val);
	if (ret)
		goto out;

	reg_val = no_os_field_get(ADIN1110_RESETC_MASK, reg_val);
	if (!reg_val) {
		ret = -EBUSY;
		goto out;
	}

	/* RESETC is unmasked, clear it so it is not reported as an event */
	ret = adin1110_reg_write(desc, ADIN1110_STATUS0_REG, ADIN1110_RESETC_MASK);
	if (ret)
		goto out;

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Reset the PHY device.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_reset(struct adin1110_desc *desc)
{
	uint32_t phy_id;
	uint32_t expected_id;
	int ret;

	if (!desc)
		return -EINVAL;
	/* The timing values for the reset sequence are spcified in the datasheet */
	if (!desc->reset_gpio)
		return -ENODEV;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	ret = capi_gpio_pin_set_value(desc->reset_gpio, CAPI_GPIO_LOW);
	if (ret)
		goto out;

	no_os_mdelay(10);

	ret = capi_gpio_pin_set_value(desc->reset_gpio, CAPI_GPIO_HIGH);
	if (ret)
		goto out;

	no_os_mdelay(90);

	ret = adin1110_reg_read(desc, ADIN1110_PHY_ID_REG, &phy_id);
	if (ret)
		goto out;

	expected_id = driver_data[desc->chip_type].phy_id;

	if (phy_id != expected_id)
		ret = -EINVAL;

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Assign the ADIN2111 TS_TIMER and TS_CAPT pins (DIGIO_PINMUX of the
 *        port 1 PHY) from the descriptor. Both pins are required on ADIN2111.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin2111_setup_ts_pins(struct adin1110_desc *desc)
{
	uint16_t val;
	int ret;

	if (desc->chip_type != ADIN2111)
		return 0;

	if (desc->ts_timer_pin < ADIN2111_TS_TIMER_MUX_LED_0 ||
	    desc->ts_timer_pin > ADIN2111_TS_TIMER_MUX_NA ||
	    desc->ts_capt_pin < ADIN2111_TS_CAPT_MUX_LED_1 ||
	    desc->ts_capt_pin > ADIN2111_TS_CAPT_MUX_NA)
		return -EINVAL;

	ret = adin1110_mdio_read_c45(desc, ADIN1110_MDIO_PHY_ID(0),
				     ADIN1110_PHY_DIGIO_PINMUX_REG >> 16,
				     ADIN1110_PHY_DIGIO_PINMUX_REG & 0xFFFF, &val);
	if (ret)
		return ret;

	val &= ~(ADIN2111_DIGIO_PINMUX_TS_TIMER_MASK |
		 ADIN2111_DIGIO_PINMUX_TS_CAPT_MASK);

	val |= no_os_field_prep(ADIN2111_DIGIO_PINMUX_TS_TIMER_MASK,
				desc->ts_timer_pin) |
	       no_os_field_prep(ADIN2111_DIGIO_PINMUX_TS_CAPT_MASK,
				desc->ts_capt_pin);

	return adin1110_mdio_write_c45(desc, ADIN1110_MDIO_PHY_ID(0),
				       ADIN1110_PHY_DIGIO_PINMUX_REG >> 16,
				       ADIN1110_PHY_DIGIO_PINMUX_REG & 0xFFFF, val);
}

/**
 * @brief Reset both the MAC and PHY, wait for the device and re-apply the
 *        ADIN2111 TS pin assignment.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_sw_reset(struct adin1110_desc *desc)
{
	int ret = adin1110_reg_write(desc, ADIN1110_RESET_REG, 0x1);

	if (ret)
		return ret;

	/* The MAC reset clears CONFIG0.SYNC too */
	adin1110_config_unsync(desc);

	/* Wait for the MAC and PHY digital interface to initialize */
	no_os_mdelay(90);

	/* The PHY reset cleared DIGIO_PINMUX */
	return adin2111_setup_ts_pins(desc);
}

/**
 * @brief Reset both the MAC and PHY.
 * @param desc - the device descriptor
 * @param state - status (up/down) of the link
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_link_state(struct adin1110_desc *desc, uint32_t *state)
{
	int ret;

	ret = adin1110_reg_read(desc, ADIN1110_STATUS1_REG, state);
	if (ret)
		return ret;

	*state = no_os_field_get(ADIN1110_LINK_STATE_MASK, *state);

	return 0;
}

/**
 * @brief Set a port in promiscuous mode. All MAC filters are dropped.
 * @param desc - the device descriptor
 * @param port - the port for which the mode will be applied
 * @param promisc - either enable or disable the promiscuous mode.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_promisc(struct adin1110_desc *desc, uint32_t port,
			 bool promisc)
{
	uint32_t fwd_mask;

	if (port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	if (!port)
		fwd_mask = ADIN1110_FWD_UNK2HOST_MASK;
	else
		fwd_mask = ADIN2111_P2_FWD_UNK2HOST_MASK;

	return adin1110_reg_update(desc, ADIN1110_CONFIG2_REG, fwd_mask,
				   promisc ? fwd_mask : 0);
}

/**
 * @brief Read a port's promiscuous mode setting.
 * @param desc - the device descriptor
 * @param port - the port to check
 * @param promisc - true if frames with unknown destination go to the host
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_promisc(struct adin1110_desc *desc, uint32_t port,
			 bool *promisc)
{
	uint32_t reg_val;
	int ret;

	if (!desc || !promisc || port >= driver_data[desc->chip_type].num_ports)
		return -EINVAL;

	ret = adin1110_reg_read(desc, ADIN1110_CONFIG2_REG, &reg_val);
	if (ret)
		return ret;

	*promisc = reg_val & (port ? ADIN2111_P2_FWD_UNK2HOST_MASK :
			      ADIN1110_FWD_UNK2HOST_MASK);

	return 0;
}

/**
 * @brief Read a port's MAC RX/TX frame, error and drop counters.
 * @param desc - the device descriptor
 * @param port - the port to read
 * @param stat - the counters
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_stat_counters(struct adin1110_desc *desc, uint32_t port,
			       struct adin1110_mac_stat_counter *stat)
{
	int ret;

	if (!desc || !desc->mac_desc || !stat)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	if (!desc->oa_tc6_spi) {
		ret = adin1110_std_spi_bus_wait(desc);
		if (ret)
			goto out;
	}

	ret = adin1110_mac_get_stat_counters(desc->mac_desc, port, stat);
out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Set CONFIG0.SYNC, telling the MAC its configuration is complete.
 *        Call it after adin1110_init() and the configuration that must come
 *        before SYNC (adin1110_ts_enable(), adin1110_set_fifo_size(),
 *        adin1110_set_cut_through_mode(), ...), and again after a reset.
 *        Generic SPI frames are not sent or received until it is called.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_sync_config(struct adin1110_desc *desc)
{
	int ret;

	if (!desc || !desc->mac_desc)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	if (!desc->oa_tc6_spi) {
		ret = adin1110_std_spi_bus_wait(desc);
		if (ret)
			goto out;
	}

	ret = adin1110_mac_sync_config(desc->mac_desc);
	if (!ret)
		desc->config_sync = true;

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Begin a MAC register access, waiting for any Standard SPI burst to
 *        finish. On success the access must be released with adin1110_access_end().
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_mac_prepare(struct adin1110_desc *desc)
{
	int ret;

	if (!desc || !desc->mac_desc)
		return -EINVAL;

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	if (!desc->oa_tc6_spi) {
		ret = adin1110_std_spi_bus_wait(desc);
		if (ret) {
			adin1110_access_end(desc);
			return ret;
		}
	}

	return 0;
}

/**
 * @brief Set the OPEN Alliance chunk size of the MAC.
 * @param desc - the device descriptor
 * @param cps - the chunk payload size
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_chunk_size(struct adin1110_desc *desc,
		enum adin1110_mac_oa_cps cps)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;

	ret = adin1110_mac_set_chunk_size(desc->mac_desc, cps);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read the OPEN Alliance chunk size of the MAC.
 * @param desc - the device descriptor
 * @param cps - the chunk payload size
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_chunk_size(struct adin1110_desc *desc,
		enum adin1110_mac_oa_cps *cps)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;

	ret = adin1110_mac_get_chunk_size(desc->mac_desc, cps);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Enable or disable cut-through forwarding for TX, RX and, on ADIN2111,
 *        port to port.
 * @param desc - the device descriptor
 * @param tx_cte - cut-through on TX
 * @param rx_cte - cut-through on RX
 * @param p2p_cte - port to port cut-through, ADIN2111 only
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_cut_through_mode(struct adin1110_desc *desc,
		bool tx_cte, bool rx_cte, bool p2p_cte)
{
	int ret;

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_set_cut_through_mode(desc->mac_desc, tx_cte, rx_cte);
	if (!ret && desc->chip_type == ADIN2111) {
		ret = adin1110_reg_update(desc, ADIN1110_CONFIG2_REG,
					  ADIN2111_PORT_CUT_THRU_EN,
					  p2p_cte ? ADIN2111_PORT_CUT_THRU_EN : 0);
	}

	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read the cut-through forwarding settings.
 * @param desc - the device descriptor
 * @param tx_cte - cut-through on TX
 * @param rx_cte - cut-through on RX
 * @param p2p_cte - port to port cut-through, ADIN2111 only
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_cut_through_mode(struct adin1110_desc *desc,
		bool *tx_cte, bool *rx_cte, bool *p2p_cte)
{
	uint32_t value;
	int ret;

	if (!desc || !tx_cte || !rx_cte || (desc->chip_type == ADIN2111 && !p2p_cte))
		return -EINVAL;

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;
    
	if (!tx_cte || !rx_cte || (desc->chip_type == ADIN2111 && !p2p_cte)) {
		ret = -EINVAL;
		goto out;
	}
    
	if (desc->chip_type == ADIN1110) {
		/* Get txcte and rxcte */
		ret = adin1110_mac_get_cut_through_mode(desc->mac_desc, tx_cte, rx_cte);
	} else {
		/* Get txcte and rxcte */
		ret = adin1110_mac_get_cut_through_mode(desc->mac_desc, tx_cte, rx_cte);
		if (ret)
			goto out;

		/* Get p2pcte */
		ret = adin1110_reg_read(desc, ADIN1110_CONFIG2_REG, &value);
		if (ret)
			goto out;

		*p2p_cte = (value & ADIN2111_PORT_CUT_THRU_EN) != 0;

	}

out:
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Set the MAC FIFO sizes. The total must fit in ADIN1110_FIFO_MAX_SIZE_KB.
 * @param desc - the device descriptor
 * @param sizes - the FIFO sizes
 * @return 0 in case of success, -ERANGE if a size or the total is out of range,
 *         negative error code otherwise
 */
int adin1110_set_fifo_size(struct adin1110_desc *desc,
		struct adin1110_mac_fifo_size sizes)
{
	const uint32_t masks[ADIN1110_FIFO_SIZE_FIELD_COUNT] = {
		ADIN1110_FIFO_HTX_SIZE_MASK,
		ADIN1110_FIFO_P1_RX_LO_SIZE_MASK,
		ADIN1110_FIFO_P1_RX_HI_SIZE_MASK,
		ADIN2111_FIFO_P2_RX_LO_SIZE_MASK,
		ADIN2111_FIFO_P2_RX_HI_SIZE_MASK,
		ADIN2111_FIFO_P1_TX_SIZE_MASK,
		ADIN2111_FIFO_P2_TX_SIZE_MASK,
	};
	uint32_t encoded[ADIN1110_FIFO_SIZE_FIELD_COUNT] = {0};
	uint32_t total_size = 0;
	uint32_t value = 0;
	uint32_t index;
	int ret;

	if (!desc || (desc->chip_type != ADIN1110 && desc->chip_type != ADIN2111))
		return -EINVAL;

	if (desc->chip_type == ADIN2111) {
		encoded[0] = sizes.htx_size;
		encoded[1] = sizes.p1_rx_lo_size;
		encoded[2] = sizes.p1_rx_hi_size;
		encoded[3] = sizes.p2_rx_lo_size;
		encoded[4] = sizes.p2_rx_hi_size;
		encoded[5] = sizes.p1_tx_size;
		encoded[6] = sizes.p2_tx_size;
	} else {
		encoded[0] = sizes.tx_size;
		encoded[1] = sizes.rx_lo_size;
		encoded[2] = sizes.rx_hi_size;
	}

	for (index = 0; index < ADIN1110_FIFO_SIZE_FIELD_COUNT; index++) {
		if (encoded[index] > ADIN1110_MAC_HTX_FIFO_SIZE_16K)
			return -ERANGE;
		total_size += ADIN1110_FIFO_SIZE_UNIT_KB * encoded[index];
		value |= no_os_field_prep(masks[index], encoded[index]);
	}

	if (total_size > ADIN1110_FIFO_MAX_SIZE_KB)
		return -ERANGE;

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_set_fifo_size(desc->mac_desc, value);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read the MAC FIFO sizes.
 * @param desc - the device descriptor
 * @param sizes - the FIFO sizes
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_fifo_size(struct adin1110_desc *desc,
		struct adin1110_mac_fifo_size *sizes)
{
	uint32_t value;
	int ret;

	if (!desc || !sizes ||
	    (desc->chip_type != ADIN1110 && desc->chip_type != ADIN2111))
		return -EINVAL;

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_get_fifo_size(desc->mac_desc, &value);
	adin1110_access_end(desc);
	if (ret)
		return ret;

	if (desc->chip_type == ADIN2111) {
		sizes->htx_size = (enum adin1110_mac_htx_fifo_size)
			no_os_field_get(ADIN1110_FIFO_HTX_SIZE_MASK, value);
		sizes->p1_rx_lo_size = (enum adin1110_mac_rx_fifo_size)
			no_os_field_get(ADIN1110_FIFO_P1_RX_LO_SIZE_MASK, value);
		sizes->p1_rx_hi_size = (enum adin1110_mac_rx_fifo_size)
			no_os_field_get(ADIN1110_FIFO_P1_RX_HI_SIZE_MASK, value);
		sizes->p2_rx_lo_size = (enum adin1110_mac_rx_fifo_size)
			no_os_field_get(ADIN2111_FIFO_P2_RX_LO_SIZE_MASK, value);
		sizes->p2_rx_hi_size = (enum adin1110_mac_rx_fifo_size)
			no_os_field_get(ADIN2111_FIFO_P2_RX_HI_SIZE_MASK, value);
		sizes->p1_tx_size = (enum adin1110_mac_ptx_fifo_size)
			no_os_field_get(ADIN2111_FIFO_P1_TX_SIZE_MASK, value);
		sizes->p2_tx_size = (enum adin1110_mac_ptx_fifo_size)
			no_os_field_get(ADIN2111_FIFO_P2_TX_SIZE_MASK, value);
	} else {
		sizes->tx_size = (enum adin1110_mac_htx_fifo_size)
			no_os_field_get(ADIN1110_FIFO_HTX_SIZE_MASK, value);
		sizes->rx_lo_size = (enum adin1110_mac_rx_fifo_size)
			no_os_field_get(ADIN1110_FIFO_P1_RX_LO_SIZE_MASK, value);
		sizes->rx_hi_size = (enum adin1110_mac_rx_fifo_size)
			no_os_field_get(ADIN1110_FIFO_P1_RX_HI_SIZE_MASK, value);
	}
	return 0;
}

/**
 * @brief Clear the MAC FIFOs.
 * @param desc - the device descriptor
 * @param mode - the FIFOs to clear
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_clear_fifo(struct adin1110_desc *desc,
		enum adin1110_mac_fifo_clr_mode mode)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;

	ret = adin1110_mac_clear_fifo(desc->mac_desc, mode);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Enable the RX and TX time stamps in the given format.
 * @param desc - the device descriptor
 * @param format - the time stamp format
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_enable(struct adin1110_desc *desc,
		enum adin1110_mac_ts_format format)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_enable(desc->mac_desc, format);
	if (!ret) {
		/* From now on RX frames carry a time stamp of this width */
		desc->std_spi.ts_expect = format != ADIN1110_MAC_TS_FORMAT_NONE;
		if (desc->std_spi.ts_expect)
			desc->std_spi.ts_width = format == ADIN1110_MAC_TS_FORMAT_64B_1588 ?
						 ADIN1110_RX_TS_MAX_LEN : 4;
#if defined(CONFIG_OA_TC6)
		/* Where oa_tc6 finds the frame for its software FCS check */
		if (desc->oa_tc6_spi)
			desc->oa_desc->rx_ts_len = desc->std_spi.ts_expect ?
						   desc->std_spi.ts_width : 0;
#endif
	}
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Clear the time stamp capture registers.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_clear(struct adin1110_desc *desc)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_clear(desc->mac_desc);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Start the time stamp timer.
 * @param desc - the device descriptor
 * @param config - the timer configuration
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_timer_start(struct adin1110_desc *desc,
		struct adin1110_mac_ts_timer_cfg *config)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_timer_start(desc->mac_desc, config);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Stop the time stamp timer.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_timer_stop(struct adin1110_desc *desc)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_timer_stop(desc->mac_desc);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Set the time stamp timer to an absolute time.
 * @param desc - the device descriptor
 * @param seconds - the seconds part
 * @param nanoseconds - the nanoseconds part
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_set_timer_abs(struct adin1110_desc *desc,
		uint32_t seconds, uint32_t nanoseconds)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_set_timer_abs(desc->mac_desc, seconds, nanoseconds);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Adjust the time stamp timer from a clock sync measurement.
 * @param desc - the device descriptor
 * @param error - the measured clock error
 * @param reference_diff - the reference clock difference
 * @param local_diff - the local clock difference
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_sync_clock(struct adin1110_desc *desc,
		int64_t error, uint64_t reference_diff, uint64_t local_diff)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_sync_clock(desc->mac_desc, error,
			reference_diff, local_diff);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read the external capture time stamp.
 * @param desc - the device descriptor
 * @param timestamp - the time stamp
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_get_ext_capt_timestamp(struct adin1110_desc *desc,
		struct adin1110_mac_ts_timespec *timestamp)
{
	int ret;

	/* The ADIN2111 has no TS_CAPT input */
	if (desc && desc->chip_type != ADIN1110)
		return -ENOTSUP;

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_ts_get_ext_capt_timestamp(desc->mac_desc, timestamp);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Read the egress time stamp of a capture register pair.
 * @param desc - the device descriptor
 * @param capture - the TTSCx register pair
 * @param timestamp - the time stamp
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_get_egress_timestamp(struct adin1110_desc *desc,
		enum adin1110_mac_egress_capture capture,
		struct adin1110_mac_ts_timespec *timestamp)
{
	int ret = adin1110_mac_prepare(desc);

	if (ret)
		return ret;
	ret = adin1110_mac_ts_get_egress_timestamp(desc->mac_desc, capture, timestamp);
	adin1110_access_end(desc);
	return ret;
}

/**
 * @brief Convert a raw time stamp to seconds and nanoseconds.
 * @param low - the low part of the raw time stamp
 * @param high - the high part of the raw time stamp
 * @param format - the time stamp format
 * @param timestamp - the converted time stamp
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_ts_convert(uint32_t low, uint32_t high,
		enum adin1110_mac_ts_format format,
		struct adin1110_mac_ts_timespec *timestamp)
{
	return adin1110_mac_ts_convert(low, high, format, timestamp);
}

/**
 * @brief Subtract two time stamps.
 * @param ts_val_a - the first time stamp
 * @param ts_val_b - the second time stamp
 * @return the difference between the two time stamps
 */
int64_t adin1110_ts_subtract(struct adin1110_mac_ts_timespec *ts_val_a,
		struct adin1110_mac_ts_timespec *ts_val_b)
{
	return adin1110_mac_ts_subtract(ts_val_a, ts_val_b);
}

/**
 * @brief Read the device identification from PHY 1 and the MAC.
 * @param desc - the device descriptor
 * @param dev_id - the identification
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_device_id(struct adin1110_desc *desc,
			   struct adin_device_id *dev_id)
{
	uint32_t phy = ADIN1110_MDIO_PHY_ID(0);
	uint16_t phy_id_upper_word;
	uint16_t val;
	int ret;

	if (!desc || !dev_id)
		return -EINVAL;

	ret = adin1110_mdio_read_c45(desc, phy, 0x1E, ADIN1110_MMD1_DEV_ID1_REG,
				     &phy_id_upper_word);
	if (ret)
		return ret;

	ret = adin1110_mdio_read_c45(desc, phy, 0x1E, ADIN1110_MMD1_DEV_ID2_REG,
				     &val);
	if (ret)
		return ret;
	dev_id->phy_id = no_os_field_prep(NO_OS_GENMASK(31, 16),
					 phy_id_upper_word) |
			 no_os_field_prep(NO_OS_GENMASK(15, 0), val);

	dev_id->oui = no_os_field_get(ADIN1110_PHY_ID_OUI_MASK, dev_id->phy_id);
	dev_id->model_num = no_os_field_get(ADIN1110_PHY_ID_MODEL_MASK,
					    dev_id->phy_id);
	dev_id->rev_num = no_os_field_get(ADIN1110_PHY_ID_REV_MASK, dev_id->phy_id);

	ret = adin1110_mdio_read_c45(desc, phy, 0x1E, ADIN1110_MGMT_PRT_PKG_REG,
				     &val);
	if (ret)
		return ret;
	dev_id->pkg_type = val;

	ret = adin1110_mdio_read_c45(desc, phy, 0x1E, ADIN1110_DIG_REV_REG, &val);
	if (ret)
		return ret;
	dev_id->dig_rev_num = val & 0xFF;

	return adin1110_reg_read(desc, ADIN1110_IDVER_REG, &dev_id->mac_id);
}

/**
 * @brief Store an application pointer in the descriptor.
 * @param desc - the device descriptor
 * @param context - the pointer, NULL to clear it
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_user_context(struct adin1110_desc *desc, void *context)
{
	if (!desc)
		return -EINVAL;

	if (desc->chip_type != ADIN1110)
		return -ENOTSUP;

	desc->user_context = context;

	return 0;
}

/**
 * @brief Get the pointer stored by adin1110_set_user_context().
 * @param desc - the device descriptor
 * @return the pointer, NULL if none was set
 */
void *adin1110_get_user_context(struct adin1110_desc *desc)
{
	return desc ? desc->user_context : NULL;
}

/**
 * @brief Request the datapath service on the next adin1110_poll().
 * @param desc - the device descriptor
 * @return 0 in case of success, -EINVAL if desc is NULL
 */
int adin1110_service_request(struct adin1110_desc *desc)
{
	if (!desc)
		return -EINVAL;

	desc->service_pending = true;
	return 0;
}

/**
 * @brief Run the datapath service if one was requested. Requests made while the
 *        service runs, or during a transfer, are kept pending.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_service_run(struct adin1110_desc *desc)
{
	int ret;

	if (!desc)
		return -EINVAL;
	if (desc->service_active || desc->ongoing_transfer) {
		desc->service_pending = true;
		return 0;
	}
	if (!desc->service_pending)
		return 0;

	desc->service_active = true;
	desc->service_pending = false;
	ret = adin1110_poll(desc);
	if (ret)
		desc->service_pending = true;
	desc->service_active = false;

	return ret;
}

/**
 * @brief Check whether a datapath service request is pending.
 * @param desc - the device descriptor
 * @return true if a service request is pending, false otherwise
 */
bool adin1110_service_pending(struct adin1110_desc *desc)
{
	return desc && desc->service_pending;
}

/**
 * @brief Get the last datapath SPI error kept since the previous call. Covers
 *        errors hit in interrupt context, which no caller got back.
 * @param desc - the device descriptor
 * @return the error code, 0 if none was kept
 */
int adin1110_get_datapath_error(struct adin1110_desc *desc)
{
	uint32_t cnt;

	if (!desc)
		return -EINVAL;

	cnt = desc->datapath_err_cnt;
	if (cnt == desc->datapath_err_seen)
		return 0;

	desc->datapath_err_seen = cnt;
	return desc->datapath_err;
}

/**
 * @brief Set the callbacks used to schedule the datapath service. Both request
 *        and cancel must be set, or pass NULL to clear them.
 * @param desc - the device descriptor
 * @param scheduler - the request and cancel callbacks, NULL to clear
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_service_scheduler(struct adin1110_desc *desc,
		const struct adin1110_service_scheduler *scheduler)
{
	if (!desc)
		return -EINVAL;

	if (!scheduler) {
		desc->service_scheduler = (struct adin1110_service_scheduler) {0};
		return 0;
	}
	if (!scheduler->request || !scheduler->cancel)
		return -EINVAL;

	desc->service_scheduler = *scheduler;
	return 0;
}

/**
 * @brief Set the auto-negotiation advertised TX mode of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param tx_mode - the TX mode to advertise
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_an_adv_tx_mode(struct adin1110_desc *desc, uint32_t port,
			    enum adin1110_phy_an_adv_tx_mode tx_mode)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_an_adv_tx_mode(phy, tx_mode);
}

/**
 * @brief Set the auto-negotiation advertised master/slave configuration.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param ms_cfg - the master/slave configuration to advertise
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_an_adv_mst_slv_cfg(struct adin1110_desc *desc, uint32_t port,
				enum adin1110_phy_an_adv_master_slave_cfg ms_cfg)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_an_adv_mst_slv_cfg(phy, ms_cfg);
}

/**
 * @brief Enable or disable auto-negotiation on a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param enable - true to enable auto-negotiation
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_an_enable(struct adin1110_desc *desc, uint32_t port, bool enable)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_an_enable(phy, enable);
}

/**
 * @brief Put a port's PHY into software power-down.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_enter_software_powerdown(struct adin1110_desc *desc, uint32_t port)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_enter_software_powerdown(phy);
}

/**
 * @brief Take a port's PHY out of software power-down.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_exit_software_powerdown(struct adin1110_desc *desc, uint32_t port)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_exit_software_powerdown(phy);
}

/**
 * @brief Read whether a port's PHY is in software power-down.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param enable - true if the PHY is in software power-down
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_software_powerdown(struct adin1110_desc *desc, uint32_t port,
				    bool *enable)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_get_software_powerdown(phy, enable);
}

/**
 * @brief Read the link status of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param status - the link status
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_link_status(struct adin1110_desc *desc, uint32_t port,
			     enum adin1110_phy_link_status *status)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_get_link_status(phy, status);
}

/**
 * @brief Restart auto-negotiation on a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_renegotiate(struct adin1110_desc *desc, uint32_t port)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_renegotiate(phy);
}

/**
 * @brief Read the auto-negotiation status of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param status - the auto-negotiation status
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_an_status(struct adin1110_desc *desc, uint32_t port,
			   struct adin1110_phy_an_status *status)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_get_an_status(phy, status);
}

/**
 * @brief Reset a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param reset_type - the type of reset
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_reset_phy(struct adin1110_desc *desc, uint32_t port,
		       enum adin1110_phy_reset_type reset_type)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_reset_phy_dev(phy, reset_type);
}

/**
 * @brief Set the loopback mode of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param loopback_mode - the loopback mode
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_loopback_mode(struct adin1110_desc *desc, uint32_t port,
			       enum adin1110_phy_loopback_mode loopback_mode)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_set_loopback_mode(phy, loopback_mode);
}

/**
 * @brief Set the test mode of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param test_mode - the test mode
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_set_test_mode(struct adin1110_desc *desc, uint32_t port,
			   enum adin1110_phy_test_mode test_mode)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_set_test_mode(phy, test_mode);
}

/**
 * @brief Enable or disable a PHY LED.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param led_sel - the LED to control
 * @param enable - true to enable the LED
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_led_en(struct adin1110_desc *desc, uint32_t port,
		    enum adin1110_phy_led_port led_sel, bool enable)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_led_en(phy, led_sel, enable);
}

/**
 * @brief Set the blink on and off times of a PHY LED.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param led_sel - the LED to configure
 * @param blink_on - the on time
 * @param blink_off - the off time
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_led_blink_time(struct adin1110_desc *desc, uint32_t port,
			    enum adin1110_phy_led_port led_sel,
			    uint32_t blink_on, uint32_t blink_off)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_led_blink_time(phy, led_sel, blink_on, blink_off);
}

/**
 * @brief Read the capabilities of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param capabilities - the capabilities bitmask
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_capabilities(struct adin1110_desc *desc, uint32_t port,
			      uint16_t *capabilities)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_get_capabilities(phy, capabilities);
}

/**
 * @brief Read the MSE link quality of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param mse_link_quality - the MSE link quality
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_get_mse_link_quality(struct adin1110_desc *desc, uint32_t port,
				  struct adin1110_phy_mse_link_quality *mse_link_quality)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_get_mse_link_quality(phy, mse_link_quality);
}

/**
 * @brief Enable or disable the frame generator of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param enable - true to enable the frame generator
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_en(struct adin1110_desc *desc, uint32_t port, bool enable)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_en(phy, enable);
}

/**
 * @brief Set the frame generator mode of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param mode - the frame generator mode
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_set_mode(struct adin1110_desc *desc, uint32_t port,
				enum adin1110_phy_frame_gen_mode mode)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;
    
	if (mode < ADIN1110_PHY_FRAME_GEN_MODE_BURST || 
		mode > ADIN1110_PHY_FRAME_GEN_MODE_CONT)
        	return -EINVAL;
    
	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_set_mode(phy, mode);
}

/**
 * @brief Set the number of frames the frame generator sends.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param frame_cnt - the number of frames
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_set_frame_cnt(struct adin1110_desc *desc, uint32_t port,
				     uint32_t frame_cnt)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_set_frame_cnt(phy, frame_cnt);
}

/**
 * @brief Set the payload of the frames the frame generator sends.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param payload - the payload pattern
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_set_frame_payload(struct adin1110_desc *desc,
					 uint32_t port,
					 enum adin1110_phy_frame_gen_payload payload)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;
    
	if (payload < ADIN1110_PHY_FRAME_GEN_PAYLOAD_NONE ||
		payload > ADIN1110_PHY_FRAME_GEN_PAYLOAD_DECR)
		return -EINVAL;
    
	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_set_frame_payload(phy, payload);
}

/**
 * @brief Set the length of the frames the frame generator sends.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param frame_len - the frame length
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_set_frame_len(struct adin1110_desc *desc, uint32_t port,
				     uint16_t frame_len)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;
    
	if (frame_len < ADIN1110_ETH_MIN_LEN ||
		frame_len > ADIN1110_ETH_MAX_LEN)
		return -EINVAL;
    
	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_set_frame_len(phy, frame_len);
}

/**
 * @brief Set the inter-frame gap of the frame generator.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param ifg_len - the inter-frame gap length
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_set_ifg_len(struct adin1110_desc *desc, uint32_t port,
				   uint16_t ifg_len)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_set_ifg_len(phy, ifg_len);
}

/**
 * @brief Restart the frame generator of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_restart(struct adin1110_desc *desc, uint32_t port)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_restart(phy);
}

/**
 * @brief Read whether the frame generator has finished.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param fg_done - true if the frame generator is done
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_gen_done(struct adin1110_desc *desc, uint32_t port,
			    bool *fg_done)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_gen_done(phy, fg_done);
}

/**
 * @brief Enable or disable the frame checker of a port's PHY.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param enable - true to enable the frame checker
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_chk_en(struct adin1110_desc *desc, uint32_t port, bool enable)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_chk_en(phy, enable);
}

/**
 * @brief Select the source the frame checker counts frames from.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param source - the frame checker source
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_chk_source_select(struct adin1110_desc *desc, uint32_t port,
				     enum adin1110_phy_frame_chk_source source)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS) ||
		(source != ADIN1110_PHY_FRAME_CHK_SOURCE_PHY &&
		source != ADIN1110_PHY_FRAME_CHK_SOURCE_MAC))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_chk_source_select(phy, source);
}

/**
 * @brief Read the frame count of the frame checker.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param cnt - the frame count
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_chk_read_frame_cnt(struct adin1110_desc *desc, uint32_t port,
				      uint32_t *cnt)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_chk_read_frame_cnt(phy, cnt);
}

/**
 * @brief Read the RX error count of the frame checker.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param cnt - the RX error count
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_chk_read_rx_err_cnt(struct adin1110_desc *desc, uint32_t port,
				       uint16_t *cnt)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_chk_read_rx_err_cnt(phy, cnt);
}

/**
 * @brief Read the error counters of the frame checker.
 * @param desc - the device descriptor
 * @param port - the port (ADIN2111 only, ADIN1110 uses its single port)
 * @param cnt - the error counters
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_frame_chk_read_error_cnt(struct adin1110_desc *desc, uint32_t port,
				      struct adin1110_phy_frame_chk_error_counters *cnt)
{
	struct adin1110_phy_desc *phy;

	if (!desc || (desc->chip_type == ADIN2111 && port >= ADIN2111_PORTS))
		return -EINVAL;

	phy = desc->phy_desc[desc->chip_type == ADIN1110 ? ADIN2111_PORT_1 : port];
	if (!phy)
		return -EINVAL;

	return adin1110_phy_frame_chk_read_error_cnt(phy, cnt);
}

/**
 * @brief MDIO read for the PHY driver. reg_addr carries the MMD in bits 20:16.
 * @param ctx - the device descriptor
 * @param hw_addr - the PHY address
 * @param reg_addr - the MMD and register address
 * @param data - the value read
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_phy_mdio_read(void *ctx, uint8_t hw_addr, uint32_t reg_addr,
				  uint16_t *data)
{
	return adin1110_mdio_read_c45(ctx, hw_addr, reg_addr >> 16,
				      reg_addr & 0xFFFF, data);
}

/**
 * @brief ADIN2111: forward unknown-destination frames from a port to the other port.
 * @param desc - the device descriptor
 * @param port - the source port
 * @param enable - true to forward, false to drop
 * @return 0 in case of success, negative error code otherwise
 */
int adin2111_set_port_forward_mode(struct adin1110_desc *desc,
				 enum adin2111_port port, bool enable)
{
	struct adin1110_mac_forward_mode mode = {0};
	uint32_t mask;
	int ret;

	if (!desc || (port != ADIN2111_PORT_1 && port != ADIN2111_PORT_2))
		return -EINVAL;

	if (desc->chip_type != ADIN2111)
		return -ENOTSUP;

	if (port == ADIN2111_PORT_1) {
		mode.P1_FWD_UNK_TO_P2 = enable;
		mask = ADIN2111_P1_FWD_UNK2P2_MASK;
	} else {
		mode.P2_FWD_UNK_TO_P1 = enable;
		mask = ADIN2111_P2_FWD_UNK2P1_MASK;
	}

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_set_forward_mode(desc->mac_desc, mode, mask);
	adin1110_access_end(desc);

	return ret;
}

/**
 * @brief ADIN2111: read whether unknown-destination frames are forwarded from a port.
 * @param desc - the device descriptor
 * @param port - the source port
 * @param enable - the forwarding state
 * @return 0 in case of success, negative error code otherwise
 */
int adin2111_get_port_forward_mode(struct adin1110_desc *desc,
				 enum adin2111_port port, bool *enable)
{
	struct adin1110_mac_forward_mode mode = {0};
	int ret;

	if (!desc || !enable || (port != ADIN2111_PORT_1 && port != ADIN2111_PORT_2))
		return -EINVAL;

	if (desc->chip_type != ADIN2111)
		return -ENOTSUP;

	ret = adin1110_mac_prepare(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_get_forward_mode(desc->mac_desc, &mode);
	adin1110_access_end(desc);
	if (ret)
		return ret;

	*enable = port == ADIN2111_PORT_1 ? mode.P1_FWD_UNK_TO_P2 :
		mode.P2_FWD_UNK_TO_P1;

	return 0;
}

/**
 * @brief ADIN2111 flood in OA mode: one oa_tc6 frame per port. Only the
 *        port 2 copy reports TX done, so the frame gets a single one.
 * @param desc - the device descriptor
 * @param eth_buff - the frame to be transmitted.
 * @param egress_capt - TTSCx register pair for the egress time stamp
 * @return 0 in case of success, -ENOBUFS if both copies do not fit, negative
 *         error code otherwise
 */
#if defined(CONFIG_OA_TC6)
static int adin2111_oa_flood(struct adin1110_desc *desc,
			     struct adin1110_eth_buff *eth_buff,
			     enum adin1110_mac_egress_capture egress_capt)
{
	struct oa_tc6_queue *q = &desc->oa_desc->tx_q[0];
	uint32_t head = desc->oa_tx_q.head;
	int ret;

	/* Both copies or none, so a retry does not send port 1 twice */
	if (adin1110_queue_available(&desc->oa_tx_q) < 2 ||
	    q->pool_size - q->count < 2)
		return -ENOBUFS;

	ret = adin1110_oa_write_frame(desc, 0, eth_buff, egress_capt, false);
	/* A poll that failed after queuing the frame is retried by the next poll */
	if (ret && desc->oa_tx_q.head == head)
		return ret;

	return adin1110_oa_write_frame(desc, 1, eth_buff, egress_capt, true);
}
#endif

/**
 * @brief ADIN2111 flood in blocking Generic SPI mode: the frame is written
 *        to each port's TX FIFO in turn.
 * @param desc - the device descriptor
 * @param eth_buff - the frame to be transmitted.
 * @param egress_capt - TTSCx register pair for the egress time stamp
 * @return 0 in case of success, -ENOBUFS if both copies do not fit, negative
 *         error code otherwise
 */
static int adin2111_std_spi_flood(struct adin1110_desc *desc,
				  struct adin1110_eth_buff *eth_buff,
				  enum adin1110_mac_egress_capture egress_capt)
{
	uint32_t padded_len;
	uint32_t tx_space;
	int ret;

	/* Same length as adin1110_write_fifo_egress() writes */
	padded_len = adin1110_tx_fsize(desc, eth_buff->len);

	ret = adin1110_reg_read(desc, ADIN1110_TX_SPACE_REG, &tx_space);
	if (ret)
		return ret;

	/* Both copies or none, so a retry does not send port 1 twice */
	if (tx_space < 2 * ADIN1110_FRAME_HEADER_LEN ||
	    padded_len > tx_space - 2 * ADIN1110_FRAME_HEADER_LEN)
		return -ENOBUFS;

	ret = adin1110_write_fifo_egress(desc, 0, eth_buff, egress_capt);
	if (ret)
		return ret;

	return adin1110_write_fifo_egress(desc, 1, eth_buff, egress_capt);
}

/**
 * @brief ADIN2111: send a frame to one port, the port its destination MAC was
 *        last received on, or both, in any SPI mode. A flooded frame is
 *        reported by a single TX done: in Generic SPI async mode the same
 *        TX frame is written to port 1, then port 2, in OA mode as two oa_tc6
 *        frames of which only the second reports.
 * @param desc - the device descriptor
 * @param port - the destination port(s). AUTO floods multicast frames and
 *              unknown destinations.
 * @param eth_buff - the frame to be transmitted.
 * @param egress_capt - TTSCx register pair, ADIN1110_MAC_EGRESS_CAPTURE_NONE
 *                      for none
 * @return 0 in case of success, -ENOBUFS if the TX queue or FIFO lacks space
 *         for the frame (or both copies of a flooded one), negative error
 *         code otherwise
 */
int adin2111_submit_tx_frame(struct adin1110_desc *desc,
			     enum adin2111_tx_port port,
			     struct adin1110_eth_buff *eth_buff,
			     enum adin1110_mac_egress_capture egress_capt)
{
	uint32_t dest_port = 0;
	bool flood = false;
	int ret;

	if (!desc || !eth_buff || port > ADIN2111_TX_PORT_FLOOD ||
	    egress_capt > ADIN1110_MAC_EGRESS_CAPTURE_C)
		return -EINVAL;

	if (desc->chip_type != ADIN2111)
		return -ENOTSUP;

	if (port == ADIN2111_TX_PORT_1 || port == ADIN2111_TX_PORT_2){
		dest_port = port;
	} else if (port == ADIN2111_TX_PORT_FLOOD || (eth_buff->mac_dest[0] & 1) ||
		 adin2111_fwd_lookup(desc, eth_buff->mac_dest, &dest_port)) {
		flood = true;	
	}

	ret = adin1110_access_begin(desc);
	if (ret)
		return ret;

	if (!desc->oa_tc6_spi && desc->std_spi_async)
		ret = adin1110_std_spi_write_fifo_async(desc, dest_port, eth_buff,
							egress_capt, flood);
	else if (!flood)
		ret = adin1110_write_fifo_egress(desc, dest_port, eth_buff, egress_capt);
#if defined(CONFIG_OA_TC6)
	else if (desc->oa_tc6_spi)
		ret = adin2111_oa_flood(desc, eth_buff, egress_capt);
#endif
	else
		ret = adin2111_std_spi_flood(desc, eth_buff, egress_capt);

	adin1110_record_error(desc, ret);
	adin1110_access_end(desc);

	return ret;
}

/**
 * @brief MDIO write for the PHY driver. reg_addr carries the MMD in bits 20:16.
 * @param ctx - the device descriptor
 * @param hw_addr - the PHY address
 * @param reg_addr - the MMD and register address
 * @param data - the value to write
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_phy_mdio_write(void *ctx, uint8_t hw_addr, uint32_t reg_addr,
				   uint16_t data)
{
	return adin1110_mdio_write_c45(ctx, hw_addr, reg_addr >> 16,
				       reg_addr & 0xFFFF, data);
}

/**
 * @brief Initialize the PHY driver of each port and start auto-negotiation.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_setup_phy(struct adin1110_desc *desc)
{
	struct adin1110_phy_init_param param = {
		.read_fn = adin1110_phy_mdio_read,
		.write_fn = adin1110_phy_mdio_write,
		.adin_device = desc,
		.enable_irq = false,
	};
	uint32_t port;
	int ret;

	for (port = 0; port < driver_data[desc->chip_type].num_ports; port++) {
		param.phy_addr = ADIN1110_MDIO_PHY_ID(port);
		ret = adin1110_phy_init(&desc->phy_desc[port], &param);
		if (ret)
			return ret;

		/* adin1110_phy_init() leaves the PHY in software power-down */
		ret = adin1110_phy_exit_software_powerdown(desc->phy_desc[port]);
		if (ret)
			return ret;
	}

	return 0;
}

/**
 * @brief Enable CRC, interrupts and a MAC filter for the MAC device.
 * @param desc - the device descriptor
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_setup_mac(struct adin1110_desc *desc)
{
	int ret;
	uint32_t reg_val;

	/* CONFIG2 resets with CRC_APPEND 0: the MAC appends the TX FCS unless the host does */
	ret = adin1110_reg_update(desc, ADIN1110_CONFIG2_REG, ADIN1110_CRC_APPEND,
				  desc->sw_fcs ? 0 : ADIN1110_CRC_APPEND);
	if (ret)
		return ret;

	if (!desc->oa_tc6_spi) {
		ret = adin1110_reg_update(desc, ADIN1110_CONFIG1_REG, ADIN1110_TXFCSVE,
					  desc->sw_fcs ? ADIN1110_TXFCSVE : 0);
		if (ret)
			return ret;
	}

	/*
	 * TX_RDY and RX_RDY are level bits: in OA mode credits come from the
	 * data footers, and leaving them unmasked keeps EXST set on every chunk.
	 */
	if (desc->oa_tc6_spi) {
		reg_val = ADIN1110_SPI_ERR_IRQ;

		ret = adin1110_reg_update(desc, ADIN1110_IMASK0_REG,
					  ADIN1110_PHYINT_IRQ, ADIN1110_PHYINT_IRQ);
		if (ret)
			return ret;
	} else {
		/*
		 * MAC errors, reset complete and the PHY interrupts are reported.
		 * TX_RDY (TX frame done) re-runs a TX that found no TX_SPACE.
		 */
		desc->std_spi.imask0 = ~(ADIN1110_STATUS0_ERR_MASK |
					 ADIN1110_STATUS0_PHYINT);
		ret = adin1110_reg_write(desc, ADIN1110_IMASK0_REG,
					 desc->std_spi.imask0);
		if (ret)
			return ret;

		reg_val = ADIN1110_TX_RDY_IRQ | ADIN1110_RX_RDY_IRQ |
			  ADIN1110_SPI_ERR_IRQ | ADIN1110_RX_IFG_ERR |
			  ADIN1110_RX_ECC_ERR | ADIN1110_TX_ECC_ERR;
		if (desc->chip_type == ADIN2111)
			reg_val |= ADIN2111_RX_RDY_IRQ | ADIN2111_P2_PHYINT |
				   ADIN2111_P2_RX_IFG_ERR | ADIN2111_P2_TXFCSE;
		desc->std_spi.imask1 = ~reg_val;
	}

	ret = adin1110_reg_write(desc, ADIN1110_IMASK1_REG, ~reg_val);
	if (ret)
		return ret;

	return adin1110_set_mac_addr(desc, desc->mac_address);
}

/**
 * @brief Initialize the device
 * @param desc - the device descriptor to be initialized
 * @param param - the device's parameter
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_init(struct adin1110_desc **desc,
		  struct adin1110_init_param *param)
{
#if defined(CONFIG_OA_TC6)
	struct oa_tc6_init_param oa_param = {0};
#endif
	struct adin1110_desc *descriptor;
	int ret;

	descriptor = capi_calloc(1, param->oa_tc6_spi ? sizeof(*descriptor) :
				 sizeof(struct adin1110_std_spi_device));
	if (!descriptor)
		return -ENOMEM;

	descriptor->reset_gpio = param->reset_gpio;
	descriptor->int_gpio = param->int_gpio;

	if (descriptor->reset_gpio) {
		ret = capi_gpio_pin_set_direction(descriptor->reset_gpio,
						  CAPI_GPIO_OUTPUT);
		if (ret)
			goto free_desc;

		ret = capi_gpio_pin_set_value(descriptor->reset_gpio, CAPI_GPIO_LOW);
		if (ret)
			goto free_desc;

		/*
		 * Minimum required time for the reset GPIO to be in the low state
		 * in order to reset the ADIN1110.
		 */
		no_os_mdelay(10);

		ret = capi_gpio_pin_set_value(descriptor->reset_gpio, CAPI_GPIO_HIGH);
		if (ret)
			goto free_desc;

		/* Wait for the MAC and PHY digital interface to intialize after reset */
		no_os_mdelay(90);
	}

	descriptor->comm_desc = param->comm_desc;

	no_os_crc8_populate_msb(_crc_table, ADIN1110_CRC_POLYNOMIAL);
	memcpy(descriptor->mac_address, param->mac_address, ADIN1110_ETH_ALEN);
	descriptor->chip_type = param->chip_type;
	descriptor->append_crc = param->append_crc;
	descriptor->oa_tc6_spi = param->oa_tc6_spi;

	/* oa_tc6_init() soft resets the MAC-PHY over OA SPI */
	if (!descriptor->reset_gpio && !descriptor->oa_tc6_spi) {
		ret = adin1110_sw_reset(descriptor);
		if (ret)
			goto free_rst_gpio;
	}

	descriptor->oa_tc6_async = param->oa_tc6_async;
	descriptor->std_spi_async = param->std_spi_async;
	descriptor->sw_fcs = param->sw_fcs;
	/* OA SPI processes frames as they come, whatever their RX FIFO */
	descriptor->rx_hi_prio = param->rx_hi_prio && !param->oa_tc6_spi &&
				 param->std_spi_async;

	if (descriptor->oa_tc6_spi) {
#if defined(CONFIG_OA_TC6)
		descriptor->oa_desc = capi_calloc(1, sizeof(*descriptor->oa_desc));
		descriptor->oa_tx_pool = capi_calloc(ADIN1110_OA_TX_BUFF_NUM,
						      sizeof(*descriptor->oa_tx_pool));
		descriptor->oa_rx_pool = capi_calloc(ADIN1110_OA_RX_BUFF_NUM,
						      sizeof(*descriptor->oa_rx_pool));
		descriptor->oa_tx_report = capi_calloc(1,
							sizeof(*descriptor->oa_tx_report));
		if (!descriptor->oa_desc || !descriptor->oa_tx_pool ||
		    !descriptor->oa_rx_pool || !descriptor->oa_tx_report) {
			ret = -ENOMEM;
			goto free_oa_mem;
		}

		oa_param.comm_desc = param->comm_desc;
		oa_param.async_mode = param->oa_tc6_async;
		oa_param.tx_pool = descriptor->oa_tx_pool;
		oa_param.tx_pool_size = ADIN1110_OA_TX_BUFF_NUM;
		oa_param.rx_pool = descriptor->oa_rx_pool;
		oa_param.rx_pool_size = ADIN1110_OA_RX_BUFF_NUM;
		oa_param.sw_fcs = param->sw_fcs;
		ret = adin1110_queue_init(&descriptor->oa_tx_q, descriptor->oa_tx_buf,
					  sizeof(descriptor->oa_tx_buf[0]),
					  ADIN1110_OA_TX_BUFF_NUM);
		if (ret)
			goto free_oa_mem;

		ret = oa_tc6_init(descriptor->oa_desc, &oa_param);
		if (ret)
			goto free_oa_mem;

		oa_tc6_register_callback(descriptor->oa_desc, adin1110_oa_event_cb,
					 descriptor);
#else
		ret = -ENOTSUP;
		goto free_rst_gpio;
#endif
	} else {
		struct adin1110_std_spi *std_spi_desc = &descriptor->std_spi;
		struct adin1110_std_spi_device *std_spi_dev =
			(struct adin1110_std_spi_device *)descriptor;
		uint32_t port;

		ret = adin1110_queue_init(&std_spi_desc->tx_pending_q,
					  std_spi_dev->tx_pending_entries,
					  sizeof(std_spi_dev->tx_pending_entries[0]),
					  ADIN1110_TX_QUEUE_LEN);
		if (!ret)
			ret = adin1110_queue_init(&std_spi_desc->rx_empty_q,
						  std_spi_dev->rx_empty_entries,
						  sizeof(std_spi_dev->rx_empty_entries[0]),
						  ADIN1110_RX_QUEUE_LEN);
		if (!ret)
			ret = adin1110_queue_init(&std_spi_desc->rx_hp_empty_q,
						  std_spi_dev->rx_hp_empty_entries,
						  sizeof(std_spi_dev->rx_hp_empty_entries[0]),
						  ADIN1110_RX_HP_QUEUE_LEN);
		if (!ret)
			ret = adin1110_queue_init(&std_spi_desc->tx_available_q,
						  std_spi_dev->tx_available_entries,
						  sizeof(std_spi_dev->tx_available_entries[0]),
						  ADIN1110_TX_QUEUE_LEN);
		for (port = 0; port < ADIN2111_PORTS && !ret; port++) {
			ret = adin1110_queue_init(&std_spi_desc->rx_received_q[port],
						  std_spi_dev->rx_received_entries[port],
						  sizeof(std_spi_dev->rx_received_entries[port][0]),
						  ADIN1110_RX_QUEUE_LEN);
			if (!ret)
				ret = adin1110_queue_init(&std_spi_desc->rx_hp_received_q[port],
							  std_spi_dev->rx_hp_received_entries[port],
							  sizeof(std_spi_dev->rx_hp_received_entries[port][0]),
							  ADIN1110_RX_HP_QUEUE_LEN);
		}
		if (ret)
			goto free_rst_gpio;

		descriptor->data = capi_calloc(ADIN1110_BUFF_LEN,
						sizeof(*descriptor->data));
		if (!descriptor->data) {
			ret = -ENOMEM;
			goto free_rst_gpio;
		}

		if (descriptor->std_spi_async) {
			ret = adin1110_tx_frames_init(descriptor);
			if (ret)
				goto free_oa;

			ret = adin1110_rx_frames_init(descriptor);
			if (ret)
				goto free_oa;
		}

		adin1110_std_spi_init(descriptor);
	}

	{
		struct adin1110_mac_init_param mac_param = {
			.device_type = descriptor->chip_type == ADIN2111 ?
				ADIN2111_DEV : ADIN1110_DEV,
			.comm_desc = descriptor->comm_desc,
			.oa_desc = descriptor->oa_desc,
			.is_oa_spi_enabled = descriptor->oa_tc6_spi,
			.append_crc = descriptor->append_crc,
		};

		ret = adin1110_mac_init(&descriptor->mac_desc, &mac_param);
		if (ret)
			goto free_oa;
	}

	ret = adin1110_setup_mac(descriptor);
	if (ret)
		goto free_oa;

	ret = adin1110_setup_phy(descriptor);
	if (ret)
		goto free_oa;

	descriptor->ts_timer_pin = param->ts_timer_pin;
	descriptor->ts_capt_pin = param->ts_capt_pin;
	ret = adin2111_setup_ts_pins(descriptor);
	if (ret)
		goto free_oa;

	ret = adin1110_check_reset(descriptor);
	if (ret)
		goto free_oa;

	*desc = descriptor;

	return 0;

free_oa:
	capi_free(descriptor->rx_frames);
	capi_free(descriptor->tx_frames);
	capi_free(descriptor->data);
#if defined(CONFIG_OA_TC6)
	if (descriptor->oa_tc6_spi)
		oa_tc6_remove(descriptor->oa_desc);
free_oa_mem:
	capi_free(descriptor->oa_rx_pool);
	capi_free(descriptor->oa_tx_pool);
	capi_free(descriptor->oa_tx_report);
	capi_free(descriptor->oa_desc);
#endif
free_rst_gpio:
free_desc:
	for (uint32_t port = 0; port < ADIN2111_PORTS; port++)
		if (descriptor->phy_desc[port])
			adin1110_phy_remove(descriptor->phy_desc[port]);
	if (descriptor->mac_desc)
		adin1110_mac_remove(descriptor->mac_desc);
	capi_free(descriptor);

	return ret;
}

/**
 * @brief Free a device descriptor
 * @param desc - the device descriptor to be removed.
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_remove(struct adin1110_desc *desc)
{
	if (!desc)
		return -EINVAL;

	capi_free(desc->data);
#if defined(CONFIG_OA_TC6)
	if (desc->oa_tc6_spi)
		oa_tc6_remove(desc->oa_desc);
	capi_free(desc->oa_desc);
#endif
	if (!desc->oa_tc6_spi && desc->std_spi.dma) {
		if (desc->std_spi.xfer != ADIN1110_STD_SPI_XFER_NONE &&
		    !desc->std_spi.xfer_done)
			capi_spi_abort_async(desc->comm_desc);
		capi_spi_register_callback(desc->comm_desc->controller, NULL, NULL);
	}
	capi_free(desc->rx_frames);
	capi_free(desc->tx_frames);
	capi_free(desc->oa_rx_pool);
	capi_free(desc->oa_tx_report);
	capi_free(desc->oa_tx_pool);
	for (uint32_t port = 0; port < ADIN2111_PORTS; port++)
		if (desc->phy_desc[port])
			adin1110_phy_remove(desc->phy_desc[port]);
	if (desc->mac_desc)
		adin1110_mac_remove(desc->mac_desc);
	capi_free(desc);

	return 0;
}