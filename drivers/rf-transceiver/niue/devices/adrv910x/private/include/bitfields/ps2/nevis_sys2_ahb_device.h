/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */

/* ================================================================================
     Created by  :   rmalaqui
     Created on  :   2024 Apr 18, 19:20 EDT

     Project     :   nevis_sys2_ahb
     File        :   nevis_sys2_ahb_device.h
     Description :   C Register Definitions Structures

     !! ADI Confidential !!
       INTERNAL USE ONLY. 
       NOT FOR EXTERNAL DISTRIBUTION.

     Copyright (c) 2024 Analog Devices, Inc.  All Rights Reserved.
     This software is proprietary and confidential to Analog Devices, Inc. and
     its licensors.

     This file was auto-generated. Do not make local changes to this file.

     Auto generation script information:
       Script        : /cad/adi/apps/adi/yoda/220126Exp32/generators/inc/GenHeaders_main.py
       Last modified : 12-Jan-2022
   ================================================================================ */

#ifndef NEVIS_SYS2_AHB_DEVICE_H
#define NEVIS_SYS2_AHB_DEVICE_H

/* pickup integer types */
#if defined(_LANGUAGE_C) || (defined(__GNUC__) && !defined(__ASSEMBLER__))
#include <stdint.h>
#endif /* _LANGUAGE_C */

/* pickup register bitfield and bit masks */
#include "nevis_sys2_ahb_typedefs.h"

#if defined ( __CC_ARM   )
#pragma push
#pragma anon_unions
#endif

#ifndef ADI_NEVIS_MONITOR_REGMAP_CORE_DEVICE_H_
#define ADI_NEVIS_MONITOR_REGMAP_CORE_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_MONITOR_REGMAP_CORE_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_MONITOR_REGMAP_CORE_TypeDef
{
    volatile       uint8_t ADI_SPI_COMMON_INTERFACE_CONFIG_A; /**< 0 Spi_interface_config_A */
    volatile       uint8_t ADI_SPI_COMMON_INTERFACE_CONFIG_B; /**< 1 Spi_interface_config_B */
    volatile       uint8_t ADI_SPI_COMMON_DEVICE_CONFIG;    /**< 2 Device_config */
    volatile       uint8_t ADI_SPI_COMMON_CHIP_TYPE;        /**< 3 Chip_type */
    volatile       uint8_t ADI_SPI_COMMON_PRODUCT_ID_1;     /**< 4 Product_id_1 */
    volatile       uint8_t ADI_SPI_COMMON_CHIP_GRADE;       /**< 5 Chip_grade */
    volatile       uint8_t ADI_SPI_COMMON_RESERVED_0;       /**< 6 Reserved_0 */
    volatile       uint8_t ADI_SPI_COMMON_OFFSET_POINTER_DEVICE_INDEX; /**< 7 Offset_pointer_device_index */
    volatile       uint8_t ADI_SPI_COMMON_DEVICE_INDEX;     /**< 8 Device_index */
    volatile       uint8_t ADI_SPI_COMMON_SCRATCH_PAD;      /**< 9 Scratch_pad */
    volatile       uint8_t ADI_SPI_COMMON_REVISION;         /**< A Spi_revision */
    volatile       uint8_t ADI_SPI_COMMON_VENDOR_ID_0;      /**< B Vendor_id_0 */
    volatile       uint8_t ADI_SPI_COMMON_VENDOR_ID_1;      /**< C Vendor_id_1 */
    volatile       uint8_t ADI_SPI_COMMON_RESERVED_1;       /**< D Reserved_1 */
    volatile       uint8_t ADI_SPI_COMMON_TRANSFER_REG;     /**< E Transfer_reg */
    volatile       uint8_t ADI_SPI_COMMON_DO_OUT_DRV_REG;   /**< F Spi_do_out_drv_reg */
    volatile       uint8_t SPI_SLAVE_REGISTERS_SPI_SLAVE_READ_BLOCKOUT; /**< 10 No description provided */
    volatile       uint8_t SPI_SLAVE_REGISTERS_SPI_SLAVE_READ_BLOCKOUT_EXTEND; /**< 11 No description provided */
    volatile       uint8_t SPI_SLAVE_REGISTERS_SPI_SLAVE_RD_EN_SEL; /**< 12 No description provided */
    volatile       uint8_t SPI_SLAVE_REGISTERS_SPI_SLAVE_ANALOG_INTERFACE_BYPASS; /**< 13 No description provided */
    volatile       uint8_t SPI_SLAVE_REGISTERS_SPI_SLAVE_RMW_MASK; /**< 14 No description provided */
    volatile       uint8_t SPI_SLAVE_REGISTERS_SPI_SLAVE_RMW_READ_DATA_SAVED; /**< 15 No description provided */
    volatile       uint8_t SPI_SLAVE_PAD_CONFIGURATION_REGISTERS_SPI_CSB_PAD_CONFIG; /**< 16 No description provided */
    volatile       uint8_t SPI_SLAVE_PAD_CONFIGURATION_REGISTERS_SPI_CLK_PAD_CONFIG; /**< 17 No description provided */
    volatile       uint8_t SPI_SLAVE_PAD_CONFIGURATION_REGISTERS_SPI_DI_PAD_CONFIG; /**< 18 No description provided */
    volatile       uint8_t SPI_SLAVE_PAD_CONFIGURATION_REGISTERS_SPI_DO_PAD_CONFIG; /**< 19 No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_GEN_FROM_REG;  /**< 1A No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_GEN_FROM_DIG_GPIO; /**< 1B No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_GEN_FROM_ANA_GPIO; /**< 1C No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_GEN_CFG;       /**< 1D No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_CONTROL_0;     /**< 1E No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_CONTROL_1;     /**< 1F No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_STATUS_0;      /**< 20 No description provided */
    volatile       uint8_t MCS_REGISTERS_MCS_CLEAR_0;       /**< 21 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_TOP_CLOCK_CTRL; /**< 22 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_HS_CLK_DIV; /**< 23 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_ADC1_CLOCK_CTRL; /**< 24 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_ADC2_CLOCK_CTRL; /**< 25 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_DAC1_CLOCK_CTRL; /**< 26 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_DAC2_CLOCK_CTRL; /**< 27 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_RX_NB_ADC_CLK_DIV_CFG; /**< 28 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_RX_NB_ADC_CLK_DIV_VALUE; /**< 29 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_RX_NB_ADC_CORE_CLK_DIV_CFG; /**< 2A No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_RX_NB_ADC_CORE_CLK_DIV_VALUE; /**< 2B No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_RX_HP_ADC_CLK_DIV_CFG; /**< 2C No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_RX_HP_ADC_CLK_DIV_VALUE; /**< 2D No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_TX_DAC_CLK_DIV_CFG; /**< 2E No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_TX_DAC_CLK_DIV_VALUE; /**< 2F No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_TX_NB_DAC_CLK_DIV_CFG; /**< 30 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_TX_NB_DAC_CLK_DIV_VALUE; /**< 31 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_TX_DAC_CLK_OUT_SEL; /**< 32 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_ADCDAC_CAPTURE_CLK_SEL; /**< 33 No description provided */
    volatile       uint8_t ADCDAC_CLOCK_GEN_REGISTERS_ADCDAC_LVDS_TX_CLK_CTRL; /**< 34 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_AHB_SPI_BRIDGE; /**< 35 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_HS2REF_CLOCK_SWITCH_ENABLE; /**< 36 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_REF_CLK_INT_DIVIDER; /**< 37 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_REF_CLK_INT_BUF; /**< 38 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_HS_DIG_CLK_DIV_VALUE; /**< 39 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_REF_CLK_DIV_VALUE; /**< 3A No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_REF_CLK_SYS_TICK_DIV_VALUE; /**< 3B No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_MON_REG_CLK_DIV_VALUE; /**< 3C No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_MON_TIMER_CLK_DIV_VALUE; /**< 3D No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_MON_REF_TIMER_CLK_DIV_VALUE; /**< 3E No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_MON_SPI_MASTER_CLK_DIV_VALUE; /**< 3F No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_MON_I2C_MASTER_CLK_DIV_VALUE; /**< 40 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_SYS2_CLK_DIV_CFG; /**< 41 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_SYS2_CLK_DIV_VALUE; /**< 42 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_REF_CLK_OUT_PLL_DIV_VALUE; /**< 43 No description provided */
    volatile       uint8_t CLOCK_GEN_REGISTERS_REF_CLK_OUT_CFG; /**< 44 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_CTRL; /**< 45 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_ADDR; /**< 46 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_WDATA_BYTE0; /**< 47 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_WDATA_BYTE1; /**< 48 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_RDATA_BYTE0; /**< 49 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_RDATA_BYTE1; /**< 4A No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_STATUS; /**< 4B No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_INSTRUCTION_STATUS; /**< 4C No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_TRIGGER_SOURCE_SEL; /**< 4D No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_TRIGGER_SOURCE; /**< 4E No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_MONITOR_EARLY_SLEEP_TIME_ENABLE; /**< 4F No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_MONITOR_EARLY_SLEEP_TIME_BYTE0; /**< 50 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_MONITOR_EARLY_SLEEP_TIME_BYTE1; /**< 51 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_MONITOR_EARLY_SLEEP_TIME_BYTE2; /**< 52 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_MONITOR_EARLY_SLEEP_TIME_BYTE3; /**< 53 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_MONITOR_EARLY_SLEEP_TIME_STATUS; /**< 54 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_IRQ_DESTINATION_SEL; /**< 55 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_MULTI_SLAVE_CS_DIGITAL_GPIO_SEL_BYTE0; /**< 56 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_MULTI_SLAVE_CS_DIGITAL_GPIO_SEL_BYTE1; /**< 57 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_MULTI_SLAVE_CS_ANALOG_GPIO_SEL_BYTE0; /**< 58 No description provided */
    volatile       uint8_t SPI_MASTER_REGISTERS_SPI_MASTER_MULTI_SLAVE_CS_ANALOG_GPIO_SEL_BYTE1; /**< 59 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_REFCLK_CTRL; /**< 5A No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_SPI_CTRL; /**< 5B No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_PIN_CTRL; /**< 5C No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_PIN_SELECT; /**< 5D No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_LOAD_VALUE_BYTE0; /**< 5E No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_LOAD_VALUE_BYTE1; /**< 5F No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_LOAD_VALUE_BYTE2; /**< 60 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_LOAD_VALUE_BYTE3; /**< 61 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_CAPTURE_VALUE_BYTE0; /**< 62 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_CAPTURE_VALUE_BYTE1; /**< 63 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_CAPTURE_VALUE_BYTE2; /**< 64 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_CAPTURE_VALUE_BYTE3; /**< 65 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_COUNTER_DELTA_VAL; /**< 66 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_GPIO_EVENT_IT_MASK; /**< 67 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_GPIO_EVENT_IT_STATUS; /**< 68 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_GPIO_EVENT_IT_CFG; /**< 69 No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_ARM_EVENT_IT_MASK; /**< 6A No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_ARM_EVENT_IT_STATUS; /**< 6B No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_EVENT_IT_STATUS_CLEAR; /**< 6C No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_SPIM_EVENT_MASK; /**< 6D No description provided */
    volatile       uint8_t REF_TIMER_REGISTERS_REF_TIMER_MONITOR_CTRL; /**< 6E No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_CONTROL; /**< 6F No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_CONFIG; /**< 70 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_CLK_CONTROL; /**< 71 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_STATE; /**< 72 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_CONTROL; /**< 73 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_CONFIG; /**< 74 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_INIT_TIME_BYTE3; /**< 75 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_INIT_TIME_BYTE2; /**< 76 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_INIT_TIME_BYTE1; /**< 77 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_INIT_TIME_BYTE0; /**< 78 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_SLEEP_TIME_BYTE3; /**< 79 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_SLEEP_TIME_BYTE2; /**< 7A No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_SLEEP_TIME_BYTE1; /**< 7B No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_SLEEP_TIME_BYTE0; /**< 7C No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_ALIVE_TIME_BYTE3; /**< 7D No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_ALIVE_TIME_BYTE2; /**< 7E No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_ALIVE_TIME_BYTE1; /**< 7F No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_ALIVE_TIME_BYTE0; /**< 80 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_STATE; /**< 81 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_CURR_TIME_BYTE3; /**< 82 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_CURR_TIME_BYTE2; /**< 83 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_CURR_TIME_BYTE1; /**< 84 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MON_TIMER_CURR_TIME_BYTE0; /**< 85 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_ENABLE_GPIO_SELECT; /**< 86 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_WAKEUP_GPIO_SELECT; /**< 87 No description provided */
    volatile       uint8_t MONITOR_TIMER_REGISTERS_MONITOR_INTERRUPT_CLK_EXTEND; /**< 88 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_DIRECTION_CONTROL_BYTE0; /**< 89 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_DIRECTION_CONTROL_BYTE1; /**< 8A No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_DIRECTION_CONTROL_BYTE2; /**< 8B No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_SPI_SOURCE_BYTE0; /**< 8C No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_SPI_SOURCE_BYTE1; /**< 8D No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_SPI_SOURCE_BYTE2; /**< 8E No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_1_0_SOURCE_SEL; /**< 8F No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_3_2_SOURCE_SEL; /**< 90 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_5_4_SOURCE_SEL; /**< 91 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_7_6_SOURCE_SEL; /**< 92 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_9_8_SOURCE_SEL; /**< 93 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_11_10_SOURCE_SEL; /**< 94 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_13_12_SOURCE_SEL; /**< 95 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_15_14_SOURCE_SEL; /**< 96 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_17_16_SOURCE_SEL; /**< 97 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_PINMUX_19_18_SOURCE_SEL; /**< 98 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_SPI_READ_BYTE0; /**< 99 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_SPI_READ_BYTE1; /**< 9A No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_1P8V_SPI_READ_BYTE2; /**< 9B No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_DIRECTION_CONTROL_OE_BYTE0; /**< 9C No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_DIRECTION_CONTROL_OE_BYTE1; /**< 9D No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_DIRECTION_CONTROL_IE_BYTE0; /**< 9E No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_DIRECTION_CONTROL_IE_BYTE1; /**< 9F No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_SPI_SOURCE_BYTE0; /**< A0 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_SPI_SOURCE_BYTE1; /**< A1 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_SPI_READ_BYTE0; /**< A2 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_ANALOG_SPI_READ_BYTE1; /**< A3 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_RX_TX_ENABLE_PAD_DIRECTION_CONTROL; /**< A4 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_RX_TX_ENABLE_PAD_SPI_SOURCE; /**< A5 No description provided */
    volatile       uint8_t GPIO_CONTROL_REGISTERS_GPIO_RX_TX_ENABLE_PAD_SPI_READ; /**< A6 No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_POWER_CFG; /**< A7 No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_POWER_CTRL; /**< A8 No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_POWERUP_WAIT_TIME_VALUE_BYTE0; /**< A9 No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_POWERUP_WAIT_TIME_VALUE_BYTE1; /**< AA No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_ARM_BOOT_WAIT_TIME_VALUE_BYTE0; /**< AB No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_ARM_BOOT_WAIT_TIME_VALUE_BYTE1; /**< AC No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_ARM_BOOT_READY; /**< AD No description provided */
    volatile       uint8_t POWER_GATING_MONITOR_REGISTERS_PG_MONITOR_POWER_STATUS; /**< AE No description provided */
    volatile       uint8_t POWER_GATING_SYS1_REGISTERS_PG_SYS1_POWER_CFG; /**< AF No description provided */
    volatile       uint8_t POWER_GATING_SYS1_REGISTERS_PG_SYS1_POWER_CTRL; /**< B0 No description provided */
    volatile       uint8_t POWER_GATING_SYS1_REGISTERS_PG_SYS1_SRAM_POWER_CTRL_LATCH_OVERRIDE; /**< B1 No description provided */
    volatile       uint8_t POWER_GATING_CHAN1_REGISTERS_PG_CHANNEL1_POWER_CFG; /**< B2 No description provided */
    volatile       uint8_t POWER_GATING_CHAN1_REGISTERS_PG_CHANNEL1_POWER_CTRL; /**< B3 No description provided */
    volatile       uint8_t POWER_GATING_SYS2_REGISTERS_PG_SYS2_POWER_CFG; /**< B4 No description provided */
    volatile       uint8_t POWER_GATING_SYS2_REGISTERS_PG_SYS2_POWER_CTRL; /**< B5 No description provided */
    volatile       uint8_t POWER_GATING_SYS2_REGISTERS_PG_SYS2_SRAM_POWER_CTRL_LATCH_OVERRIDE; /**< B6 No description provided */
    volatile       uint8_t SOFT_RESET_REGISTERS_SYS1_SOFT_RESETB; /**< B7 No description provided */
    volatile       uint8_t SOFT_RESET_REGISTERS_SYS2_SOFT_RESETB; /**< B8 No description provided */
    volatile       uint8_t SOFT_RESET_REGISTERS_RX1_SOFT_RESETB; /**< B9 No description provided */
    volatile       uint8_t SOFT_RESET_REGISTERS_TX1_SOFT_RESETB; /**< BA No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CONTROL;   /**< BB No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_READ_BYTE_0; /**< BC No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_READ_BYTE_1; /**< BD No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_READ_BYTE_2; /**< BE No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_READ_BYTE_3; /**< BF No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_PROGRAM_CONTROL; /**< C0 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_PROGRAM_ADDRESS_BYTE0; /**< C1 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_PROGRAM_ADDRESS_BYTE1; /**< C2 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_STATE;     /**< C3 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_REDUN_CONTROL; /**< C4 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_0; /**< C5 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_1; /**< C6 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_2; /**< C7 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_3; /**< C8 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_4; /**< C9 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_5; /**< CA No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_6; /**< CB No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_7; /**< CC No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_8; /**< CD No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_9; /**< CE No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_10; /**< CF No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_FEATURE_DATA_11; /**< D0 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_0; /**< D1 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_1; /**< D2 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_2; /**< D3 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_3; /**< D4 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_4; /**< D5 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_5; /**< D6 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_6; /**< D7 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_7; /**< D8 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_8; /**< D9 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_9; /**< DA No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_10; /**< DB No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_11; /**< DC No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_CTL; /**< DD No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CTRL;      /**< DE No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_INT_MEM_ADDR; /**< DF No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_INT_MEM_DATAIN; /**< E0 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_INT_MEM_DATAOUT; /**< E1 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_PARITY0; /**< E2 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_PARITY1; /**< E3 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_PARITY2; /**< E4 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_PARITY3; /**< E5 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_ADDR0; /**< E6 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_ADDR1; /**< E7 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_ADDR2; /**< E8 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_ADDR3; /**< E9 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_BIT_ERROR_STATUS; /**< EA No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_ECC_STATUS; /**< EB No description provided */
    volatile       uint8_t EFUSE_REGISTERS_ULTRAFLEX_TESTER_ID; /**< EC No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_LOT_DEVICE_SERIAL_NUM_BYTE0; /**< ED No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_LOT_DEVICE_SERIAL_NUM_BYTE1; /**< EE No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_DATE_AND_TIME_BYTE0; /**< EF No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_DATE_AND_TIME_BYTE1; /**< F0 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_DATE_AND_TIME_BYTE2; /**< F1 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_DATE_AND_TIME_BYTE3; /**< F2 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_TEST_DATE_AND_TIME_BYTE4; /**< F3 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_NUM;       /**< F4 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_XY_COORD_BYTE0; /**< F5 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_XY_COORD_BYTE1; /**< F6 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_LOT_ID_BYTE0; /**< F7 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_LOT_ID_BYTE1; /**< F8 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_LOT_ID_BYTE2; /**< F9 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_WAFER_LOT_ID_BYTE3; /**< FA No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CRC_SPARE_DATA_BYTE0; /**< FB No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CRC_SPARE_DATA_BYTE1; /**< FC No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CRC_SPARE_DATA_BYTE2; /**< FD No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_SRAM_MSE_WMSE_MS_WMS_BYTE0; /**< FE No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_SRAM_MSE_WMSE_MS_WMS_BYTE1; /**< FF No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_TRM_VBG_ABS; /**< 100 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_OVERRIDE_TRM_VBG_TEMPCO; /**< 101 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CRC_CHECKSUM_RESULT; /**< 102 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CRC_CHECKSUM_RESULT2; /**< 103 No description provided */
    volatile       uint8_t EFUSE_REGISTERS_EFUSE_CLK_SEL;   /**< 104 No description provided */
    volatile       uint8_t SYS2_MEMORY_ASSIGNMENT_REGISTERS_SYS2_MEM_SEL_BYTE0; /**< 105 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_0; /**< 106 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_1; /**< 107 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_2; /**< 108 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_3; /**< 109 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_4; /**< 10A No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_5; /**< 10B No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_6; /**< 10C No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_7; /**< 10D No description provided */
    volatile       uint8_t REGMAP_ACCESS_CFG_REGISTERS_SYS1_NSYS2_PRIORITY; /**< 10E No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANA_DIG_LDO; /**< 10F No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANA_GP_DIG_LDO; /**< 110 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANA_DIG_LDO_VOUT; /**< 111 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANA_DIG_STATUS; /**< 112 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_VCO_LDO; /**< 113 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_RFPLL_1_VCO_LDO; /**< 114 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_RFPLL_2_VCO_LDO; /**< 115 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MASTERBIAS_CONFIG_0; /**< 116 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_AUX_ADC_TEMP_SENSE_CONTROL; /**< 117 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_1; /**< 118 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_2; /**< 119 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_3; /**< 11A No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_4; /**< 11B No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_6; /**< 11C No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_7; /**< 11D No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_8; /**< 11E No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_9; /**< 11F No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_10; /**< 120 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_11; /**< 121 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_12; /**< 122 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_13; /**< 123 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_14; /**< 124 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_15; /**< 125 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_16; /**< 126 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_17; /**< 127 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_CONTROL_18; /**< 128 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_REF_CLK_GEN_OUT_CLKS_PD; /**< 129 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANA_RX_TX_SW_RESET; /**< 12A No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANA_PLL_SW_RESET; /**< 12B No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MODE_ADC_REG_0; /**< 12C No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_PLL_POWER_DOWNS; /**< 12D No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_REF_CLK_REG_0; /**< 12E No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_REF_CLK_REG_1; /**< 12F No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_SYSREF_CONTROL_1; /**< 130 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_SYSREF_CONTROL_3; /**< 131 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVICE_CLK_CONTROL_1; /**< 132 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVICE_CLK_CONTROL_2; /**< 133 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVICE_CLK_CONTROL_3; /**< 134 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_REFCLK_CONTROL_0; /**< 135 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_REFCLK_CONTROL_1; /**< 136 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_ANALOG_REFCLK_CONTROL_2; /**< 137 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MCS_REG0; /**< 138 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_CFG; /**< 139 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_DCORR_CFG; /**< 13A No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_CAL_COUNT_OVERRIDE_BYTE0; /**< 13B No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_CAL_COUNT_OVERRIDE_BYTE1; /**< 13C No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_CAL_COUNT_INT_BYTE0; /**< 13D No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_CAL_COUNT_INT_BYTE1; /**< 13E No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_DEVCLK_DOUBLER_CAL_CFG; /**< 13F No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CK_TEST_REG_0; /**< 140 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_CP_CAL_OUT_STATUS; /**< 141 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_VCO_STATUS; /**< 142 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_VCO_FREQ_COARSE_BAND_OUT_STATUS_0; /**< 143 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_VCO_TC_DAC_OUT_STATUS_0; /**< 144 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_VCO_TC_DAC_OUT_STATUS_1; /**< 145 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_VCO_LDO_CTRL; /**< 146 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_RESULTS_MSB; /**< 147 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_RESULTS_LSB; /**< 148 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_CTL_0; /**< 149 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_CTL_1; /**< 14A No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_CTL_2; /**< 14B No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_CTL_3; /**< 14C No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TEMP_SENSE_CTL_4; /**< 14D No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_FORCE_DEV_CLK_SUPPLY_OK; /**< 14E No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_EN_CLEAN_RESAMPLE_CLK; /**< 14F No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_PD_I_DIST; /**< 150 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_RX1_CLKGEN_OUTPUT; /**< 151 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_RX_NB_CLKGEN_OUTPUT; /**< 152 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_TX1_CLKGEN_OUTPUT; /**< 153 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_0; /**< 154 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_1; /**< 155 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_2; /**< 156 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_3; /**< 157 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_4; /**< 158 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_5; /**< 159 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_6; /**< 15A No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_MON_ANALOG_SPARE_READBACK_0; /**< 15B No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_CLK_PLL_MCS_COUNTER_ACTIVE; /**< 15C No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_REF_CLK_ADCDAC_CONTROL0; /**< 15D No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_REF_CLK_ADCDAC_CONTROL1; /**< 15E No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_LOGEN_EXTLO_1_PD; /**< 15F No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_LOGEN_EXTLO_2_PD; /**< 160 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_LOGEN_LO_DIST_EXTLO_PD; /**< 161 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_LOGEN_LO_DIST_INTLO_PD; /**< 162 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_LOGEN_LO_DIST_MUX_PD; /**< 163 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_LOGEN_RF_PD; /**< 164 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_AUX_ADC_PD; /**< 165 No description provided */
    volatile       uint8_t ANALOG_CONTROL_REGISTERS_AUX_DAC_PD; /**< 166 No description provided */
    volatile       uint8_t JTAG_CONTROL_REGISTERS_JTAG_ARM_CONTROL; /**< 167 No description provided */
    volatile       uint8_t RX_TX_ENABLE_CTRL_REGISTERS_SYS1_RX_ENABLE_CTRL; /**< 168 No description provided */
    volatile       uint8_t RX_TX_ENABLE_CTRL_REGISTERS_SYS1_TX_ENABLE_CTRL; /**< 169 No description provided */
    volatile       uint8_t RX_TX_ENABLE_CTRL_REGISTERS_SYS2_RX_ENABLE_CTRL; /**< 16A No description provided */
    volatile       uint8_t RX_TX_ENABLE_CTRL_REGISTERS_SYS2_TX_ENABLE_CTRL; /**< 16B No description provided */
    volatile       uint8_t RX_TX_ENABLE_CTRL_REGISTERS_RXTX_PAD_ENABLE_STATUS; /**< 16C No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_0; /**< 16D No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_1; /**< 16E No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_2; /**< 16F No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_3; /**< 170 No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_4; /**< 171 No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_5; /**< 172 No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_6; /**< 173 No description provided */
    volatile       uint8_t SEMAPHORE_REGISTERS_SEMAPHORE_7; /**< 174 No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_IRQ; /**< 175 No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE0; /**< 176 No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE1; /**< 177 No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE2; /**< 178 No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE3; /**< 179 No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE4; /**< 17A No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE5; /**< 17B No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE6; /**< 17C No description provided */
    volatile       uint8_t SP1_TO_SP2_MAILBOX_REGISTERS_SP1_TO_SP2_MAILBOX_DATA_BYTE7; /**< 17D No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_IRQ; /**< 17E No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE0; /**< 17F No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE1; /**< 180 No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE2; /**< 181 No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE3; /**< 182 No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE4; /**< 183 No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE5; /**< 184 No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE6; /**< 185 No description provided */
    volatile       uint8_t SP2_TO_SP1_MAILBOX_REGISTERS_SP2_TO_SP1_MAILBOX_DATA_BYTE7; /**< 186 No description provided */
    volatile       uint8_t SYS2_PERIPH_SEL_SYS2_PERIPH_SEL; /**< 187 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_CTRL; /**< 188 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE0; /**< 189 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE1; /**< 18A No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE2; /**< 18B No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE3; /**< 18C No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_NEW_VALUE_BYTE0; /**< 18D No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_NEW_VALUE_BYTE1; /**< 18E No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_NEW_VALUE_BYTE2; /**< 18F No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_REALIGN_CLK_COUNTER_DIV_NEW_VALUE_BYTE3; /**< 190 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_RX1_CAPTURE_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE0; /**< 191 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_RX1_CAPTURE_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE1; /**< 192 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_RXNB_CAPTURE_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE0; /**< 193 No description provided */
    volatile       uint8_t REALIGN_COUNTER_REGISTERS_RXNB_CAPTURE_REALIGN_CLK_COUNTER_DIV_VALUE_BYTE1; /**< 194 No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_MON_GP_INTERRUPT_CFG; /**< 195 No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_MON_GP_INTERRUPT_DEV_CLK_EXTEND; /**< 196 No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_MON_GP_INTERRUPT_STATUS; /**< 197 No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX1_EN_GP_INTERRUPT_CFG; /**< 198 No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX1_EN_GP_INTERRUPT_CTRL; /**< 199 No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX1_EN_GP_INTERRUPT_STATUS; /**< 19A No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX1_EN_GP_INTERRUPT_SENSITIVE_FLAG; /**< 19B No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX2_EN_GP_INTERRUPT_CFG; /**< 19C No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX2_EN_GP_INTERRUPT_CTRL; /**< 19D No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX2_EN_GP_INTERRUPT_STATUS; /**< 19E No description provided */
    volatile       uint8_t GP_INTERRUPT_REGISTERS_TX2_EN_GP_INTERRUPT_SENSITIVE_FLAG; /**< 19F No description provided */
    volatile       uint8_t PLL_CLK_DIV_TIMER_REGISTERS_PLL_CLK_DIV_TIMER_CFG; /**< 1A0 No description provided */
    volatile       uint8_t PLL_CLK_DIV_TIMER_REGISTERS_PLL_CLK_DIV_TIMER_MAX_VALUE_BYTE0; /**< 1A1 No description provided */
    volatile       uint8_t PLL_CLK_DIV_TIMER_REGISTERS_PLL_CLK_DIV_TIMER_MAX_VALUE_BYTE1; /**< 1A2 No description provided */
    volatile       uint8_t TEST_MODE_STATUS_REGISTERS_TEST_MODE_STATUS; /**< 1A3 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_RX1_CSSI_GPIO_DIRECTION_CTRL; /**< 1A4 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_RX1_CSSI_GPIO_SOURCE; /**< 1A5 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_RX1_CSSI_GPIO_READ; /**< 1A6 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_RXNB_CSSI_GPIO_DIRECTION_CTRL; /**< 1A7 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_RXNB_CSSI_GPIO_SOURCE; /**< 1A8 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_RXNB_CSSI_GPIO_READ; /**< 1A9 No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_TX1_CSSI_GPIO_DIRECTION_CTRL; /**< 1AA No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_TX1_CSSI_REFCLK_GPIO_DIRECTION_CTRL; /**< 1AB No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_TX1_CSSI_GPIO_SOURCE; /**< 1AC No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_TX1_CSSI_REFCLK_GPIO_SOURCE; /**< 1AD No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_TX1_CSSI_GPIO_READ; /**< 1AE No description provided */
    volatile       uint8_t SSI_GPIO_REGISTERS_TX1_CSSI_REFCLK_GPIO_READ; /**< 1AF No description provided */
    volatile       uint8_t PS1_GPIO_CONTROL_REGISTERS_MON_TO_PS1_DGPIO_SOURCE_BYTE0; /**< 1B0 No description provided */
    volatile       uint8_t PS1_GPIO_CONTROL_REGISTERS_MON_TO_PS1_DGPIO_SOURCE_BYTE1; /**< 1B1 No description provided */
    volatile       uint8_t PS1_GPIO_CONTROL_REGISTERS_MON_TO_PS1_DGPIO_SOURCE_BYTE2; /**< 1B2 No description provided */
    volatile       uint8_t PS1_GPIO_CONTROL_REGISTERS_MON_TO_PS1_DGPIO_SOURCE_SEL_BYTE0; /**< 1B3 No description provided */
    volatile       uint8_t PS1_GPIO_CONTROL_REGISTERS_MON_TO_PS1_DGPIO_SOURCE_SEL_BYTE1; /**< 1B4 No description provided */
    volatile       uint8_t PS1_GPIO_CONTROL_REGISTERS_MON_TO_PS1_DGPIO_SOURCE_SEL_BYTE2; /**< 1B5 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_0_SOURCE_SEL; /**< 1B6 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_1_SOURCE_SEL; /**< 1B7 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_2_SOURCE_SEL; /**< 1B8 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_3_SOURCE_SEL; /**< 1B9 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_4_SOURCE_SEL; /**< 1BA No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_5_SOURCE_SEL; /**< 1BB No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_6_SOURCE_SEL; /**< 1BC No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_7_SOURCE_SEL; /**< 1BD No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_8_SOURCE_SEL; /**< 1BE No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_TX1_PORT_9_SOURCE_SEL; /**< 1BF No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_0_SOURCE_SEL; /**< 1C0 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_1_SOURCE_SEL; /**< 1C1 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_2_SOURCE_SEL; /**< 1C2 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_3_SOURCE_SEL; /**< 1C3 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_4_SOURCE_SEL; /**< 1C4 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_5_SOURCE_SEL; /**< 1C5 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_6_SOURCE_SEL; /**< 1C6 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RXNB_PORT_7_SOURCE_SEL; /**< 1C7 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_0_SOURCE_SEL; /**< 1C8 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_1_SOURCE_SEL; /**< 1C9 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_2_SOURCE_SEL; /**< 1CA No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_3_SOURCE_SEL; /**< 1CB No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_4_SOURCE_SEL; /**< 1CC No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_5_SOURCE_SEL; /**< 1CD No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_6_SOURCE_SEL; /**< 1CE No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_CSSI_RX1_PORT_7_SOURCE_SEL; /**< 1CF No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_TX1_EN_PORT_SOURCE_SEL; /**< 1D0 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_TX2_EN_PORT_SOURCE_SEL; /**< 1D1 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_RX1_EN_PORT_SOURCE_SEL; /**< 1D2 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_RX2_EN_PORT_SOURCE_SEL; /**< 1D3 No description provided */
    volatile       uint8_t PERIPHERAL_PADS_MAPPING_REGISTERS_GP_INT_PORT_SOURCE_SEL; /**< 1D4 No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_ASSIGN_BYTE0; /**< 1D5 No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_ASSIGN_BYTE1; /**< 1D6 No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_ASSIGN_BYTE2; /**< 1D7 No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_AGPIO_ASSIGN_BYTE0; /**< 1D8 No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_AGPIO_ASSIGN_BYTE1; /**< 1D9 No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_PINMUX_SOURCE_SEL_BYTE0; /**< 1DA No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_PINMUX_SOURCE_SEL_BYTE1; /**< 1DB No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_PINMUX_SOURCE_SEL_BYTE2; /**< 1DC No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_PINMUX_SOURCE_SEL_BYTE3; /**< 1DD No description provided */
    volatile       uint8_t TOP_LEVEL_GPIO_CONTROL_REGISTERS_PS1_DGPIO_PINMUX_SOURCE_SEL_BYTE4; /**< 1DE No description provided */
    volatile       uint8_t REF_TIMER_CLOCK_REGISTERS_REF_TIMER_CLK_GPIO_SEL; /**< 1DF No description provided */
} ADI_NEVIS_MONITOR_REGMAP_CORE_TypeDef;


#define ADI_SYS2_SPI_MONITOR_CORE_BASE      (0X46000000U)    /* Base address of sys2_spi_monitor_core: Description Not Available*/
#define pADI_SYS2_SPI_MONITOR_CORE          ((ADI_NEVIS_MONITOR_REGMAP_CORE_TypeDef *) ADI_SYS2_SPI_MONITOR_CORE_BASE )    /* Pointer to Description Not Available (sys2_spi_monitor_core)*/

#endif  /* end ifndef ADI_NEVIS_MONITOR_REGMAP_CORE_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_REGMAP_CORE_DEVICE_H_
#define ADI_NEVIS_SYS2_REGMAP_CORE_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_REGMAP_CORE_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_REGMAP_CORE_TypeDef
{
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CONFIG0; /**< 0 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CONTROL0; /**< 1 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CONTROL1; /**< 2 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_CONTROL; /**< 3 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_REG_START_ADDR_BYTE0; /**< 4 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_REG_START_ADDR_BYTE1; /**< 5 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_TRANSFER_SIZE_BYTE0; /**< 6 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_TRANSFER_SIZE_BYTE1; /**< 7 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_REG_ACCESS_COUNT_BYTE0; /**< 8 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_PACKED_REG_ACCESS_COUNT_BYTE1; /**< 9 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_REGMAP_OFFSET_ADDR; /**< A No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_START_TABLE_ADDR_BYTE3; /**< B No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_START_TABLE_ADDR_BYTE2; /**< C No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_START_TABLE_ADDR_BYTE1; /**< D No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_START_TABLE_ADDR_BYTE0; /**< E No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_TABLE_BASE_OFFSET_ADDR_BYTE1; /**< F No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_TABLE_BASE_OFFSET_ADDR_BYTE0; /**< 10 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_BLOCK_BASE_OFFSET_ADDR_BYTE1; /**< 11 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_BLOCK_BASE_OFFSET_ADDR_BYTE0; /**< 12 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_MAX_NUMBER_OF_WORDS_BYTE1; /**< 13 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_MAX_NUMBER_OF_WORDS_BYTE0; /**< 14 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_DEAD_CYCLES; /**< 15 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_STATUS_FLAGS; /**< 16 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_ERROR_REG0; /**< 17 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_ERROR_REG1; /**< 18 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_INDEX_ADDR_BYTE3; /**< 19 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_INDEX_ADDR_BYTE2; /**< 1A No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_INDEX_ADDR_BYTE1; /**< 1B No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_INDEX_ADDR_BYTE0; /**< 1C No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_PROFILE_ADDR_BYTE3; /**< 1D No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_PROFILE_ADDR_BYTE2; /**< 1E No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_PROFILE_ADDR_BYTE1; /**< 1F No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_PROFILE_ADDR_BYTE0; /**< 20 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_BLOCK_ADDR_BYTE3; /**< 21 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_BLOCK_ADDR_BYTE2; /**< 22 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_BLOCK_ADDR_BYTE1; /**< 23 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_CURRENT_BLOCK_ADDR_BYTE0; /**< 24 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_DEBUG_CURRENT_INDEX_BYTE3; /**< 25 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_DEBUG_CURRENT_INDEX_BYTE2; /**< 26 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_DEBUG_CURRENT_INDEX_BYTE1; /**< 27 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_DEBUG_CURRENT_INDEX_BYTE0; /**< 28 No description provided */
    volatile       uint8_t DMA_MAIN_MEMORY_TO_REGISTERS_DMA_DEBUG_STATE; /**< 29 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_CONFIG; /**< 2A No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_CONTROL; /**< 2B No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_SOURCE_ADDR_BYTE3; /**< 2C No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_SOURCE_ADDR_BYTE2; /**< 2D No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_SOURCE_ADDR_BYTE1; /**< 2E No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_SOURCE_ADDR_BYTE0; /**< 2F No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_SIZE_BYTE1; /**< 30 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_SIZE_BYTE0; /**< 31 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEST_ADDR_BYTE3; /**< 32 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEST_ADDR_BYTE2; /**< 33 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEST_ADDR_BYTE1; /**< 34 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEST_ADDR_BYTE0; /**< 35 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_COMPARE_MODE; /**< 36 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_TABLE_BASE_OFFSET_ADDR_BYTE1; /**< 37 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_TABLE_BASE_OFFSET_ADDR_BYTE0; /**< 38 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_BLOCK_BASE_OFFSET_ADDR_BYTE1; /**< 39 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_BLOCK_BASE_OFFSET_ADDR_BYTE0; /**< 3A No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_REGMAP_OFFSET_ADDR_BYTE1; /**< 3B No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_REGMAP_OFFSET_ADDR_BYTE0; /**< 3C No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_PAUSE_RESUME_MISCOMPARE; /**< 3D No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_STATE; /**< 3E No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEBUG_CURRENT_INDEX_ADDR_BYTE3; /**< 3F No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEBUG_CURRENT_INDEX_ADDR_BYTE2; /**< 40 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEBUG_CURRENT_INDEX_ADDR_BYTE1; /**< 41 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_DEBUG_CURRENT_INDEX_ADDR_BYTE0; /**< 42 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_STATUS_FLAGS; /**< 43 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_ERROR_REG; /**< 44 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_MISCOMPARE_COUNT; /**< 45 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_MISCOMPARE_DATA; /**< 46 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_MISCOMPARE_ADDR_BYTE1; /**< 47 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_MISCOMPARE_ADDR_BYTE0; /**< 48 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_PACKED_REG_ACCESS_COUNT_BYTE0; /**< 49 No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_PACKED_REG_ACCESS_COUNT_BYTE1; /**< 4A No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_STEP; /**< 4B No description provided */
    volatile       uint8_t DMA_MAIN_REGISTERS_TO_MEMORY_DMA_REG_TO_MEM_LEGACY_MODE; /**< 4C No description provided */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_CTL_1; /**< 4D Arm_ctl_1 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_CTL_2; /**< 4E Arm_ctl_2 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_CLOCK_CONTROL; /**< 4F Arm_clock_control */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_AHB_SPI_BRIDGE; /**< 50 Ahb_spi_bridge */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_BOOT_ADDR_BYTE0; /**< 51 Arm_boot_addr_byte0 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_BOOT_ADDR_BYTE1; /**< 52 Arm_boot_addr_byte1 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_BOOT_ADDR_BYTE2; /**< 53 Arm_boot_addr_byte2 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_BOOT_ADDR_BYTE3; /**< 54 Arm_boot_addr_byte3 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_STACK_PTR_BYTE_0; /**< 55 Arm_stack_ptr_byte_0 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_STACK_PTR_BYTE_1; /**< 56 Arm_stack_ptr_byte_1 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_STACK_PTR_BYTE_2; /**< 57 Arm_stack_ptr_byte_2 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_STACK_PTR_BYTE_3; /**< 58 Arm_stack_ptr_byte_3 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_BRIDGE_CLOCK_CONTROL; /**< 59 Bridge_clock_control */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_BRIDGE_CLOCK_CONTROL_2; /**< 5A No description provided */
    volatile       int8_t ARM_SUBSYSTEM_REGISTERS_ARM_CODE_BUS_FAULT; /**< 5B Arm_code_bus_fault */
    volatile       int8_t ARM_SUBSYSTEM_REGISTERS_ARM_SYSTEM_BUS_FAULT; /**< 5C Arm_system_bus_fault */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_CONTROL; /**< 5D Arm_ecc_control */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK; /**< 5E Arm_ecc_data_readback */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK2; /**< 5F Arm_ecc_data_readback2 */
    volatile       int8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK3; /**< 60 Arm_ecc_data_readback3 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK4; /**< 61 Arm_ecc_data_readback4 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK5; /**< 62 Arm_ecc_data_readback5 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK6; /**< 63 Arm_ecc_data_readback6 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK7; /**< 64 Arm_ecc_data_readback7 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_DATA_READBACK8; /**< 65 Arm_ecc_data_readback8 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK; /**< 66 Arm_ecc_prog_readback */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK2; /**< 67 Arm_ecc_prog_readback2 */
    volatile       int8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK3; /**< 68 Arm_ecc_prog_readback3 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK4; /**< 69 Arm_ecc_prog_readback4 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK5; /**< 6A Arm_ecc_prog_readback5 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK6; /**< 6B Arm_ecc_prog_readback6 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK7; /**< 6C Arm_ecc_prog_readback7 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_ECC_PROG_READBACK8; /**< 6D Arm_ecc_prog_readback8 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_DP_DRV_CTL_1; /**< 6E Arm_dp_drv_ctl_1 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_DP_DRV_CTL_2; /**< 6F Arm_dp_drv_ctl_2 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_DP_DRV_CTL_3; /**< 70 Arm_dp_drv_ctl_3 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_DP_DRV_CTL_4; /**< 71 Arm_dp_drv_ctl_4 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_DP_DRV_CTL_5; /**< 72 Arm_dp_drv_ctl_5 */
    volatile       uint8_t ARM_SUBSYSTEM_REGISTERS_ARM_DP_DRV_CTL_6; /**< 73 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_STATUS_BYTE0; /**< 74 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_STATUS_BYTE1; /**< 75 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_STATUS_BYTE2; /**< 76 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_STATUS_BYTE3; /**< 77 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_CLEAR_BYTE0; /**< 78 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_CLEAR_BYTE1; /**< 79 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_CLEAR_BYTE2; /**< 7A No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ERROR_CLEAR_BYTE3; /**< 7B No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_SPI_ERROR_SLAVE_HADDR_BYTE0; /**< 7C No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_SPI_ERROR_SLAVE_HADDR_BYTE1; /**< 7D No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_SPI_ERROR_SLAVE_HADDR_BYTE2; /**< 7E No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_SPI_ERROR_SLAVE_HADDR_BYTE3; /**< 7F No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_SPI_ERROR_SLAVE_HSIZE_HWRITE; /**< 80 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED1_ERROR_SLAVE_HADDR_BYTE0; /**< 81 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED1_ERROR_SLAVE_HADDR_BYTE1; /**< 82 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED1_ERROR_SLAVE_HADDR_BYTE2; /**< 83 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED1_ERROR_SLAVE_HADDR_BYTE3; /**< 84 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED1_ERROR_SLAVE_HSIZE_HWRITE; /**< 85 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED2_ERROR_SLAVE_HADDR_BYTE0; /**< 86 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED2_ERROR_SLAVE_HADDR_BYTE1; /**< 87 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED2_ERROR_SLAVE_HADDR_BYTE2; /**< 88 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED2_ERROR_SLAVE_HADDR_BYTE3; /**< 89 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED2_ERROR_SLAVE_HSIZE_HWRITE; /**< 8A No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED3_ERROR_SLAVE_HADDR_BYTE0; /**< 8B No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED3_ERROR_SLAVE_HADDR_BYTE1; /**< 8C No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED3_ERROR_SLAVE_HADDR_BYTE2; /**< 8D No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED3_ERROR_SLAVE_HADDR_BYTE3; /**< 8E No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_EV_SCHED3_ERROR_SLAVE_HSIZE_HWRITE; /**< 8F No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_M2R_ERROR_SLAVE_HADDR_BYTE0; /**< 90 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_M2R_ERROR_SLAVE_HADDR_BYTE1; /**< 91 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_M2R_ERROR_SLAVE_HADDR_BYTE2; /**< 92 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_M2R_ERROR_SLAVE_HADDR_BYTE3; /**< 93 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_M2R_ERROR_SLAVE_HSIZE_HWRITE; /**< 94 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_R2M_ERROR_SLAVE_HADDR_BYTE0; /**< 95 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_R2M_ERROR_SLAVE_HADDR_BYTE1; /**< 96 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_R2M_ERROR_SLAVE_HADDR_BYTE2; /**< 97 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_R2M_ERROR_SLAVE_HADDR_BYTE3; /**< 98 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA_R2M_ERROR_SLAVE_HSIZE_HWRITE; /**< 99 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE0; /**< 9A No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE1; /**< 9B No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE2; /**< 9C No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE3; /**< 9D No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_FIFO2MEM_ERROR_SLAVE_HSIZE_HWRITE; /**< 9E No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE0; /**< 9F No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE1; /**< A0 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE2; /**< A1 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE3; /**< A2 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RX1_MEM2FIFO_ERROR_SLAVE_HSIZE_HWRITE; /**< A3 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE0; /**< A4 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE1; /**< A5 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE2; /**< A6 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP1_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE3; /**< A7 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP1_FIFO2MEM_ERROR_SLAVE_HSIZE_HWRITE; /**< A8 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP2_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE0; /**< A9 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP2_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE1; /**< AA No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP2_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE2; /**< AB No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP2_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE3; /**< AC No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_DP2_FIFO2MEM_ERROR_SLAVE_HSIZE_HWRITE; /**< AD No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE0; /**< AE No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE1; /**< AF No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE2; /**< B0 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE3; /**< B1 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_RXNB_MEM2FIFO_ERROR_SLAVE_HSIZE_HWRITE; /**< B2 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE0; /**< B3 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE1; /**< B4 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE2; /**< B5 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_FIFO2MEM_ERROR_SLAVE_HADDR_BYTE3; /**< B6 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_FIFO2MEM_ERROR_SLAVE_HSIZE_HWRITE; /**< B7 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE0; /**< B8 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE1; /**< B9 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE2; /**< BA No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_MEM2FIFO_ERROR_SLAVE_HADDR_BYTE3; /**< BB No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_MEM2FIFO_ERROR_SLAVE_HSIZE_HWRITE; /**< BC No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_LVDS_CODE_ERROR_SLAVE_HADDR_BYTE0; /**< BD No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_LVDS_CODE_ERROR_SLAVE_HADDR_BYTE1; /**< BE No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_LVDS_CODE_ERROR_SLAVE_HADDR_BYTE2; /**< BF No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_LVDS_CODE_ERROR_SLAVE_HADDR_BYTE3; /**< C0 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_TX_LVDS_CODE_ERROR_SLAVE_HSIZE_HWRITE; /**< C1 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_CODE_ERROR_SLAVE_HADDR_BYTE0; /**< C2 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_CODE_ERROR_SLAVE_HADDR_BYTE1; /**< C3 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_CODE_ERROR_SLAVE_HADDR_BYTE2; /**< C4 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_CODE_ERROR_SLAVE_HADDR_BYTE3; /**< C5 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_CODE_ERROR_SLAVE_HSIZE_HWRITE; /**< C6 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_SYSTEM_ERROR_SLAVE_HADDR_BYTE0; /**< C7 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_SYSTEM_ERROR_SLAVE_HADDR_BYTE1; /**< C8 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_SYSTEM_ERROR_SLAVE_HADDR_BYTE2; /**< C9 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_SYSTEM_ERROR_SLAVE_HADDR_BYTE3; /**< CA No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_ARM_SYSTEM_ERROR_SLAVE_HSIZE_HWRITE; /**< CB No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA0_ERROR_SLAVE_HADDR_BYTE0; /**< CC No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA0_ERROR_SLAVE_HADDR_BYTE1; /**< CD No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA0_ERROR_SLAVE_HADDR_BYTE2; /**< CE No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA0_ERROR_SLAVE_HADDR_BYTE3; /**< CF No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA0_ERROR_SLAVE_HSIZE_HWRITE; /**< D0 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA1_ERROR_SLAVE_HADDR_BYTE0; /**< D1 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA1_ERROR_SLAVE_HADDR_BYTE1; /**< D2 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA1_ERROR_SLAVE_HADDR_BYTE2; /**< D3 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA1_ERROR_SLAVE_HADDR_BYTE3; /**< D4 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_DMA1_ERROR_SLAVE_HSIZE_HWRITE; /**< D5 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_MI_ERROR_SLAVE_HADDR_BYTE0; /**< D6 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_MI_ERROR_SLAVE_HADDR_BYTE1; /**< D7 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_MI_ERROR_SLAVE_HADDR_BYTE2; /**< D8 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_MI_ERROR_SLAVE_HADDR_BYTE3; /**< D9 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_MI_ERROR_SLAVE_HSIZE_HWRITE; /**< DA No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M1_ERROR_SLAVE_HADDR_BYTE0; /**< DB No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M1_ERROR_SLAVE_HADDR_BYTE1; /**< DC No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M1_ERROR_SLAVE_HADDR_BYTE2; /**< DD No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M1_ERROR_SLAVE_HADDR_BYTE3; /**< DE No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M1_ERROR_SLAVE_HSIZE_HWRITE; /**< DF No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M2_ERROR_SLAVE_HADDR_BYTE0; /**< E0 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M2_ERROR_SLAVE_HADDR_BYTE1; /**< E1 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M2_ERROR_SLAVE_HADDR_BYTE2; /**< E2 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M2_ERROR_SLAVE_HADDR_BYTE3; /**< E3 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M2_ERROR_SLAVE_HSIZE_HWRITE; /**< E4 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M3_ERROR_SLAVE_HADDR_BYTE0; /**< E5 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M3_ERROR_SLAVE_HADDR_BYTE1; /**< E6 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M3_ERROR_SLAVE_HADDR_BYTE2; /**< E7 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M3_ERROR_SLAVE_HADDR_BYTE3; /**< E8 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M3_ERROR_SLAVE_HSIZE_HWRITE; /**< E9 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M4_ERROR_SLAVE_HADDR_BYTE0; /**< EA No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M4_ERROR_SLAVE_HADDR_BYTE1; /**< EB No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M4_ERROR_SLAVE_HADDR_BYTE2; /**< EC No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M4_ERROR_SLAVE_HADDR_BYTE3; /**< ED No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU_M4_ERROR_SLAVE_HSIZE_HWRITE; /**< EE No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_MI_ERROR_SLAVE_HADDR_BYTE0; /**< EF No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_MI_ERROR_SLAVE_HADDR_BYTE1; /**< F0 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_MI_ERROR_SLAVE_HADDR_BYTE2; /**< F1 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_MI_ERROR_SLAVE_HADDR_BYTE3; /**< F2 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_MI_ERROR_SLAVE_HSIZE_HWRITE; /**< F3 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M1_ERROR_SLAVE_HADDR_BYTE0; /**< F4 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M1_ERROR_SLAVE_HADDR_BYTE1; /**< F5 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M1_ERROR_SLAVE_HADDR_BYTE2; /**< F6 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M1_ERROR_SLAVE_HADDR_BYTE3; /**< F7 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M1_ERROR_SLAVE_HSIZE_HWRITE; /**< F8 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M2_ERROR_SLAVE_HADDR_BYTE0; /**< F9 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M2_ERROR_SLAVE_HADDR_BYTE1; /**< FA No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M2_ERROR_SLAVE_HADDR_BYTE2; /**< FB No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M2_ERROR_SLAVE_HADDR_BYTE3; /**< FC No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M2_ERROR_SLAVE_HSIZE_HWRITE; /**< FD No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M3_ERROR_SLAVE_HADDR_BYTE0; /**< FE No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M3_ERROR_SLAVE_HADDR_BYTE1; /**< FF No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M3_ERROR_SLAVE_HADDR_BYTE2; /**< 100 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M3_ERROR_SLAVE_HADDR_BYTE3; /**< 101 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M3_ERROR_SLAVE_HSIZE_HWRITE; /**< 102 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M4_ERROR_SLAVE_HADDR_BYTE0; /**< 103 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M4_ERROR_SLAVE_HADDR_BYTE1; /**< 104 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M4_ERROR_SLAVE_HADDR_BYTE2; /**< 105 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M4_ERROR_SLAVE_HADDR_BYTE3; /**< 106 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_MASTER_PU2_M4_ERROR_SLAVE_HSIZE_HWRITE; /**< 107 No description provided */
    volatile       uint8_t ARM_CROSSBAR_REGISTERS_FABRIC_SCHEME_SEL; /**< 108 No description provided */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_COMMAND; /**< 109 Arm_command */
    volatile       int8_t ARM_MAILBOX_REGISTERS_ARM_EXT_CMD_BYTE_1; /**< 10A Arm_ext_cmd_byte_1 */
    volatile       int8_t ARM_MAILBOX_REGISTERS_ARM_EXT_CMD_BYTE_2; /**< 10B Arm_ext_cmd_byte_2 */
    volatile       int8_t ARM_MAILBOX_REGISTERS_ARM_EXT_CMD_BYTE_3; /**< 10C Arm_ext_cmd_byte_3 */
    volatile       int8_t ARM_MAILBOX_REGISTERS_ARM_EXT_CMD_BYTE_4; /**< 10D Arm_ext_cmd_byte_4 */
    volatile       int8_t ARM_MAILBOX_REGISTERS_ARM_EXT_CMD_BYTE_5; /**< 10E Arm_ext_cmd_byte_5 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_0; /**< 10F Arm_cmd_status_0 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_1; /**< 110 Arm_cmd_status_1 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_2; /**< 111 Arm_cmd_status_2 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_3; /**< 112 Arm_cmd_status_3 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_4; /**< 113 Arm_cmd_status_4 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_5; /**< 114 Arm_cmd_status_5 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_6; /**< 115 Arm_cmd_status_6 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_7; /**< 116 Arm_cmd_status_7 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_8; /**< 117 Arm_cmd_status_8 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_9; /**< 118 Arm_cmd_status_9 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_10; /**< 119 Arm_cmd_status_10 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_11; /**< 11A Arm_cmd_status_11 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_12; /**< 11B Arm_cmd_status_12 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_13; /**< 11C Arm_cmd_status_13 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_14; /**< 11D Arm_cmd_status_14 */
    volatile       uint8_t ARM_MAILBOX_REGISTERS_ARM_CMD_STATUS_15; /**< 11E Arm_cmd_status_15 */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_CTL; /**< 11F No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_ADDR0; /**< 120 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_ADDR1; /**< 121 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_ADDR2; /**< 122 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_ADDR3; /**< 123 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_DATA0; /**< 124 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_DATA1; /**< 125 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_DATA2; /**< 126 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_DATA3; /**< 127 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_ARM_DMA_BYTE_SEL; /**< 128 No description provided */
    volatile       uint8_t SPI_TO_AHB_REGISTERS_SPI_READ_DATA_LEGACY_DISABLE; /**< 129 No description provided */
    volatile       uint8_t REFERENCE_CLOCK_DELAY_UNIT_COUNTER_REGISTERS_REFERENCE_CLOCK_CYCLES; /**< 12A Reference_clock_cycles */
    volatile       uint8_t SOFTWARE_INTERRUPT_REGISTERS_SW_INTERRUPT_0; /**< 12B No description provided */
    volatile       uint8_t SOFTWARE_INTERRUPT_REGISTERS_SW_INTERRUPT_1; /**< 12C No description provided */
    volatile       uint8_t SOFTWARE_INTERRUPT_REGISTERS_SW_INTERRUPT_2; /**< 12D No description provided */
    volatile       uint8_t SOFTWARE_INTERRUPT_REGISTERS_SW_INTERRUPT_3; /**< 12E No description provided */
    volatile       uint8_t SOFTWARE_INTERRUPT_REGISTERS_SW_INTERRUPT_4; /**< 12F No description provided */
    volatile       uint8_t AHB2_TO_AHB1_REGISTERS_SYS2_AHB2_TO_AHB1_WRITE_CFG; /**< 130 No description provided */
    volatile       uint8_t AHB2_TO_AHB1_REGISTERS_SYS2_AHB2_TO_AHB1_WRITE_TIMEOUT_VAL; /**< 131 No description provided */
    volatile       uint8_t AHB2_TO_AHB1_REGISTERS_SYS2_AHB2_TO_AHB1_READ_CFG; /**< 132 No description provided */
    volatile       uint8_t AHB2_TO_AHB1_REGISTERS_SYS2_AHB2_TO_AHB1_READ_TIMEOUT_VAL; /**< 133 No description provided */
    volatile       uint8_t EVENT_SCHEDULER_REGISTERS_EV_SCHED_CTRL; /**< 134 No description provided */
    volatile       uint8_t EVENT_SCHEDULER_REGISTERS_EV_SCHED_MASK; /**< 135 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_START_SYNC_KEY_MATCH_IDATA_BYTE0; /**< 136 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_START_SYNC_KEY_MATCH_IDATA_BYTE1; /**< 137 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_START_SYNC_KEY_MATCH_QDATA_BYTE0; /**< 138 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_START_SYNC_KEY_MATCH_QDATA_BYTE1; /**< 139 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_STOP_SYNC_KEY_MATCH_IDATA_BYTE0; /**< 13A No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_STOP_SYNC_KEY_MATCH_IDATA_BYTE1; /**< 13B No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_STOP_SYNC_KEY_MATCH_QDATA_BYTE0; /**< 13C No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_STOP_SYNC_KEY_MATCH_QDATA_BYTE1; /**< 13D No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_END_SYNC_KEY_MATCH_IDATA_BYTE0; /**< 13E No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_END_SYNC_KEY_MATCH_IDATA_BYTE1; /**< 13F No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_END_SYNC_KEY_MATCH_QDATA_BYTE0; /**< 140 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_END_SYNC_KEY_MATCH_QDATA_BYTE1; /**< 141 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_CTRL; /**< 142 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_TRANSFER_SIZE_MAX_BYTE0; /**< 143 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_TRANSFER_SIZE_MAX_BYTE1; /**< 144 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_STATE; /**< 145 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_FIFO_STATUS; /**< 146 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_TRANSFER_CNTR_BYTE0; /**< 147 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_TRANSFER_CNTR_BYTE1; /**< 148 No description provided */
    volatile       uint8_t TX_LVDS_TO_MEMORY_REGISTERS_TX_LSSI_TO_MEM_ERROR_STATUS; /**< 149 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_CTRL; /**< 14A No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_GPIO_CTRL; /**< 14B No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_FIFO_CTRL; /**< 14C No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_FIFO_EMPTY_THRESHOLD_CTRL; /**< 14D No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_FIFO_FULL_THRESHOLD_CTRL; /**< 14E No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_DELAY_CTRL_BYTE0; /**< 14F No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_DELAY_CTRL_BYTE1; /**< 150 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_TIMER_CNT_OVERFLOW_BYTE0; /**< 151 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_TIMER_CNT_OVERFLOW_BYTE1; /**< 152 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_TIMER_CNT_OVERFLOW_BYTE2; /**< 153 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_TIMER_CNT_OVERFLOW_BYTE3; /**< 154 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_SYNC_WORD_BYTE0; /**< 155 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_SYNC_WORD_BYTE1; /**< 156 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_SYNC_WORD_BYTE2; /**< 157 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_SYNC_WORD_BYTE3; /**< 158 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEMORY_START_ADDR_BYTE0; /**< 159 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEMORY_START_ADDR_BYTE1; /**< 15A No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEMORY_START_ADDR_BYTE2; /**< 15B No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEMORY_START_ADDR_BYTE3; /**< 15C No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEMORY_MAX_WORDS_BYTE0; /**< 15D No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEMORY_MAX_WORDS_BYTE1; /**< 15E No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_DIRECT_PROBE_MASK_BYTE0; /**< 15F No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_DIRECT_PROBE_MASK_BYTE1; /**< 160 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_DIRECT_PROBE_MASK_BYTE2; /**< 161 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_DIRECT_PROBE_MASK_BYTE3; /**< 162 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE0; /**< 163 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE1; /**< 164 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE2; /**< 165 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE3; /**< 166 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE4; /**< 167 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE5; /**< 168 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE6; /**< 169 No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_INDIRECT_PROBE_MASK_BYTE7; /**< 16A No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_STATUS; /**< 16B No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEM_XFER_CNT_BYTE0; /**< 16C No description provided */
    volatile       uint8_t EVENT_LOGGER_REGISTERS_EVENT_LOGGER_MEM_XFER_CNT_BYTE1; /**< 16D No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_1_0_SOURCE_SEL; /**< 16E No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_3_2_SOURCE_SEL; /**< 16F No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_5_4_SOURCE_SEL; /**< 170 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_7_6_SOURCE_SEL; /**< 171 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_9_8_SOURCE_SEL; /**< 172 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_11_10_SOURCE_SEL; /**< 173 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_13_12_SOURCE_SEL; /**< 174 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_15_14_SOURCE_SEL; /**< 175 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_17_16_SOURCE_SEL; /**< 176 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_19_18_SOURCE_SEL; /**< 177 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_21_20_SOURCE_SEL; /**< 178 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_23_22_SOURCE_SEL; /**< 179 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_25_24_SOURCE_SEL; /**< 17A No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_27_26_SOURCE_SEL; /**< 17B No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_29_28_SOURCE_SEL; /**< 17C No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_31_30_SOURCE_SEL; /**< 17D No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_BYTE0;     /**< 17E No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_BYTE1;     /**< 17F No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_BYTE2;     /**< 180 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_START_BYTE3;     /**< 181 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_1_0_SOURCE_SEL; /**< 182 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_3_2_SOURCE_SEL; /**< 183 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_5_4_SOURCE_SEL; /**< 184 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_7_6_SOURCE_SEL; /**< 185 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_9_8_SOURCE_SEL; /**< 186 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_11_10_SOURCE_SEL; /**< 187 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_13_12_SOURCE_SEL; /**< 188 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_15_14_SOURCE_SEL; /**< 189 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_17_16_SOURCE_SEL; /**< 18A No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_19_18_SOURCE_SEL; /**< 18B No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_21_20_SOURCE_SEL; /**< 18C No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_23_22_SOURCE_SEL; /**< 18D No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_25_24_SOURCE_SEL; /**< 18E No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_27_26_SOURCE_SEL; /**< 18F No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_29_28_SOURCE_SEL; /**< 190 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_31_30_SOURCE_SEL; /**< 191 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_BYTE0; /**< 192 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_BYTE1; /**< 193 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_BYTE2; /**< 194 No description provided */
    volatile       uint8_t PU_REGISTERS_PU_SEQ_START_BYTE3; /**< 195 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_1_0_SOURCE_SEL; /**< 196 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_3_2_SOURCE_SEL; /**< 197 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_5_4_SOURCE_SEL; /**< 198 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_7_6_SOURCE_SEL; /**< 199 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_9_8_SOURCE_SEL; /**< 19A No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_11_10_SOURCE_SEL; /**< 19B No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_13_12_SOURCE_SEL; /**< 19C No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_15_14_SOURCE_SEL; /**< 19D No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_17_16_SOURCE_SEL; /**< 19E No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_19_18_SOURCE_SEL; /**< 19F No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_21_20_SOURCE_SEL; /**< 1A0 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_23_22_SOURCE_SEL; /**< 1A1 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_25_24_SOURCE_SEL; /**< 1A2 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_27_26_SOURCE_SEL; /**< 1A3 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_29_28_SOURCE_SEL; /**< 1A4 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_31_30_SOURCE_SEL; /**< 1A5 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_BYTE0;   /**< 1A6 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_BYTE1;   /**< 1A7 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_BYTE2;   /**< 1A8 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_START_BYTE3;   /**< 1A9 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_1_0_SOURCE_SEL; /**< 1AA No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_3_2_SOURCE_SEL; /**< 1AB No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_5_4_SOURCE_SEL; /**< 1AC No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_7_6_SOURCE_SEL; /**< 1AD No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_9_8_SOURCE_SEL; /**< 1AE No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_11_10_SOURCE_SEL; /**< 1AF No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_13_12_SOURCE_SEL; /**< 1B0 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_15_14_SOURCE_SEL; /**< 1B1 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_17_16_SOURCE_SEL; /**< 1B2 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_19_18_SOURCE_SEL; /**< 1B3 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_21_20_SOURCE_SEL; /**< 1B4 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_23_22_SOURCE_SEL; /**< 1B5 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_25_24_SOURCE_SEL; /**< 1B6 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_27_26_SOURCE_SEL; /**< 1B7 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_29_28_SOURCE_SEL; /**< 1B8 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_31_30_SOURCE_SEL; /**< 1B9 No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_BYTE0; /**< 1BA No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_BYTE1; /**< 1BB No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_BYTE2; /**< 1BC No description provided */
    volatile       uint8_t PU2_REGISTERS_PU2_SEQ_START_BYTE3; /**< 1BD No description provided */
    volatile       uint8_t CORR_FIFO_DELAY_ENABLE_REGISTERS_SP1_CORR_FIFO_DELAYED_ENABLE; /**< 1BE No description provided */
    volatile       uint8_t JTAG_DEVICE_ID_REGISTERS_JTAG_DEVICE_ID_BYTE0; /**< 1BF No description provided */
    volatile       uint8_t JTAG_DEVICE_ID_REGISTERS_JTAG_DEVICE_ID_BYTE1; /**< 1C0 No description provided */
    volatile       uint8_t JTAG_DEVICE_ID_REGISTERS_JTAG_DEVICE_ID_BYTE2; /**< 1C1 No description provided */
    volatile       uint8_t JTAG_DEVICE_ID_REGISTERS_JTAG_DEVICE_ID_BYTE3; /**< 1C2 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_BOOT_ADDR_BYTE0; /**< 1C3 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_BOOT_ADDR_BYTE1; /**< 1C4 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_BOOT_ADDR_BYTE2; /**< 1C5 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_BOOT_ADDR_BYTE3; /**< 1C6 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_STACK_PTR_BYTE0; /**< 1C7 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_STACK_PTR_BYTE1; /**< 1C8 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_STACK_PTR_BYTE2; /**< 1C9 No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_STACK_PTR_BYTE3; /**< 1CA No description provided */
    volatile       uint8_t RAM_BOOT_ADDRESS_REGISTERS_RAM_ADDR_UPDATE; /**< 1CB No description provided */
    volatile       uint8_t DP_SSI_DMA_CONFIG_REGISTERS_RX1_DMA_DATA_SOURCE_SEL; /**< 1CC No description provided */
    volatile       uint8_t DP_SSI_DMA_CONFIG_REGISTERS_RX2_DMA_DATA_SOURCE_SEL; /**< 1CD No description provided */
    volatile       uint8_t DP_SSI_DMA_CONFIG_REGISTERS_TX_DMA_DATA_SOURCE_SEL; /**< 1CE No description provided */
} ADI_NEVIS_SYS2_REGMAP_CORE_TypeDef;


#define ADI_SYS2_SPI_CORE_BASE              (0X46004000U)    /* Base address of sys2_spi_core: Description Not Available*/
#define pADI_SYS2_SPI_CORE                  ((ADI_NEVIS_SYS2_REGMAP_CORE_TypeDef *) ADI_SYS2_SPI_CORE_BASE )    /* Pointer to Description Not Available (sys2_spi_core)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_REGMAP_CORE_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_REGMAP_CORE_1_DEVICE_H_
#define ADI_NEVIS_SYS2_REGMAP_CORE_1_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_REGMAP_CORE_1_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_REGMAP_CORE_1_TypeDef
{
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_0; /**< 0 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_1; /**< 1 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_2; /**< 2 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_3; /**< 3 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_4; /**< 4 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_5; /**< 5 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_6; /**< 6 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_7; /**< 7 No description provided */
    volatile       uint8_t REFCLK_CONFIGURATION_REGISTERS_REFCLK_CONFIG; /**< 8 No description provided */
    volatile       uint8_t REFCLK_CONFIGURATION_REGISTERS_REFCLK_INTERNAL_DIV_VALUE; /**< 9 No description provided */
    volatile       uint8_t REFCLK_CONFIGURATION_REGISTERS_REFCLK_EXTERNAL_DIV_VALUE; /**< A No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_SPI_REGMAP_REGCLK_EN; /**< B No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_SPI_REGMAP_AHBCLK_EN; /**< C No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_ARM_CLK_DIV_VALUE; /**< D No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_ARM_CLK_SEL; /**< E No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_ARM_CLK_ALIGN; /**< F No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_CLK_ALIGN; /**< 10 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_CLK_ALIGN_RECEIVED; /**< 11 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_I2C_CLK_DIV_VALUE; /**< 12 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_UART_CLK_DIV_VALUE; /**< 13 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_EV_SCHED_CLK_EN; /**< 14 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_DP_DMA_CLK_EN; /**< 15 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_DMA_CLK_EN; /**< 16 No description provided */
    volatile       uint8_t SYS2_CLOCK_REGISTERS_SYS2_PERIPH_CLK_EN; /**< 17 No description provided */
    volatile       uint8_t SYS2_SW_RESET_REGISTERS_SYS2_EV_SCHED_SW_RESET; /**< 18 No description provided */
    volatile       uint8_t SYS2_SW_RESET_REGISTERS_SYS2_DP_DMA_SW_RESET; /**< 19 No description provided */
    volatile       uint8_t SYS2_SW_RESET_REGISTERS_SYS2_DMA_SW_RESET; /**< 1A No description provided */
    volatile       uint8_t SYS2_SW_RESET_REGISTERS_SYS2_PERIPH_SW_RESET; /**< 1B No description provided */
    volatile       uint8_t DP_SAMPLE_VALID_IRQ_CTRL_REGISTERS_RX1_SAMPLE_VALID_COUNTER_CFG; /**< 1C No description provided */
    volatile       uint8_t DP_SAMPLE_VALID_IRQ_CTRL_REGISTERS_RX1_SAMPLE_VALID_COUNTER_MAX; /**< 1D No description provided */
    volatile       uint8_t DP_SAMPLE_VALID_IRQ_CTRL_REGISTERS_RXNB_SAMPLE_VALID_COUNTER_CFG; /**< 1E No description provided */
    volatile       uint8_t DP_SAMPLE_VALID_IRQ_CTRL_REGISTERS_RXNB_SAMPLE_VALID_COUNTER_MAX; /**< 1F No description provided */
    volatile       uint8_t DP_SAMPLE_VALID_IRQ_CTRL_REGISTERS_TX_SAMPLE_VALID_COUNTER_CFG; /**< 20 No description provided */
    volatile       uint8_t DP_SAMPLE_VALID_IRQ_CTRL_REGISTERS_TX_SAMPLE_VALID_COUNTER_MAX; /**< 21 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_CFG; /**< 22 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN0; /**< 23 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN1; /**< 24 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN2; /**< 25 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN3; /**< 26 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN4; /**< 27 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN5; /**< 28 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN6; /**< 29 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN7; /**< 2A No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN8; /**< 2B No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN9; /**< 2C No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN10; /**< 2D No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN11; /**< 2E No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN12; /**< 2F No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN13; /**< 30 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN14; /**< 31 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN15; /**< 32 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN16; /**< 33 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN17; /**< 34 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN18; /**< 35 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN19; /**< 36 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN20; /**< 37 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN21; /**< 38 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN22; /**< 39 No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN23; /**< 3A No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN24; /**< 3B No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN25; /**< 3C No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN26; /**< 3D No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN27; /**< 3E No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN28; /**< 3F No description provided */
    volatile       uint8_t SYS2_IRQ_CTRL_REGISTERS_ARM_IRQ_PULSE_GEN_EN29; /**< 40 No description provided */
} ADI_NEVIS_SYS2_REGMAP_CORE_1_TypeDef;


#define ADI_SYS2_SPI_CORE_1_BASE            (0X46004200U)    /* Base address of sys2_spi_core_1: Description Not Available*/
#define pADI_SYS2_SPI_CORE_1                ((ADI_NEVIS_SYS2_REGMAP_CORE_1_TypeDef *) ADI_SYS2_SPI_CORE_1_BASE )    /* Pointer to Description Not Available (sys2_spi_core_1)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_REGMAP_CORE_1_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_REGMAP_CORE_2_DEVICE_H_
#define ADI_NEVIS_SYS2_REGMAP_CORE_2_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_REGMAP_CORE_2_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_REGMAP_CORE_2_TypeDef
{
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_0_1; /**< 0 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_2_3; /**< 1 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_4_5; /**< 2 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_6_7; /**< 3 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_8_9; /**< 4 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_10_11; /**< 5 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_12_13; /**< 6 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_14_15; /**< 7 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_16_17; /**< 8 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_18_19; /**< 9 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_20_21; /**< A No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_22_23; /**< B No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_24_25; /**< C No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_26_27; /**< D No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_28_29; /**< E No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_30_31; /**< F No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_32_33; /**< 10 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_34_35; /**< 11 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_36_37; /**< 12 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_38_39; /**< 13 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_40_41; /**< 14 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_42_43; /**< 15 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_44_45; /**< 16 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_46_47; /**< 17 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_48_49; /**< 18 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_50_51; /**< 19 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_52_53; /**< 1A No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_54_55; /**< 1B No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_56_57; /**< 1C No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_58_59; /**< 1D No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_60_61; /**< 1E No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_ARM_SRAM_NAP_RET_PSD_62_63; /**< 1F No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_EFUSE_OVERRIDE_SRAM_MSE_WMSE_MS_WMS_BYTE0; /**< 20 No description provided */
    volatile       uint8_t SRAM_POWER_GATING_REGISTERS_EFUSE_OVERRIDE_SRAM_MSE_WMSE_MS_WMS_BYTE1; /**< 21 No description provided */
    volatile       uint8_t ROM_CONTROL_REGISTERS_ROM_CFG;   /**< 22 No description provided */
    volatile       uint8_t GPIO_INTERRUPT_REGISTERS_GPIO_0_ARM_IRQ_SELECT; /**< 23 No description provided */
    volatile       uint8_t GPIO_INTERRUPT_REGISTERS_GPIO_1_ARM_IRQ_SELECT; /**< 24 No description provided */
    volatile       uint8_t GPIO_INTERRUPT_REGISTERS_GPIO_2_ARM_IRQ_SELECT; /**< 25 No description provided */
    volatile       uint8_t GPIO_INTERRUPT_REGISTERS_GPIO_3_ARM_IRQ_SELECT; /**< 26 No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_UART_LEGACY_CTRL; /**< 27 No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_UART_DIV_SHIFT_SEL; /**< 28 No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_DMA_PPONG_CONTINUOUS_MODE; /**< 29 No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_DMA_PERIPH_COUNT_BYTE0; /**< 2A No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_DMA_PERIPH_COUNT_BYTE1; /**< 2B No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_DMA_SYSTEM_COUNT_BYTE0; /**< 2C No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_DMA_SYSTEM_COUNT_BYTE1; /**< 2D No description provided */
    volatile       uint8_t APB_PERIPHERAL_REGISTERS_DMA_COUNT_CAPTURE; /**< 2E No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART_RX_TIMEOUT_CTRL; /**< 2F No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART_RX_TIMEOUT_CLK_DIV_VALUE_BYTE0; /**< 30 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART_RX_TIMEOUT_CLK_DIV_VALUE_BYTE1; /**< 31 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART_RX_TIMEOUT_CNT_VAL_MAX_BYTE0; /**< 32 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART_RX_TIMEOUT_CNT_VAL_MAX_BYTE1; /**< 33 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART2_RX_TIMEOUT_CTRL; /**< 34 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART2_RX_TIMEOUT_CLK_DIV_VALUE_BYTE0; /**< 35 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART2_RX_TIMEOUT_CLK_DIV_VALUE_BYTE1; /**< 36 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART2_RX_TIMEOUT_CNT_VAL_MAX_BYTE0; /**< 37 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART2_RX_TIMEOUT_CNT_VAL_MAX_BYTE1; /**< 38 No description provided */
    volatile       uint8_t UART_TIMEOUT_REGISTERS_UART_RX_TIMEOUT_STATUS; /**< 39 No description provided */
} ADI_NEVIS_SYS2_REGMAP_CORE_2_TypeDef;


#define ADI_SYS2_SPI_CORE_2_BASE            (0X46004400U)    /* Base address of sys2_spi_core_2: Description Not Available*/
#define pADI_SYS2_SPI_CORE_2                ((ADI_NEVIS_SYS2_REGMAP_CORE_2_TypeDef *) ADI_SYS2_SPI_CORE_2_BASE )    /* Pointer to Description Not Available (sys2_spi_core_2)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_REGMAP_CORE_2_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_REGMAP_TX_DEVICE_H_
#define ADI_NEVIS_SYS2_REGMAP_TX_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_REGMAP_TX_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_REGMAP_TX_TypeDef
{
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_0; /**< 0 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_1; /**< 1 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_2; /**< 2 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_3; /**< 3 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_4; /**< 4 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_5; /**< 5 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_6; /**< 6 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_7; /**< 7 No description provided */
} ADI_NEVIS_SYS2_REGMAP_TX_TypeDef;


#define ADI_SYS2_SPI_TX_CORE_BASE           (0X46004600U)    /* Base address of sys2_spi_tx_core: Description Not Available*/
#define pADI_SYS2_SPI_TX_CORE               ((ADI_NEVIS_SYS2_REGMAP_TX_TypeDef *) ADI_SYS2_SPI_TX_CORE_BASE )    /* Pointer to Description Not Available (sys2_spi_tx_core)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_REGMAP_TX_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_REGMAP_RX1_DEVICE_H_
#define ADI_NEVIS_SYS2_REGMAP_RX1_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_REGMAP_RX1_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_REGMAP_RX1_TypeDef
{
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_0; /**< 0 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_1; /**< 1 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_2; /**< 2 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_3; /**< 3 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_4; /**< 4 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_5; /**< 5 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_6; /**< 6 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_7; /**< 7 No description provided */
} ADI_NEVIS_SYS2_REGMAP_RX1_TypeDef;


#define ADI_SYS2_SPI_RX1_CORE_BASE          (0X46004800U)    /* Base address of sys2_spi_rx1_core: Description Not Available*/
#define pADI_SYS2_SPI_RX1_CORE              ((ADI_NEVIS_SYS2_REGMAP_RX1_TypeDef *) ADI_SYS2_SPI_RX1_CORE_BASE )    /* Pointer to Description Not Available (sys2_spi_rx1_core)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_REGMAP_RX1_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_REGMAP_RX_NB_DEVICE_H_
#define ADI_NEVIS_SYS2_REGMAP_RX_NB_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_REGMAP_RX_NB_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_REGMAP_RX_NB_TypeDef
{
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_0; /**< 0 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_1; /**< 1 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_2; /**< 2 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_3; /**< 3 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_4; /**< 4 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_5; /**< 5 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_6; /**< 6 No description provided */
    volatile       uint8_t SOFTWARE_SPARE_REGISTERS_SOFTWARE_SPARE_7; /**< 7 No description provided */
} ADI_NEVIS_SYS2_REGMAP_RX_NB_TypeDef;


#define ADI_SYS2_SPI_RX_NB_CORE_BASE        (0X46004A00U)    /* Base address of sys2_spi_rx_nb_core: Description Not Available*/
#define pADI_SYS2_SPI_RX_NB_CORE            ((ADI_NEVIS_SYS2_REGMAP_RX_NB_TypeDef *) ADI_SYS2_SPI_RX_NB_CORE_BASE )    /* Pointer to Description Not Available (sys2_spi_rx_nb_core)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_REGMAP_RX_NB_DEVICE_H_ */

#ifndef ADI_TIMER_AHB_DEVICE_H_
#define ADI_TIMER_AHB_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_TIMER_AHB_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_TIMER_AHB_TypeDef
{
    volatile       uint32_t ARM_TIMER_LOAD;                  /**< 0 Timer Load value */
    volatile       uint32_t ARM_TIMER_VALS;                  /**< 4 Timer current value */
    volatile       uint32_t ARM_TIMER_CON;                   /**< 8 Timer control register */
    volatile       uint32_t ARM_TIMER_CLRI;                  /**< C Timer Clear register */
    volatile       uint32_t ARM_TIMER_CAPTURE;               /**< 10 Timer capture register */
    volatile       uint32_t ARM_TIMER_STATUS;                /**< 14 Timer status register */
} ADI_TIMER_AHB_TypeDef;


#define ADI_SYS2_TIMER0_BASE                (0X47000000U)    /* Base address of sys2_timer0: Description Not Available*/
#define pADI_SYS2_TIMER0                    ((ADI_TIMER_AHB_TypeDef *) ADI_SYS2_TIMER0_BASE )    /* Pointer to Description Not Available (sys2_timer0)*/
#define ADI_SYS2_TIMER1_BASE                (0X47000400U)    /* Base address of sys2_timer1: Description Not Available*/
#define pADI_SYS2_TIMER1                    ((ADI_TIMER_AHB_TypeDef *) ADI_SYS2_TIMER1_BASE )    /* Pointer to Description Not Available (sys2_timer1)*/
#define ADI_SYS2_TIMER2_BASE                (0X47000800U)    /* Base address of sys2_timer2: Description Not Available*/
#define pADI_SYS2_TIMER2                    ((ADI_TIMER_AHB_TypeDef *) ADI_SYS2_TIMER2_BASE )    /* Pointer to Description Not Available (sys2_timer2)*/
#define ADI_SYS2_TIMER3_BASE                (0X47000C00U)    /* Base address of sys2_timer3: Description Not Available*/
#define pADI_SYS2_TIMER3                    ((ADI_TIMER_AHB_TypeDef *) ADI_SYS2_TIMER3_BASE )    /* Pointer to Description Not Available (sys2_timer3)*/

#endif  /* end ifndef ADI_TIMER_AHB_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_MAILBOX_AHB_DEVICE_H_
#define ADI_NEVIS_SYS2_MAILBOX_AHB_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_MAILBOX_AHB_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_MAILBOX_AHB_TypeDef
{
    volatile       uint32_t MAILBOX_ARM_CMD_1;               /**< 0 Arm command 1 */
    volatile       uint32_t MAILBOX_ARM_CMD_2;               /**< 4 Arm command 2 */
    volatile       uint32_t MAILBOX_ARM_CMD_3;               /**< 8 Arm command 3 */
    volatile       uint32_t MAILBOX_ARM_STATUS_1;            /**< C ARM_STATUS_1 */
    volatile       uint32_t MAILBOX_ARM_STATUS_2;            /**< 10 ARM_STATUS_2 */
    volatile       uint32_t MAILBOX_ARM_STATUS_3;            /**< 14 ARM_STATUS_3 */
    volatile       uint32_t MAILBOX_ARM_STATUS_4;            /**< 18 ARM_STATUS_4 */
    volatile       uint32_t MAILBOX_ARM_GPIO_VAL;            /**< 1C ARM_GPIO_VAL */
    volatile       uint32_t MAILBOX_ARM_MEM_READ_ADDR;       /**< 20 No description provided */
    volatile       uint32_t MAILBOX_ARM_MEM_LENGTH;          /**< 24 No description provided */
    volatile       uint32_t MAILBOX_ARM_ANALOG_GPIO_VAL;     /**< 28 No description provided */
} ADI_NEVIS_SYS2_MAILBOX_AHB_TypeDef;


#define ADI_SYS2_ARM_CMD_MAILBOX_BASE       (0X49000000U)    /* Base address of sys2_arm_cmd_mailbox: Description Not Available*/
#define pADI_SYS2_ARM_CMD_MAILBOX           ((ADI_NEVIS_SYS2_MAILBOX_AHB_TypeDef *) ADI_SYS2_ARM_CMD_MAILBOX_BASE )    /* Pointer to Description Not Available (sys2_arm_cmd_mailbox)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_MAILBOX_AHB_DEVICE_H_ */

#ifndef ADI_INT_CONTROLLER1_AHB_DEVICE_H_
#define ADI_INT_CONTROLLER1_AHB_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_INT_CONTROLLER1_AHB_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_INT_CONTROLLER1_AHB_TypeDef
{
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK0;      /**< 0 INT1_MASK0 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK1;      /**< 4 INT1_MASK1 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK2;      /**< 8 INT1_MASK2 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK3;      /**< C INT1_MASK3 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK4;      /**< 10 INT1_MASK4 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK5;      /**< 14 INT1_MASK5 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK6;      /**< 18 INT1_MASK6 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK7;      /**< 1C INT1_MASK7 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK8;      /**< 20 INT1_MASK8 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK9;      /**< 24 INT1_MASK9 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK10;     /**< 28 INT1_MASK10 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK11;     /**< 2C INT1_MASK11 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK12;     /**< 30 INT1_MASK12 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK13;     /**< 34 INT1_MASK13 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK14;     /**< 38 INT1_MASK14 */
    volatile       uint32_t INT_CONTROLLER1_INT1_MASK15;     /**< 3C INT1_MASK15 */
    volatile       uint32_t INT_CONTROLLER1_INT1_STATUS_ACK; /**< 40 INT1_STATUS_ACK */
    volatile       uint32_t INT_CONTROLLER1_INT1_FLAG;       /**< 44 INT1_FLAG */
    volatile       uint32_t INT_CONTROLLER1_INT1_KEY_ADDR;   /**< 48 INT1_KEY_ADDR */
    volatile       uint32_t INT_CONTROLLER1_INT1_POS_MASK;   /**< 4C INT1_POS_MASK */
    volatile       uint32_t INT_CONTROLLER1_INT1_NEG_MASK;   /**< 50 INT1_NEG_MASK */
} ADI_INT_CONTROLLER1_AHB_TypeDef;


#define ADI_SYS2_INT_CTRL1_BASE             (0X50000000U)    /* Base address of sys2_int_ctrl1: Description Not Available*/
#define pADI_SYS2_INT_CTRL1                 ((ADI_INT_CONTROLLER1_AHB_TypeDef *) ADI_SYS2_INT_CTRL1_BASE )    /* Pointer to Description Not Available (sys2_int_ctrl1)*/
#define ADI_SYS2_INT_CTRL2_BASE             (0X50010000U)    /* Base address of sys2_int_ctrl2: Description Not Available*/
#define pADI_SYS2_INT_CTRL2                 ((ADI_INT_CONTROLLER1_AHB_TypeDef *) ADI_SYS2_INT_CTRL2_BASE )    /* Pointer to Description Not Available (sys2_int_ctrl2)*/
#define ADI_SYS2_INT_CTRL3_BASE             (0X50020000U)    /* Base address of sys2_int_ctrl3: Description Not Available*/
#define pADI_SYS2_INT_CTRL3                 ((ADI_INT_CONTROLLER1_AHB_TypeDef *) ADI_SYS2_INT_CTRL3_BASE )    /* Pointer to Description Not Available (sys2_int_ctrl3)*/
#define ADI_SYS2_INT_CTRL4_BASE             (0X50030000U)    /* Base address of sys2_int_ctrl4: Description Not Available*/
#define pADI_SYS2_INT_CTRL4                 ((ADI_INT_CONTROLLER1_AHB_TypeDef *) ADI_SYS2_INT_CTRL4_BASE )    /* Pointer to Description Not Available (sys2_int_ctrl4)*/

#endif  /* end ifndef ADI_INT_CONTROLLER1_AHB_DEVICE_H_ */

#ifndef ADI_WATCHDOG_TIMER_AHB_DEVICE_H_
#define ADI_WATCHDOG_TIMER_AHB_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_WATCHDOG_TIMER_AHB_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_WATCHDOG_TIMER_AHB_TypeDef
{
    volatile       uint32_t WATCHDOG_TIMER_WD_LOAD;          /**< 0 WD_LOAD */
    volatile       uint32_t WATCHDOG_TIMER_WD_CON;           /**< 4 WD_CON */
    volatile       uint32_t WATCHDOG_TIMER_WD_VAL;           /**< 8 WD_VAL */
} ADI_WATCHDOG_TIMER_AHB_TypeDef;


#define ADI_SYS2_WATCHDOG_TIMER_BASE        (0X52000000U)    /* Base address of sys2_watchdog_timer: Description Not Available*/
#define pADI_SYS2_WATCHDOG_TIMER            ((ADI_WATCHDOG_TIMER_AHB_TypeDef *) ADI_SYS2_WATCHDOG_TIMER_BASE )    /* Pointer to Description Not Available (sys2_watchdog_timer)*/

#endif  /* end ifndef ADI_WATCHDOG_TIMER_AHB_DEVICE_H_ */

#ifndef ADI_SEMAPHORE_AHB_DEVICE_H_
#define ADI_SEMAPHORE_AHB_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_SEMAPHORE_AHB_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_SEMAPHORE_AHB_TypeDef
{
    volatile       uint32_t SEMAPHORE_SEMAPHORE;             /**< 0 Semaphore register */
} ADI_SEMAPHORE_AHB_TypeDef;


#define ADI_SYS2_SEMAPHORE0_BASE            (0X60000000U)    /* Base address of sys2_semaphore0: Description Not Available*/
#define pADI_SYS2_SEMAPHORE0                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE0_BASE )    /* Pointer to Description Not Available (sys2_semaphore0)*/
#define ADI_SYS2_SEMAPHORE1_BASE            (0X60100000U)    /* Base address of sys2_semaphore1: Description Not Available*/
#define pADI_SYS2_SEMAPHORE1                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE1_BASE )    /* Pointer to Description Not Available (sys2_semaphore1)*/
#define ADI_SYS2_SEMAPHORE2_BASE            (0X60200000U)    /* Base address of sys2_semaphore2: Description Not Available*/
#define pADI_SYS2_SEMAPHORE2                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE2_BASE )    /* Pointer to Description Not Available (sys2_semaphore2)*/
#define ADI_SYS2_SEMAPHORE3_BASE            (0X60300000U)    /* Base address of sys2_semaphore3: Description Not Available*/
#define pADI_SYS2_SEMAPHORE3                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE3_BASE )    /* Pointer to Description Not Available (sys2_semaphore3)*/
#define ADI_SYS2_SEMAPHORE4_BASE            (0X60400000U)    /* Base address of sys2_semaphore4: Description Not Available*/
#define pADI_SYS2_SEMAPHORE4                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE4_BASE )    /* Pointer to Description Not Available (sys2_semaphore4)*/
#define ADI_SYS2_SEMAPHORE5_BASE            (0X60500000U)    /* Base address of sys2_semaphore5: Description Not Available*/
#define pADI_SYS2_SEMAPHORE5                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE5_BASE )    /* Pointer to Description Not Available (sys2_semaphore5)*/
#define ADI_SYS2_SEMAPHORE6_BASE            (0X60600000U)    /* Base address of sys2_semaphore6: Description Not Available*/
#define pADI_SYS2_SEMAPHORE6                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE6_BASE )    /* Pointer to Description Not Available (sys2_semaphore6)*/
#define ADI_SYS2_SEMAPHORE7_BASE            (0X60700000U)    /* Base address of sys2_semaphore7: Description Not Available*/
#define pADI_SYS2_SEMAPHORE7                ((ADI_SEMAPHORE_AHB_TypeDef *) ADI_SYS2_SEMAPHORE7_BASE )    /* Pointer to Description Not Available (sys2_semaphore7)*/

#endif  /* end ifndef ADI_SEMAPHORE_AHB_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_FIFO2MEM_DEVICE_H_
#define ADI_NEVIS_SYS2_FIFO2MEM_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_FIFO2MEM_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_FIFO2MEM_TypeDef
{
    volatile       uint32_t CTRL_CTRL;                       /**< 0 CTRL */
    volatile       uint32_t CTRL_CTRL_IRQ;                   /**< 4 CTRL_IRQ_MASK */
    volatile       uint32_t CTRL_CTRL_IRQ_STATUS;            /**< 8 CTRL_IRQ_STATUS */
    volatile       uint32_t FIFO_FIFO_CTRL;                  /**< C FIFO_CTRL */
    volatile       uint32_t FIFO_FIFO_I_DATA;                /**< 10 FIFO_I_DATA */
    volatile       uint32_t FIFO_FIFO_Q_DATA;                /**< 14 FIFO_I_DATA */
    volatile       uint32_t FIFO_FIFO_STATUS;                /**< 18 FIFO_STATUS */
    volatile       uint32_t FORMATING_DATA_I_Q_FORMAT;       /**< 1C DATA_I_Q_FORMAT */
    volatile       uint32_t PACKING_SYMB_PACK_CTRL;          /**< 20 SYMB_PACK_CTRL */
    volatile       uint32_t DMA_DMA_CTRL0;                   /**< 24 DMA_CTRL0 */
    volatile       uint32_t DMA_DMA_CTRL1;                   /**< 28 DMA_CTRL1 */
    volatile       uint32_t DMA_DMA_CTRL2;                   /**< 2C DMA_CTRL2 */
    volatile       uint32_t DMA_DMA_NUM;                     /**< 30 DMA_NUM */
    volatile       uint32_t DMA_DMA_I_DEST;                  /**< 34 DMA_I_DEST */
    volatile       uint32_t DMA_DMA_Q_DEST;                  /**< 38 DMA_Q_DEST */
    volatile       uint32_t DMA_DMA_I_DEST2;                 /**< 3C DMA_I_DEST2 */
    volatile       uint32_t DMA_DMA_Q_DEST2;                 /**< 40 DMA_Q_DEST2 */
    volatile       uint32_t DMA_DMA_BLOCK_COUNTER;           /**< 44 DMA_CTRL_BLOCK_COUNTER */
    volatile       uint32_t DMA_DMA_CTRL_SAMPLE_COUNTER;     /**< 48 DMA_CTRL_SAMPLE_COUNTER */
    volatile       uint32_t DMA_DMA_SAMPLE_COUNTER_STATUS;   /**< 4C DMA_SAMPLE_COUNTER_STATUS */
    volatile       uint32_t DMA_DMA_STATE;                   /**< 50 DMA_STATE */
    volatile       uint32_t DMA_DMA_CURR_I_DEST_ADDR;        /**< 54 DMA_CURR_I_DEST */
    volatile       uint32_t DMA_DMA_CURR_Q_DEST_ADDR;        /**< 58 DMA_CURR_Q_DEST */
} ADI_NEVIS_SYS2_FIFO2MEM_TypeDef;


#define ADI_SYS2_RX1_FIFO2MEM_BASE          (0X60800000U)    /* Base address of sys2_rx1_fifo2mem: Description Not Available*/
#define pADI_SYS2_RX1_FIFO2MEM              ((ADI_NEVIS_SYS2_FIFO2MEM_TypeDef *) ADI_SYS2_RX1_FIFO2MEM_BASE )    /* Pointer to Description Not Available (sys2_rx1_fifo2mem)*/
#define ADI_SYS2_RX_NB_FIFO2MEM_BASE        (0X60A00000U)    /* Base address of sys2_rx_nb_fifo2mem: Description Not Available*/
#define pADI_SYS2_RX_NB_FIFO2MEM            ((ADI_NEVIS_SYS2_FIFO2MEM_TypeDef *) ADI_SYS2_RX_NB_FIFO2MEM_BASE )    /* Pointer to Description Not Available (sys2_rx_nb_fifo2mem)*/
#define ADI_SYS2_RX_NB_DP2_FIFO2MEM_BASE    (0X60B00000U)    /* Base address of sys2_rx_nb_dp2_fifo2mem: Description Not Available*/
#define pADI_SYS2_RX_NB_DP2_FIFO2MEM        ((ADI_NEVIS_SYS2_FIFO2MEM_TypeDef *) ADI_SYS2_RX_NB_DP2_FIFO2MEM_BASE )    /* Pointer to Description Not Available (sys2_rx_nb_dp2_fifo2mem)*/
#define ADI_SYS2_TX_FIFO2MEM_BASE           (0X60D00000U)    /* Base address of sys2_tx_fifo2mem: Description Not Available*/
#define pADI_SYS2_TX_FIFO2MEM               ((ADI_NEVIS_SYS2_FIFO2MEM_TypeDef *) ADI_SYS2_TX_FIFO2MEM_BASE )    /* Pointer to Description Not Available (sys2_tx_fifo2mem)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_FIFO2MEM_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_MEM2FIFO_DEVICE_H_
#define ADI_NEVIS_SYS2_MEM2FIFO_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_MEM2FIFO_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_MEM2FIFO_TypeDef
{
    volatile       uint32_t CTRL_CTRL;                       /**< 0 CTRL */
    volatile       uint32_t CTRL_CTRL_IRQ;                   /**< 4 CTRL_IRQ_MASK */
    volatile       uint32_t CTRL_CTRL_IRQ_STATUS;            /**< 8 CTRL_IRQ_STATUS */
    volatile       uint32_t FIFO_FIFO_CTRL;                  /**< C FIFO_CTRL */
    volatile       uint32_t FIFO_FIFO_DEFAULT_IDATA_OUT;     /**< 10 FIFO_DEFAULT_IDATA_OUT */
    volatile       uint32_t FIFO_FIFO_DEFAULT_QDATA_OUT;     /**< 14 FIFO_DEFAULT_QDATA_OUT */
    volatile       uint32_t FIFO_FIFO_I_DATA;                /**< 18 FIFO_I_DATA */
    volatile       uint32_t FIFO_FIFO_Q_DATA;                /**< 1C FIFO_I_DATA */
    volatile       uint32_t FIFO_FIFO_STATUS;                /**< 20 FIFO_STATUS */
    volatile       uint32_t FORMATING_DATA_I_Q_FORMAT;       /**< 24 DATA_I_Q_FORMAT */
    volatile       uint32_t UNPACKING_SYMB_UNPACK_CTRL;      /**< 28 SYMB_PACK_CTRL */
    volatile       uint32_t DMA_DMA_CTRL0;                   /**< 2C DMA_CTRL0 */
    volatile       uint32_t DMA_DMA_CTRL1;                   /**< 30 DMA_CTRL1 */
    volatile       uint32_t DMA_DMA_CTRL2;                   /**< 34 DMA_CTRL2 */
    volatile       uint32_t DMA_DMA_NUM;                     /**< 38 DMA_NUM */
    volatile       uint32_t DMA_DMA_I_SOURCE;                /**< 3C DMA_I_SOURCE */
    volatile       uint32_t DMA_DMA_Q_SOURCE;                /**< 40 DMA_Q_SOURCE */
    volatile       uint32_t DMA_DMA_I_SOURCE2;               /**< 44 DMA_I_SOURCE2 */
    volatile       uint32_t DMA_DMA_Q_SOURCE2;               /**< 48 DMA_Q_SOURCE2 */
    volatile       uint32_t DMA_DMA_BLOCK_COUNTER;           /**< 4C DMA_BLOCK_COUNTER */
    volatile       uint32_t DMA_DMA_CTRL_SAMPLE_COUNTER;     /**< 50 DMA_CTRL_SAMPLE_COUNTER */
    volatile       uint32_t DMA_DMA_SAMPLE_COUNTER_STATUS;   /**< 54 DMA_SAMPLE_COUNTER_STATUS */
    volatile       uint32_t DMA_DMA_STATE;                   /**< 58 DMA_STATE */
    volatile       uint32_t DMA_DMA_CURR_I_DEST_ADDR;        /**< 5C DMA_CURR_I_DEST */
    volatile       uint32_t DMA_DMA_CURR_Q_DEST_ADDR;        /**< 60 DMA_CURR_Q_DEST */
} ADI_NEVIS_SYS2_MEM2FIFO_TypeDef;


#define ADI_SYS2_RX1_MEM2FIFO_BASE          (0X60900000U)    /* Base address of sys2_rx1_mem2fifo: Description Not Available*/
#define pADI_SYS2_RX1_MEM2FIFO              ((ADI_NEVIS_SYS2_MEM2FIFO_TypeDef *) ADI_SYS2_RX1_MEM2FIFO_BASE )    /* Pointer to Description Not Available (sys2_rx1_mem2fifo)*/
#define ADI_SYS2_RX_NB_MEM2FIFO_BASE        (0X60C00000U)    /* Base address of sys2_rx_nb_mem2fifo: Description Not Available*/
#define pADI_SYS2_RX_NB_MEM2FIFO            ((ADI_NEVIS_SYS2_MEM2FIFO_TypeDef *) ADI_SYS2_RX_NB_MEM2FIFO_BASE )    /* Pointer to Description Not Available (sys2_rx_nb_mem2fifo)*/
#define ADI_SYS2_TX_MEM2FIFO_BASE           (0X60E00000U)    /* Base address of sys2_tx_mem2fifo: Description Not Available*/
#define pADI_SYS2_TX_MEM2FIFO               ((ADI_NEVIS_SYS2_MEM2FIFO_TypeDef *) ADI_SYS2_TX_MEM2FIFO_BASE )    /* Pointer to Description Not Available (sys2_tx_mem2fifo)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_MEM2FIFO_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_AHB2AHB_WRITE_DEVICE_H_
#define ADI_NEVIS_SYS2_AHB2AHB_WRITE_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_AHB2AHB_WRITE_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_AHB2AHB_WRITE_TypeDef
{
    volatile       uint32_t AHB_TO_AHB_WRITE_WRITE_DATA;     /**< 0 Arm command 1 */
    volatile       uint32_t AHB_TO_AHB_WRITE_START_WRITE_DEST_ADDR; /**< 4 Arm command 2 */
    volatile       uint32_t AHB_TO_AHB_WRITE_AUTO_INCR;      /**< 8 Arm command 3 */
    volatile       uint32_t AHB_TO_AHB_WRITE_TRANSFER_SIZE;  /**< C No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_IRQ_CFG;        /**< 10 No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_IRQ_STATUS;     /**< 14 ARM_STATUS_1 */
    volatile       uint32_t AHB_TO_AHB_WRITE_WRITE_DATA32;   /**< 18 No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_WRITE_DATA16;   /**< 1C No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_WRITE_DATA8;    /**< 20 No description provided */
} ADI_NEVIS_SYS2_AHB2AHB_WRITE_TypeDef;


#define ADI_SYS2_AHB2AHB_WRITE_BASE         (0X61000000U)    /* Base address of sys2_ahb2ahb_write: Description Not Available*/
#define pADI_SYS2_AHB2AHB_WRITE             ((ADI_NEVIS_SYS2_AHB2AHB_WRITE_TypeDef *) ADI_SYS2_AHB2AHB_WRITE_BASE )    /* Pointer to Description Not Available (sys2_ahb2ahb_write)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_AHB2AHB_WRITE_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_AHB2AHB_READ_DEVICE_H_
#define ADI_NEVIS_SYS2_AHB2AHB_READ_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_AHB2AHB_READ_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_AHB2AHB_READ_TypeDef
{
    volatile       uint32_t AHB_TO_AHB_WRITE_READ_DATA;      /**< 0 Arm command 1 */
    volatile       uint32_t AHB_TO_AHB_WRITE_START_READ_SOURCE_ADDR; /**< 4 Arm command 2 */
    volatile       uint32_t AHB_TO_AHB_WRITE_AUTO_INCR;      /**< 8 Arm command 3 */
    volatile       uint32_t AHB_TO_AHB_WRITE_TRANSFER_SIZE;  /**< C No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_IRQ_CFG;        /**< 10 No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_IRQ_STATUS;     /**< 14 ARM_STATUS_1 */
    volatile       uint32_t AHB_TO_AHB_WRITE_READ_DATA32;    /**< 18 No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_READ_DATA16;    /**< 1C No description provided */
    volatile       uint32_t AHB_TO_AHB_WRITE_READ_DATA8;     /**< 20 No description provided */
} ADI_NEVIS_SYS2_AHB2AHB_READ_TypeDef;


#define ADI_SYS2_AHB2AHB_READ_BASE          (0X62000000U)    /* Base address of sys2_ahb2ahb_read: Description Not Available*/
#define pADI_SYS2_AHB2AHB_READ              ((ADI_NEVIS_SYS2_AHB2AHB_READ_TypeDef *) ADI_SYS2_AHB2AHB_READ_BASE )    /* Pointer to Description Not Available (sys2_ahb2ahb_read)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_AHB2AHB_READ_DEVICE_H_ */

#ifndef ADI_NEVIS_EVENT_SCHEDULER_DEVICE_H_
#define ADI_NEVIS_EVENT_SCHEDULER_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_EVENT_SCHEDULER_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_EVENT_SCHEDULER_TypeDef
{
    volatile       uint32_t SCHEDULER_ENABLE;                /**< 0 ENABLE */
    volatile       uint32_t SCHEDULER_START;                 /**< 4 START */
    volatile       uint32_t SCHEDULER_START_PROG0;           /**< 8 START_PROG */
    volatile       uint32_t SCHEDULER_START_PROG1;           /**< C START_PROG */
    volatile       uint32_t SCHEDULER_START_PROG2;           /**< 10 START_PROG */
    volatile       uint32_t SCHEDULER_START_PROG3;           /**< 14 START_PROG */
    volatile       uint32_t SCHEDULER_GOTO_PROG;             /**< 18 GOTO_PROG */
    volatile       uint32_t SCHEDULER_SAMPLE_CLK_PROG_VAL;   /**< 1C SAMPLE_CLK_PROG_VAL */
    volatile       uint32_t SCHEDULER_COUNTER0_PROG_VAL;     /**< 20 COUNTER_PROG */
    volatile       uint32_t SCHEDULER_COUNTER1_PROG_VAL;     /**< 24 COUNTER_PROG */
    volatile       uint32_t SCHEDULER_ENABLE_EVENT_SEL;      /**< 28 EVENT_PROG */
    volatile       uint32_t SCHEDULER_ENABLE_EVENT;          /**< 2C EVENT_PROG */
    volatile       uint32_t SCHEDULER_ENABLE_EVENT_SYNC;     /**< 30 EVENT_PROG */
    volatile       uint32_t SCHEDULER_ENABLE_EVENT_MASK;     /**< 34 EVENT_MASK */
    volatile       uint32_t SCHEDULER_ENABLE_EVENT_MASK_SYNC; /**< 38 EVENT_MASK_SYNC */
    volatile       uint32_t SCHEDULER_RESYNC;                /**< 3C RESYNC_PROG */
    volatile       uint32_t SCHEDULER_REF_TIMER_SYNC_OFFSET; /**< 40 RESYNC_PROG */
    volatile       uint32_t SCHEDULER_IRQ_STATUS;            /**< 44 IRQ STATUS */
    volatile       uint32_t SCHEDULER_STATUS;                /**< 48 STATUS */
    volatile       uint32_t SCHEDULER_ADDR_OF_INSTR_ERROR;   /**< 4C STATUS */
} ADI_NEVIS_EVENT_SCHEDULER_TypeDef;


#define ADI_SYS2_EVENT_SCHEDULER_1_BASE     (0X63000000U)    /* Base address of sys2_event_scheduler_1: Description Not Available*/
#define pADI_SYS2_EVENT_SCHEDULER_1         ((ADI_NEVIS_EVENT_SCHEDULER_TypeDef *) ADI_SYS2_EVENT_SCHEDULER_1_BASE )    /* Pointer to Description Not Available (sys2_event_scheduler_1)*/
#define ADI_SYS2_EVENT_SCHEDULER_2_BASE     (0X63001000U)    /* Base address of sys2_event_scheduler_2: Description Not Available*/
#define pADI_SYS2_EVENT_SCHEDULER_2         ((ADI_NEVIS_EVENT_SCHEDULER_TypeDef *) ADI_SYS2_EVENT_SCHEDULER_2_BASE )    /* Pointer to Description Not Available (sys2_event_scheduler_2)*/
#define ADI_SYS2_EVENT_SCHEDULER_3_BASE     (0X63002000U)    /* Base address of sys2_event_scheduler_3: Description Not Available*/
#define pADI_SYS2_EVENT_SCHEDULER_3         ((ADI_NEVIS_EVENT_SCHEDULER_TypeDef *) ADI_SYS2_EVENT_SCHEDULER_3_BASE )    /* Pointer to Description Not Available (sys2_event_scheduler_3)*/

#endif  /* end ifndef ADI_NEVIS_EVENT_SCHEDULER_DEVICE_H_ */

#ifndef ADI_NEVIS_PU_MATH_DEVICE_H_
#define ADI_NEVIS_PU_MATH_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_PU_MATH_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_PU_MATH_TypeDef
{
    volatile       uint32_t PU_MATH_ARCTAN_DATA;             /**< 0 ARCTAN_DATA */
    volatile       uint32_t PU_MATH_ARCTAN_RESULT;           /**< 4 ARCTAN_RESULT */
    volatile       uint32_t PU_MATH_ARCTAN_STATUS;           /**< 8 ARCTAN_STATUS */
    volatile const uint8_t RESERVED0[88];                  
    volatile       uint32_t PU_MATH_MAC16_2_DATA;            /**< 64 MAC16_2_DATA */
    volatile       uint32_t PU_MATH_MAC16_2_ACC;             /**< 68 MAC16_2_ACC */
    volatile       uint32_t PU_MATH_MAC16_2_RESULT;          /**< 6C MAC16_2_RESULT */
    volatile       uint32_t PU_MATH_MAC16_2_STATUS;          /**< 70 MAC16_2_STATUS */
} ADI_NEVIS_PU_MATH_TypeDef;


#define ADI_SYS2_PU_MATH_BASE               (0X64000000U)    /* Base address of sys2_pu_math: Description Not Available*/
#define pADI_SYS2_PU_MATH                   ((ADI_NEVIS_PU_MATH_TypeDef *) ADI_SYS2_PU_MATH_BASE )    /* Pointer to Description Not Available (sys2_pu_math)*/

#endif  /* end ifndef ADI_NEVIS_PU_MATH_DEVICE_H_ */

#ifndef ADI_UART_DEVICE_H_
#define ADI_UART_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_UART_TypeDef
 *  \brief UART
 *  ======================================================================== */
typedef struct _ADI_UART_TypeDef
{
    volatile       uint32_t UART_HDR_REVID;                  /**< 0 No description provided */
    volatile       uint32_t UART_HDR_CTL;                    /**< 4 No description provided */
    volatile       uint32_t UART_HDR_STAT;                   /**< 8 No description provided */
    volatile       uint32_t UART_HDR_SCR;                    /**< C No description provided */
    volatile       uint32_t UART_HDR_CLK;                    /**< 10 No description provided */
    volatile       uint32_t UART_HDR_IMSK;                   /**< 14 No description provided */
    volatile       uint32_t UART_HDR_IMSK_SET;               /**< 18 No description provided */
    volatile       uint32_t UART_HDR_IMSK_CLR;               /**< 1C No description provided */
    volatile       uint32_t UART_HDR_RBR;                    /**< 20 No description provided */
    volatile       uint32_t UART_HDR_THR;                    /**< 24 No description provided */
    volatile       uint32_t UART_HDR_TAIP;                   /**< 28 No description provided */
    volatile       uint32_t UART_HDR_TSR;                    /**< 2C No description provided */
    volatile       uint32_t UART_HDR_RSR;                    /**< 30 No description provided */
    volatile       uint32_t UART_HDR_TXCNT;                  /**< 34 No description provided */
    volatile       uint32_t UART_HDR_RXCNT;                  /**< 38 No description provided */
} ADI_UART_TypeDef;


#define ADI_SYS2_APB_UART_BASE              (0X66000000U)    /* Base address of sys2_apb_uart: Description Not Available*/
#define pADI_SYS2_APB_UART                  ((ADI_UART_TypeDef *) ADI_SYS2_APB_UART_BASE )    /* Pointer to Description Not Available (sys2_apb_uart)*/
#define ADI_SYS2_APB_UART2_BASE             (0X66001000U)    /* Base address of sys2_apb_uart2: Description Not Available*/
#define pADI_SYS2_APB_UART2                 ((ADI_UART_TypeDef *) ADI_SYS2_APB_UART2_BASE )    /* Pointer to Description Not Available (sys2_apb_uart2)*/

#endif  /* end ifndef ADI_UART_DEVICE_H_ */

#ifndef ADI_QSPI_DEVICE_H_
#define ADI_QSPI_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_QSPI_TypeDef
 *  \brief Serial Peripheral Interface
 *  ======================================================================== */
typedef struct _ADI_QSPI_TypeDef
{
    volatile       uint32_t REGMAP1_REVID;                   /**< 0 Revision ID Register */
    volatile       uint32_t REGMAP1_CTL;                     /**< 4 Control Register */
    volatile       uint32_t REGMAP1_RXCTL;                   /**< 8 Receive Control Register */
    volatile       uint32_t REGMAP1_TXCTL;                   /**< C Transmit Control Register */
    volatile       uint32_t REGMAP1_CLK;                     /**< 10 Clock Rate Register */
    volatile       uint32_t REGMAP1_DLY;                     /**< 14 Delay Register */
    volatile       uint32_t REGMAP1_SLVSEL;                  /**< 18 Slave Select Register */
    volatile       uint32_t REGMAP1_RWC;                     /**< 1C Received Word Count Register */
    volatile       uint32_t REGMAP1_RWCR;                    /**< 20 Received Word Count Reload Register */
    volatile       uint32_t REGMAP1_TWC;                     /**< 24 Transmitted Word Count Register */
    volatile       uint32_t REGMAP1_TWCR;                    /**< 28 Transmitted Word Count Reload Register */
    volatile const uint8_t RESERVED0[4];                   
    volatile       uint32_t REGMAP1_IMSK;                    /**< 30 Interrupt Mask Register */
    volatile       uint32_t REGMAP1_IMSK_CLR;                /**< 34 Interrupt Mask Clear Register */
    volatile       uint32_t REGMAP1_IMSK_SET;                /**< 38 Interrupt Mask Set Register */
    volatile const uint8_t RESERVED1[4];                   
    volatile       uint32_t REGMAP1_STAT;                    /**< 40 Status Register */
    volatile       uint32_t REGMAP1_ILAT;                    /**< 44 Masked Interrupt Condition Register */
    volatile       uint32_t REGMAP1_ILAT_CLR;                /**< 48 Masked Interrupt Clear Register */
    volatile const uint8_t RESERVED2[4];                   
    volatile       uint32_t REGMAP1_RFIFO;                   /**< 50 Receive FIFO Data Register */
    volatile const uint8_t RESERVED3[4];                   
    volatile       uint32_t REGMAP1_TFIFO;                   /**< 58 Transmit FIFO Data Register */
    volatile const uint8_t RESERVED4[4];                   
    volatile       uint32_t REGMAP1_MMRDH;                   /**< 60 Memory Mapped Read Header */
    volatile       uint32_t REGMAP1_MMTOP;                   /**< 64 SPI Memory Top Address */
} ADI_QSPI_TypeDef;


#define ADI_SYS2_APB_QSPI_BASE              (0X66002000U)    /* Base address of sys2_apb_qspi: Description Not Available*/
#define pADI_SYS2_APB_QSPI                  ((ADI_QSPI_TypeDef *) ADI_SYS2_APB_QSPI_BASE )    /* Pointer to Description Not Available (sys2_apb_qspi)*/

#endif  /* end ifndef ADI_QSPI_DEVICE_H_ */

#ifndef ADI_I2C_DEVICE_H_
#define ADI_I2C_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_I2C_TypeDef
 *  \brief I2C Master/Slave
 *  ======================================================================== */
typedef struct _ADI_I2C_TypeDef
{
    volatile       uint32_t REGMAP1_MCTL;                    /**< 0 Master control */
    volatile       uint32_t REGMAP1_MSTAT;                   /**< 4 Master status */
    volatile       uint32_t REGMAP1_MRX;                     /**< 8 Master receive data */
    volatile       uint32_t REGMAP1_MTX;                     /**< C Master transmit data */
    volatile       uint32_t REGMAP1_MRXCNT;                  /**< 10 Master receive data count */
    volatile       uint32_t REGMAP1_MCRXCNT;                 /**< 14 Master current receive data count */
    volatile       uint32_t REGMAP1_ADDR1;                   /**< 18 1st master address byte */
    volatile       uint32_t REGMAP1_ADDR2;                   /**< 1C 2nd master address byte */
    volatile       uint32_t REGMAP1_BYT;                     /**< 20 Start byte */
    volatile       uint32_t REGMAP1_DIV;                     /**< 24 Serial clock period divisor */
    volatile       uint32_t REGMAP1_SCTL;                    /**< 28 Slave control */
    volatile       uint32_t REGMAP1_SSTAT;                   /**< 2C Slave I2C Status/Error/IRQ */
    volatile       uint32_t REGMAP1_SRX;                     /**< 30 Slave receive */
    volatile       uint32_t REGMAP1_STX;                     /**< 34 Slave transmit */
    volatile       uint32_t REGMAP1_ALT;                     /**< 38 Hardware general call ID */
    volatile       uint32_t REGMAP1_ID0;                     /**< 3C 1st slave address device ID */
    volatile       uint32_t REGMAP1_ID1;                     /**< 40 2nd slave address device ID */
    volatile       uint32_t REGMAP1_ID2;                     /**< 44 3rd slave address device ID */
    volatile       uint32_t REGMAP1_ID3;                     /**< 48 4th slave address device ID */
    volatile       uint32_t REGMAP1_STAT;                    /**< 4C Master and slave FIFO status */
    volatile       uint32_t REGMAP1_SHCTL;                   /**< 50 Shared control */
    volatile       uint32_t REGMAP1_TCTL;                    /**< 54 Timing Control Register */
    volatile       uint32_t REGMAP1_ASTRETCH_SCL;            /**< 58 Automatic stretch SCL register */
} ADI_I2C_TypeDef;


#define ADI_SYS2_APB_I2CF_BASE              (0X66003000U)    /* Base address of sys2_apb_i2cf: Description Not Available*/
#define pADI_SYS2_APB_I2CF                  ((ADI_I2C_TypeDef *) ADI_SYS2_APB_I2CF_BASE )    /* Pointer to Description Not Available (sys2_apb_i2cf)*/

#endif  /* end ifndef ADI_I2C_DEVICE_H_ */

#ifndef ADI_I2S_DEVICE_H_
#define ADI_I2S_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_I2S_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_I2S_TypeDef
{
    volatile       uint32_t REGMAP1_MCTRL;                   /**< 0 No description provided */
    volatile       uint32_t REGMAP1_MCFG_CLK;                /**< 4 No description provided */
    volatile       uint32_t REGMAP1_MCFG_FSYNC;              /**< 8 No description provided */
    volatile       uint32_t REGMAP1_MCFG_SLOT;               /**< C No description provided */
    volatile       uint32_t REGMAP1_MCFG;                    /**< 10 No description provided */
    volatile       uint32_t REGMAP1_DMAREQ;                  /**< 14 No description provided */
    volatile       uint32_t REGMAP1_DIN0;                    /**< 18 No description provided */
    volatile       uint32_t REGMAP1_DIN1;                    /**< 1C No description provided */
    volatile       uint32_t REGMAP1_DIN2;                    /**< 20 No description provided */
    volatile       uint32_t REGMAP1_DIN3;                    /**< 24 No description provided */
    volatile       uint32_t REGMAP1_DIN4;                    /**< 28 No description provided */
    volatile       uint32_t REGMAP1_DIN5;                    /**< 2C No description provided */
    volatile       uint32_t REGMAP1_DIN6;                    /**< 30 No description provided */
    volatile       uint32_t REGMAP1_DIN7;                    /**< 34 No description provided */
    volatile       uint32_t REGMAP1_DIN8;                    /**< 38 No description provided */
    volatile       uint32_t REGMAP1_DIN9;                    /**< 3C No description provided */
    volatile       uint32_t REGMAP1_DIN10;                   /**< 40 No description provided */
    volatile       uint32_t REGMAP1_DIN11;                   /**< 44 No description provided */
    volatile       uint32_t REGMAP1_DIN12;                   /**< 48 No description provided */
    volatile       uint32_t REGMAP1_DIN13;                   /**< 4C No description provided */
    volatile       uint32_t REGMAP1_DIN14;                   /**< 50 No description provided */
    volatile       uint32_t REGMAP1_DIN15;                   /**< 54 No description provided */
    volatile       uint32_t REGMAP1_DOUT0;                   /**< 58 No description provided */
    volatile       uint32_t REGMAP1_DOUT1;                   /**< 5C No description provided */
    volatile       uint32_t REGMAP1_DOUT2;                   /**< 60 No description provided */
    volatile       uint32_t REGMAP1_DOUT3;                   /**< 64 No description provided */
    volatile       uint32_t REGMAP1_DOUT4;                   /**< 68 No description provided */
    volatile       uint32_t REGMAP1_DOUT5;                   /**< 6C No description provided */
    volatile       uint32_t REGMAP1_DOUT6;                   /**< 70 No description provided */
    volatile       uint32_t REGMAP1_DOUT7;                   /**< 74 No description provided */
    volatile       uint32_t REGMAP1_DOUT8;                   /**< 78 No description provided */
    volatile       uint32_t REGMAP1_DOUT9;                   /**< 7C No description provided */
    volatile       uint32_t REGMAP1_DOUT10;                  /**< 80 No description provided */
    volatile       uint32_t REGMAP1_DOUT11;                  /**< 84 No description provided */
    volatile       uint32_t REGMAP1_DOUT12;                  /**< 88 No description provided */
    volatile       uint32_t REGMAP1_DOUT13;                  /**< 8C No description provided */
    volatile       uint32_t REGMAP1_DOUT14;                  /**< 90 No description provided */
    volatile       uint32_t REGMAP1_DOUT15;                  /**< 94 No description provided */
} ADI_I2S_TypeDef;


#define ADI_SYS2_APB_I2S0_BASE              (0X66004000U)    /* Base address of sys2_apb_i2s0: Description Not Available*/
#define pADI_SYS2_APB_I2S0                  ((ADI_I2S_TypeDef *) ADI_SYS2_APB_I2S0_BASE )    /* Pointer to Description Not Available (sys2_apb_i2s0)*/
#define ADI_SYS2_APB_I2S1_BASE              (0X66005000U)    /* Base address of sys2_apb_i2s1: Description Not Available*/
#define pADI_SYS2_APB_I2S1                  ((ADI_I2S_TypeDef *) ADI_SYS2_APB_I2S1_BASE )    /* Pointer to Description Not Available (sys2_apb_i2s1)*/

#endif  /* end ifndef ADI_I2S_DEVICE_H_ */

#ifndef ADI_DMA_DEVICE_H_
#define ADI_DMA_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_DMA_TypeDef
 *  \brief DMA
 *  ======================================================================== */
typedef struct _ADI_DMA_TypeDef
{
    volatile       uint32_t REGMAP1_DMASTA;                  /**< 0 DMA Status */
    volatile       uint32_t REGMAP1_DMACFG;                  /**< 4 DMA Configuration */
    volatile       uint32_t REGMAP1_DMAPDBPTR;               /**< 8 DMA channel primary control data base pointer */
    volatile       uint32_t REGMAP1_DMAADBPTR;               /**< C DMA channel alternate control data base pointer */
    volatile const uint8_t RESERVED0[4];                   
    volatile       uint32_t REGMAP1_DMASWREQ;                /**< 14 DMA channel software request */
    volatile const uint8_t RESERVED1[8];                   
    volatile       uint32_t REGMAP1_DMARMSKSET;              /**< 20 DMA channel request mask set */
    volatile       uint32_t REGMAP1_DMARMSKCLR;              /**< 24 DMA channel request mask clear */
    volatile       uint32_t REGMAP1_DMAENSET;                /**< 28 DMA channel enable set */
    volatile       uint32_t REGMAP1_DMAENCLR;                /**< 2C DMA channel enable clear */
    volatile       uint32_t REGMAP1_DMAALTSET;               /**< 30 DMA channel primary-alternate set */
    volatile       uint32_t REGMAP1_DMAALTCLR;               /**< 34 DMA channel primary-alternate clear */
    volatile       uint32_t REGMAP1_DMAPRISET;               /**< 38 DMA channel priority set */
    volatile       uint32_t REGMAP1_DMAPRICLR;               /**< 3C DMA channel priority clear */
    volatile const uint8_t RESERVED2[8];                   
    volatile       uint32_t REGMAP1_DMAERRCHNLCLR;           /**< 48 DMA per Channel Error Clear */
    volatile       uint32_t REGMAP1_DMAERRCLR;               /**< 4C DMA Bus Error Clear */
    volatile       uint32_t REGMAP1_DMAINVALIDDESCCLR;       /**< 50 DMA per Channel Invalid Descriptor Clear */
    volatile const uint8_t RESERVED3[1964];                
    volatile       uint32_t REGMAP1_DMABSSET;                /**< 800 DMA channel bytes swap enable set */
    volatile       uint32_t REGMAP1_DMABSCLR;                /**< 804 DMA channel bytes swap enable clear */
    volatile const uint8_t RESERVED4[8];                   
    volatile       uint32_t REGMAP1_DMASRCADSSET;            /**< 810 DMA channel source address decrement enable set */
    volatile       uint32_t REGMAP1_DMASRCADCLR;             /**< 814 DMA channel source address decrement enable clear */
    volatile       uint32_t REGMAP1_DMADSTADSET;             /**< 818 DMA channel destination address decrement enable set */
    volatile       uint32_t REGMAP1_DMADSTADCLR;             /**< 81C DMA channel destination address decrement enable clear */
    volatile const uint8_t RESERVED5[1984];                
    volatile       uint32_t REGMAP1_DMAREVID;                /**< FE0 DMA Controller Revision ID */
} ADI_DMA_TypeDef;


#define ADI_SYS2_APB_DMA0_BASE              (0X66006000U)    /* Base address of sys2_apb_dma0: Description Not Available*/
#define pADI_SYS2_APB_DMA0                  ((ADI_DMA_TypeDef *) ADI_SYS2_APB_DMA0_BASE )    /* Pointer to Description Not Available (sys2_apb_dma0)*/
#define ADI_SYS2_APB_DMA1_BASE              (0X66007000U)    /* Base address of sys2_apb_dma1: Description Not Available*/
#define pADI_SYS2_APB_DMA1                  ((ADI_DMA_TypeDef *) ADI_SYS2_APB_DMA1_BASE )    /* Pointer to Description Not Available (sys2_apb_dma1)*/

#endif  /* end ifndef ADI_DMA_DEVICE_H_ */

#ifndef ADI_NEVIS_SYS2_PU_DEVICE_H_
#define ADI_NEVIS_SYS2_PU_DEVICE_H_

/*! ========================================================================
 *  \struct ADI_NEVIS_SYS2_PU_TypeDef
 *  \brief Your module description, here.
 *  ======================================================================== */
typedef struct _ADI_NEVIS_SYS2_PU_TypeDef
{
    volatile       uint32_t CHANNEL_CHAN0_CURRENT_ADDR;      /**< 0 CHANNEL 0 */
    volatile       uint32_t CHANNEL_CHAN0_CFG;               /**< 4 CHANNEL 0 */
    volatile       uint32_t CHANNEL_CHAN0_START_ADDR;        /**< 8 CHANNEL 0 */
    volatile       uint32_t CHANNEL_CHAN0_CURRENT_ALT_ADDR;  /**< C CHANNEL 0 */
    volatile       uint32_t CHANNEL_CHAN0_START_ALT_ADDR;    /**< 10 CHANNEL 0 */
    volatile       uint32_t CHANNEL_CHAN0_DATA;              /**< 14 CHANNEL 0 */
    volatile       uint32_t CHANNEL_CHAN1_CURRENT_ADDR;      /**< 18 CHANNEL 1 */
    volatile       uint32_t CHANNEL_CHAN1_CFG;               /**< 1C CHANNEL 1 */
    volatile       uint32_t CHANNEL_CHAN1_START_ADDR;        /**< 20 CHANNEL 1 */
    volatile       uint32_t CHANNEL_CHAN1_CURRENT_ALT_ADDR;  /**< 24 CHANNEL 1 */
    volatile       uint32_t CHANNEL_CHAN1_START_ALT_ADDR;    /**< 28 CHANNEL 1 */
    volatile       uint32_t CHANNEL_CHAN1_DATA;              /**< 2C CHANNEL 1 */
    volatile       uint32_t CHANNEL_CHAN2_CURRENT_ADDR;      /**< 30 CHANNEL 2 */
    volatile       uint32_t CHANNEL_CHAN2_CFG;               /**< 34 CHANNEL 2 */
    volatile       uint32_t CHANNEL_CHAN2_START_ADDR;        /**< 38 CHANNEL 2 */
    volatile       uint32_t CHANNEL_CHAN2_CURRENT_ALT_ADDR;  /**< 3C CHANNEL 2 */
    volatile       uint32_t CHANNEL_CHAN2_START_ALT_ADDR;    /**< 40 CHANNEL 2 */
    volatile       uint32_t CHANNEL_CHAN2_DATA;              /**< 44 CHANNEL 2 */
    volatile       uint32_t CHANNEL_CHAN3_CURRENT_ADDR;      /**< 48 CHANNEL 3 */
    volatile       uint32_t CHANNEL_CHAN3_CFG;               /**< 4C CHANNEL 3 */
    volatile       uint32_t CHANNEL_CHAN3_START_ADDR;        /**< 50 CHANNEL 3 */
    volatile       uint32_t CHANNEL_CHAN3_CURRENT_ALT_ADDR;  /**< 54 CHANNEL 3 */
    volatile       uint32_t CHANNEL_CHAN3_START_ALT_ADDR;    /**< 58 CHANNEL 3 */
    volatile       uint32_t CHANNEL_CHAN3_DATA;              /**< 5C CHANNEL 3 */
    volatile       uint32_t CHANNEL_CHAN4_CURRENT_ADDR;      /**< 60 CHANNEL 4 */
    volatile       uint32_t CHANNEL_CHAN4_CFG;               /**< 64 CHANNEL 4 */
    volatile       uint32_t CHANNEL_CHAN4_START_ADDR;        /**< 68 CHANNEL 4 */
    volatile       uint32_t CHANNEL_CHAN4_CURRENT_ALT_ADDR;  /**< 6C CHANNEL 4 */
    volatile       uint32_t CHANNEL_CHAN4_START_ALT_ADDR;    /**< 70 CHANNEL 4 */
    volatile       uint32_t CHANNEL_CHAN4_DATA;              /**< 74 CHANNEL 4 */
    volatile       uint32_t CHANNEL_CHAN5_CURRENT_ADDR;      /**< 78 CHANNEL 5 */
    volatile       uint32_t CHANNEL_CHAN5_CFG;               /**< 7C CHANNEL 5 */
    volatile       uint32_t CHANNEL_CHAN5_START_ADDR;        /**< 80 CHANNEL 5 */
    volatile       uint32_t CHANNEL_CHAN5_CURRENT_ALT_ADDR;  /**< 84 CHANNEL 5 */
    volatile       uint32_t CHANNEL_CHAN5_START_ALT_ADDR;    /**< 88 CHANNEL 5 */
    volatile       uint32_t CHANNEL_CHAN5_DATA;              /**< 8C CHANNEL 5 */
    volatile       uint32_t CHANNEL_CHAN6_CURRENT_ADDR;      /**< 90 CHANNEL 6 */
    volatile       uint32_t CHANNEL_CHAN6_CFG;               /**< 94 CHANNEL 6 */
    volatile       uint32_t CHANNEL_CHAN6_START_ADDR;        /**< 98 CHANNEL 6 */
    volatile       uint32_t CHANNEL_CHAN6_CURRENT_ALT_ADDR;  /**< 9C CHANNEL 6 */
    volatile       uint32_t CHANNEL_CHAN6_START_ALT_ADDR;    /**< A0 CHANNEL 6 */
    volatile       uint32_t CHANNEL_CHAN6_DATA;              /**< A4 CHANNEL 6 */
    volatile       uint32_t CHANNEL_CHAN7_CURRENT_ADDR;      /**< A8 CHANNEL 7 */
    volatile       uint32_t CHANNEL_CHAN7_CFG;               /**< AC CHANNEL 7 */
    volatile       uint32_t CHANNEL_CHAN7_START_ADDR;        /**< B0 CHANNEL 7 */
    volatile       uint32_t CHANNEL_CHAN7_CURRENT_ALT_ADDR;  /**< B4 CHANNEL 7 */
    volatile       uint32_t CHANNEL_CHAN7_START_ALT_ADDR;    /**< B8 CHANNEL 7 */
    volatile       uint32_t CHANNEL_CHAN7_DATA;              /**< BC CHANNEL 7 */
    volatile       uint32_t CHANNEL_CHAN8_CURRENT_ADDR;      /**< C0 CHANNEL 8 */
    volatile       uint32_t CHANNEL_CHAN8_CFG;               /**< C4 CHANNEL 8 */
    volatile       uint32_t CHANNEL_CHAN8_START_ADDR;        /**< C8 CHANNEL 8 */
    volatile       uint32_t CHANNEL_CHAN8_CURRENT_ALT_ADDR;  /**< CC CHANNEL 8 */
    volatile       uint32_t CHANNEL_CHAN8_START_ALT_ADDR;    /**< D0 CHANNEL 8 */
    volatile       uint32_t CHANNEL_CHAN8_DATA;              /**< D4 CHANNEL 8 */
    volatile       uint32_t CHANNEL_CHAN9_CURRENT_ADDR;      /**< D8 CHANNEL 9 */
    volatile       uint32_t CHANNEL_CHAN9_CFG;               /**< DC CHANNEL 9 */
    volatile       uint32_t CHANNEL_CHAN9_START_ADDR;        /**< E0 CHANNEL 9 */
    volatile       uint32_t CHANNEL_CHAN9_CURRENT_ALT_ADDR;  /**< E4 CHANNEL 9 */
    volatile       uint32_t CHANNEL_CHAN9_START_ALT_ADDR;    /**< E8 CHANNEL 9 */
    volatile       uint32_t CHANNEL_CHAN9_DATA;              /**< EC CHANNEL 9 */
    volatile       uint32_t CHANNEL_CHAN10_CURRENT_ADDR;     /**< F0 CHANNEL 10 */
    volatile       uint32_t CHANNEL_CHAN10_CFG;              /**< F4 CHANNEL 10 */
    volatile       uint32_t CHANNEL_CHAN10_START_ADDR;       /**< F8 CHANNEL 10 */
    volatile       uint32_t CHANNEL_CHAN10_CURRENT_ALT_ADDR; /**< FC CHANNEL 10 */
    volatile       uint32_t CHANNEL_CHAN10_START_ALT_ADDR;   /**< 100 CHANNEL 10 */
    volatile       uint32_t CHANNEL_CHAN10_DATA;             /**< 104 CHANNEL 10 */
    volatile       uint32_t CHANNEL_CHAN11_CURRENT_ADDR;     /**< 108 CHANNEL 11 */
    volatile       uint32_t CHANNEL_CHAN11_CFG;              /**< 10C CHANNEL 11 */
    volatile       uint32_t CHANNEL_CHAN11_START_ADDR;       /**< 110 CHANNEL 11 */
    volatile       uint32_t CHANNEL_CHAN11_CURRENT_ALT_ADDR; /**< 114 CHANNEL 11 */
    volatile       uint32_t CHANNEL_CHAN11_START_ALT_ADDR;   /**< 118 CHANNEL 11 */
    volatile       uint32_t CHANNEL_CHAN11_DATA;             /**< 11C CHANNEL 11 */
    volatile       uint32_t CHANNEL_CHAN12_CURRENT_ADDR;     /**< 120 CHANNEL 12 */
    volatile       uint32_t CHANNEL_CHAN12_CFG;              /**< 124 CHANNEL 12 */
    volatile       uint32_t CHANNEL_CHAN12_START_ADDR;       /**< 128 CHANNEL 12 */
    volatile       uint32_t CHANNEL_CHAN12_CURRENT_ALT_ADDR; /**< 12C CHANNEL 12 */
    volatile       uint32_t CHANNEL_CHAN12_START_ALT_ADDR;   /**< 130 CHANNEL 12 */
    volatile       uint32_t CHANNEL_CHAN12_DATA;             /**< 134 CHANNEL 12 */
    volatile       uint32_t CHANNEL_CHAN13_CURRENT_ADDR;     /**< 138 CHANNEL 13 */
    volatile       uint32_t CHANNEL_CHAN13_CFG;              /**< 13C CHANNEL 13 */
    volatile       uint32_t CHANNEL_CHAN13_START_ADDR;       /**< 140 CHANNEL 13 */
    volatile       uint32_t CHANNEL_CHAN13_CURRENT_ALT_ADDR; /**< 144 CHANNEL 13 */
    volatile       uint32_t CHANNEL_CHAN13_START_ALT_ADDR;   /**< 148 CHANNEL 13 */
    volatile       uint32_t CHANNEL_CHAN13_DATA;             /**< 14C CHANNEL 13 */
    volatile       uint32_t CHANNEL_CHAN14_CURRENT_ADDR;     /**< 150 CHANNEL 14 */
    volatile       uint32_t CHANNEL_CHAN14_CFG;              /**< 154 CHANNEL 14 */
    volatile       uint32_t CHANNEL_CHAN14_START_ADDR;       /**< 158 CHANNEL 14 */
    volatile       uint32_t CHANNEL_CHAN14_CURRENT_ALT_ADDR; /**< 15C CHANNEL 14 */
    volatile       uint32_t CHANNEL_CHAN14_START_ALT_ADDR;   /**< 160 CHANNEL 14 */
    volatile       uint32_t CHANNEL_CHAN14_DATA;             /**< 164 CHANNEL 14 */
    volatile       uint32_t CHANNEL_CHAN15_CURRENT_ADDR;     /**< 168 CHANNEL 15 */
    volatile       uint32_t CHANNEL_CHAN15_CFG;              /**< 16C CHANNEL 15 */
    volatile       uint32_t CHANNEL_CHAN15_START_ADDR;       /**< 170 CHANNEL 15 */
    volatile       uint32_t CHANNEL_CHAN15_CURRENT_ALT_ADDR; /**< 174 CHANNEL 15 */
    volatile       uint32_t CHANNEL_CHAN15_START_ALT_ADDR;   /**< 178 CHANNEL 15 */
    volatile       uint32_t CHANNEL_CHAN15_DATA;             /**< 17C CHANNEL 15 */
    volatile const uint8_t RESERVED0[128];                 
    volatile       uint32_t SEQUENCER_PROGRAM_START;         /**< 200 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PROGRAM_SEL;           /**< 204 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PROGRAM_MASK;          /**< 208 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PROGRAM_START_ADDR_TABLE; /**< 20C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PROGRAM_START_ADDR;    /**< 210 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_CONTEXT_START_ADDR_TABLE; /**< 214 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_CONTEXT_START_ADDR;    /**< 218 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_ALG_CFG_WORD1;         /**< 21C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_ALG_CFG_WORD2;         /**< 220 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_ALG_CFG_WORD3;         /**< 224 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_ALG_CFG_WORD4;         /**< 228 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_ALG_SEL;               /**< 22C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_DP_CTRL;               /**< 230 SEQUENCER CONFIG */
    volatile const uint8_t RESERVED1[4];                   
    volatile       uint32_t SEQUENCER_USE_APB;               /**< 238 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_AHB_SIZE;              /**< 23C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PARAMETER_START_ADDR_TABLE; /**< 240 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PARAMETER_START_ADDR;  /**< 244 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PARAMETER_VALUE;       /**< 248 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_SEQUENCE_START;        /**< 24C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_SEQUENCE_START_SEL;    /**< 250 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_SEQUENCE_START_MASK;   /**< 254 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_SEQUENCE_START_ADDR_TABLE; /**< 258 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_SEQUENCE_PAUSE;        /**< 25C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_INTERRUPT_CONFIG;      /**< 260 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_INTERRUPT_MASK;        /**< 264 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_INTERRUPT_STATUS;      /**< 268 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_INTERRUPT_INDIVIDUAL_MASK; /**< 26C SEQUENCER CONFIG */
    volatile const uint8_t RESERVED2[4];                   
    volatile       uint32_t SEQUENCER_CYCLE_COUNTER_CTRL;    /**< 274 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_CYCLE_COUNTER;         /**< 278 SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PROGRAM_STEP_MODE;     /**< 27C SEQUENCER CONFIG */
    volatile       uint32_t SEQUENCER_PROGRAM_CURRENT_INSTRUCTION; /**< 280 SEQUENCER CONFIG */
} ADI_NEVIS_SYS2_PU_TypeDef;


#define ADI_SYS2_APB_PU1_BASE               (0X66008000U)    /* Base address of sys2_apb_pu1: Description Not Available*/
#define pADI_SYS2_APB_PU1                   ((ADI_NEVIS_SYS2_PU_TypeDef *) ADI_SYS2_APB_PU1_BASE )    /* Pointer to Description Not Available (sys2_apb_pu1)*/
#define ADI_SYS2_APB_PU2_BASE               (0X66009000U)    /* Base address of sys2_apb_pu2: Description Not Available*/
#define pADI_SYS2_APB_PU2                   ((ADI_NEVIS_SYS2_PU_TypeDef *) ADI_SYS2_APB_PU2_BASE )    /* Pointer to Description Not Available (sys2_apb_pu2)*/

#endif  /* end ifndef ADI_NEVIS_SYS2_PU_DEVICE_H_ */

#if defined (__CC_ARM)
#pragma pop
#endif

#endif /* NEVIS_SYS2_AHB_DEVICE_H */

