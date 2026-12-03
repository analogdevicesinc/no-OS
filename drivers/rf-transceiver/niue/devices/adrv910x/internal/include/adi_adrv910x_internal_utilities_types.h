/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/*!
* \file
* \brief Contains ADRV910X API utility initialization type definitions for ADI specific APIs
*
* ADRV910X API Version: $ADI_ADRV910X_API_VERSION$
*/

/**
* Copyright 2022 Analog Devices Inc.
* Released under the ADRV910X API license, for more information
* see the "LICENSE.txt" file in this zip file.
*/

#ifndef _ADI_ADRV910X_INTERNAL_UTILITIES_TYPES_H_
#define _ADI_ADRV910X_INTERNAL_UTILITIES_TYPES_H_

#ifdef __KERNEL__
#include <linux/kernel.h>
#else
#include <stdint.h>
#endif
#include "adi_adrv910x_types.h"
#include "adi_common_error_types.h"

#define ADRV910X_ARM_OBJECTID_INTERNAL_RAM_DRIVE_AND_CAPTURE_CONFIG  0x95
#define ADRV910X_ARM_OBJECTID_INTERNAL_RAM_DRIVE_AND_CAPTURE_START   0x96
#define ADRV910X_ARM_OBJECTID_INTERNAL_DEBUG                         0x99 

#define ADI_ADRV910X_INTERNAL_DEBUG_TIMEOUT_US     5000000
#define ADI_ADRV910X_INTERNAL_DEBUG_INTERVAL_US       1000

/**
 * \brief RAM drive type enumeration 
 */
typedef enum adi_adrv910x_RamDriveType
{
    ADI_ADRV910X_RAM_DRIVE_TYPE_DIFFERENT_IQ = 0, /*!< Different IQ data from 2 parallel RAMs (4K words) */
    ADI_ADRV910X_RAM_DRIVE_TYPE_SAME_IQ      = 1, /*!< Same IQ data from 2 sequenced RAMs (8K words) */
} adi_adrv910x_RamDriveType_e;

/**
 * \brief RAM capture type enumeration 
 */
typedef enum adi_adrv910x_RamCaptureType
{
    ADI_ADRV910X_RAM_CAPTURE_TYPE_I_ONLY = 0, /*!< I data only */
    ADI_ADRV910X_RAM_CAPTURE_TYPE_Q_ONLY = 1, /*!< Q data only */
    ADI_ADRV910X_RAM_CAPTURE_TYPE_IQ     = 2, /*!< IQ data */
} adi_adrv910x_RamCaptureType_e;

/**
 * \brief RAM capture point enumeration 
 */
typedef enum adi_adrv910x_RamCapturePoint
{
	ADI_ADRV910X_RAM_CAPTURE_POINT_RK_RL = 0, /*!< RX capture point RK(RX1) or RL(RXNB)*/
    ADI_ADRV910X_RAM_DRIVE_POINT_TB3     = 1, /*!< TX data injection point TB3 */
    ADI_ADRV910X_RAM_DRIVE_POINT_TB4     = 2, /*!< TX data injection point TB4 */
} adi_adrv910x_RamCapturePoint_e;

/**
 * \brief RAM drive/capture mode enumeration 
 */
typedef enum adi_adrv910x_RamDriveCaptureMode
{
    ADI_ADRV910X_RAM_DRIVE_MODE          = 0, /*!< RAM drive mode */
    ADI_ADRV910X_RAM_CAPTURE_MODE        = 1, /*!< RAM capture mode */
} adi_adrv910x_RamDriveCaptureMode_e;

/**
 * \brief RAM drive/capture mode enumeration 
 */
typedef enum adi_adrv910x_RamDriveCaptureStart
{
    ADI_ADRV910X_RAM_DRIVE_CAPTURE_STOP  = 0, /*!< RAM drive/capture stop */
    ADI_ADRV910X_RAM_DRIVE_CAPTURE_START = 1, /*!< RAM drive/capture start */
} adi_adrv910x_RamDriveCaptureStart_e;

/**
* \brief Data structure to hold Internal RAM drrive and capture configurations
*/
typedef struct adi_adrv910x_RamDriveCaptureConfig
{
    adi_adrv910x_RamDriveCaptureMode_e ramDriveCaptureMode;
    adi_adrv910x_RamDriveType_e ramDriveType;
    adi_adrv910x_RamCaptureType_e ramCaptureType;
    adi_adrv910x_RamCapturePoint_e ramCapturePoint;
    uint16_t sampleNumber;
} adi_adrv910x_RamDriveCaptureConfig_t;

/**
 * \brief LO type enumeration 
 */
typedef enum adi_adrv910x_LoType
{
	ADI_ADRV910X_LO_OFFSET_FREQUENCY_ZERO = 0, /*!< Carrier frequency equal to LO Frequency */
	ADI_ADRV910X_LO_OFFSET_FREQUENCY_NON_ZERO = 1, /*!< Carrier frequency equal to LO Frequency + Offset Frequency */
} adi_adrv910x_LoType_e;

/**
 * \brief ILB calibration tone selection status enumeration 
 */
typedef enum adi_adrv910x_IlbCalToneStatusSel
{
	ADI_ADRV910X_ILB_CAL_TONE_DISABLE = 0, /*!< Disables calibration tone */
	ADI_ADRV910X_ILB_CAL_TONE_ENABLE = 1, /*!< Enables calibration tone */
	ADI_ADRV910X_ILB_CAL_TONE_UPDATE = 2, /*!< Updates calibration tone frequency and attenuation */
} adi_adrv910x_IlbCalToneStatusSel_e;

/**
 * \brief PLL aatenuation enumeration 
 */
typedef enum adi_adrv910x_PllAtten
{
	ADI_ADRV910X_PLL_ATTEN_ZERO_DB = 0, /*!< PLL attenuation  0 dB */
	ADI_ADRV910X_PLL_ATTEN_5P25_DB = 1, /*!< PLL attenuation  5.25 dB */
	ADI_ADRV910X_PLL_ATTEN_8P25_DB = 2, /*!< PLL attenuation  8.25 dB */
	ADI_ADRV910X_PLL_ATTEN_10P25_DB = 3, /*!< PLL attenuation 10.25 dB */
} adi_adrv910x_PllAtten_e;

/**
 * \brief PLL aatenuation enumeration 
 */
typedef enum adi_adrv910x_CalToneSwitchAtten
{
	ADI_ADRV910X_CAL_TONE_SWITCH_ATTEN_ZERO_DB = 0, /*!< Calibration tone attenuation  0 dB */
	ADI_ADRV910X_CAL_TONE_SWITCH_ATTEN_6_DB = 1, /*!< Calibration tone attenuation  6 dB */
	ADI_ADRV910X_CAL_TONE_SWITCH_ATTEN_12_DB = 2, /*!< Calibration tone attenuation 12 dB */
	ADI_ADRV910X_CAL_TONE_SWITCH_ATTEN_18_DB = 3, /*!< Calibration tone attenuation 18 dB */
} adi_adrv910x_CalToneSwitchAtten_e;

/**
 * \brief internal DPD Status for monitoring and debugging purpose
 * NOTE: All the counter get reset when you reset the LUTs
 */
typedef struct adrv910x_internal_DpdChannelStatus
{
	uint32_t numberOfSuccessfulIterations;		/*!< a count of successful estimations for DPD */
	uint32_t numberOfCaptures;					/*!< a count of estimations for DPD that have taken place */
	bool normalRate;							/*!< DPD Starts at a fast rate then switches to its normal rate
	                                                 * after 4 iterations. This indicates if the DPD is running in 
	                                                 * its normal rate */
	uint8_t ilbIntegerDelay;					/*!< Integer part of the ILB delay */
	uint8_t ilbFractionalDelay;					/*!< Fractional part of the ILB delay */
	uint8_t elbIntegerDelay;					/*!< Integer part of the ELB delay */                          
	uint8_t elbFractionalDelay;					/*!< Fractional part of the ELB delay */
} adrv910x_internal_DpdChannelStatus_t;
#endif /* _ADI_ADRV910X_INTERNAL_UTILITIES_TYPES_H_ */