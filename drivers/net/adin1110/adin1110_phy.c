/***************************************************************************//**
 *   @file   adin1110_phy.c
 *   @brief  Source file of the ADIN1110 PHY module.
 *   @author Christine Joy Murillo (christinejoy.murillo@analog.com)
********************************************************************************
 * Copyright 2023(c) Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <errno.h>
#include "adin1110_phy.h"
#include "capi_alloc.h"

/* Forward declarations. */
static int adin1110_check_identity (struct adin1110_phy_desc *desc,
				    uint32_t *model_num, uint32_t *rev_num);
#if defined(ADIN1100)
static int wait_mdio(struct adin1110_phy_desc *desc);
#endif
static int adin1110_phy_hw_init (struct adin1110_phy_desc *desc);
static int adin1110_phy_static_config (struct adin1110_phy_desc *desc,
					       uint32_t model_num, uint32_t rev_num);
static int adin1110_phy_write(struct adin1110_phy_desc *desc, uint32_t reg_addr,
			      uint16_t data);
static int adin1110_phy_read(struct adin1110_phy_desc *desc, uint32_t reg_addr,
			     uint16_t *data);
static void irq_cb (void *pcb_param);

static const uint16_t conv_mse_to_sqi[ADI_PHY_SQI_NUM_ENTRIES - 1] = {
	0x0A74, 0x084E, 0x0698, 0x053D, 0x0429, 0x034E, 0x02A0
};

/*!
 * @brief           PHY device initialization.
 *
 * @param [in]      desc     Device driver handle.
 *
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_init(struct adin1110_phy_desc **desc,
			      struct adin1110_phy_init_param *param)
	{
		int ret = 0;
		struct adin1110_phy_desc    *descriptor;
		struct no_os_callback_desc phy_irq_cb = {
			.callback = irq_cb,
			.event = NO_OS_EVT_GPIO,
			.peripheral = NO_OS_GPIO_IRQ,
		};

		if (desc == NULL || param == NULL)
			return -EINVAL;

		if (param->dev_mem == NULL) {
			descriptor = capi_calloc(1, sizeof(*descriptor));
			if (!descriptor)
				return -ENOMEM;
		} else {
			if (param->mem_size < sizeof(struct adin1110_phy_desc))
				return -EINVAL;

			memset(param->dev_mem, 0, param->mem_size);
			descriptor = (struct adin1110_phy_desc *)param->dev_mem;
		}

		descriptor->dev_mem = param->dev_mem;

		/* Implies state is uninitialized */
		descriptor->phy_addr = param->phy_addr;
		descriptor->irq_pending = false;
		descriptor->read_fn = param->read_fn;
		descriptor->write_fn = param->write_fn;
		/* Set after hw init so MDIO accesses don't re-enable the IRQ early */
		descriptor->irq_ctrl = NULL;
		descriptor->irq_id = param->irq_id;

		/* Reset callback settings */
		descriptor->cb_func = NULL;
		descriptor->cb_events = 0;

		descriptor->adin_device = param->adin_device;

		phy_irq_cb.ctx = descriptor;

		if (param->irq_ctrl) {
			ret = no_os_irq_disable(param->irq_ctrl, param->irq_id);
			if (ret)
				goto free_desc;

			ret = no_os_irq_register_callback(param->irq_ctrl, param->irq_id,
							  &phy_irq_cb);
			if (ret)
				goto free_desc;

			/* INT is active low */
			ret = no_os_irq_trigger_level_set(param->irq_ctrl, param->irq_id,
							  NO_OS_IRQ_EDGE_FALLING);
			if (ret)
				goto unregister_cb;
		}

		ret = adin1110_phy_hw_init(descriptor);
		if (ret != 0) {
			descriptor->state = ADIN1110_PHY_STATE_ERROR;
			goto unregister_cb;
		}

		if (param->irq_ctrl) {
			descriptor->irq_ctrl = param->irq_ctrl;

			ret = no_os_irq_enable(param->irq_ctrl, param->irq_id);
			if (ret)
				goto unregister_cb;

			/* We may have a pending IRQ that will be services as soon as the IRQ is enabled, */
			/* set pending IRQ to false and if needed, service it here. */
			descriptor->irq_pending = false;
		}

		*desc = descriptor;

		return 0;

unregister_cb:
		if (param->irq_ctrl) {
			no_os_irq_disable(param->irq_ctrl, param->irq_id);
			no_os_irq_unregister_callback(param->irq_ctrl, param->irq_id,
						      &phy_irq_cb);
		}
free_desc:
		if (!param->dev_mem)
			capi_free(descriptor);

		return ret;
	}

/*!
 * @brief           PHY device uninitialization.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_remove(struct adin1110_phy_desc *desc)
{
	void *dev_mem;
	int ret;

	if (desc == NULL || (!desc->read_fn && !desc->write_fn &&
			     desc->state == ADIN1110_PHY_STATE_UNINITIALIZED))
		return -EINVAL;

	if (desc->irq_ctrl) {
		struct no_os_callback_desc phy_irq_cb = {
			.callback = irq_cb,
			.ctx = desc,
			.event = NO_OS_EVT_GPIO,
			.peripheral = NO_OS_GPIO_IRQ,
		};

		ret = no_os_irq_disable(desc->irq_ctrl, desc->irq_id);
		if (ret)
			return ret;

		ret = no_os_irq_unregister_callback(desc->irq_ctrl, desc->irq_id,
						    &phy_irq_cb);
		if (ret)
			return ret;
	}

	desc->state = ADIN1110_PHY_STATE_UNINITIALIZED;
	dev_mem = desc->dev_mem;
	if (dev_mem == NULL)
		capi_free(desc);

	return 0;
}


/**
 * @brief Run the hardware initialization sequence again.
 * @param desc - the PHY descriptor
 * @return 0 in case of success, -EINVAL if desc is NULL, negative error code otherwise
 */
int adin1110_phy_reinit_phy(struct adin1110_phy_desc *desc)
{
	if (desc == NULL)
		return -EINVAL;

	return adin1110_phy_hw_init(desc);
}


/*!
 * @brief           Local function called by PHY initialization APIs.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return          - 0
 *                  - EIO
 *
 * @details
 *
 * @sa
 */
static int adin1110_phy_hw_init(struct adin1110_phy_desc *desc)
{
	int ret = 0;
	uint16_t val_16;
	uint32_t irq_mask;
	bool flag;
	int32_t iter;
	uint32_t model_num;
	uint32_t rev_num;

	desc->state = ADIN1110_PHY_STATE_UNINITIALIZED;

#ifdef ADIN1100
	/* Wait until MDIO interface is up, in case this function is called during the powerup sequence of the PHY. */
	ret = wait_mdio(desc);
	if (ret != 0) {
		desc->state = ADIN1110_PHY_STATE_ERROR;
		return ret;
	}
#endif

	/* Checks the identity of the device based on reading of hardware ID registers */
	/* Ensures the device is supported by the driver, otherwise an error is reported. */
	ret = adin1110_check_identity(desc, &model_num, &rev_num);
	if (ret != 0) {
		desc->state = ADIN1110_PHY_STATE_ERROR;
		return ret;
	}

	/* Go to software powerdown, this may already be achieved through pin strap options. */
	/* Note this is not using the driver function because we use a different timeout     */
	/* scheme to account for the powerup sequence of the system included in this step.   */
	val_16 = 1 << ADIN_PHY_CRSM_SFT_PD_CTL_SHIFT;
	ret = adin1110_phy_write(desc, ADIN_PHY_CRSM_SFT_PD_CTL_REG, val_16);
	if (ret != 0)
		return ret;

	iter = ADI_PHY_SYS_RDY_ITER;
	do {
		ret = adin1110_phy_get_software_powerdown(desc, &flag);
		if (ret != 0)
			return ret;
	} while (!flag && (--iter));

	/* Values of event enums are identical to reADIN1110ctive interrupt masks */
	/* Hardware reset and hardware error interrupts are always enabled   */
	irq_mask = ADI_PHY_CRSM_HW_ERROR | ADIN_PHY_CR_IR_MA_HR_RS_EN_MASK |
		   desc->cb_events;
	ret = adin1110_phy_write(desc, ADIN1110_PHY_CRSM_IRQ_MASK_REG, (irq_mask & 0xFFFF));
	if (ret != 0)
		return ret;

	ret = adin1110_phy_write(desc, ADIN_PHY_SUBS_IRQ_MASK_REG,
				 ((irq_mask >> 16) & 0xFFFF));
	if (ret != 0)
		return ret;

	/* Read IRQ status bits to clear them before enabling IRQ. */
	/* Hardware errors could be asserted if for, we don't care about the contents */
	/* so we just discard the read values. */
	ret = adin1110_phy_read(desc, ADIN_PHY_CRSM_IRQ_STAT_REG, &val_16);
	if (ret != 0)
		return ret;

	if (val_16 & ADI_PHY_CRSM_HW_ERROR)
		return -EIO;

	ret = adin1110_phy_read(desc, ADIN_PHY_SUBS_IRQ_STAT_REG, &val_16);
	if (ret != 0)
		return ret;

	desc->irq_pending = false;

	/* Static configuration: default settings that are different from hardware reset values */
	ret = adin1110_phy_static_config(desc, model_num, rev_num);
	if (ret != 0)
		return ret;

	/* Make sure auto-negotiation is enabled. */
	ret = adin1110_phy_an_enable(desc, true);
	if (ret != 0)
		return ret;

	/* At then end of successful initialization, the PHY is in software powerdown. */
	desc->state = ADIN1110_PHY_STATE_SOFTWARE_POWERDOWN;

	return ret;
}

/*
 * @brief
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_register_callback(struct adin1110_phy_desc *desc,
					   eth_callback_t cb_func, uint32_t cb_events, void *cb_param)
{
	int ret = 0;

	desc->cb_func = cb_func;
	desc->cb_events = cb_events;
	desc->cb_param = cb_param;

	/* Values of event enums are identical to reADIN1110ctive interrupt masks */
	/* Hardware reset and hardware error interrupts are always enabled   */
	uint32_t irq_mask = ADI_PHY_CRSM_HW_ERROR |
			    ADIN_PHY_CR_IR_MA_HR_RS_EN_MASK | desc->cb_events;

	ret = adin1110_phy_write(desc, ADIN1110_PHY_CRSM_IRQ_MASK_REG, (irq_mask & 0xFFFF));
	if (ret != 0)
		return ret;

	ret = adin1110_phy_write(desc, ADIN_PHY_SUBS_IRQ_MASK_REG,
				 ((irq_mask >> 16) & 0xFFFF));

	return ret;
}


/*
 * @brief           PHY interrupt callback.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
static void irq_cb(void *pcb_param)
{
	struct adin1110_phy_desc    *desc = (struct adin1110_phy_desc *)pcb_param;

	/* Set this flag to ensure the IRQ is handled before other actions are taken */
	/* The interrupt may be triggered by a hardware reset, in which case the PHY */
	/* will likely need to be reconfigured.                                      */
	/* The flag is cleared when interrupt status registers are read. Taking      */
	/* appropriate action is the responsibility of the caller.                   */
	desc->irq_pending = true;
	if (desc->cb_func != NULL) {
		desc->cb_func(desc->cb_param, 0, NULL);
	}
}

/*
 * @brief           Read interrupt status.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_read_irq_status(struct adin1110_phy_desc *desc,
					 uint32_t *status)
{
	int ret = 0;
	uint16_t val_16;

	*status = 0;

	ret = adin1110_phy_read(desc, ADIN_PHY_CRSM_IRQ_STAT_REG, &val_16);
	if (ret != 0) {
		return ret;
	} else {
		*status = val_16;

		ret = adin1110_phy_read(desc, ADIN_PHY_SUBS_IRQ_STAT_REG, &val_16);
		if (ret != 0) {
			/* Only CRSM_IRQ_STATUS values returned are valid */
			ret = -EIO;
		}
		*status |= (val_16 << 16);

		desc->irq_pending = false;
	}

	return ret;
}

/**************************************************/
/***                                            ***/
/***                Configuration               ***/
/***                                            ***/
/**************************************************/

/*
 * @brief           Configure the advertised transmit operating mode for auto-negotiation.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_an_adv_tx_mode(struct adin1110_phy_desc *desc,
					enum adin1110_phy_an_adv_tx_mode tx_mode)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	ret = adin1110_phy_read(desc, ADIN_PHY_AN_ADV_ABL_H_REG, &val_16);
	if (ret != 0)
		return ret;

	val_16 &= ~(ADIN_PHY_AN_AD_AB_H_B0_T_1_MASK |
		    ADIN_PHY_AN_AD_AB_H_B0_TX_MASK);
	if ((tx_mode == ADIN1110_PHY_AN_ADV_TX_REQ_2P4V)
	    || (tx_mode == ADIN1110_PHY_AN_ADV_TX_REQ_1P0V_ABLE_2P4V))
		val_16 |= (1 << ADIN_PHY_AN_AD_AB_H_B0_TX_SHIFT);

	if (tx_mode == ADIN1110_PHY_AN_ADV_TX_REQ_2P4V)
		val_16 |= (1 << ADIN_PHY_AN_AD_AB_H_B0_T_1_SHIFT);

	ret = adin1110_phy_write(desc, ADIN_PHY_AN_ADV_ABL_H_REG, val_16);

	return ret;
}


/*
 * @brief           Configure the advertised master/slave configuration for auto-negotiation.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_an_adv_mst_slv_cfg(struct adin1110_phy_desc *desc,
					    enum adin1110_phy_an_adv_master_slave_cfg ms_cfg)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	/* Forced/Preferred */
	ret = adin1110_phy_read(desc, ADIN_PHY_AN_ADV_ABL_L_REG, &val_16);
	if (ret != 0)
		return ret;

	val_16 &= ~ADIN_PHY_AN_AD_AB_L_FOR_MS_MASK;
	if ((ms_cfg == ADIN1110_PHY_AN_ADV_FORCED_MASTER)
	    || (ms_cfg == ADIN1110_PHY_AN_ADV_FORCED_SLAVE))
		val_16 |= (1 << ADIN_PHY_AN_AD_AB_L_FOR_MS_SHIFT);

	ret = adin1110_phy_write(desc, ADIN_PHY_AN_ADV_ABL_L_REG, val_16);
	if (ret != 0)
		return ret;

	/* Master/Slave */
	ret = adin1110_phy_read(desc, ADIN_PHY_AN_ADV_ABL_M_REG, &val_16);
	if (ret != 0)
		return ret;

	val_16 &= ~ADIN_PHY_AN_ADV_ABL_M_MST_MASK;
	if ((ms_cfg == ADIN1110_PHY_AN_ADV_FORCED_MASTER)
	    || (ms_cfg == ADIN1110_PHY_AN_ADV_PREFFERED_MASTER))
		val_16 |= (1 << ADIN_PHY_AN_ADV_ABL_M_MST_SHIFT);

	ret = adin1110_phy_write(desc, ADIN_PHY_AN_ADV_ABL_M_REG, val_16);

	return ret;
}

/**************************************************/
/***                                            ***/
/***                  Autoneg                   ***/
/***                                            ***/
/**************************************************/

/*
 * @brief           Enable/disable auto-negotiation.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details         It is STRONGLY recommended to never disable auto-negotiation!
 *
 * @sa
 */
int adin1110_phy_an_enable(struct adin1110_phy_desc *desc, bool enable)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	/* The only other bit in this register is AN_RESTART, need to write 0 to it */
	val_16 = (enable? 1: 0) << ADIN_PHY_AN_CTL_EN_SHIFT;
	ret = adin1110_phy_write(desc, ADIN1110_PHY_AN_CONTROL_REG, val_16);

	return ret;
}

/*
 * @brief           Restart auto-negotiation.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_renegotiate(struct adin1110_phy_desc *desc)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	/* AN_EN should be 1 or AN_RESTART is ignored. Instead of read-modify-write */
	/* and/or reporting an error, we force AN_EN=1.                             */
	val_16 = (1 << ADIN_PHY_AN_CTL_EN_SHIFT) |
		 (1 << ADIN_PHY_AN_CTL_RESTART_SHIFT);
	ret = adin1110_phy_write(desc, ADIN1110_PHY_AN_CONTROL_REG, val_16);

	return ret;
}

/*
 * @brief           Get auto-negotiation status.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_get_an_status(struct adin1110_phy_desc *desc,
				       struct adin1110_phy_an_status *status)
	{
		int ret = 0;
		uint16_t val_16;

		ret = adin1110_phy_read(desc, ADIN1110_PHY_AN_STATUS_REG, &val_16);
		if (ret != 0)
			return ret;

		status->an_complete = (val_16 & ADIN_PHY_AN_STAT_COMPLETE_MASK) >>
				      ADIN_PHY_AN_STAT_COMPLETE_SHIFT;
		if (!status->an_complete)
			return ret;

		/* Use the LL value for the link status. If it indicatesthe link is down,   */
		/* the application will read the link status on its own use GetLinkStatus() */
		status->an_link_status = (val_16 & ADIN_PHY_AN_STAT_LINK_MASK)?
					 ADIN1110_PHY_LINK_STATUS_UP: ADIN1110_PHY_LINK_STATUS_DOWN;

		/* Master/slave resolution */
		ret = adin1110_phy_read(desc, ADIN_PHY_AN_STAT_EXTRA_REG, &val_16);
		if (ret != 0)
			return ret;

		switch ((val_16 & ADIN_PHY_AN_ST_EX_MS_CO_RS_MASK) >>
			ADIN_PHY_AN_ST_EX_MS_CO_RS_SHIFT) {
		case 0:
			status->an_ms_resolution = ADIN1110_PHY_AN_MS_RESOLUTION_NOT_RUN;
			break;

		case 1:
			status->an_ms_resolution = ADIN1110_PHY_AN_MS_RESOLUTION_FAULT;
			break;

		case 2:
			status->an_ms_resolution = ADIN1110_PHY_AN_MS_RESOLUTION_SLAVE;
			break;

		case 3:
			status->an_ms_resolution = ADIN1110_PHY_AN_MS_RESOLUTION_MASTER;
			break;
		}

		switch ((val_16 & ADIN_PHY_AN_ST_EX_TX_LV_RS_MASK) >>
			ADIN_PHY_AN_ST_EX_TX_LV_RS_SHIFT) {
		case 0:
			status->an_tx_mode = ADIN1110_PHY_AN_TX_LEVEL_RESOLUTION_NOT_RUN;
			break;

		case 1:
			status->an_tx_mode = ADIN1110_PHY_AN_TX_LEVEL_RESERVED;
			break;

		case 2:
			status->an_tx_mode = ADIN1110_PHY_AN_TX_LEVEL_1P0V;
			break;

		case 3:
			status->an_tx_mode = ADIN1110_PHY_AN_TX_LEVEL_2P4V;
			break;
		}

		return ret;
	}

/*
 * @brief           Get PHY device capabilities.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_get_capabilities(struct adin1110_phy_desc *desc,
					  uint16_t *capabilities)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	/* Read capabilities and store in driver struct */
	*capabilities = ADIN1110_PHY_CAP_NONE;
	ret = adin1110_phy_read(desc, ADIN1110_PHY_B10L_PMA_STAT_REG, &val_16);
	if (ret == 0) {
		if (val_16 & ADIN_PHY_B0_PM_ST_TX_LV_HI_MASK)
			*capabilities |= ADIN1110_PHY_CAP_TX_HIGH_LEVEL;

		if (val_16 & ADIN_PHY_B0_PM_ST_LB_LO_AB_MASK)
			*capabilities |= ADIN_PHY_CAP_PMA_LOC_LB;
	}

	return ret;
}

/**
 * @brief Write the software power-down control bit and wait until the PHY reports the new state.
 * @param desc - the PHY descriptor
 * @param enable - true to enter power-down, false to exit
 * @return 0 in case of success, -EAGAIN if an IRQ is pending, -ETIME if the state is not reached, negative error code otherwise
 */
static int set_software_powerdown(struct adin1110_phy_desc *desc, bool enable)
{
	int ret = 0;
	uint16_t val_16;
	uint16_t bitval;
	bool swpd;
	int32_t iter = ADIN1110_PHY_SOFT_PD_ITER;

	if (desc->irq_pending)
		return -EAGAIN;

	bitval = (enable)? 1: 0;
	val_16 = bitval << ADIN_PHY_CRSM_SFT_PD_CTL_SHIFT;
	ret = adin1110_phy_write(desc, ADIN_PHY_CRSM_SFT_PD_CTL_REG, val_16);
	if (ret != 0)
		return ret;

	/* Wait with timeout for the PHY device to enter the desired state before returning. */
	do {
		ret = adin1110_phy_get_software_powerdown(desc, &swpd);
	} while ((val_16 != (uint16_t)swpd) && (--iter));

	if (iter <= 0)
		return -ETIME;

	if (enable)
		desc->state = ADIN1110_PHY_STATE_SOFTWARE_POWERDOWN;
	else
		desc->state = ADIN1110_PHY_STATE_OPERATION;

	return ret;
}

/*
 * @brief           Enter software powerdown.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_enter_software_powerdown(struct adin1110_phy_desc *desc)
{
	return set_software_powerdown(desc, true);
}

/*
 * @brief           Exit software powerdown.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_exit_software_powerdown(struct adin1110_phy_desc *desc)
{
	return set_software_powerdown(desc, false);
}

/*
 * @brief           Get powerdown status.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_get_software_powerdown(struct adin1110_phy_desc *desc,
						bool *enable)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	val_16 = 0;
	ret = adin1110_phy_read(desc, ADIN1110_PHY_CRSM_STAT_REG, &val_16);
	if (ret != 0)
		return -EIO;

	*enable = ((val_16 & ADIN_PHY_CR_STA_SFT_PD_RDY_MASK) ==
		   (1 << ADIN_PHY_CR_STA_SFT_PD_RDY_SHIFT));

	return ret;
}

/*
 * @brief           Get link status.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_get_link_status(struct adin1110_phy_desc *desc,
					 enum adin1110_phy_link_status *status)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	/* Default to link down, applicable when there are errors, */
	/* such as MDIO communication errors.                      */
	*status = ADIN1110_PHY_LINK_STATUS_DOWN;

	/* Reading AN_STATUS register clears all latched bits, take this into account */
	ret = adin1110_phy_read(desc, ADIN1110_PHY_AN_STATUS_REG, &val_16);
	if (ret == 0) {
		if (val_16 & ADIN_PHY_AN_STAT_LINK_MASK) {
			*status = ADIN1110_PHY_LINK_STATUS_UP;
		} else {
			/* Read it again, first record the dropped link in the stats  */
			desc->stats.link_dropped++;
			ret = adin1110_phy_read(desc, ADIN1110_PHY_AN_STATUS_REG, &val_16);
			if (ret == 0)
				*status = (val_16 & ADIN_PHY_AN_STAT_LINK_MASK)? ADIN1110_PHY_LINK_STATUS_UP:
					  ADIN1110_PHY_LINK_STATUS_DOWN;
		}
	}
	return ret;
}


/*
 * @brief           Static configuration of the PHY.
 *
 * @param [in]      desc     Device driver handle.
 * @return
 *
 * @details         This function is called during the initialization of the driver
 *                  or after a reset event. It configures a subset of the PHY registers
 *                  to change the default behaviour of the device, increase performance, etc.
 *
 * @sa
 */
static int adin1110_phy_static_config(struct adin1110_phy_desc *desc,
					      uint32_t model_num, uint32_t rev_num)
{
	int    ret = 0;

	if (rev_num == 0) {

		ret = adin1110_phy_write(desc, 0x1E8C81, 0x0001);
		if (ret != 0)
			return ret;

		if (model_num == 10)
			ret = adin1110_phy_write(desc, 0x1E8C80, 0x0001);
		else
			ret = adin1110_phy_write(desc, 0x1E8C80, 0x3636);

		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x1E881F, 0x0000);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x018154, 0x00F9);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x1E8C40, 0x000B);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x018008, 0x0003);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x018009, 0x0008);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x018167, 0x2000);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x018168, 0x0008);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x01816B, 0x0400);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181BD, 0x2000);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181BE, 0x0008);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181C2, 0x0400);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181DB, 0x0400);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181E1, 0x0400);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181E7, 0x0400);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x0181EB, 0x0400);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, 0x018143, 0x0400);
		if (ret != 0)
			return ret;

		if (model_num == 10) {
			ret = adin1110_phy_write(desc, 0x1EA400, 0x0001);
			if (ret != 0)
				return ret;

			ret = adin1110_phy_write(desc, 0x1EA407, 0x0001);
		}
	}

	return ret;
}


/*
 * @brief           Reset the PHY device.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_reset_phy_dev(struct adin1110_phy_desc *desc,
				   enum adin1110_phy_reset_type reset_type)
{
	int ret = 0;
	uint16_t val_16;

	if (desc->irq_pending)
		return -EAGAIN;

	switch (reset_type) {
	case ADIN1110_PHY_RESET_TYPE_SW:

		val_16 = (1 << ADIN_PHY_CRSM_SFT_RST_SHIFT);
		ret = adin1110_phy_write(desc, ADIN1110_PHY_CRSM_SFT_RST_REG, val_16);
		if (ret != 0)
			return ret;
		else
			ret = adin1110_phy_hw_init(desc);

		break;

	default:
		ret = -ENOSYS;
	}
	return ret;
}

/*
 * @brief           Configures a PHY loopback mode.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_set_loopback_mode(struct adin1110_phy_desc *desc,
					   enum adin1110_phy_loopback_mode loopback_mode)
{
	int ret = 0;
	uint16_t val_mac_if_loopback;
	uint16_t val_b10l_pcs_ctrl;
	uint16_t val_b10l_pma_Ctrl;
	bool prev_mode_pma_pcs = false;

	ret = adin1110_phy_read(desc, ADIN_PHY_MAC_IF_LB_REG, &val_mac_if_loopback);
	if (ret != 0)
		return ret;

	/* Disable loopback */
	val_mac_if_loopback &= ~((1 << ADIN_PHY_MAC_IF_LB_EN_SHIFT) |
				 (1 << ADIN_PHY_MAC_IF_LB_REM_EN_SHIFT));

	ret = adin1110_phy_read(desc, ADIN_PHY_B10L_PCS_CTL_REG, &val_b10l_pcs_ctrl);
	if (ret != 0)
		return ret;

	if (val_b10l_pcs_ctrl & ADIN_PHY_B10_PCS_CTL_LB_EN_MASK)
		prev_mode_pma_pcs = true;

	/* Disable loopback */
	val_b10l_pcs_ctrl &= ~(1 << ADIN_PHY_B10_PCS_CTL_LB_EN_SHIFT);

	ret = adin1110_phy_read(desc, ADIN_PHY_B10L_PMA_CTL_REG, &val_b10l_pma_Ctrl);
	if (ret != 0)
		return ret;

	if (val_b10l_pma_Ctrl & ADIN_PHY_B0_PM_CT_LB_LO_EN_MASK)
		prev_mode_pma_pcs = true;

	/* Disable loopback */
	val_b10l_pma_Ctrl &= ~(1 << ADIN_PHY_B0_PM_CT_LB_LO_EN_SHIFT);

	if (prev_mode_pma_pcs || (loopback_mode == ADIN1110_PHY_LOOPBACK_PCS)
	    || (loopback_mode == ADIN1110_PHY_LOOPBACK_PMA)) {

		ret = adin1110_phy_enter_software_powerdown(desc);
		if (ret != 0)
			return ret;

		if ((loopback_mode == ADIN1110_PHY_LOOPBACK_PCS) ||
		    (loopback_mode == ADIN1110_PHY_LOOPBACK_PMA)) {

			ret = adin1110_phy_write(desc, ADIN1110_PHY_AN_CONTROL_REG, 0);
			if (ret != 0)
				return ret;

			ret = adin1110_phy_write(desc, ADIN_PHY_AN_FRC_MODE_EN_REG, 1);
			if (ret != 0)
				return ret;
		} else {
			ret = adin1110_phy_write(desc, ADIN_PHY_AN_FRC_MODE_EN_REG, 0);
			if (ret != 0)
				return ret;

			ret = adin1110_phy_write(desc, ADIN1110_PHY_AN_CONTROL_REG, 1);
			if (ret != 0)
				return ret;
		}
	}

	switch (loopback_mode) {
	case ADIN1110_PHY_LOOPBACK_NONE:
		break;
	case ADIN1110_PHY_LOOPBACK_PCS:
		val_b10l_pcs_ctrl |= (1 << ADIN_PHY_B10_PCS_CTL_LB_EN_SHIFT);
		break;
	case ADIN1110_PHY_LOOPBACK_PMA:
		val_b10l_pma_Ctrl |= (1 << ADIN_PHY_B0_PM_CT_LB_LO_EN_SHIFT);
		break;
	case ADIN1110_PHY_LOOPBACK_MACIF:
		val_mac_if_loopback |= (1 << ADIN_PHY_MAC_IF_LB_EN_SHIFT);
		break;
	case ADIN1110_PHY_LOOPBACK_MACIF_SUPPRESS_TX:
		val_mac_if_loopback |= ((1 << ADIN_PHY_MAC_IF_LB_EN_SHIFT) |
					(1 << ADIN_PHY_MA_IF_LB_TX_SU_EN_SHIFT));
		break;
	case ADIN1110_PHY_LOOPBACK_MACIF_REMOTE:
		val_mac_if_loopback |= (1 << ADIN_PHY_MAC_IF_LB_REM_EN_SHIFT);
		break;
	case ADIN1110_PHY_LOOPBACK_MACIF_REMOTE_SUPPRESS_RX:
		val_mac_if_loopback |= ((1 << ADIN_PHY_MAC_IF_LB_REM_EN_SHIFT) |
					(1 << ADIN_PHY_MA_IF_LB_RE_RX_SU_SHIFT));
		break;
	default:
		return -EINVAL;
	}

	ret = adin1110_phy_write(desc, ADIN_PHY_MAC_IF_LB_REG, val_mac_if_loopback);
	if (ret != 0)
		return ret;

	ret = adin1110_phy_write(desc, ADIN_PHY_B10L_PCS_CTL_REG, val_b10l_pcs_ctrl);
	if (ret != 0)
		return ret;

	ret = adin1110_phy_write(desc, ADIN_PHY_B10L_PMA_CTL_REG, val_b10l_pma_Ctrl);
	if (ret != 0)
		return ret;

	if (prev_mode_pma_pcs || (loopback_mode == ADIN1110_PHY_LOOPBACK_PCS)
	    || (loopback_mode == ADIN1110_PHY_LOOPBACK_PMA)) {

		ret = adin1110_phy_exit_software_powerdown(desc);
		if (ret != 0)
			return ret;
	}
	return ret;
}

/*
 * @brief           Configures a PHY test mode.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_set_test_mode(struct adin1110_phy_desc *desc,
				       enum adin1110_phy_test_mode test_mode)
{
	int ret = 0;
	uint16_t b10l_pma_ctrl;
	uint16_t test_mode_ctrl;

	if (desc == NULL)
		return -EINVAL;

	if ((test_mode != ADIN1110_PHY_TEST_MODE_NONE)
	    && (test_mode != ADIN1110_PHY_TEST_MODE_1) &&
	    (test_mode != ADIN1110_PHY_TEST_MODE_2)
	    && (test_mode != ADIN1110_PHY_TEST_MODE_3) &&
	    (test_mode != ADIN1110_PHY_TEST_MODE_TX_DISABLE)) {
		return -EINVAL;
	}

	ret = adin1110_phy_enter_software_powerdown(desc);
	if (ret != 0)
		return ret;

	ret = adin1110_phy_read(desc, ADIN_PHY_B10L_PMA_CTL_REG, &b10l_pma_ctrl);
	if (ret != 0)
		return ret;

	/* For most test modes we want to disable the transmit disable mode */
	b10l_pma_ctrl &= ~ADIN_PHY_B0_PM_CT_TX_DI_MO_MASK;

	if (test_mode == ADIN1110_PHY_TEST_MODE_NONE) {
		/* No need for read-modify-write, register has only one bitfield */
		ret = adin1110_phy_write(desc, ADIN_PHY_B10_TEST_MODE_CTL_REG,
					 ADIN_PHY_B0_TE_MO_CT_TX_IE_TM_NO);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, ADIN_PHY_AN_FRC_MODE_EN_REG, 0);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, ADIN1110_PHY_AN_CONTROL_REG, 1);
		if (ret != 0)
			return ret;
	} else {
		ret = adin1110_phy_write(desc, ADIN1110_PHY_AN_CONTROL_REG, 0);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, ADIN_PHY_AN_FRC_MODE_EN_REG, 1);
		if (ret != 0)
			return ret;

		if (test_mode == ADIN1110_PHY_TEST_MODE_TX_DISABLE) {
			b10l_pma_ctrl |= ADIN_PHY_B0_PM_CT_TX_DI_MO_MASK;
		} else {
			switch (test_mode) {
				case ADIN1110_PHY_TEST_MODE_1:
					test_mode_ctrl = (ADIN_PHY_B0_TE_MO_CT_TX_IE_TM_JI
							<< ADIN_PHY_B0_TES_MOD_CTL_TX_SHIFT);
					break;

				case ADIN1110_PHY_TEST_MODE_2:
					test_mode_ctrl = (ADIN_PHY_B0_TE_MO_CT_TX_IE_TM_DR
							<< ADIN_PHY_B0_TES_MOD_CTL_TX_SHIFT);
					break;

				case ADIN1110_PHY_TEST_MODE_3:
					test_mode_ctrl = (ADIN_PHY_B0_TE_MO_CT_TX_IE_TM_ID <<
							ADIN_PHY_B0_TES_MOD_CTL_TX_SHIFT);
					break;
				default:
					return -EINVAL;
					break;

			}

			/* No need for read-modify-write, register has only one bitfield */
			ret = adin1110_phy_write(desc, ADIN_PHY_B10_TEST_MODE_CTL_REG, test_mode_ctrl);
			if (ret != 0)
				return ret;
		}
	}

	ret = adin1110_phy_write(desc, ADIN_PHY_B10L_PMA_CTL_REG, b10l_pma_ctrl);
	if (ret != 0)
		return ret;

	ret = adin1110_phy_exit_software_powerdown(desc);

	return ret;
}

/*
 * @brief           Enable or disable the LED.
 *
 * @param [in]      desc     Device driver handle.
 * @param [in]      led_sel      Selection of the LED port.
 * @param [in]      enable      Enable/disable the LED.
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_led_en(struct adin1110_phy_desc *desc,
				enum adin1110_phy_led_port led_sel, bool enable)
{
	int ret = 0;
	uint16_t val_16;
	uint16_t bitval;

	if (desc == NULL)
		return -EINVAL;

	bitval = (enable)? 1: 0;

	ret = adin1110_phy_read(desc, ADIN1110_PHY_LED_CNTRL_REG, &val_16);

	if(led_sel == ADIN1110_PHY_LED_0) {
		val_16 &= ~ADIN_PHY_LED_CTL_LED0_EN_MASK;
		val_16 |= bitval << ADIN_PHY_LED_CTL_LED0_EN_SHIFT;
	}

	if(led_sel == ADIN1110_PHY_LED_1) {
		val_16 &= ~ADIN_PHY_LED_CTL_LED1_EN_MASK;
		val_16 |= bitval << ADIN_PHY_LED_CTL_LED1_EN_SHIFT;
	}

	ret = adin1110_phy_write(desc, ADIN1110_PHY_LED_CNTRL_REG, val_16);

	return ret;
}

/*
 * @brief
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @param [in]      led_sel      Selection of the LED port.
 * @param [in]      blink_on     LEN blink ON time.
 * @param [in]      blink_off    LEN blink OFF time.
 * @return
 *
 * @details
 *
 * @sa
 */
int adin1110_phy_led_blink_time(struct adin1110_phy_desc *desc,
					enum adin1110_phy_led_port led_sel, uint32_t blink_on, uint32_t blink_off)
{
	int ret = 0;
	uint16_t val_16;

	if ((blink_on > 255) || (blink_off > 255))
		return -ERANGE;

	if(led_sel == ADIN1110_PHY_LED_0) {
		val_16 = ((blink_on << ADIN_PHY_L0_BL_TI_CT_ON_N4_SHIFT) |
			  (blink_off << ADIN_PHY_L0_BL_TI_CT_OF_N4_SHIFT));
		/* Full register write, no need for read-modify-write. */
		ret = adin1110_phy_write(desc, ADIN_PHY_LE0_BLIN_TIME_CTL_REG, val_16);
	}

	if(led_sel == ADIN1110_PHY_LED_1) {
		val_16 = ((blink_on << ADIN_PHY_L1_BL_TI_CT_ON_N4_SHIFT) |
			  (blink_off << ADIN_PHY_L1_BL_TI_CT_OF_N4_SHIFT));
		/* Full register write, no need for read-modify-write. */
		ret = adin1110_phy_write(desc, ADIN_PHY_LE1_BLIN_TIME_CTL_REG, val_16);
	}

	return ret;
}

/*
* @brief MDIO Write, according to clause 45
 *
 * @param [in] dev - Pointer to the HW driver.
 * @param [in] reg_addr - PHY MDIO Register address to write.
 * @param [out] data -  Data to write.
 *
 * @return 0 in case of success, positive error code otherwise.
*/
static int adin1110_phy_write(struct adin1110_phy_desc *desc, uint32_t reg_addr,
			      uint16_t data)
{
	int ret = 0;

	if (desc == NULL)
		return -EINVAL;

	if (desc->irq_ctrl)
		no_os_irq_disable(desc->irq_ctrl, desc->irq_id);

	if (desc->write_fn(desc->adin_device, desc->phy_addr, reg_addr, data) != 0)
		ret = -EIO;

	if (desc->irq_ctrl)
		no_os_irq_enable(desc->irq_ctrl, desc->irq_id);

	return ret;
}

/*
* @brief MDIO Read, according to clause 45
 *
 * @param [in] instance - Pointer to the HW driver.
 * @param [in] hwAddr - PHY MDIO Hardware address.
 * @param [in] reg_addr - PHY MDIO Register address to read.
 * @param [out] data - Pointer to the data buffer.
 *
 * @return 0 in case of success, positive error code otherwise.
*/
static int adin1110_phy_read(struct adin1110_phy_desc *desc, uint32_t reg_addr,
			     uint16_t *data)
{
	int ret = 0;

	if (desc == NULL)
		return -EINVAL;

	if (desc->irq_ctrl)
		no_os_irq_disable(desc->irq_ctrl, desc->irq_id);

	/* The only error returned by the HAL function is caused by 2nd TA bit */
	/* not being pulled low, which indicates the MDIO interface on the PHY */
	/* device is not operational.                                          */
	ret = (int)desc->read_fn(desc->adin_device, desc->phy_addr, reg_addr, data);
	if (ret != 0)
		ret = -EIO;

	if (desc->irq_ctrl)
		no_os_irq_enable(desc->irq_ctrl, desc->irq_id);

	return ret;
}

/**
 * @brief Read the MSE value and derive the link quality and SQI.
 * @param desc - the PHY descriptor
 * @param mse_link_quality - receives the MSE value, link quality and SQI
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_get_mse_link_quality(struct adin1110_phy_desc *desc,
					      struct adin1110_phy_mse_link_quality *mse_link_quality)
	{
		int ret = 0;

		ret = adin1110_phy_read(desc, ADIN1110_PHY_MSE_VAL_REG, &mse_link_quality->mse_val);
		if (ret != 0)
			return ret;

		if (mse_link_quality->mse_val > ADIN_PHY_LINK_QUAL_THR_POOR) {
			mse_link_quality->link_quality = ADIN1110_PHY_LINK_QUALITY_POOR;
		} else {
			if (mse_link_quality->mse_val > ADIN_PHY_LINK_QUAL_THR_MARG_1)
				mse_link_quality->link_quality = ADIN1110_PHY_LINK_QUALITY_MARGINAL;
			else
				mse_link_quality->link_quality = ADIN1110_PHY_LINK_QUALITY_GOOD;
		}

		for (mse_link_quality->sqi = 0;
		     mse_link_quality->sqi < ADIN1110_PHY_SQI_NUM_ENTRIES - 1;
		     mse_link_quality->sqi++) {
			if (mse_link_quality->mse_val > conv_mse_to_sqi[mse_link_quality->sqi])
				break;
		}

		return ret;
	}

/**
 * @brief Start or stop the frame generator.
 * @param desc - the PHY descriptor
 * @param enable - true to start (frame counter is reset to 0), false to disable the generator and restore the frame control value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_en(struct adin1110_phy_desc *desc, bool enable)
{
	int ret = 0;
	uint16_t frame_ctrl;

	if (enable) {
		/* Set frame counter to 0 */
		ret = adin1110_phy_frame_gen_set_frame_cnt(desc, 0);
		if (ret != 0)
			return ret;

		/* Enable frame generator, single bitfield in the register */
		ret = adin1110_phy_write(desc, ADIN1110_PHY_FG_EN_REG, (1 << ADIN1110_PHY_FG_EN_FG_EN_SHIFT));
		if (ret != 0)
			return ret;
	} else {
		/* Backup of the current value in frame control */
		ret = adin1110_phy_read(desc, ADIN_PHY_FG_CTL_RSTRT_REG, &frame_ctrl);
		if (ret != 0)
			return ret;

		/* Disable frame generation by setting frame control to NONE */
		ret = adin1110_phy_frame_gen_set_frame_payload(desc,
			ADIN1110_PHY_FRAME_GEN_PAYLOAD_NONE);
		if (ret != 0)
			return ret;

		/* Note: we may want to wait a frame length (plus interpacket gap) before checking FG_DONE */
		/* FG_DONE can only be checked if the frame generator is not already stopped */
#if 0
		bool fg_done;
		do {
			ret = ADIN1110_phy_frame_gen_done(desc, &fg_done);
		} while ((ret != 0) || !fg_done);
#endif

		/* Disable frame generator and restore the frame control setting */
		ret = adin1110_phy_write(desc, ADIN1110_PHY_FG_EN_REG, (0 << ADIN1110_PHY_FG_EN_FG_EN_SHIFT));
		if (ret != 0)
			return ret;

		ret = adin1110_phy_write(desc, ADIN_PHY_FG_CTL_RSTRT_REG, frame_ctrl);
	}
	return ret;
}

/**
 * @brief Set the frame generator mode.
 * @param desc - the PHY descriptor
 * @param mode - frame generator mode, written to FG_CONT_MODE_EN
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_set_mode(struct adin1110_phy_desc *desc,
					    enum adin1110_phy_frame_gen_mode mode)
{
	return adin1110_phy_write(desc, ADIN_PHY_FG_CONT_MODE_EN_REG,
				  (mode << ADIN_PHY_FG_CONT_MODE_EN_SHIFT));
}

/**
 * @brief Set the number of frames to generate.
 * @param desc - the PHY descriptor
 * @param frame_cnt - 32-bit frame count, written as high and low halves
 * @return 0 in case of success, -EINVAL if desc is NULL, negative error code otherwise
 */
int adin1110_phy_frame_gen_set_frame_cnt(struct adin1110_phy_desc *desc,
			uint32_t frame_cnt)
{
	int ret = 0;
	uint16_t val_16;

	if (desc == NULL)
		return -EINVAL;

	val_16 = (frame_cnt >> 16) & 0xFFFF;
	ret = adin1110_phy_write(desc, ADIN1110_PHY_FG_NFRM_H_REG, val_16);

	if (ret != 0)
		return ret;

	val_16 = frame_cnt & 0xFFFF;
	ret = adin1110_phy_write(desc, ADIN1110_PHY_FG_NFRM_L_REG, val_16);

	return ret;
}

/**
 * @brief Set the payload pattern of the generated frames.
 * @param desc - the PHY descriptor
 * @param payload - payload pattern, NONE disables frame generation
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_set_frame_payload(struct adin1110_phy_desc *desc,
			enum adin1110_phy_frame_gen_payload payload)
{
	uint16_t val_16 = 0x0000; // This includes setting FG_RSTRT=0

	val_16 |= (payload << ADIN_PHY_FG_CTL_RSTRT_SHIFT);
	return adin1110_phy_write(desc, ADIN_PHY_FG_CTL_RSTRT_REG, val_16);
}

/**
 * @brief Set the frame length of the generated frames.
 * @param desc - the PHY descriptor
 * @param frame_len - frame length value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_set_frame_len(struct adin1110_phy_desc *desc,
					      uint16_t frame_len)
{
	return adin1110_phy_write(desc, ADIN1110_PHY_FG_FRM_LEN_REG,
				  (frame_len << ADIN_PHY_FG_FRM_LEN_SHIFT));
}

/**
 * @brief Set the inter-frame gap length of the frame generator.
 * @param desc - the PHY descriptor
 * @param ifg_len - inter-frame gap length value
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_set_ifg_len(struct adin1110_phy_desc *desc,
					    uint16_t ifg_len)
{
	/* Single 16-bit bitfield */
	return adin1110_phy_write(desc, ADIN1110_PHY_FG_IFG_LEN_REG, ifg_len);
}

/**
 * @brief Clear the done flag and restart the frame generator.
 * @param desc - the PHY descriptor
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_restart(struct adin1110_phy_desc *desc)
{
	int ret = 0;
	uint16_t frame_ctrl;
	bool  fg_done;

	/* Before restart, clear FG_DONE explicitly in case it was set before and not cleared */
	/* Discard the read value, only use of the read is to clear FG_DONE */
	ret =adin1110_phy_frame_gen_done(desc, &fg_done);
	if (ret != 0)
		return ret;

	(void)fg_done;

	ret = adin1110_phy_read(desc, ADIN_PHY_FG_CTL_RSTRT_REG, &frame_ctrl);
	if (ret != 0)
		return ret;

	frame_ctrl |= (1 << ADIN_PHY_FG_CTL_RSTRT_1_SHIFT);
	ret = adin1110_phy_write(desc, ADIN_PHY_FG_CTL_RSTRT_REG, frame_ctrl);

	return ret;
}

/**
 * @brief Read whether the frame generator has finished.
 * @param desc - the PHY descriptor
 * @param fg_done - receives true when the frame generator is done
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_gen_done(struct adin1110_phy_desc *desc, bool *fg_done)
{
	int ret = 0;
	uint16_t val_16;

	ret = adin1110_phy_read(desc, ADIN1110_PHY_FG_DONE_REG, &val_16);
	if (ret != 0)
		return ret;

	*fg_done = (ADIN_PHY_FG_DONE_MASK & val_16);

	return ret;
}

/**
 * @brief Enable or disable the frame checker.
 * @param desc - the PHY descriptor
 * @param enable - true to enable the frame checker
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_chk_en(struct adin1110_phy_desc *desc, bool enable)
{
	int ret = 0;
	uint16_t val_16;

	if (enable)
		val_16 = 1 << ADIN1110_PHY_FC_EN_FC_EN_SHIFT;
	else
		val_16 = 0 << ADIN1110_PHY_FC_EN_FC_EN_SHIFT;

	ret = adin1110_phy_write(desc, ADIN1110_PHY_FC_EN_REG, val_16);

	return ret;
}

/**
 * @brief Select the source of the frames seen by the frame checker.
 * @param desc - the PHY descriptor
 * @param source - frame checker source, written to FC_TX_SEL
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_chk_source_select(struct adin1110_phy_desc *desc,
			enum adin1110_phy_frame_chk_source source)
{
	return adin1110_phy_write(desc, ADIN1110_PHY_FC_TX_SEL_REG,
				  (source << ADIN_PHY_FC_TX_SEL_SHIFT));
}

/**
 * @brief Read the frame checker frame count.
 * @param desc - the PHY descriptor
 * @param cnt - receives the 32-bit frame count
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_chk_read_frame_cnt(struct adin1110_phy_desc *desc,
			uint32_t *cnt)
{
	int ret = 0;
	uint16_t val_16;

	ret = adin1110_phy_read(desc, ADIN1110_PHY_FC_FRM_CNT_H_REG, &val_16);
	if (ret != 0)
		return ret;

	*cnt = (val_16 << 16);

	ret = adin1110_phy_read(desc, ADIN1110_PHY_FC_FRM_CNT_L_REG, &val_16);
	if (ret != 0)
		return ret;

	*cnt |= val_16;

	return ret;
}

/**
 * @brief Read the receive error count.
 * @param desc - the PHY descriptor
 * @param cnt - receives the error count
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_chk_read_rx_err_cnt(struct adin1110_phy_desc *desc,
			uint16_t *cnt)
{
	return adin1110_phy_read(desc, ADIN1110_PHY_RX_ERR_CNT_REG, cnt);
}

/**
 * @brief Read the frame checker error counters.
 * @param desc - the PHY descriptor
 * @param cnt - receives the error counters
 * @return 0 in case of success, negative error code otherwise
 */
int adin1110_phy_frame_chk_read_error_cnt(struct adin1110_phy_desc *desc,
			struct adin1110_phy_frame_chk_error_counters *cnt)
	{
		int ret = 0;

		ret = adin1110_phy_read(desc, ADIN_PHY_FC_LEN_ERR_CNT_REG, &cnt->LEN_ERR_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN_PHY_FC_ALGN_ERR_CNT_REG, &cnt->ALGN_ERR_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN_PHY_FC_SYMB_ERR_CNT_REG, &cnt->SYMB_ERR_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN1110_PHY_FC_OSZ_CNT_REG, &cnt->OSZ_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN1110_PHY_FC_USZ_CNT_REG, &cnt->USZ_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN1110_PHY_FC_ODD_CNT_REG, &cnt->ODD_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN_PHY_FC_ODD_PRE_CNT_REG, &cnt->ODD_PRE_CNT);
		if (ret != 0)
			return ret;

		ret = adin1110_phy_read(desc, ADIN_PHY_FC_FALSE_CAR_CNT_REG,
					&cnt->FALSE_CARRIER_CNT);

		return ret;
	}

/**************************************************/
/***                                            ***/
/***              Static Functions              ***/
/***                                            ***/
/**************************************************/

/*
 * @brief           Check the device identity.
 *
 * @param [in]      desc     Device driver handle.
 * @param [out]
 * @return
 *
 * @details         This function is called after a reset event and before the
 *                  initialization of the device is performed.
 *                  It reads the MMD1_DEV_ID1/MMD1_DEV_ID2 registers and compares
 *                  them with expected values. If comparison is not successful,
 *                  return ADIN1110_PHY_UNSUPPORTED_DEVID
 *
 * @sa
 */
static int adin1110_check_identity(struct adin1110_phy_desc *desc,
					   uint32_t *model_num, uint32_t *rev_num)
{
	int ret = 0;
	uint16_t val_16;

#if defined(MDIO_CL22)
	ret = adin1110_phy_read(desc, ADDR_MI_PHY_ID1, &val_16);
#else
	ret = adin1110_phy_read(desc, ADIN1110_PHY_MMD1_DEV_ID1_REG, &val_16);
#endif
	if (ret != 0)
		return ret;

	if (val_16 != ADI_PHY_DEVID1)
		return -ENODEV;

#if defined(MDIO_CL22)
	ret = adin1110_phy_read(desc, ADDR_MI_PHY_ID2, &val_16);
#else
	ret = adin1110_phy_read(desc, ADIN1110_PHY_MMD1_DEV_ID2_REG, &val_16);
#endif
	if (ret != 0)
		return ret;

	/* Check if the value of MMD1_DEV_ID2.OUI matches expected value */
	if ((val_16 & ADIN_PHY_MMD1_DEV_ID2_OUI_MASK) != (ADI_PHY_DEVID2_OUI <<
			ADIN_PHY_MMD1_DEV_ID2_OUI_SHIFT))
		return -ENODEV;

	*model_num = (uint32_t)((val_16 & ADIN_PHY_M1_DE_ID2_MOD_NUM_MASK) >>
				ADIN_PHY_M1_DE_ID2_MOD_NUM_SHIFT);
	*rev_num = (uint32_t)((val_16 & ADIN_PHY_M1_DE_ID2_REV_NUM_MASK) >>
			      ADIN_PHY_M1_DE_ID2_REV_NUM_SHIFT);

	return ret;
}

#if defined(ADIN1100)
/**
 * @brief Wait until the MDIO interface is up.
 * @param desc - the PHY descriptor
 * @return 0 in case of success, negative error code if the interface does not come up
 */
static int wait_mdio(struct adin1110_phy_desc *desc)
{
	int ret = 0;
	int32_t iter = ADIN1110_PHY_MDIO_POWERUP_ITER;
	uint16_t val_16;

	/* Wait until MDIO interface is up */
	/* The MDIO reads will return all 1s as data values before the interface is up, poll DEVID1 register. */
	do {
#if defined(MDIO_CL22)
		ret = adin1110_phy_read(desc, ADDR_MI_PHY_ID1, &val_16);
#else
		ret = adin1110_phy_read(desc, ADIN1110_PHY_MMD1_DEV_ID1_REG, &val_16);
#endif

	} while ((ret == -EIO) && (--iter));

	return ret;
}
#endif