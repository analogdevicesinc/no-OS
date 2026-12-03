/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
 * \file
 * \brief Contains ADRV910X System Debug utility function implementations
 *
 * Copyright (c) 2026 Analog Devices, Inc. All Rights Reserved.
 * This software is proprietary to Analog Devices, Inc. and its licensors.
 * Released under the ADRV910X API license.
 * For more information, see the "LICENSE.txt" file.
 */

#include "adi_adrv910x_utilities.h"
#include "adi_adrv910x.h"
#include "adi_adrv910x_arm.h"
#include "adi_adrv910x_common.h"
#include "adi_adrv910x_stream.h"
#include "adi_adrv910x_radio.h"
#include "adi_adrv910x_error.h"
#include "adi_adrv910x_user.h"
#include "adi_common_log.h"
#include "adrv910x_reg_addr_macros.h"
#include "adrv910x_bf_hal.h"

#ifndef __KERNEL__

#ifdef NEVIS_PS2

/* PS2 as host: there is no file system, the images are read from the QSPI flash boot catalog */
int32_t adi_adrv910x_Utilities_ArmImage_Load(adi_adrv910x_Device_t *device,
                                              const char *armImagePath,
                                              adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode)
{
    ADI_ENTRY_EXPECT(device);
    (void)armImagePath;

    ADI_EXPECT(adi_adrv910x_arm_Image_Write, device, 0, NULL, 0, spiWriteMode, ADI_PS1);

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_Utilities_StreamImage_Load(adi_adrv910x_Device_t *device,
                                                 const char *streamImagePath,
                                                 adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode)
{
    ADI_ENTRY_EXPECT(device);
    (void)streamImagePath;

    ADI_EXPECT(adi_adrv910x_Stream_Image_Write, device, 0, NULL, 0, spiWriteMode);

    ADI_API_RETURN(device);
}

#else

#include <stdio.h>

int32_t adi_adrv910x_Utilities_ArmImage_Load(adi_adrv910x_Device_t *device,
                                              const char *armImagePath,
                                              adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode)
{
    int32_t  recoveryAction = ADI_COMMON_ACT_NO_ACTION;
    FILE    *fp = NULL;
    uint32_t byteOffset = 0;
    size_t   bytesRead = 0;
    uint8_t  chunkBuffer[ADI_ADRV910X_IMAGE_LOAD_CHUNK_SIZE_BYTES];

    ADI_ENTRY_EXPECT(device);
    ADI_NULL_PTR_RETURN(&device->common, armImagePath);
    ADI_RANGE_CHECK(device, spiWriteMode,
                    ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STANDARD_BYTES_4,
                    ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STREAMING_BYTES_1);

    fp = fopen(armImagePath, "rb");
    if (fp == NULL)
    {
        ADI_ERROR_REPORT(&device->common,
                         ADI_COMMON_ERRSRC_API,
                         ADI_COMMON_ERR_INV_PARAM,
                         ADI_COMMON_ACT_ERR_CHECK_PARAM,
                         armImagePath,
                         "Fatal error while opening ARM binary file");
        ADI_ERROR_RETURN(device->common.error.newAction);
    }

    while ((bytesRead = fread(chunkBuffer, 1, ADI_ADRV910X_IMAGE_LOAD_CHUNK_SIZE_BYTES, fp)) > 0)
    {
        if ((byteOffset + bytesRead) > ADI_ADRV910X_ARM_BINARY_IMAGE_FILE_SIZE_BYTES)
        {
            (void)fclose(fp);
            ADI_ERROR_REPORT(&device->common,
                             ADI_COMMON_ERRSRC_API,
                             ADI_COMMON_ERR_INV_PARAM,
                             ADI_COMMON_ACT_ERR_CHECK_PARAM,
                             armImagePath,
                             "ARM binary file is larger than ARM program memory");
            ADI_ERROR_RETURN(device->common.error.newAction);
        }

        recoveryAction = adi_adrv910x_arm_Image_Write(device,
                                                       byteOffset,
                                                       chunkBuffer,
                                                       (uint32_t)bytesRead,
                                                       spiWriteMode,
                                                       ADI_PS1);
        ADI_ERROR_CLOSE_RETURN(recoveryAction, fp);
        byteOffset += (uint32_t)bytesRead;
    }

    if (ferror(fp))
    {
        (void)fclose(fp);
        ADI_ERROR_REPORT(&device->common,
                         ADI_COMMON_ERRSRC_API,
                         ADI_COMMON_ERR_API_FAIL,
                         ADI_COMMON_ACT_ERR_CHECK_PARAM,
                         armImagePath,
                         "Fatal error while reading ARM binary file");
        ADI_ERROR_RETURN(device->common.error.newAction);
    }

    (void)fclose(fp);

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_Utilities_StreamImage_Load(adi_adrv910x_Device_t *device,
                                                 const char *streamImagePath,
                                                 adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode)
{
    int32_t  recoveryAction = ADI_COMMON_ACT_NO_ACTION;
    FILE    *fp = NULL;
    uint32_t byteOffset = 0;
    size_t   bytesRead = 0;
    uint8_t  chunkBuffer[ADI_ADRV910X_IMAGE_LOAD_CHUNK_SIZE_BYTES];

    ADI_ENTRY_EXPECT(device);
    ADI_NULL_PTR_RETURN(&device->common, streamImagePath);
    ADI_RANGE_CHECK(device, spiWriteMode,
                    ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STANDARD_BYTES_4,
                    ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STREAMING_BYTES_1);

    fp = fopen(streamImagePath, "rb");
    if (fp == NULL)
    {
        ADI_ERROR_REPORT(&device->common,
                         ADI_COMMON_ERRSRC_API,
                         ADI_COMMON_ERR_INV_PARAM,
                         ADI_COMMON_ACT_ERR_CHECK_PARAM,
                         streamImagePath,
                         "Fatal error while opening stream binary file");
        ADI_ERROR_RETURN(device->common.error.newAction);
    }

    while ((bytesRead = fread(chunkBuffer, 1, ADI_ADRV910X_IMAGE_LOAD_CHUNK_SIZE_BYTES, fp)) > 0)
    {
        recoveryAction = adi_adrv910x_Stream_Image_Write(device,
                                                          byteOffset,
                                                          chunkBuffer,
                                                          (uint32_t)bytesRead,
                                                          spiWriteMode);
        ADI_ERROR_CLOSE_RETURN(recoveryAction, fp);
        byteOffset += (uint32_t)bytesRead;
    }

    if (ferror(fp))
    {
        (void)fclose(fp);
        ADI_ERROR_REPORT(&device->common,
                         ADI_COMMON_ERRSRC_API,
                         ADI_COMMON_ERR_API_FAIL,
                         ADI_COMMON_ACT_ERR_CHECK_PARAM,
                         streamImagePath,
                         "Fatal error while reading stream binary file");
        ADI_ERROR_RETURN(device->common.error.newAction);
    }

    (void)fclose(fp);

    ADI_API_RETURN(device);
}

#endif /* NEVIS_PS2 */

int32_t adi_adrv910x_Utilities_SystemDebugPreCalibrate(adi_adrv910x_Device_t *device,
                                                       deviceProfile_t *profile,
                                                       const adi_adrv910x_Profiles_t *armProfiles,
                                                       const pfirBuffer_t *pfirBuffer,
                                                       const char *streamImagePath,
                                                       const char *armImagePath,
                                                       uint8_t channelMask)
{
    uint32_t i = 0;
    bool hwCheckFailed = false;
    adi_adrv910x_DeviceClockDivisor_e deviceClockDivisor = ADI_ADRV910X_DEVICECLOCKDIVISOR_2;
    adi_common_ApiVersion_t apiVersion = { 0, 0, 0 };
    adi_adrv910x_StreamVersion_t streamVersion = { 0, 0, 0, 0 };
    adi_adrv910x_ArmVersion_t armVersion = { 0, 0, 0, ADI_ADRV910X_ARMBUILD_RELEASE };
    adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode = ADI_ADRV910X_ARM_SINGLE_SPI_WRITE_MODE_STANDARD_BYTES_4;
#ifdef NEVIS_PS2
    adi_adrv910x_PartNumber_e partNumber = ADI_ADRV910X_PART_NUMBER_UNKNOWN;
#else
    adi_adrv910x_SpiSettings_t spiSettings = {
        .msbFirst = 1,
        .enSpiStreaming = 0,
        .autoIncAddrUp = 1,
        .fourWireMode = 1,
        .cmosPadDrvStrength = ADI_ADRV910X_CMOSPAD_DRV_STRONG
    };
#endif /* NEVIS_PS2 */

    ADI_ENTRY_EXPECT(device);
    ADI_NULL_PTR_RETURN(&device->common, profile);
    ADI_NULL_PTR_RETURN(&device->common, armProfiles);
    ADI_NULL_PTR_RETURN(&device->common, pfirBuffer);
#ifdef NEVIS_PS2
    /* Images come from the QSPI flash boot catalog on PS2 */
    (void)streamImagePath;
    (void)armImagePath;
#else
    ADI_NULL_PTR_RETURN(&device->common, streamImagePath);
    ADI_NULL_PTR_RETURN(&device->common, armImagePath);
#endif /* NEVIS_PS2 */

    /* Pick the smallest divisor that brings the device clock output within the max limit */
    for (i = ADI_ADRV910X_DEVICECLOCKDIVISOR_2; i <= ADI_ADRV910X_DEVICECLOCKDIVISOR_64; i++)
    {
        if (((profile->devClock_Hz / 1000U) >> i) <= ADI_ADRV910X_DEVICE_CLOCK_OUT_MAX_KHZ)
        {
            deviceClockDivisor = (adi_adrv910x_DeviceClockDivisor_e)i;
            break;
        }
    }

    ADI_LOG_INFO(&device->common, "*** ADRV910X Pre-Calibrate System Debugging Started ***");

    /* Step 1: Hardware Reset */
    ADI_LOG_INFO(&device->common, "--> . Hardware Reset");
#ifdef NEVIS_PS2
    ADI_LOG_INFO(&device->common, "      SKIPPED - not available when PS2 is the host");
#else
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_HwReset(device), "Failed to reset device");
    ADI_LOG_INFO(&device->common, "      OK");
#endif /* NEVIS_PS2 */

    /* Step 2: API Version */
    ADI_LOG_INFO(&device->common, "--> . API Version");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_apiVersion_get(device, &apiVersion), "Error fetching API Version");
    ADI_LOG_INFO(&device->common, "      OK - API Version = %u.%u.%u",
                 (unsigned)apiVersion.major, (unsigned)apiVersion.minor, (unsigned)apiVersion.patch);

    /* Step 3: Configure SPI */
    ADI_LOG_INFO(&device->common, "--> . Configure SPI");
#ifdef NEVIS_PS2
    ADI_LOG_INFO(&device->common, "      SKIPPED - PS2 accesses PS1 through the internal bridge");
#else
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_HwClose(device), "Problem closing HW");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_HwOpen(device, &spiSettings), "Problem opening HW");
    ADI_LOG_INFO(&device->common, "      OK");
#endif /* NEVIS_PS2 */

    /* Step 4: Check SPI (PS2: check register access over the PS1 bridge) */
#ifdef NEVIS_PS2
    ADI_LOG_INFO(&device->common, "--> . Check PS1 Register Access");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_PartNumber_Get(device, &partNumber), "Part number read failed");
    ADI_LOG_INFO(&device->common, "      OK - Part Number = 0x%04X", (unsigned)partNumber);
#else
    ADI_LOG_INFO(&device->common, "--> . Check SPI");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_spi_Verify(device), "SPI Verify failed");
    ADI_LOG_INFO(&device->common, "      OK");
#endif /* NEVIS_PS2 */

    /* Step 5: Check Power Supplies */
    ADI_LOG_INFO(&device->common, "--> . Check Power Supplies");
    {
        uint8_t gpDigLdoValue = 0;
        uint8_t digLdoValue = 0;

        ADI_ADRV910X_SYSDBG_CHECK(device, adi_bf_hal_Register_Read(device, ADRV910X_SYSDBG_REG_ANA_GP_DIG_LDO, &gpDigLdoValue),
                                  "Failed to read monitor_ana_gp_dig_ldo (0x0110)");
        ADI_ADRV910X_SYSDBG_CHECK(device, adi_bf_hal_Register_Read(device, ADRV910X_SYSDBG_REG_ANA_DIG_LDO, &digLdoValue),
                                  "Failed to read monitor_ana_dig_ldo (0x010F)");

        ADI_LOG_INFO(&device->common, "      ana_gp_dig_ldo(0x0110)=0x%02X, ana_dig_ldo(0x010F)=0x%02X",
                     (unsigned)gpDigLdoValue, (unsigned)digLdoValue);

        if (((gpDigLdoValue & ADRV910X_SYSDBG_ANA_GP_DIG_LDO_PD_MASK) == 0) &&
            ((digLdoValue & ADRV910X_SYSDBG_ANA_DIG_LDO_BYPASS_MASK) == 0))
        {
            ADI_LOG_INFO(&device->common, "      OK - LDOs are powered on (pd=0, bypass=0)");
        }
        else
        {
            ADI_LOG_ERROR(&device->common, "      NOK - LDO issue detected. Check power supply connections.");
            hwCheckFailed = true;
        }
    }

    /* Step 6: Init Analog */
    ADI_LOG_INFO(&device->common, "--> . Check Analog Init");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_InitAnalog(device, profile, deviceClockDivisor), "Problem Init Analog");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 7: Enable AHB SPI Bridge */
    ADI_LOG_INFO(&device->common, "--> . Check AhbSpiBridge_Enable");
#ifdef NEVIS_PS2
    ADI_LOG_INFO(&device->common, "      SKIPPED - not needed when PS2 is the host");
#else
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_AhbSpiBridge_Enable(device), "Problem AhbSpiBridge Enable");
    ADI_LOG_INFO(&device->common, "      OK");
#endif /* NEVIS_PS2 */

    /* Step 8: Load Stream Processor Image (PS2: from the flash boot catalog) */
    ADI_LOG_INFO(&device->common, "--> . Load Stream Processor Image");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_Utilities_StreamImage_Load(device, streamImagePath, spiWriteMode),
                              "Stream Processor Image Load Error. Check Dev_Clk, SPI and Power Supply.");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 9: Verify Stream Processor Image Load */
    ADI_LOG_INFO(&device->common, "--> . Verify Stream Processor Image Load");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_Stream_Version(device, &streamVersion),
                              "Stream Processor Image not loaded correctly. Check Dev_Clk, SPI and Power Supply.");
    ADI_LOG_INFO(&device->common, "      OK - Version = %u.%u.%u.%u",
                 (unsigned)streamVersion.majorVer, (unsigned)streamVersion.minorVer,
                 (unsigned)streamVersion.maintVer, (unsigned)streamVersion.buildVer);

    /* Step 10: Load ARM Image (PS2: PS1 image from the flash boot catalog) */
    ADI_LOG_INFO(&device->common, "--> . Load ARM Image");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_Utilities_ArmImage_Load(device, armImagePath, spiWriteMode),
                              "ARM Image Load Error. Check Dev_Clk, SPI and Power Supply.");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 11: Write ARM Profile */
    ADI_LOG_INFO(&device->common, "--> . Write ARM Profile");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_Profile_Write(device, armProfiles, ADI_PS1), "ARM Profile Write Error");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 12: Write PFIR Profiles */
    ADI_LOG_INFO(&device->common, "--> . Write PFIR Profiles");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_PfirProfiles_Write(device, pfirBuffer), "ARM PFIR Profiles Write Error");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 13: Start ARM */
    ADI_LOG_INFO(&device->common, "--> . Start ARM");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_Start(device, ADI_PS1), "ARM Start Error");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 14: System Program */
    ADI_LOG_INFO(&device->common, "--> . ARM System Program");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_System_Program(device, channelMask), "ARM System Program Error");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 15: Verify ARM Image Load */
    ADI_LOG_INFO(&device->common, "--> . Verify ARM Image Load");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_StartStatus_Check(device, ADI_ADRV910X_SYSDBG_ARM_START_TIMEOUT_US),
                              "ARM Start Status Check Error");
    ADI_LOG_INFO(&device->common, "      OK");

    /* Step 16: ARM Version Check */
    ADI_LOG_INFO(&device->common, "--> . Read ARM Version");
    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_arm_Version(device, &armVersion), "Failed to read ARM version");
    ADI_LOG_INFO(&device->common, "      OK - ARM FW Version = %u.%u.%u",
                 (unsigned)armVersion.majorVer, (unsigned)armVersion.minorVer, (unsigned)armVersion.buildVer);

    /* Step 17: Check Dev_Clk */
    ADI_LOG_INFO(&device->common, "--> . Check Dev_Clk");
    {
        uint8_t clkPllLdoByte1 = 0;
        uint8_t clkPllLdoByte2 = 0;

        ADI_ADRV910X_SYSDBG_CHECK(device, adi_bf_hal_Register_Read(device, ADRV910X_SYSDBG_REG_CLK_PLL_VCO_LDO_BYTE1, &clkPllLdoByte1),
                                  "Failed to read clk_pll_vco_ldo_byte1 (0x184A)");
        ADI_ADRV910X_SYSDBG_CHECK(device, adi_bf_hal_Register_Read(device, ADRV910X_SYSDBG_REG_CLK_PLL_VCO_LDO_BYTE2, &clkPllLdoByte2),
                                  "Failed to read clk_pll_vco_ldo_byte2 (0x184B)");

        ADI_LOG_INFO(&device->common, "      clk_pll_vco_ldo_byte1(0x184A)=0x%02X, clk_pll_vco_ldo_byte2(0x184B)=0x%02X",
                     (unsigned)clkPllLdoByte1, (unsigned)clkPllLdoByte2);

        if (((clkPllLdoByte1 & ADRV910X_SYSDBG_CLK_PLL_VCO_LDO_ACTIVE_MASK) != 0) ||
            ((clkPllLdoByte2 & ADRV910X_SYSDBG_CLK_PLL_VCO_LDO_ACTIVE_MASK) != 0))
        {
            ADI_LOG_INFO(&device->common, "      OK - Clock PLL VCO LDO active");
        }
        else
        {
            ADI_LOG_ERROR(&device->common, "      NOK - Clock PLL VCO LDO not active. Check if device clock is connected correctly.");
            hwCheckFailed = true;
        }
    }

    if (hwCheckFailed)
    {
        ADI_ADRV910X_SYSDBG_FAIL(device, "Pre-Calibrate System Debugging completed with hardware check failures");
    }

    ADI_LOG_INFO(&device->common, "*** ADRV910X Pre-Calibrate System Debugging Completed ***");

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_Utilities_SystemDebugPostCalibrate(adi_adrv910x_Device_t *device,
                                                        const deviceProfile_t *profile)
{
    static const adi_common_Port_e ports[] = { ADI_RX, ADI_RX, ADI_TX, ADI_TX };
    static const adi_common_ChannelNumber_e channels[] = { ADI_CHANNEL_1, ADI_CHANNEL_2, ADI_CHANNEL_1, ADI_CHANNEL_2 };
    static const uint32_t chanMasks[] = { ADI_ADRV910X_RX1, ADI_ADRV910X_RXNB, ADI_ADRV910X_TX1, ADI_ADRV910X_TXNB };
    static const char *const channelNames[] = { "Rx1 (WB)", "Rx2 (NB)", "Tx1 (WB)", "Tx2 (NB)" };
    static const adi_adrv910x_Pll_e pllIds[] = { ADI_ADRV910X_PLL_LO1, ADI_ADRV910X_PLL_LO2 };
    uint32_t i = 0;
    uint8_t port_index = 0;
    uint8_t chan_index = 0;
    bool channelEnabled = false;
    bool channelNotReady = false;
    bool intPllUsed[NUM_LOS] = { false, false };        /* [0] = internal LO1, [1] = internal LO2 */
    bool extVcoPllUsed[NUM_EXT_LOS] = { false, false }; /* [0] = external LO1, [1] = external LO2 in external VCO mode */
    bool pllUnlocked = false;
    adi_adrv910x_RadioState_t radioState = { 0 };

    ADI_ENTRY_EXPECT(device);
    ADI_NULL_PTR_RETURN(&device->common, profile);

    ADI_LOG_INFO(&device->common, "*** ADRV910X Post-Calibrate System Debugging Started ***");

    ADI_LOG_INFO(&device->common, "--> . Check RF PLLs");

    ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_Radio_State_Get(device, &radioState), "Error fetching radio state");

    ADI_LOG_INFO(&device->common, "--> . Profile chanConfig = 0x%X", (unsigned)profile->chanConfig);

    /* Check each of the four channels Rx1 (WB), Rx2 (NB), Tx1 (WB), Tx2 (NB).
     * Entry i of ports[], channels[], chanMasks[] and channelNames[] describes the same channel.
     *   1. Skip the channel if its bit is not set in profile->chanConfig
     *      (for example chanConfig = 0x8A enables RxNb and TxNb, so only Rx2 and Tx2 are checked)
     *   2. Read the channel state from radioState (port/channel enums converted to array indexes)
     *   3. Record the PLL this channel uses (rxConfig/txConfig LoSelect):
     *      LO1/LO2 internal               -> internal RF PLL LO1/LO2
     *      LO1/LO2 external, external VCO -> external PLL LO1/LO2
     *      LO1/LO2 external, external LO  -> no on-chip PLL, nothing to check
     *   4. CALIBRATED            -> prime the channel so its PLL is running
     *      PRIMED or RF_ENABLED  -> already running, accepted as-is
     *      any other state       -> enabled in the profile but not calibrated: NOK
     * After the loop the check fails if no channel is enabled or any enabled channel is not calibrated. */
    for (i = 0; i < (sizeof(ports) / sizeof(ports[0])); i++)
    {
        adi_adrv910x_ChannelState_e state = ADI_ADRV910X_CHANNEL_STANDBY;
        LoId_e loSelect = LO_ID_LO1;

        /* Step 1: channel not used by this profile */
        if ((profile->chanConfig & chanMasks[i]) == 0)
        {
            continue;
        }
        channelEnabled = true;

        /* Step 2: current state of this channel */
        adi_common_port_to_index(ports[i], &port_index);
        adi_common_channel_to_index(channels[i], &chan_index);
        state = radioState.channelStates[port_index][chan_index];

        /* Step 3: PLL used by this channel */
        loSelect = (ports[i] == ADI_RX) ? profile->rxConfig[chan_index].LoSelect : profile->txConfig[chan_index].LoSelect;
        if (IS_INT_LO_ID(loSelect))
        {
            intPllUsed[loSelect - LO_ID_LO1] = true;
            ADI_LOG_INFO(&device->common, "      %s uses internal LO%u", channelNames[i], (unsigned)(loSelect - LO_ID_LO1 + 1));
        }
        else if (IS_EXT_LO_ID(loSelect))
        {
            uint8_t extIndex = (uint8_t)(loSelect - LO_ID_LO1_EXT);
            if (profile->loConfig[extIndex].extLoMode == LOGEN_EXTERNAL_VCO_IN)
            {
                extVcoPllUsed[extIndex] = true;
                ADI_LOG_INFO(&device->common, "      %s uses external VCO on LO%u", channelNames[i], (unsigned)(extIndex + 1));
            }
            else
            {
                ADI_LOG_INFO(&device->common, "      %s uses external LO input on LO%u, no on-chip PLL to check",
                             channelNames[i], (unsigned)(extIndex + 1));
            }
        }
        else
        {
            ADI_LOG_ERROR(&device->common, "      NOK - %s has an invalid LoSelect (%u)", channelNames[i], (unsigned)loSelect);
            channelNotReady = true;
        }

        /* Step 4: prime, accept or report */
        if (state == ADI_ADRV910X_CHANNEL_CALIBRATED)
        {
            if (adi_adrv910x_Radio_Channel_Prime(device, ports[i], channels[i], true) < ADI_COMMON_ACT_NO_ACTION)
            {
                ADI_LOG_ERROR(&device->common, "      NOK - Can't prime %s channel", channelNames[i]);
                ADI_ERROR_RETURN(device->common.error.newAction);
            }
            ADI_LOG_INFO(&device->common, "      OK - %s: CALIBRATED -> PRIMED", channelNames[i]);
        }
        else if ((state == ADI_ADRV910X_CHANNEL_PRIMED) || (state == ADI_ADRV910X_CHANNEL_RF_ENABLED))
        {
            ADI_LOG_INFO(&device->common, "      OK - %s: already %s", channelNames[i],
                         (state == ADI_ADRV910X_CHANNEL_PRIMED) ? "PRIMED" : "RF_ENABLED");
        }
        else
        {
            ADI_LOG_ERROR(&device->common, "      NOK - %s is enabled in the profile but not calibrated (state=%u)",
                          channelNames[i], (unsigned)state);
            channelNotReady = true;
        }
    }

    if (!channelEnabled)
    {
        ADI_ADRV910X_SYSDBG_FAIL(device, "No Rx1, RxNb, Tx1 or TxNb channel enabled in profile chanConfig");
    }

    if (channelNotReady)
    {
        ADI_ADRV910X_SYSDBG_FAIL(device, "Channels enabled in the profile are not calibrated");
    }

    /* Read and check only the PLLs used by the enabled channels (recorded in Step 3) */
    for (i = 0; i < NUM_LOS; i++)
    {
        if (intPllUsed[i])
        {
            bool pllLocked = false;

            ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_Radio_PllStatus_Get(device, pllIds[i], &pllLocked),
                                      "Error fetching internal RF PLL lock status");
            if (pllLocked)
            {
                ADI_LOG_INFO(&device->common, "      OK - Internal RF PLL LO%u locked", (unsigned)(i + 1));
            }
            else
            {
                ADI_LOG_ERROR(&device->common, "      NOK - Internal RF PLL LO%u is used but not locked", (unsigned)(i + 1));
                pllUnlocked = true;
            }
        }

        if (extVcoPllUsed[i])
        {
            adi_adrv910x_ExtPll_t extPllStatus = { 0 };

            ADI_ADRV910X_SYSDBG_CHECK(device, adi_adrv910x_Radio_ExtPll_Status_Get(device, pllIds[i], &extPllStatus),
                                      "Error fetching external VCO PLL lock status");
            if (extPllStatus.pllLocked)
            {
                ADI_LOG_INFO(&device->common, "      OK - External VCO PLL LO%u locked (coarseDac=%u)",
                             (unsigned)(i + 1), (unsigned)extPllStatus.coarseDacCode);
            }
            else
            {
                ADI_LOG_ERROR(&device->common, "      NOK - External VCO PLL LO%u is used but not locked (coarseDac=%u)",
                              (unsigned)(i + 1), (unsigned)extPllStatus.coarseDacCode);
                pllUnlocked = true;
            }
        }
    }

    if (pllUnlocked)
    {
        ADI_ADRV910X_SYSDBG_FAIL(device, "PLLs used by the enabled channels are not locked");
    }
    else if (intPllUsed[0] || intPllUsed[1] || extVcoPllUsed[0] || extVcoPllUsed[1])
    {
        ADI_LOG_INFO(&device->common, "      OK - All PLLs used by the enabled channels are locked");
    }
    else
    {
        ADI_LOG_INFO(&device->common, "      OK - All enabled channels use an external LO input, no PLL to check");
    }

    ADI_LOG_INFO(&device->common, "*** ADRV910X Post-Calibrate System Debugging Completed ***");

    ADI_API_RETURN(device);
}

#endif /* !__KERNEL__ */
