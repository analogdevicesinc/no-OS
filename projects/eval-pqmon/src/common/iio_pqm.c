/*******************************************************************************
 *   @file   iio_pqm.c
 *   @brief  IIO pqm interfacing functionalities
 *   @author Robert Budai (robert.budai@analog.com)
 ********************************************************************************
 * Copyright (c) 2024 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/

#include "iio_pqm.h"
#include "pq_events.h"
#include "time_sync.h"
#include <stdlib.h>
#include "flash_storage.h"

#define PQM_VOLTAGE_CHANNEL(_idx, _scan_idx, _name)                            \
  {                                                                            \
    .name = _name, .ch_type = IIO_VOLTAGE, .channel = _idx,                    \
    .scan_index = _scan_idx, .indexed = true, .scan_type = &pqm_scan_type,     \
    .attributes = voltage_pqm_attributes, .ch_out = false                      \
  }

#define PQM_CURRENT_CHANNEL(_idx, _scan_idx, _name)                            \
  {                                                                            \
    .name = _name, .ch_type = IIO_CURRENT, .channel = _idx,                    \
    .scan_index = _scan_idx, .indexed = true, .scan_type = &pqm_scan_type,     \
    .attributes = current_pqm_attributes, .ch_out = false                      \
  }

#define PQM_EVENT_CHANNEL(_idx, _scan_idx, _name, _attrb_def)			\
{										\
    .name = _name, .ch_type = IIO_COUNT, .channel = _idx,                       \
    .scan_index = _scan_idx, .indexed = true,                                   \
    .scan_type = 0, .attributes = _attrb_def,                      		\
    .ch_out = true                                                              \
}

#define EVENT_COMMON_ATTR                                                       \
{                                                                               \
        .name = "countEvent",                                                   \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_COUNT,                                               \
},                                                                              \
{                                                                               \
        .name = "startTime",                                                    \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_START_TIME,                                          \
},                                                                              \
{                                                                               \
        .name = "endTime",                                                      \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_END_TIME,                                            \
},                                                                              \
{                                                                               \
        .name = "durationInCycles",                                             \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_DURATION_IN_CYCL,                                    \
},                                                                              \
{                                                                               \
        .name = "totalEvent",                                                   \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_TOTAL,                                               \
},                                                                              \
{                                                                               \
        .name = "active",                                                       \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_ACTIVE,                                              \
},                                                                              \
{                                                                               \
        .name = "onsetTime",                                                    \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_ONSET,                                               \
},                                                                              \
{                                                                               \
        .name = "onsetCount",                                                   \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_ONSET_COUNT,                                         \
},                                                                              \
{                                                                               \
        .name = "triggerPhase",                                                 \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_TRIG,                                                \
},                                                                              \
{                                                                               \
        .name = "affectedPhases",                                               \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_AFFECTED,                                            \
},                                                                              \
{                                                                               \
        .name = "minMagPhase",                                                  \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_MIN_PH,                                              \
},                                                                              \
{                                                                               \
        .name = "maxMagPhase",                                                  \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_MAX_PH,                                              \
},                                                                              \
{                                                                               \
        .name = "pendingEvent",                                                 \
        .show = read_ch_attr,                                                   \
        .priv = CHAN_EVENT_PENDING,                                             \
},                                                                              \
{                                                                               \
        .name = "event_ack",                                                    \
        .show = read_ch_attr,                                                   \
        .store = write_ch_attr,                                                 \
        .priv = CHAN_EVENT_ACK,                                                 \
}

volatile bool configChanged = false;
volatile bool processData = true;
struct pqm_desc *pqm_desc_global = NULL;

/**
 * @brief utility function for computing next upcoming channel.
 * @param ch_mask - active channels .
 * @param last_idx -  previous index.
 * @param new_idx - upcoming channel index, return param.
 * @return 1 if there are more channels, 0 if done.
 */
static bool get_next_ch_idx(uint32_t ch_mask, uint32_t last_idx,
			    uint32_t *new_idx)
{
	last_idx++;
	ch_mask >>= last_idx;
	if (!ch_mask) {
		*new_idx = -1;
		return 0;
	}
	while (!(ch_mask & 1)) {
		last_idx++;
		ch_mask >>= 1;
	}
	*new_idx = last_idx;

	return 1;
}

/* Event type names, in pq_ev_type (event channel) order */
static const char *const pq_event_names[PQ_EV_NUM_TYPES] = {
	"dips", "swells", "rvc", "intrpt", "intrpt_line", "overcurrent"
};

/* Phase names of the event masks; N only for overcurrent */
static const char *const pq_phase_names[PQ_EV_OC_PHASES] = {
	"A", "B", "C", "N"
};

/* Phases a mask of this event type can hold */
static int pq_type_phases(int type)
{
	return type == PQ_EV_OVERCURRENT ? PQ_EV_OC_PHASES : PQ_EV_NUM_PHASES;
}

/* Phase mask as names ("A B C N"), "-" if none */
static int phase_list(char *buf, uint32_t len, uint32_t mask, int phases,
		      const char *sep)
{
	uint32_t n = 0;

	if (!len)
		return 0;
	buf[0] = '\0';
	for (int p = 0; p < phases; p++) {
		if (!(mask & (1 << p)))
			continue;
		if (n >= len - 1)
			break;
		n += snprintf(buf + n, len - n, "%s%s", n ? sep : "",
			      pq_phase_names[p]);
	}
	if (n >= len)
		n = len - 1;

	return n ? (int)n : snprintf(buf, len, "-");
}

/* Parse "A B C N" (spaces or commas, any case) into a phase mask */
static int parse_phases(const char *buf, uint32_t len, uint32_t *mask)
{
	uint32_t m = 0;

	for (uint32_t i = 0; i < len && buf[i]; i++) {
		switch (buf[i]) {
		case 'a': case 'A':
			m |= 1;
			break;
		case 'b': case 'B':
			m |= 2;
			break;
		case 'c': case 'C':
			m |= 4;
			break;
		case 'n': case 'N':
			m |= 8;
			break;
		case ' ': case ',': case '\n': case '\r': case '\t':
			break;
		default:
			return -EINVAL;
		}
	}
	*mask = m;

	return 0;
}

/* time_source and rtc_status values, in enum order */
static const char *const time_source_names[] = { "none", "rtc", "host" };
static const char *const rtc_status_names[] = { "absent", "invalid", "ok" };

/**
 * @brief last_onset: "<seq> <type> <startTime> <triggerPhase> <active>".
 * seq counts the starts of all types, so one read shows a new start;
 * trigger phases are comma separated ("A,B") or "-".
 * @param buf - output buffer
 * @param len - buffer length
 * @return length written
 */
static int read_last_onset(char *buf, uint32_t len)
{
	char trig[8] = "-";
	enum pq_ev_type type;
	ADI_PQLIB_TIME start;
	uint8_t mask;
	uint32_t seq;

	seq = pq_events_last_onset(&type, &start, &mask);
	if (!seq)
		return snprintf(buf, len, "0 - 0 - 0");

	phase_list(trig, sizeof(trig), mask, pq_type_phases(type), ",");

	return snprintf(buf, len, "%" PRIu32 " %s %" PRId64 " %s %d", seq,
			pq_event_names[type], start, trig,
			pq_events_active(type) ? 1 : 0);
}

/**
 * @brief event_counts: onsetCount of every event channel, then totalEvent
 * of every event channel, in channel order.
 * @param buf - output buffer
 * @param len - buffer length
 * @return length written
 */
static int read_event_counts(char *buf, uint32_t len)
{
	int n = 0;

	for (int t = 0; t < PQ_EV_NUM_TYPES; t++)
		n += snprintf(buf + n, len - n, "%s%" PRIu32, t ? " " : "",
			      pq_events_onsets(t));
	for (int t = 0; t < PQ_EV_NUM_TYPES; t++)
		n += snprintf(buf + n, len - n, " %" PRIu32,
			      pq_events_total(t));

	return n;
}

/**
 * @brief Read a pqm device attribute.
 *
 * @param device    - The iio device structure
 * @param buf       - Buffer to be filled with requested data
 * @param len 	    - Length of the received command buffer in bytes
 * @param channel   - Command channel info
 * @param attr_id   - attribute descriptor
 * @return          - The length of the buffer in case of success, negative
 * value otherwise
 */
int read_pqm_attr(void *device, char *buf, uint32_t len,
		  const struct iio_ch_info *channel, intptr_t attr_id)
{
	struct pqm_desc *desc;
	if (!device)
		return -ENODEV;
	desc = device;
	if (attr_id < PQM_DEVICE_ATTR_NUMBER) {
		switch (attr_id) {
		case NOMINAL_VOLTAGE:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.nominalVoltage);
		case VOLTAGE_SCALE:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.voltageScale);
		case CURRENT_SCALE:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.currentScale);
		case OVERCURRENT_THRESHOLD:
			return snprintf(buf, len, "%.3f",
					pqlibExample.exampleConfig
					.overcurrentThreshold);
		case OVERCURRENT_PHASES:
			return phase_list(buf, len,
					  pqlibExample.exampleConfig
					  .overcurrentPhases,
					  PQ_EV_OC_PHASES, " ");
		case DIP_THRESHOLD:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.dipThreshold);
		case DIP_HYSTERESIS:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.dipHysteresis);
		case SWELL_THRESHOLD:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.swellThreshold);
		case SWELL_HYSTERESIS:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.swellHysteresis);
		case INTERP_THRESHOLD:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.intrpThreshold);
		case INTERP_HYSTERESIS:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.intrpHysteresis);
		case RVC_THRESHOLD:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.rvcThreshold);
		case RVC_HYSTERESIS:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.rvcHysteresis);
		case MSV_CARRIER_FREQUENCY:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.msvCarrierFrequency);
		case MSV_RECORDING_LENGTH:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.msvRecordingLength);
		case MSV_THRESHOLD:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.msvThreshold);
		case V_CONSEL:
			return snprintf(buf, len,
					pqm_v_consel_available[pqlibExample.exampleConfig.vconsel]);
		case V_CONSEL_AVAILABLE:
			strcpy(buf, "");
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_v_consel_available); i++) {
				strcat(buf, pqm_v_consel_available[i]);
				if (i != NO_OS_ARRAY_SIZE(pqm_v_consel_available) - 1)
					strcat(buf, " ");
			}
			return strlen(buf);
		case FLICKER_MODEL:
			return snprintf(buf, len,
					pqm_flicker_model_available[pqlibExample.exampleConfig.flickerModel]);
		case FLICKER_MODEL_AVAILABLE:
			strcpy(buf, "");
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_flicker_model_available); i++) {
				strcat(buf, pqm_flicker_model_available[i]);
				if (i != NO_OS_ARRAY_SIZE(pqm_flicker_model_available) - 1)
					strcat(buf, " ");
			}
			return strlen(buf);
		case NOMINAL_FREQUENCY:
			return snprintf(buf, len, "%" PRIu32 "",
					pqlibExample.exampleConfig.nominalFrequency);
		case NOMINAL_FREQUENCY_AVAILABLE:
			strcpy(buf, "");
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_nominal_frequency_available); i++) {
				strcat(buf, pqm_nominal_frequency_available[i]);
				if (i != NO_OS_ARRAY_SIZE(pqm_nominal_frequency_available) - 1)
					strcat(buf, " ");
			}
			return strlen(buf);
		case PROCESS_DATA:
			return snprintf(buf, len, "%s", (processData) ? "1" : "0");
		case FW_VERSION_NR:
			return snprintf(buf, len, "%.1f", FW_VERSION);
			/* only if zero sequence enabled */
#if ADI_PQLIB_CFG_DISABLE_SYMM_COMP == 0
		case NEG_UNB_VOLTAGE_RATIO:
			return snprintf(
				       buf, len, "%.2f",
				       convert_pct_type(pqlibExample.output->params1012Cycles
							.voltageUnb.negUnbRatio));
		case ZERO_UNB_VOLTAGE_RATIO:
			return snprintf(
				       buf, len, "%.2f",
				       convert_pct_type(pqlibExample.output->params1012Cycles
							.voltageUnb.zeroUnbRatio));
		case SZRO_VOLTAGE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_type(pqlibExample.output->params1012Cycles
							  .voltageUnb.zeroSeqMag));
		case SZRO_VOLTAGE_ANGLE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_angle_type(pqlibExample.output->params1012Cycles
								.voltageUnb.zeroSeqAngle));
		case SPOS_VOLTAGE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_type(pqlibExample.output->params1012Cycles
							  .voltageUnb.posSeqMag));
		case SPOS_VOLTAGE_ANGLE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_angle_type(pqlibExample.output->params1012Cycles
								.voltageUnb.posSeqAngle));
		case SNEG_VOLTAGE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_type(pqlibExample.output->params1012Cycles
							  .voltageUnb.negSeqMag));
		case SNEG_VOLTAGE_ANGLE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_angle_type(pqlibExample.output->params1012Cycles
								.voltageUnb.negSeqAngle));
		case NEG_UNB_CURRENT_RATIO:
			return snprintf(
				       buf, len, "%.2f",
				       convert_pct_type(pqlibExample.output->params1012Cycles
							.currentUnb.negUnbRatio));
		case ZERO_UNB_CURRENT_RATIO:
			return snprintf(
				       buf, len, "%.2f",
				       convert_pct_type(pqlibExample.output->params1012Cycles
							.currentUnb.zeroUnbRatio));
		case SZRO_CURRENT:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_type(pqlibExample.output->params1012Cycles
							  .currentUnb.zeroSeqMag));
		case SZRO_CURRENT_ANGLE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_angle_type(pqlibExample.output->params1012Cycles
								.currentUnb.zeroSeqAngle));
		case SPOS_CURRENT:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_type(pqlibExample.output->params1012Cycles
							  .currentUnb.posSeqMag));
		case SPOS_CURRENT_ANGLE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_angle_type(pqlibExample.output->params1012Cycles
								.currentUnb.posSeqAngle));
		case SNEG_CURRENT:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_type(pqlibExample.output->params1012Cycles
							  .currentUnb.negSeqMag));
		case SNEG_CURRENT_ANGLE:
			return snprintf(
				       buf, len, "%.2f",
				       convert_fract_angle_type(pqlibExample.output->params1012Cycles
								.currentUnb.negSeqAngle));
#endif
		case CAL_TYPE:
			if (pqlibExample.exampleConfig.calibrationType < NO_OS_ARRAY_SIZE(
				    pqm_calibration_type_available))
				return snprintf(buf, len, "%s",
						pqm_calibration_type_available[pqlibExample.exampleConfig.calibrationType]);
			return snprintf(buf, len, "GAIN");
		case CAL_TYPE_AVAILABLE:
			strcpy(buf, "");
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_calibration_type_available); i++) {
				strcat(buf, pqm_calibration_type_available[i]);
				if (i != NO_OS_ARRAY_SIZE(pqm_calibration_type_available) - 1)
					strcat(buf, " ");
			}
			return strlen(buf);
		case CAL_STATUS:
			return snprintf(buf, len, "%s", calibration_get_status_string());
		case CAL_PHASE:
			if (calibrationCtx.phase < NO_OS_ARRAY_SIZE(pqm_calibration_phase_available))
				return snprintf(buf, len, "%s",
						pqm_calibration_phase_available[calibrationCtx.phase]);
			return snprintf(buf, len, "A");
		case CAL_PHASE_AVAILABLE:
			strcpy(buf, "");
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_calibration_phase_available); i++) {
				strcat(buf, pqm_calibration_phase_available[i]);
				if (i != NO_OS_ARRAY_SIZE(pqm_calibration_phase_available) - 1)
					strcat(buf, " ");
			}
			return strlen(buf);
		case CAL_NOMINAL_CURRENT:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.calNominalCurrent);
		case CAL_NOMINAL_VOLTAGE:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.calNominalVoltage);
		case CAL_OFFSET_CURRENT:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.calOffsetCurrent);
		case CAL_OFFSET_VOLTAGE:
			return snprintf(buf, len, "%.2f",
					pqlibExample.exampleConfig.calOffsetVoltage);
		case CAL_START:
			return snprintf(buf, len, "%s",
					calibration_is_active() ? "1" : "0");
		case CAL_GAIN_I_ERROR_BEFORE:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.gain_i_error_before);
		case CAL_GAIN_V_ERROR_BEFORE:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.gain_v_error_before);
		case CAL_GAIN_I_ERROR_AFTER:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.gain_i_error_after);
		case CAL_GAIN_V_ERROR_AFTER:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.gain_v_error_after);
		case CAL_OFFSET_I_ERROR_BEFORE:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.offset_i_error_before);
		case CAL_OFFSET_V_ERROR_BEFORE:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.offset_v_error_before);
		case CAL_OFFSET_I_ERROR_AFTER:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.offset_i_error_after);
		case CAL_OFFSET_V_ERROR_AFTER:
			return snprintf(buf, len, "%.6f",
					calibrationCtx.result.offset_v_error_after);

		/* Flash storage attributes */
		case FLASH_CAL_SAVE:
			return snprintf(buf, len, "0");
		case FLASH_CAL_LOAD:
			return snprintf(buf, len, "0");
		case FLASH_CAL_ERASE:
			return snprintf(buf, len, "0");
		case FLASH_STAT: {
			FLASH_CALIBRATION_DATA tmp_data;
			int flash_ret = flash_read_calibration(&tmp_data);
			switch (flash_ret) {
			case FLASH_STATUS_OK:
				return snprintf(buf, len, "ok");
			case FLASH_STATUS_NO_DATA:
				return snprintf(buf, len, "no_data");
			case FLASH_STATUS_INVALID_CRC:
				return snprintf(buf, len, "crc_error");
			case FLASH_STATUS_INVALID_VERSION:
				return snprintf(buf, len, "version_error");
			case FLASH_STATUS_INVALID_MAGIC:
				return snprintf(buf, len, "invalid_magic");
			default:
				return snprintf(buf, len, "error");
			}
		}

		case WAVEFORM_CAPTURE_MODE_ATTR:
			if (desc->waveform_capture_mode < NO_OS_ARRAY_SIZE(
				    pqm_waveform_capture_mode_available))
				return snprintf(buf, len, "%s",
						pqm_waveform_capture_mode_available[desc->waveform_capture_mode]);
			return snprintf(buf, len, "disabled");
		case WAVEFORM_CAPTURE_MODE_AVAILABLE:
			strcpy(buf, "");
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_waveform_capture_mode_available); i++) {
				strcat(buf, pqm_waveform_capture_mode_available[i]);
				if (i != NO_OS_ARRAY_SIZE(pqm_waveform_capture_mode_available) - 1)
					strcat(buf, " ");
			}
			return strlen(buf);
		case WAVEFORM_SEQ_ID:
			return snprintf(buf, len, "%" PRIu32,
					pqlibExample.input1012Cycles.sequenceNumber);
		case WAVEFORM_ONESHOT_BLOCKS:
			return snprintf(buf, len, "%" PRIu32,
					desc->oneshot_blocks_remaining);
		case WAVEFORM_BLOCK_COUNT:
			return snprintf(buf, len, "%" PRIu32,
					desc->waveform_block_count);
		case WAVEFORM_TIME_ANCHOR: {
			uint32_t block;
			ADI_PQLIB_TIME t;

			afe_waveform_time_anchor(&block, &t);
			return snprintf(buf, len, "%" PRIu32 " %" PRId64,
					block, t);
		}
		case LINE_FREQUENCY: {
			/* IEC 61000-4-30 10 s value, mHz */
			const ADI_PQLIB_OUTPUT *out = pqlibExample.output;

			return snprintf(buf, len, "%.3f", out ?
					out->frequency.frequency / 1000.0 :
					0.0);
		}
		case LINE_FREQUENCY_CYCLE: {
			/* last cycle: T = (PERIOD + 1) / (8 kHz * 2^16) */
			uint32_t period = pqlibExample.inputCycle.PERIOD;

			return snprintf(buf, len, "%.3f", period ?
					524288000.0 / (period + 1.0) : 0.0);
		}
		case ENERGY_RESET:
			return snprintf(buf, len, "0");
		case ENERGY_TIME:
			return snprintf(buf, len, "%.3f", afe_energy_time());
		case CLEAR_EVENTS:
			return snprintf(buf, len, "0");
		case BOGUS_EVENT_COUNT:
			return snprintf(buf, len, "%" PRIu32,
					bogus_event_count);
		case LAST_ONSET:
			return read_last_onset(buf, len);
		case EVENT_COUNTS:
			return read_event_counts(buf, len);
		case SYSTEM_TIME: {
			ADI_PQLIB_TIME now = 0;

			adi_pqlib_GetTime(pqlibExample.hDevice, &now);
			return snprintf(buf, len, "%" PRId64, now);
		}
		case TIME_SOURCE:
			return snprintf(buf, len, "%s",
					time_source_names[time_sync_source()]);
		case TIME_CORRECTION:
			return snprintf(buf, len, "%" PRId64,
					time_sync_last_correction());
		case RTC_STATUS: {
			enum time_sync_rtc_status st = time_sync_rtc_status();

			return snprintf(buf, len, "%s", rtc_status_names[st]);
		}

		case FLASH_CAL_DATA: {
			FLASH_CALIBRATION_DATA flash_data;
			int ret;
			int offset = 0;

			/* Initialize flash if needed */
			if (!flash_storage_is_initialized()) {
				ret = flash_storage_init();
				if (ret != FLASH_STATUS_OK)
					return snprintf(buf, len, "flash_init_error");
			}

			/* Read calibration data from flash */
			ret = flash_read_calibration(&flash_data);
			if (ret != FLASH_STATUS_OK)
				return snprintf(buf, len, "no_data");

			/* Format summary for all channels */
			offset += snprintf(buf + offset, len - offset,
					   "CH_A:gain=%d,off=%d,i_gain=0x%x,i_gain_err=%.5f%%,v_gain=0x%x,"
					   "v_gain_err=%.5f%%,i_rmsos=0x%x,i_off_err=%.5f%%,v_rmsos=0x%x,v_off_err=%.5f%%;",
					   flash_data.channel[0].gain_calibrated ? 1 : 0,
					   flash_data.channel[0].offset_calibrated ? 1 : 0,
					   flash_data.channel[0].i_gain,
					   flash_data.channel[0].gain_i_error * 100,
					   flash_data.channel[0].v_gain,
					   flash_data.channel[0].gain_v_error * 100,
					   flash_data.channel[0].i_rmsos,
					   flash_data.channel[0].offset_i_error * 100,
					   flash_data.channel[0].v_rmsos,
					   flash_data.channel[0].offset_v_error * 100);

			offset += snprintf(buf + offset, len - offset,
					   "CH_B:gain=%d,off=%d,i_gain=0x%x,i_gain_err=%.5f%%,v_gain=0x%x,"
					   "v_gain_err=%.5f%%,i_rmsos=0x%x,i_off_err=%.5f%%,v_rmsos=0x%x,v_off_err=%.5f%%;",
					   flash_data.channel[1].gain_calibrated ? 1 : 0,
					   flash_data.channel[1].offset_calibrated ? 1 : 0,
					   flash_data.channel[1].i_gain,
					   flash_data.channel[1].gain_i_error * 100,
					   flash_data.channel[1].v_gain,
					   flash_data.channel[1].gain_v_error * 100,
					   flash_data.channel[1].i_rmsos,
					   flash_data.channel[1].offset_i_error * 100,
					   flash_data.channel[1].v_rmsos,
					   flash_data.channel[1].offset_v_error * 100);

			offset += snprintf(buf + offset, len - offset,
					   "CH_C:gain=%d,off=%d,i_gain=0x%x,i_gain_err=%.5f%%,v_gain=0x%x,"
					   "v_gain_err=%.5f%%,i_rmsos=0x%x,i_off_err=%.5f%%,v_rmsos=0x%x,v_off_err=%.5f%%;",
					   flash_data.channel[2].gain_calibrated ? 1 : 0,
					   flash_data.channel[2].offset_calibrated ? 1 : 0,
					   flash_data.channel[2].i_gain,
					   flash_data.channel[2].gain_i_error * 100,
					   flash_data.channel[2].v_gain,
					   flash_data.channel[2].gain_v_error * 100,
					   flash_data.channel[2].i_rmsos,
					   flash_data.channel[2].offset_i_error * 100,
					   flash_data.channel[2].v_rmsos,
					   flash_data.channel[2].offset_v_error * 100);

			return offset;
		}

		default:
			return snprintf(buf, len, "%.2f", desc->pqm_global_attr[attr_id]);
		}
	} else {
		return -EINVAL;
	}
}

/**
 * @brief Write a pqm device attribute.
 *
 * @param device    - The iio device structure
 * @param buf       - Buffer to be filled with requested data
 * @param len 	    - Length of the received command buffer in bytes
 * @param channel   - Command channel info
 * @param attr_id   - attribute descriptor
 * @return          - The length of the buffer in case of success, negative
 * value otherwise
 */
int write_pqm_attr(void *device, char *buf, uint32_t len,
		   const struct iio_ch_info *channel, intptr_t attr_id)
{
	struct pqm_desc *desc;
	float value = atof(buf);

	if (!device)
		return -ENODEV;
	desc = device;
	if (attr_id < PQM_DEVICE_ATTR_NUMBER) {
		configChanged = true;

		switch (attr_id) {
		case NOMINAL_VOLTAGE:
			pqlibExample.exampleConfig.nominalVoltage = value;
			break;
		case VOLTAGE_SCALE:
			pqlibExample.exampleConfig.voltageScale = value;
			break;
		case CURRENT_SCALE:
			pqlibExample.exampleConfig.currentScale = value;
			break;
		case OVERCURRENT_THRESHOLD: {
			/* written to the AFE at once: no measurement restart */
			bool clamped = false;

			configChanged = false;
			if (value < 0)
				return -EINVAL;
			convert_amps_to_oilvl(value, pqlibExample.exampleConfig
					      .currentScale, &clamped);
			if (clamped)
				return -EINVAL;
			pqlibExample.exampleConfig.overcurrentThreshold = value;
			if (pqm_apply_overcurrent())
				return -EIO;
			break;
		}
		case OVERCURRENT_PHASES: {
			uint32_t mask;

			configChanged = false;
			if (parse_phases(buf, len, &mask))
				return -EINVAL;
			pqlibExample.exampleConfig.overcurrentPhases = mask;
			if (pqm_apply_overcurrent())
				return -EIO;
			break;
		}
		case DIP_THRESHOLD:
			pqlibExample.exampleConfig.dipThreshold = value;
			break;
		case DIP_HYSTERESIS:
			pqlibExample.exampleConfig.dipHysteresis = value;
			break;
		case SWELL_THRESHOLD:
			pqlibExample.exampleConfig.swellThreshold = value;
			break;
		case SWELL_HYSTERESIS:
			pqlibExample.exampleConfig.swellHysteresis = value;
			break;
		case INTERP_THRESHOLD:
			pqlibExample.exampleConfig.intrpThreshold = value;
			break;
		case INTERP_HYSTERESIS:
			pqlibExample.exampleConfig.intrpHysteresis = value;
			break;
		case RVC_THRESHOLD:
			pqlibExample.exampleConfig.rvcThreshold = value;
			break;
		case RVC_HYSTERESIS:
			pqlibExample.exampleConfig.rvcHysteresis = value;
			break;
		case MSV_CARRIER_FREQUENCY:
			pqlibExample.exampleConfig.msvCarrierFrequency = value;
			break;
		case MSV_RECORDING_LENGTH:
			pqlibExample.exampleConfig.msvRecordingLength = value;
			break;
		case MSV_THRESHOLD:
			pqlibExample.exampleConfig.msvThreshold = value;
			break;
		case V_CONSEL:
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_v_consel_available); i++) {
				if (strcmp(buf, pqm_v_consel_available[i]) == 0) {
					pqlibExample.exampleConfig.vconsel = i;
					return len;
				}
			}
			return -EINVAL;
		case FLICKER_MODEL:
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_flicker_model_available); i++) {
				if (strcmp(buf, pqm_flicker_model_available[i]) == 0) {
					pqlibExample.exampleConfig.flickerModel = i;
					return len;
				}
			}
			return -EINVAL;
		case NOMINAL_FREQUENCY:
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_nominal_frequency_available); i++) {
				if (strcmp(buf, pqm_nominal_frequency_available[i]) == 0) {
					pqlibExample.exampleConfig.nominalFrequency = value;
					return len;
				}
			}
			return -EINVAL;
		case PROCESS_DATA:
			configChanged = false;
			if (!strcmp(buf, "1"))
				processData = true;
			else {
				processData = false;
				/*
				 * Only drain the IIO circular buffer if waveform
				 * streaming is not active (to avoid discarding
				 * waveform data that the host expects to read).
				 */
				if (!desc->waveform_streaming_active &&
				    pqlibExample.no_os_cb_desc) {
					int tmp_ret;
					uint8_t tmp_buff[ADI_PQLIB_WAVEFORM_BLOCK_SIZE
							 * ADI_PQLIB_TOTAL_WAVEFORM_CHANNELS
							 * sizeof(uint16_t)];
					do {
						tmp_ret = no_os_cb_read(
								  pqlibExample.no_os_cb_desc, tmp_buff,
								  ADI_PQLIB_WAVEFORM_BLOCK_SIZE
								  * ADI_PQLIB_TOTAL_WAVEFORM_CHANNELS
								  * sizeof(uint16_t));
					} while (!tmp_ret);
				}
			}
			break;
		case CAL_TYPE:
			/* Set calibration type without starting */
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_calibration_type_available); i++) {
				if (strcmp(buf, pqm_calibration_type_available[i]) == 0) {
					pqlibExample.exampleConfig.calibrationType = i;
					configChanged = false;
					return len;
				}
			}
			return -EINVAL;
		case CAL_START:
			/* Start calibration with current settings */
			if (value == 1) {
				configChanged = false;
				/* Update calibration input from config */
				calibrationCtx.input.nominal_current =
					pqlibExample.exampleConfig.calNominalCurrent;
				calibrationCtx.input.nominal_voltage =
					pqlibExample.exampleConfig.calNominalVoltage;
				calibrationCtx.input.offset_current =
					pqlibExample.exampleConfig.calOffsetCurrent;
				calibrationCtx.input.offset_voltage =
					pqlibExample.exampleConfig.calOffsetVoltage;
				calibrationCtx.input.current_pga_gain =
					pqlibExample.exampleConfig.currentPgaGain;
				calibrationCtx.input.voltage_pga_gain =
					pqlibExample.exampleConfig.voltagePgaGain;

				calibration_start(
					(CALIBRATION_TYPE)pqlibExample.exampleConfig.calibrationType,
					(CALIBRATION_PHASE)calibrationCtx.phase);
				pqlibExample.calibrationRequested = true;
				return len;
			}
			return -EINVAL;
		case CAL_PHASE:
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_calibration_phase_available); i++) {
				if (strcmp(buf, pqm_calibration_phase_available[i]) == 0) {
					calibrationCtx.phase = (CALIBRATION_PHASE)i;
					configChanged = false;
					return len;
				}
			}
			if (value >= 0 && value <= 2) {
				calibrationCtx.phase = (CALIBRATION_PHASE)(int)value;
				configChanged = false;
				return len;
			}
			return -EINVAL;
		case CAL_NOMINAL_CURRENT:
			pqlibExample.exampleConfig.calNominalCurrent = value;
			configChanged = false;
			break;
		case CAL_NOMINAL_VOLTAGE:
			pqlibExample.exampleConfig.calNominalVoltage = value;
			configChanged = false;
			break;
		case CAL_OFFSET_CURRENT:
			pqlibExample.exampleConfig.calOffsetCurrent = value;
			configChanged = false;
			break;
		case CAL_OFFSET_VOLTAGE:
			pqlibExample.exampleConfig.calOffsetVoltage = value;
			configChanged = false;
			break;
		case FLASH_CAL_SAVE:
			if (value == 1) {
				/* Initialize flash if not already done */
				if (!flash_storage_is_initialized()) {
					if (flash_storage_init() != FLASH_STATUS_OK) {
						return -EIO;
					}
				}
				/* Save calibration for current channel */
				if (flash_save_calibration_channel(calibrationCtx.phase) != FLASH_STATUS_OK) {
					return -EIO;
				}
				/* Clear done flag so flash auto-load can work again */
				calibration_clear_done();
			}
			break;
		case FLASH_CAL_LOAD:
			if (value == 1) {
				/* Initialize flash if not already done */
				if (!flash_storage_is_initialized()) {
					if (flash_storage_init() != FLASH_STATUS_OK) {
						return -EIO;
					}
				}
				/* Load and apply calibration from flash */
				if (flash_load_and_apply_calibration() != FLASH_STATUS_OK) {
					return -EIO;
				}
			}
			break;
		case FLASH_CAL_ERASE:
			if (value == 1) {
				/* Initialize flash if not already done */
				if (!flash_storage_is_initialized()) {
					if (flash_storage_init() != FLASH_STATUS_OK) {
						return -EIO;
					}
				}
				/* Erase calibration data */
				if (flash_erase_calibration() != FLASH_STATUS_OK) {
					return -EIO;
				}
			}
			break;
		case CLEAR_EVENTS:
			configChanged = false;
			if (value != 1)
				return -EINVAL;
			pq_events_clear();
			break;
		case ENERGY_RESET:
			configChanged = false;
			if (value != 1)
				return -EINVAL;
			afe_energy_reset();
			break;
		case SYSTEM_TIME:
			/* UTC ms does not fit a float: parse as an integer */
			configChanged = false;
			if (time_sync_set_host(strtoll(buf, NULL, 10)))
				return -EINVAL;
			return len;
		case WAVEFORM_CAPTURE_MODE_ATTR:
			configChanged = false;
			for (int i = 0; i < NO_OS_ARRAY_SIZE(pqm_waveform_capture_mode_available); i++) {
				if (strcmp(buf, pqm_waveform_capture_mode_available[i]) == 0) {
					/* Reject new oneshot request while one is running */
					if (i == WAVEFORM_CAPTURE_ONESHOT &&
					    desc->oneshot_running)
						return -EBUSY;
					if (i != WAVEFORM_CAPTURE_DISABLED &&
					    !desc->waveform_streaming_active &&
					    pqlibExample.no_os_cb_desc) {
						struct no_os_circular_buffer *cb =
							pqlibExample.no_os_cb_desc;

						/* New capture: drop stale data */
						cb->read.idx = 0;
						cb->read.spin_count = 0;
						cb->write.idx = 0;
						cb->write.spin_count = 0;
						desc->waveform_block_count = 0;
					}
					desc->waveform_capture_mode = i;
					if (i == WAVEFORM_CAPTURE_ONESHOT)
						desc->oneshot_blocks_remaining = DEFAULT_ONESHOT_BLOCKS;
					if (i == WAVEFORM_CAPTURE_DISABLED) {
						desc->waveform_streaming_active = false;
						desc->oneshot_running = false;
					} else {
						/* Update streaming state if channels are active */
						desc->waveform_streaming_active =
							(desc->active_ch != 0);
					}
					return len;
				}
			}
			return -EINVAL;
		case WAVEFORM_ONESHOT_BLOCKS:
			configChanged = false;
			if ((int)value > 0) {
				desc->oneshot_blocks_remaining = (uint32_t)value;
				return len;
			}
			return -EINVAL;
		default:
			desc->pqm_global_attr[attr_id] = value;
		}
		return len;
	} else {
		return -EINVAL;
	}
}

/**
 * @brief Read a channel attribute.
 *
 * @param device    - The iio device structure
 * @param buf       - Buffer to be filled with requested data
 * @param len 	    - Length of the received command buffer in bytes
 * @param channel   - Command channel info
 * @param attr_id   - attribute descriptor
 * @return          - The length of the buffer in case of success, negative
 * value otherwise
 */
/**
 * @brief Read the record attributes of the line interruption channel, in
 * the same format as the other event channels (latest event in slot 0).
 * @param buf     - output buffer
 * @param len     - buffer length
 * @param attr_id - attribute id
 * @return length written, or -EINVAL
 */
static int read_line_attr(char *buf, uint32_t len, intptr_t attr_id)
{
	static const char *const unused = " 0 0 0 0 0";
	float scale = pqlibExample.exampleConfig.voltageScale;
	ADI_AFE_RMS_TYPE lo, v;
	ADI_PQLIB_TIME start, end;
	uint32_t cycles;

	pq_events_latest(PQ_EV_LINE_INTRP, &start, &end, &cycles);

	switch (attr_id) {
	case CHAN_EVENT_START_TIME:
		return snprintf(buf, len, "%" PRId64 "%s", start, unused);
	case CHAN_EVENT_END_TIME:
		return snprintf(buf, len, "%" PRId64 "%s", end, unused);
	case CHAN_EVENT_DURATION_IN_CYCL:
		return snprintf(buf, len, "%" PRIu32 "%s", cycles, unused);
	case CHAN_EVENT_MIN_MAG:
		lo = pq_events_mag(PQ_EV_LINE_INTRP, 0, false);
		for (int p = 1; p < PQ_EV_NUM_PHASES; p++) {
			v = pq_events_mag(PQ_EV_LINE_INTRP, p, false);
			if (v < lo)
				lo = v;
		}
		return snprintf(buf, len, "%.5f%s", convert_rms_type(lo, scale),
				unused);
	default:
		return -EINVAL;
	}
}

/**
 * @brief Read the event attributes common to all event channels.
 * @param type    - event type (event channel number)
 * @param buf     - output buffer
 * @param len     - buffer length
 * @param attr_id - attribute id
 * @return length written, or -ENOENT if not a common event attribute
 */
static int read_overcurrent_attr(char *buf, uint32_t len, intptr_t attr_id)
{
	static const char *const unused = " 0 0 0 0 0";
	float scale = pqlibExample.exampleConfig.currentScale;
	ADI_AFE_RMS_TYPE hi = 0;
	ADI_PQLIB_TIME start, end;
	uint32_t cycles;

	pq_events_latest(PQ_EV_OVERCURRENT, &start, &end, &cycles);

	switch (attr_id) {
	case CHAN_EVENT_START_TIME:
		return snprintf(buf, len, "%" PRId64 "%s", start, unused);
	case CHAN_EVENT_END_TIME:
		return snprintf(buf, len, "%" PRId64 "%s", end, unused);
	case CHAN_EVENT_DURATION_IN_CYCL:
		return snprintf(buf, len, "%" PRIu32 "%s", cycles, unused);
	case CHAN_EVENT_MAX_MAG:
		for (int p = 0; p < PQ_EV_OC_PHASES; p++)
			if (pq_events_oc_mag(p) > hi)
				hi = pq_events_oc_mag(p);
		return snprintf(buf, len, "%.5f%s", convert_rms_type(hi, scale),
				unused);
	default:
		return -EINVAL;
	}
}

static int read_event_attr(int type, char *buf, uint32_t len,
			   intptr_t attr_id)
{
	float scale = pqlibExample.exampleConfig.voltageScale;
	float iscale = pqlibExample.exampleConfig.currentScale;
	uint8_t mask;
	int n = 0;

	switch (attr_id) {
	case CHAN_EVENT_COUNT:
		return snprintf(buf, len, "%" PRIu32, pq_events_take_new(type));
	case CHAN_EVENT_PENDING:
		return snprintf(buf, len, "%" PRIu32, pq_events_unacked(type));
	case CHAN_EVENT_TOTAL:
		return snprintf(buf, len, "%" PRIu32, pq_events_total(type));
	case CHAN_EVENT_ONSET_COUNT:
		return snprintf(buf, len, "%" PRIu32, pq_events_onsets(type));
	case CHAN_EVENT_ACTIVE:
		return snprintf(buf, len, "%d", pq_events_active(type) ? 1 : 0);
	case CHAN_EVENT_ONSET:
		return snprintf(buf, len, "%" PRId64, pq_events_onset(type));
	case CHAN_EVENT_TRIG:
	case CHAN_EVENT_AFFECTED:
		mask = attr_id == CHAN_EVENT_TRIG ? pq_events_trigger(type) :
		       pq_events_affected(type);
		return phase_list(buf, len, mask, pq_type_phases(type), " ");
	case CHAN_EVENT_MIN_PH:
	case CHAN_EVENT_MAX_PH:
		if (type == PQ_EV_OVERCURRENT) {
			/* largest current per phase A B C N; no minimum */
			if (attr_id == CHAN_EVENT_MIN_PH)
				return snprintf(buf, len, "-");
			for (int p = 0; p < PQ_EV_OC_PHASES; p++)
				n += snprintf(buf + n, len - n, "%s%.3f",
					      p ? " " : "",
					      convert_rms_type(
						      pq_events_oc_mag(p),
						      iscale));
			return n;
		}
		for (int p = 0; p < PQ_EV_NUM_PHASES; p++)
			n += snprintf(buf + n, len - n, "%s%.2f", p ? " " : "",
				      convert_rms_type(pq_events_mag(type, p,
						       attr_id ==
						       CHAN_EVENT_MAX_PH),
						       scale));
		return n;
	case CHAN_EVENT_ACK:
		return snprintf(buf, len, "0");
	default:
		break;
	}

	if (type == PQ_EV_LINE_INTRP)
		return read_line_attr(buf, len, attr_id);
	if (type == PQ_EV_OVERCURRENT)
		return read_overcurrent_attr(buf, len, attr_id);

	return -ENOENT;
}

/**
 * @brief Write a channel attribute. Only event_ack is writable.
 * @param device  - device descriptor
 * @param buf     - value written by the host
 * @param len     - value length
 * @param channel - channel info
 * @param attr_id - attribute id
 * @return len on success, negative errno otherwise
 */
int write_ch_attr(void *device, char *buf, uint32_t len,
		  const struct iio_ch_info *channel, intptr_t attr_id)
{
	if (!device || !channel)
		return -ENODEV;

	if (channel->type == IIO_COUNT && attr_id == CHAN_EVENT_ACK &&
	    atoi(buf) == 1) {
		pq_events_ack(channel->ch_num);
		return len;
	}

	return -EINVAL;
}

/* AFE power register to W / VA / VAR, energy window to Wh / VAh / VARh */
static float pe_power(int32_t raw)
{
	return convert_power_type(raw,
				  pqlibExample.exampleConfig.voltageScale *
				  pqlibExample.exampleConfig.currentScale);
}

static float pe_energy(int32_t raw)
{
	return convert_energy_type(raw,
				   pqlibExample.exampleConfig.voltageScale *
				   pqlibExample.exampleConfig.currentScale);
}

/*
 * Fundamental (0% / 100%) followed by count percentages, each value followed
 * by a space. Bounded by len.
 * @return length written, -ENOBUFS if it does not fit
 */
static int format_pct_list(char *buf, uint32_t len,
			   const ADI_PQLIB_PCT_TYPE *vals, int count)
{
	uint32_t n = 0;
	int ret;

	ret = snprintf(buf, len, "%f %f ", 0.0f, 100.0f);
	if (ret < 0 || (uint32_t)ret >= len)
		return -ENOBUFS;
	n = ret;

	for (int i = 0; i < count; i++) {
		ret = snprintf(buf + n, len - n, "%f ",
			       convert_pct_type(vals[i]));
		if (ret < 0 || (uint32_t)ret >= len - n)
			return -ENOBUFS;
		n += ret;
	}

	return n;
}

int read_ch_attr(void *device, char *buf, uint32_t len,
		 const struct iio_ch_info *channel, intptr_t attr_id)
{
	const POWER_ENERGY_DATA *pe = &pqlibExample.powerEnergy;
	int ch = channel->ch_num;
	struct pqm_desc *desc;
	int ret;

	if (!device)
		return -ENODEV;
	desc = device;
	if (attr_id >= MAX_CH_ATTRS) {
		return -EINVAL;
	}

	switch (channel->type) {
	case IIO_VOLTAGE:
		switch (attr_id) {
		case CHAN_RMS:
			return snprintf(
				       buf, len, "%.2f",
				       convert_rms_type(pqlibExample.output->params1012Cycles
							.voltageParams[channel->ch_num]
							.mag,
							pqlibExample.exampleConfig.voltageScale));
		case CHAN_ANGLE:
			switch (channel->ch_num) {
			case 0: // VA -> always 0
				return snprintf(buf, len, "%" PRIu16 "", 0);
			case 1: // VB -> ANGL_VA_VB
				return snprintf(buf, len, "%" PRIu16 "",
						convert_angle_type(pqlibExample.inputCycle.ANGL_VA_VB));
			case 2: // VC -> ANGL_VA_VC
				return snprintf(buf, len, "%" PRIu16 "",
						convert_angle_type(pqlibExample.inputCycle.ANGL_VA_VC));
			}

		case CHAN_HARMONICS:
			return format_pct_list(buf, len,
				pqlibExample.output->params1012Cycles
				.voltageParams[channel->ch_num].harmonics,
					       PQLIB_MAX_HARMONICS - 1);

		case CHAN_INTER_HARMONICS:
			return format_pct_list(buf, len,
				pqlibExample.output->params1012Cycles
				.voltageParams[channel->ch_num].interHarmonics,
					       PQLIB_MAX_INTER_HARMONICS - 1);

		case CHAN_SCALE:
			return snprintf(buf, len, "%.5f",
					(pqlibExample.exampleConfig.voltageScale /
					 ((float)(RESAMPLED_WAVEFORM_FULL_SCALE))));

		case CHAN_OFFSET:
			return snprintf(buf, len, "%" PRIu32 "", 0);
		case CHAN_THD:
			return snprintf(
				       buf, len, "%f",
				       ((float)(pqlibExample.output->params1012Cycles
						.voltageParams[channel->ch_num]
						.thd)
					/ 100.0f));

		case CHAN_VOLTAGE_UNDER_DEV:
			return snprintf(
				       buf, len, "%.2f",
				       convert_rms_type(pqlibExample.output->params1012Cycles
							.voltageParams[channel->ch_num]
							.udod.uRmsUnder,
							pqlibExample.exampleConfig.voltageScale));

		case CHAN_VOLTAGE_OVER_DEV:
			return snprintf(
				       buf, len, "%.2f",
				       convert_rms_type(pqlibExample.output->params1012Cycles
							.voltageParams[channel->ch_num]
							.udod.uRmsOver,
							pqlibExample.exampleConfig.voltageScale));
		case CHAN_VOLTAGE_MAGNITUDE1012:
			return snprintf(buf, len, "%" PRIu16 "",
					pqlibExample.output->msvMagnitude[channel->ch_num].magnitude1012);

		case CHAN_VOLTAGE_MAX_MAGNITUDE:
			return snprintf(buf, len, "%" PRIu16 "",
					pqlibExample.output->msvMagnitude[channel->ch_num].maxMagnitude);

		case CHAN_ACTIVE_POWER:
			return snprintf(buf, len, "%.4f",
					convert_power_type(
						pqlibExample.powerEnergy.activePower[channel->ch_num],
						pqlibExample.exampleConfig.voltageScale *
						pqlibExample.exampleConfig.currentScale));
		case CHAN_ACTIVE_ENERGY:
			return snprintf(buf, len, "%.6f",
					convert_energy_type(
						pqlibExample.powerEnergy.activeEnergyHi[channel->ch_num],
						pqlibExample.exampleConfig.voltageScale *
						pqlibExample.exampleConfig.currentScale));
		case CHAN_REACTIVE_ENERGY:
			return snprintf(buf, len, "%.6f",
					convert_energy_type(
						pqlibExample.powerEnergy.reactiveEnergyHi[channel->ch_num],
						pqlibExample.exampleConfig.voltageScale *
						pqlibExample.exampleConfig.currentScale));
		case CHAN_POWER_FACTOR:
			return snprintf(buf, len, "%.4f",
					compute_power_factor(
						pqlibExample.powerEnergy.activeEnergyHi[channel->ch_num],
						pqlibExample.powerEnergy.reactiveEnergyHi[channel->ch_num]));
		case CHAN_FUND_ACTIVE_POWER:
			return snprintf(buf, len, "%.4f",
					convert_power_type(
						pqlibExample.powerEnergy.fundActivePower[channel->ch_num],
						pqlibExample.exampleConfig.voltageScale *
						pqlibExample.exampleConfig.currentScale));
		case CHAN_FUND_ACTIVE_ENERGY:
			return snprintf(buf, len, "%.6f",
					convert_energy_type(
						pqlibExample.powerEnergy.fundActiveEnergyHi[channel->ch_num],
						pqlibExample.exampleConfig.voltageScale *
						pqlibExample.exampleConfig.currentScale));
		case CHAN_FUND_REACTIVE_ENERGY:
			return snprintf(buf, len, "%.6f",
					convert_energy_type(
						pqlibExample.powerEnergy.fundReactiveEnergyHi[channel->ch_num],
						pqlibExample.exampleConfig.voltageScale *
						pqlibExample.exampleConfig.currentScale));
		case CHAN_DISPLACEMENT_PF:
			return snprintf(buf, len, "%.4f",
					compute_power_factor(
						pqlibExample.powerEnergy.fundActiveEnergyHi[channel->ch_num],
						pqlibExample.powerEnergy.fundReactiveEnergyHi[channel->ch_num]));
		case CHAN_REACTIVE_POWER:
			return snprintf(buf, len, "%.4f", pe_power(
						pe->reactivePower[ch]));
		case CHAN_APPARENT_POWER:
			return snprintf(buf, len, "%.4f", pe_power(
						pe->apparentPower[ch]));
		case CHAN_APPARENT_ENERGY:
			return snprintf(buf, len, "%.6f", pe_energy(
						pe->apparentEnergyHi[ch]));
		case CHAN_ACTIVE_ENERGY_IMPORT:
		case CHAN_ACTIVE_ENERGY_EXPORT:
		case CHAN_REACTIVE_ENERGY_IMPORT:
		case CHAN_REACTIVE_ENERGY_EXPORT:
			/* the totals are in the same order as the IDs */
			ret = attr_id - CHAN_ACTIVE_ENERGY_IMPORT;
			return snprintf(buf, len, "%.6f",
					afe_energy_total(ret, ch));

		default:
			return snprintf(buf, len, "%" PRIu32 "",
					desc->pqm_ch_attr[channel->ch_num][attr_id]);
		}

	case IIO_CURRENT:
		switch (attr_id) {
		case CHAN_RMS:
			return snprintf(
				       buf, len, "%.2f",
				       convert_rms_type(pqlibExample.output->params1012Cycles
							.currentParams[channel->ch_num]
							.mag,
							pqlibExample.exampleConfig.currentScale));

		case CHAN_ANGLE:
			switch (channel->ch_num) {
			case 0: // IA -> always 0
				return snprintf(buf, len, "%" PRIu16 "", 0);
			case 1: // IB -> ANGL_IA_IB
				return snprintf(buf, len, "%" PRIu16 "",
						convert_angle_type(pqlibExample.inputCycle.ANGL_IA_IB));
			case 2: // IC -> ANGLE_IA_IC
				return snprintf(buf, len, "%" PRIu16 "",
						convert_angle_type(pqlibExample.inputCycle.ANGL_IA_IC));
			default:
				return -EINVAL;
			}

		case CHAN_HARMONICS:
			return format_pct_list(buf, len,
				pqlibExample.output->params1012Cycles
				.currentParams[channel->ch_num].harmonics,
					       PQLIB_MAX_HARMONICS - 1);

		case CHAN_INTER_HARMONICS:
			return format_pct_list(buf, len,
				pqlibExample.output->params1012Cycles
				.currentParams[channel->ch_num].interHarmonics,
					       PQLIB_MAX_INTER_HARMONICS - 1);
		case CHAN_SCALE:
			return snprintf(buf, len, "%.5f",
					(pqlibExample.exampleConfig.currentScale /
					 (float)(RESAMPLED_WAVEFORM_FULL_SCALE)));

		case CHAN_OFFSET:
			return snprintf(buf, len, "%" PRIu32 "", 0);

		case CHAN_THD:
			return snprintf(
				       buf, len, "%f",
				       (float)(pqlibExample.output->params1012Cycles
					       .currentParams[channel->ch_num]
					       .thd)
				       / 100.0f);

		default:
			return snprintf(
				       buf, len, "%" PRIu32 "",
				       desc->pqm_ch_attr[channel->ch_num + VOLTAGE_CH_NUMBER][attr_id]);
		}
	case IIO_COUNT:
		ret = read_event_attr(channel->ch_num, buf, len, attr_id);
		if (ret != -ENOENT)
			return ret;
		switch (channel->ch_num) {
		case 0: // Dips
			switch (attr_id) {
			case CHAN_EVENT_START_TIME:
				return (prepara_string(EVENT_DIPS, CHAN_EVENT_START_TIME, buf));
			case CHAN_EVENT_END_TIME:
				return (prepara_string(EVENT_DIPS, CHAN_EVENT_END_TIME, buf));
			case CHAN_EVENT_DURATION_IN_CYCL:
				return (prepara_string(EVENT_DIPS, CHAN_EVENT_DURATION_IN_CYCL, buf));
			case CHAN_EVENT_MIN_MAG:
				return (prepara_string(EVENT_DIPS, CHAN_EVENT_MIN_MAG, buf));
			default:
				return -EINVAL;
			}
		case 1: // Swells
			switch (attr_id) {
			case CHAN_EVENT_START_TIME:
				return (prepara_string(EVENT_SWELL, CHAN_EVENT_START_TIME, buf));
			case CHAN_EVENT_END_TIME:
				return (prepara_string(EVENT_SWELL, CHAN_EVENT_END_TIME, buf));
			case CHAN_EVENT_DURATION_IN_CYCL:
				return (prepara_string(EVENT_SWELL, CHAN_EVENT_DURATION_IN_CYCL, buf));
			case CHAN_EVENT_MAX_MAG:
				return (prepara_string(EVENT_SWELL, CHAN_EVENT_MAX_MAG, buf));
			default:
				return -EINVAL;
			}
		case 2: // RVC
			switch (attr_id) {
			case CHAN_EVENT_START_TIME:
				return (prepara_string(EVENT_RVC, CHAN_EVENT_START_TIME, buf));
			case CHAN_EVENT_END_TIME:
				return (prepara_string(EVENT_RVC, CHAN_EVENT_END_TIME, buf));
			case CHAN_EVENT_DURATION_IN_CYCL:
				return (prepara_string(EVENT_RVC, CHAN_EVENT_DURATION_IN_CYCL, buf));
			case CHAN_EVENT_DELTA_U_MAX:
				return (prepara_string(EVENT_RVC, CHAN_EVENT_DELTA_U_MAX, buf));
			case CHAN_EVENT_DELTA_U_SS:
				return (prepara_string(EVENT_RVC, CHAN_EVENT_DELTA_U_SS, buf));
			default:
				return -EINVAL;
			}
		case 3: // Intrpt
			switch (attr_id) {
			case CHAN_EVENT_START_TIME:
				return (prepara_string(EVENT_INTRPS, CHAN_EVENT_START_TIME, buf));
			case CHAN_EVENT_END_TIME:
				return (prepara_string(EVENT_INTRPS, CHAN_EVENT_END_TIME, buf));
			case CHAN_EVENT_DURATION_IN_CYCL:
				return (prepara_string(EVENT_INTRPS, CHAN_EVENT_DURATION_IN_CYCL, buf));
			default:
				return -EINVAL;
			}
		default:
			return -EINVAL;
		}
	default:
		return -EINVAL;
	}
}

/* Device of the last READBUF; NULL when the buffer is closed */
static struct iio_device_data *pad_dev;
/* A refill was issued and may still be waiting for data */
static bool pad_pending;

void pqm_pad_cancel(void)
{
	pad_dev = NULL;
	pad_pending = false;
}

/*
 * Capture ended (no streaming, no oneshot): no more waveform data will
 * arrive, and iiod would wait forever for the READBUF bytes (it never reads
 * the port while waiting, and any error from read_samples still leaves it
 * waiting). Complete the refill with zero samples instead, once per refill
 * and only up to one refill size, appended after any real data so that is
 * delivered first. The waveform stream carries no header or marker in this
 * build; the host tells padding from data by waveform_block_count not
 * advancing. Called from read_samples and from the main loop, never from an
 * ISR; the cb writers (process_one_input) also run in the main loop.
 */
void pqm_pad_if_stopped(void)
{
	struct pqm_desc *desc;
	struct no_os_circular_buffer *cb = pqlibExample.no_os_cb_desc;
	uint32_t avail = 0;

	if (!pad_pending || !pad_dev || !cb)
		return;
	desc = pad_dev->dev;
	if (!desc || !desc->active_ch || desc->waveform_streaming_active ||
	    desc->oneshot_running)
		return;

	pad_pending = false;
	if (!no_os_cb_size(cb, &avail) && avail < pad_dev->buffer->size) {
		uint8_t zeros[64] = {0};
		uint32_t pad = pad_dev->buffer->size - avail;
		uint32_t n;

		while (pad) {
			n = no_os_min(pad, sizeof(zeros));
			if (no_os_cb_write(cb, zeros, n))
				break;
			pad -= n;
		}
	}
}

/**
 * @brief function for reading samples from the device.
 * @param dev_data  - The iio device data structure.
 * @return the number of read samples.
 */
int32_t read_samples(struct iio_device_data *dev_data)
{
	if (!dev_data)
		return -ENODEV;
	if (pqlibExample.no_os_cb_desc == NULL) {
		pqlibExample.no_os_cb_desc = dev_data->buffer->buf;
	}

	pad_dev = dev_data;
	pad_pending = true;
	pqm_pad_if_stopped();

	return dev_data->buffer->size / dev_data->buffer->bytes_per_scan;
}

/**
 * @brief Handles trigger: reads one data-set and writes it to the buffer.
 *
 * @param dev_data  - The iio device data structure.
 *
 * @return ret - Result of the handling procedure. In case of success, the size
 * 				 of the written data is returned.
 */
int32_t pqm_trigger_handler(struct iio_device_data *dev_data)
{
	struct pqm_desc *desc;
	uint32_t k = 0;
	uint32_t ch = -1;
	uint32_t buff[TOTAL_PQM_CHANNELS];
	static uint32_t i = 0;
	uint32_t *ch_buf_ptr;

	if (!dev_data)
		return -EINVAL;

	desc = (struct pqm_desc *)dev_data->dev;

	if (desc->ext_buff == NULL) {
		return iio_buffer_push_scan(dev_data->buffer, buff);
	}

	while (get_next_ch_idx(desc->active_ch, ch, &ch)) {
		ch_buf_ptr = (uint32_t *)desc->ext_buff + (ch * desc->ext_buff_len);
		buff[k++] = ch_buf_ptr[i];
	}
	if (i == (desc->ext_buff_len - 1))
		i = 0;
	else
		i++;

	return iio_buffer_push_scan(dev_data->buffer, buff);
}

struct iio_attribute voltage_pqm_attributes[] = {
	{
		.name = "rms",
		.show = read_ch_attr,
		.priv = CHAN_RMS,
	},
	{
		.name = "angle",
		.show = read_ch_attr,
		.priv = CHAN_ANGLE,
	},
	{
		.name = "harmonics",
		.show = read_ch_attr,
		.priv = CHAN_HARMONICS,
	},
	{
		.name = "inter_harmonics",
		.show = read_ch_attr,
		.priv = CHAN_INTER_HARMONICS,
	},
	{
		.name = "scale",
		.show = read_ch_attr,
		.priv = CHAN_SCALE,
	},
	{
		.name = "offset",
		.show = read_ch_attr,
		.priv = CHAN_OFFSET,
	},
	{
		.name = "thd",
		.show = read_ch_attr,
		.priv = CHAN_THD,
	},
	{
		.name = "raw",
		.show = read_ch_attr,
		.priv = CHAN_RAW,
	},
	{
		.name = "deviation_under",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_UNDER_DEV,
	},
	{
		.name = "deviation_over",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_OVER_DEV,
	},
	{
		.name = "pinst",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_PINST,
	},
	{
		.name = "pst",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_PST,
	},
	{
		.name = "plt",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_PLT,
	},
	{
		.name = "magnitude1012",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_MAGNITUDE1012,
	},
	{
		.name = "maxMagnitude",
		.show = read_ch_attr,
		.priv = CHAN_VOLTAGE_MAX_MAGNITUDE,
	},
	{
		.name = "active_power",
		.show = read_ch_attr,
		.priv = CHAN_ACTIVE_POWER,
	},
	{
		.name = "active_energy",
		.show = read_ch_attr,
		.priv = CHAN_ACTIVE_ENERGY,
	},
	{
		.name = "reactive_energy",
		.show = read_ch_attr,
		.priv = CHAN_REACTIVE_ENERGY,
	},
	{
		.name = "power_factor",
		.show = read_ch_attr,
		.priv = CHAN_POWER_FACTOR,
	},
	{
		.name = "fund_active_power",
		.show = read_ch_attr,
		.priv = CHAN_FUND_ACTIVE_POWER,
	},
	{
		.name = "fund_active_energy",
		.show = read_ch_attr,
		.priv = CHAN_FUND_ACTIVE_ENERGY,
	},
	{
		.name = "fund_reactive_energy",
		.show = read_ch_attr,
		.priv = CHAN_FUND_REACTIVE_ENERGY,
	},
	{
		.name = "displacement_pf",
		.show = read_ch_attr,
		.priv = CHAN_DISPLACEMENT_PF,
	},
	{
		.name = "reactive_power",
		.show = read_ch_attr,
		.priv = CHAN_REACTIVE_POWER,
	},
	{
		.name = "apparent_power",
		.show = read_ch_attr,
		.priv = CHAN_APPARENT_POWER,
	},
	{
		.name = "apparent_energy",
		.show = read_ch_attr,
		.priv = CHAN_APPARENT_ENERGY,
	},
	{
		.name = "active_energy_import",
		.show = read_ch_attr,
		.priv = CHAN_ACTIVE_ENERGY_IMPORT,
	},
	{
		.name = "active_energy_export",
		.show = read_ch_attr,
		.priv = CHAN_ACTIVE_ENERGY_EXPORT,
	},
	{
		.name = "reactive_energy_import",
		.show = read_ch_attr,
		.priv = CHAN_REACTIVE_ENERGY_IMPORT,
	},
	{
		.name = "reactive_energy_export",
		.show = read_ch_attr,
		.priv = CHAN_REACTIVE_ENERGY_EXPORT,
	},

	END_ATTRIBUTES_ARRAY,
}; // voltage channel attributes

struct iio_attribute current_pqm_attributes[] = {

	{
		.name = "rms",
		.show = read_ch_attr,
		.priv = CHAN_RMS,
	},
	{
		.name = "angle",
		.show = read_ch_attr,
		.priv = CHAN_ANGLE,
	},
	{
		.name = "harmonics",
		.show = read_ch_attr,
		.priv = CHAN_HARMONICS,
	},
	{
		.name = "inter_harmonics",
		.show = read_ch_attr,
		.priv = CHAN_INTER_HARMONICS,
	},
	{
		.name = "scale",
		.show = read_ch_attr,
		.priv = CHAN_SCALE,
	},
	{
		.name = "offset",
		.show = read_ch_attr,
		.priv = CHAN_OFFSET,
	},
	{
		.name = "thd",
		.show = read_ch_attr,
		.priv = CHAN_THD,
	},
	{
		.name = "raw",
		.show = read_ch_attr,
		.priv = CHAN_RAW,
	},

	END_ATTRIBUTES_ARRAY,
}; // current channel attributes

struct iio_attribute global_pqm_attributes[] = {
#if ADI_PQLIB_CFG_DISABLE_SYMM_COMP == 0
	{
		.name = "u2",
		.show = read_pqm_attr,
		.priv = NEG_UNB_VOLTAGE_RATIO,
	},
	{
		.name = "u0",
		.show = read_pqm_attr,
		.priv = ZERO_UNB_VOLTAGE_RATIO,
	},
	{
		.name = "sneg_voltage",
		.show = read_pqm_attr,
		.priv = SNEG_VOLTAGE,
	},
	{
		.name = "spos_voltage",
		.show = read_pqm_attr,
		.priv = SPOS_VOLTAGE,
	},
	{
		.name = "szro_voltage",
		.show = read_pqm_attr,
		.priv = SZRO_VOLTAGE,
	},
	{
		.name = "sneg_current",
		.show = read_pqm_attr,
		.priv = SNEG_CURRENT,
	},
	{
		.name = "spos_current",
		.show = read_pqm_attr,
		.priv = SPOS_CURRENT,
	},
	{
		.name = "szro_current",
		.show = read_pqm_attr,
		.priv = SZRO_CURRENT,
	},
	{
		.name = "i2",
		.show = read_pqm_attr,
		.priv = NEG_UNB_CURRENT_RATIO,
	},
	{
		.name = "i0",
		.show = read_pqm_attr,
		.priv = ZERO_UNB_CURRENT_RATIO,
	},
	{
		.name = "sneg_voltage_angle",
		.show = read_pqm_attr,
		.priv = SNEG_VOLTAGE_ANGLE,
	},
	{
		.name = "spos_voltage_angle",
		.show = read_pqm_attr,
		.priv = SPOS_VOLTAGE_ANGLE,
	},
	{
		.name = "szro_voltage_angle",
		.show = read_pqm_attr,
		.priv = SZRO_VOLTAGE_ANGLE,
	},
	{
		.name = "sneg_current_angle",
		.show = read_pqm_attr,
		.priv = SNEG_CURRENT_ANGLE,
	},
	{
		.name = "spos_current_angle",
		.show = read_pqm_attr,
		.priv = SPOS_CURRENT_ANGLE,
	},
	{
		.name = "szro_current_angle",
		.show = read_pqm_attr,
		.priv = SZRO_CURRENT_ANGLE,
	},
#endif
	{
		.name = "nominal_voltage",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = NOMINAL_VOLTAGE,
	},
	{
		.name = "voltage_scale",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = VOLTAGE_SCALE,
	},
	{
		.name = "current_scale",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CURRENT_SCALE,
	},
	{
		.name = "i_consel_en",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = I_CONSEL_ENABLE,
	},
	{
		.name = "dip_threshold",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = DIP_THRESHOLD,
	},
	{
		.name = "dip_hysteresis",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = DIP_HYSTERESIS,
	},
	{
		.name = "swell_threshold",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = SWELL_THRESHOLD,
	},
	{
		.name = "swell_hysteresis",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = SWELL_HYSTERESIS,
	},
	{
		.name = "intrp_threshold",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = INTERP_THRESHOLD,
	},
	{
		.name = "intrp_hysteresis",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = INTERP_HYSTERESIS,
	},
	{
		.name = "rvc_threshold",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = RVC_THRESHOLD,
	},
	{
		.name = "rvc_hysteresis",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = RVC_HYSTERESIS,
	},
	{
		.name = "msv_carrier_frequency",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = MSV_CARRIER_FREQUENCY,
	},
	{
		.name = "msv_record_length",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = MSV_RECORDING_LENGTH,
	},
	{
		.name = "msv_threshold",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = MSV_THRESHOLD,
	},
	{
		.name = "sampling_frequency",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = SAMPLING_FREQUENCY,
	},
	{
		.name = "v_consel",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = V_CONSEL,
	},
	{
		.name = "v_consel_available",
		.show = read_pqm_attr,
		.priv = V_CONSEL_AVAILABLE,
	},
	{
		.name = "flicker_model",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = FLICKER_MODEL,
	},
	{
		.name = "flicker_model_available",
		.show = read_pqm_attr,
		.priv = FLICKER_MODEL_AVAILABLE,
	},
	{
		.name = "nominal_frequency",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = NOMINAL_FREQUENCY,
	},
	{
		.name = "nominal_frequency_available",
		.show = read_pqm_attr,
		.priv = NOMINAL_FREQUENCY_AVAILABLE,
	},
	{
		.name = "process_data",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = PROCESS_DATA,
	},
	{
		.name = "fw_version",
		.show = read_pqm_attr,
		.priv = FW_VERSION_NR,
	},
	{
		.name = "cal_type",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_TYPE,
	},
	{
		.name = "cal_type_available",
		.show = read_pqm_attr,
		.priv = CAL_TYPE_AVAILABLE,
	},
	{
		.name = "cal_start",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_START,
	},
	{
		.name = "cal_status",
		.show = read_pqm_attr,
		.priv = CAL_STATUS,
	},
	{
		.name = "cal_phase",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_PHASE,
	},
	{
		.name = "cal_phase_available",
		.show = read_pqm_attr,
		.priv = CAL_PHASE_AVAILABLE,
	},
	{
		.name = "cal_nominal_current",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_NOMINAL_CURRENT,
	},
	{
		.name = "cal_nominal_voltage",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_NOMINAL_VOLTAGE,
	},
	{
		.name = "cal_offset_current",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_OFFSET_CURRENT,
	},
	{
		.name = "cal_offset_voltage",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CAL_OFFSET_VOLTAGE,
	},
	{
		.name = "cal_gain_i_error_before",
		.show = read_pqm_attr,
		.priv = CAL_GAIN_I_ERROR_BEFORE,
	},
	{
		.name = "cal_gain_v_error_before",
		.show = read_pqm_attr,
		.priv = CAL_GAIN_V_ERROR_BEFORE,
	},
	{
		.name = "cal_gain_i_error_after",
		.show = read_pqm_attr,
		.priv = CAL_GAIN_I_ERROR_AFTER,
	},
	{
		.name = "cal_gain_v_error_after",
		.show = read_pqm_attr,
		.priv = CAL_GAIN_V_ERROR_AFTER,
	},
	{
		.name = "cal_offset_i_error_before",
		.show = read_pqm_attr,
		.priv = CAL_OFFSET_I_ERROR_BEFORE,
	},
	{
		.name = "cal_offset_v_error_before",
		.show = read_pqm_attr,
		.priv = CAL_OFFSET_V_ERROR_BEFORE,
	},
	{
		.name = "cal_offset_i_error_after",
		.show = read_pqm_attr,
		.priv = CAL_OFFSET_I_ERROR_AFTER,
	},
	{
		.name = "cal_offset_v_error_after",
		.show = read_pqm_attr,
		.priv = CAL_OFFSET_V_ERROR_AFTER,
	},
	{
		.name = "flash_cal_save",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = FLASH_CAL_SAVE,
	},
	{
		.name = "flash_cal_load",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = FLASH_CAL_LOAD,
	},
	{
		.name = "flash_cal_erase",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = FLASH_CAL_ERASE,
	},
	{
		.name = "flash_status",
		.show = read_pqm_attr,
		.priv = FLASH_STAT,
	},
	{
		.name = "flash_cal_data",
		.show = read_pqm_attr,
		.priv = FLASH_CAL_DATA,
	},
	{
		.name = "waveform_capture_mode",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = WAVEFORM_CAPTURE_MODE_ATTR,
	},
	{
		.name = "waveform_capture_mode_available",
		.show = read_pqm_attr,
		.priv = WAVEFORM_CAPTURE_MODE_AVAILABLE,
	},
	{
		.name = "waveform_seq_id",
		.show = read_pqm_attr,
		.priv = WAVEFORM_SEQ_ID,
	},
	{
		.name = "waveform_oneshot_blocks",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = WAVEFORM_ONESHOT_BLOCKS,
	},
	{
		.name = "waveform_block_count",
		.show = read_pqm_attr,
		.priv = WAVEFORM_BLOCK_COUNT,
	},
	{
		.name = "clear_events",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = CLEAR_EVENTS,
	},
	{
		.name = "bogus_event_count",
		.show = read_pqm_attr,
		.priv = BOGUS_EVENT_COUNT,
	},
	{
		.name = "last_onset",
		.show = read_pqm_attr,
		.priv = LAST_ONSET,
	},
	{
		.name = "event_counts",
		.show = read_pqm_attr,
		.priv = EVENT_COUNTS,
	},
	{
		.name = "system_time",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = SYSTEM_TIME,
	},
	{
		.name = "time_source",
		.show = read_pqm_attr,
		.priv = TIME_SOURCE,
	},
	{
		.name = "time_correction_ms",
		.show = read_pqm_attr,
		.priv = TIME_CORRECTION,
	},
	{
		.name = "rtc_status",
		.show = read_pqm_attr,
		.priv = RTC_STATUS,
	},
	{
		.name = "waveform_time_anchor",
		.show = read_pqm_attr,
		.priv = WAVEFORM_TIME_ANCHOR,
	},
	{
		.name = "frequency",
		.show = read_pqm_attr,
		.priv = LINE_FREQUENCY,
	},
	{
		.name = "frequency_cycle",
		.show = read_pqm_attr,
		.priv = LINE_FREQUENCY_CYCLE,
	},
	{
		.name = "energy_reset",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = ENERGY_RESET,
	},
	{
		.name = "energy_time",
		.show = read_pqm_attr,
		.priv = ENERGY_TIME,
	},
	{
		.name = "overcurrent_threshold",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = OVERCURRENT_THRESHOLD,
	},
	{
		.name = "overcurrent_phases",
		.show = read_pqm_attr,
		.store = write_pqm_attr,
		.priv = OVERCURRENT_PHASES,
	},
	END_ATTRIBUTES_ARRAY,
}; // global attributes for device

struct iio_attribute event_pqm_dips_attribute[] = {
	EVENT_COMMON_ATTR,
	{
		.name = "minMag",
		.show = read_ch_attr,
		.priv = CHAN_EVENT_MIN_MAG,
	},
	END_ATTRIBUTES_ARRAY,
}; // event channel attribute for dips events

struct iio_attribute event_pqm_swell_attribute[] = {
	EVENT_COMMON_ATTR,
	{
		.name = "maxMag",
		.show = read_ch_attr,
		.priv = CHAN_EVENT_MAX_MAG,
	},
	END_ATTRIBUTES_ARRAY,
}; // event channel attribute for swell events

struct iio_attribute event_pqm_rvc_attribute[] = {
	EVENT_COMMON_ATTR,
	{
		.name = "deltaUmax",
		.show = read_ch_attr,
		.priv = CHAN_EVENT_DELTA_U_MAX,
	},
	{
		.name = "deltaUss",
		.show = read_ch_attr,
		.priv = CHAN_EVENT_DELTA_U_SS,
	},
	END_ATTRIBUTES_ARRAY,
}; // event channel attribute for rvc events

struct iio_attribute event_pqm_intrpr_attribute[] = {
	EVENT_COMMON_ATTR,
	END_ATTRIBUTES_ARRAY,
}; // event channel attribute

struct iio_attribute event_pqm_line_attribute[] = {
	EVENT_COMMON_ATTR,
	{
		.name = "minMag",
		.show = read_ch_attr,
		.priv = CHAN_EVENT_MIN_MAG,
	},
	END_ATTRIBUTES_ARRAY,
}; // event channel attribute for line interruptions

struct iio_attribute event_pqm_overcurrent_attribute[] = {
	EVENT_COMMON_ATTR,
	{
		.name = "maxMag",
		.show = read_ch_attr,
		.priv = CHAN_EVENT_MAX_MAG,
	},
	END_ATTRIBUTES_ARRAY,
}; // event channel attribute for overcurrent

struct scan_type pqm_scan_type = {.sign = 's',
	.realbits = 16,
	.storagebits = 16,
	.shift = 0,
	.is_big_endian =
		false
}; // generic waveform channel definition

static struct iio_channel iio_pqm_channels[] = {
	PQM_CURRENT_CHANNEL(0, 1, "ia"),
	PQM_VOLTAGE_CHANNEL(0, 2, "ua"),
	PQM_CURRENT_CHANNEL(1, 3, "ib"),
	PQM_VOLTAGE_CHANNEL(1, 4, "ub"),
	PQM_CURRENT_CHANNEL(2, 5, "ic"),
	PQM_VOLTAGE_CHANNEL(2, 6, "uc"),
	PQM_CURRENT_CHANNEL(3, 7, "in"),
	PQM_EVENT_CHANNEL(0, 8, "dips", event_pqm_dips_attribute),
	PQM_EVENT_CHANNEL(1, 9, "swells", event_pqm_swell_attribute),
	PQM_EVENT_CHANNEL(2, 10, "rvc", event_pqm_rvc_attribute),
	PQM_EVENT_CHANNEL(3, 11, "intrpt", event_pqm_intrpr_attribute),
	PQM_EVENT_CHANNEL(4, 12, "intrpt_line", event_pqm_line_attribute),
	PQM_EVENT_CHANNEL(5, 13, "overcurrent",
			  event_pqm_overcurrent_attribute),
}; // channel definitions for device

struct iio_device pqm_iio_descriptor = {
	.num_ch = TOTAL_PQM_CHANNELS,
	.channels = iio_pqm_channels,
	.attributes = global_pqm_attributes,
	.debug_attributes = NULL,
	.buffer_attributes = NULL,
	.pre_enable = update_pqm_channels,
	.post_disable = close_pqm_channels,
	.trigger_handler = (int32_t(*)())pqm_trigger_handler,
	.submit = (int32_t(*)())read_samples,
}; // pqm iio descriptor
