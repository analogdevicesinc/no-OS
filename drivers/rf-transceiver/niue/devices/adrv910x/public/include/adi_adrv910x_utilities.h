/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
 * \file
 * \brief Contains ADRV910X System Debug utility function prototypes
 *
 * Copyright (c) 2026 Analog Devices, Inc. All Rights Reserved.
 * This software is proprietary to Analog Devices, Inc. and its licensors.
 * Released under the ADRV910X API license.
 * For more information, see the "LICENSE.txt" file.
 */

#ifndef _ADI_ADRV910X_UTILITIES_H_
#define _ADI_ADRV910X_UTILITIES_H_

#include "adi_adrv910x_types.h"
#include "adi_adrv910x_arm_types.h"
#include "adi_adrv910x_stream_types.h"
#include "adi_adrv910x_radio_types.h"
#include "adi_adrv910x_common_types.h"
#include "adi_common_types.h"
#include "device_profile_top_t.h"
#include "device_profile_pfir_buffer_t.h"

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#include <stddef.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define ADI_ADRV910X_ARM_BINARY_IMAGE_FILE_SIZE_BYTES   (576 * 1024)
#define ADI_ADRV910X_IMAGE_LOAD_CHUNK_SIZE_BYTES        (2 * 1024)
#define ADI_ADRV910X_DEVICE_CLOCK_OUT_MAX_KHZ           80000U
#define ADI_ADRV910X_SYSDBG_ARM_START_TIMEOUT_US        5000000U

/* Nevis C0 SPI register map registers checked by the system debug utility */
#define ADRV910X_SYSDBG_REG_ANA_GP_DIG_LDO              0x0110U     /* monitor_ana_gp_dig_ldo */
#define ADRV910X_SYSDBG_ANA_GP_DIG_LDO_PD_MASK          0x40U       /* bit6: dig_ldo_pd */
#define ADRV910X_SYSDBG_REG_ANA_DIG_LDO                 0x010FU     /* monitor_ana_dig_ldo */
#define ADRV910X_SYSDBG_ANA_DIG_LDO_BYPASS_MASK         0x20U       /* bit5: dig_ldo_bypass */
#define ADRV910X_SYSDBG_REG_CLK_PLL_VCO_LDO_BYTE1       0x184AU     /* clk_pll_vco_ldo_byte1 */
#define ADRV910X_SYSDBG_REG_CLK_PLL_VCO_LDO_BYTE2       0x184BU     /* clk_pll_vco_ldo_byte2 */
#define ADRV910X_SYSDBG_CLK_PLL_VCO_LDO_ACTIVE_MASK     0x10U       /* bit4: VCO LDO active */

/* Calls an API function; on error logs a NOK line and returns the recovery action.
 * The called function has already reported the error into device->common.error. */
#define ADI_ADRV910X_SYSDBG_CHECK(devicePtr, call, nokMsg) \
{ \
    int32_t _sysDbgAction = (call); \
    if (_sysDbgAction < ADI_COMMON_ACT_NO_ACTION) \
    { \
        ADI_LOG_ERROR(&(devicePtr)->common, "      NOK - %s", (nokMsg)); \
        return _sysDbgAction; \
    } \
}

/* Logs a NOK line, reports the failure into device->common.error and returns */
#define ADI_ADRV910X_SYSDBG_FAIL(devicePtr, nokMsg) \
{ \
    ADI_LOG_ERROR(&(devicePtr)->common, "      NOK - %s", (nokMsg)); \
    ADI_ERROR_REPORT(&(devicePtr)->common, \
                     ADI_COMMON_ERRSRC_API, \
                     ADI_COMMON_ERR_API_FAIL, \
                     ADI_COMMON_ACT_ERR_RESET_FULL, \
                     NULL, \
                     (nokMsg)); \
    ADI_ERROR_RETURN((devicePtr)->common.error.newAction); \
}

#ifndef __KERNEL__

/**
 * \brief Loads an ARM binary image from file into the ADRV910X ARM program memory
 *
 * This utility function reads an ARM firmware binary from the file system in chunks
 * and writes it to ARM program memory via adi_adrv910x_arm_Image_Write().
 *
 * \note NEVIS_PS2: the PS1 image is loaded from the QSPI flash boot catalog; armImagePath is ignored and may be NULL.
 *
 * \pre This function is called after adi_adrv910x_Initialize and stream image has been loaded
 *
 * \param[in] device        Context variable - Pointer to the ADRV910X device data structure
 * \param[in] armImagePath  Absolute path to the ARM binary image file
 * \param[in] spiWriteMode  Preferred SPI write mode
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_Utilities_ArmImage_Load(adi_adrv910x_Device_t *device,
                                              const char *armImagePath,
                                              adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode);

/**
 * \brief Loads a stream binary image from file into the ADRV910X stream processor memory
 *
 * This utility function reads a stream processor binary from the file system in chunks
 * and writes it to stream processor memory via adi_adrv910x_Stream_Image_Write().
 *
 * \note NEVIS_PS2: the stream image is loaded from the QSPI flash boot catalog; streamImagePath is ignored and may be NULL.
 *
 * \pre This function is called after adi_adrv910x_Initialize and before ARM is loaded
 *
 * \param[in] device           Context variable - Pointer to the ADRV910X device data structure
 * \param[in] streamImagePath  Absolute path to the stream binary image file
 * \param[in] spiWriteMode     Preferred SPI write mode
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_Utilities_StreamImage_Load(adi_adrv910x_Device_t *device,
                                                 const char *streamImagePath,
                                                 adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode);

/**
 * \brief Runs pre-calibration system diagnostics on the ADRV910X device
 *
 * This function performs a sequence of hardware checks to verify the device
 * setup is correct before running init calibrations. It checks:
 *   - SPI communication (read/write verification)
 *   - Power supply status (LDO register checks)
 *   - Stream processor image load and version
 *   - ARM firmware image load, profile write, and boot status
 *   - Device clock status
 * \note Scope: checks the PS1-controlled only. The PS2 processor is not checked.
 * \note Scope: the ARM checks (image load, profile write, start, boot status and version) cover
 *       the PS1 processor (radio firmware) only. The PS2 processor and its firmware are not checked.
 *
 * When built for PS2 as the host (NEVIS_PS2):
 *   - Hardware reset, HW close/open and the AHB SPI bridge enable are skipped (not available on PS2)
 *   - The SPI check is replaced by a part number read over the PS1 bridge
 *   - The stream and ARM images are loaded from the QSPI flash boot catalog; streamImagePath and
 *     armImagePath are ignored and may be NULL
 *
 *
 * \param[in] device            Context variable - Pointer to the ADRV910X device data structure
 * \param[in] profile           Pointer to the device profile for InitAnalog
 * \param[in] armProfiles       Pointer to the ARM profile configuration
 * \param[in] pfirBuffer        Pointer to the PFIR coefficients buffer
 * \param[in] streamImagePath   Absolute path to the stream processor binary image file (ignored on PS2)
 * \param[in] armImagePath      Absolute path to the ARM firmware binary image file (ignored on PS2)
 * \param[in] channelMask       Channel mask for arm_System_Program (Tx | Rx channels)
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_Utilities_SystemDebugPreCalibrate(adi_adrv910x_Device_t *device,
                                                       deviceProfile_t *profile,
                                                       const adi_adrv910x_Profiles_t *armProfiles,
                                                       const pfirBuffer_t *pfirBuffer,
                                                       const char *streamImagePath,
                                                       const char *armImagePath,
                                                       uint8_t channelMask);

/**
 * \brief Runs post-calibration system diagnostics on the ADRV910X device
 *
 * This function verifies RF PLL lock status after init calibrations have completed.
 * Only the Rx1 (WB), RxNb, Tx1 (WB) and TxNb channels enabled in profile->chanConfig are checked:
 * an enabled channel in CALIBRATED state is primed, PRIMED or RF_ENABLED is accepted as-is,
 * and any other state fails the check. It then checks the lock of each LO used by an enabled
 * channel (rxConfig/txConfig LoSelect): internal LO -> internal RF PLL lock, external VCO
 * (loConfig extLoMode) -> external PLL lock, external LO input -> no on-chip PLL, not checked.
 * It fails if no channel is enabled, an enabled channel is not calibrated, or a used PLL is not locked.
 *
 * \note Scope: checks the PS1-controlled RF channels and PLLs only. The PS2 processor is not checked.
 * \note Enabled channels in CALIBRATED state are moved to PRIMED by this function.
 *
 * \pre Device must have completed init calibrations successfully
 * \pre profile must be the same device profile that was used to initialize the device
 *
 * \param[in] device   Context variable - Pointer to the ADRV910X device data structure
 * \param[in] profile  Pointer to the device profile; chanConfig selects the channels to check
 *
 * \returns A code indicating success (ADI_COMMON_ACT_NO_ACTION) or the required action to recover
 */
int32_t adi_adrv910x_Utilities_SystemDebugPostCalibrate(adi_adrv910x_Device_t *device,
                                                        const deviceProfile_t *profile);

#endif /* !__KERNEL__ */

#ifdef __cplusplus
}
#endif

#endif /* _ADI_ADRV910X_UTILITIES_H_ */
