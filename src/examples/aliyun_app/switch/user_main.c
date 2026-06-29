/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "hal.h"
#include "debug.h"
#include "app_wifi.h"
#include "gpio.h"
//#include "uart.h"
#include "os_api.h"
#include "app_AT_cmd.h"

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
�ͻ�ʹ�õ�main ����
�����������ͻ���������Լ��Ĵ��룬
��Ҫע�����AT ָ��Ĵ��?�������������֮�����еģ�
���������Ҫʹ��AT ָ����������������ѭ����
�������ѭ���Ĳ�����Ҫ�����µ�task����task�д��?
�����Ҫʹ�� AT ָ���ǿ����������������룻
��user_app_init ��������tcp/udp/web ��demo code�� �����Ҫ����ֱ��ɾ��
***************************************************************************************************************************/
FLASH_FUNC void user_app_init(){

	//hal_uart_dbg_close();

	/*demo1
	a simple tcp/ip demo code*/
	//Demo_APP_Init();
	//TCP_APP_Init();
	/*a simple udp demo code*/
	//UDP_APP_Init();

	/* demo2
	a simple web_server   demo code 
	used netconn_xxx function
	*/
	//web_server_init();
	

	/* demo3 a simple web_server	demo code 
	   used lwip_xxx socket function
	*/
	//web_server_socket_init();

	//hailin_http_ota_APP_Init();
	/*demo4  mbedtls */
#ifdef ATBM_MBEDTLS_OPEN
	//atbm_mbedtls_init();
#endif	


	/*demo5  tftp */
	// Tftp_APP_Init


	/*demo6 JD joylink plug app*/
	//Joylink_Plug_APP_Init();


	/*demo7 http OTA*/
	//sample_http_ota_APP_Init();


	//
	///to do add user self code here
	//
	//hal_ps_gpio_wakeup_set(23,true);
	Alink_network_init();


}





