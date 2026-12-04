/***************************************************************************//**
 *   @file   ad9088_jesd204_fsm.c
 *   @brief  JESD204 FSM support for the AD9088 driver.
 *   @author CHegbeli (ciprian.hegbeli@analog.com)
********************************************************************************
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <string.h>

#include "ad9088.h"
#include "no_os_delay.h"
#include "no_os_util.h"

/**
 * @brief JESD204 LINK_INIT callback: describe each link from the device
 * profile.
 *
 * Fills in the link parameters the rest of the state machine and the peer logic
 * need -- lane and converter counts, framing, sample width and lane rate --
 * from the link configuration the profile carries, so both ends of the link
 * agree without any of it being restated by the caller.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @param lnk    - The JESD204 link.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_link_init(struct jesd204_dev *jdev,
				    enum jesd204_state_op_reason reason,
				    struct jesd204_link *lnk)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	adi_apollo_jesd_tx_cfg_t *jtx;
	adi_apollo_jesd_rx_cfg_t *jrx;
	uint8_t sideIdx, linkIdx;
	unsigned long lane_rate_kbps;
	unsigned int i;
	int ret;

	switch (reason) {
	case JESD204_STATE_OP_REASON_INIT:
		break;
	default:
		return JESD204_STATE_CHANGE_DONE;
	}

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	switch (lnk->link_id) {
	case DEFRAMER_LINK_A0_TX:
	case DEFRAMER_LINK_A1_TX:
	case DEFRAMER_LINK_B0_TX:
	case DEFRAMER_LINK_B1_TX:
		sideIdx = (lnk->link_id - DEFRAMER_LINK_A0_TX) / 2;
		linkIdx = (lnk->link_id - DEFRAMER_LINK_A0_TX) % 2;

		jrx = &phy->profile.jrx[sideIdx];

		lnk->is_transmit = 1;
		lnk->num_lanes =
			jrx->rx_link_cfg[linkIdx].l_minus1 + 1;
		lnk->num_converters =
			jrx->rx_link_cfg[linkIdx].m_minus1 + 1;
		lnk->octets_per_frame =
			jrx->rx_link_cfg[linkIdx].f_minus1 + 1;
		lnk->frames_per_multiframe =
			jrx->rx_link_cfg[linkIdx].k_minus1 + 1;
		lnk->num_of_multiblocks_in_emb =
			jrx->rx_link_cfg[linkIdx].e_minus1 + 1;
		lnk->bits_per_sample =
			jrx->rx_link_cfg[linkIdx].np_minus1 + 1;
		lnk->converter_resolution =
			jrx->rx_link_cfg[linkIdx].n_minus1 + 1;
		if (jrx->common_link_cfg.ver == ADI_APOLLO_JESD_204C)
			lnk->jesd_version = JESD204_VERSION_C;
		else
			lnk->jesd_version = JESD204_VERSION_B;
		lnk->subclass = jrx->common_link_cfg.subclass;
		lnk->scrambling = jrx->rx_link_cfg[linkIdx].scr;
		lnk->high_density = jrx->rx_link_cfg[linkIdx].high_dens;
		lnk->ctrl_words_per_frame_clk = 0;
		lnk->ctrl_bits_per_sample =
			jrx->rx_link_cfg[linkIdx].cs;
		lnk->samples_per_conv_frame =
			jrx->rx_link_cfg[linkIdx].s_minus1 + 1;

		lnk->sample_rate =
			phy->profile.dac_cfg[sideIdx].dac_sampling_rate_Hz;
		lnk->sample_rate_div =
			jrx->rx_link_cfg[linkIdx].link_total_ratio;

		/*
		 * LIDs, which nothing else fills in: struct jesd204_link carries
		 * lane_ids as a bare pointer, and axi_jesd204_tx_apply_config() reads
		 * it when it builds the ILAS. Left NULL it is dereferenced anyway, and
		 * on a target where address 0 is a live peripheral that silently ships
		 * whatever that register holds as the lane's LID.
		 */
		for (i = 0; i < lnk->num_lanes &&
		     i < ADI_APOLLO_JESD_MAX_LANES_PER_SIDE; i++)
			phy->lane_ids[lnk->link_id][i] = i;
		lnk->lane_ids = phy->lane_ids[lnk->link_id];
		break;
	case FRAMER_LINK_A0_RX:
	case FRAMER_LINK_A1_RX:
	case FRAMER_LINK_B0_RX:
	case FRAMER_LINK_B1_RX:
		sideIdx = (lnk->link_id - FRAMER_LINK_A0_RX) / 2;
		linkIdx = (lnk->link_id - FRAMER_LINK_A0_RX) % 2;

		jtx = &phy->profile.jtx[sideIdx];

		lnk->is_transmit = 0;
		lnk->num_lanes =
			jtx->tx_link_cfg[linkIdx].l_minus1 + 1;
		lnk->num_converters =
			jtx->tx_link_cfg[linkIdx].m_minus1 + 1;
		lnk->octets_per_frame =
			jtx->tx_link_cfg[linkIdx].f_minus1 + 1;
		lnk->frames_per_multiframe =
			jtx->tx_link_cfg[linkIdx].k_minus1 + 1;
		lnk->num_of_multiblocks_in_emb =
			jtx->tx_link_cfg[linkIdx].e_minus1 + 1;
		lnk->bits_per_sample =
			jtx->tx_link_cfg[linkIdx].np_minus1 + 1;
		lnk->converter_resolution =
			jtx->tx_link_cfg[linkIdx].n_minus1 + 1;
		if (jtx->common_link_cfg.ver == ADI_APOLLO_JESD_204C)
			lnk->jesd_version = JESD204_VERSION_C;
		else
			lnk->jesd_version = JESD204_VERSION_B;
		lnk->subclass = jtx->common_link_cfg.subclass;
		lnk->scrambling = jtx->tx_link_cfg[linkIdx].scr;
		lnk->high_density = jtx->tx_link_cfg[linkIdx].high_dens;
		lnk->ctrl_words_per_frame_clk = 0;
		lnk->ctrl_bits_per_sample =
			jtx->tx_link_cfg[linkIdx].cs;
		lnk->samples_per_conv_frame =
			jtx->tx_link_cfg[linkIdx].s_minus1 + 1;

		lnk->sample_rate =
			phy->profile.adc_cfg[sideIdx].adc_sampling_rate_Hz;
		lnk->sample_rate_div =
			jtx->tx_link_cfg[linkIdx].link_total_ratio;

		/*
		 * LIDs, which nothing else fills in: struct jesd204_link carries
		 * lane_ids as a bare pointer, and axi_jesd204_tx_apply_config() reads
		 * it when it builds the ILAS. Left NULL it is dereferenced anyway, and
		 * on a target where address 0 is a live peripheral that silently ships
		 * whatever that register holds as the lane's LID.
		 */
		for (i = 0; i < lnk->num_lanes &&
		     i < ADI_APOLLO_JESD_MAX_LANES_PER_SIDE; i++)
			phy->lane_ids[lnk->link_id][i] = i;
		lnk->lane_ids = phy->lane_ids[lnk->link_id];
		break;
	default:
		return -EINVAL;
	}

	if (lnk->jesd_version == JESD204_VERSION_C)
		lnk->jesd_encoder = JESD204_ENCODER_64B66B;
	else
		lnk->jesd_encoder = JESD204_ENCODER_8B10B;

	ret = jesd204_link_get_rate_khz(lnk, &lane_rate_kbps);
	if (ret)
		return ret;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 LINK_SETUP callback: prepare the device for link bring-up.
 *
 * Enables the links the profile uses, puts the converter power-up control under
 * host control, pulses both digital datapaths through reset, and selects the
 * JESD204 subclass -- enabling the SYSREF receiver when the profile asks for
 * subclass 1. The converter background calibrations are frozen for the rest of
 * bring-up and the clock synchronisation sequences are run.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_link_setup(struct jesd204_dev *jdev,
				     enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	adi_apollo_rxen_pwrup_ctrl_t rxen_config = {
		.sm_clk_rate = ADI_APOLLO_PUC_CLK_RATE_FS_DIV_32,
		.sm_en = 0,
		.spi_rxen = 1,
		.spi_rxen_en = 1
	};
	adi_apollo_txen_pwrup_ctrl_t txen_config = {
		.sm_clk_rate = ADI_APOLLO_PUC_CLK_RATE_FS_DIV_32,
		.sm_en = 0,
		.spi_txen = 1,
		.spi_txen_en = 1
	};
	uint32_t subclass = 0;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	/* Enable Apollo JTx links */
	ret = adi_apollo_jtx_link_enable_set(device,
					     ADI_APOLLO_LINK_A0 | ADI_APOLLO_LINK_B0,
					     ADI_APOLLO_ENABLE);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_jtx_link_enable_set");
	if (ret)
		return ret;
	ret = adi_apollo_jtx_link_enable_set(device,
					     ADI_APOLLO_LINK_A1 | ADI_APOLLO_LINK_B1,
					     ADI_APOLLO_DISABLE);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_jtx_link_enable_set");
	if (ret)
		return ret;

	/* Enable Apollo JRx links */
	ret = adi_apollo_jrx_link_enable_set(device,
					     ADI_APOLLO_LINK_A0 | ADI_APOLLO_LINK_B0,
					     ADI_APOLLO_ENABLE);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_jrx_link_enable_set");
	if (ret)
		return ret;
	ret = adi_apollo_jrx_link_enable_set(device,
					     ADI_APOLLO_LINK_A1 | ADI_APOLLO_LINK_B1,
					     ADI_APOLLO_DISABLE);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_jrx_link_enable_set");
	if (ret)
		return ret;

	/* Enable Rx blocks - enable/disable via spi */
	ret = adi_apollo_rxen_pwrup_ctrl_set(device, ADI_APOLLO_RXEN_ADC_ALL,
					     &rxen_config);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_rxen_pwrup_ctrl_set");
	if (ret)
		return ret;

	/* Enable Tx blocks - enable/disable via spi */
	ret = adi_apollo_txen_pwrup_ctrl_set(device, ADI_APOLLO_TXEN_DAC_ALL,
					     &txen_config);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_txen_pwrup_ctrl_set");
	if (ret)
		return ret;

	/* Datapath reset */
	adi_apollo_rxmisc_dp_reset(device, ADI_APOLLO_SIDE_ALL, 1);
	adi_apollo_txmisc_dp_reset(device, ADI_APOLLO_SIDE_ALL, 1);
	adi_apollo_rxmisc_dp_reset(device, ADI_APOLLO_SIDE_ALL, 0);
	adi_apollo_txmisc_dp_reset(device, ADI_APOLLO_SIDE_ALL, 0);

	if (phy->profile.jtx->common_link_cfg.subclass ||
	    phy->profile.jrx->common_link_cfg.subclass)
		subclass = 1;

	ret = adi_apollo_clk_mcs_subclass_set(device, subclass);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_clk_mcs_subclass_set");
	if (ret)
		return ret;

	/* Enable the MCS SYSREF receiver if subclass 1 */
	ret = adi_apollo_clk_mcs_sysref_en_set(device, (subclass == 1) ?
					       ADI_APOLLO_ENABLE : ADI_APOLLO_DISABLE);
	ret = ad9088_check_apollo_error(ret,
					"adi_apollo_clk_mcs_sysref_en_set");
	if (ret)
		return ret;

	ret = adi_apollo_adc_bgcal_freeze(device, device->dev_info.is_8t8r ?
					  ADI_APOLLO_ADC_ALL : ADI_APOLLO_ADC_ALL_4T4R);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_adc_bgcal_freeze");
	if (ret)
		return ret;

	ret = adi_apollo_clk_mcs_dyn_sync_sequence_run(device);
	ret = ad9088_check_apollo_error(ret,
					"adi_apollo_clk_mcs_dyn_sync_sequence_run");
	if (ret)
		return ret;
	ret = adi_apollo_clk_mcs_dyn_sync_rxtxlinks_sequence_run(device);
	ret = ad9088_check_apollo_error(ret,
					"adi_apollo_clk_mcs_dyn_sync_rxtxlinks_sequence_run");
	if (ret)
		return ret;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 OPT_SETUP_STAGE1 callback: start the converter calibrations.
 *
 * Applies the requested Nyquist zone, runs clock conditioning calibration and
 * kicks off the converter initial calibrations. These take a while, so they are
 * only started here; stage 2 waits for them.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_setup_stage1(struct jesd204_dev *jdev,
				       enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	uint32_t adc_cal_chans = device->dev_info.is_8t8r ?
				 ADI_APOLLO_ADC_ALL : ADI_APOLLO_ADC_ALL_4T4R;
	uint32_t n_adc = device->dev_info.is_8t8r ?
			 ADI_APOLLO_ADC_ALL : ADI_APOLLO_ADC_ALL_4T4R;
	/* no-OS stores rx_nyquist_zone as (zone - 1); HAL expects 1 or 2 */
	uint32_t nyquist_zone = phy->rx_nyquist_zone[0][0] + 1;
	adi_apollo_sysclock_cond_cfg_e cc_cal_cfg;
	adi_apollo_init_cal_cfg_e init_cal_cfg;
	uint8_t is_adc_nvm_fused = 0;
	uint16_t jrx_phase_adjust;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	ret = adi_apollo_adc_nyquist_zone_set(device, n_adc, nyquist_zone);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_adc_nyquist_zone_set");
	if (ret)
		return ret;

	/* Warmboot-from-user cal data is not supported yet in no-OS */
	cc_cal_cfg = ADI_APOLLO_SYSCLKCONDITIONING_ENABLED;
	pr_info("Run clock conditioning cal (can take up to %d secs)...\n",
		ADI_APOLLO_SYSCLK_COND_CENTER_MAX_TO);

	ret = adi_apollo_cfg_clk_cond_cal_cfg_set(device, cc_cal_cfg);
	ret = ad9088_check_apollo_error(ret,
					"adi_apollo_cfg_clk_cond_cal_cfg_set");
	if (ret)
		return ret;

	ret = adi_apollo_sysclk_cond_cal(device);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_sysclk_cond_cal");
	if (ret)
		return ret;

	/* Inspect the Apollo JRx and JTx link config */
	ret = ad9088_inspect_jrx_link_all(phy);
	if (ret) {
		pr_err("Error in ad9088_inspect_jrx_link_all %d\n", ret);
		return ret;
	}
	ret = ad9088_inspect_jtx_link_all(phy);
	if (ret) {
		pr_err("Error in ad9088_inspect_jtx_link_all %d\n", ret);
		return ret;
	}

	ret = adi_apollo_jrx_phase_adjust_calc(device,
					       ADI_APOLLO_LINK_A0 | ADI_APOLLO_LINK_B0,
					       ADI_APOLLO_JRX_PHASE_ADJ_MARGIN_DEFAULT,
					       &jrx_phase_adjust);
	ret = ad9088_check_apollo_error(ret,
					"adi_apollo_jrx_phase_adjust_calc");
	if (ret)
		return ret;

	pr_debug("JRX Phase Adjust: %d\n", jrx_phase_adjust);

	/* Set the jrx phase adjust */
	ret = adi_apollo_jrx_phase_adjust_set(device,
					      ADI_APOLLO_LINK_A0 | ADI_APOLLO_LINK_B0,
					      jrx_phase_adjust);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_jrx_phase_adjust_set");
	if (ret)
		return ret;

	/* Set the jtx phase adjust */
	ret = adi_apollo_jtx_phase_adjust_set(device,
					      ADI_APOLLO_LINK_A0 | ADI_APOLLO_LINK_B0,
					      0);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_jtx_phase_adjust_set");
	if (ret)
		return ret;

	/*
	 * ADC calibration. Mirror the Linux ad9088 driver exactly: read the
	 * ADC NVM cal-data fuse and pick warmboot-from-NVM if the part was
	 * factory-fused, otherwise run the foreground cal from scratch.
	 * Warmboot-from-user (Linux's cal_data_loaded_from_fw branch) is not
	 * supported in no-OS, so we always take the fuse-read path here.
	 * The fuse value and chosen mode are logged so a hardware run tells us
	 * which path this board actually takes.
	 */
	ret = adi_apollo_hal_bf_get(device, BF_ADC_NVM_CALDATA_FUSED_INFO,
				    &is_adc_nvm_fused, 1);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_hal_bf_get(NVM fused)");
	if (ret)
		return ret;

	if (is_adc_nvm_fused)
		init_cal_cfg = ADI_APOLLO_INIT_CAL_ENABLED_WARMBOOT_FROM_NVM;
	else
		init_cal_cfg = ADI_APOLLO_INIT_CAL_ENABLED;

	pr_info("ADC NVM fused = %d; run ADC cal from %s (can take up to 100 secs)...\n",
		is_adc_nvm_fused, is_adc_nvm_fused ? "NVM" : "scratch");

	ret = adi_apollo_adc_init_cal_start(device, adc_cal_chans, init_cal_cfg);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_adc_init_cal_start");
	if (ret)
		return ret;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 OPT_SETUP_STAGE2 callback: wait for the converter
 * calibrations.
 *
 * Blocks until the initial calibrations started in stage 1 report complete, re-
 * applies the Nyquist zone on top of the calibrated state, and resynchronises
 * the link clocks.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_setup_stage2(struct jesd204_dev *jdev,
				       enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	uint32_t n_adc = device->dev_info.is_8t8r ?
			 ADI_APOLLO_ADC_ALL : ADI_APOLLO_ADC_ALL_4T4R;
	/* no-OS stores rx_nyquist_zone as (zone - 1); HAL expects 1 or 2 */
	uint32_t nyquist_zone = phy->rx_nyquist_zone[0][0] + 1;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	ret = adi_apollo_adc_init_cal_complete(device, n_adc);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_adc_init_cal_complete");
	if (ret)
		return ret;

	ret = adi_apollo_adc_nyquist_zone_set(device, n_adc, nyquist_zone);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_adc_nyquist_zone_set");
	if (ret)
		return ret;

	ret = adi_apollo_clk_mcs_dyn_sync_rxtxlinks_sequence_run(device);
	ret = ad9088_check_apollo_error(ret,
					"adi_apollo_clk_mcs_dyn_sync_rxtxlinks_sequence_run");
	if (ret)
		return ret;

	/*
	 * Block-memory CDDC/FDDC sample-delay calibration is deferred:
	 * phy->cddc_sample_delay_en / fddc_sample_delay_en are not yet
	 * ported to no-OS.
	 */

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 CLOCKS_ENABLE callback: calibrate the receivers, enable the
 * framers.
 *
 * The deframer receivers need an initial equaliser calibration above a lane
 * rate threshold, and their background calibration has to be frozen across
 * teardown above a second, higher one. Framer links are simply enabled here and
 * disabled again on teardown.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @param lnk    - The JESD204 link.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_clks_enable(struct jesd204_dev *jdev,
				      enum jesd204_state_op_reason reason,
				      struct jesd204_link *lnk)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	uint32_t lane_rate_khz = phy->profile.jrx[0].common_link_cfg.lane_rate_kHz;
	uint16_t serdes;
	int ret;

	switch (lnk->link_id) {
	case DEFRAMER_LINK_A0_TX:
	case DEFRAMER_LINK_A1_TX:
		serdes = ADI_APOLLO_TXRX_SERDES_12PACK_A;
		break;
	case DEFRAMER_LINK_B0_TX:
	case DEFRAMER_LINK_B1_TX:
		serdes = ADI_APOLLO_TXRX_SERDES_12PACK_B;
		break;
	default:
		serdes = ADI_APOLLO_TXRX_SERDES_12PACK_NONE;
		break;
	}

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	/* On teardown, freeze the SERDES JRx bg cal for fast lanes */
	if (lnk->is_transmit && reason == JESD204_STATE_OP_REASON_UNINIT &&
	    lane_rate_khz > 16000000) {
		ret = adi_apollo_serdes_jrx_bgcal_freeze(device, serdes);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_serdes_jrx_bgcal_freeze");
		if (ret)
			return ret;

		pr_debug("Link%u: SERDES JRx bg cal freeze\n", lnk->link_id);
	}

	/* On init, run the SERDES JRx init-cal (mandatory above 8 Gbps) */
	if (lnk->is_transmit && reason == JESD204_STATE_OP_REASON_INIT &&
	    lane_rate_khz > 8000000) {
		/* Warmboot from FW cal data is not supported yet in no-OS */
		adi_apollo_init_cal_cfg_e init_cal = ADI_APOLLO_INIT_CAL_ENABLED;

		pr_info("Link%lu: SERDES JRx cal Rate %lu kBps via INIT_CAL ...\n",
			(unsigned long)lnk->link_id,
			(unsigned long)lane_rate_khz);

		ret = adi_apollo_serdes_jrx_init_cal(device, serdes, init_cal);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_serdes_jrx_init_cal");
		if (ret)
			return ret;

		if (lane_rate_khz > 16000000) {
			ret = adi_apollo_serdes_jrx_bgcal_unfreeze(device, serdes);
			ret = ad9088_check_apollo_error(ret,
							"adi_apollo_serdes_jrx_bgcal_unfreeze");
			if (ret)
				return ret;

			pr_debug("Link%u: SERDES JRx bg cal unfreeze\n",
				 lnk->link_id);
		}
	}

	/* Framer (JTx) links: enable on init, disable on teardown */
	if (!lnk->is_transmit) {
		ret = adi_apollo_jtx_link_enable_set(device,
						     ad9088_to_link(lnk->link_id),
						     reason == JESD204_STATE_OP_REASON_INIT);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_jtx_link_enable_set");
		if (ret)
			return ret;
	}

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 LINK_ENABLE callback: enable or disable the deframer links.
 *
 * The framer links were already handled at clock enable; this is the matching
 * step for the other direction.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @param lnk    - The JESD204 link.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_link_enable(struct jesd204_dev *jdev,
				      enum jesd204_state_op_reason reason,
				      struct jesd204_link *lnk)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	int ret;

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	/* Deframer (JRx) links: enable on init, disable on teardown */
	if (lnk->is_transmit) {
		ret = adi_apollo_jrx_link_enable_set(device,
						     ad9088_to_link(lnk->link_id),
						     reason == JESD204_STATE_OP_REASON_INIT);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_jrx_link_enable_set");
		if (ret)
			return ret;
	}

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 LINK_RUNNING callback: confirm the framer link came up.
 *
 * Reports the link status and fails the transition if it does not settle within
 * a few polls, so a link that never reaches a good state is caught here rather
 * than surfacing later as corrupt data. The deframer links only reach DATA
 * after MCS, so ad9088_jesd204_post_running() checks them.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @param lnk    - The JESD204 link.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_link_running(struct jesd204_dev *jdev,
				       enum jesd204_state_op_reason reason,
				       struct jesd204_link *lnk)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	int ret;

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	if (reason != JESD204_STATE_OP_REASON_INIT) {
		phy->is_initialized = false;

		return JESD204_STATE_CHANGE_DONE;
	}

	if (lnk->is_transmit)
		return JESD204_STATE_CHANGE_DONE;

	ret = ad9088_jesd_tx_link_status_print(phy, lnk, 3);
	if (ret < 0)
		return JESD204_STATE_CHANGE_ERROR;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 OPT_POST_RUNNING_STAGE callback: confirm the deframer link
 *        came up.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @param lnk    - The JESD204 link.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_post_running(struct jesd204_dev *jdev,
				       enum jesd204_state_op_reason reason,
				       struct jesd204_link *lnk)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT || !lnk->is_transmit)
		return JESD204_STATE_CHANGE_DONE;

	ad9088_print_link_phase(phy, lnk);
	ret = ad9088_jesd_rx_link_status_print(phy, lnk, 3);
	if (ret < 0)
		return JESD204_STATE_CHANGE_ERROR;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief Are all the accessors MCS calibration needs present?
 */
static bool ad9088_mcs_ops_complete(struct ad9088_phy *phy)
{
	return phy->bsync_ops && phy->clk_ops &&
	       phy->bsync_ops->freq_get && phy->bsync_ops->output_en_set &&
	       phy->bsync_ops->tdc_measure && phy->bsync_ops->delay_set;
}

/**
 * @brief Measure the round-trip BSYNC path delay between provider and device.
 *
 * Runs the measurement twice with the SYSREF line driven from opposite ends.
 * The first leg has the provider driving and the device measuring; the second
 * releases the provider's driver and has the device drive BSYNC back out so the
 * provider measures the return path. The difference of the two differences is
 * the round trip, and half of it is the one-way trace delay.
 *
 * Leaves the provider driving the line again on every exit path, including
 * failures -- the link is up while this runs, so a SYSREF line left undriven
 * would take it down.
 *
 * @param phy             - The device structure.
 * @param bsync_period_fs - BSYNC period, used to unwrap the delay.
 * @param path_delay_fs   - One-way path delay, in femtoseconds.
 * @return                - 0 in case of success, negative error otherwise.
 */
static int ad9088_mcs_bsync_path_delay(struct ad9088_phy *phy,
				       uint64_t bsync_period_fs,
				       uint64_t *path_delay_fs)
{
	const struct ad9088_bsync_ops *bsync = phy->bsync_ops;
	int64_t apollo_delta_t0 = 0;
	int64_t apollo_delta_t1 = 0;
	int64_t bsync_delta_t0 = 0;
	int64_t bsync_delta_t1 = 0;
	uint64_t round_trip_delay;
	int64_t calc_delay;
	int ret, ret2;

	/* Leg 1: provider drives SYSREF, device measures it. */
	ret = ad9088_delta_t_measurement_set(phy, 0);
	if (ret) {
		pr_err("Failed to set delta_t measurement 0\n");
		return ret;
	}

	ret = ad9088_delta_t_measurement_get(phy, 0, &apollo_delta_t0);
	if (ret) {
		pr_err("Failed to get delta_t measurement 0\n");
		return ret;
	}

	ret = bsync->tdc_measure(bsync->ctx, &bsync_delta_t0);
	if (ret) {
		pr_err("Failed to measure bsync phase 0\n");
		return ret;
	}

	pr_debug("apollo_delta_t0 %lld fs, bsync_delta_t0 %lld fs\n",
		 apollo_delta_t0, bsync_delta_t0);

	/* Leg 2: release the provider's driver so the device can drive back. */
	ret = bsync->output_en_set(bsync->ctx, false);
	if (ret) {
		pr_err("Failed to disable bsync output\n");
		return ret;
	}

	ret = ad9088_delta_t_measurement_set(phy, 1);
	if (ret) {
		pr_err("Failed to set delta_t measurement 1\n");
		goto restore;
	}

	ret = ad9088_delta_t_measurement_get(phy, 1, &apollo_delta_t1);
	if (ret) {
		pr_err("Failed to get delta_t measurement 1\n");
		goto restore;
	}

	ret = bsync->tdc_measure(bsync->ctx, &bsync_delta_t1);
	if (ret) {
		pr_err("Failed to measure bsync phase 1\n");
		goto restore;
	}

	pr_debug("apollo_delta_t1 %lld fs, bsync_delta_t1 %lld fs\n",
		 apollo_delta_t1, bsync_delta_t1);

restore:
	/* Stop the device driving BSYNC and hand the line back to the provider. */
	ret2 = ad9088_delta_t_measurement_set(phy, 2);
	if (ret2) {
		pr_err("Failed to set delta_t measurement 2\n");
		if (!ret)
			ret = ret2;
	}

	ret2 = bsync->output_en_set(bsync->ctx, true);
	if (ret2) {
		pr_err("Failed to re-enable bsync output\n");
		if (!ret)
			ret = ret2;
	}

	if (ret)
		return ret;

	/*
	 * Both legs traverse the same path in opposite directions, so their
	 * difference is the round trip. Adding one period before the modulo
	 * keeps a negative difference in range.
	 */
	calc_delay = (bsync_delta_t0 - bsync_delta_t1) -
		     (apollo_delta_t1 - apollo_delta_t0);
	pr_debug("calc_delay %lld fs\n", calc_delay);

	no_os_div64_u64_rem((uint64_t)(calc_delay + (int64_t)bsync_period_fs),
			    bsync_period_fs, &round_trip_delay);

	*path_delay_fs = round_trip_delay >> 1;

	return 0;
}

/**
 * @brief JESD204 OPT_POST_SETUP_STAGE1 callback: run MCS calibration.
 *
 * Measures the round-trip delay on the SYSREF line, compensates for it, and
 * runs the multi-chip synchronisation initial calibration so the internal
 * SYSREF lands on the external edge. Tracking calibration is armed afterwards
 * where the device supports it.
 *
 * Skipped entirely when the board did not supply the accessors this needs, in
 * which case the link simply runs without deterministic latency.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_post_setup_stage1(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	adi_apollo_mcs_cal_init_status_t init_cal_status;
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	uint64_t bsync_period_fs;
	uint64_t path_delay = 0;
	uint32_t bsync_freq_hz;
	int ret;

	memset(&init_cal_status, 0, sizeof(init_cal_status));

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	if (!ad9088_mcs_ops_complete(phy)) {
		if (reason == JESD204_STATE_OP_REASON_INIT)
			pr_info("Skipping MCS calibration\n");
		return JESD204_STATE_CHANGE_DONE;
	}

	if (reason != JESD204_STATE_OP_REASON_INIT) {
		adi_apollo_mcs_cal_bg_tracking_abort(device);
		adi_apollo_mcs_cal_tracking_enable(device, 0);
		phy->mcs_cal_bg_tracking_run = false;

		return JESD204_STATE_CHANGE_DONE;
	}

	ret = phy->bsync_ops->freq_get(phy->bsync_ops->ctx, &bsync_freq_hz);
	if (ret) {
		pr_err("Failed to read bsync frequency\n");
		return ret;
	}

	if (!bsync_freq_hz) {
		pr_err("bsync frequency is 0\n");
		return -EINVAL;
	}

	bsync_period_fs = no_os_div_u64(1000000000000000ULL, bsync_freq_hz);
	pr_debug("bsync_period_fs %llu\n", bsync_period_fs);

	/* Start from a known state: driving, with no delay programmed. */
	ret = phy->bsync_ops->output_en_set(phy->bsync_ops->ctx, true);
	if (ret) {
		pr_err("Failed to enable bsync output\n");
		return ret;
	}

	ret = phy->bsync_ops->delay_set(phy->bsync_ops->ctx, 0);
	if (ret) {
		pr_err("Failed to clear bsync delay\n");
		return ret;
	}

	ret = ad9088_mcs_init_cal_setup(phy);
	if (ret) {
		pr_err("Failed to setup MCS init cal\n");
		return ret;
	}

	ret = ad9088_mcs_bsync_path_delay(phy, bsync_period_fs, &path_delay);
	if (ret)
		return ret;

	pr_info("Total BSYNC path delay %llu fs\n", path_delay);

	/*
	 * Advance the provider's SYSREF by the path delay so the edge arrives at
	 * the device when an undelayed one would have left the provider.
	 */
	ret = phy->bsync_ops->delay_set(phy->bsync_ops->ctx,
					-(int64_t)path_delay);
	if (ret) {
		pr_err("Failed to set bsync delay\n");
		return ret;
	}

	ret = adi_apollo_mcs_cal_init_run(device);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_mcs_cal_init_run");
	if (ret)
		return ret;

	ret = adi_apollo_mcs_cal_init_status_get(device, &init_cal_status);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_mcs_cal_init_status_get");
	if (ret)
		return ret;

	ret = ad9088_mcs_init_cal_validate(phy, &init_cal_status);
	if (ret) {
		ad9088_mcs_init_cal_status_print(phy, &init_cal_status);
		pr_err("MCS Initcal Status: Failed\n");
		return ret;
	}

	pr_info("MCS Initcal Status: Passed\n");

	/*
	 * Tracking cal steers the device clock PLL, which the hardware only
	 * supports in single clock mode.
	 */
	if (device->dev_info.is_dual_clk) {
		pr_info("Dual clock mode: skipping MCS tracking calibration\n");

		return JESD204_STATE_CHANGE_DONE;
	}

	ret = ad9088_mcs_tracking_cal_setup(phy, phy->mcs_track_decimation, 1);
	if (ret) {
		pr_err("Failed to setup MCS tracking cal\n");
		return ret;
	}

	ret = adi_apollo_mcs_cal_fg_tracking_run(device);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_mcs_cal_fg_tracking_run");
	if (ret)
		return ret;

	ret = adi_apollo_mcs_cal_bg_tracking_run(device);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_mcs_cal_bg_tracking_run");
	if (ret)
		return ret;

	phy->mcs_cal_bg_tracking_run = true;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief Should this device drive the provider's background serial alignment?
 *
 * Only the topology's top device may, since the provider is shared, and only
 * when the board asked for it and supplied the accessor.
 */
static bool ad9088_mcs_bg_align_available(struct ad9088_phy *phy,
		struct jesd204_dev *jdev)
{
	return phy->aion_background_serial_alignment_en && phy->bsync_ops &&
	       phy->bsync_ops->bg_align_set && jesd204_dev_is_top(jdev);
}

/**
 * @brief JESD204 OPT_POST_SETUP_STAGE2 callback: arm the trigger sync.
 *
 * Maps the trigger input, arms it and leaves the device waiting for an external
 * trigger edge that resets the sample-rate counters on both directions at once.
 * Optionally also asks the SYSREF provider to keep its synchronised outputs
 * continuously realigned.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_post_setup_stage2(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	int ret;

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	if (reason != JESD204_STATE_OP_REASON_INIT) {
		adi_apollo_clk_mcs_trig_sync_enable(device, 0);
		adi_apollo_clk_mcs_trig_reset_disable(device);

		if (ad9088_mcs_bg_align_available(phy, jdev)) {
			ret = phy->bsync_ops->bg_align_set(phy->bsync_ops->ctx,
							   false);
			if (ret)
				pr_err("Failed to disable bsync background serial alignment\n");
		}

		return JESD204_STATE_CHANGE_DONE;
	}

	/*
	 * Keeps the provider's synced outputs continuously realigned once the
	 * link is up, rather than only at the one-shot alignment during clock
	 * sync. Off by default; it costs ongoing SPI traffic on the provider.
	 */
	if (ad9088_mcs_bg_align_available(phy, jdev)) {
		ret = phy->bsync_ops->bg_align_set(phy->bsync_ops->ctx, true);
		if (ret) {
			pr_err("Failed to enable bsync background serial alignment\n");
			return ret;
		}
	}

	if (phy->trig_sync_en) {
		/* Use Trigger pin A0 to sync Rx and Tx */
		ret = adi_apollo_clk_mcs_sync_trig_map(device, ADI_APOLLO_RX_TX_ALL,
						       ADI_APOLLO_TRIG_PIN_A0);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_sync_trig_map");
		if (ret)
			return ret;

		/* Resync the Rx and Tx dig only during trig sync */
		ret = adi_apollo_clk_mcs_trig_sync_enable(device, 0);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_sync_enable");
		if (ret)
			return ret;
		ret = adi_apollo_clk_mcs_trig_reset_disable(device);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_reset_disable");
		if (ret)
			return ret;

		ret = adi_apollo_clk_mcs_trig_reset_dsp_enable(device);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_reset_dsp_enable");
		if (ret)
			return ret;

		/*
		 * Set trig_syn to 1. Apollo will wait for a trigger from the FPGA. When
		 * received, the FSRC will be reset.
		 *
		 * trig_sync is not self-clearing
		 */
		ret = adi_apollo_clk_mcs_trig_sync_enable(device, 1);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_sync_enable");
		if (ret)
			return ret;
	}

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 OPT_POST_SETUP_STAGE3 callback: request the trigger sync.
 *
 * Pulses the trigger request output that the previous stage armed the device to
 * wait for. Skipped when trigger sync is disabled or the board left the request
 * line unwired.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_post_setup_stage3(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	if (phy->triq_req_gpio && phy->trig_sync_en) {
		no_os_gpio_set_value(phy->triq_req_gpio, 1);
		no_os_udelay(1);
		no_os_gpio_set_value(phy->triq_req_gpio, 0);
	}

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 OPT_POST_RUNNING_STAGE callback: verify the sync and finish.
 *
 * Waits for the trigger sync to complete and warns when the captured trigger
 * phase sits too close to a SYSREF edge, where jitter could shift the sampled
 * latency by a whole SYSREF cycle. Then it releases the converter background
 * calibrations frozen during bring-up and marks the device initialised.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_post_setup_stage4(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason)
{
	struct ad9088_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct ad9088_phy *phy = priv->phy;
	struct adi_apollo_device_t *device = &phy->ad9088;
	uint32_t period_fs, temp;
	uint64_t period_rem;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT) {
		phy->is_initialized = false;
		return JESD204_STATE_CHANGE_DONE;
	}

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	if (phy->trig_sync_en) {
		uint16_t phase, phase1;
		uint16_t period, margin_low, margin_high;

		/* Wait for the trigger sync to finish. */
		ret = adi_apollo_hal_bf_wait_to_set(device,
						    BF_TRIGGER_SYNC_DONE_A0_INFO(MCS_SYNC_MCSTOP0),
						    1000000, 100);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_hal_bf_wait_to_set");
		if (ret)
			return ret;
		ret = adi_apollo_clk_mcs_trig_phase_get(device,
							ADI_APOLLO_TRIG_PIN_A0,
							&phase, &phase1);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_phase_get");
		if (ret)
			return ret;

		if (phy->profile.clk_cfg.clocking_mode ==
		    ADI_APOLLO_CLOCKING_MODE_SDR_DIV_8)
			temp = 8;
		else
			temp = 4;

		period_fs = no_os_div64_u64_rem(1000000000000000ULL * temp,
						phy->profile.clk_cfg.dev_clk_freq_Hz,
						&period_rem);

		pr_info("Trigger Phase %d (ideal %u) period %u fs\n", phase,
			phy->profile.mcs_cfg.internal_sysref_prd_digclk_cycles_center / 2,
			(unsigned int)period_fs);

		/*
		 * Validate trigger phase is within safe margin. Per UG-2300:
		 * "The user is recommended to maintain the trigger phase close to
		 * internal_sysref_prd_digclk_cycles/2. If the trigger is too close
		 * to the rising edge of the internal SYSREF, the jitter on the
		 * trigger path may cause the latency varying +/-1 internal SYSREF
		 * clock cycle."
		 *
		 * Use 25%-75% of period as safe range (centered around ideal 50%).
		 */
		period = phy->profile.mcs_cfg.internal_sysref_prd_digclk_cycles_center;
		margin_low = period / 4;
		margin_high = (period * 3) / 4;

		if (phase < margin_low || phase > margin_high)
			pr_warning("Trigger phase %u outside safe margin "
				   "[%u, %u]. Risk of +/-1 SYSREF cycle "
				   "latency jitter.\n",
				   phase, margin_low, margin_high);

		ret = adi_apollo_clk_mcs_trig_sync_enable(device, 0);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_sync_enable");
		if (ret)
			return ret;
		ret = adi_apollo_clk_mcs_trig_reset_disable(device);
		ret = ad9088_check_apollo_error(ret,
						"adi_apollo_clk_mcs_trig_reset_disable");
		if (ret)
			return ret;
	}

	ad9088_print_sysref_phase(phy);

	ret = adi_apollo_adc_bgcal_unfreeze(device, device->dev_info.is_8t8r ?
					    ADI_APOLLO_ADC_ALL : ADI_APOLLO_ADC_ALL_4T4R);
	ret = ad9088_check_apollo_error(ret, "adi_apollo_adc_bgcal_unfreeze");
	if (ret)
		return ret;

	phy->is_initialized = true;

	return JESD204_STATE_CHANGE_DONE;
}

/**
 * @brief JESD204 DEVICE_INIT callback: nothing to do on this device.
 *
 * The device is already configured by the time the state machine starts, so
 * only the teardown pass is meaningful, and it has nothing to undo.
 *
 * @param jdev   - The JESD204 device.
 * @param reason - The state transition reason.
 * @return       - JESD204_STATE_CHANGE_DONE or negative error code.
 */
static int ad9088_jesd204_uninit(struct jesd204_dev *jdev,
				 enum jesd204_state_op_reason reason)
{
	if (reason != JESD204_STATE_OP_REASON_UNINIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d reason %s\n", __func__, __LINE__,
		 jesd204_state_op_reason_str(reason));

	return JESD204_STATE_CHANGE_DONE;
}

const struct jesd204_dev_data jesd204_ad9088_init = {
	.state_ops = {
		[JESD204_OP_DEVICE_INIT] = {
			.per_device = ad9088_jesd204_uninit,
		},
		[JESD204_OP_LINK_INIT] = {
			.per_link = ad9088_jesd204_link_init,
		},
		[JESD204_OP_LINK_SETUP] = {
			.per_device = ad9088_jesd204_link_setup,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
		[JESD204_OP_OPT_SETUP_STAGE1] = {
			.per_device = ad9088_jesd204_setup_stage1,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
		[JESD204_OP_OPT_SETUP_STAGE2] = {
			.per_device = ad9088_jesd204_setup_stage2,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
		[JESD204_OP_CLOCKS_ENABLE] = {
			.per_link = ad9088_jesd204_clks_enable,
		},
		[JESD204_OP_LINK_ENABLE] = {
			.per_link = ad9088_jesd204_link_enable,
			.post_state_sysref = true,
		},
		[JESD204_OP_LINK_RUNNING] = {
			.per_link = ad9088_jesd204_link_running,
		},
		[JESD204_OP_OPT_POST_SETUP_STAGE1] = {
			.per_device = ad9088_jesd204_post_setup_stage1,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
		[JESD204_OP_OPT_POST_SETUP_STAGE2] = {
			.per_device = ad9088_jesd204_post_setup_stage2,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
		[JESD204_OP_OPT_POST_SETUP_STAGE3] = {
			.per_device = ad9088_jesd204_post_setup_stage3,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
		[JESD204_OP_OPT_POST_RUNNING_STAGE] = {
			.per_link = ad9088_jesd204_post_running,
			.per_device = ad9088_jesd204_post_setup_stage4,
			.mode = JESD204_STATE_OP_MODE_PER_DEVICE,
		},
	},

	.max_num_links = 4,
	.num_retries = 0,
	.sizeof_priv = sizeof(struct ad9088_jesd204_priv),
};
