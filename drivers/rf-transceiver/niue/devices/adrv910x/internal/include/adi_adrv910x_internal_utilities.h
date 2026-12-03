/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
* \file
* \brief Contains ADRV910X ADI specific utility functions to read/write ADRV910X device memory, internal RAM capture/drive.
*
* ADRV910X API Version: $ADI_ADRV910X_API_VERSION$
*/

/**
* Copyright 2022 Analog Devices Inc.
* Released under the ADRV910X API license, for more information
* see the "LICENSE.txt" file in this zip file.
*/

#ifndef _ADI_ADRV910X_INTERNAL_UTILITIES_H_
#define _ADI_ADRV910X_INTERNAL_UTILITIES_H_

#include "adi_adrv910x_internal_utilities_types.h"

#ifdef __cplusplus
extern "C" {
#endif
    
/**
* \brief Sets the RAM drive and capture configurations.
*
* \pre This function can be called only after ARM is initialized
*
* \param[in] adrv910x               Context variable - Pointer to the ADRV910X device data structure
* \param[in] ramDriveCaptureConfig  Desired RAM drive and capture configuration
* \param[in] channel                The channel of the specified port for which to configure the RAM capture
* \param[in] port                   The port that the channel refers to
*
* \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
*/
int32_t adi_adrv910x_internal_utilities_RamDriveCapture_Configure(adi_adrv910x_Device_t *adrv910x, 
                                                                  adi_adrv910x_RamDriveCaptureConfig_t *ramDriveCaptureConfig, 
                                                                  adi_common_ChannelNumber_e channel,
                                                                  adi_common_Port_e port);

/**
* \brief Sets the RAM drive and capture start mailbox command.
*
* \pre This function can be called only after ARM is initialized
*
* \param[in] adrv910x               Context variable - Pointer to the ADRV910X device data structure
* \param[in] channel                The channel of the specified port for which to configure and start the RAM capture
* \param[in] port                   The port that the channel refers to
* \param[in] start                  Whether to start (true) or stop (false) the desired RAM drive/capture configuratio
*
* \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
*/
int32_t adi_adrv910x_internal_utilities_RamDriveCapture_Start(adi_adrv910x_Device_t *adrv910x, 
                                                              adi_common_ChannelNumber_e channel,
                                                              adi_common_Port_e port,
		                                                      bool start);

/**
* \brief Read valid memory locations from the ADRV910X device
*
* Calling function must ensure that the memory region requested is within valid memory range
*
* \pre This function is used for only debug/Engineering purpose
*
* \param[in]  adrv910x              Context variable - Pointer to the ADRV910X device data structure
* \param[in]  address				The 32bit ARM address to read from.
* \param[out] returnData			Byte(uint8_t) array containing the data read from the ARM memory.
* \param[in]  byteCount				Number of bytes in the returnData array.
* \param[in]  autoIncrement			A boolean flag to enable or disable auto-increment of ARM register address
* \param[in]  PS                    Processor system selection, ADI_PS1 or ADI_PS2
*
* \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
*/
int32_t adi_adrv910x_internal_utilities_DeviceMemory_Read(adi_adrv910x_Device_t *adrv910x, 
                                                          uint32_t address, 
                                                          uint8_t returnData[], 
                                                          uint32_t byteCount, 
                                                          uint8_t autoIncrement,
		                                                  adi_common_Processor_Subsystem_e PS);

/**
* \brief Write data in valid memory locations of the ADRV910X device
*
* Calling function must ensure that the memory region requested is within valid memory range
*
* \pre This function is used for only debug/Engineering purpose
*
*
* \param[in] adrv910x               Context variable - Pointer to the ADRV910X device data structure
* \param[in] address                    The 32bit ARM address to write.
* \param[in] returnData                 Byte array (uint8_t) containing data to be written to ARM memory
* \param[in] byteCount                  Number of bytes in the returnData array.
* \param[in] PS                     Processor system selection, ADI_PS1 or ADI_PS2
*
* \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
*/
int32_t adi_adrv910x_internal_utilities_DeviceMemory_Write(adi_adrv910x_Device_t *adrv910x, 
                                                           uint32_t address, 
                                                           const uint8_t data[], 
                                                           uint32_t byteCount,
		                                                   adi_common_Processor_Subsystem_e PS);

                                                           /**
* \brief Enable JTAG interface for PS1
*
* \param[in] adrv910x               Context variable - Pointer to the ADRV910X device data structure
*
* \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
*/
int32_t adi_adrv910x_internal_utilities_ConfigJtag_ps1(adi_adrv910x_Device_t *adrv910x);

/**
* \brief Enable the receiver SSI (CSSI or LSSI) interface for the receiver path
*
* \param[in] adrv910x      Context variable - Pointer to the ADRV910x device data structure
* \param[in] channel       The channel of the specified port for which to enable the Rx SSI interface
* \param[in] enableIlb     For the selected channel, True:Enable SSI interface for ILB; False:Disable RX SSI interface
* \param[in] enableElb     For the selected channel, True:Enable SSI interface for ELB; False:Disable RX SSI interface
*
* \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
*/
 int32_t adi_ADRV910X_internal_utilities_Firmware_Debug_Rx_Ssi_Enable(adi_adrv910x_Device_t *adrv910x,
		                                                            adi_common_ChannelNumber_e channel,
		                                                            bool enableIlb,
		                                                            bool enableElb);

 /**
 * \brief Configure GPIO pins as observation ports for the internal ADRV910X control out signals
 *
 * \param[in] adrv910x      Context variable - Pointer to the ADRV910X device data structure
 * \param[in] rxDataPathSel The Rx datapath configuration port(Rx/ORx/ILB/ELB) that the channel refers to 
 * \param[in] channel       The channel of the specified port for which to configure the Rx data path
 * \param[in] loType        The LO type for the specified channel for which to configure to LO type:ON/OFFSET LO
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
 int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Rx_Datapath_Configure(adi_adrv910x_Device_t *adrv910x,
                                                                              adi_common_Port_e rxDataPathSel,
                                                                              adi_common_ChannelNumber_e channel,
                                                                              adi_adrv910x_LoType_e loType);

 /**
 * \brief Configure to send a calibration tone into the LB mixer for ILB.
 *
 * \param[in] adrv910x                       Context variable - Pointer to the ADRV910X device data structure
 * \param[in] ilbCalToneStatus               Enumeration to select desired calibration tone attenuation value 
 * \param[in] pllAtten                       Enumeration to select desired PLL attenuation value 
 * \param[in] calToneSwitchAtten             Enumeration to disable/enable/update calibration tone frequency 
 * \param[in] calibrationToneFrequency_Hz    Desired calibration tone frequency to send for the given channel in Hz 
 * \param[in] channel                        The channel of the specified port for which to configure the calibration tone
 * \param[in] enableLo                       For the selected channel, True:Enable RF LO; False:Disable RF LO
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
 int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Ilb_Calibration_Tone_Configure(adi_adrv910x_Device_t *adrv910x,
                                                                                       adi_adrv910x_IlbCalToneStatusSel_e ilbCalToneStatus,
                                                                                       adi_adrv910x_PllAtten_e pllAtten,
                                                                                       adi_adrv910x_CalToneSwitchAtten_e calToneSwitchAtten,
                                                                                       int64_t calibrationToneFrequency_Hz,
                                                                                       adi_common_ChannelNumber_e channel,
                                                                                       bool enableLo);

 /**
 * \brief Configure to access a generic internal debug firmware function.
 *
 * \param[in] adrv910x               Context variable - Pointer to the ADRV910X device data structure
 * \param[in] channel                The channel of the specified port
 * \param[in] port                   The port that the channel refers to
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
 int32_t adi_adrv910x_internal_utilities_Firmware_Debug_Generic_Configure(adi_adrv910x_Device_t *adrv910x,
                                                                          adi_common_ChannelNumber_e channel,
                                                                          adi_common_Port_e port);
	
	
/**
 * \brief Set the part number of the ADRV910X variant device for emulation
 *
 * \note Message type: \ref timing_direct "Direct register access"
 *
 * \param[in]  adrv910x         Context variable - Pointer to the ADRV910X device data structure
 * \param[in]  partNumber       The emulated ADRV910X part number
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_internal_utilities_EmulatedPartNumber_Set(adi_adrv910x_Device_t *adrv910x, adi_adrv910x_PartNumber_e partNumber);
    
/**
 * \brief Reads back the emaulated part number for the ADRV910X variant device
 *
 * \note Message type: \ref timing_direct "Direct register access"
 *
 * \param[in]  adrv910x         Context variable - Pointer to the ADRV910X device data structure
 * \param[out] partNumber       Return value of the emulated ADRV910X part number
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_internal_utilities_EmulatedPartNumber_Get(adi_adrv910x_Device_t *adrv910x, adi_adrv910x_PartNumber_e *partNumber);
    
/**
 * \brief Causes a segmentation fault
 *
 * \param[in]  adrv910x         Context variable - Pointer to the ADRV910X device data structure
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_internal_utilities_TriggerSegFault(adi_adrv910x_Device_t *adrv910x);
	
/**
 * \brief Get information about DPD operation and power at some points on the data path
 *
 * \note Message type: \ref timing_mailbox "Mailbox command"
 *
 * \pre Channel state is #ADI_ADRV910X_CHANNEL_CALIBRATED or #ADI_ADRV910X_CHANNEL_PRIMED or #ADI_ADRV910X_CHANNEL_RF_ENABLED
 *
 * \param[in]  adrv910x		Context variable - Pointer to the ADRV910X device settings data structure
 * \param[in]  channel      The channel of interest
 * \param[out] dpdChannelStatus	The latest DPD operational status
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
	int32_t adi_adrv910x_internal_utilities_dpd_channel_Status_Get(adi_adrv910x_Device_t* adrv910x, adi_common_ChannelNumber_e channel, adrv910x_internal_DpdChannelStatus_t* dpdChannelStatus);

#ifdef __cplusplus
}
#endif

#endif /* _ADI_ADRV910X_INTERNAL_UTILITIES_H_ */