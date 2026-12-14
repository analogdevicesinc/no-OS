/***************************************************************************//**
 *   @file   adin1110_mac.c
 *   @brief  Source file of the ADIN1110 MAC module.
 *   @author Christine Joy Murillo (christinejoy.murillo@analog.com)
********************************************************************************
 * Copyright 2023(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "adin1110_mac.h"
#include "capi_alloc.h"
#include "no_os_crc8.h"
#include "no_os_util.h"
#include <errno.h>
#include <limits.h>
#include <stddef.h>

#if defined(CONFIG_OA_TC6)
#include "oa_tc6.h"
#endif

#define MAC_CONFIG0 0x004
#define MAC_CONFIG2 0x006
#define MAC_IMASK0 0x00C
#define MAC_IMASK1 0x00D
#define MAC_LINK_CHANGE_MASK NO_OS_BIT(1)
#define MAC_PHY_IRQ_MASK NO_OS_BIT(7)
#define MAC_P2_PHY_IRQ_MASK NO_OS_BIT(19)
#define MAC_P1_TIMESTAMP_MASK NO_OS_GENMASK(10, 8)
#define MAC_P2_TIMESTAMP_MASK NO_OS_GENMASK(22, 20)
#define MAC_TTSCAH 0x010
#define MAC_TTSCAL 0x011
#define MAC_TTSCBH 0x012
#define MAC_TTSCBL 0x013
#define MAC_TTSCCH 0x014
#define MAC_TTSCCL 0x015
#define MAC_FIFO_CLR 0x036
#define MAC_FIFO_SIZE 0x03E
#define MAC_TS_ADDEND 0x080
#define MAC_TS_SEC_CNT 0x082
#define MAC_TS_NS_CNT 0x083
#define MAC_TS_CFG 0x084
#define MAC_TS_TIMER_HI 0x085
#define MAC_TS_TIMER_LO 0x086
#define MAC_TS_TIMER_QE 0x087
#define MAC_TS_TIMER_START 0x088
#define MAC_TS_EXT_LO 0x089
#define MAC_TS_EXT_HI 0x08A
#define MAC_TS_FREE_CAPT 0x08B
#define MAC_CPS_MASK 0x7u
#define MAC_FTSS NO_OS_BIT(6)
#define MAC_FTSE NO_OS_BIT(7)
#define MAC_RXCTE NO_OS_BIT(8)
#define MAC_TXCTE NO_OS_BIT(9)
#define MAC_SYNC NO_OS_BIT(15)
#define MAC_TS_EN NO_OS_BIT(0)
#define MAC_TS_CLR NO_OS_BIT(1)
#define MAC_TS_IDLE NO_OS_BIT(2)
#define MAC_TS_STOP NO_OS_BIT(3)
#define MAC_TS_FREE NO_OS_BIT(4)
#define MAC_NS_PER_SEC 1000000000ULL
#define MAC_TS_NS_MASK 0x3FFFFFFFu
#define MAC_TS_1588_SEC_MASK 0xC0000000u
#define MAC_TS_1588_SEC_POS 30u
#define MAC_TS_FREE_CNT_LSB_IN_NS (100.0 / 12.0)
#define MAC_TS_MIN_NS 16u
#define MAC_TS_QE_MASK 0xFu
#define MAC_STAT_BASE 0x0A0
#define MAC_STAT_PORT2_OFFSET 0x30
#define MAC_STAT_COUNT 14u

int adin1110_mac_init(struct adin1110_mac_desc **desc,
		const struct adin1110_mac_init_param *param)
{
	struct adin1110_mac_desc *descriptor;

	if (!desc || !param ||
	    (param->device_type != ADIN1110_DEV &&
	     param->device_type != ADIN2111_DEV) ||
	    (param->is_oa_spi_enabled ? !param->oa_desc : !param->comm_desc))
		return -EINVAL;

	descriptor = capi_calloc(1, sizeof(*descriptor));
	if (!descriptor)
		return -ENOMEM;

	descriptor->device_type = param->device_type;
	descriptor->comm_desc = param->comm_desc;
	descriptor->oa_desc = param->oa_desc;
	descriptor->is_oa_spi_enabled = param->is_oa_spi_enabled;
	descriptor->append_crc = param->append_crc;
	descriptor->config_sync = false;
	descriptor->timestamp_format = ADIN1110_MAC_TS_FORMAT_NONE;
	*desc = descriptor;

	return 0;
}

int adin1110_mac_remove(struct adin1110_mac_desc *desc)
{
	if (!desc)
		return -EINVAL;

	capi_free(desc);
	return 0;
}

/**
 * @brief Read consecutive MAC registers in one SPI or OA transaction.
 * @param desc - the MAC descriptor
 * @param address - the first register address
 * @param values - the register values read
 * @param count - the number of registers, at most MAC_STAT_COUNT
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_mac_read_reg_burst(struct adin1110_mac_desc *desc,
		uint16_t address, uint32_t *values, uint32_t count)
{
	uint8_t buffer[4 + MAC_STAT_COUNT * 5] = {0};
	uint8_t table[256];
	uint32_t header;
	uint32_t bytes_per_register;
	uint32_t index;
	uint8_t *word;
	struct capi_spi_transfer transfer = {0};
	int ret;

	if (!desc || !values || !count || count > MAC_STAT_COUNT)
		return -EINVAL;

	if (desc->is_oa_spi_enabled) {
#if defined(CONFIG_OA_TC6)
		if (!desc->oa_desc)
			return -EINVAL;
		return oa_tc6_reg_read_multiple(desc->oa_desc,
				OA_MMS_REG(address >= 0x30 ? 1 : 0, address), values, count);
#else
		return -ENOTSUP;
#endif
	}

	if (!desc->comm_desc || address > 0x1FFF)
		return -EINVAL;

	header = desc->append_crc ? 4 : 3;
	bytes_per_register = desc->append_crc ? 5 : 4;

	no_os_put_unaligned_be16(address | 0x8000, buffer);
	if (desc->append_crc) {
		no_os_crc8_populate_msb(table, 0x07);
		buffer[2] = no_os_crc8(table, buffer, 2, 0);
	}

	transfer.tx_buf = buffer;
	transfer.rx_buf = buffer;
	transfer.tx_size = header + count * bytes_per_register;
	transfer.rx_size = transfer.tx_size;

	ret = capi_spi_transceive(desc->comm_desc, &transfer);
	if (ret)
		return ret;

	for (index = 0; index < count; index++) {
		word = &buffer[header + index * bytes_per_register];

		if (desc->append_crc && no_os_crc8(table, word, 4, 0) != word[4])
			return -EBADMSG;

		values[index] = no_os_get_unaligned_be32(word);
	}

	return 0;
}

/**
 * @brief Read one MAC register.
 * @param desc - the MAC descriptor
 * @param address - the register address
 * @param value - the register value read
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_mac_read_register(struct adin1110_mac_desc *desc,
		uint16_t address, uint32_t *value)
{
	return adin1110_mac_read_reg_burst(desc, address, value, 1);
}

int adin1110_mac_get_stat_counters(struct adin1110_mac_desc *desc,
		uint32_t port, struct adin1110_mac_stat_counter *stat)
{
	uint32_t values[MAC_STAT_COUNT];
	uint16_t address = MAC_STAT_BASE;
	int ret;

	if (!desc || !stat ||
	    (desc->device_type != ADIN1110_DEV &&
	     desc->device_type != ADIN2111_DEV) ||
	    port >= (desc->device_type == ADIN2111_DEV ? 2u : 1u))
		return -EINVAL;
    
	if (port)
		address += MAC_STAT_PORT2_OFFSET;
    
	ret = adin1110_mac_read_reg_burst(desc, address, values, MAC_STAT_COUNT);
	if (ret)
		return ret;
    
	stat->RX_FRM_CNT = values[0];
	stat->RX_BCAST_CNT = values[1];
	stat->RX_MCAST_CNT = values[2];
	stat->RX_UCAST_CNT = values[3];
	stat->RX_CRC_ERR_CNT = values[4];
	stat->RX_ALGN_ERR_CNT = values[5];
	stat->RX_LS_ERR_CNT = values[6];
	stat->RX_PHY_ERR_CNT = values[7];
	stat->TX_FRM_CNT = values[8];
	stat->TX_BCAST_CNT = values[9];
	stat->TX_MCAST_CNT = values[10];
	stat->TX_UCAST_CNT = values[11];
	stat->RX_DROP_FULL_CNT = values[12];
	stat->RX_DROP_FILT_CNT = values[13];
    
	return 0;
}

/**
 * @brief Write one MAC register.
 * @param desc - the MAC descriptor
 * @param address - the register address
 * @param value - the value to write
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_mac_write_register(struct adin1110_mac_desc *desc,
		uint16_t address, uint32_t value)
{
	uint8_t buffer[8] = {0};
	uint8_t table[256];
	uint32_t header;
	struct capi_spi_transfer transfer = {0};

	if (!desc)
		return -EINVAL;

	if (desc->is_oa_spi_enabled) {
#if defined(CONFIG_OA_TC6)
		if (!desc->oa_desc)
			return -EINVAL;
		return oa_tc6_reg_write(desc->oa_desc,
				OA_MMS_REG(address >= 0x30 ? 1 : 0, address), value);
#else
		return -ENOTSUP;
#endif
	}

	if (!desc->comm_desc || address > 0x1FFF)
		return -EINVAL;

	header = desc->append_crc ? 3 : 2;
	no_os_put_unaligned_be16(address | 0xA000, buffer);
	no_os_put_unaligned_be32(value, &buffer[header]);

	if (desc->append_crc) {
		no_os_crc8_populate_msb(table, 0x07);
		buffer[2] = no_os_crc8(table, buffer, 2, 0);
		buffer[header + 4] = no_os_crc8(table, &buffer[header], 4, 0);
	}

	transfer.tx_buf = buffer;
	transfer.rx_buf = buffer;
	transfer.tx_size = header + 4 + (desc->append_crc ? 1 : 0);
	transfer.rx_size = transfer.tx_size;

	return capi_spi_transceive(desc->comm_desc, &transfer);
}

/**
 * @brief Read-modify-write the bits of a MAC register selected by mask.
 * @param desc - the MAC descriptor
 * @param address - the register address
 * @param mask - the bits to update
 * @param value - the new value of the bits in mask
 * @return 0 in case of success, negative error code otherwise
 */
static int adin1110_mac_update_register(struct adin1110_mac_desc *desc,
		uint16_t address, uint32_t mask, uint32_t value)
{
	uint32_t current;
	int ret = adin1110_mac_read_register(desc, address, &current);

	if (ret)
		return ret;

	return adin1110_mac_write_register(desc, address,
			(current & ~mask) | (value & mask));
}

int adin1110_mac_sync_config(struct adin1110_mac_desc *desc)
{
	int ret;

	if (!desc)
		return -EINVAL;

	ret = adin1110_mac_update_register(desc, MAC_CONFIG0, MAC_SYNC, MAC_SYNC);
	if (ret)
		return ret;

	desc->config_sync = true;
	return 0;
}

int adin1110_mac_configure_event_irq(struct adin1110_mac_desc *desc,
		bool link_change, bool timestamp_ready,
		uint32_t *irq_mask0, uint32_t *irq_mask1)
{
	uint32_t mask0;
	uint32_t mask1;
	int ret;

	if (!desc || !irq_mask0 || !irq_mask1 ||
	    (desc->device_type != ADIN1110_DEV &&
	     desc->device_type != ADIN2111_DEV))
		return -EINVAL;

	ret = adin1110_mac_read_register(desc, MAC_IMASK0, &mask0);
	if (ret)
		return ret;

	ret = adin1110_mac_read_register(desc, MAC_IMASK1, &mask1);
	if (ret)
		return ret;

	if (link_change) {
		if (desc->device_type == ADIN2111_DEV) {
			mask0 &= ~MAC_PHY_IRQ_MASK;
			mask1 &= ~MAC_P2_PHY_IRQ_MASK;
		} else {
			mask1 &= ~MAC_LINK_CHANGE_MASK;
		}
	}

	if (timestamp_ready) {
		mask0 &= ~MAC_P1_TIMESTAMP_MASK;
		if (desc->device_type == ADIN2111_DEV)
			mask1 &= ~MAC_P2_TIMESTAMP_MASK;
	}

	ret = adin1110_mac_write_register(desc, MAC_IMASK0, mask0);
	if (ret)
		return ret;

	*irq_mask0 = mask0;
	ret = adin1110_mac_write_register(desc, MAC_IMASK1, mask1);
	if (ret)
		return ret;

	*irq_mask1 = mask1;

	return 0;
}

/**
 * @brief Check that adin1110_mac_sync_config() has not run yet. CONFIG0.SYNC 
 * 	  itself is not checked: oa_tc6_init() sets it in OA mode before the 
 * 	  application configures the MAC.
 * @param desc - the MAC descriptor
 * @return 0 if configurable, -EIO if the configuration is synced, negative
 *         error code otherwise
 */
static int adin1110_mac_configurable(struct adin1110_mac_desc *desc)
{
	if (!desc)
		return -EINVAL;

	return desc->config_sync ? -EIO : 0;
}

int adin1110_mac_set_forward_mode(struct adin1110_mac_desc *desc,
		struct adin1110_mac_forward_mode mode, uint32_t mask)
{
	uint32_t val;
	uint32_t set_val;
	int ret;

	if (!desc || (desc->device_type != ADIN1110_DEV &&
		      desc->device_type != ADIN2111_DEV))
		return -EINVAL;

	ret = adin1110_mac_read_register(desc, MAC_CONFIG2, &val);
	if (ret)
		return ret;

	val &= ~mask;
	set_val = (uint32_t)mode.P1_FWD_UNK_TO_HOST << 2;
	if (desc->device_type == ADIN2111_DEV) {
		set_val |= ((uint32_t)mode.P2_FWD_UNK_TO_HOST << 12) |
			   ((uint32_t)mode.P1_FWD_UNK_TO_P2 << 13) |
			   ((uint32_t)mode.P2_FWD_UNK_TO_P1 << 14);
	}

	set_val = val | (set_val & mask);

	return adin1110_mac_write_register(desc, MAC_CONFIG2, set_val);
}

int adin1110_mac_get_forward_mode(struct adin1110_mac_desc *desc,
		struct adin1110_mac_forward_mode *mode)
{
	uint32_t value;
    uint16_t addr = MAC_CONFIG2;
	int ret;

	if (!desc || !mode || (desc->device_type != ADIN1110_DEV &&
			      desc->device_type != ADIN2111_DEV))
		return -EINVAL;
    
	ret = adin1110_mac_read_register(desc, addr, &value);
	if (ret)
		return ret;
    
	mode->P1_FWD_UNK_TO_HOST = (value & NO_OS_BIT(2));
    
	if (desc->device_type == ADIN2111_DEV) {
		mode->P2_FWD_UNK_TO_HOST = (value & NO_OS_BIT(12));
		mode->P1_FWD_UNK_TO_P2 = (value & NO_OS_BIT(13));
		mode->P2_FWD_UNK_TO_P1 = (value & NO_OS_BIT(14));
	}
    
	return 0;
}

int adin1110_mac_set_chunk_size(struct adin1110_mac_desc *desc,
		enum adin1110_mac_oa_cps cps)
{
	enum adin1110_mac_oa_cps current;
	int ret;

	if (!desc)
		return -EINVAL;

	if (!desc->is_oa_spi_enabled)
		return -ENOTSUP;

	if (cps < ADIN1110_MAC_OA_CPS_8BYTE || cps > ADIN1110_MAC_OA_CPS_64BYTE)
		return -ERANGE;

#if defined(CONFIG_OA_TC6)
	if (!desc->oa_desc)
		return -EINVAL;

	if (desc->oa_desc->chunk_size != (1u << cps))
		return -ENOTSUP;
#endif

	ret = adin1110_mac_configurable(desc);
	if (ret)
		return ret;

	ret = adin1110_mac_get_chunk_size(desc, &current);
	if (ret)
		return ret;

	return current == cps ? 0 : -EIO;
}

int adin1110_mac_get_chunk_size(struct adin1110_mac_desc *desc,
		enum adin1110_mac_oa_cps *cps)
{
	uint32_t value;
	int ret;

	if (!desc || !cps)
		return -EINVAL;

	if (!desc->is_oa_spi_enabled)
		return -ENOTSUP;
	
#if defined(CONFIG_OA_TC6)
	if (!desc->oa_desc)
		return -EINVAL;
#endif

	ret = adin1110_mac_read_register(desc, MAC_CONFIG0, &value);
	if (ret)
		return ret;

	value &= MAC_CPS_MASK;
	if (value < ADIN1110_MAC_OA_CPS_8BYTE || value > ADIN1110_MAC_OA_CPS_64BYTE)
		return -ERANGE;
	*cps = (enum adin1110_mac_oa_cps)value;

#if defined(CONFIG_OA_TC6)
	if (desc->oa_desc->chunk_size != (1u << value))
		return -EIO;
#endif

	return 0;
}

int adin1110_mac_set_cut_through_mode(struct adin1110_mac_desc *desc,
		bool tx_cte, bool rx_cte)
{
	int ret;

	if (!desc)
		return -EINVAL;

	if (!desc->is_oa_spi_enabled && rx_cte)
		return -ENOTSUP;

	ret = adin1110_mac_configurable(desc);
	if (ret)
		return ret;

	return adin1110_mac_update_register(desc, MAC_CONFIG0, MAC_TXCTE | MAC_RXCTE,
			(tx_cte ? MAC_TXCTE : 0) | (rx_cte ? MAC_RXCTE : 0));
}

int adin1110_mac_get_cut_through_mode(struct adin1110_mac_desc *desc,
		bool *tx_cte, bool *rx_cte)
{
	uint32_t value;
	int ret;

	if (!tx_cte || !rx_cte)
		return -EINVAL;

	ret = adin1110_mac_read_register(desc, MAC_CONFIG0, &value);
	if (ret)
		return ret;

	*tx_cte = (value & MAC_TXCTE) != 0;
	*rx_cte = (value & MAC_RXCTE) != 0;
	return 0;
}

int adin1110_mac_set_fifo_size(struct adin1110_mac_desc *desc, uint32_t value)
{
	int ret = adin1110_mac_configurable(desc);

	if (ret)
		return ret;

	return adin1110_mac_write_register(desc, MAC_FIFO_SIZE, value);
}

int adin1110_mac_get_fifo_size(struct adin1110_mac_desc *desc, uint32_t *value)
{
	return adin1110_mac_read_register(desc, MAC_FIFO_SIZE, value);
}

int adin1110_mac_clear_fifo(struct adin1110_mac_desc *desc,
		enum adin1110_mac_fifo_clr_mode mode)
{
	if (!desc)
		return -EINVAL;

	if (mode != ADIN1110_MAC_CLEAR_RX_FIFO && mode != ADIN1110_MAC_CLEAR_TX_FIFO &&
	    mode != ADIN1110_MAC_CLEAR_ALL_FIFOS && mode != ADIN1110_MAC_CLEAR_P2P_FIFOS)
		return -EINVAL;
	
	if (desc->device_type == ADIN1110_DEV &&
        mode == ADIN1110_MAC_CLEAR_P2P_FIFOS)
		return -ENOTSUP;

	return adin1110_mac_write_register(desc, MAC_FIFO_CLR, mode);
}

int adin1110_mac_ts_enable(struct adin1110_mac_desc *desc,
		enum adin1110_mac_ts_format format)
{
	uint32_t config;
	uint32_t timestamp_config;
	int ret;

	if (!desc)
		return -EINVAL;
    
	if (desc->config_sync)
		return -EIO;

	ret = adin1110_mac_read_register(desc, MAC_TS_CFG, &timestamp_config);
	if (ret)
		return ret;
    
	ret = adin1110_mac_read_register(desc, MAC_CONFIG0, &config);
	if (ret)
		return ret;

	config |= MAC_FTSE;
	switch (format) {
        case ADIN1110_MAC_TS_FORMAT_NONE:
            timestamp_config &= ~MAC_TS_FREE;
            config &= ~MAC_FTSE;
            break;
        case ADIN1110_MAC_TS_FORMAT_32B_FREE:
            timestamp_config |= MAC_TS_FREE;
            config &= ~MAC_FTSS;
            break;
        case ADIN1110_MAC_TS_FORMAT_32B_1588:
            timestamp_config &= ~MAC_TS_FREE;
            config &= ~MAC_FTSS;
            break;
        case ADIN1110_MAC_TS_FORMAT_64B_1588:
            timestamp_config &= ~MAC_TS_FREE;
            config |= MAC_FTSS;
            break;
        default:
            return -EINVAL;
	}

	ret = adin1110_mac_write_register(desc, MAC_CONFIG0, config);
	if (ret)
		return ret;
    
	/* TS_FORMAT_NONE turns the time stamp counter off as well */
	if (format == ADIN1110_MAC_TS_FORMAT_NONE)
		timestamp_config &= ~MAC_TS_EN;
	else
		timestamp_config |= MAC_TS_EN;

	ret = adin1110_mac_write_register(desc, MAC_TS_CFG, timestamp_config);
	if (ret)
		return ret;

	desc->timestamp_format = format;
	return 0;
}

int adin1110_mac_ts_clear(struct adin1110_mac_desc *desc)
{
	return adin1110_mac_update_register(desc, MAC_TS_CFG, MAC_TS_CLR, MAC_TS_CLR);
}

int adin1110_mac_ts_timer_start(struct adin1110_mac_desc *desc,
		struct adin1110_mac_ts_timer_cfg *timer_config)
{
	uint32_t value;
	uint32_t remainder;
	uint32_t high;
	uint32_t low;
	int ret;

	if (!desc || !timer_config)
		return -EINVAL;

	if (timer_config->start_time_ns < MAC_TS_MIN_NS)
		timer_config->start_time_ns = MAC_TS_NS_CNT;
    
	if (timer_config->period_ns < (2 * MAC_TS_MIN_NS))
		timer_config->period_ns = 2 * MAC_TS_MIN_NS;

	ret = adin1110_mac_read_register(desc, MAC_TS_CFG, &value);
	if (ret)
		return ret;
    
	if (!(value & MAC_TS_EN))
		return -ENODATA;

	value &= ~MAC_TS_IDLE;
	ret = adin1110_mac_write_register(desc, MAC_TS_CFG,
			value | (timer_config->idle_state ? MAC_TS_IDLE : 0));
	if (ret)
		return ret;
    
    /* Need to use quantization error correction if the period is not
       a multiple of ADI_MAC_TS_MIN_NS */
	remainder = timer_config->period_ns & MAC_TS_QE_MASK;
	if (remainder) {
		ret = adin1110_mac_write_register(desc, MAC_TS_TIMER_QE, remainder);
		if (ret)
			return ret;
	}

	high = (uint32_t)((timer_config->period_ns & ~MAC_TS_QE_MASK) * timer_config->duty_cycle);
	low = (timer_config->period_ns & ~MAC_TS_QE_MASK) - high;
	ret = adin1110_mac_write_register(desc, MAC_TS_TIMER_HI, high & ~MAC_TS_QE_MASK);
	if (ret)
		return ret;
    
	ret = adin1110_mac_write_register(desc, MAC_TS_TIMER_LO, low & ~MAC_TS_QE_MASK);
	if (ret)
		return ret;
    
	return adin1110_mac_write_register(desc, MAC_TS_TIMER_START,
			timer_config->start_time_ns);
}

int adin1110_mac_ts_timer_stop(struct adin1110_mac_desc *desc)
{
	return adin1110_mac_update_register(desc, MAC_TS_CFG, MAC_TS_STOP, MAC_TS_STOP);
}

int adin1110_mac_ts_set_timer_abs(struct adin1110_mac_desc *desc,
		uint32_t seconds, uint32_t nanoseconds)
{
	uint32_t addend;
	int ret;

	ret = adin1110_mac_read_register(desc, MAC_TS_ADDEND, &addend);
	if (ret)
		return ret;

	ret = adin1110_mac_write_register(desc, MAC_TS_ADDEND, 0);
	if (ret)
		return ret;

	ret = adin1110_mac_write_register(desc, MAC_TS_SEC_CNT, seconds);
	if (ret)
		return ret;
    
    /* Nanoseconds value must be greater than MAC_TS_MIN_NS 
       and divisible by MAC_TS_MIN_NS. */
	if (nanoseconds < MAC_TS_MIN_NS)
		nanoseconds = MAC_TS_MIN_NS;
    
    /* Nanoseconds value must be less than the number of 
       nanoseconds in a second. */
	if (nanoseconds >= MAC_NS_PER_SEC)
		nanoseconds = MAC_NS_PER_SEC - 1;
    
	ret = adin1110_mac_write_register(desc, MAC_TS_NS_CNT,
			nanoseconds & ~MAC_TS_QE_MASK);
	if (ret)
		return ret;

	return adin1110_mac_write_register(desc, MAC_TS_ADDEND, addend);
}

int adin1110_mac_ts_sync_clock(struct adin1110_mac_desc *desc,
		int64_t error, uint64_t reference_diff, uint64_t local_diff)
{
	int64_t reference_ns_diff;
	int64_t local_ns_diff;
	int64_t value;
	uint32_t addend;
	int ret;
    
    /* Adjust to prevent overflow in computation */
	reference_ns_diff = reference_diff;
	local_ns_diff = local_diff;
	while (reference_ns_diff > INT32_MAX) {
		reference_ns_diff >>= 1;
		local_ns_diff >>= 1;
	}
    
    /* Compute syntonization factor. */
	ret = adin1110_mac_read_register(desc, MAC_TS_ADDEND, &addend);
	if (ret)
		return ret;

	value = (int64_t)addend;
	if (reference_ns_diff != 0 && local_ns_diff != 0)
		value = (reference_ns_diff * value) / local_ns_diff;
    
    /* Apply correction. */
	value += error;
    
    /* Coerce to register limits and write. */
	addend = (uint32_t)value;
	ret = adin1110_mac_write_register(desc, MAC_TS_ADDEND, addend);

	return ret;
}

int adin1110_mac_ts_convert(uint32_t low, uint32_t high,
		enum adin1110_mac_ts_format format,
		struct adin1110_mac_ts_timespec *timestamp)
{   
    /* Floating point nanoseconds value for free-running counter conversion. 
    Double to reduce rounding errors.  */
	double nanoseconds;

	if (!timestamp)
		return -EINVAL;
    
	switch (format) {
        case ADIN1110_MAC_TS_FORMAT_32B_FREE:
            /* Convert LSB to nanoseconds. */
            nanoseconds = low * MAC_TS_FREE_CNT_LSB_IN_NS;
            /* Extract number of whole seconds. */
            timestamp->sec = (uint32_t)(nanoseconds / MAC_NS_PER_SEC);
            /* Subtract off number of whole seconds to get number of 
               whole nanoseconds. Fractional value is lost. */
            timestamp->nsec = (uint32_t)(nanoseconds -
                    (timestamp->sec * MAC_NS_PER_SEC));
            break;
        case ADIN1110_MAC_TS_FORMAT_32B_1588:
            /* Mask and shift to get number of seconds (2 bits). */
            timestamp->sec = (low & MAC_TS_1588_SEC_MASK) >> MAC_TS_1588_SEC_POS;
            /* Mask to get number of nanoseconds (30 bits). */
            timestamp->nsec = low & MAC_TS_NS_MASK;
            break;
        case ADIN1110_MAC_TS_FORMAT_64B_1588:
            /* All 32b of upper words are whole seconds. */
            timestamp->sec = high;
            /* Mask to get number of nanoseconds (30 bits). */
            timestamp->nsec = low & MAC_TS_NS_MASK;
            break;
        default:
            return -ENOEXEC;
	}
	return 0;
}

int adin1110_mac_ts_get_ext_capt_timestamp(struct adin1110_mac_desc *desc,
		struct adin1110_mac_ts_timespec *timestamp)
{
	uint32_t low;
	uint32_t high;
	int ret;

	if (!desc || !timestamp)
		return -EINVAL;
    
    /* 64b timestamp and free-running counter are both always captured. 
    Return only one depending on the configured format. */
	if (desc->timestamp_format == ADIN1110_MAC_TS_FORMAT_32B_1588 ||
	    desc->timestamp_format == ADIN1110_MAC_TS_FORMAT_64B_1588) {
		ret = adin1110_mac_read_register(desc, MAC_TS_EXT_LO, &low);
		if (ret)
			return ret;
        
		ret = adin1110_mac_read_register(desc, MAC_TS_EXT_HI, &high);
		if (ret)
			return ret;
        
		return adin1110_mac_ts_convert(low, high,
				ADIN1110_MAC_TS_FORMAT_64B_1588, timestamp);
	} else if (desc->timestamp_format == ADIN1110_MAC_TS_FORMAT_32B_FREE) {
		high = 0;
		ret = adin1110_mac_read_register(desc, MAC_TS_FREE_CAPT, &low);
		if (ret)
			return ret;
        
		return adin1110_mac_ts_convert(low, high, desc->timestamp_format,
				timestamp);
	} else {
        ret = -ENOEXEC;
    }
    
    return ret;
}

int adin1110_mac_ts_get_egress_timestamp(struct adin1110_mac_desc *desc,
		enum adin1110_mac_egress_capture capture,
		struct adin1110_mac_ts_timespec *timestamp)
{
	uint16_t reg_addr_low;
	uint16_t reg_addr_high;
	uint32_t ts_low_word;
	uint32_t ts_high_word;
	int ret;

	if (!desc || !timestamp)
		return -EINVAL;

	switch (capture) {
        case ADIN1110_MAC_EGRESS_CAPTURE_A:
            reg_addr_low = MAC_TTSCAL;
            reg_addr_high = MAC_TTSCAH;
            break;
        case ADIN1110_MAC_EGRESS_CAPTURE_B:
            reg_addr_low = MAC_TTSCBL;
            reg_addr_high = MAC_TTSCBH;
            break;
        case ADIN1110_MAC_EGRESS_CAPTURE_C:
            reg_addr_low = MAC_TTSCCL;
            reg_addr_high = MAC_TTSCCH;
            break;
        default:
            return -ENOEXEC;
	}

	ret = adin1110_mac_read_register(desc, reg_addr_low, &ts_low_word);
	if (ret)
		return ret;
    
	ret = adin1110_mac_read_register(desc, reg_addr_high, &ts_high_word);
	if (ret)
		return ret;
    
	return adin1110_mac_ts_convert(ts_low_word, ts_high_word, 
                                   desc->timestamp_format, timestamp);
}

int64_t adin1110_mac_ts_subtract(struct adin1110_mac_ts_timespec *first,
		struct adin1110_mac_ts_timespec *second)
{
	int64_t first_ns;
	int64_t second_ns;

	if (!first || !second)
		return -EINVAL;
    
    /* Convert s to ns and add in ns */
	first_ns = first->sec;
	first_ns *= (int64_t)MAC_NS_PER_SEC;
	first_ns += first->nsec;
    
    /* Convert s to ns and add in ns */
	second_ns = second->sec;
	second_ns *= (int64_t)MAC_NS_PER_SEC;
	second_ns += second->nsec;
    
    /* Return the difference in ns */
	return first_ns - second_ns;
}