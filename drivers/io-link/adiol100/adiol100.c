/***************************************************************************//**
 *   @file   adiol100.c
 *   @brief  Implementation of ADIOL100 Driver.
 *   @author Liviu Stan (liviu.stan@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "adiol100.h"
#include "no_os_alloc.h"
#include "no_os_delay.h"
#include "no_os_print_log.h"
#include "no_os_spi.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>

/**
 * @brief Read the chip RevisionID register.
 * @param dev    - The device structure.
 * @param rev_id - Pointer to store the revision ID value.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read_revid(struct adiol100_dev *dev, uint16_t *rev_id)
{
	if (!dev)
		return -ENODEV;

	if (!rev_id)
		return -EINVAL;

	return adiol100_read(dev, ADIOL100_REG_REVISIONID, rev_id);
}

/**
 * @brief Read the chip DeviceID register.
 * @param dev    - The device structure.
 * @param dev_id - Pointer to store the device ID value.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read_devid(struct adiol100_dev *dev, uint16_t *dev_id)
{
	if (!dev)
		return -ENODEV;

	if (!dev_id)
		return -EINVAL;

	return adiol100_read(dev, ADIOL100_REG_DEVICEID, dev_id);
}

/**
 * @brief Configure the clock source, divider, and enable clock output.
 * @param dev       - The device structure.
 * @param clock_src - Clock source selection (internal, crystal, or external).
 * @param clk_div   - Clock divider (ClkDiv[1:0]).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_setup_clock(struct adiol100_dev *dev,
			 uint8_t clock_src, uint8_t clk_div)
{
	uint16_t mask;
	uint16_t val;

	if (!dev)
		return -ENODEV;

	mask = ADIOL100_CLKOEN | ADIOL100_CLKDIV_MSK | ADIOL100_CLOCKCFG_MSK;
	val = ADIOL100_CLKOEN |
	      no_os_field_prep(ADIOL100_CLKDIV_MSK, clk_div) |
	      no_os_field_prep(ADIOL100_CLOCKCFG_MSK, clock_src);

	return adiol100_update(dev, ADIOL100_REG_CLOCKCFG, mask, val);
}

/**
 * @brief Set up a host pin as input (e.g. for IRQ).
 * @param gpio_desc - Pointer to store the GPIO descriptor.
 * @param gpio_ip   - GPIO init parameters.
 * @return 0 in case of success, negative error code otherwise.
 */
static int adiol100_setup_host_input_pin(struct no_os_gpio_desc **gpio_desc,
		struct no_os_gpio_init_param *gpio_ip)
{
	int ret;

	ret = no_os_gpio_get(gpio_desc, gpio_ip);
	if (ret)
		return ret;

	ret = no_os_gpio_direction_input(*gpio_desc);
	if (ret) {
		no_os_gpio_remove(*gpio_desc);
		*gpio_desc = NULL;
		return ret;
	}

	return 0;
}

/**
 * @brief Initialize the ADIOL100 device.
 * @param dev - Pointer to the device descriptor (allocated internally).
 * @param ip  - Initialization parameters (SPI, address, clock).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_init(struct adiol100_dev **dev, struct adiol100_init_param *ip)
{
	int ret;

	if (!dev)
		return -EINVAL;

	if (!ip)
		return -EINVAL;

	struct adiol100_dev *descriptor = no_os_calloc(1, sizeof(*descriptor));
	if (!descriptor)
		return -ENOMEM;

	ret = no_os_spi_init(&descriptor->spi_desc, ip->spi_ip);
	if (ret) {
		no_os_free(descriptor);
		return ret;
	}

	if (ip->chip_addr > ADIOL100_CHIP_ADDR_MAX) {
		ret = -EINVAL;
		goto err;
	}

	descriptor->chip_addr = ip->chip_addr;

	uint16_t rev_id, dev_id;

	ret = adiol100_read_revid(descriptor, &rev_id);
	if (ret)
		goto err;

	if (rev_id == 0x0000) {
		ret = -ENODEV;
		goto err;
	}

	ret = adiol100_read_devid(descriptor, &dev_id);
	if (ret)
		goto err;

	if (dev_id != ADIOL100_DEVICE_ID && dev_id != ADIOL101_DEVICE_ID) {
		ret = -ENODEV;
		goto err;
	}

	ret = adiol100_setup_clock(descriptor, ip->clock_src, ip->clk_div);
	if (ret)
		goto err;

	ret = adiol100_global_reset(descriptor);
	if (ret)
		goto err;

	ret = adiol100_reset_channel(descriptor, ADIOL100_CH_A);
	if (ret)
		goto err;

	ret = adiol100_reset_channel(descriptor, ADIOL100_CH_B);
	if (ret)
		goto err;

	if (ip->gpio_irqg) {
		ret = adiol100_setup_host_input_pin(&descriptor->gpio_irqg,
						    ip->gpio_irqg);
		if (ret)
			goto err;
	}

	if (ip->gpio_irqa) {
		ret = adiol100_setup_host_input_pin(&descriptor->gpio_irqa,
						    ip->gpio_irqa);
		if (ret)
			goto err_gpio_a;
	}

	if (ip->gpio_irqb) {
		ret = adiol100_setup_host_input_pin(&descriptor->gpio_irqb,
						    ip->gpio_irqb);
		if (ret)
			goto err_gpio_b;
	}

	*dev = descriptor;
	return 0;

err_gpio_b:
	if (descriptor->gpio_irqa)
		no_os_gpio_remove(descriptor->gpio_irqa);
err_gpio_a:
	if (descriptor->gpio_irqg)
		no_os_gpio_remove(descriptor->gpio_irqg);
err:
	no_os_spi_remove(descriptor->spi_desc);
	no_os_free(descriptor);
	return ret;
}

/**
 * @brief Free resources allocated by adiol100_init().
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_remove(struct adiol100_dev *dev)
{
	if (!dev)
		return -ENODEV;

	if (dev->gpio_irqb)
		no_os_gpio_remove(dev->gpio_irqb);

	if (dev->gpio_irqa)
		no_os_gpio_remove(dev->gpio_irqa);

	if (dev->gpio_irqg)
		no_os_gpio_remove(dev->gpio_irqg);

	no_os_spi_remove(dev->spi_desc);
	no_os_free(dev);

	return 0;
}

/**
 * @brief Read a 16-bit register. Handles paged access automatically.
 * @param dev   - The device structure.
 * @param reg   - Register address (0x1Fxx for paged registers).
 * @param value - Pointer to store the read value.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read(struct adiol100_dev *dev, uint16_t reg, uint16_t *value)
{
	uint8_t buf[4];
	uint8_t len;
	uint8_t paged;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!value)
		return -EINVAL;

	paged = (reg & ADIOL100_REG_PAGE_MSK) == ADIOL100_PAGED_BASE;

	if (!paged && reg >= ADIOL100_REG_EXTRAPAGE)
		return -EINVAL;

	if (paged) {
		buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, ADIOL100_REG_EXTRAPAGE,
					  ADIOL100_READ);
		buf[1] = ADIOL100_REG_PAGE_OFFSET(reg);
		buf[2] = 0x00;
		buf[3] = 0x00;
		len = ADIOL100_SPI_PAGED_LEN;
	} else {
		buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, reg, ADIOL100_READ);
		buf[1] = 0x00;
		buf[2] = 0x00;
		len = ADIOL100_SPI_DIRECT_LEN;
	}

	ret = no_os_spi_write_and_read(dev->spi_desc, buf, len);
	if (ret)
		return ret;

	*value = no_os_get_unaligned_be16(&buf[len - 2]);
	return 0;
}

/**
 * @brief Write a 16-bit register. Handles paged access automatically.
 * @param dev   - The device structure.
 * @param reg   - Register address (0x1Fxx for paged registers).
 * @param value - The value to write.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_write(struct adiol100_dev *dev, uint16_t reg, uint16_t value)
{
	uint8_t buf[4];
	uint8_t len;
	uint8_t paged;

	if (!dev)
		return -ENODEV;

	paged = (reg & ADIOL100_REG_PAGE_MSK) == ADIOL100_PAGED_BASE;

	if (!paged && reg >= ADIOL100_REG_EXTRAPAGE)
		return -EINVAL;

	if (paged) {
		buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, ADIOL100_REG_EXTRAPAGE,
					  ADIOL100_WRITE);
		buf[1] = ADIOL100_REG_PAGE_OFFSET(reg);
		no_os_put_unaligned_be16(value, &buf[2]);
		len = ADIOL100_SPI_PAGED_LEN;
	} else {
		buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, reg, ADIOL100_WRITE);
		no_os_put_unaligned_be16(value, &buf[1]);
		len = ADIOL100_SPI_DIRECT_LEN;
	}

	return no_os_spi_write_and_read(dev->spi_desc, buf, len);
}

/**
 * @brief Read-modify-write a register using a bit mask.
 * @param dev   - The device structure.
 * @param reg   - Register address.
 * @param mask  - Bit mask of the field to modify.
 * @param value - New value (pre-shifted to match mask position).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_update(struct adiol100_dev *dev, uint16_t reg, uint16_t mask,
		    uint16_t value)
{
	uint16_t tmp;
	int ret;

	if (!dev)
		return -ENODEV;

	ret = adiol100_read(dev, reg, &tmp);
	if (ret)
		return ret;

	tmp &= ~mask;
	tmp |= value & mask;

	return adiol100_write(dev, reg, tmp);
}

/**
 * @brief Load IO-Link payload into TxFIFO without triggering CQSend.
 *
 * Caller must set burst length via adiol100_set_burst_len() before calling.
 *
 * @param dev     - The device structure.
 * @param ch      - Channel selection (A or B).
 * @param data    - IO-Link payload bytes (MC + CKT + OD).
 * @param txbytes - Number of payload bytes to transmit.
 * @param rxbytes - Number of response bytes expected from the device (including CKS).
 * @param keep    - Retain message in TxFIFO for cyclic re-sending.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_load_msg(struct adiol100_dev *dev, enum adiol100_channel ch,
		      const uint8_t *data, uint8_t txbytes, uint8_t rxbytes,
		      enum adiol100_keep_msg keep)
{
	uint8_t buf[ADIOL100_TX_MAX_LEN + 1]; /* +1 for SPI command byte */
	uint8_t write_len;
	uint16_t data_reg;
	uint16_t fc1_reg;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!data)
		return -EINVAL;

	if (ch != ADIOL100_CH_A && ch != ADIOL100_CH_B)
		return -EINVAL;

	if (txbytes > ADIOL100_TX_MSG_MAX_LEN)
		return -EINVAL;

	if (rxbytes > ADIOL100_RX_MSG_MAX_LEN)
		return -EINVAL;

	write_len = ADIOL100_TX_HDR_LEN + txbytes;

	if (ch == ADIOL100_CH_A) {
		data_reg = ADIOL100_REG_TXRXDATA_A;
		fc1_reg = ADIOL100_REG_FRAMCTRL1_A;
	} else {
		data_reg = ADIOL100_REG_TXRXDATA_B;
		fc1_reg = ADIOL100_REG_FRAMCTRL1_B;
	}

	/* FIFO data: MsgID + RxBytes + TxBytes + payload */
	buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, data_reg, ADIOL100_WRITE);
	buf[1] = dev->msg_id[ch]++;
	buf[2] = rxbytes;
	buf[3] = txbytes;
	memcpy(&buf[4], data, txbytes);

	/* +1 for SPI command byte */
	ret = no_os_spi_write_and_read(dev->spi_desc, buf, write_len + 1);
	if (ret)
		return ret;

	return adiol100_update(dev, fc1_reg, ADIOL100_TXKEEPMSG,
			       no_os_field_prep(ADIOL100_TXKEEPMSG, keep));
}

/**
 * @brief Assert CQSend to trigger transmission of the message in the TxFIFO.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_send_msg(struct adiol100_dev *dev, enum adiol100_channel ch)
{
	uint16_t fc1_reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		fc1_reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		fc1_reg = ADIOL100_REG_FRAMCTRL1_B;

	return adiol100_update(dev, fc1_reg, ADIOL100_CQSEND, ADIOL100_CQSEND);
}

/**
 * @brief Load IO-Link payload into TxFIFO and trigger CQSend in one SPI burst.
 *
 * Writes TxFIFO data followed by FramCtrl1 (with CQSend asserted) in a single
 * SPI transaction using register auto-increment. Caller must set burst length
 * via adiol100_set_burst_len() and provide the current FramCtrl1 register value
 * before calling.
 *
 * @param dev       - The device structure.
 * @param ch        - Channel selection (A or B).
 * @param data      - IO-Link payload bytes (MC + CKT + OD).
 * @param txbytes   - Number of payload bytes to transmit.
 * @param rxbytes   - Number of response bytes expected from the device (including CKS).
 * @param keep      - Retain message in TxFIFO for cyclic re-sending.
 * @param framctrl1 - Current FramCtrl1 register value (framer config bits).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_load_and_send_msg(struct adiol100_dev *dev,
			       enum adiol100_channel ch,
			       uint8_t *data, uint8_t txbytes, uint8_t rxbytes,
			       enum adiol100_keep_msg keep,
			       uint16_t framctrl1)
{
	/* +1 for SPI cmd, +2 for FramCtrl1 after FIFO */
	uint8_t buf[ADIOL100_TX_MAX_LEN + 1 + 2];
	uint8_t write_len;
	uint16_t data_reg;
	uint16_t fc1_val;

	if (!dev)
		return -ENODEV;

	if (!data)
		return -EINVAL;

	if (ch != ADIOL100_CH_A && ch != ADIOL100_CH_B)
		return -EINVAL;

	if (txbytes > ADIOL100_TX_MSG_MAX_LEN)
		return -EINVAL;

	if (rxbytes > ADIOL100_RX_MSG_MAX_LEN)
		return -EINVAL;

	write_len = ADIOL100_TX_HDR_LEN + txbytes;

	if (ch == ADIOL100_CH_A)
		data_reg = ADIOL100_REG_TXRXDATA_A;
	else
		data_reg = ADIOL100_REG_TXRXDATA_B;

	/* FIFO data: MsgID + RxBytes + TxBytes + payload */
	buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, data_reg, ADIOL100_WRITE);
	buf[1] = dev->msg_id[ch]++;
	buf[2] = rxbytes;
	buf[3] = txbytes;
	memcpy(&buf[4], data, txbytes);

	/* After write_len FIFO bytes, address auto-increments to FramCtrl1 */
	fc1_val = framctrl1 | ADIOL100_CQSEND;
	if (keep == ADIOL100_KEEP_MSG)
		fc1_val |= ADIOL100_TXKEEPMSG;
	no_os_put_unaligned_be16(fc1_val, &buf[1 + write_len]);

	/* +1 SPI cmd + write_len FIFO + 2 FramCtrl1 */
	return no_os_spi_write_and_read(dev->spi_desc, buf,
					1 + write_len + 2);
}

/**
 * @brief Read device response from RxFIFO, stripping the MsgID/RxBytesAct header.
 *
 * Caller must set burst length via adiol100_set_burst_len() before calling.
 *
 * @param dev      - The device structure.
 * @param ch       - Channel selection (A or B).
 * @param data     - Buffer to store response bytes.
 * @param data_len - Number of response bytes to read from the FIFO.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read_msg(struct adiol100_dev *dev, enum adiol100_channel ch,
		      uint8_t *data, uint8_t data_len)
{
	uint8_t buf[ADIOL100_RX_MAX_LEN + 1] = {0}; /* +1 for SPI command byte */
	uint16_t data_reg;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!data)
		return -EINVAL;

	if (data_len > ADIOL100_RX_MSG_MAX_LEN)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		data_reg = ADIOL100_REG_TXRXDATA_A;
	else
		data_reg = ADIOL100_REG_TXRXDATA_B;

	buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, data_reg, ADIOL100_READ);

	/* +1 for SPI command byte; RX header not counted in data_len */
	ret = no_os_spi_write_and_read(dev->spi_desc, buf,
				       data_len + ADIOL100_RX_HDR_LEN + 1);
	if (ret)
		return ret;

	/* buf[0]=SPI cmd, buf[1]=MsgID, buf[2]=RxBytesAct, buf[3..]=data */
	memcpy(data, &buf[3], data_len);
	return 0;
}

/**
 * @brief Burst-read RxFIFOStat, Interrupt, Status, and RxFIFO in one SPI cycle.
 *
 * Uses register auto-increment from RxFIFOStat (0x01/0x11) through Status
 * (0x03/0x13), then into the RxFIFO (0x04/0x14) for the configured burst
 * read length. Reading the Interrupt register clears its flags.
 * Caller must set burst length via adiol100_set_burst_len() before calling.
 *
 * @param dev      - The device structure.
 * @param ch       - Channel selection (A or B).
 * @param rxstat   - Pointer to store RxFIFOStat (level + error flags).
 * @param irq      - Pointer to store Interrupt flags (read-to-clear).
 * @param status   - Pointer to store Status register.
 * @param data     - Buffer to store RxFIFO response bytes (after MsgID/RxBytesAct header).
 * @param data_len - Number of response bytes to read from the FIFO.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read_channel_burst(struct adiol100_dev *dev,
				enum adiol100_channel ch,
				uint16_t *rxstat, uint16_t *irq,
				uint16_t *status,
				uint8_t *data, uint8_t data_len)
{
	/* 1 SPI cmd + 3 regs × 2 bytes + RX_HDR + data */
	uint8_t buf[1 + 6 + ADIOL100_RX_MAX_LEN] = {0};
	uint16_t stat_reg;
	uint8_t total_len;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!rxstat || !irq || !status || !data)
		return -EINVAL;

	if (data_len > ADIOL100_RX_MSG_MAX_LEN)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		stat_reg = ADIOL100_REG_RXFIFOSTAT_A;
	else
		stat_reg = ADIOL100_REG_RXFIFOSTAT_B;

	buf[0] = ADIOL100_SPI_CMD(dev->chip_addr, stat_reg, ADIOL100_READ);

	/* 1 SPI cmd + 3 registers (6 bytes) + RX header + FIFO data */
	total_len = 1 + 6 + ADIOL100_RX_HDR_LEN + data_len;

	ret = no_os_spi_write_and_read(dev->spi_desc, buf, total_len);
	if (ret)
		return ret;

	/* buf[0]=cmd, buf[1..2]=RxFIFOStat, buf[3..4]=Interrupt, buf[5..6]=Status */
	*rxstat = no_os_get_unaligned_be16(&buf[1]);
	*irq = no_os_get_unaligned_be16(&buf[3]);
	*status = no_os_get_unaligned_be16(&buf[5]);

	/* buf[7]=MsgID, buf[8]=RxBytesAct, buf[9..]=data */
	memcpy(data, &buf[9], data_len);
	return 0;
}

/**
 * @brief Disable global interrupts, clear trigger, read-clear all IRQ registers,
 *        and turn off all LEDs.
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_global_reset(struct adiol100_dev *dev)
{
	uint16_t dummy;
	int ret;

	if (!dev)
		return -ENODEV;

	ret = adiol100_reset_leds(dev);
	if (ret)
		return ret;

	ret = adiol100_write(dev, ADIOL100_REG_INTERRUPTG_EN, 0);
	if (ret)
		return ret;

	ret = adiol100_write(dev, ADIOL100_REG_TRIGGER, 0);
	if (ret)
		return ret;

	ret = adiol100_read(dev, ADIOL100_REG_INTERRUPTG, &dummy);
	if (ret)
		return ret;

	ret = adiol100_read(dev, ADIOL100_REG_INTERRUPT_A, &dummy);
	if (ret)
		return ret;

	return adiol100_read(dev, ADIOL100_REG_INTERRUPT_B, &dummy);
}

/**
 * @brief Reset the transmit FIFO for a channel.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_reset_tx_fifo(struct adiol100_dev *dev, enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL2_A;
	else
		reg = ADIOL100_REG_FRAMCTRL2_B;

	return adiol100_update(dev, reg, ADIOL100_TXFIFORSTN, ADIOL100_TXFIFORSTN);
}

/**
 * @brief Reset the receive FIFO for a channel.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_reset_rx_fifo(struct adiol100_dev *dev, enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL2_A;
	else
		reg = ADIOL100_REG_FRAMCTRL2_B;

	return adiol100_update(dev, reg, ADIOL100_RXFIFORSTN, ADIOL100_RXFIFORSTN);
}

/**
 * @brief Assert CHANRST to reset all channel-specific registers.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_reset_channel(struct adiol100_dev *dev, enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL2_A;
	else
		reg = ADIOL100_REG_FRAMCTRL2_B;

	return adiol100_write(dev, reg, ADIOL100_CHANRST);
}

/**
 * @brief Configure the CQ driver.
 * @param dev           - The device structure.
 * @param ch            - Channel selection (A or B).
 * @param mode          - Push-pull or open-drain driver mode.
 * @param drv_en        - Enable or disable the CQ driver.
 * @param sink_sel      - Input sink/source current level.
 * @param slew_rate     - CQ output slew rate.
 * @param iec3th        - IEC 61131-2 type 2/3 threshold (0 for IO-Link).
 * @param source_sink   - Current source or sink on CQ.
 * @param glitch_filter - CQ receiver glitch filter.
 * @param npn           - NPN/PNP mode (ignored if push-pull).
 * @param cq_ext        - Use external high-side FET.
 * @param inv_cq        - Invert CQ output polarity.
 * @param txen          - CQ transmitter enable (SIO only, 0 with framer).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_cq(struct adiol100_dev *dev, enum adiol100_channel ch,
		       enum adiol100_cq_mode mode,
		       enum adiol100_cq_drv drv_en,
		       enum adiol100_sink_sel sink_sel,
		       enum adiol100_cq_slew_rate slew_rate,
		       enum adiol100_iec3th iec3th,
		       enum adiol100_source_sink source_sink,
		       enum adiol100_glitch_filter glitch_filter,
		       enum adiol100_cq_npn npn,
		       enum adiol100_cq_ext cq_ext,
		       enum adiol100_inv_cq inv_cq,
		       enum adiol100_cq_txen txen)
{
	uint16_t reg;
	uint16_t mask;
	uint16_t val = 0;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_CQSET_A;
	else
		reg = ADIOL100_REG_CQSET_B;

	mask = ADIOL100_IEC3TH | ADIOL100_SOURCESINK |
	       ADIOL100_SINKSEL_MSK | ADIOL100_GLITCHFILTER_MSK |
	       ADIOL100_CQSLEW_MSK | ADIOL100_NPN | ADIOL100_PUSHPUL |
	       ADIOL100_DRVEN | ADIOL100_CQEXT | ADIOL100_INVCQ |
	       ADIOL100_TXEN;

	val = no_os_field_prep(ADIOL100_IEC3TH, iec3th) |
	      no_os_field_prep(ADIOL100_SOURCESINK, source_sink) |
	      no_os_field_prep(ADIOL100_SINKSEL_MSK, sink_sel) |
	      no_os_field_prep(ADIOL100_GLITCHFILTER_MSK, glitch_filter) |
	      no_os_field_prep(ADIOL100_CQSLEW_MSK, slew_rate) |
	      no_os_field_prep(ADIOL100_NPN, npn) |
	      no_os_field_prep(ADIOL100_PUSHPUL, mode) |
	      no_os_field_prep(ADIOL100_DRVEN, drv_en) |
	      no_os_field_prep(ADIOL100_CQEXT, cq_ext) |
	      no_os_field_prep(ADIOL100_INVCQ, inv_cq) |
	      no_os_field_prep(ADIOL100_TXEN, txen);

	return adiol100_update(dev, reg, mask, val);
}

/**
 * @brief Configure CQ protection: current limit, blanking, thresholds, autoretry.
 * @param dev           - The device structure.
 * @param ch            - Channel selection (A or B).
 * @param current_limit - CQ driver current limit.
 * @param blanking      - Current limit blanking time.
 * @param retry_tmo     - Autoretry timeout after current limit event.
 * @param retry_en      - Enable or disable autoretry.
 * @param tx_vthr_h     - CQ transmit high voltage threshold.
 * @param tx_vthr_l     - CQ transmit low voltage threshold.
 * @param rx_vthr_h     - CQ receive high voltage threshold.
 * @param rx_vthr_l     - CQ receive low voltage threshold.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_cq_protection(struct adiol100_dev *dev,
				  enum adiol100_channel ch,
				  enum adiol100_cq_current_limit current_limit,
				  enum adiol100_blanking_time blanking,
				  enum adiol100_autoretry_timeout retry_tmo,
				  enum adiol100_autoretry retry_en,
				  enum adiol100_voltage_threshold tx_vthr_h,
				  enum adiol100_voltage_threshold tx_vthr_l,
				  enum adiol100_voltage_threshold rx_vthr_h,
				  enum adiol100_voltage_threshold rx_vthr_l)
{
	uint16_t reg;
	uint16_t val = 0;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_CQCURLIM_A;
	else
		reg = ADIOL100_REG_CQCURLIM_B;

	val = no_os_field_prep(ADIOL100_CQVTHRH_MSK, tx_vthr_h) |
	      no_os_field_prep(ADIOL100_CQVTHRL_MSK, tx_vthr_l) |
	      no_os_field_prep(ADIOL100_RXVTHRH_MSK, rx_vthr_h) |
	      no_os_field_prep(ADIOL100_RXVTHRL_MSK, rx_vthr_l) |
	      no_os_field_prep(ADIOL100_CQCL_MSK, current_limit) |
	      no_os_field_prep(ADIOL100_CLBL_MSK, blanking) |
	      no_os_field_prep(ADIOL100_ARTTMO_MSK, retry_tmo) |
	      no_os_field_prep(ADIOL100_ARTEN, retry_en);

	return adiol100_write(dev, reg, val);
}

/**
 * @brief Configure the L+ sensor supply: enable and reverse polarity protection.
 * @param dev    - The device structure.
 * @param ch     - Channel selection (A or B).
 * @param enable - Enable or disable L+ supply.
 * @param rev_en - Enable or disable reverse polarity protection.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_lp(struct adiol100_dev *dev, enum adiol100_channel ch,
		       enum adiol100_lp_en enable,
		       enum adiol100_lp_rev rev_en)
{
	uint16_t reg;
	uint16_t mask;
	uint16_t val = 0;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_LPCFG_A;
	else
		reg = ADIOL100_REG_LPCFG_B;

	mask = ADIOL100_LPEN | ADIOL100_LPFETREVEN;

	val = no_os_field_prep(ADIOL100_LPEN, enable) |
	      no_os_field_prep(ADIOL100_LPFETREVEN, rev_en);

	return adiol100_update(dev, reg, mask, val);
}

/**
 * @brief Configure L+ FET protection: current, power, timeouts, slope, retry.
 * @param dev        - The device structure.
 * @param ch         - Channel selection (A or B).
 * @param cl_nom     - Nominal current limit (LPCfg, 8-bit, 20mA/step with 10mOhm Rsense).
 * @param pwr_max    - Maximum power dissipation (8-bit, 1W/step).
 * @param curr_max   - Maximum current (8-bit, 20mA/step).
 * @param curr_min   - Minimum current at turn-on (8-bit, 20mA/step).
 * @param ol_timeout - Overload timeout (8-bit, 2ms/step).
 * @param cl_timeout - Current limit timeout (8-bit, 2ms/step).
 * @param slope      - Minimum voltage slope (8-bit, 19.5V/s per step).
 * @param slope_bl   - Slope blanking time (8-bit, 2ms/step).
 * @param ar_time    - Autoretry time (6-bit, 25ms/step).
 * @param ar_count   - Autoretry count (4-bit, 0 = unlimited).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_lp_protection(struct adiol100_dev *dev,
				  enum adiol100_channel ch,
				  uint8_t cl_nom, uint8_t pwr_max,
				  uint8_t curr_max, uint8_t curr_min,
				  uint8_t ol_timeout, uint8_t cl_timeout,
				  uint8_t slope, uint8_t slope_bl,
				  uint8_t ar_time, uint8_t ar_count)
{
	uint16_t val;
	int ret;

	uint16_t lpcfg_reg, pwrcfg_reg, currcfg_reg;
	uint16_t protect_reg, slope_reg, retry_reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A) {
		lpcfg_reg   = ADIOL100_REG_LPCFG_A;
		pwrcfg_reg  = ADIOL100_REG_LPFETPWRCFG_A;
		currcfg_reg = ADIOL100_REG_LPCURRENTCFG_A;
		protect_reg = ADIOL100_REG_LPFETPROTECT_A;
		slope_reg   = ADIOL100_REG_LPSLOPE_A;
		retry_reg   = ADIOL100_REG_LPRETRY_A;
	} else {
		lpcfg_reg   = ADIOL100_REG_LPCFG_B;
		pwrcfg_reg  = ADIOL100_REG_LPFETPWRCFG_B;
		currcfg_reg = ADIOL100_REG_LPCURRENTCFG_B;
		protect_reg = ADIOL100_REG_LPFETPROTECT_B;
		slope_reg   = ADIOL100_REG_LPSLOPE_B;
		retry_reg   = ADIOL100_REG_LPRETRY_B;
	}

	/* LPCfg — nominal current limit */
	ret = adiol100_update(dev, lpcfg_reg, ADIOL100_LPCLNOM_MSK,
			      no_os_field_prep(ADIOL100_LPCLNOM_MSK, cl_nom));
	if (ret)
		return ret;

	/* LPFetPwrCfg */
	ret = adiol100_update(dev, pwrcfg_reg, ADIOL100_LPFETPWRMAX_MSK,
			      no_os_field_prep(ADIOL100_LPFETPWRMAX_MSK, pwr_max));
	if (ret)
		return ret;

	/* LPCurrentCfg */
	val = no_os_field_prep(ADIOL100_LPCURRMAX_MSK, curr_max) |
	      no_os_field_prep(ADIOL100_LPCURRMIN_MSK, curr_min);
	ret = adiol100_update(dev, currcfg_reg,
			      ADIOL100_LPCURRMAX_MSK | ADIOL100_LPCURRMIN_MSK, val);
	if (ret)
		return ret;

	/* LPFETProtect */
	val = no_os_field_prep(ADIOL100_LPOLTIMOUT_MSK, ol_timeout) |
	      no_os_field_prep(ADIOL100_LPCLTIMOUT_MSK, cl_timeout);
	ret = adiol100_update(dev, protect_reg,
			      ADIOL100_LPOLTIMOUT_MSK | ADIOL100_LPCLTIMOUT_MSK, val);
	if (ret)
		return ret;

	/* LPSlope */
	val = no_os_field_prep(ADIOL100_LPSLOPE_MSK, slope) |
	      no_os_field_prep(ADIOL100_LPSLOPEBL_MSK, slope_bl);
	ret = adiol100_update(dev, slope_reg,
			      ADIOL100_LPSLOPE_MSK | ADIOL100_LPSLOPEBL_MSK, val);
	if (ret)
		return ret;

	/* LPRetry */
	val = no_os_field_prep(ADIOL100_LPARTIM_MSK, ar_time) |
	      no_os_field_prep(ADIOL100_LPAR_MSK, ar_count);
	return adiol100_update(dev, retry_reg,
			       ADIOL100_LPARTIM_MSK | ADIOL100_LPAR_MSK, val);
}

/**
 * @brief Configure CQ external high-side FET protection.
 * @param dev        - The device structure.
 * @param ch         - Channel selection (A or B).
 * @param cl_nom     - Nominal current limit (CQExtCfg, 8-bit, 20mA/step with 10mOhm Rsense).
 * @param pwr_max    - Maximum power dissipation (8-bit, 1W/step).
 * @param curr_max   - Maximum current (8-bit, 20mA/step).
 * @param curr_min   - Minimum current at turn-on (8-bit, 20mA/step).
 * @param ol_timeout - Overload timeout (8-bit, 2ms/step).
 * @param cl_timeout - Current limit timeout (8-bit, 2ms/step).
 * @param slope      - Minimum voltage slope (8-bit, 19.5V/s per step).
 * @param slope_bl   - Slope blanking time (8-bit, 2ms/step).
 * @param ar_time    - Autoretry time (6-bit, 25ms/step).
 * @param ar_count   - Autoretry count (4-bit, 0 = unlimited).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_cq_protection_ext(struct adiol100_dev *dev,
				      enum adiol100_channel ch,
				      uint8_t cl_nom, uint8_t pwr_max,
				      uint8_t curr_max, uint8_t curr_min,
				      uint8_t ol_timeout, uint8_t cl_timeout,
				      uint8_t slope, uint8_t slope_bl,
				      uint8_t ar_time, uint8_t ar_count)
{
	uint16_t val;
	int ret;

	uint16_t extcfg_reg, pwrcfg_reg, currcfg_reg;
	uint16_t protect_reg, slope_reg, retry_reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A) {
		extcfg_reg  = ADIOL100_REG_CQEXTCFG_A;
		pwrcfg_reg  = ADIOL100_REG_CQFETPWRCFG_A;
		currcfg_reg = ADIOL100_REG_CQCURRENTCFG_A;
		protect_reg = ADIOL100_REG_CQFETPROTECT_A;
		slope_reg   = ADIOL100_REG_CQSLOPE_A;
		retry_reg   = ADIOL100_REG_CQRETRY_A;
	} else {
		extcfg_reg  = ADIOL100_REG_CQEXTCFG_B;
		pwrcfg_reg  = ADIOL100_REG_CQFETPWRCFG_B;
		currcfg_reg = ADIOL100_REG_CQCURRENTCFG_B;
		protect_reg = ADIOL100_REG_CQFETPROTECT_B;
		slope_reg   = ADIOL100_REG_CQSLOPE_B;
		retry_reg   = ADIOL100_REG_CQRETRY_B;
	}

	/* CQExtCfg — nominal current limit */
	ret = adiol100_update(dev, extcfg_reg, ADIOL100_CQEXTCLNOM_MSK,
			      no_os_field_prep(ADIOL100_CQEXTCLNOM_MSK, cl_nom));
	if (ret)
		return ret;

	/* CQFETPwrCfg */
	ret = adiol100_update(dev, pwrcfg_reg, ADIOL100_CQFETPWRMAX_MSK,
			      no_os_field_prep(ADIOL100_CQFETPWRMAX_MSK, pwr_max));
	if (ret)
		return ret;

	/* CQCurrentCfg */
	val = no_os_field_prep(ADIOL100_CQCURRMAX_MSK, curr_max) |
	      no_os_field_prep(ADIOL100_CQCURRMIN_MSK, curr_min);
	ret = adiol100_update(dev, currcfg_reg,
			      ADIOL100_CQCURRMAX_MSK | ADIOL100_CQCURRMIN_MSK, val);
	if (ret)
		return ret;

	/* CQFETProtect */
	val = no_os_field_prep(ADIOL100_CQOLTIMOUT_MSK, ol_timeout) |
	      no_os_field_prep(ADIOL100_CQCLTIMOUT_MSK, cl_timeout);
	ret = adiol100_update(dev, protect_reg,
			      ADIOL100_CQOLTIMOUT_MSK | ADIOL100_CQCLTIMOUT_MSK, val);
	if (ret)
		return ret;

	/* CQFETSlope */
	val = no_os_field_prep(ADIOL100_CQFETSLOPE_MSK, slope) |
	      no_os_field_prep(ADIOL100_CQFETSLOPEBL_MSK, slope_bl);
	ret = adiol100_update(dev, slope_reg,
			      ADIOL100_CQFETSLOPE_MSK | ADIOL100_CQFETSLOPEBL_MSK,
			      val);
	if (ret)
		return ret;

	/* CQRetry */
	val = no_os_field_prep(ADIOL100_CQARTIM_MSK, ar_time) |
	      no_os_field_prep(ADIOL100_CQAR_MSK, ar_count);
	return adiol100_update(dev, retry_reg,
			       ADIOL100_CQARTIM_MSK | ADIOL100_CQAR_MSK, val);
}

/**
 * @brief Configure the digital input (DICfgA/B).
 * @param dev           - The device structure.
 * @param ch            - Channel selection (A or B).
 * @param iec3th        - IEC 61131-2 type 2/3 threshold select.
 * @param source_sink   - Current sink or source select.
 * @param sink_sel      - Sink/source current level.
 * @param glitch_filter - Glitch filter setting.
 * @param inv_di        - Invert DI logic output.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_di(struct adiol100_dev *dev, enum adiol100_channel ch,
		       enum adiol100_iec3th iec3th,
		       enum adiol100_source_sink source_sink,
		       enum adiol100_sink_sel sink_sel,
		       enum adiol100_glitch_filter glitch_filter,
		       enum adiol100_inv_di inv_di)
{
	uint16_t reg;
	uint16_t mask;
	uint16_t val;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_DICFG_A;
	else
		reg = ADIOL100_REG_DICFG_B;

	mask = ADIOL100_IEC3THDI | ADIOL100_SOURCESINKDI |
	       ADIOL100_SINKSELDI_MSK | ADIOL100_GLITCHFILTERDI_MSK |
	       ADIOL100_INVDI;
	val = no_os_field_prep(ADIOL100_IEC3THDI, iec3th) |
	      no_os_field_prep(ADIOL100_SOURCESINKDI, source_sink) |
	      no_os_field_prep(ADIOL100_SINKSELDI_MSK, sink_sel) |
	      no_os_field_prep(ADIOL100_GLITCHFILTERDI_MSK, glitch_filter) |
	      no_os_field_prep(ADIOL100_INVDI, inv_di);

	return adiol100_update(dev, reg, mask, val);
}

/**
 * @brief Configure the IO-Link framer (FramCtrl1 + FramCtrl2).
 * @param dev           - The device structure.
 * @param ch            - Channel selection (A or B).
 * @param ins_chks      - Enable or disable checksum insertion.
 * @param framer_en     - Enable or disable the framer.
 * @param ckt_err_inh   - Suppress or send message on CKT error.
 * @param msg_repeat    - Auto-repeat last message if FIFO not reloaded.
 * @param bdelay        - Additional byte delay (0–3 TBIT).
 * @param ddelay        - Device answer delay. Wait time = 4 + ddelay * 2
 *                        TBIT. Set 3 for IO-Link standard (10 TBIT).
 *                        Range 0–255.
 * @param tsize_err_inh - Inhibit TX size error checking.
 * @param uart_par       - UART parity bit enable.
 * @param uart_baud      - UART baud rate (ignored in IO-Link mode).
 * @param uart_en        - UART mode enable (0 for IO-Link mode).
 * @param safe_pulse_det - Enable safety pulse detection.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_framer(struct adiol100_dev *dev, enum adiol100_channel ch,
			   enum adiol100_ins_chks ins_chks,
			   enum adiol100_framer framer_en,
			   enum adiol100_ckt_err_inh ckt_err_inh,
			   enum adiol100_msg_repeat msg_repeat,
			   enum adiol100_bdelay bdelay,
			   uint8_t ddelay,
			   enum adiol100_tsize_err_inh tsize_err_inh,
			   enum adiol100_uart_par uart_par,
			   enum adiol100_uart_baud uart_baud,
			   enum adiol100_uart_en uart_en,
			   enum adiol100_safe_pulse_det safe_pulse_det)
{
	uint16_t fc1_reg, fc2_reg;
	uint16_t mask;
	uint16_t val;
	int ret;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A) {
		fc1_reg = ADIOL100_REG_FRAMCTRL1_A;
		fc2_reg = ADIOL100_REG_FRAMCTRL2_A;
	} else {
		fc1_reg = ADIOL100_REG_FRAMCTRL1_B;
		fc2_reg = ADIOL100_REG_FRAMCTRL2_B;
	}

	mask = ADIOL100_UARTPAREN | ADIOL100_SAFEPULSDET |
	       ADIOL100_INSCHKS | ADIOL100_UARTBAUD_MSK |
	       ADIOL100_UARTEN | ADIOL100_FRAMEREN;
	val = no_os_field_prep(ADIOL100_UARTPAREN, uart_par) |
	      no_os_field_prep(ADIOL100_SAFEPULSDET, safe_pulse_det) |
	      no_os_field_prep(ADIOL100_INSCHKS, ins_chks) |
	      no_os_field_prep(ADIOL100_UARTBAUD_MSK, uart_baud) |
	      no_os_field_prep(ADIOL100_UARTEN, uart_en) |
	      no_os_field_prep(ADIOL100_FRAMEREN, framer_en);

	ret = adiol100_update(dev, fc1_reg, mask, val);
	if (ret)
		return ret;

	mask = ADIOL100_TSIZEERRINH | ADIOL100_CKTERRINH |
	       ADIOL100_MSGREPEAT | ADIOL100_BDELAY_MSK |
	       ADIOL100_DDELAY_MSK;
	val = no_os_field_prep(ADIOL100_TSIZEERRINH, tsize_err_inh) |
	      no_os_field_prep(ADIOL100_CKTERRINH, ckt_err_inh) |
	      no_os_field_prep(ADIOL100_MSGREPEAT, msg_repeat) |
	      no_os_field_prep(ADIOL100_BDELAY_MSK, bdelay) |
	      no_os_field_prep(ADIOL100_DDELAY_MSK, ddelay);

	return adiol100_update(dev, fc2_reg, mask, val);
}

/**
 * @brief Generate a wake-up pulse (WURQ) on a channel.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_wakeup_request(struct adiol100_dev *dev, enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		reg = ADIOL100_REG_FRAMCTRL1_B;

	return adiol100_update(dev, reg, ADIOL100_WUPULS, ADIOL100_WUPULS);
}

/**
 * @brief Clear the establish-communication fail counter in StatusA/B.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_clear_estcom_fails(struct adiol100_dev *dev,
				enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		reg = ADIOL100_REG_FRAMCTRL1_B;

	return adiol100_update(dev, reg, ADIOL100_ESTCOMFACLR,
			       ADIOL100_ESTCOMFACLR);
}

/**
 * @brief Configure trigger assignment for a channel.
 * @param dev              - The device structure.
 * @param ch               - Channel selection (A or B).
 * @param auto_cycler_dis  - Auto-disable cycler on COMLOST.
 * @param trig_val         - Trigger value (0–15). 0 is global trigger.
 * @param trig_en          - Enable SPI-based trigger synchronization.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_trigger(struct adiol100_dev *dev, enum adiol100_channel ch,
			    enum adiol100_auto_cycler_dis auto_cycler_dis,
			    enum adiol100_trig_val trig_val,
			    enum adiol100_trig_en trig_en)
{
	uint16_t reg;
	uint16_t mask;
	uint16_t val;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_TRIGASSIGN_A;
	else
		reg = ADIOL100_REG_TRIGASSIGN_B;

	mask = ADIOL100_AUTOCYCLERDIS | ADIOL100_TRIGA_MSK | ADIOL100_TRIGEN;
	val = no_os_field_prep(ADIOL100_AUTOCYCLERDIS, auto_cycler_dis) |
	      no_os_field_prep(ADIOL100_TRIGA_MSK, trig_val) |
	      no_os_field_prep(ADIOL100_TRIGEN, trig_en);

	return adiol100_update(dev, reg, mask, val);
}

/**
 * @brief Fire an SPI trigger to start transmission on matching channels.
 * @param dev      - The device structure.
 * @param trig_val - Trigger value (0–15).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_fire_trigger(struct adiol100_dev *dev,
			  enum adiol100_trig_val trig_val)
{
	if (!dev)
		return -ENODEV;

	return adiol100_update(dev, ADIOL100_REG_TRIGGER,
			       ADIOL100_TRIGGER_MSK,
			       no_os_field_prep(ADIOL100_TRIGGER_MSK, trig_val));
}

/**
 * @brief Synchronize LED drivers across multiple devices.
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_led_sync(struct adiol100_dev *dev)
{
	if (!dev)
		return -ENODEV;

	return adiol100_update(dev, ADIOL100_REG_TRIGGER,
			       ADIOL100_LEDSYNC, ADIOL100_LEDSYNC);
}

/**
 * @brief Set the SPI burst length for FIFO access.
 * @param dev       - The device structure.
 * @param ch        - Channel selection (A or B).
 * @param write_len - Number of bytes in the write burst.
 * @param read_len  - Number of bytes in the read burst.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_set_burst_len(struct adiol100_dev *dev, enum adiol100_channel ch,
			   uint8_t write_len, uint8_t read_len)
{
	uint16_t reg;
	uint16_t val;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_SPIFIFO_A_BURST;
	else
		reg = ADIOL100_REG_SPIFIFO_B_BURST;

	val = no_os_field_prep(ADIOL100_BURST_RDLEN_MSK, read_len) |
	      no_os_field_prep(ADIOL100_BURST_WRLEN_MSK, write_len);

	return adiol100_write(dev, reg, val);
}

/**
 * @brief Get the communication rate determined by EstCom (COM1/2/3).
 * @param dev   - The device structure.
 * @param ch    - Channel selection (A or B).
 * @param comrt - Pointer to store the COM rate value (1, 2, or 3).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_get_comrt(struct adiol100_dev *dev, enum adiol100_channel ch,
		       uint8_t *comrt)
{
	uint16_t reg;
	uint16_t val;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!comrt)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		reg = ADIOL100_REG_FRAMCTRL1_B;

	ret = adiol100_read(dev, reg, &val);
	if (ret)
		return ret;

	*comrt = no_os_field_get(ADIOL100_COMRT_MSK, val);
	return 0;
}

/**
 * @brief Set the IO-Link cycle timer value.
 * @param dev   - The device structure.
 * @param ch    - Channel selection (A or B).
 * @param value - IO-Link encoded cycle time byte.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_set_cycle_tmr(struct adiol100_dev *dev, enum adiol100_channel ch,
			   uint8_t value)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_CYCLTMR_A;
	else
		reg = ADIOL100_REG_CYCLTMR_B;

	return adiol100_update(dev, reg, ADIOL100_CYCLTMR_MSK,
			       no_os_field_prep(ADIOL100_CYCLTMR_MSK, value));
}

/**
 * @brief Get the current cycle timer register value.
 * @param dev   - The device structure.
 * @param ch    - Channel selection (A or B).
 * @param value - Pointer to store the cycle timer value.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_get_cycle_tmr(struct adiol100_dev *dev, enum adiol100_channel ch,
			   uint16_t *value)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (!value)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_CYCLTMR_A;
	else
		reg = ADIOL100_REG_CYCLTMR_B;

	return adiol100_read(dev, reg, value);
}

/**
 * @brief Enable the cycle timer for autonomous cyclic operation.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_enable_cycle_timer(struct adiol100_dev *dev,
				enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		reg = ADIOL100_REG_FRAMCTRL1_B;

	return adiol100_update(dev, reg, ADIOL100_CYCLETMREN, ADIOL100_CYCLETMREN);
}

/**
 * @brief Disable the cycle timer.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_disable_cycle_timer(struct adiol100_dev *dev,
				 enum adiol100_channel ch)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		reg = ADIOL100_REG_FRAMCTRL1_B;

	return adiol100_update(dev, reg, ADIOL100_CYCLETMREN, 0);
}

/**
 * @brief Read and accumulate channel interrupt flags.
 *
 * @param dev   - The device structure.
 * @param ch    - Channel selection (A or B).
 * @param flags - Pointer to store the accumulated interrupt flags.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_get_channel_irq(struct adiol100_dev *dev, enum adiol100_channel ch,
			     uint16_t *flags)
{
	uint16_t reg;
	uint16_t hw_flags;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!flags)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_INTERRUPT_A;
	else
		reg = ADIOL100_REG_INTERRUPT_B;

	ret = adiol100_read(dev, reg, &hw_flags);
	if (ret)
		return ret;

	dev->irq_ch_flags[ch] |= hw_flags;
	*flags = dev->irq_ch_flags[ch];

	return 0;
}

/**
 * @brief Read and accumulate global interrupt flags.
 *
 * @param dev   - The device structure.
 * @param flags - Pointer to store the accumulated interrupt flags.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_get_global_irq(struct adiol100_dev *dev, uint16_t *flags)
{
	uint16_t hw_flags;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!flags)
		return -EINVAL;

	ret = adiol100_read(dev, ADIOL100_REG_INTERRUPTG, &hw_flags);
	if (ret)
		return ret;

	dev->irq_global_flags |= hw_flags;
	*flags = dev->irq_global_flags;

	return 0;
}

/**
 * @brief Clear specific bits from the accumulated channel interrupt flags.
 * @param dev  - The device structure.
 * @param ch   - Channel selection (A or B).
 * @param mask - Bitmask of flags to clear.
 */
void adiol100_clear_channel_irq(struct adiol100_dev *dev,
				enum adiol100_channel ch, uint16_t mask)
{
	dev->irq_ch_flags[ch] &= ~mask;
}

/**
 * @brief Clear specific bits from the accumulated global interrupt flags.
 * @param dev  - The device structure.
 * @param mask - Bitmask of flags to clear.
 */
void adiol100_clear_global_irq(struct adiol100_dev *dev, uint16_t mask)
{
	dev->irq_global_flags &= ~mask;
}

/**
 * @brief Set the global interrupt enable mask.
 * @param dev  - The device structure.
 * @param mask - Bitmask of interrupts to enable.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_enable_global_irq(struct adiol100_dev *dev, uint16_t mask)
{
	if (!dev)
		return -ENODEV;

	return adiol100_write(dev, ADIOL100_REG_INTERRUPTG_EN, mask);
}

/**
 * @brief Set the channel interrupt enable mask.
 * @param dev  - The device structure.
 * @param ch   - Channel selection (A or B).
 * @param mask - Bitmask of interrupts to enable.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_enable_channel_irq(struct adiol100_dev *dev,
				enum adiol100_channel ch, uint16_t mask)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_INTEN_A;
	else
		reg = ADIOL100_REG_INTEN_B;

	return adiol100_write(dev, reg, mask);
}

/**
 * @brief Read the RxFIFO status register (level + error flags).
 * @param dev   - The device structure.
 * @param ch    - Channel selection (A or B).
 * @param flags - Pointer to store the status flags.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_get_fifo_status(struct adiol100_dev *dev, enum adiol100_channel ch,
			     uint16_t *flags)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (!flags)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_RXFIFOSTAT_A;
	else
		reg = ADIOL100_REG_RXFIFOSTAT_B;

	return adiol100_read(dev, reg, flags);
}

/**
 * @brief Read the channel status register.
 * @param dev   - The device structure.
 * @param ch    - Channel selection (A or B).
 * @param flags - Pointer to store the status flags.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_get_status(struct adiol100_dev *dev, enum adiol100_channel ch,
			uint16_t *flags)
{
	uint16_t reg;

	if (!dev)
		return -ENODEV;

	if (!flags)
		return -EINVAL;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_STATUS_A;
	else
		reg = ADIOL100_REG_STATUS_B;

	return adiol100_read(dev, reg, flags);
}

/**
 * @brief Configure the watchdog timer.
 * @param dev      - The device structure.
 * @param timebase - Timer tick period (100us, 500us, or 2ms).
 * @param time     - Timeout multiplier (6-bit, 0–63).
 * @param mode     - SPI activity reset or explicit clear.
 * @param enable   - Enable or disable the watchdog.
 * @param lock     - Lock the watchdog configuration.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_config_watchdog(struct adiol100_dev *dev,
			     enum adiol100_wdg_timebase timebase,
			     uint8_t time,
			     enum adiol100_wdg_mode mode,
			     enum adiol100_wdg_en enable,
			     enum adiol100_wdg_lock lock)
{
	uint16_t mask;
	uint16_t val = 0;

	if (!dev)
		return -ENODEV;

	mask = ADIOL100_WDGTIMEBASE_MSK | ADIOL100_WDGTIME_MSK |
	       ADIOL100_WDGLOCK | ADIOL100_WDGMODE |
	       ADIOL100_WDGENABLE;

	val = no_os_field_prep(ADIOL100_WDGTIMEBASE_MSK, timebase) |
	      no_os_field_prep(ADIOL100_WDGTIME_MSK, time) |
	      no_os_field_prep(ADIOL100_WDGMODE, mode) |
	      no_os_field_prep(ADIOL100_WDGENABLE, enable) |
	      no_os_field_prep(ADIOL100_WDGLOCK, lock);

	return adiol100_update(dev, ADIOL100_REG_WATCHDOG, mask, val);
}

/**
 * @brief Clear the watchdog timer (write-1-to-clear).
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_clear_watchdog(struct adiol100_dev *dev)
{
	if (!dev)
		return -ENODEV;

	return adiol100_update(dev, ADIOL100_REG_WATCHDOG,
			       ADIOL100_WDGCLEAR, ADIOL100_WDGCLEAR);
}

/**
 * @brief Read a raw 13-bit global ADC measurement (V24 voltage or temperature).
 * @param dev    - The device structure.
 * @param source - Global ADC source (V24_VOLT/MIN/MAX or TEMP/MIN/MAX).
 * @param value  - Raw 13-bit value (2's complement).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read_adc_global(struct adiol100_dev *dev,
			     enum adiol100_adc_global source, uint16_t *value)
{
	uint16_t reg = (uint16_t)source;
	uint16_t raw;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!value)
		return -EINVAL;

	ret = adiol100_read(dev, reg, &raw);
	if (ret)
		return ret;

	*value = raw & ADIOL100_ADC_DATA_MSK;
	return 0;
}

/**
 * @brief Read a raw 13-bit per-channel ADC measurement (CQ/LP voltage or current).
 * @param dev    - The device structure.
 * @param source - Per-channel ADC source (CQ_VOLT/CUR or LP_VOLT/CUR with MIN/MAX).
 * @param ch     - Channel selection (A or B).
 * @param value  - Raw 13-bit value (2's complement).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_read_adc_chan(struct adiol100_dev *dev,
			   enum adiol100_adc_chan source,
			   enum adiol100_channel ch, uint16_t *value)
{
	uint16_t reg = (uint16_t)source;
	uint16_t raw;
	int ret;

	if (!dev)
		return -ENODEV;

	if (!value)
		return -EINVAL;

	if (ch == ADIOL100_CH_B)
		reg += ADIOL100_ADC_CHB_OFFSET;

	ret = adiol100_read(dev, reg, &raw);
	if (ret)
		return ret;

	*value = raw & ADIOL100_ADC_DATA_MSK;
	return 0;
}

/**
 * @brief Reset all ADC min/max statistics (V24, Temp, CQ and LP for both channels).
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_reset_adc_stats(struct adiol100_dev *dev)
{
	if (!dev)
		return -ENODEV;

	uint16_t mask = ADIOL100_TEMPRESSTAT | ADIOL100_RESV24STAT |
			ADIOL100_RESLPSTATB | ADIOL100_RESLPSTATA |
			ADIOL100_RESCQSTATB | ADIOL100_RESCQSTATA;

	return adiol100_update(dev, ADIOL100_REG_CQMEASCONF, mask, mask);
}

/**
 * @brief Set the brightness for one LED.
 * @param dev       - The device structure.
 * @param led       - LED index (1–4).
 * @param red_bgt   - Red brightness (see enum adiol100_led_brightness).
 * @param green_bgt - Green brightness (see enum adiol100_led_brightness).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_set_led_brightness(struct adiol100_dev *dev, enum adiol100_led led,
				enum adiol100_led_brightness red_bgt,
				enum adiol100_led_brightness green_bgt)
{
	uint16_t reg;
	uint16_t mask;
	uint16_t val;

	if (!dev)
		return -ENODEV;

	switch (led) {
	case ADIOL100_LED1:
		reg = ADIOL100_REG_LED12BGT;
		mask = ADIOL100_LED_LO_GREEN_MSK | ADIOL100_LED_LO_RED_MSK;
		val = no_os_field_prep(ADIOL100_LED_LO_GREEN_MSK, green_bgt) |
		      no_os_field_prep(ADIOL100_LED_LO_RED_MSK, red_bgt);
		break;
	case ADIOL100_LED2:
		reg = ADIOL100_REG_LED12BGT;
		mask = ADIOL100_LED_HI_GREEN_MSK | ADIOL100_LED_HI_RED_MSK;
		val = no_os_field_prep(ADIOL100_LED_HI_GREEN_MSK, green_bgt) |
		      no_os_field_prep(ADIOL100_LED_HI_RED_MSK, red_bgt);
		break;
	case ADIOL100_LED3:
		reg = ADIOL100_REG_LED34BGT;
		mask = ADIOL100_LED_LO_GREEN_MSK | ADIOL100_LED_LO_RED_MSK;
		val = no_os_field_prep(ADIOL100_LED_LO_GREEN_MSK, green_bgt) |
		      no_os_field_prep(ADIOL100_LED_LO_RED_MSK, red_bgt);
		break;
	case ADIOL100_LED4:
		reg = ADIOL100_REG_LED34BGT;
		mask = ADIOL100_LED_HI_GREEN_MSK | ADIOL100_LED_HI_RED_MSK;
		val = no_os_field_prep(ADIOL100_LED_HI_GREEN_MSK, green_bgt) |
		      no_os_field_prep(ADIOL100_LED_HI_RED_MSK, red_bgt);
		break;
	default:
		return -EINVAL;
	}

	return adiol100_update(dev, reg, mask, val);
}

/**
 * @brief Set the blink sequence for one LED.
 * @param dev       - The device structure.
 * @param led       - LED index (1–4).
 * @param red_seq   - Red blink pattern (see enum adiol100_led_seq or custom).
 * @param green_seq - Green blink pattern (see enum adiol100_led_seq or custom).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_set_led_sequence(struct adiol100_dev *dev, enum adiol100_led led,
			      enum adiol100_led_seq red_seq,
			      enum adiol100_led_seq green_seq)
{
	uint16_t rseq_reg, gseq_reg;
	int ret;

	if (!dev)
		return -ENODEV;

	switch (led) {
	case ADIOL100_LED1:
		rseq_reg = ADIOL100_REG_LED1RSEQ;
		break;
	case ADIOL100_LED2:
		rseq_reg = ADIOL100_REG_LED2RSEQ;
		break;
	case ADIOL100_LED3:
		rseq_reg = ADIOL100_REG_LED3RSEQ;
		break;
	case ADIOL100_LED4:
		rseq_reg = ADIOL100_REG_LED4RSEQ;
		break;
	default:
		return -EINVAL;
	}
	gseq_reg = rseq_reg + ADIOL100_LED_GSEQ_REG_OFFSET;

	ret = adiol100_write(dev, rseq_reg, red_seq);
	if (ret)
		return ret;

	return adiol100_write(dev, gseq_reg, green_seq);
}

/**
 * @brief Set the operating mode for one LED.
 * @param dev  - The device structure.
 * @param led  - LED index (1–4).
 * @param mode - Operating mode (see enum adiol100_led_mode).
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_set_led_mode(struct adiol100_dev *dev, enum adiol100_led led,
			  enum adiol100_led_mode mode)
{
	uint16_t mask;

	if (!dev)
		return -ENODEV;

	switch (led) {
	case ADIOL100_LED1:
		mask = ADIOL100_LED1CFG_MSK;
		break;
	case ADIOL100_LED2:
		mask = ADIOL100_LED2CFG_MSK;
		break;
	case ADIOL100_LED3:
		mask = ADIOL100_LED3CFG_MSK;
		break;
	case ADIOL100_LED4:
		mask = ADIOL100_LED4CFG_MSK;
		break;
	default:
		return -EINVAL;
	}

	return adiol100_update(dev, ADIOL100_REG_LEDCONFIG, mask,
			       no_os_field_prep(mask, mode));
}

/**
 * @brief Turn off all four LEDs by clearing their sequences and resetting modes.
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int adiol100_reset_leds(struct adiol100_dev *dev)
{
	int ret;
	int i;

	if (!dev)
		return -ENODEV;

	for (i = ADIOL100_LED1; i <= ADIOL100_LED4; i++) {
		ret = adiol100_set_led_sequence(dev, i, ADIOL100_LED_SEQ_OFF,
						ADIOL100_LED_SEQ_OFF);
		if (ret)
			return ret;

		ret = adiol100_set_led_mode(dev, i, ADIOL100_LED_BLINK);
		if (ret)
			return ret;
	}

	return 0;
}

/**
 * @brief Run EstablishCommunication: reset FIFOs, set EstCom, poll for result.
 * @param dev - The device structure.
 * @param ch  - Channel selection (A or B).
 * @return 0 on success, -ENODEV if no device responded, -ETIMEDOUT on timeout.
 */
int adiol100_estcom(struct adiol100_dev *dev, enum adiol100_channel ch)
{
	uint16_t reg;
	int ret;

	if (!dev)
		return -ENODEV;

	if (ch == ADIOL100_CH_A)
		reg = ADIOL100_REG_FRAMCTRL1_A;
	else
		reg = ADIOL100_REG_FRAMCTRL1_B;

	ret = adiol100_update(dev, reg, ADIOL100_CQSEND, 0);
	if (ret)
		return ret;

	ret = adiol100_disable_cycle_timer(dev, ch);
	if (ret)
		return ret;

	ret = adiol100_reset_tx_fifo(dev, ch);
	if (ret)
		return ret;

	ret = adiol100_reset_rx_fifo(dev, ch);
	if (ret)
		return ret;

	ret = adiol100_update(dev, reg, ADIOL100_ESTCOM, ADIOL100_ESTCOM);
	if (ret)
		return ret;

	uint16_t irq = 0;
	for (int i = 0; i < ADIOL100_ESTCOM_TIMEOUT_MS; i++) {
		no_os_mdelay(1);
		ret = adiol100_get_channel_irq(dev, ch, &irq);
		if (ret)
			return ret;
		if (irq & (ADIOL100_ESTCOMSUCINT | ADIOL100_ESTCOMFAILINT))
			break;
	}

	adiol100_clear_channel_irq(dev, ch,
				   ADIOL100_ESTCOMSUCINT |
				   ADIOL100_ESTCOMFAILINT);

	if (irq & ADIOL100_ESTCOMFAILINT)
		return -ENODEV;

	if (!(irq & ADIOL100_ESTCOMSUCINT))
		return -ETIMEDOUT;

	return 0;
}
