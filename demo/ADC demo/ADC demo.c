/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "debug.h"
#include "gpio.h"
#include "os_api.h"
#include "adc.h"



/***************************************************************************************************************************

**************************************************************************************************************************/
FLASH_FUNC void _pre_user_app_init()
{
	//close all iot_printf/ printf 
	//UART_TSPT_Sendxxx function not close by this function
	//
	//hal_uart_dbg_close();
}

/************************************************************************************************************************

**************************************************************************************************************************/

/***************************************************************************************************************************
ADC Demo
***************************************************************************************************************************/
FLASH_FUNC void user_app_init()
{
    u32 data1;
    u32 data_all=0;
    int loop =0;
    u32 measadc_tx_flag;
    u32 measuer_cnt = 0;
    u8 measure_pin_idx = 0;//0-measure1, 1-measure2, 2-measure3, 3-measure4

    HAL_ADC_Init(measure_pin_idx);

    while(loop++<5) //average value
    {
        data1 = HAL_ADC_read();
        /*measadc_error_flag  16101428[17]    1：此时正在TX*/
        measadc_tx_flag = HW_READ_REG_BIT(0x16101428,17,17);
        if(measadc_tx_flag)
        {
            continue;
        }
        data_all+=data1;
        measuer_cnt++;
        hal_sleep(10);
    }
    iot_printf("ADC data %d, measure_idx:%d measure%d\n",data_all/measuer_cnt,measure_pin_idx,measadc_tx_flag);

    while(1)
    {
        data1 = HAL_ADC_read();
        iot_printf("ADC Data1 %d\n",data1);
        hal_sleep(100);
    }
}







