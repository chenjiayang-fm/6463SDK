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
#include "wifi_api.h"




#define SERVER_IP_ADDR             "10.0.4.1" /* 192.168.0.110 */
#define CLIENT_IP_ADDR             "10.0.4.100" /* 192.168.0.111 */

#define PORT_NUM           5001

unsigned long  g_ulDestinationIp;
extern int g_rxbyte;
extern int g_rxcnt;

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

FLASH_FUNC int do_UdpClient(unsigned short usPort)
{
	struct netconn *conn;
	struct netbuf  *UDPNetbuf;
	ip4_addr_t destip;		  //目标机IP
	unsigned short destport; 	  //目标机端口号
	int cnt=0;	
	unsigned char Text[]="hello i am udp client!";
	char buffer[32]={0};

	destip.addr = g_ulDestinationIp;		 
	destport=usPort;	
	  
	// iot_printf("%s netconn_new..\n",__func__);
	/* 建立一个新的netbuf */
	conn = netconn_new(NETCONN_UDP);	   //创建UDP连接
	netconn_bind(conn,IP_ADDR_ANY, usPort);   //绑定端口号
	
	//iot_printf("%s  connect...\n",__func__);
	 /* 连接远程主机 */
	netconn_connect(conn,(const ip_addr_t *)&destip,destport);
	 
	/* 建立一个新的netbuf */
    UDPNetbuf= netbuf_new();	 

	while(1)
	{
		cnt++;
		memset(buffer,0,sizeof(buffer));
		sprintf(buffer,"%s [%d]",Text,cnt);		
		/* 引用这个文本给netbuf */
		netbuf_ref(UDPNetbuf,buffer, strlen(buffer));
		/* 发送文本 */
		iot_printf("%s _send..%d\n",__func__,cnt);
		netconn_send(conn,UDPNetbuf);		
	}  
	
	/* 删除conn和buf */
	netconn_delete(conn);
	netbuf_delete(UDPNetbuf);				//释放缓冲区
}


//****************************************************************************
//
//! \brief Opening a TCP server side socket and receiving data
//!
//! This function opens a TCP socket in Listen mode and waits for an incoming
//!    TCP connection.
//! If a socket connection is established then the function will try to read
//!    1000 TCP packets from the connected client.
//!
//! \param[in] port number on which the server will be listening on
//!
//! \return     0 on success, -1 on error.
//!
//! \note   This function will wait for an incoming connection till
//!                     one is established
//
//****************************************************************************
FLASH_FUNC int do_UdpServer(unsigned short usPort)
{
	struct netconn *conn;
	struct netbuf  *UDPNetbuf;
	//unsigned char Array[]="hello i am udp Server!";
	char *getText;
    u16 getTextLen;
	int loop = 0;
	  
	/* 建立一个新的netbuf */
	conn = netconn_new(NETCONN_UDP);	   //创建UDP连接
	netconn_bind(conn,IP_ADDR_ANY, usPort);   //绑定端口号
		 
	//iot_printf("%s netconn_read\n",__func__);
	while(1)
	{		
		netconn_recv(conn,&UDPNetbuf);
		netbuf_data(UDPNetbuf,(void **)&getText,&getTextLen);
		//iot_printf("%s recv =%d (%s)\n",__func__,getTextLen,&getText[getTextLen-8]);
		g_rxbyte += getTextLen;
		g_rxcnt++;
		loop++;
		netbuf_delete(UDPNetbuf);
	}  
	
	/* 删除conn*/
	netconn_delete(conn);
}

	/*udp clinet demo code*/
FLASH_FUNC void udp_app_client_init()
{
	int iRetVal = 0;

	g_ulDestinationIp = inet_addr(SERVER_IP_ADDR);
	//ip_addr.addr = inet_addr(CLIENT_IP_ADDR);
	//netif_set_ipaddr(g_wifinetif[0], &ip_addr);
    iRetVal = do_UdpClient(PORT_NUM);
    if(iRetVal < 0)
    {
        iot_printf("UDP Client failed\n\r");
    }

}
	/*udp server demo code*/
FLASH_FUNC void udp_app_server_init()
{
	int iRetVal = 0;
    iRetVal = do_UdpServer(PORT_NUM);
    if(iRetVal < 0)
    {
        iot_printf("UDP Server failed\n\r");
    }

}


FLASH_FUNC void udpapp_thread(void *param)
{	
	//struct ip_addr   ip_addr;
	UNUSED_ARG(param);
	wifi_printk(WIFI_OS,"udpapp_thread \n");
 
	atbmwifi_wait_connect();
	
	/*udp server demo code*/
	udp_app_server_init();
	/*udp clinet demo code*/
	//udp_app_client_init();

	//hal_destroy_thread(NULL);
}

FLASH_FUNC void UDP_APP_Init(void)
{
	/*create udp app thread */
	iot_printf("UDP_APP_Init main++ \n");
	hal_thread_t 	thread; 
	thread.fn 		= udpapp_thread;
	thread.name 		= "udpapp_thread";
	thread.stack_size 	= CONFIG_TCPIP_APP_STK_SIZE;
	thread.arg 		= NULL;
	thread.prio 		= CONFIG_TCPAPP_THREAD_PRIORITY;
	thread.task		= NULL;
	thread.ptos		= NULL;
	hal_create_thread(&thread);

}



