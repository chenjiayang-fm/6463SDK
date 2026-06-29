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
锟酵伙拷使锟矫碉拷init 锟斤拷锟斤拷
锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟絯ifi锟皆硷拷系统锟斤拷始锟斤拷锟斤拷锟斤拷锟斤拷玫模锟斤拷锟斤拷锟斤拷肟碅PP_Init() 锟斤拷锟斤拷
锟斤拷痈煤锟斤拷锟斤拷锟揭拷锟斤拷诳突锟斤拷锟揭拷锟较低筹拷锟绞硷拷锟街帮拷锟斤拷玫谋锟斤拷锟斤拷锟斤拷卟锟斤拷锟�
锟斤拷锟斤拷应锟斤拷锟斤拷锟斤拷锟斤拷锟截憋拷printf锟斤拷印锟斤拷锟斤拷锟侥达拷印锟斤拷息锟斤拷通锟斤拷锟斤拷锟斤拷MCU +AT cmd 模式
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
  PWM output frequency is 10000 and duty cycle is 5000
***************************************************************************************************************************/

/*
 	 use gpio 18 19 20 21 22 23 24 25 26 27
 */
void pwm_test_case0()
{
	u8 channel;
	u32 clock_source;
	//为GPIO 1申请一个PWM 通道
	channel = pwm_alloc(1);

	//设置输入时钟
	pwm_set_clock_source(1,true);

	//获取输入时钟
	clock_source = pwm_get_clock_source(1);
	iot_printf("pwm channel %d clock_source 0x%x\n",channel,clock_source);

	//设置输出频率
	pwm_set_freq(1,1000000);

	//设置占空比并开始PWM输出
	pwm_set_duty(1,500000);

	lmac_Wait(5000000);

	//关闭输出
	pwm_disable(1);
}

FLASH_FUNC void user_app_init()
{
	pwm_test_case0();

}




