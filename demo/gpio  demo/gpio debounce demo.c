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

/***************************************************************************************************************************
�ͻ�ʹ�õ�init ����
���������������wifi�Լ�ϵͳ��ʼ��������õģ������뿴APP_Init() ����
��Ӹú�����Ҫ���ڿͻ���Ҫ��ϵͳ��ʼ��֮ǰ���õı������߲���
����Ӧ���������ر�printf��ӡ�����Ĵ�ӡ��Ϣ��ͨ������MCU +AT cmd ģʽ
**************************************************************************************************************************/
FLASH_FUNC void _pre_user_app_init()
{
	//close all iot_printf/ printf
	//UART_TSPT_Sendxxx function not close by this function
	//
	//hal_uart_dbg_close();
}

/************************************************************************************************************************
user app main function, 
if you need AT cmd, this function can't loop , must return,
if you not need AT cmd,  just do any thing in this function
this function run in app_main task stack is 1024byte
**************************************************************************************************************************/

/***************************************************************************************************************************

eg:
   gpio 2 is the input mode and the low level is greater than 5s triggers the interrupt,filter low levels less than 5s
   step1: initialize the gpio
   step2: Pin 2 reuse as GPIO
   step3: GPIO 2 set input mode
   step4: GPIO2 set pull up
   step5: GPIO2 filter low levels less than 5s
   step6: GPIO2  set drop edge triggers the interrupt


***************************************************************************************************************************/
void GPIO_Input_Callback(UINT32 channel_no)
{
	int level;
    level = gpio_input_value(2);
	DBG_Printf("GPIO Input Callback channel_no is %d ,level %d\n",channel_no,level);
}
FLASH_FUNC void user_app_init()
{
	gpio_init();
	gpio_set_pin_func(2,GPIO_FUNC);
	gpio_input_config(2);
	gpio_pull_value(2,1);
	gpio_debounce_config(2,5000);
	gpio_interrupt_config(2,GPIO_INT_LOW_LEVEL,GPIO_Input_Callback);
}





