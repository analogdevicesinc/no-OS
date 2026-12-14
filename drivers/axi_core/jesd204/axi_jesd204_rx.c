/***************************************************************************//**
 *   @file   axi_jesd204_rx.c
 *   @brief  Driver for the Analog Devices AXI-JESD204-RX peripheral.
 *   @author DBogdan (dragos.bogdan@analog.com)
********************************************************************************
 * Copyright (c) 2018-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>
#include "no_os_clk.h"
#include "no_os_error.h"
#include "no_os_delay.h"
#include "no_os_util.h"
#include "no_os_alloc.h"
#include "axi_jesd204_rx.h"
#include "clk_axi_clkgen.h"
#include "no_os_axi_io.h"
#include "no_os_print_log.h"
#ifdef CONFIG_CAPI_XCVR
#include "axi_jesd204_capi_xcvr.h"
#endif
#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
#include "altera_gts_xcvr.h"
#endif

#define JESD204_RX_REG_VERSION			0x00
#define JESD204_RX_REG_MAGIC			0x0c

#define JESD204_RX_REG_SYNTH_NUM_LANES			0x10
#define JESD204_RX_REG_SYNTH_DATA_PATH_WIDTH	0x14

#define JESD204_RX_REG_SYNTH_REG_1		0x18
#define JESD204_RX_ENCODER_MASK			NO_OS_GENMASK(9, 8)
#define JESD204_RX_ENCODER_GET(x)	no_os_field_get(JESD204_RX_ENCODER_MASK, x)

#define JESD204_RX_REG_LINK_DISABLE		0xc0
#define JESD204_RX_REG_LINK_STATE		0xc4
#define JESD204_RX_REG_LINK_CLK_RATIO	0xc8
#define JESD204_RX_REG_DEVICE_CLK_RATIO	0xcc

#define JESD204_RX_REG_SYSREF_CONF		0x100
#define JESD204_RX_REG_SYSREF_CONF_SYSREF_DISABLE	NO_OS_BIT(0)

#define JESD204_RX_REG_SYSREF_LMFC_OFFSET	0x104

#define JESD204_RX_REG_SYSREF_STATUS	0x108

#define JESD204_RX_REG_LINK_CONF0		0x210

/*
 * Multi-link, 8b10b only. One core can serve several links - this build has a
 * 4-lane core carrying two 2-lane links - and each has its own enable here. The
 * count the core was synthesised with is read-only in SYNTH_1.
 */
#define JESD204_RX_REG_SYNTH_1			0x018
#define JESD204_RX_SYNTH_1_NUM_LINKS		NO_OS_GENMASK(7, 0)
#define JESD204_RX_REG_MULTI_LINK_DISABLE	0x218

#define JESD204_RX_REG_LINK_CONF4		0x21C

#define JESD204_RX_REG_LINK_CONF2		0x240
#define JESD204_RX_LINK_CONF2_BUFFER_EARLY_RELEASE	NO_OS_BIT(16)

#define JESD204_RX_REG_LINK_STATUS		0x280
#define JESD204_LINK_STATUS_DATA		3

#define JESD204_RX_REG_LANE_STATUS(x)	(((x) * 32) + 0x300)
#define JESD204_EMB_STATE_MASK		NO_OS_GENMASK(10, 8)
#define JESD204_EMB_STATE_GET(x) \
			no_os_field_get(JESD204_EMB_STATE_MASK, x)
#define JESD204_RX_REG_LANE_LATENCY(x)	(((x) * 32) + 0x304)
#define JESD204_RX_REG_LANE_ERRORS(x)	(((x) * 32) + 0x308)
#define JESD204_RX_REG_ILAS(x, y)		(((x) * 32 + (y) * 4) + 0x310)

#define JESD204_TX_REG_ILAS(x, y)		\
	(((x) * 32 + (y) * 4) + 0x310)

#define JESD204_RX_MAGIC				\
	(('2' << 24) | ('0' << 16) | ('4' << 8) | ('R'))

#define JESD204_SYNTH_DATA_PATH_WIDTH_MASK	NO_OS_GENMASK(7, 0)
#define JESD204_SYNTH_DATA_PATH_WIDTH_GET(x)	no_os_field_get(JESD204_SYNTH_DATA_PATH_WIDTH_MASK, x)
#define JESD204_TPL_DATA_PATH_WIDTH_MASK	NO_OS_GENMASK(15, 8)
#define JESD204_TPL_DATA_PATH_WIDTH_GET(x)	no_os_field_get(JESD204_TPL_DATA_PATH_WIDTH_MASK, x)

#define ADI_AXI_PCORE_VER(major, minor, patch)	\
	(((major) << 16) | ((minor) << 8) | (patch))

#define PCORE_VERSION_MAJOR(x)		((x) >> 16)
#define PCORE_VERSION_MINOR(x)		(((x) >> 8) & 0xff)
#define PCORE_VERSION_PATCH(x)		((x) & 0xff)

enum {
	JESD204_EMB_STATE_INIT = 1,
	JESD204_EMB_STATE_HUNT,
	JESD204_EMB_STATE_LOCK = 4
};

const char *axi_jesd204_rx_link_status_label[] = {
	"RESET",
	"WAIT FOR PHY",
	"CGS",
	"DATA",
};

const char *axi_jesd204_rx_lane_status_label[] = {
	"INIT",
	"CHECK",
	"DATA",
	"UNKNOWN",
};

const char *axi_jesd204_rx_link_status_64b66b_l[] = {
	"RESET",
	"WAIT_BS",
	"BLOCK_SYNC",
	"DATA",
};

const char *axi_jesd204_rx_emb_state_label[] = {
	"INVALID",
	"EMB_INIT",
	"EMB_HUNT",
	"INVALID",
	"EMB_LOCK",
	"INVALID",
	"INVALID",
	"INVALID",
};

struct axi_jesd204_rx_jesd204_priv {
	struct axi_jesd204_rx *jesd;
};

/**
 * @brief Perform an optional external GT reset using GPIO signals.
 * @param reset - GPIO descriptor for the reset pin (active high).
 * @param done - GPIO descriptor for the reset-done pin.
 * @return 0 on success, negative error code otherwise.
 *
 * Ported from Linux: analogdevicesinc/linux commit 719c71b.
 */
static int axi_jesd_ext_reset(struct no_os_gpio_desc *reset,
			      struct no_os_gpio_desc *done)
{
	uint8_t val;
	int count;

	if (!reset || !done)
		return 0;

	no_os_gpio_set_value(reset, NO_OS_GPIO_HIGH);
	no_os_udelay(20);
	no_os_gpio_set_value(reset, NO_OS_GPIO_LOW);

	for (count = 0; count < 32; count++) {
		no_os_mdelay(1);
		no_os_gpio_get_value(done, &val);
		if (val)
			return 0;
	}

	pr_err("GT reset-done timeout\n");
	return -ETIMEDOUT;
}

/**
 * @brief JESD204 RX AXI Data Write.
 * @param jesd - The device structure.
 * @param reg_addr - The register address.
 * @param reg_val - Data value to write.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_write(struct axi_jesd204_rx *jesd,
			     uint32_t reg_addr, uint32_t reg_val)
{
	no_os_axi_io_write(jesd->base, reg_addr, reg_val);

	return 0;
}

/**
 * @brief JESD204 RX AXI Data Read.
 * @param jesd - The device structure.
 * @param reg_addr - The register address.
 * @param reg_val - Data read from the device.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_read(struct axi_jesd204_rx *jesd,
			    uint32_t reg_addr, uint32_t *reg_val)
{
	no_os_axi_io_read(jesd->base, reg_addr, reg_val);

	return 0;
}

/**
 * @brief JESD204 RX Lane Clock Enable.
 * @param jesd - The device structure.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_lane_clk_enable(struct axi_jesd204_rx *jesd)
{
	axi_jesd204_rx_write(jesd, JESD204_RX_REG_SYSREF_STATUS, 0x3);
	axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_DISABLE, 0x0);

	return 0;
}

/**
 * @brief JESD204 RX Lane Clock Disable.
 * @param jesd - The device structure.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_lane_clk_disable(struct axi_jesd204_rx *jesd)
{
	return axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_DISABLE, 0x1);
}

static unsigned long axi_jesd204_rx_calc_device_clk(struct axi_jesd204_rx *jesd,
		unsigned long link_rate);

/**
 * @brief Read status of the JESD204 Receive Peripherial. Prints the
 *        link-level status; when JESD204_DUMP_LANE_STATUS is defined it also
 *        prints the per-lane info for every lane (Linux "jesd_status" style).
 * @param jesd - The device structure.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
uint32_t axi_jesd204_rx_status_read(struct axi_jesd204_rx *jesd)
{
	uint32_t link_disabled;
	uint32_t link_status;
	uint32_t sysref_status;
	uint32_t clock_ratio;
	uint32_t clock_rate;
	uint32_t link_rate;
	uint32_t sysref_config;
	uint32_t link_config0;
	uint32_t lmfc_rate;
	const char *l_status;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_STATE, &link_disabled);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_STATUS, &link_status);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYSREF_STATUS, &sysref_status);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_CLK_RATIO, &clock_ratio);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYSREF_CONF, &sysref_config);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_CONF0, &link_config0);

	printf("%s status:\n", jesd->name);

	printf("\tLink is %s\n", (link_disabled & 0x1) ? "disabled" : "enabled");

	if (clock_ratio == 0) {
		printf("\tMeasured Link Clock: off\n");
	} else {
		clock_rate = NO_OS_DIV_ROUND_CLOSEST_ULL(100000ULL * clock_ratio,
				1ULL << 16);
		printf("\tMeasured Link Clock: %"PRIu32".%.3"PRIu32" MHz\n", \
		       clock_rate / 1000, clock_rate % 1000);
	}

	if (jesd->encoder == JESD204_ENCODER_64B66B)
		clock_rate = NO_OS_DIV_ROUND_CLOSEST(jesd->lane_clk_khz, 66);
	else
		clock_rate = NO_OS_DIV_ROUND_CLOSEST(jesd->lane_clk_khz, 40);
	printf("\tReported Link Clock: %"PRIu32".%.3"PRIu32" MHz\n",
	       clock_rate / 1000, clock_rate % 1000);

	if (jesd->version >= ADI_AXI_PCORE_VER(1, 7, 'a')) {
		uint32_t device_clk_ratio;
		uint32_t link_rate_khz;

		if (jesd->encoder == JESD204_ENCODER_64B66B)
			link_rate_khz = NO_OS_DIV_ROUND_CLOSEST(jesd->lane_clk_khz, 66);
		else
			link_rate_khz = NO_OS_DIV_ROUND_CLOSEST(jesd->lane_clk_khz, 40);

		axi_jesd204_rx_read(jesd, JESD204_RX_REG_DEVICE_CLK_RATIO,
				    &device_clk_ratio);
		if (device_clk_ratio == 0) {
			printf("\tMeasured Device Clock: off\n");
		} else {
			clock_rate = NO_OS_DIV_ROUND_CLOSEST_ULL(100000ULL *
					device_clk_ratio, 1ULL << 16);
			printf("\tMeasured Device Clock: %"PRIu32".%.3"PRIu32" MHz\n",
			       clock_rate / 1000, clock_rate % 1000);
		}

		clock_rate = jesd->device_clk_khz;
		printf("\tReported Device Clock: %"PRIu32".%.3"PRIu32" MHz\n",
		       clock_rate / 1000, clock_rate % 1000);

		clock_rate = axi_jesd204_rx_calc_device_clk(jesd, link_rate_khz);
		printf("\tDesired Device Clock: %"PRIu32".%.3"PRIu32" MHz\n",
		       clock_rate / 1000, clock_rate % 1000);
	}

	if (!link_disabled) {
		l_status = (jesd->encoder == JESD204_ENCODER_8B10B) ?
			   axi_jesd204_rx_link_status_label[link_status & 0x3] :
			   axi_jesd204_rx_link_status_64b66b_l[link_status & 0x3];

		clock_rate = jesd->lane_clk_khz;
		if (jesd->encoder == JESD204_ENCODER_64B66B) {
			link_rate = NO_OS_DIV_ROUND_CLOSEST(clock_rate, 66);
			lmfc_rate = (clock_rate * 8) /
				    (66 * ((link_config0 & 0xFF) + 1));
		} else {
			link_rate = NO_OS_DIV_ROUND_CLOSEST(clock_rate, 40);
			lmfc_rate = clock_rate /
				    (10 * ((link_config0 & 0xFF) + 1));
		}
		printf("\tLane rate: %"PRIu32".%.3"PRIu32" MHz\n"
		       "\tLane rate / %d: %"PRIu32".%.3"PRIu32" MHz\n"
		       "\t%s rate: %"PRIu32".%.3"PRIu32" MHz\n",
		       clock_rate / 1000, clock_rate % 1000,
		       (jesd->encoder == JESD204_ENCODER_8B10B) ? 40 : 66,
		       link_rate / 1000, link_rate % 1000,
		       (jesd->encoder == JESD204_ENCODER_8B10B) ? "LMFC" :
		       "LEMC",
		       lmfc_rate / 1000, lmfc_rate % 1000);

		printf("\tLink status: %s\n"
		       "\tSYSREF captured: %s\n"
		       "\tSYSREF alignment error: %s\n",
		       l_status,
		       (sysref_config & JESD204_RX_REG_SYSREF_CONF_SYSREF_DISABLE) ?
		       "disabled" : (sysref_status & 1) ? "Yes" : "No",
		       (sysref_config & JESD204_RX_REG_SYSREF_CONF_SYSREF_DISABLE) ?
		       "disabled" : (sysref_status & 2) ? "Yes" : "No");
	} else {
		printf("\tExternal reset is %s\n",
		       (link_disabled & 0x2) ? "asserted" : "deasserted");
	}

	/* Per-lane info is verbose; print it only when explicitly requested
	 * via JESD204_DUMP_LANE_STATUS (e.g. add_compile_definitions). */
#ifdef JESD204_DUMP_LANE_STATUS
	{
		uint32_t lane;

		for (lane = 0; lane < jesd->num_lanes; lane++)
			axi_jesd204_rx_laneinfo_read(jesd, lane);
	}
#endif

	return 0;
}

/**
 * @brief Read the JESD204 RX Lane Errors.
 * @param jesd - The JESD204 RX Device Structure.
 * @param lane - The lane ID.
 * @param errors - The errors read from the device.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_get_lane_errors(struct axi_jesd204_rx *jesd,
				       uint32_t lane, uint32_t *errors)
{
	return axi_jesd204_rx_read(jesd, JESD204_RX_REG_LANE_ERRORS(lane), errors);
}

/**
 * @brief Read JESD204 RX Lane Info for 8b10b enconding
 * @param jesd - The device structure.
 * @param lane - Lane ID.
 * @param lane_status - Lane status.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
static int32_t axi_jesd204_rx_laneinfo_8b10b_read(struct axi_jesd204_rx *jesd,
		uint32_t lane,
		uint32_t lane_status)
{
	uint32_t octets_per_multiframe;
	uint32_t lane_latency;
	uint32_t val[4];

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LANE_STATUS(lane), &lane_status);

	printf("\tCGS state: %s\n",
	       axi_jesd204_rx_lane_status_label[lane_status & 0x3]);

	printf("\tInitial Frame Synchronization: %s\n",
	       (lane_status & NO_OS_BIT(4)) ? "Yes" : "No");
	if (!(lane_status & NO_OS_BIT(4)))
		return -1;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_CONF0, &octets_per_multiframe);
	octets_per_multiframe &= 0xffff;
	octets_per_multiframe += 1;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LANE_LATENCY(lane), &lane_latency);
	printf("\tLane Latency: %"PRIu32" Multi-frames and %"PRIu32" Octets\n",
	       lane_latency / octets_per_multiframe,
	       lane_latency % octets_per_multiframe);

	printf("\tInitial Lane Alignment Sequence: %s\n",
	       (lane_status & NO_OS_BIT(5)) ? "Yes" : "No");

	if (!(lane_status & NO_OS_BIT(5)))
		return -1;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_ILAS(lane, 0), &val[0]);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_ILAS(lane, 1), &val[1]);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_ILAS(lane, 2), &val[2]);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_ILAS(lane, 3), &val[3]);

	printf("\tDID: %"PRIu32", BID: %"PRIu32", LID: %"PRIu32", "
	       "L: %"PRIu32", SCR: %"PRIu32", F: %"PRIu32"\n",
	       (val[0] >> 16) & 0xff,
	       (val[0] >> 24) & 0xf,
	       (val[1] >> 0) & 0x1f,
	       ((val[1] >> 8) & 0x1f) + 1,
	       (val[1] >> 15) & 0x1,
	       ((val[1] >> 16) & 0xff) + 1
	      );

	printf("\tK: %"PRIu32", M: %"PRIu32", N: %"PRIu32", CS: %"PRIu32", "
	       "N': %"PRIu32", S: %"PRIu32", HD: %"PRIu32"\n",
	       ((val[1] >> 24) & 0x1f) + 1,
	       ((val[2] >> 0) & 0xff) + 1,
	       ((val[2] >> 8) & 0x1f) + 1,
	       (val[2] >> 14) & 0x3,
	       ((val[2] >> 16) & 0x1f) + 1,
	       ((val[2] >> 24) & 0x1f) + 1,
	       (val[3] >> 7) & 0x1
	      );

	printf("\tFCHK: 0x%"PRIX32", CF: %"PRIu32"\n",
	       (val[3] >> 24) & 0xff,
	       (val[3] >> 0) & 0x1f
	      );

	printf("\tADJCNT: %"PRIu32", PHADJ: %"PRIu32", ADJDIR: %"PRIu32", "
	       "JESDV: %"PRIu32", SUBCLASS: %"PRIu32"\n",
	       (val[0] >> 28) & 0xff,
	       (val[1] >> 5) & 0x1,
	       (val[1] >> 6) & 0x1,
	       (val[2] >> 29) & 0x7,
	       (val[2] >> 21) & 0x7
	      );

	printf("\tFC: %"PRIu32" kHz\n", jesd->lane_clk_khz);

	return 0;
}

/**
 * @brief Read JESD204 RX Lane Info for 64b66b enconding
 * @param jesd - The device structure.
 * @param lane - Lane ID.
 * @param lane_status - Lane status.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
static int32_t axi_jesd204_rx_laneinfo_64b66b_read(struct axi_jesd204_rx *jesd,
		uint32_t lane,
		uint32_t lane_status)
{
	uint8_t extend_multiblock;

	extend_multiblock = JESD204_EMB_STATE_GET(lane_status);

	printf("\tState of Extended multiblock alignment: %s\n",
	       axi_jesd204_rx_emb_state_label[extend_multiblock]);

	return 0;
}

/**
 * @brief Read JESD204 RX Lane Info
 * @param jesd - The device structure.
 * @param lane - Lane ID.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_laneinfo_read(struct axi_jesd204_rx *jesd, uint32_t lane)
{
	uint32_t lane_status;
	uint32_t errors;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LANE_STATUS(lane), &lane_status);

	printf("%s lane %"PRIu32" status:\n", jesd->name, lane);

	if (PCORE_VERSION_MINOR(jesd->version) >= 2) {
		axi_jesd204_rx_get_lane_errors(jesd, lane, &errors);
		printf("Errors: %"PRIu32"\n", errors);
	}

	if (jesd->encoder == JESD204_ENCODER_8B10B)
		axi_jesd204_rx_laneinfo_8b10b_read(jesd, lane, lane_status);
	else if (jesd->encoder == JESD204_ENCODER_64B66B)
		axi_jesd204_rx_laneinfo_64b66b_read(jesd, lane, lane_status);

	return 0;
}

/**
 * @brief Check JESD204 RX Lane Status.
 * @param jesd - The device structure.
 * @param lane - Lane ID.
 * @return Returns 0 in case of success or positive value otherwise.
 */
bool axi_jesd204_rx_check_lane_status(struct axi_jesd204_rx *jesd,
				      uint32_t lane)
{
	uint32_t status;
	uint32_t errors;
	char error_str[sizeof(" (4294967295 errors)")];

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LANE_STATUS(lane), &status);

	if (jesd->encoder == JESD204_ENCODER_8B10B) {
		status &= 0x3;
		if (status != 0x0)
			return false;
	} else {
		status = JESD204_EMB_STATE_GET(status);
		if (status > JESD204_EMB_STATE_INIT &&
		    status <= JESD204_EMB_STATE_LOCK)
			return false;
	}

	if (PCORE_VERSION_MINOR(jesd->version) >= 2) {
		axi_jesd204_rx_read(jesd, JESD204_RX_REG_LANE_ERRORS(lane), &errors);
		snprintf(error_str, sizeof(error_str), " (%"PRIu32" errors)", errors);
	}

	printf("%s: Lane %"PRIu32" desynced%s, restarting link\n",
	       jesd->name, lane, error_str);

	return true;
}

/**
 * @brief JESD204 RX Watchdog
 * @param jesd - The device structure.
 * @return Returns 0 in case of success or positive value otherwise.
 */
int32_t axi_jesd204_rx_watchdog(struct axi_jesd204_rx *jesd)
{
	uint32_t link_disabled;
	uint32_t link_status;
	bool restart = false;
	uint32_t i;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_STATE, &link_disabled);
	if (link_disabled)
		return 0;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_STATUS, &link_status);
	if (link_status == 3) {
		for (i = 0; i < jesd->num_lanes; i++)
			restart |= axi_jesd204_rx_check_lane_status(jesd, i);

		if (restart) {
			axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_DISABLE, 0x1);
			no_os_mdelay(100);
			axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_DISABLE, 0x0);
		}
	}

	return 0;
}

/**
 * @brief Apply the JESD204 RX configuration.
 * @param jesd - The device structure.
 * @param config - The JESD RX configuration.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
static int axi_jesd204_rx_apply_config(struct axi_jesd204_rx *jesd,
				       struct jesd204_link *config)
{
	unsigned int octets_per_multiframe;
	unsigned int multiframe_align;
	unsigned int val;

	octets_per_multiframe = config->frames_per_multiframe *
				config->octets_per_frame;

	multiframe_align = jesd->data_path_width;

	if (jesd->encoder == JESD204_ENCODER_64B66B &&
	    (octets_per_multiframe % 256) != 0) {
		pr_err("octets_per_frame * frames_per_multiframe must be a multiple of 256, got %u",
		       octets_per_multiframe);
		return -EINVAL;
	}

	if (octets_per_multiframe % multiframe_align != 0) {
		pr_err("octets_per_frame * frames_per_multiframe must be a "
		       "multiple of %u, got %u\n", multiframe_align, octets_per_multiframe);
		return -EINVAL;
	}

	val = (octets_per_multiframe - 1);
	val |= (config->octets_per_frame - 1) << 16;

	axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_CONF0, val);

#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	if (jesd->encoder == JESD204_ENCODER_8B10B) {
		uint32_t synth1, mld;

		axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_1, &synth1);
		axi_jesd204_rx_read(jesd, JESD204_RX_REG_MULTI_LINK_DISABLE, &mld);
		pr_info("%s: core supports %"PRIu32" link(s), MULTI_LINK_DISABLE 0x%08"PRIx32
			", %"PRIu32" core lanes for a %"PRIu32"-lane link\n",
			jesd->name,
			no_os_field_get(JESD204_RX_SYNTH_1_NUM_LINKS, synth1),
			mld, jesd->num_lanes, config->num_lanes);
	}
#endif

	if (jesd->version >= ADI_AXI_PCORE_VER(1, 7, 'a')) {
		/* beats per multiframe */
		val = octets_per_multiframe / jesd->tpl_data_path_width - 1;
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_CONF4, val);
	}

	if (config->subclass == JESD204_SUBCLASS_0) {
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_SYSREF_CONF,
				     JESD204_RX_REG_SYSREF_CONF_SYSREF_DISABLE);
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_CONF2,
				     JESD204_RX_LINK_CONF2_BUFFER_EARLY_RELEASE);
	}

	if (config->sysref.lmfc_offset != JESD204_LMFC_OFFSET_UNINITIALIZED)
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_SYSREF_LMFC_OFFSET,
				     config->sysref.lmfc_offset);

	return 0;
}

/**
 * @brief Apply the JESD204 RX configuration.
 * @param jesd - The device structure.
 * @param config - The JESD RX configuration.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_apply_config_legacy(struct axi_jesd204_rx *jesd,
		struct jesd204_rx_config *config)
{
	uint32_t octets_per_multiframe;
	uint32_t multiframe_align;
	uint32_t val;

	octets_per_multiframe = config->frames_per_multiframe *
				config->octets_per_frame;

	multiframe_align = jesd->data_path_width;

	if (jesd->encoder == JESD204_ENCODER_64B66B &&
	    (octets_per_multiframe % 256) != 0) {
		printf("%s: octets_per_frame * frames_per_multiframe must be a multiple of 256",
		       jesd->name);
		return -1;
	}

	if (octets_per_multiframe % multiframe_align != 0) {
		printf("%s: octets_per_frame * frames_per_multiframe must be a "
		       "multiple of %"PRIu32"\n", jesd->name, multiframe_align);
		return -1;
	}

	val = (octets_per_multiframe - 1);
	val |= (config->octets_per_frame - 1) << 16;

	axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_CONF0, val);

	if (jesd->version >= ADI_AXI_PCORE_VER(1, 7, 'a')) {
		/* beats per multiframe */
		val = (octets_per_multiframe / jesd->tpl_data_path_width) - 1;
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_CONF4, val);
	}

	if (config->subclass_version == 0) {
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_SYSREF_CONF,
				     JESD204_RX_REG_SYSREF_CONF_SYSREF_DISABLE);
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_CONF2,
				     JESD204_RX_LINK_CONF2_BUFFER_EARLY_RELEASE);
	}

	return 0;
}

/*
 * Mirrors Linux axi_jesd204_rx_calc_device_clk() so the "Desired Device
 * Clock" line matches.
 */
static unsigned long axi_jesd204_rx_calc_device_clk(struct axi_jesd204_rx *jesd,
		unsigned long link_rate)
{
	if (jesd->version >= ADI_AXI_PCORE_VER(1, 7, 'a'))
		return no_os_div_u64((uint64_t) link_rate * jesd->data_path_width,
				     jesd->tpl_data_path_width);

	return link_rate;
}

static int axi_jesd204_rx_jesd204_link_pre_setup(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason,
		struct jesd204_link *lnk)
{
	struct axi_jesd204_rx_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct axi_jesd204_rx *jesd = priv->jesd;
	unsigned long link_rate, lane_rate, device_rate;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	ret = jesd204_link_get_device_clock(lnk, &link_rate);
	pr_debug("%s: Link%u device clock rate %lu (%d)\n",
		 __func__, lnk->link_id, link_rate, ret);
	if (ret) {
		pr_err("%s: Link%u get device clock rate failed (%d)\n",
		       __func__, lnk->link_id, ret);
		return ret;
	}

	ret = jesd204_link_get_rate_khz(lnk, &lane_rate);
	pr_debug("%s: Link%u lane rate %lu (%d)\n",
		 __func__, lnk->link_id, lane_rate, ret);
	if (ret) {
		pr_err("%s: Link%u get rate failed (%d)\n",
		       __func__, lnk->link_id, ret);
		return ret;
	}

	device_rate = axi_jesd204_rx_calc_device_clk(jesd, link_rate);

	pr_debug("%s: Link%u set device clock rate %lu Hz\n",
		 __func__, lnk->link_id, device_rate);

	pr_debug("%s: Link%u set link clock rate %lu Hz\n",
		 __func__, lnk->link_id, link_rate);

	pr_debug("%s: Link%u set lane rate %lu kHz\n",
		 __func__, lnk->link_id, lane_rate);

	if (jesd->device_clkgen) {
		ret = axi_clkgen_set_rate(jesd->device_clkgen, device_rate);
		if (ret) {
			pr_err("%s: Link%u set device clock rate %lu Hz failed (%d)\n",
			       __func__, lnk->link_id, device_rate, ret);
			return ret;
		}
		/* Reflect the new rate so "Reported Device Clock" tracks it. */
		jesd->device_clk_khz = device_rate / 1000;
	}

	ret = no_os_clk_set_rate(jesd->lane_clk, lane_rate);
	if (ret) {
		pr_err("%s: Link%u set lane rate %lu kHz failed (%d)\n",
		       __func__, lnk->link_id, lane_rate, ret);
		return ret;
	} else {
		pr_debug("%s: Link%u set lane rate %lu kHz\n",
			 __func__, lnk->link_id, lane_rate);
	}

	return JESD204_STATE_CHANGE_DONE;
}

static int axi_jesd204_rx_jesd204_link_setup(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason,
		struct jesd204_link *lnk)
{
	struct axi_jesd204_rx_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct axi_jesd204_rx *jesd = priv->jesd;
	int ret;

	if (reason != JESD204_STATE_OP_REASON_INIT)
		return JESD204_STATE_CHANGE_DONE;

	pr_debug("%s:%d link_num %u reason %s\n", __func__,
		 __LINE__, lnk->link_id, jesd204_state_op_reason_str(reason));

#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	ret = altera_gts_refclk_setup(jesd->refclk_ready, jesd->gts_pll_base);
	if (ret) {
		pr_err("%s: Link%u GTS refclk setup failed (%d)\n",
		       __func__, lnk->link_id, ret);
		return ret;
	}

	/*
	 * Receive only, and after the reference clock. The GTS receiver locks and
	 * adapts against live data, so releasing it before its reference exists
	 * lets it settle on whatever it found and stay there: rx_lockedtodata
	 * reads 0xf while the decoder still rejects 15-23% of octets as
	 * not-in-table, varying run to run.
	 *
	 * The transmit side keeps the earlier release on purpose. Moving both was
	 * tried and is worse -- the converter calibrates its own deframer against
	 * this FPGA's transmitter during CLOCKS_ENABLE, and a late TX release made
	 * adi_apollo_serdes_jrx_init_cal fail with -85 and left every link in CGS
	 * with SYNC asserted.
	 *
	 * The reference driver releases both from a work item queued during the
	 * lane-rate change (altera_adxcvr.c adxcvr_post_lane_rate_change ->
	 * schedule_work), so on Linux the release lands wherever the scheduler
	 * puts it rather than at a defined state.
	 */
	altera_gts_xcvr_reset(jesd->name, jesd->xcvr_base);
#endif
#ifdef CONFIG_CAPI_XCVR
	/* Same order as above: reference clock first, then the release. */
	if (jesd->xcvr) {
		ret = axi_jesd204_xcvr_refclk(jesd->name, jesd->xcvr);
		if (ret)
			return ret;

		ret = axi_jesd204_xcvr_release(jesd->name, jesd->xcvr);
		if (ret)
			return ret;
	}
#endif

	if (jesd->num_lanes != lnk->num_lanes)
		pr_info("Possible instantiation for multiple chips; HDL lanes %u, Link[%u] lanes %u\n",
			jesd->num_lanes, lnk->link_id, lnk->num_lanes);

	ret = axi_jesd204_rx_apply_config(jesd, lnk);
	if (ret) {
		pr_err("%s: Apply config Link%u failed (%d)\n",
		       __func__, lnk->link_id, ret);
		return ret;
	}

	return JESD204_STATE_CHANGE_DONE;
}

static int axi_jesd204_rx_jesd204_clks_enable(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason,
		struct jesd204_link *lnk)
{
	struct axi_jesd204_rx_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct axi_jesd204_rx *jesd = priv->jesd;

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	switch (reason) {
	case JESD204_STATE_OP_REASON_INIT:
		break;
	case JESD204_STATE_OP_REASON_UNINIT:
		return JESD204_STATE_CHANGE_DONE;
	default:
		return JESD204_STATE_CHANGE_DONE;
	}

	if (jesd->gt_reset_pll)
		axi_jesd_ext_reset(jesd->gt_reset_pll, jesd->gt_reset_done);

	return JESD204_STATE_CHANGE_DONE;
}

static int axi_jesd204_rx_jesd204_link_enable(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason,
		struct jesd204_link *lnk)
{
	struct axi_jesd204_rx_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct axi_jesd204_rx *jesd = priv->jesd;
	int ret;

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	switch (reason) {
	case JESD204_STATE_OP_REASON_INIT:
		break;
	case JESD204_STATE_OP_REASON_UNINIT:
#if 0
		if (!jesd->irq)
			cancel_delayed_work_sync(&jesd->watchdog_work);
		else
			disable_irq(jesd->irq);
#endif
		axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_DISABLE, 0x1);

		no_os_clk_disable(jesd->lane_clk);

		return JESD204_STATE_CHANGE_DONE;
	default:
		return JESD204_STATE_CHANGE_DONE;
	}

	if (jesd->gt_reset_dp)
		axi_jesd_ext_reset(jesd->gt_reset_dp, jesd->gt_reset_done);

	ret = no_os_clk_enable(jesd->lane_clk);
	if (ret) {
		pr_err("%s: Link%u enable lane clock failed (%d)\n",
		       __func__, lnk->link_id, ret);
		return ret;
	}
	axi_jesd204_rx_write(jesd, JESD204_RX_REG_SYSREF_STATUS, 0x3);
	axi_jesd204_rx_write(jesd, JESD204_RX_REG_LINK_DISABLE, 0x0);
#if 0
	if (!jesd->irq)
		schedule_delayed_work(&jesd->watchdog_work, HZ);
	else
		enable_irq(jesd->irq);
#endif
	return JESD204_STATE_CHANGE_DONE;
}

static int axi_jesd204_rx_jesd204_link_running(struct jesd204_dev *jdev,
		enum jesd204_state_op_reason reason,
		struct jesd204_link *lnk)
{
	struct axi_jesd204_rx_jesd204_priv *priv = jesd204_dev_priv(jdev);
	struct axi_jesd204_rx *jesd = priv->jesd;
	unsigned int link_status;
	int retry = 20;

	pr_debug("%s:%d link_num %u reason %s\n", __func__, __LINE__,
		 lnk->link_id, jesd204_state_op_reason_str(reason));

	if (reason == JESD204_STATE_OP_REASON_INIT) {
		do {
			no_os_mdelay(4);
			axi_jesd204_rx_read(jesd, JESD204_RX_REG_LINK_STATUS, &link_status);
			link_status &= 0x3;
		} while (link_status != JESD204_LINK_STATUS_DATA && retry--);

		if (link_status != JESD204_LINK_STATUS_DATA) {
			const char *_status = (jesd->encoder == JESD204_ENCODER_8B10B) ?
					      axi_jesd204_rx_link_status_label[link_status] :
					      axi_jesd204_rx_link_status_64b66b_l[link_status];

			pr_err("%s: Link%u status failed (%s)\n",
			       __func__, lnk->link_id, _status);

			return JESD204_STATE_CHANGE_ERROR;
		}
	}

	return JESD204_STATE_CHANGE_DONE;
}

static const struct jesd204_dev_data jesd204_axi_jesd204_rx_init = {
	.state_ops = {
		[JESD204_OP_LINK_PRE_SETUP] = {
			.per_link = axi_jesd204_rx_jesd204_link_pre_setup,
		},
		[JESD204_OP_LINK_SETUP] = {
			.per_link = axi_jesd204_rx_jesd204_link_setup,
		},
		[JESD204_OP_CLOCKS_ENABLE] = {
			.per_link = axi_jesd204_rx_jesd204_clks_enable,
		},
		[JESD204_OP_LINK_ENABLE] = {
			.per_link = axi_jesd204_rx_jesd204_link_enable,
		},
		[JESD204_OP_LINK_RUNNING] = {
			.per_link = axi_jesd204_rx_jesd204_link_running,
		},
	},
	.sizeof_priv = sizeof(struct axi_jesd204_rx_jesd204_priv),
};

/**
 * @brief Device initialization.
 * @param jesd204 - The device structure.
 * @param init - The structure containing the device initial parameters.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_init_legacy(struct axi_jesd204_rx **jesd204,
				   const struct jesd204_rx_init *init)
{
	struct axi_jesd204_rx *jesd;
	uint32_t synth_1;
	uint32_t magic;
	uint32_t status;
	uint32_t tmp;

	jesd = (struct axi_jesd204_rx *)no_os_malloc(sizeof(*jesd));
	if (!jesd)
		return -1;

	jesd->name = init->name;
	jesd->base = init->base;
	jesd->device_clk_khz = init->device_clk_khz;
	jesd->lane_clk_khz = init->lane_clk_khz;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_MAGIC, &magic);
	if (magic != JESD204_RX_MAGIC) {
		printf("%s: Unexpected peripheral identifier %.08"PRIX32"\n",
		       jesd->name, magic);
		goto err;
	}

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_VERSION, &jesd->version);
	if (PCORE_VERSION_MAJOR(jesd->version) != 1) {
		printf("%s: Unsupported peripheral version %"
		       ""PRIu32".%"PRIu32".%"PRIu32"\n",
		       jesd->name,
		       PCORE_VERSION_MAJOR(jesd->version),
		       PCORE_VERSION_MINOR(jesd->version),
		       PCORE_VERSION_PATCH(jesd->version));
		goto err;
	}

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_NUM_LANES,
			    &jesd->num_lanes);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_DATA_PATH_WIDTH, &tmp);
	jesd->data_path_width = 1 << JESD204_SYNTH_DATA_PATH_WIDTH_GET(tmp);
	jesd->tpl_data_path_width = JESD204_TPL_DATA_PATH_WIDTH_GET(tmp);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_REG_1,
			    &synth_1);
	jesd->encoder = JESD204_RX_ENCODER_GET(synth_1);

	if (jesd->encoder == JESD204_ENCODER_UNKNOWN)
		jesd->encoder = JESD204_ENCODER_8B10B;
	else if (jesd->encoder >= JESD204_ENCODER_MAX)
		goto err;

	jesd->config.octets_per_frame = init->octets_per_frame;
	jesd->config.frames_per_multiframe = init->frames_per_multiframe;
	jesd->config.subclass_version = init->subclass;

	axi_jesd204_rx_lane_clk_disable(jesd);

	status = axi_jesd204_rx_apply_config_legacy(jesd, &jesd->config);
	if (status != 0)
		goto err;

	*jesd204 = jesd;

	return 0;

err:
	no_os_free(jesd);

	return -1;
}

/**
 * @brief Device initialization, JESD FSM ON.
 * @param jesd204 - The device structure.
 * @param init - The structure containing the device initial parameters.
 * @return Returns 0 in case of success or negative error code otherwise.
 */
int32_t axi_jesd204_rx_init(struct axi_jesd204_rx **jesd204,
			    const struct jesd204_rx_init *init)
{
	struct axi_jesd204_rx_jesd204_priv *priv;
	struct axi_jesd204_rx *jesd;
	uint32_t synth_1;
	uint32_t magic;
	uint32_t tmp;
	int ret = -ENODEV;

	jesd = (struct axi_jesd204_rx *)no_os_calloc(1, sizeof(*jesd));
	if (!jesd)
		return -ENOMEM;

	jesd->name = init->name;
	jesd->base = init->base;
	jesd->device_clk_khz = init->device_clk_khz;
	jesd->lane_clk_khz = init->lane_clk_khz;

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_MAGIC, &magic);
	if (magic != JESD204_RX_MAGIC) {
		printf("%s: Unexpected peripheral identifier %.08"PRIX32"\n",
		       jesd->name, magic);
		goto err;
	}

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_VERSION, &jesd->version);
	if (PCORE_VERSION_MAJOR(jesd->version) != 1) {
		printf("%s: Unsupported peripheral version %"
		       ""PRIu32".%"PRIu32".%"PRIu32"\n",
		       jesd->name,
		       PCORE_VERSION_MAJOR(jesd->version),
		       PCORE_VERSION_MINOR(jesd->version),
		       PCORE_VERSION_PATCH(jesd->version));
		goto err;
	}

	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_NUM_LANES,
			    &jesd->num_lanes);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_DATA_PATH_WIDTH, &tmp);
	jesd->data_path_width = 1 << JESD204_SYNTH_DATA_PATH_WIDTH_GET(tmp);
	jesd->tpl_data_path_width = JESD204_TPL_DATA_PATH_WIDTH_GET(tmp);
	axi_jesd204_rx_read(jesd, JESD204_RX_REG_SYNTH_REG_1,
			    &synth_1);
	jesd->encoder = JESD204_RX_ENCODER_GET(synth_1);

	if (jesd->encoder == JESD204_ENCODER_UNKNOWN)
		jesd->encoder = JESD204_ENCODER_8B10B;
	else if (jesd->encoder >= JESD204_ENCODER_MAX)
		goto err;

	jesd->config.octets_per_frame = init->octets_per_frame;
	jesd->config.frames_per_multiframe = init->frames_per_multiframe;
	jesd->config.subclass_version = init->subclass;

	jesd->lane_clk = init->lane_clk;

	/* Optional GT reset GPIOs (Versal) */
	if (init->gt_reset_pll)
		no_os_gpio_get_optional(&jesd->gt_reset_pll, init->gt_reset_pll);
	if (init->gt_reset_dp)
		no_os_gpio_get_optional(&jesd->gt_reset_dp, init->gt_reset_dp);
	if (init->gt_reset_done)
		no_os_gpio_get_optional(&jesd->gt_reset_done, init->gt_reset_done);

	if (jesd->gt_reset_pll)
		no_os_gpio_direction_output(jesd->gt_reset_pll, NO_OS_GPIO_LOW);
	if (jesd->gt_reset_dp)
		no_os_gpio_direction_output(jesd->gt_reset_dp, NO_OS_GPIO_LOW);
	if (jesd->gt_reset_done)
		no_os_gpio_direction_input(jesd->gt_reset_done);

#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	/* Optional Intel GTS refclk bring-up; driven at JESD204 link setup. */
	if (init->refclk_ready)
		no_os_gpio_get_optional(&jesd->refclk_ready, init->refclk_ready);
	jesd->gts_pll_base = init->gts_pll_base;
	jesd->xcvr_base = init->xcvr_base;
#endif
#ifdef CONFIG_CAPI_XCVR
	jesd->xcvr = init->xcvr;
#endif

	ret = jesd204_dev_register(&jesd->jdev, &jesd204_axi_jesd204_rx_init);
	if (ret)
		goto err;

	priv = jesd204_dev_priv(jesd->jdev);
	priv->jesd = jesd;

	*jesd204 = jesd;

	return 0;

err:
#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	no_os_gpio_remove(jesd->refclk_ready);
#endif
	no_os_free(jesd);

	return ret;
}

/**
 * @brief Free resoulces allocated for JESD204 RX peripheral.
 * @param jesd - The device structure.
 * @return Returns 0 in case of success or negative error code.
 */
int32_t axi_jesd204_rx_remove(struct axi_jesd204_rx *jesd)
{
#ifdef CONFIG_ALTERA_PLATFORM_NIOSV
	no_os_gpio_remove(jesd->refclk_ready);
#endif
	no_os_free(jesd);

	return 0;
}
