/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
* \file
* \brief Contains ARM private features related function implementation defined in
*        adrv910x_arm.h
*
* ADRV910X API Version: $ADI_ADRV910X_API_VERSION$
*/

/**
* Copyright 2015 - 2018 Analog Devices Inc.
* Released under the ADRV910X API license, for more information
* see the "LICENSE.txt" file in this zip file.
*/
#include "adi_common_error.h"
#include "adi_adrv910x_arm.h"
#include "adi_adrv910x_error.h"
#include "adi_adrv910x_user.h"
#include "adrv910x_arm.h"
#include "adrv910x_arm_macros.h"
#include "adrv910x_bf.h"
#include "adrv910x_init.h"
#include "adrv910x_reg_addr_macros.h"
#include "adi_adrv910x_hal.h"
#include "adi_ps1bridge.h"

#ifdef __KERNEL__
#include <linux/string.h>
#endif

/*
*********************************************************************************************************
*                                             LOCAL DEFINES
*********************************************************************************************************
*/
#ifdef ADI_INIT_DMA_SKIP
#define ADRV910X_DMA_SKIP() \
{ \
 if (device->devStateInfo.swTest) \
 { \
     return (int32_t)recoveryAction; \
 } \
}
#else
#define ADRV910X_DMA_SKIP()
#endif


int32_t adrv910x_DmaMemWrite(adi_adrv910x_Device_t *device,
	uint32_t address,
	const uint8_t data[],
	uint32_t byteCount,
	adi_adrv910x_ArmSingleSpiWriteMode_e spiWriteMode,
	adi_common_Processor_Subsystem_e PS)
{
    uint8_t lctst[16];
    int i;
    ADI_ENTRY_PTR_ARRAY_EXPECT(device, data, byteCount);

    ADRV910X_DMAINFO("ARM_MEM_WRITE", armMemAddress, byteCount);
    
    if (byteCount % 4 == 0 && address % 4 == 0)
    {      
      if(PS == ADI_PS2)
      {
        uint8_t *ptr = (uint8_t*)address;
        for(i = 0; i<byteCount ; i++)
        {
          (*ptr++) = data[i];
        }
      }
      else
      {
         adi_ps1bridge_WordsWrite((void *)data, (void *)address, byteCount/4, 1);
      }
    }
    else
    {
      if(PS == ADI_PS2)
      {
        uint8_t *ptr = (uint8_t*)address;
        for(i = 0; i<byteCount ; i++)
        {
          (*ptr++) = data[i];
        }
      }
      else
      {
        adi_ps1bridge_BytesWrite((void *)data, (void *)address, byteCount, 1);
      }
    }

    ADI_API_RETURN(device);
}

int32_t adrv910x_DmaMemRead(adi_adrv910x_Device_t *device, uint32_t address, uint8_t returnData[], uint32_t byteCount, uint8_t autoIncrement, adi_common_Processor_Subsystem_e PS)
{
    ADI_ENTRY_PTR_ARRAY_EXPECT(device, returnData, byteCount);

    ADRV910X_DMAINFO("ARM_MEM_READ", address, byteCount);
    
    if (byteCount % 4 == 0 && address % 4 == 0)
    {
      if(PS == ADI_PS2)
      {
        uint8_t *ptr = (uint8_t*)address;
        for(int i = 0; i<byteCount ; i++)
        {
          returnData[i] = (*ptr++);
        }
      }
      else
      {
         adi_ps1bridge_WordsRead((void *)address, (void *)returnData, byteCount/4, 1);
      }
    }
    else
    {
      if(PS == ADI_PS2)
      {
        uint8_t *ptr = (uint8_t*)address;
        for(int i = 0; i<byteCount ; i++)
        {
          returnData[i] = (*ptr++);
        }
      }
      else
      {
        adi_ps1bridge_BytesRead((void *)address, (void *)returnData, byteCount, 1);
      }
    }

    ADI_API_RETURN(device);
}

/* this function is defined in the adi.common library.  it is consumed by API as a nuget package with prebuilt
 * binaries.  The binaries are NOT bulit for the embedded platform(arm-none-eabi/IAR ARM).  binaries exist for
 * arm-linux-x64 and windows.  the library and package should add an embedded build artifact.  
 */
int32_t adi_common_ErrorClear(adi_common_Device_t *commonDev)
{
    /* Check device pointer is not null */
    ADI_NULL_DEVICE_PTR_RETURN(commonDev);
    
    commonDev->error.errormessage[0] = '\0';
    commonDev->error.errSource = 0;
    commonDev->error.errCode = 0;
    commonDev->error.errLine = 0;
    commonDev->error.errFunc = "";
    commonDev->error.errFile = "";
    commonDev->error.varName = "";
    commonDev->error.lastAction = 0;
    commonDev->error.newAction = 0;

    return ADI_COMMON_ACT_NO_ACTION;
}

#ifdef API_MUTEX
int adi_ps2_sem_lock(void *device)
{
  adi_adrv910x_Device_t *dev = (adi_adrv910x_Device_t *)device;
  uint8_t lock;
  do
  {
     ADI_EXPECT(adrv910x_NevisMonitorRegmapCore_Semaphore7Lock_Get, dev, &lock);
  } while (lock != 0);

  return 1;
}

int adi_ps2_sem_unlock(void *device)
{
  adi_adrv910x_Device_t *dev = (adi_adrv910x_Device_t *)device;
  ADI_EXPECT(adrv910x_NevisMonitorRegmapCore_Semaphore7Lock_Set, dev, 0);
  return 0;
}
#endif /* API_MUTEX */