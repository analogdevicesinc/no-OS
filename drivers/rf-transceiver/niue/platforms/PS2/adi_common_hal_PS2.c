/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
/**
 * \file
 * \brief Template customer implementation of the common HAL
 * 
 * Copyright (c) 2021 Analog Devices, Inc. All Rights Reserved.
 * This software is proprietary to Analog Devices, Inc. and its licensors.
 */

#include <adi_timer_api.h>
volatile bool ps2Hal_oneShotTmrExpired = false; /*!< global flag tracking one-shot timer expiry */

void ps2Hal_oneShotTmrCallback(uint8_t tid)
{
    (void)tid;
    ps2Hal_oneShotTmrExpired = true;
}

int32_t ps2_LogWrite(void *devHalCfg, uint32_t logLevel, const char *comment, va_list argp)
{
    /* Customer code goes here */
    return 0;
}
int32_t ps2_TimerWait_us(void *devHalCfg, uint32_t time_us)
{
    uint8_t tid_onetime = ADI_DRV_TIMER_ID_INVALID;
    // uint64_t timer_value_us = 0U;
    int32_t ret = 0;

    adi_timer_Params_t timerConfigOneshot = {
        .prescaleDiv = ADI_DRV_TIMER_PRESCALE_4,
        .mode        = ADI_DRV_TIMER_MODE_ONESHOT,
    };

    /* Initialize the timer */
    adi_timer_Open(&tid_onetime, &timerConfigOneshot);

    adi_timer_CallbackRegister(tid_onetime, &ps2Hal_oneShotTmrCallback);

    /* Reset global flag */
    ps2Hal_oneShotTmrExpired = false;

    if(ADI_DRV_TIMER_ID_INVALID != tid_onetime)
    {
        /* Start the timer */
        adi_timer_Start(tid_onetime, time_us);

        /* Wait until one shot timer is expired -> Blocking operation */
        while (false == ps2Hal_oneShotTmrExpired)
            ; /* gets updated in ps2Hal_oneShotTmrCallback() */
    }
    else
    {
        ret = -1;
    }

    /* Close the timer */
    adi_timer_Close(tid_onetime);

    return ret;

}
