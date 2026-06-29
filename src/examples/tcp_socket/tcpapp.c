/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include <netif.h>
#include "cli.h"
#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "debug.h"
#include "app_wifi.h"
#include "lwip/sockets.h"
#include "lwip/api.h"
#include "net_server.h"


#define USED_SOCKET


#define SERVER_IP_ADDR             "10.0.4.1" /* 192.168.0.110 */
#define CLIENT_IP_ADDR             "10.0.4.100" /* 192.168.0.111 */
#define PORT_NUM            5002
#define BUF_SIZE            20
#define TCP_PACKET_COUNT    1

#if (USE_HI_SDIO)
#include "hi_sdio.h"
extern u32 wakeup_wifi_gpio;
u32 virtual_wakeup_gpio = 0;
extern u8 wakeup_host_reason;
extern int Wakeup_Gpio_Data_Get(void);
extern bool HOST_SDIO_can_wakeup_host();
extern bool HOST_SDIO_INIT_DONE();
#endif //#if (USE_HI_SDIO)

unsigned long  g_ulDestinationIp ;
//unsigned long  g_ulPacketCount = TCP_PACKET_COUNT;
extern int g_rxbyte; 
extern int g_rxcnt;
int b_tcpserver_quit =0;;




//****************************************************************************
//
//! \brief Opening a TCP client side socket and sending data
//!
//! This function opens a TCP socket and tries to connect to a Server IP_ADDR
//!    waiting on port PORT_NUM.
//!    If the socket connection is successful then the function will send 1000
//! TCP packets to the server.
//!
//! \param[in]      port number on which the server will be listening on
//!
//! \return    0 on success, -1 on Error.
//
//****************************************************************************

FLASH_FUNC int do_TcpClient(unsigned short usPort)
{
	struct netconn *conn;
	err_t myerr;
	char Text[]="hello i am tcp client!";
	char buffer[32];
	ip4_addr_t serverip; 		  //Ŀ���IP
	int cnt =0;
	//char *getText;
   // u16 getTextLen;


	serverip.addr = g_ulDestinationIp;;		 
	conn = netconn_new(NETCONN_TCP);	  /* 创建TCP连接  */
	netconn_bind(conn,NULL,usPort);		  /* 绑定本地地址和监听的端口号 */
	hal_sleep(1);
	myerr=netconn_connect(conn,(const ip_addr_t *)&serverip,usPort);			 //连接主机 cnn，目标机IP，端口号
	if(myerr==-1)	{
		iot_printf("%s TCP connect err\n",__func__);
		return -1;
	}else{
		iot_printf("%s TCP connect ok\n",__func__);
	}

 
	while(1){		
		    cnt++;
			memset(buffer,0,sizeof(buffer));
			sprintf(buffer,"%s [%d]\n",Text,cnt);
			/* 建立一个新的netbuf */
			/* 引用这个文本给netbuf */	
			iot_printf("%s TCP _send.... %d\n",__func__,cnt);
			/* 发送文本 */
			if(ERR_OK != netconn_write(conn,(void *)&buffer,strlen(buffer),NETCONN_COPY)){
				iot_printf("%s TCP _send...fail\n",__func__);
				break;
			}
			if(cnt>10){
				break;
			}
			//iot_printf("%s netconn_read\n",__func__);
           // TCPNetbuf = netconn_recv(conn);
		   // netbuf_data(TCPNetbuf,&getText,&getTextLen);
			//iot_printf("%s netconn_recv =%d <%s>\n",__func__,getTextLen,getText);
           // netbuf_delete(TCPNetbuf);  
	}
	iot_printf("%s netbuf_delete\n",__func__);
	
	netconn_close(conn);	   /* 关闭连接	 */
	/* 删除connf */
	while(netconn_delete(conn) != ERR_OK){
	  iot_printf("%s netconn_delete fail\n",__func__);
	  hal_sleep(10);
	}
	return 0;
}

FLASH_FUNC int do_tcp_test_client(int argc, const char **argv)
{
    int iRetVal = 0;
    UNUSED_ARG(argv);
    UNUSED_ARG(argc);
	//dhcp_auto_get_ip(); // try to get host ip by dhcp

    iRetVal = do_TcpClient(PORT_NUM);
    if(iRetVal < 0)
    {
        iot_printf("TCP Client failed\n\r");
    }

	return 0;
}
extern  int cli_process_cmd(char * Line);
#include "gpio.h"
FLASH_FUNC int handle_tcp_app_rx(int s, char * packet ,int packetlength)
{
	UNUSED_ARG(s);
	wifi_printk(WIFI_RX,"%s recv =%s %d",__func__,packet,packetlength);
#if (USE_HI_SDIO)
	if (!strcmp(packet, "WAKEUP")){
		if (HOST_SDIO_can_wakeup_host()){
			wakeup_host_reason = WAKEUP_TYPE_NETWORK;
			virtual_wakeup_gpio = 1;
			gpio_interrupt_disable(wakeup_wifi_gpio);
			HI_WakeupBT_Process(Wakeup_Gpio_Data_Get(),SDIO_INIT_START,0);
		}
	}
	else if (!strcmp(packet, "GOSLEEP")){
		if (HOST_SDIO_INIT_DONE()){
			virtual_wakeup_gpio = 0;
			HI_WakeupBT_Process(!Wakeup_Gpio_Data_Get(),SDIO_INIT_RMMOD,0);
			gpio_interrupt_enable(wakeup_wifi_gpio);
		}
	}
	else 
#endif //#if (USE_HI_SDIO)
	{
		if((packet[0]== 'A') &&(packet[1]== 'T')){
			//flash_cmd(packet,packetlength);
			/*process AT cmd used tcp*/
			cli_process_cmd(packet);
		}
		else {
			if (!strcmp(packet, "WAKEUP")){
				hal_set_sleep_mode(HAL_NO_SLEEP);
				iot_printf("WAKEUP\n"); 
				
			}
			else if (!strcmp(packet, "GOSLEEP")) {
				hal_set_sleep_mode(HAL_LIGHT_SLEEP);
				iot_printf("GOSLEEP\n");
			}
		}
	}

	return 0;
}
#ifndef  USED_SOCKET

//****************************************************************************
//
//! \brief Opening a TCP server side socket and receiving data
//!
//! This function opens a TCP socket in Listen mode and waits for an incoming
//!    TCP connection.
//*********************************************************
FLASH_FUNC int do_TcpServer(unsigned short usPort)
{
    struct netconn *conn, *newconn = NULL;
    struct netbuf        *TCPNetbuf;
	char *getText;
    u16 getTextLen;
	//char buffer[32];
	//char Text[]="hello i am Server!";
	//int cnt =0;
	conn = netconn_new(NETCONN_TCP);	  /* 创建TCP连接  */
	if(conn == NULL)		
		 return -1;
	netconn_bind(conn,NULL,usPort); 		  /* 绑定本地地址和监听的端口号 */	
	iot_printf("%s TCP listening\n",__func__);
	/* 进入监听状态 */	 
	netconn_listen(conn);	 

	do{	
		iot_printf("%s netconn_accept\n",__func__);
		newconn = netconn_accept(conn);    /*阻塞当前进程到有数据接收 */
		if(newconn == NULL)	{ 
			iot_printf("%s newconn == NULL fail\n",__func__);
			return -1;
		}
		iot_printf("%s netconn_accept OK\n",__func__);

	    while(1)
	    {       			
				//iot_printf("%s netconn_read\n",__func__);
	            netconn_recv(newconn,&TCPNetbuf);
				if(TCPNetbuf == NULL)
					break;
			    netbuf_data(TCPNetbuf,&getText,&getTextLen);
				handle_tcp_app_rx(0,getText,getTextLen);
	            netbuf_delete(TCPNetbuf);  
				g_rxbyte += getTextLen;
				g_rxcnt++;  
			//if(ERR_OK != netconn_write(newconn,(void *)&buffer,strlen(buffer),NETCONN_COPY)){
			//	iot_printf("%s TCP _send...fail\n",__func__);
			//	break;
			//}
	     
	    }
		
		iot_printf("%s netconn_close2\n",__func__);
		netconn_close(newconn); 	  /* 关闭连接	*/
				   
		while(netconn_delete(newconn) != ERR_OK){
			iot_printf("%s netconn_delete fail\n",__func__);
			hal_sleep(10);
		 }
	
		
	}while(!b_tcpserver_quit);
	
	while(netconn_delete(conn) != ERR_OK){
		iot_printf("%s netconn_delete fail\n",__func__);
		hal_sleep(10);
	}

    return 0;
}



FLASH_FUNC int do_tcp_test_server(int argc, const char **argv)
{
    int iRetVal = 0;

	b_tcpserver_quit = 0;

    iRetVal = do_TcpServer(PORT_NUM);
    if(iRetVal < 0)
    {
        iot_printf("TCP Server failed\n\r");
    }

	return 0;
}

FLASH_FUNC void  tcpapp_thread(void *param)
{	
	ip4_addr_t netmask, gw, ip_addr;
	int ret = TRUE;
	
	TaskDebug_Put(); 
	
	wifi_printk(WIFI_OS,"tcpapp_thread \n"); 
	ret = atbmwifi_wait_connect();
	if(ret == TRUE){
		/*tcp server demo*/
		do_tcp_test_server(NULL,NULL);
		
		/*tcp client demo*/
		//g_ulDestinationIp = inet_addr(SERVER_IP_ADDR);
		//do_tcp_test_client(NULL,NULL);
	}

	//hal_destroy_thread(NULL);
}



FLASH_FUNC void TCP_APP_Init(void)
{

	iot_printf("TCP_APP_Init main++ \n");
	hal_thread_t 	thread; 
	thread.fn 		= tcpapp_thread; 
	thread.name 		= "tcpapp_thread";
	thread.stack_size 	= CONFIG_TCPIP_APP_STK_SIZE; 
	thread.arg 		= NULL; 
	thread.prio 		= CONFIG_TCPAPP_THREAD_PRIORITY;
	thread.task		= NULL;
	thread.ptos		= NULL;
	hal_create_thread(&thread);

}

#else //USED_SOCKET

/*tcp app socket server demo,this is just for server demo*/
FLASH_FUNC void TCP_APP_Init(void)
{
	tcp_server_init_socket(PORT_NUM,INADDR_ANY,handle_tcp_app_rx,NULL);
}

FLASH_FUNC int TCP_Client_Txrx_Create(u16 port,u32 ip,u8 low_power)
{
	int ret = 0;

	ret = tcp_client_init_socket(port,ip,handle_tcp_app_rx,NULL,low_power);
	if (ret == -1){
		iot_printf("tcp_client_init_socket error\n");
	}

	return ret;
}
#endif //USED_SOCKET
