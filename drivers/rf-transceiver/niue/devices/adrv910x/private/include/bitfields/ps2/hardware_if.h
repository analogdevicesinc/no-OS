/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/*!
 * @file:    hardware_if.h
 *
 * @brief    Inline functions for r/w hardware reg as used in core0_ahb_addr_bdef.h
 *
 * @details  Inline functions and external variables
 *
 *
 * @date:    $Date:
 *
 *******************************************************************************
  Copyright(c) 2017 Analog Devices, Inc. All Rights Reserved. This software is
  proprietary & confidential to Analog Devices, Inc. and its licensors. By using
  this software you agree to the terms of the associated Analog Devices License
  Agreement.
 *******************************************************************************
 */
#ifndef __HARDWARE_IF_HEADER__
#define __HARDWARE_IF_HEADER__

#ifndef ADI_HARDWARE_API_H

#include <stdint.h>
//#include <cmsis_cfg.h>

/* Set to 1 to enable SPI log output to std out. This is only for debug use */
#define ENABLE_LOG_SPI_WRITE_VIA_STDOUT  0

/* Set to 1 to use macros to read registers when READ_XXX macros are used. 
   Set to 0 to use inline functions.
   Refer to inline comments in this header for more details. 
*/
#define USE_MACRO_TO_READ_REG            1

/* Set to 1 to use macros to write registers when WRITE_XXX macros are used. 
   Set to 0 to use inline functions 
   Refer to inline comments in this header for more details. 
*/
#define USE_MACRO_TO_WRITE_REG           1

/********************************************************************
 * External declarations for H/W base address tables.
 ********************************************************************/
/* Base address table for txqec AHB registers */
extern const uint32_t txTxqecBaseAddr[2];
/* Base address table for txqec attenuation registers */
extern const uint32_t txAttenBaseAddr[2];
/* Base address table for TX DAC  Registers */
extern const uint32_t txDacBaseAddr[2];
/* Base address table for tx LO Leakage registers */
extern const uint32_t txLOLeakageBaseAddr[2];
/* Base address table for DPD registers */
extern const uint32_t txDPDTopBaseAddr[2];
/* Base address table for DPD island mat vector */
extern const uint32_t txDPDIslandMatVecBaseAddr[2];
/* Base address table for DPD island mat product */
extern const uint32_t txDPDIslandMatProdBaseAddr[2];
/* Base address table for DPD RAM */
extern const uint32_t txDPDRamBaseAddr[2];
/* Base address table for Tx/Rx SPI registers */
extern const uint32_t channelSPICoreBaseAddr[4];
/* Base address table for Rxb/Txb SPI registers */
extern const uint32_t channelBSPICoreBaseAddr[4];
/* Base address table for Rx SPI registers */
extern const uint32_t rxSPICoreBaseAddr[2];
/* Base address table for Tx SPI registers */
extern const uint32_t txSPICoreBaseAddr[2];
/* Base address for Txb SPI registers */
extern const uint32_t txbSPICoreBaseAddr[2];
/* Base address table for Rxb SPI registers */
extern const uint32_t rxbSPICoreBaseAddr[2];
/* Base address table for TX Analog Registers */
extern const uint32_t TxAnalogBaseAddr[2];
/* Base address table for RX Analog Registers */
extern const uint32_t RxAnalogBaseAddr[2];
/* Base address table for timer registers */
extern const uint32_t timerBaseAddr[16];
/* Base address table for semaphore registers */
extern const uint32_t semaphoreBaseAddr[8];
/* Base address table for stream processor registers */
extern const uint32_t spBaseAddr[5];
/* Base address table for RX DCOffset Registers */
extern const uint32_t rxDcOffsetBaseAddr[2];
/* Base address table for RX AGC Registers */
extern const uint32_t rxAGCBaseAddr[2];
/* Base address table for RX interf Registers */
extern const uint32_t rxInterfBaseAddr[2];
/* Base address table for interrupt controller registers */
extern const uint32_t intCtrlBaseAddr[2];
/* Base address table for PLLs */
extern const uint32_t pllSpiBaseAddr[5];
/* Base address table for ADC1_MEM_MAP Registers */
extern const uint32_t rxAdcSpiBaseAddr[2];
/* Base address table for ADC2_MEM_MAP Registers */
extern const uint32_t rxAdcIqSpiBaseAddr[4];
/* Base address table for Lp Adc Registers */
extern const uint32_t rxLpAdcSpiBaseAddr[2];

#if (ENABLE_LOG_SPI_WRITE_VIA_STDOUT == 1)

#include <stdio.h>
extern uint8_t isLogSpiWrite;

#define START_LOG_SPI_WRITE(msg) do {            \
    printf("\n\\\\==========================="); \
    printf("\n\\\\Log SPI Write for: ");         \
    printf(msg);                                 \
    printf("\n");                                \
    isLogSpiWrite = 1u;                          \
} while(0)

#define STOP_LOG_SPI_WRITE() do {                \
    isLogSpiWrite = 0u;                          \
} while(0)

#define LOG_SPI_WRITE(addr, val) do {            \
    if (isLogSpiWrite){                          \
        printf("0x%x, 0x%x\n", (addr), (val));   \
    }                                            \
} while(0)

#else   /* ENABLE_LOG_SPI_WRITE_VIA_STDOUT */
#define START_LOG_SPI_WRITE(msg)  
#define STOP_LOG_SPI_WRITE()     
#define LOG_SPI_WRITE(addr, val)   
#endif  /* ENABLE_LOG_SPI_WRITE_VIA_STDOUT */
  
  


/*************************************************************************
    Following are legacy equivalent inline functions, which would
    cause complier warnings if enabled.
 *************************************************************************/

/*!
 * Function: read_bf_8bit_reg
 *
 * @brief       Read 8 bit H/W reg bit field
 *
 * @details     This inline function reads a bit field from an 8 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 *
 * @return      Data read back from H/W
 *
 * Reference to other related functions
 * @sa
 *
 *
 *
*/
inline uint8_t read_bf_8bit_reg( volatile const uint8_t *addr,
                                     uint8_t shift,
                                     uint8_t mask
                                    )
{
    return ((*addr & mask) >> shift);
}




/*!
 * Function: read_bf_16bit_reg
 *
 * @brief       Read 16 bit H/W reg bit field
 *
 * @details     This inline function reads a bit field from an 16 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 *
 * @return      Data read back from H/W
 *
 * Reference to other related functions
 * @sa
 *
*/
inline uint16_t read_bf_16bit_reg( volatile const uint16_t *addr,
                                       uint8_t shift,
                                       uint16_t mask
                                      )
{
    return ((*addr & mask) >> shift);
}



/*!
 * Function: read_bf_32bit_reg
 *
 * @brief       Read 32 bit H/W reg bit field
 *
 * @details     This inline function reads a bit field from an 32 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 *
 * @return      Data read back from H/W
 *
 * Reference to other related functions
 * @sa
*/
inline uint32_t read_bf_32bit_reg( volatile const uint32_t *addr,
                                       uint8_t shift,
                                       uint32_t mask
                                      )
{
    return ((*addr & mask) >> shift);
}

/*!
 * Function: read_bf_64bit_reg
 *
 * @brief       Read 64 bit H/W reg bit field
 *
 * @details     This inline function reads a bit field from an 64 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 *
 * @return      Data read back from H/W
 *
 * Reference to other related functions
 * @sa
*/
inline uint64_t read_bf_64bit_reg( volatile const uint64_t *addr,
                                       uint8_t shift,
                                       uint64_t mask
                                      )
{
    return ((*addr & mask) >> shift);
}

/*!
 * Function: write_bf_8bit_reg
 *
 * @brief       Write 8 bit H/W reg field
 *
 * @details     This inline function write a bit field to an 8 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 * @param [in]  val - Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
*/

inline void write_bf_8bit_reg( volatile uint8_t *addr,
                                      uint8_t shift,
                                      uint8_t mask,
                                      uint8_t val
                                    )
{
    *addr = (*addr & (~mask)) | ((val << shift) & mask);
}

/*!
 * @brief       Write 8 bit H/W reg
 *
 * @details     This inline function writes a 8 bit reg

 * @param [in]  addr - Pointer to address to be read
 * @param [in]  val - Data to be written
 *
*/

inline void write_8bit_reg( volatile uint8_t *addr,
                                   uint8_t val
                                 )
{
    LOG_SPI_WRITE((addr), (val));
    *addr = val;
}


/*!
 * Function: write_bf_16bit_reg
 *
 * @brief       Write 16 bit H/W reg field
 *
 * @details     This inline function write a bit field to an 16 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 * @param [in]  val - Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
*/
inline void write_bf_16bit_reg( volatile uint16_t *addr,
                                    uint8_t shift,
                                    uint16_t mask,
                                    uint16_t val
                                  )
{
    *addr = (*addr & (~mask)) | ((val << shift) & mask);
}

/*!
 * @brief       Write 16 bit H/W reg
 *
 * @details     This inline function writes a 8 bit reg

 * @param [in]  addr - Pointer to address to be read
 * @param [in]  val - Data to be written
 *
*/

inline void write_16bit_reg( volatile uint16_t *addr,
                                    uint16_t val
                                  )
{

    LOG_SPI_WRITE((addr), (val));
    *addr = val;
}

/*!
 * Function: write_bf_32bit_reg
 *
 * @brief       Write 32 bit H/W reg field
 *
 * @details     This inline function write a bit field to an 32 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 * @param [in]  val - Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
*/
inline void write_bf_32bit_reg( volatile uint32_t *addr,
                                    uint8_t shift,
                                    uint32_t mask,
                                    uint32_t val
                                  )
{

    *addr = (*addr & (~mask)) | ((val << shift) & mask);    
}

/*!
 * @brief       Write 32 bit H/W reg
 *
 * @details     This inline function writes a 32 bit reg

 * @param [in]  addr - Pointer to address to be read
 * @param [in]  val - Data to be written
 *
*/
inline void write_32bit_reg( volatile uint32_t *addr,
                                    uint32_t val
                                  )
{

    LOG_SPI_WRITE((addr), (val));
    *addr = val;
}
/*!
 * Function: write_bf_32bit_reg
 *
 * @brief       Write 32 bit H/W reg field
 *
 * @details     This inline function write a bit field to an 32 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to address to be read
 * @param [in]  shift - Number of bits to shift result down
 * @param [in]  mask - Mask for final result
 * @param [in]  val - Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
*/
inline void write_bf_64bit_reg( volatile uint64_t *addr,
                                    uint8_t shift,
                                    uint64_t mask,
                                    uint64_t val
                                  )
{

    *addr = (*addr & (~mask)) | ((val << shift) & mask);    
}

/*!
 * @brief       Write 64 bit H/W reg
 *
 * @details     This inline function writes a 64 bit reg

 * @param [in]  addr - Pointer to address to be read
 * @param [in]  val - Data to be written
 *
*/
inline void write_64bit_reg( volatile uint64_t *addr,
                                    uint64_t val
                                  )
{
    LOG_SPI_WRITE((addr), (val));
    *addr = val;
}

/*!
 * Function: readmodwrite_8bit_reg
 *
 * @brief       read modify write an 8 bit register
 *
 * @details     This inline function read modify write xx bits to an 8 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to register address to be updated
 * @param [in]  mask - Mask for final result
 * @param [in]  val -  Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
 *
*/
inline void readmodwrite_8bit_reg( volatile uint8_t *addr,
                                          uint8_t mask,
                                          uint8_t val
                                         )
{
    *addr = (*addr & ~mask) | (val & mask);
}

/*!
 * Function: readmodwrite_16bit_reg
 *
 * @brief       read modify write a 16 bit register
 *
 * @details     This inline function read modify write xx bits to an 16 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to register address to be updated
 * @param [in]  mask - Mask for final result
 * @param [in]  val -  Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
*/
inline void readmodwrite_16bit_reg( volatile uint16_t *addr,
                                           uint16_t mask,
                                           uint16_t val
                                         )
{
    *addr = (*addr & ~mask) | (val & mask);
}

/*!
 * Function: readmodwrite_32bit_reg
 *
 * @brief       read modify write a 32 bit register
 *
 * @details     This inline function read modify write xx bits to an 32 bit reg
 *
 * Parameters:
 * @param [in]  addr - Pointer to register address to be updated
 * @param [in]  mask - Mask for final result
 * @param [in]  val -  Data to be written
 *
 * @return      None
 *
 * Reference to other related functions
 * @sa
 *
 *
*/
inline void readmodwrite_32bit_reg( volatile uint32_t *addr,
                                           uint32_t mask,
                                           uint32_t val
                                          )
{
    *addr = (*addr & ~mask) | (val & mask);
}


/*
    In xxx_bdef.h header, there are macros, e.g. WRITE_XXX and
    READ_XXX, defined for every bit-field.  These macros requires
    "[READ|WRITE]_BF_<ctype width>BIT_REG" labels exist as platform
    dependent macros or functions to access the register. Here is the
    example:

    # define READ_xxx(base) READ_BF_[8|16|32]BIT_REG(\
        pREG_xxx(base),                              \
        BITP_xxx,                                    \
        BITM_xxx)

    pREG_xxx is another set of macros defined as pointers to the
    register. Here is the example:

    #define pREG_xxx ((volatile <cType> *)((base)+IDX_xxx))

    where cType is either 8, 16 or 32 bit int, and either signed or
    unsigned, depending on the UI data type property settings of the
    bit-field that is in the register. If a bit-field as a whole is
    referred to a register such that it occupies the width of the
    register, then bit-field datatype is propagated to register. In
    every other cases, they are not propagated and treated as
    'unsigned'.

    The macro READ_xxx or WRITE_xxx calls different function
    [READ|WRITE]_BF_[8|16|32]BIT_REG for the registers with different
    width, however the same function is used for signed and unsigned
    registers. If [READ|WRITE]_BF_[8|16|32]BIT_REG is defined as c
    function or inline function, the input parameter of the base
    address is defined as either unsigned or signed, and therefore the
    compiler will always give a warning for the cases where the macro
    is used to access the register whose type is different than what
    is defined in the function prototype. To workaround this, we can
    either define the base address pointer as void, in which case we
    lose the benefit of having the data type information in the
    pREG_xxx, or we can use macro instead of inline function for the
    low level register access function.

*/


/*
    Macro defined as low level functions to access the SPI
    registers. Given that pREG_XXX is already defined with different
    data types according to the register property, there seems no need
    to differenciate the macros for different data type. So we simply
    use the same macro for all types.
*/

#if (USE_MACRO_TO_READ_REG == 1)
/* Use macros for reading registers */

#define READ_BF_8BIT_REG(addr, shift, mask) ((*(addr) & (mask)) >> (shift))
#define READ_BF_16BIT_REG READ_BF_8BIT_REG
#define READ_BF_32BIT_REG READ_BF_8BIT_REG
#define READ_BF_64BIT_REG READ_BF_8BIT_REG

#else /* USE_MACRO_TO_READ_REG */

/* Use inliine functions for reading registers */
#define READ_BF_8BIT_REG(addr, shift, mask)   read_8bit_reg(addr, shift, mask)
#define READ_BF_16BIT_REG(addr, shift, mask)  read_16bit_reg(addr, shift, mask)
#define READ_BF_32BIT_REG(addr, shift, mask)  read_32bit_reg(addr, shift, mask)
#define READ_BF_64BIT_REG(addr, shift, mask)  read_64bit_reg(addr, shift, mask)

#endif /* USE_MACRO_TO_READ_REG */


   
#if (USE_MACRO_TO_WRITE_REG == 1)
/* Use macros for writing registers */

#define WRITE_BF_8BIT_REG( addr,  shift,  mask, val ) do { \
    *(addr) = (*(addr) & (uint8_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#define WRITE_BF_16BIT_REG( addr,  shift,  mask, val ) do { \
    *(addr) = (*(addr) & (uint16_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#define WRITE_BF_32BIT_REG( addr,  shift,  mask, val ) do { \
    *(addr) = (*(addr) & (uint32_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#define WRITE_BF_64BIT_REG( addr,  shift,  mask, val ) do { \
    *(addr) = (*(addr) & (uint64_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#define WRITE_8BIT_REG( addr,  val ) do { \
    *(addr) = val; \
} while(0)

#define WRITE_16BIT_REG WRITE_8BIT_REG
#define WRITE_32BIT_REG WRITE_8BIT_REG
#define WRITE_64BIT_REG WRITE_8BIT_REG

#else   /* USE_MACRO_TO_WRITE_REG */
/* Use inline functions for writing registers 
_Pragma("diag_suppress=Pe167") is to suppress warnings for the cases where the 
sign of the data (i.e. "val") in the inline function doesn't match the one that 
is defined in the yoda. */
#define WRITE_BF_8BIT_REG( addr,  shift,  mask, val ) do { \
    readmodwrite_8bit_reg ( addr,  mask,  (val)<<(shift) ); \
} while(0)

#define WRITE_BF_16BIT_REG( addr,  shift,  mask, val ) do { \
    readmodwrite_16bit_reg ( addr,  mask,  (uint16_t)(val)<<(shift) ); \
} while(0)

#define WRITE_BF_32BIT_REG( addr,  shift,  mask, val ) do { \
    readmodwrite_32bit_reg ( addr,  mask,  (uint32_t)(val)<<(shift) ); \
} while(0)

#define WRITE_BF_64BIT_REG( addr, shift, mask, val) do { \
    readmodwrite_64bit_reg ( addr,  mask,  (uint64_t)(val)<<(shift) ); \
} while(0)

#define WRITE_8BIT_REG( addr,  val ) do { \
    write_8bit_reg ( addr,  val ); \
} while(0)

#define WRITE_16BIT_REG( addr,  val ) do { \
    write_16bit_reg ( addr,  val ); \
} while(0)

#define WRITE_32BIT_REG( addr,  val ) do { \
    write_32bit_reg ( addr,  val ); \
} while(0)

#define WRITE_64BIT_REG( addr, val) do { \
    write_64bit_reg ( addr,  val ); \
} while(0)
#endif  /* USE_MACRO_TO_WRITE_REG */


/* FAST_WRITE_BF_XXX macros are used for writing to register field without disabling
   and enabling ISR.  The user of these macros must handle the ISR disable/enabling 
   in the caller function. 
*/
#define FAST_WRITE_BF_8BIT_REG( addr,  shift,  mask, val ) do { \
    LOG_SPI_WRITE((addr), (*(addr) & (uint8_t)(~(mask))) | (((val) << (shift)) & (mask))); \
    *(addr) = (*(addr) & (uint8_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#define FAST_WRITE_BF_16BIT_REG( addr,  shift,  mask, val ) do { \
    LOG_SPI_WRITE((addr), (*(addr) & (uint16_t)(~(mask))) | (((val) << (shift)) & (mask))); \
    *(addr) = (*(addr) & (uint16_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#define FAST_WRITE_BF_32BIT_REG( addr,  shift,  mask, val ) do { \
    LOG_SPI_WRITE((addr), (*(addr) & (uint32_t)(~(mask))) | (((val) << (shift)) & (mask))); \
    *(addr) = (*(addr) & (uint32_t)(~(mask))) | (((val) << (shift)) & (mask)); \
} while(0)

#endif /* ADI_HARDWARE_API_H */

#endif /* __HARDWARE_IF_HEADER__ */
