/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
* \file
* \brief Contains Adrv910x features related function implementation defined in
* adi_adrv910x_hal.h
*
* ADRV910X API Version: $ADI_ADRV910X_API_VERSION$
*/

/**
* Copyright 2022 Analog Devices Inc.
* Released under the ADRV910X API license, for more information
* see the "LICENSE.txt" file in this zip file.
*/

#include "adi_common_error.h"
#include "adi_adrv910x_arm.h"
#include "adi_adrv910x_error.h"
#include "adi_adrv910x_hal.h"
#include "adi_adrv910x_spi.h"
#include "adi_adrv910x_user.h"
#include "adi_ps1bridge.h"

#define SPI_CORE_PS1_BASE 0x46000000
#define SPI_MONITOR_PS1_END 0x460001FF

/*********************************************************************************************************/
int32_t adi_adrv910x_spi_DataPack(adi_adrv910x_Device_t *device,
                                 uint8_t *wrData,
                                 uint16_t *numWrBytes,
                                 uint16_t addr,
                                 uint8_t mask,
                                 uint8_t data,
                                 uint8_t writeFlag)
{
    ADI_NULL_DEVICE_PTR_RETURN(device);

    ADI_NULL_PTR_RETURN(&device->common, wrData);
    
    ADI_NULL_PTR_RETURN(&device->common, numWrBytes);

    if (mask == 0xFF)
    {
        /* if the mask is 0xFF then the entire 8 bits is being written to the 
           register and so no masking is required and the operation can be
           achieved using 3 bytes*/
        if ((*numWrBytes + ADRV910X_SPI_BYTES) >= HAL_SPIWRITEARRAY_BUFFERSIZE)
        {
            ADI_ERROR_REPORT(&device->common,
                             ADI_COMMON_ERRSRC_DEVICEHAL, 
                             ADRV910XHAL_BUFFER_OVERFLOW,
                             ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                             NULL, 
                             "Buffer size Exceeded error");
            ADI_ERROR_RETURN(device->common.error.newAction);
        }

        wrData[(*numWrBytes)++] = (uint8_t)(((writeFlag & 0x01) << 7) | ((addr >> 8) & 0x7F));
        wrData[(*numWrBytes)++] = (uint8_t)(addr);
        /* coverty will trigger an error which is ok in this case. */
        wrData[(*numWrBytes)++] = (uint8_t)data;
    }
    else
    {
        if ((*numWrBytes + ADRV910X_HW_RMW_BYTES) >= HAL_SPIWRITEARRAY_BUFFERSIZE)
        {
            ADI_ERROR_REPORT(&device->common,
                             ADI_COMMON_ERRSRC_DEVICEHAL,
                             ADRV910XHAL_BUFFER_OVERFLOW,
                             ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                             NULL,
                             "Buffer size Exceeded error");
            ADI_ERROR_RETURN(device->common.error.newAction);
        }

        /* pack the low address byte*/
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_LO_ADDR >> 8);
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_LO_ADDR);
        wrData[(*numWrBytes)++] = (uint8_t)addr;

        /* pack the high address byte*/
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_HI_ADDR >> 8);
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_HI_ADDR);
        wrData[(*numWrBytes)++] = (uint8_t)(addr >> 8);

        /* pack the mask byte*/
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_MASK >> 8);
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_MASK);
        wrData[(*numWrBytes)++] = (uint8_t)mask;

        /* pack the mask byte*/
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_DATA >> 8);
        wrData[(*numWrBytes)++] = (uint8_t)(ADRV910X_HW_RMW_DATA);
        /*coverty will trigger an error which is ok in this case.*/
        wrData[(*numWrBytes)++] = (uint8_t)data;
    }

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Byte_Write(adi_adrv910x_Device_t *device, uint16_t addr, uint8_t data)
{
    uint32_t PS1Address = SPI_CORE_PS1_BASE + addr;
    uint8_t u8Data = data;
    
    ADI_NULL_DEVICE_PTR_RETURN(device);

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%08X, 0x%02X)", PS1Address, data);

    if(PS1Address >= SPI_CORE_PS1_BASE && PS1Address <= SPI_MONITOR_PS1_END)
    {
        uint8_t *regPtr = (uint8_t *)PS1Address;
        *regPtr = u8Data;
    }
    else 
    {
        adi_ps1bridge_BytesWrite(&u8Data, (void *)PS1Address, 1, 1);
    }
    
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Bytes_Stream_Write(adi_adrv910x_Device_t *device, uint16_t addr, const uint8_t data[], uint32_t count)
{
    uint32_t PS1Address = SPI_CORE_PS1_BASE + addr;
    int i;

    ADI_NULL_DEVICE_PTR_RETURN(device);

    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%08X, 0x%02X)", PS1Address + i, data[i]);
    }

    
    if(PS1Address >= SPI_CORE_PS1_BASE && PS1Address <= SPI_MONITOR_PS1_END)
    {
        uint8_t *regPtr = (uint8_t *)PS1Address;
        for(i = 0; i < count; i++)
        {
            *(regPtr + i) = data[i];
        }
    }
    else
    {
    adi_ps1bridge_BytesWrite((void *)&data[0], (void *)PS1Address, count, 1);
    }
    
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Bytes_Write(adi_adrv910x_Device_t *device, const uint16_t addr[], const uint8_t data[], uint32_t count)
{
    uint32_t i = 0;
    uint32_t PS1Address = SPI_CORE_PS1_BASE + addr[0];

    ADI_NULL_DEVICE_PTR_RETURN(device);

    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%08X, 0x%02X)", SPI_CORE_PS1_BASE+addr[i], data[i]);
    }

    ADI_NULL_PTR_RETURN(&device->common, addr);

    ADI_NULL_PTR_RETURN(&device->common, data);

    if(PS1Address >= SPI_CORE_PS1_BASE && PS1Address <= SPI_MONITOR_PS1_END)
    {
        uint8_t *regPtr = NULL;
        for (i = 0; i < count; i++)
        {
          PS1Address = SPI_CORE_PS1_BASE + addr[i];
          regPtr = (uint8_t *)PS1Address;
          *regPtr = data[i];
        }
        ADI_API_RETURN(device);
    }
    else
    {
        /* &data[0], NOT &data[i]: the logging loop above leaves i == count, so
         * this sourced one byte PAST the end of the caller's array and wrote
         * stack residue to the target registers. */
        adi_ps1bridge_BytesWrite((void *)&data[0], (void *)PS1Address, count, 1);
    }
    
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Byte_Read(adi_adrv910x_Device_t *device, uint16_t addr, uint8_t *readData)
{
    uint32_t PS1Address = SPI_CORE_PS1_BASE + addr;
   
    ADI_ENTRY_PTR_EXPECT(device, readData);

    if(PS1Address >= SPI_CORE_PS1_BASE && PS1Address <= SPI_MONITOR_PS1_END)
    {
        uint8_t *regPtr = (uint8_t *)PS1Address;
        *readData = *regPtr;
    }
    else
    {
        adi_ps1bridge_BytesRead((void *)PS1Address, readData, 1, 1);
    }

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%08X, 0x%02X)", PS1Address, *readData);

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Bytes_Read(adi_adrv910x_Device_t *device, 
                                  const uint16_t addr[], 
                                  uint8_t readData[], 
                                  uint32_t count)
{
    uint32_t i = 0;
    uint32_t PS1Address = 0;

    
    ADI_ENTRY_EXPECT(device);

    ADI_NULL_PTR_RETURN(&device->common, addr);

    ADI_NULL_PTR_RETURN(&device->common, readData);


    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%08X, 0x%02X)", SPI_CORE_PS1_BASE+addr[i], rdData[(i * 3) + 2]);
    }

    /* Seed from addr[0] before the range test, as Bytes_Write does. This was
     * left at 0 and range-tested below BEFORE ever being assigned from addr[],
     * so the direct-pointer branch was unreachable and every read went via the
     * bridge. Assigned here rather than at the declaration so it stays AFTER
     * the NULL check on addr above. */
    PS1Address = SPI_CORE_PS1_BASE + addr[0];

    if(PS1Address >= SPI_CORE_PS1_BASE && PS1Address <= SPI_MONITOR_PS1_END)
    {
        uint8_t *regPtr = NULL;
        for (i = 0; i < count; i++)
        {
          PS1Address = SPI_CORE_PS1_BASE + addr[i];
          regPtr = (uint8_t *)PS1Address;
          readData[i] = *regPtr;
        }
    }
    else
    {

        for (i = 0; i < count; i++)
        {
        PS1Address = SPI_CORE_PS1_BASE+addr[i];
        adi_ps1bridge_BytesRead((void *)PS1Address, &readData[i], 1, 1);
        }
    }
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Field_Write(adi_adrv910x_Device_t *device, 
                                   uint16_t addr, 
                                   uint8_t  fieldVal, 
                                   uint8_t mask, 
                                   uint8_t startBit)
{
    uint8_t regVal = ((fieldVal << startBit) & mask);
    uint8_t newRegVal = 0;
    
    ADI_NULL_DEVICE_PTR_RETURN(device);

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr, regVal);

    adi_adrv910x_spi_Byte_Read(device, addr, &newRegVal);
    newRegVal = (newRegVal & ~mask) | (regVal & mask);
    adi_adrv910x_spi_Byte_Write(device, addr, newRegVal);

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Field_Read(adi_adrv910x_Device_t *device, 
                                  uint16_t addr, 
                                  uint8_t *fieldVal, 
                                  uint8_t mask, 
                                  uint8_t startBit)
{
  
    uint8_t regVal = 0;

    ADI_ENTRY_EXPECT(device);

    ADI_NULL_PTR_RETURN(&device->common, fieldVal);

    
    adi_adrv910x_spi_Byte_Read(device, addr, &regVal);
    startBit = startBit & 0x0F;
    *fieldVal = (uint8_t)((regVal & mask) >> startBit);

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr, regVal);

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_ps2SPI_Reset(void)
{
    adi_driver_Result_e retVal = ADI_DRV_SUCCESS;
    adi_ps1bridge_ReadDeinit();
    retVal = adi_ps1bridge_ReadInit();
    adi_ps1bridge_WriteDeinit();
    retVal |= adi_ps1bridge_WriteInit();
    return (int32_t)retVal;
}