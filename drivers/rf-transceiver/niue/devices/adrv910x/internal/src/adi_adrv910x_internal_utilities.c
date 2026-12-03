/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
* \file
* \brief Contains Utility features related function implementation defined in 
* adi_adrv910x_internal_utilities.h
*
* ADRV910X API Version: $ADI_ADRV910X_API_VERSION$
*/

/**
* Copyright 2022 Analog Devices Inc.
* Released under the ADRV910X API license, for more information
* see the "LICENSE.txt" file in this zip file.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "adrv910x_arm.h"
#include "adrv910x_arm_macros.h"
#include "adrv910x_reg_addr_macros.h"
#include "adi_adrv910x_arm.h"
#include "adi_adrv910x_error.h"
#include "adi_adrv910x_internal_utilities.h"
#include "adi_adrv910x_radio.h"
#include "adi_adrv910x_user.h"
#include "adrv910x_init.h"
#include "adrv910x_bf.h"
#include "object_ids.h"

static __maybe_unused int32_t adi_adrv910x_RamDriveCaptureConfigSetValidate(adi_adrv910x_Device_t *device, 
                                                                            adi_adrv910x_RamDriveCaptureConfig_t *ramDriveCaptureConfig)
{
    static const uint8_t  IQ_SAMPLE_NUMBER_MIN = 1;
    static const uint16_t DIFFERENT_IQ_SAMPLE_NUMBER_MAX = 4096;
    static const uint16_t SAME_IQ_SAMPLE_NUMBER_MAX = 8192;

    /* Check device pointer is not null */
    ADI_ENTRY_EXPECT(device);

    if (ramDriveCaptureConfig->ramDriveType == ADI_ADRV910X_RAM_DRIVE_TYPE_DIFFERENT_IQ)
    {
        /*Check that sample number selected is valid while using different IQ*/
        ADI_RANGE_CHECK(device, 
                        ramDriveCaptureConfig->sampleNumber, 
                        IQ_SAMPLE_NUMBER_MIN, 
                        DIFFERENT_IQ_SAMPLE_NUMBER_MAX);
    }
    else
    {
        /*Check that sample number selected is valid while using same IQ*/
        ADI_RANGE_CHECK(device, 
                        ramDriveCaptureConfig->sampleNumber, 
                        IQ_SAMPLE_NUMBER_MIN, 
                        SAME_IQ_SAMPLE_NUMBER_MAX);
    }

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_RamDriveCapture_Configure(adi_adrv910x_Device_t *device, 
                                                                  adi_adrv910x_RamDriveCaptureConfig_t *ramDriveCaptureConfig, 
                                                                  adi_common_ChannelNumber_e channel,
                                                                  adi_common_Port_e port)
{
    uint8_t payload[5] = { 0 };
    uint8_t captureConfig = 0;

    /* Check device pointer is not null */
    ADI_ENTRY_EXPECT(device);

    payload[0] = adi_adrv910x_Radio_MailboxChannel_Get(port, channel);

    ADI_PERFORM_VALIDATION(adi_adrv910x_RamDriveCaptureConfigSetValidate, device, ramDriveCaptureConfig);

	ADI_MUTEX_ACQUIRE(device);
	
    captureConfig  =  (uint8_t)ramDriveCaptureConfig->ramDriveCaptureMode & 0x03;     /* [0:1] = ramDriveCaptureMode */
    captureConfig |= (((uint8_t)ramDriveCaptureConfig->ramDriveType & 0x01) << 2);    /* [2]   = ramDriveType */
    captureConfig |= (((uint8_t)ramDriveCaptureConfig->ramCaptureType & 0x03) << 3);  /* [3:4] = ramCaptureType */
    captureConfig |= (((uint8_t)ramDriveCaptureConfig->ramCapturePoint & 0x03) << 5); /* [5:6] = ramCapturePoint */

    /* Executing the SET RAM drive and capture config command */
    payload[1] = ADRV910X_ARM_OBJECTID_INTERNAL_RAM_DRIVE_AND_CAPTURE_CONFIG;
    payload[2] = captureConfig;
    payload[3] = (uint8_t)((ramDriveCaptureConfig->sampleNumber >> 0) & 0xFF);
    payload[4] = (uint8_t)((ramDriveCaptureConfig->sampleNumber >> 8) & 0xFF);

    ADI_EXPECT(adi_adrv910x_arm_Cmd_Write, device, ADRV910X_ARM_SET_OPCODE, &payload[0], sizeof(payload));

    /* Wait for command to finish executing */
    ADRV910X_ARM_CMD_STATUS_WAIT_EXPECT(device,
                                        (uint8_t)ADRV910X_ARM_SET_OPCODE,
                                        payload[1], 
                                        (uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US,
                                        (uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US);

	ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_RamDriveCapture_Start(adi_adrv910x_Device_t *device,
                                                              adi_common_ChannelNumber_e channel,
                                                              adi_common_Port_e port,
	                                                          bool start)
{
    uint8_t payload[3] = { 0 };

    /* Check device pointer is not null */
    ADI_ENTRY_EXPECT(device);

    /* Internal RAM capture uses the same ARM DM where the main stream processor binary image is loaded.
       Calling this API wipes out the main stream binary in ARM DM. Reading version information of Stream is invalid in this case.
       The only way to get back main stream binary is to go through ADRV910X initial sequence or call adi_adrv910x_Stream_Image_Write() */
	if (start == true)
    {
        device->devStateInfo.devState = (adi_adrv910x_ApiStates_e)(device->devStateInfo.devState & ~ADI_ADRV910X_STATE_STREAM_LOADED);
    }

    payload[0] = adi_adrv910x_Radio_MailboxChannel_Get(port, channel);

    /* Executing the SET RAM drive and capture start command */
    payload[1] = ADRV910X_ARM_OBJECTID_INTERNAL_RAM_DRIVE_AND_CAPTURE_START;
    payload[2] = (uint8_t)start;

	ADI_MUTEX_ACQUIRE(device);
	
    ADI_EXPECT(adi_adrv910x_arm_Cmd_Write, device, ADRV910X_ARM_SET_OPCODE, &payload[0], sizeof(payload));

    /* Wait for command to finish executing */
    ADRV910X_ARM_CMD_STATUS_WAIT_EXPECT(device,
                                        (uint8_t)ADRV910X_ARM_SET_OPCODE,
                                        payload[1],
                                        (uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US,
                                        (uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US);

	ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_DeviceMemory_Read(adi_adrv910x_Device_t *device, 
                                                          uint32_t address, 
                                                          uint8_t returnData[], 
                                                          uint32_t byteCount, 
                                                          uint8_t autoIncrement,
	                                                      adi_common_Processor_Subsystem_e PS)
{
    ADI_ENTRY_PTR_ARRAY_EXPECT(device, returnData, byteCount);

	ADI_MUTEX_ACQUIRE(device);
	
    ADI_MSG_EXPECT("DeviceMemRead failed during DMA transaction", 
                   adrv910x_DmaMemRead, 
                   device, 
                   address, 
                   returnData, 
                   byteCount, 
                   autoIncrement,
		           PS);

	ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_DeviceMemory_Write(adi_adrv910x_Device_t *device, 
                                                           uint32_t address, 
                                                           const uint8_t data[], 
                                                           uint32_t byteCount,
	                                                       adi_common_Processor_Subsystem_e PS)
{
    ADI_ENTRY_PTR_ARRAY_EXPECT(device, data, byteCount);

	ADI_MUTEX_ACQUIRE(device);
	
    ADI_MSG_EXPECT("DeviceMemWrite failed during DMA transaction", 
                   adrv910x_DmaMemWrite, 
                   device, 
                   address, 
                   data, 
                   byteCount,
                   ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STANDARD_BYTES_4, PS);

	ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_ConfigJtag_ps1(adi_adrv910x_Device_t *device)
{
    uint8_t SetJtagArmDaisyEn = 0;
	uint8_t SetJtagArmSel = 0;
	uint8_t SetJtagArm1TmsEn = 1;
	uint8_t SetJtagArm1TrstEn = 0;
	uint8_t SetJtagArm2TmsEn = 0;
	uint8_t SetJtagArm2TrstEn = 1;
    uint8_t SetJtagTestModeEn = 1;

    /* Check device pointer is not null */
	ADI_ENTRY_EXPECT(device);

	/* Config JtagArmDaisyEn */
	adrv910x_NevisMonitorRegmapCore_JtagArmDaisyEn_Set(device, SetJtagArmDaisyEn);
	/* Config JtagArmSel */
	adrv910x_NevisMonitorRegmapCore_JtagArmSel_Set(device, SetJtagArmSel);
	/* Config JtagArm1TmsEn */
	adrv910x_NevisMonitorRegmapCore_JtagArm1TmsEn_Set(device, SetJtagArm1TmsEn);
	/* Config JtagArm1TrstEn */
	adrv910x_NevisMonitorRegmapCore_JtagArm1TrstEn_Set(device, SetJtagArm1TrstEn);
	/* Config JtagArm2TmsEn */
	adrv910x_NevisMonitorRegmapCore_JtagArm2TmsEn_Set(device, SetJtagArm2TmsEn);
	/* Config JtagArm2TrstEn */
	adrv910x_NevisMonitorRegmapCore_JtagArm2TrstEn_Set(device, SetJtagArm2TrstEn);
    /* Config test mode */
    adrv910x_NevisMonitorRegmapCore_JtagTestmodeEn_Set(device, SetJtagTestModeEn);

    ADI_API_RETURN(device);
}

static __maybe_unused int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Rx_Ssi_Enable_Validate(adi_adrv910x_Device_t *device,
	adi_common_ChannelNumber_e channel)
{
	ADI_NULL_DEVICE_PTR_RETURN(device);
	ADI_RANGE_CHECK(device, channel, ADI_CHANNEL_1, ADI_CHANNEL_2);
	ADI_API_RETURN(device);
}

int32_t adi_ADRV910X_internal_utilities_Firmware_Debug_Rx_Ssi_Enable(adi_adrv910x_Device_t *device,
	adi_common_ChannelNumber_e channel,
	bool enableIlb,
	bool enableElb)
{
	uint8_t payload[4] = { 0 };
	uint8_t ssiEnableMask = 0;
	static const uint8_t INTERNAL_DEBUG_RX_SSI_ENABLE = 0;
	static uint8_t ILB_SSI_ENABLE = 0x1;
	static uint8_t ELB_SSI_ENABLE = 0x2;

	/* Check device pointer is not null */
	ADI_ENTRY_EXPECT(device);

	ADI_PERFORM_VALIDATION(adi_adrv910x_internal_utilities_Firmware_Debug_Rx_Ssi_Enable_Validate, device, channel);

	payload[0] = adi_adrv910x_Radio_MailboxChannel_Get(ADI_RX, channel);
	payload[1] = ADRV910X_ARM_OBJECTID_INTERNAL_DEBUG;
	payload[2] = INTERNAL_DEBUG_RX_SSI_ENABLE;

	if (true == enableIlb)
	{
		ssiEnableMask |= ILB_SSI_ENABLE;
	}
	if (true == enableElb)
	{
		ssiEnableMask |= ELB_SSI_ENABLE;
	}

	payload[3] = ssiEnableMask;

	ADI_EXPECT(adi_adrv910x_arm_Cmd_Write,
		device, 
		(uint8_t)ADRV910X_ARM_SET_OPCODE,
		&payload[0], 
		sizeof(payload));

	/* Wait for command to finish executing */
	ADRV910X_ARM_CMD_STATUS_WAIT_EXPECT(device,
		(uint8_t)ADRV910X_ARM_SET_OPCODE,
		payload[1], 
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US,
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US);
	
	ADI_API_RETURN(device);
}


static __maybe_unused int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Rx_Datapath_Configure_Validate(adi_adrv910x_Device_t *device,
	adi_common_Port_e rxDataPathSel,
	adi_common_ChannelNumber_e channel,
	adi_adrv910x_LoType_e loType)
{
	ADI_NULL_DEVICE_PTR_RETURN(device);

	if (rxDataPathSel == ADI_TX)
	{
		ADI_ERROR_REPORT(&device->common,
			ADI_COMMON_ERRSRC_API,
			ADI_COMMON_ERR_INV_PARAM,
			ADI_COMMON_ACT_ERR_CHECK_PARAM,
			port,
			"Selected port type is not supported for Rx datapath firmware debug");
	}

	ADI_RANGE_CHECK(device, channel, ADI_CHANNEL_1, ADI_CHANNEL_2);

	ADI_RANGE_CHECK(device, loType, ADI_ADRV910X_LO_OFFSET_FREQUENCY_ZERO, ADI_ADRV910X_LO_OFFSET_FREQUENCY_NON_ZERO);

	ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Rx_Datapath_Configure(adi_adrv910x_Device_t *device,
	adi_common_Port_e rxDataPathSel,
	adi_common_ChannelNumber_e channel,
	adi_adrv910x_LoType_e loType)
{
	uint8_t payload[5] = { 0 };
	static const uint8_t INTERNAL_DEBUG_RX_DATAPATH_CONFIG = 0x01;

	/* Check device pointer is not null */
	ADI_ENTRY_EXPECT(device);

	ADI_PERFORM_VALIDATION(adi_adrv910x_internal_utilities_Firmware_Debug_Rx_Datapath_Configure_Validate, device, rxDataPathSel, channel, loType);

	payload[0] = adi_adrv910x_Radio_MailboxChannel_Get(ADI_RX, channel); 
	payload[1] = ADRV910X_ARM_OBJECTID_INTERNAL_DEBUG;
	payload[2] = INTERNAL_DEBUG_RX_DATAPATH_CONFIG;

	if (rxDataPathSel == ADI_RX)
	{
		payload[3] = (uint8_t)rxDataPathSel;
	}
	else
	{
		/* This payload byte accepts only RX ports with 0:RX, 1:ORX, 2:ILB, 3:ELB */
		payload[3] = ((uint8_t)rxDataPathSel - 1);
		/* Pass LO type as payload byte 5 if  rxDataPathSel = ORx/ELB/ILB */
		payload[4] = (uint8_t)loType;
	}

	ADI_EXPECT(adi_adrv910x_arm_Cmd_Write, device, ADRV910X_ARM_SET_OPCODE, &payload[0], sizeof(payload));

	/* Wait for command to finish executing */
	ADRV910X_ARM_CMD_STATUS_WAIT_EXPECT(device,
		(uint8_t)ADRV910X_ARM_SET_OPCODE,
		payload[1], 
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US,
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US);

	ADI_API_RETURN(device);
}

static __maybe_unused int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Ilb_Calibration_Tone_Configure_Validate(adi_adrv910x_Device_t *device,
	adi_adrv910x_IlbCalToneStatusSel_e ilbCalToneStatus,
	adi_adrv910x_PllAtten_e pllAtten,
	adi_adrv910x_CalToneSwitchAtten_e calToneSwitchAtten,
	int64_t calibrationToneFrequency_Hz,
	adi_common_ChannelNumber_e channel)
{
	static const int64_t CALIBRATION_TONE_FREQUENCY_MIN_HZ = -92160000; /* -92.16 MHz */
	static const int64_t CALIBRATION_TONE_FREQUENCY_MAX_HZ =  92160000; /* 92.16 MHzz */

	ADI_NULL_DEVICE_PTR_RETURN(device);
	ADI_RANGE_CHECK(device, ilbCalToneStatus, ADI_ADRV910X_ILB_CAL_TONE_DISABLE, ADI_ADRV910X_ILB_CAL_TONE_UPDATE);
	ADI_RANGE_CHECK(device, pllAtten, ADI_ADRV910X_PLL_ATTEN_ZERO_DB, ADI_ADRV910X_PLL_ATTEN_10P25_DB);
	ADI_RANGE_CHECK(device, calToneSwitchAtten, ADI_ADRV910X_CAL_TONE_SWITCH_ATTEN_ZERO_DB, ADI_ADRV910X_CAL_TONE_SWITCH_ATTEN_18_DB);

	if (calibrationToneFrequency_Hz < CALIBRATION_TONE_FREQUENCY_MIN_HZ || calibrationToneFrequency_Hz > CALIBRATION_TONE_FREQUENCY_MAX_HZ)
	{
		snprintf(device->common.error.errormessage,
			sizeof(device->common.error.errormessage),
			"Invalid parameter value. %s was %llu, but must be between %llu and %llu, inclusive.",
			"calibrationToneFrequency_Hz",
			calibrationToneFrequency_Hz,
			CALIBRATION_TONE_FREQUENCY_MIN_HZ,
			CALIBRATION_TONE_FREQUENCY_MAX_HZ);

		ADI_ERROR_REPORT(&device->common,
			ADI_COMMON_ERRSRC_API,
			ADI_COMMON_ERR_INV_PARAM,
			ADI_COMMON_ACT_ERR_CHECK_PARAM,
			calibrationToneFrequency_Hz,
			device->common.error.errormessage);
	}

	ADI_RANGE_CHECK(device, channel, ADI_CHANNEL_1, ADI_CHANNEL_2);

	ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Ilb_Calibration_Tone_Configure(adi_adrv910x_Device_t *device,
	adi_adrv910x_IlbCalToneStatusSel_e ilbCalToneStatus,
	adi_adrv910x_PllAtten_e pllAtten,
	adi_adrv910x_CalToneSwitchAtten_e calToneSwitchAtten,
	int64_t calibrationToneFrequency_Hz,
	adi_common_ChannelNumber_e channel,
	bool enableLo)
{
	uint8_t armData[10] = { 0 };
	uint8_t payload[4] = { 0 };
	static const uint8_t INTERNAL_DEBUG_ILB_CAL_TONE_SET = 0x02;

	/* Check device pointer is not null */
	ADI_ENTRY_EXPECT(device);

	ADI_PERFORM_VALIDATION(adi_adrv910x_internal_utilities_Firmware_Debug_Ilb_Calibration_Tone_Configure_Validate, 
		device,
		ilbCalToneStatus,
		pllAtten,
		calToneSwitchAtten,
		calibrationToneFrequency_Hz,
		channel);

	armData[0] = (uint8_t)((calibrationToneFrequency_Hz >> 0) & 0xFF);
	armData[1] = (uint8_t)((calibrationToneFrequency_Hz >> 8) & 0xFF);
	armData[2] = (uint8_t)((calibrationToneFrequency_Hz >> 16) & 0xFF);
	armData[3] = (uint8_t)((calibrationToneFrequency_Hz >> 24) & 0xFF);
	armData[4] = (uint8_t)((calibrationToneFrequency_Hz >> 32) & 0xFF);
	armData[5] = (uint8_t)((calibrationToneFrequency_Hz >> 40) & 0xFF);
	armData[6] = (uint8_t)((calibrationToneFrequency_Hz >> 48) & 0xFF);
	armData[7] = (uint8_t)((calibrationToneFrequency_Hz >> 56) & 0xFF);
	armData[8] = (uint8_t)pllAtten;
	armData[9] = (uint8_t)calToneSwitchAtten;

	/* Write carrier Frequency to ARM mailbox */
	ADI_EXPECT(adi_adrv910x_arm_Memory_Write, 
		device, 
		(uint32_t)ADRV910X_ADDR_ARM_MAILBOX_SET,
		&armData[0],
		sizeof(armData),
		ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STANDARD_BYTES_4,
		ADI_PS1);

	payload[0] = adi_adrv910x_Radio_MailboxChannel_Get(ADI_RX, channel);
	payload[1] = ADRV910X_ARM_OBJECTID_INTERNAL_DEBUG;
	payload[2] = INTERNAL_DEBUG_ILB_CAL_TONE_SET;
	payload[3] = (uint8_t)ilbCalToneStatus;

	ADI_EXPECT(adi_adrv910x_arm_Cmd_Write, device, ADRV910X_ARM_SET_OPCODE, &payload[0], sizeof(payload));

	/* Wait for command to finish executing */
	ADRV910X_ARM_CMD_STATUS_WAIT_EXPECT(device,
		(uint8_t)ADRV910X_ARM_SET_OPCODE,
		payload[1], 
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US,
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US);

	ADI_API_RETURN(device);
}

static __maybe_unused int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Generic_Configure_Validate(adi_adrv910x_Device_t *device,
	adi_common_ChannelNumber_e channel,
	adi_common_Port_e port)
{
	ADI_NULL_DEVICE_PTR_RETURN(device);
	ADI_RANGE_CHECK(device, channel, ADI_CHANNEL_1, ADI_CHANNEL_2);
	ADI_RANGE_CHECK(device, port, ADI_RX, ADI_TX);
	ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Generic_Configure(adi_adrv910x_Device_t *device,
	adi_common_ChannelNumber_e channel,
	adi_common_Port_e port)
{
	uint8_t payload[5] = { 0 };
	static const uint8_t INTERNAL_DEBUG_GENERIC = 0xFF;

	/* Check device pointer is not null */
	ADI_ENTRY_EXPECT(device);

	ADI_PERFORM_VALIDATION(adi_adrv910x_internal_utilities_Firmware_Debug_Generic_Configure_Validate, device, channel, port);

	/* TODO: This API is just a place holder and probably for a basic FW testing.
	         Other payload bytes and SET buffer values are not defined by FW team yet.
	         This API may be updated in future based on FW requirement */

	payload[0] = adi_adrv910x_Radio_MailboxChannel_Get(port, channel);
	payload[1] = ADRV910X_ARM_OBJECTID_INTERNAL_DEBUG;
	payload[2] = INTERNAL_DEBUG_GENERIC;

	ADI_EXPECT(adi_adrv910x_arm_Cmd_Write, device, ADRV910X_ARM_SET_OPCODE, &payload[0], sizeof(payload));

	/* Wait for command to finish executing */
	ADRV910X_ARM_CMD_STATUS_WAIT_EXPECT(device,
		(uint8_t)ADRV910X_ARM_SET_OPCODE,
		payload[1], 
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US,
		(uint32_t)ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US);

	ADI_API_RETURN(device);
}


static __maybe_unused int32_t adi_adrv910x_internal_utilities_EmulatedPartNumber_Set_Validate(adi_adrv910x_Device_t *device, adi_adrv910x_PartNumber_e partNumber)
{
	if ((ADI_ADRV910X_PART_NUMBER_ADRV9101 != partNumber) &&
	    (ADI_ADRV910X_PART_NUMBER_ADRV9102 != partNumber) &&
	    (ADI_ADRV910X_PART_NUMBER_ADRV9103 != partNumber) &&
	    (ADI_ADRV910X_PART_NUMBER_ADRV9104 != partNumber))
	{
		ADI_ERROR_REPORT(device,
			ADI_COMMON_ERRSRC_API,
			ADI_COMMON_ERR_INV_PARAM,
			ADI_COMMON_ACT_ERR_CHECK_PARAM, 
			partNumber, 
			"Invalid parameter value. partNumber must be one of [ADI_ADRV910X_PART_NUMBER_ADRV9101, ADI_ADRV910X_PART_NUMBER_ADRV9102, ADI_ADRV910X_PART_NUMBER_ADRV9103, ADI_ADRV910X_PART_NUMBER_ADRV9104]");
	}
	ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_EmulatedPartNumber_Set(adi_adrv910x_Device_t *device, adi_adrv910x_PartNumber_e partNumber)
{
	uint8_t     swConfig[2];

	ADI_PERFORM_VALIDATION(adi_adrv910x_internal_utilities_EmulatedPartNumber_Set_Validate, device, partNumber);

	swConfig[0] = (uint8_t)(partNumber & 0x00FF);
	swConfig[1] = (uint8_t)((partNumber >> 8) & 0x00FF);

	ADRV910X_SPIWRITEBYTE(device, "EFUSE_SW_CONFIG_EMULATION_0", ADRV910X_ADDR_EFUSE_SW_CONFIG_EMULATION_0, swConfig[0]);
	ADRV910X_SPIWRITEBYTE(device, "EFUSE_SW_CONFIG_EMULATION_1", ADRV910X_ADDR_EFUSE_SW_CONFIG_EMULATION_1, swConfig[1]);

	ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_EmulatedPartNumber_Get(adi_adrv910x_Device_t *device, adi_adrv910x_PartNumber_e *partNumber)
{
    uint32_t emulatedEfuseSoftwareConfig = 0;
    uint8_t  swConfigArray[2] = { 0 };
    
	ADRV910X_SPIREADBYTE(device, "EFUSE_SW_CONFIG_EMULATION_0", ADRV910X_ADDR_EFUSE_SW_CONFIG_EMULATION_0, &swConfigArray[0]);	
	ADRV910X_SPIREADBYTE(device, "EFUSE_SW_CONFIG_EMULATION_1", ADRV910X_ADDR_EFUSE_SW_CONFIG_EMULATION_1, &swConfigArray[1]);	
	
	emulatedEfuseSoftwareConfig = swConfigArray[0] | (swConfigArray[1] << 8);	
	
    ADI_ENTRY_PTR_EXPECT(device, partNumber);

    *partNumber = (adi_adrv910x_PartNumber_e)emulatedEfuseSoftwareConfig;
    if ((ADI_ADRV910X_PART_NUMBER_ADRV9101 != *partNumber) &&
        (ADI_ADRV910X_PART_NUMBER_ADRV9102 != *partNumber) &&
        (ADI_ADRV910X_PART_NUMBER_ADRV9103 != *partNumber) &&
        (ADI_ADRV910X_PART_NUMBER_ADRV9104 != *partNumber))
    {
        *partNumber = ADI_ADRV910X_PART_NUMBER_UNKNOWN;
        ADI_ERROR_REPORT(device, 
                         ADI_COMMON_ERRSRC_API, 
                         ADI_COMMON_ERR_API_FAIL, 
                         ADI_COMMON_ACT_ERR_RESET_FULL, 
                         NULL, 
                         "Unknown part number detected");
    }

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_internal_utilities_TriggerSegFault(adi_adrv910x_Device_t *device)
{
	*(int*)0 = 0;

    ADI_API_RETURN(device);
}

static __maybe_unused int32_t adi_adrv910x_internal_utilities_dpd_channel_Status_Get_Validate(adi_adrv910x_Device_t* adrv910x,
	adi_common_ChannelNumber_e channel,
	adrv910x_internal_DpdChannelStatus_t* dpdChannelStatus)
{
	adi_adrv910x_ChannelState_e state = ADI_ADRV910X_CHANNEL_STANDBY;
	uint8_t port_index = 0;
	uint8_t chan_index = 0;

	/* Check that channelMask is valid */
	ADI_RANGE_CHECK(adrv910x, channel, ADI_CHANNEL_1, ADI_CHANNEL_2);
	ADI_NULL_PTR_RETURN(&adrv910x->common, dpdChannelStatus);

	ADI_EXPECT(adi_adrv910x_Radio_Channel_State_Get, adrv910x, ADI_TX, channel, &state);
	adi_common_port_to_index(ADI_TX, &port_index);
	adi_common_channel_to_index(channel, &chan_index);

	if (state != ADI_ADRV910X_CHANNEL_CALIBRATED &&
	    state != ADI_ADRV910X_CHANNEL_PRIMED &&
        state != ADI_ADRV910X_CHANNEL_RF_ENABLED)
	{
		ADI_ERROR_REPORT(&adrv910x->common,
			ADI_COMMON_ERRSRC_API,
			ADI_COMMON_ERR_INV_PARAM,
			ADI_COMMON_ACT_ERR_CHECK_PARAM,
			channel,
			"Invalid channel state. Channel must be in CALIBRATED or PRIMED or RF_ENABLED state");
	}

	ADI_API_RETURN(adrv910x);
}
int32_t adi_adrv910x_internal_utilities_dpd_channel_Status_Get(adi_adrv910x_Device_t* adrv910x, adi_common_ChannelNumber_e channel, adrv910x_internal_DpdChannelStatus_t* dpdChannelStatus)
{
	/* Per-channel ARM-padded size of dpdChannelStatus_t (13 bytes packed, padded to 16). */
	static const uint32_t DPD_CH_STATUS_SIZE = 16u;
	uint8_t channelMask = 0;
	uint8_t descriptorBuf[8] = { 0 };
	uint8_t rawBuf[32] = { 0 };
	uint32_t statusLen = 0u;
	uint32_t statusAddr = 0u;
	uint32_t readLen = 0u;
	uint32_t requiredLen = 0u;
	uint8_t channelIndex = 0u;
	uint32_t base = 0u;

	ADI_PERFORM_VALIDATION(adi_adrv910x_internal_utilities_dpd_channel_Status_Get_Validate, adrv910x, channel, dpdChannelStatus);
	channelMask = adi_adrv910x_Radio_MailboxChannel_Get(ADI_TX, channel);

	/* Firmware writes a calStatusGet_t descriptor { uint32_t len, void *pCalStatus } for
	 * OBJID_GO_CAL_STATUS requests; the actual status struct must be read separately from
	 * ARM memory at pCalStatus, then filtered down to the requested channel. */
	ADI_EXPECT(adi_adrv910x_arm_MailBox_Get, adrv910x, OBJID_GO_CAL_STATUS, OBJID_TC_TX_DPD, channelMask, 0u, &descriptorBuf[0], sizeof(descriptorBuf))

	statusLen  = (uint32_t)descriptorBuf[0] |
	             ((uint32_t)descriptorBuf[1] << 8) |
	             ((uint32_t)descriptorBuf[2] << 16) |
	             ((uint32_t)descriptorBuf[3] << 24);

	statusAddr = (uint32_t)descriptorBuf[4] |
	             ((uint32_t)descriptorBuf[5] << 8) |
	             ((uint32_t)descriptorBuf[6] << 16) |
	             ((uint32_t)descriptorBuf[7] << 24);

	if ((statusLen == 0u) || (statusAddr == 0u))
	{
		ADI_ERROR_REPORT(&adrv910x->common,
		                 ADI_COMMON_ERRSRC_API,
		                 ADI_COMMON_ERR_API_FAIL,
		                 ADI_COMMON_ACT_ERR_RESET_FEATURE,
		                 statusLen,
		                 "Firmware returned an empty DPD channel status descriptor");
		ADI_API_RETURN(adrv910x);
	}

	adi_common_channel_to_index(channel, &channelIndex);
	requiredLen = ((uint32_t)channelIndex + 1u) * DPD_CH_STATUS_SIZE;

	if (statusLen < requiredLen)
	{
		ADI_ERROR_REPORT(&adrv910x->common,
		                 ADI_COMMON_ERRSRC_API,
		                 ADI_COMMON_ERR_API_FAIL,
		                 ADI_COMMON_ACT_ERR_RESET_FEATURE,
		                 statusLen,
		                 "Firmware DPD status buffer is too small to contain the requested channel");
		ADI_API_RETURN(adrv910x);
	}

	/* Only the requested channel is needed; ARM memory reads must be word aligned */
	readLen = (requiredLen + 3u) & ~3u;

	ADI_EXPECT(adi_adrv910x_arm_Memory_Read, adrv910x, statusAddr, &rawBuf[0], readLen, ADRV910X_ARM_MEM_READ_AUTOINCR, ADI_PS1);

	base = (uint32_t)channelIndex * DPD_CH_STATUS_SIZE;
	adrv910x_ParseFourBytes(&base, rawBuf, &dpdChannelStatus->numberOfSuccessfulIterations);
	adrv910x_ParseFourBytes(&base, rawBuf, &dpdChannelStatus->numberOfCaptures);
	dpdChannelStatus->normalRate       = (bool)rawBuf[base + 0];
	dpdChannelStatus->ilbIntegerDelay  = rawBuf[base + 1];
	dpdChannelStatus->ilbFractionalDelay = rawBuf[base + 2];
	dpdChannelStatus->elbIntegerDelay  = rawBuf[base + 3];
	dpdChannelStatus->elbFractionalDelay = rawBuf[base + 4];

    ADI_API_RETURN(adrv910x);
}