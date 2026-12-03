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

int32_t adi_adrv910x_spi_Stream_DataPack(adi_adrv910x_Device_t *device,
                                         uint8_t *wrData,
                                         uint32_t *numWrBytes,
                                         uint16_t addr,
                                         const uint8_t data[],
                                         uint32_t count,
                                         uint8_t writeFlag)
{
    int32_t i = 0;

    ADI_ENTRY_EXPECT(device);

    ADI_NULL_PTR_RETURN(&device->common, wrData);
    
    ADI_NULL_PTR_RETURN(&device->common, numWrBytes);

    /* if the mask is 0xFF then the entire 8 bits is being written to the 
   register and so no masking is required and the operation can be
   achieved using 3 bytes*/
    if ((*numWrBytes + ADRV910X_SPI_BYTES) > 0xC0000)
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

    for (i = count - 1 ; i >= 0 ; i--)
    {
        wrData[(*numWrBytes)++] = (uint8_t)data[i];
    }

    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Byte_Write(adi_adrv910x_Device_t *device, uint16_t addr, uint8_t data)
{
    int32_t halError = 0;
    int32_t i = 0;
    uint16_t numTxBytes = 0;
    uint8_t txData[ADRV910X_SPI_BYTES] = { 0 };

    ADI_NULL_DEVICE_PTR_RETURN(device);

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr, data);

    ADI_EXPECT(adi_adrv910x_spi_DataPack, device, &txData[0], &numTxBytes, addr, 0xFF, data, ADRV910X_SPI_WRITE_POLARITY);

	ADI_MUTEX_ACQUIRE(device);

    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_write(device->common.devHalInfo, &txData[0], numTxBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Bytes_Stream_Write(adi_adrv910x_Device_t *device, uint16_t addr, const uint8_t data[], uint32_t count)
{
    int32_t halError = 0;
    int32_t i = 0;
    uint32_t numTxBytes = 0;
    uint8_t txData[6] = { 0 };

    ADI_NULL_DEVICE_PTR_RETURN(device);

    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr + i, data[i]);
    }

    ADI_EXPECT(adi_adrv910x_spi_Stream_DataPack,device, &txData[0], &numTxBytes, addr, data, count, ADRV910X_SPI_WRITE_POLARITY);

	ADI_MUTEX_ACQUIRE(device);

    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_write(device->common.devHalInfo, &txData[0], numTxBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Bytes_Write(adi_adrv910x_Device_t *device, const uint16_t addr[], const uint8_t data[], uint32_t count)
{
    int32_t halError = 0;
    uint32_t i = 0;
    uint16_t numWrBytes = 0;
    uint8_t wrData[HAL_SPIWRITEARRAY_BUFFERSIZE] = { 0 };

    ADI_NULL_DEVICE_PTR_RETURN(device);

    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr[i], data[i]);
    }

    ADI_NULL_PTR_RETURN(&device->common, addr);

    ADI_NULL_PTR_RETURN(&device->common, data);

    for (i = 0; i < count; i++)
    {
        ADI_EXPECT(adi_adrv910x_spi_DataPack, device, &wrData[0], &numWrBytes, addr[i], 0xFF, data[i], ADRV910X_SPI_WRITE_POLARITY);
    }
 
	ADI_MUTEX_ACQUIRE(device);

    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_write(device->common.devHalInfo, &wrData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Byte_Read(adi_adrv910x_Device_t *device, uint16_t addr, uint8_t *readData)
{
    int32_t halError = 0;
    int32_t i = 0;
    uint16_t numWrBytes = 0;
    uint8_t wrData[ADRV910X_SPI_BYTES] = { 0 };
    uint8_t regVal = 0;
    uint8_t regData[ADRV910X_SPI_BYTES] = { 0 };
   
    ADI_ENTRY_PTR_EXPECT(device, readData);

    ADI_EXPECT(adi_adrv910x_spi_DataPack, device, &wrData[0], &numWrBytes, addr, 0xFF, regVal, ~ADRV910X_SPI_WRITE_POLARITY);

	ADI_MUTEX_ACQUIRE(device);

    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_read(device->common.devHalInfo, &wrData[0], &regData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_ERROR_RELEASE(device);
    ADI_ERROR_RETURN(device->common.error.newAction);

    *readData = regData[2];

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr, *readData);

    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Bytes_Read(adi_adrv910x_Device_t *device, 
                                  const uint16_t addr[], 
                                  uint8_t readData[], 
                                  uint32_t count)
{
    int32_t recoveryAction = ADI_COMMON_ACT_NO_ACTION;
    uint32_t i = 0;
    uint32_t j = 0;
    int32_t halError = 0;
    uint8_t wrData[HAL_SPIWRITEARRAY_BUFFERSIZE] = { 0 };
    uint8_t rdData[HAL_SPIWRITEARRAY_BUFFERSIZE] = { 0 };
    uint16_t numWrBytes = 0;
    uint8_t regVal = 0;
    
    ADI_ENTRY_EXPECT(device);

    ADI_NULL_PTR_RETURN(&device->common, addr);

    ADI_NULL_PTR_RETURN(&device->common, readData);

    for (i = 0; i < count; i++)
    {
        recoveryAction = adi_adrv910x_spi_DataPack(device, &wrData[0], &numWrBytes, addr[i], 0xFF, regVal, ~ADRV910X_SPI_WRITE_POLARITY);
        ADI_ERROR_RETURN(device->common.error.newAction);  
    }

	ADI_MUTEX_ACQUIRE(device);
    for (j = 0; j < ADI_ADRV910X_NUMBER_SPI_RETRY; j++)
    {
        halError = adi_adrv910x_hal_spi_read(device->common.devHalInfo, &wrData[0], &rdData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }

    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr[i], rdData[(i * 3) + 2]);
    }

    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_ERROR_RELEASE(device);
    ADI_ERROR_RETURN(device->common.error.newAction);

    for (i = 0; i < count; i++)
    {
        readData[i] = rdData[(i * 3) + 2];
    }
    return recoveryAction;
}

int32_t adi_adrv910x_spi_Field_Write(adi_adrv910x_Device_t *device, 
                                   uint16_t addr, 
                                   uint8_t  fieldVal, 
                                   uint8_t mask, 
                                   uint8_t startBit)
{
    int32_t halError = 0;
    uint16_t numWrBytes = 0;
    uint8_t regVal = ((fieldVal << startBit) & mask);
    uint8_t newRegVal = 0;

    uint8_t registerVal[ADRV910X_SPI_BYTES] = { 0 };
    uint8_t wrData[ADRV910X_HW_RMW_BYTES] = { 0 };
    uint8_t i = 0;

    ADI_NULL_DEVICE_PTR_RETURN(device);

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(addr = 0x%04X, fieldVal = 0x%02X, mask = 0x%02X, startBit = 0x%02X, regVal = 0x%02X)", addr, fieldVal, mask, startBit, regVal);
            
    ADI_EXPECT(adi_adrv910x_spi_DataPack, device, &wrData[0], &numWrBytes, addr, 0xFF, regVal, ~ADRV910X_SPI_WRITE_POLARITY);
	ADI_MUTEX_ACQUIRE(device);
    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_read(device->common.devHalInfo, &wrData[0], &registerVal[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                        ADI_COMMON_ERRSRC_DEVICEHAL,
                        (adi_common_ErrSources_e)halError,
                        ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                        NULL,
                        "SPI read error");
    ADI_MUTEX_ERROR_RELEASE(device);
    ADI_ERROR_RETURN(device->common.error.newAction);

    newRegVal = (registerVal[2] & ~mask) | (regVal & mask);
    numWrBytes = 0;

    ADI_EXPECT(adi_adrv910x_spi_DataPack, device, &wrData[0], &numWrBytes, addr, 0xFF, newRegVal, ADRV910X_SPI_WRITE_POLARITY);

    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_write(device->common.devHalInfo, &wrData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                        ADI_COMMON_ERRSRC_DEVICEHAL,
                        (adi_common_ErrSources_e)halError,
                        ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                        NULL,
                        "SPI write error");

    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Field_Read(adi_adrv910x_Device_t *device, 
                                  uint16_t addr, 
                                  uint8_t *fieldVal, 
                                  uint8_t mask, 
                                  uint8_t startBit)
{
    /* only use if caching is off */
    int32_t halError = 0;
    uint16_t numWrBytes = 0;
    uint8_t wrData[8] = { 0 };
    uint8_t rdData[8] = { 0 };
    uint8_t regVal = 0;
    uint8_t i = 0;

    ADI_ENTRY_EXPECT(device);

    ADI_NULL_PTR_RETURN(&device->common, fieldVal);

    ADI_EXPECT(adi_adrv910x_spi_DataPack, device, &wrData[0], &numWrBytes, addr, 0xFF, regVal, ~ADRV910X_SPI_WRITE_POLARITY);

	ADI_MUTEX_ACQUIRE(device);
    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_read(device->common.devHalInfo, &wrData[0], &rdData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_ERROR_RELEASE(device);
    ADI_ERROR_RETURN(device->common.error.newAction);

    regVal = rdData[2];
    startBit = startBit & 0x0F;

    *fieldVal = (uint8_t)((regVal & mask) >> startBit);

    ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", addr, regVal);

    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Cache_Write(adi_adrv910x_Device_t *device, 
                                   const uint32_t wrCache[], 
                                   uint32_t count)
{
    int32_t halError = 0;
    uint32_t i = 0;
    uint16_t numWrBytes = 0;
    uint8_t wrData[HAL_SPIWRITEARRAY_BUFFERSIZE] = { 0 };

    ADI_NULL_DEVICE_PTR_RETURN(device);

    for (i = 0; i < count; i++)
    {
        ADI_EXPECT(adi_adrv910x_spi_DataPack, 
                       device, 
                       &wrData[0], 
                       &numWrBytes, 
                       wrCache[i] >> SPI_ADDR_SIZE, 
                       wrCache[i] >> SPI_MASK_SIZE, 
                       wrCache[i], 
                       ADRV910X_SPI_WRITE_POLARITY);
       
    }
    
	ADI_MUTEX_ACQUIRE(device);
    
    for (i = 0; i < ADI_ADRV910X_NUMBER_SPI_RETRY; i++)
    {
        halError = adi_adrv910x_hal_spi_write(device->common.devHalInfo, &wrData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }
    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_ERROR_RELEASE(device);
    ADI_ERROR_RETURN(device->common.error.newAction);

    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}

int32_t adi_adrv910x_spi_Cache_Read(adi_adrv910x_Device_t *device, 
                                  const uint32_t rdCache[], 
                                  uint8_t readData[], 
                                  uint32_t count)
{
    uint32_t i = 0;
    uint32_t j = 0;
    int32_t halError = 0;
    uint8_t wrData[HAL_SPIWRITEARRAY_BUFFERSIZE] = { 0 };
    uint16_t numWrBytes = 0;

    ADI_ENTRY_EXPECT(device);

    ADI_NULL_PTR_RETURN(&device->common, rdCache);

    ADI_NULL_PTR_RETURN(&device->common, readData);

    for (i = 0; i < count; i++)
    {
        ADI_EXPECT(adi_adrv910x_spi_DataPack,
                       device,  
                       &wrData[0], 
                       &numWrBytes, 
                       rdCache[i]>> SPI_ADDR_SIZE, 
                       0xFF, 
                       0,
                       ~ADRV910X_SPI_WRITE_POLARITY);
    }

	ADI_MUTEX_ACQUIRE(device);

    for (j = 0; j < ADI_ADRV910X_NUMBER_SPI_RETRY; j++)
    {
        halError = adi_adrv910x_hal_spi_read(device->common.devHalInfo, &wrData[0], &readData[0], numWrBytes);
        if (halError == 0)
        {
            break;
        }
    }

    for (i = 0; i < count; i++)
    {
        ADI_FUNCTION_ENTRY_VARIABLE_LOG(&device->common, "%s(0x%04X, 0x%02X)", wrData[i], readData[(i * 3) + 2]);
    }

    ADI_ERROR_REPORT(&device->common,
                     ADI_COMMON_ERRSRC_DEVICEHAL,
                     (adi_common_ErrSources_e)halError,
                     ADI_COMMON_ACT_ERR_RESET_INTERFACE,
                     NULL,
                     "SPI write error");
    ADI_MUTEX_ERROR_RELEASE(device);
    ADI_ERROR_RETURN(device->common.error.newAction);

    ADI_MUTEX_RELEASE(device);
    ADI_API_RETURN(device);
}
