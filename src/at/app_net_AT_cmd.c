/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  redistribute it and/or modify
 *
*****************************************************************************************************************/

#include "app_AT_cmd.h"
#include "lwip/sockets.h"
#include "lwip/api.h"
#include "lwip/lwipopts.h"
#include "lwip/netdb.h"
#include "wifi_api.h"
#include "joylink_smnt.h"
#include "os_api.h"
#include "cmd_line.h"
#include "atbmconn.h"
#include "sntp.h"
#include "uart/uart.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "atbm_etf.h"
#include "net_server.h"
#include "atbm_wifi_driver_api_export.h"
#include "hal.h"


#ifdef AT_SSLCONN
#include "atbm_mbedtls_app.h"
#endif
#include "app_net_AT_cmd.h"

#ifdef CONFIG_SHENGTENG
BOOL SOCKETMUX_flag = TRUE;
#else
BOOL SOCKETMUX_flag = FALSE;
#endif
/*transparent  mode*/
volatile BOOL IPMODE = FALSE;

BOOL g_poc_tcp_enable = FALSE;

#ifdef AT_SSLCONN
mbedtls_cli_connect_t cli_connect = {
    .state = MBEDTLS_CLIENT_STATE_IDLE
};
static mbedtls_st session;
#endif
extern uint32 AT_smart_config_flag;
//static BOOL serverEn = FALSE;
/*smartconfig type: atbm smartconfig or joylink*/
extern uint8 smt_type;
extern joylink_smnt_priv_t joylink_priv;
extern char UART_TSPT_RxStr[TSPT_RX_BUF_SIZE];
extern u32_t Uart_TSPT_buffer_len;
extern mutex_t socket_mutex;
extern uint32 realtime_stamp;
/*
 * == 1 Net_Sarial mode uart transparent mode
 * == 0 AT mode
*/
extern u32_t Uart_TSPT_Enable_flag;
extern FLASH_FUNC int get_host_by_name(char *hostname, uint32_t *addr);
extern int atbmwifi_wait_ipaddr_ok(/*struct netif * netdev*/); 
struct iot_ip_param ip_params_user_set;
extern void sample_http_ota_APP_Init(char * http_url);
extern void Command_SetPolling(int Polling);
extern void Console_SetPolling(int Polling);
extern int Command_ClearRxFifo();
extern int UART_TSPT_NetData_GetLine_PassThough(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout);
extern int UART_TSPT_NetData_GetLine_Ex(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout);
extern void Lmac_ResetRetryTxLiveTime();
extern u32 lwip_mem_free_size_get();
extern bool sntp_is_done();
extern void CmdLine_GetNetOption(char *pLine, u32 *_l, u32 *_t, u32 *_b, u32 *_p, u32 *_n, bool *udp);

FLASH_FUNC	int parse_8266_ip_cmd(char *pLine)
{		
	char * str;	
	int ret = -1;
	u32 static_ipaddr;
	u32 static_ipmask;
	u32 static_gwaddr;
	
	str = CmdLine_GetToken_String(&pLine);
	if (strlen(str) > 3)
	{
		static_ipaddr = inet_addr(str);	
		str = CmdLine_GetToken_String(&pLine);
		if (strlen(str) > 3)
		{
			static_gwaddr = inet_addr(str);		
			str = CmdLine_GetToken_String(&pLine);
			if (strlen(str) > 3)
			{
				static_ipmask	= inet_addr(str);	
				ip_params_user_set.static_ipaddr = static_ipaddr;
				ip_params_user_set.static_gwaddr = static_gwaddr;
				ip_params_user_set.static_ipmask = static_ipmask;
				ret = 0;
			}
		}else
		{
			ip_params_user_set.static_ipaddr = static_ipaddr;
			#if LWIP_IPV4 && LWIP_IPV6
			ip_params_user_set.static_gwaddr = g_wifinetif[0]->gw.u_addr.ip4.addr;
			ip_params_user_set.static_ipmask = g_wifinetif[0]->netmask.u_addr.ip4.addr;
			#else
			ip_params_user_set.static_gwaddr = g_wifinetif[0]->gw.addr;
			ip_params_user_set.static_ipmask = g_wifinetif[0]->netmask.addr;
			#endif
			ret = 0;
		}
	}
	
	return ret;	
      
}

FLASH_FUNC	int parse_ip_cmd(char *pLine)
{		
	char * str;	

	if (!memcmp("IP",pLine,2))
	{
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("IP",str,2)) {			
			str = CmdLine_GetToken(&pLine);
			ip_params_user_set.static_ipaddr = inet_addr(str);				
		}

		str = CmdLine_GetToken(&pLine);
		if (!memcmp("NETMASK",str,7)) {
			str = CmdLine_GetToken(&pLine);
			ip_params_user_set.static_ipmask	= inet_addr(str);		
		}

		str = CmdLine_GetToken(&pLine);
		if (!memcmp("GW",str,2)) {
			str = CmdLine_GetToken(&pLine);
			ip_params_user_set.static_gwaddr = inet_addr(str);			
		}
	}	
	return 0;	

}

FLASH_FUNC int parse_dns_cmd(char *pLine)
{		
	char * str;	
	u32 dns1=0, dns2=0;

	if (!memcmp("OFF",pLine,3)){
		iot_boot_volatile_sect.STA_tcpip_param.static_dns = 0;
		return 0;
	}else if(!memcmp("ON",pLine,2)){
		iot_boot_volatile_sect.STA_tcpip_param.static_dns = 1;
	}else{
		return 1;
	}

	str = CmdLine_GetToken(&pLine);
	if (!memcmp("DNS1",pLine,4))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		dns1 = inet_addr(str);
		if((dns1 == 0) || (dns1 == 0xFFFFFFFF)){
			return 1;
		}
		memcpy(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1, &dns1, sizeof(u32));
	}
	
	if(!memcmp("DNS2",pLine,4)){
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		dns2 = inet_addr(str);
		if((dns2 == 0) || (dns2 == 0xFFFFFFFF)){
			return 1;
		}
		memcpy(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2, &dns2, sizeof(u32));
	}
	return 0;
}


/* example: AT+ALIYUN_TEST  awss */
FLASH_FUNC void AT_Aliyun_test(char *pLine)
{
#ifndef ARDUINO
#ifdef CONFIG_ALI_YUN
	if(!strncmp(pLine, "ota", strlen("ota"))){
		iot_printf("----start ota sample----\n");
		at_mqtt_ota_main();
	}
	else if(!strncmp(pLine, "awss", strlen("awss"))){
		iot_printf("----start awss----\n");
		awss_test_main();
	}
	else if(!strncmp(pLine, "solo", strlen("solo"))){
		iot_printf("----start solo----\n");
		solo_example();
	}
	else{
		iot_printf("----invalid param----\n");
	}
#endif //CONFIG_ALI_YUN
#endif //#ifndef ARDUINO
}

/* 
 * 使用方法: AT+POC_TCP 1
 * 注意事项：
 *  1) POC目前只对TCP有效
 *  2) 在使用iperf前开启POC才会生效
 * 后续可以持续优化的点：
 *  1) 对于rexmit重传包，可以在skb->flags中打上特殊的标记，在刚送到hmac时 atbmwifi_ieee80211_subif_start_xmit()，如果flags中有标记，把报文优先级调整到VO队列
 *  2) 对于携带flags的重传包，TX_EncryptComplete入队时可以通过Q_AT_HEAD参数插入队头；
 *  3) 瓶颈：PAS发包队列存在短暂延迟和前序缓存包，rexmit写到tx hw queue里的包并不会马上发出去。server在没有收到重传包时不会回复pcb->unacked队列中其他报文的ack，
 *     导致pcb->snd_buf不能及时释放，iperf的sendto无法继续写入报文，从而出现lwip_send wait，吞吐掉坑。
 */
FLASH_FUNC void AT_PocTcp(char *pLine)
{
	unsigned int enable = 0;
	
	if(pLine){
		CmdLine_GetInteger(&pLine, &enable);
	}
	g_poc_tcp_enable = !!enable;
	iot_printf("switch poc tcp %u\n", g_poc_tcp_enable);

	return ;
}


#if SMARTCONFIG_SUPPORT
extern unsigned char airkiss_smt_random;
extern unsigned char aikiss_found;

/*
  function:  smartConfigLinkedNotify_sample
  params: none
  description:
                After smartconfig done! some APP listening broadcast msg from wifi device.
                This function will send smart config done msg with device's mac address! 
                after App received the done msg, quit from samrtconfig waiting.
                This function should be called after connected with AP and IP address set or leased.
*/
/*
  function:  smartConfigLinkedNotify_sample
  params: none
  description:
                After smartconfig done! some APP listening broadcast msg from wifi device.
                This function will send smart config done msg with device's mac address!
                after App received the done msg, quit from samrtconfig waiting.
                This function should be called after connected with AP and IP address set or leased.
*/
FLASH_FUNC int smartConfigLinkedNotify_sample(void)
{


    int sock_id = -1;
    u16 i =0;
    int ret = 0;
    char smart_msg[32] = {"smart_config"};
    char ch_mac_addr[32] = {0};
    u8 mac_addr[6] = {0};
    int mac_start_pos = 0;
    struct sockaddr_in addrto,local_addr;
    u32 local_ip,socket_ip;

	#if LWIP_IPV4 && LWIP_IPV6
    local_ip = g_wifinetif[0]->ip_addr.u_addr.ip4.addr;
    #else
    local_ip = g_wifinetif[0]->ip_addr.addr;
	#endif
    socket_ip = local_ip | 0xff000000;
    iot_printf("local ip =  %X socket_ip = %X\n",local_ip, socket_ip );

    if ((sock_id = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
    {
        iot_printf("SOCK_DGRAM socket error!\n");
        return false;
    }

    const int opt = 1;
    //设置该套接字为广播类型，
    int nb = 0;
    nb = setsockopt(sock_id, SOL_SOCKET, SO_BROADCAST, (char *)&opt, sizeof(opt));
    if(nb == -1)
    {
        iot_printf("set socket error...!\n");
        closesocket(sock_id);
        return false;
    }

    bzero(&addrto, sizeof(struct sockaddr_in));
    addrto.sin_family = AF_INET;
    addrto.sin_addr.s_addr = socket_ip;
	if(aikiss_found != 0)
	{
		iot_printf("aikiss random:%02X\n", airkiss_smt_random);
	   	addrto.sin_addr.s_addr = htonl(INADDR_BROADCAST);
   		addrto.sin_port = htons(10000);
	}else
		{
		  addrto.sin_addr.s_addr = socket_ip;
		addrto.sin_port = htons(3778);
		}
   
    int nlen = sizeof(addrto);

    bzero(&local_addr, sizeof(struct sockaddr_in));
    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = local_ip;
    local_addr.sin_port = htons(9999);

    iot_printf("send start.....!\n");

    mac_start_pos = strlen(smart_msg);
    smart_msg[mac_start_pos] =' ';
    mac_start_pos = mac_start_pos + 1;
    atbm_wifi_get_mac_addr(mac_addr);
    sprintf(ch_mac_addr, "%02x:%02x:%02x:%02x:%02x:%02x", mac_addr[0], mac_addr[1], mac_addr[2],
                                                          mac_addr[3], mac_addr[4], mac_addr[5]);

    memcpy(&smart_msg[mac_start_pos], ch_mac_addr, strlen(ch_mac_addr));

    ret = bind(sock_id,(struct sockaddr*)&local_addr,sizeof(struct sockaddr_in));
    if(ret == -1)
    {
    	iot_printf("bind error.....!\n");
    }

    for(i = 0; i < 300; i++)
    {
        //从广播地址发送消息
		if(aikiss_found != 0)
		{	
		 	smart_msg[0] = airkiss_smt_random;
			ret = sendto(sock_id, smart_msg, 1, 0, (struct sockaddr*)&addrto, nlen);
		}else
		{
   			ret = sendto(sock_id, smart_msg, strlen(smart_msg), 0, (struct sockaddr*)&addrto, nlen);
		}
        if(ret<0)
        {
            iot_printf("send error.....!\n");
            break;
        }
        else
        {
        	//iot_printf("i = %d smart_msg:%s ok ret:%d\n",i, smart_msg, ret);
        }
		
		if (AT_smart_config_flag & SMART_EXIT_PRE)
		{
			break;
		}
        mdelay(20);
    }
    closesocket(sock_id);
    iot_printf("send end.....!\n");
    return 0;
}
#endif


FLASH_FUNC void AT_TcpIpConfig(char *Args)
{
	UN_USED_PARAMS(*Args);
}

int g_rxbyte=0;
int g_rxcnt=0; 

static void AT_IperfStatus(char *Args)
{	
	int loop =0;
	int rxbyte=0;
	unsigned int timeout = 10;
	
	if(Args){	
	    CmdLine_GetInteger(&Args, &timeout);
	}

	if(timeout > 10000)
		timeout = 10000;

	
	for(loop=0;loop<timeout;loop++){
		rxbyte = g_rxbyte-rxbyte;
		iot_printf("g_rxcnt %d,rxbyte %d [%d]Kbps\n",g_rxcnt,rxbyte,(rxbyte*8/1000));
		rxbyte = g_rxbyte;
		mdelay(1000);
	}
	g_rxbyte = 0;
	g_rxcnt = 0;
}

FLASH_FUNC void AT_TcpIpStatus(char *Args)
{	
	UN_USED_PARAMS(*Args);
}

static int b_iperf_run =-1;

#define CONFIG_IPERFS_STK_SIZE 2048
#define CONFIG_IPERFS_THREAD_PRIORITY 7
#define CONFIG_IPERFC_THREAD_PRIORITY 7
#define IPERF_TCP_TX_BUF_SIZE         (5 * TCP_MSS)
#define IPERF_TCP_RX_BUF_SIZE         (7 * TCP_MSS)

//#define AT_IPERF_SSL
#ifdef AT_IPERF_SSL
#ifdef CONFIG_MBEDTLS_SUPPORT
#define	 IPERF_SSL_TASK_STK_SIZE 1024*8
#define  IPERF_SSL_THREAD_PRIORITY CONFIG_TCPAPP_THREAD_PRIORITY
FLASH_FUNC void iperf_ssl_thread(void *param);
FLASH_FUNC void AT_IperfSslTest(char* pLine)
{
	sys_thread_new("iperf_ssl", iperf_ssl_thread, pLine,IPERF_SSL_TASK_STK_SIZE,CONFIG_LMAC_THREAD_PRIORITY);
}
#else  //CONFIG_MBEDTLS_SUPPORT
#undef AT_IPERF_SSL 
#endif //CONFIG_MBEDTLS_SUPPORT
#endif //AT_IPERF_SSL


/* AT+iperfs    test TCP rx throughput */
static void iperf_server(void* pLine)
{
	//UN_USED_PARAMS(pLine);
	int  socket_id = -1, socket_server = -1, size, err;
	bool udp = false;
	struct sockaddr_in serv;
	struct sockaddr addr;
	int port = 5001;
	u32 starttime = 0, rcv_byte_counter = 0, pre_couner = 0, timeindex = 0;
	unsigned char *net_rcv_buff = NULL;
	int iperf_err_check =0;
	int timeout;

	CmdLine_GetNetOption(pLine,NULL,NULL,NULL,(u32 *)&port,NULL,&udp);

	memset(&serv, 0, sizeof(struct sockaddr_in));
	if(udp){		
		iot_printf("==UDP==");
	}	
	else {
		iot_printf("==TCP==");
	}
	iot_printf("RX Iperfs start \n");
	
	serv.sin_family = AF_INET;
	serv.sin_port = htons(port);	
	serv.sin_addr.s_addr = htons(INADDR_ANY); // htons(INADDR_ANY);
	if(udp){
		socket_server = socket(AF_INET, SOCK_DGRAM, 0);
	}
	else {
		socket_server = socket(AF_INET, SOCK_STREAM, 0);
	}
	if((socket_server == -1)||( socket_server >= NUM_SOCKETS))
	{
		iot_printf("AT_RXIperfTestfunc err1,port %d sock %d\n",port,socket_server);
		return;
	}
	err = bind(socket_server, (struct sockaddr*)&serv, sizeof(struct sockaddr_in));
	if(err == -1)
	{
		iot_printf("AT_RXIperfTestfunc err2,port %d socket_server %d errno %d\n",port,socket_server, errno);
		closesocket(socket_server);
		return;
	}
	iot_printf("AT_RXIperfTestfunc ,port %d socket_server %d\n",port,socket_server);
	if(!udp){
		err = listen(socket_server, 4);
	}
		
	if(err == -1)
	{
		iot_printf("AT_RXIperfTestfunc err3,port %d\n",port);	
		closesocket(socket_server);
		return;
	}
	else
	{	
		if(udp){
			socket_id=socket_server;
		}
		else {
			fd_set fdsw;
			int ret=0,optval=1,set_nonblocked=1;
			struct timeval timeout;

			ret = ioctlsocket(socket_server, FIONBIO, &optval);
			if (ret < 0){
				iot_printf("socket set nonblock err, use block accept\n");
				set_nonblocked = 0;
			}

			size = sizeof(struct sockaddr);
			socket_id = accept(socket_server, &addr, (socklen_t*)&size);
			if(socket_id == -1)
			{
				if (set_nonblocked){
					timeout.tv_sec = 1;
					timeout.tv_usec = 0;
					while (b_iperf_run){
						FD_ZERO(&fdsw);
						FD_SET(socket_server, &fdsw);
						ret = select(socket_server+1, &fdsw, NULL, NULL, &timeout);
						if (ret > 0){
							if (FD_ISSET(socket_server, &fdsw)){
								socket_id = accept(socket_server, &addr, (socklen_t*)&size);
								if (socket_id != -1){
									break;
								}
							}
						}
					}
					if (!b_iperf_run){
						goto server_exit;
					}
				}
				else {
					iot_printf("AT_RXIperfTestfunc accept err1\n");
					closesocket(socket_server);
					return;
				}
			}
			iot_printf("accept socket_id:%d\n", socket_id);
			if (set_nonblocked){
				optval = 0;
				ret = ioctlsocket(socket_server, FIONBIO, &optval);
				if (ret < 0){
					iot_printf("WARN.ioctlsocket block err\n");
				}
			}
		}
		net_rcv_buff = os_malloc(IPERF_TCP_RX_BUF_SIZE);
		if(net_rcv_buff == NULL)
		{
			iot_printf("os_malloc failed socket_id:%d\n", socket_id);
			closesocket(socket_id);
			closesocket(socket_server);
			return;
		}
	    // Set the socket IO timeout
#if (LWIP_SO_SNDRCVTIMEO_NONSTANDARD==1)
		if(udp){
			timeout  = 2000;
		}
		else {
			timeout  = 10000;
		}
#else
		#error "LWIP_SO_SNDRCVTIMEO_NONSTANDARD = 1 ,now not support"
#endif
		if( setsockopt(socket_id, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0 )
	    {
			closesocket(socket_id);
			closesocket(socket_server);
            if(net_rcv_buff != NULL){
                kfree(net_rcv_buff);
            }
			return;
	    }
		starttime = jiffies;
		while(b_iperf_run>0)
		{
			//lwip_recv(int s, void *mem, size_t len, int flags)
			size = recv(socket_id, net_rcv_buff, IPERF_TCP_RX_BUF_SIZE, 0/*MSG_DONTWAIT*/);
			
			//iot_printf("net_rcv_buff size:%d\n",size);
			if (size ==  - 1)
			{	
				if(udp)
				{
					continue;
				}
				else 
				{
					p_err("tcp_recv fatal err:%d,%d\n", socket_id, errno);
					break;
				}
			}			
			/*scoket connnection closed ....*/			
			else if (size == 0)
			{	
				if (errno != 0)
					break;
				iot_printf("size:%d close_socket socket_id:%d\n", size, socket_id);
				continue;
			}

			if(((s32)jiffies - (s32)starttime) > 1000)  //update status every 1 second.
			{
				iot_printf("Time:[%d-%d]second, Rx:[%d]Kbytes [%d]Kbps/sec %d\n",timeindex, (timeindex+1), (rcv_byte_counter - pre_couner), (rcv_byte_counter - pre_couner) *8/1000 ,iperf_err_check);
				starttime = jiffies;
				if((rcv_byte_counter - pre_couner) == 0)
					iperf_err_check++;
				else 
					iperf_err_check = 0;
				pre_couner = rcv_byte_counter;
				timeindex = timeindex + 1;
				
				if(iperf_err_check > 5){
					iot_printf("iperf_err_check:%d\n", iperf_err_check);
					break;
				}
			}

			rcv_byte_counter = rcv_byte_counter + size;	
		}
		iot_printf("Time:[0 - %d sec],Rxbyte %u averg [%d]Kbps\n\n",timeindex,rcv_byte_counter,(rcv_byte_counter*8/1000/timeindex));
		kfree(net_rcv_buff);
		net_rcv_buff = NULL;
		shutdown(socket_id, 0);
		closesocket(socket_id);
	}		
server_exit:
	closesocket(socket_server);
	iot_printf("iperfs close and quit!!\n");
	b_iperf_run = -1;
}



/*
添加了一个通过iperf -c xx.xx.xx.xx ，测试发送throughput 功能
*/
SEC_TEXT_L2_FUNC static void iperf_client_tcp(void *param){
	
	int socket_s = -1;
	int nodelay=0;
	struct sockaddr_in sockaddr;
	char *send_buf;//(char *)(0x830000);
	char *str;
	int length = IPERF_TCP_TX_BUF_SIZE;
	int TotaLen;
	long tick1 = 0;
	long tick2 = 0;
	long os_tick1 = 0;
	char speed[32]={0};
	char * pLine = (char *)param;
	int timeindex=0;
#if (LWIP_SO_SNDRCVTIMEO_NONSTANDARD==1)
	int sendtimeout;
#else	
	struct timeval sendtimeout;
#endif
	u16 iperf_port = 5001;
	u32 time_limit = 0;
	u32 tot_pkt_len = 0;
	
	str = CmdLine_GetToken(&pLine);	
	sockaddr.sin_addr.s_addr = inet_addr(str);
	send_buf = malloc(length) ;
    if( (send_buf== NULL)) {
		goto done;
	}

	CmdLine_GetNetOption(pLine,0,&time_limit,0,(u32 *)&iperf_port,0,0);

	iot_printf("lwip_socket %s port %u -t %u\n",str, iperf_port, time_limit);

	if((socket_s = lwip_socket(PF_INET, SOCK_STREAM, IP_PROTO_TCP)) < 0){ 
		iot_printf("unable to create socket for Iperf\r\n"); 
        kfree(send_buf);
	    return; 
	}	
	
	/* connect to iperf server */
	sockaddr.sin_family      = AF_INET;
	//sockaddr.sin_addr.s_addr = inet_addr(ip); 
	sockaddr.sin_port        = htons(iperf_port);
	//iot_printf("lwip_connect %x\n",sockaddr.sin_addr.s_addr);
	if(lwip_connect(socket_s, (struct sockaddr*)&sockaddr, sizeof(sockaddr)) < 0)
	{
		iot_printf("unable to connect to iperf server\n");
		goto done;
	}
	
	
#if (LWIP_SO_SNDRCVTIMEO_NONSTANDARD==1)
	sendtimeout = 5*1000;
	printf("setsockopt SO_SNDTIMEO timeout: %ds\n", (int)sendtimeout);
#else
	sendtimeout.tv_sec = 5;
	sendtimeout.tv_usec = 0;
	printf("setsockopt SO_SNDTIMEO timeout: %ds\n", (int)sendtimeout.tv_sec);
#endif 
	lwip_setsockopt(socket_s, SOL_SOCKET, SO_SNDTIMEO, &nodelay, sizeof(int));

			
	iot_printf("Connected to iperf server\n");
	os_tick1= hal_get_os_ms_time();
	while(b_iperf_run>0){
		#if 0
		tick2=xTaskGetTickCount();
		if(tick2-tick1>=5000/portTICK_PERIOD_MS){
			float f;
			f=(float)(TotaLen/((tick2-tick1)*portTICK_PERIOD_MS/125));
			f/=1024.0f;
			snprintf(speed,sizeof(speed),"%4.4f Mbps!\n",f);
			iot_printf("%s",speed);
			tick1=tick2;
			TotaLen=0;
		}
		#endif
		tick1= hal_get_os_ms_time();
__resend:
		if(lwip_send(socket_s, send_buf, length, MSG_MORE|MSG_DONTWAIT)<0){
			//iot_printf("lwip_send fail \n");
			//break;
			hal_sleep(1);
			tick2=hal_get_os_ms_time();
			if(tick2-tick1>1500){
				iot_printf("<warning>iperf wait(%d) \n",tick2-tick1);
				//tcp_tx_test();					
				tick1= hal_get_os_ms_time();
			}
			if(tick2-tick1>10000){
				iot_printf("=====>iperf timeout %d,stop it \n",tick2-tick1);
				//tcp_tx_test();					
				//tick1= hal_get_os_ms_time();
				break;
			}
			if(b_iperf_run>0)
				goto __resend;
		}
		else {
			TotaLen+=length;
			if(lwip_mem_free_size_get()< 10*1600){
				int loop = 100;
				while(lwip_mem_free_size_get() < 10*1600){
					hal_sleep(5);
					if(loop-- <0)
						break;
				}
				//iot_printf("hal_sleep 10 (%d)\n",lwip_mem_free_size_get());
			}
		}
		tick2=hal_get_os_ms_time();
		if(tick2-tick1>500){
			iot_printf("<warning>lwip_send wait(%d)\n",tick2-tick1);
			//tcp_tx_test();			
		}
		
		if(tick2-os_tick1>1000){
			iot_printf("Time:[%d sec],txbyte %d [%d]Kbps free %dKB\n\n",timeindex,TotaLen,(TotaLen*8/1000),sys_mem_free_size_get()>>10);
			tot_pkt_len+=TotaLen;
			TotaLen=0;
			os_tick1=hal_get_os_ms_time();
			timeindex = timeindex + 1;
			if (time_limit && (timeindex >= time_limit)){
				iot_printf("Time:[0 - %d sec],txbyte %u averg [%d]Kbps\n\n",timeindex,tot_pkt_len,(tot_pkt_len*8/1000/timeindex));
				break;
			}
		}
	}
done:
	kfree(send_buf);
	lwip_close(socket_s);
	iot_printf("iperf close and quit!!\n");
	b_iperf_run  =-1;
}



static void iperf_client_udp(void *param)
{
	int sock_id = -1;
	int ret = 0;
	struct sockaddr_in addrto;
	long tick2 = 0;
	long tick1 = 0;
	u32 tickstart = 0;
	char * pLine = (char *)param;
	char *str = CmdLine_GetToken(&pLine);	
	unsigned short usPort=5001;
	unsigned int ip=inet_addr(str);
	int cnt=0,TotaLen;	
	int PacketID=0;;	
	char buffer[1500];
	unsigned int freemem=0;
	unsigned int timeindex=0;
	unsigned int txthroughput=40;/*Mbps*/
	u32 time_limit = 0;
	u32 tot_pkt_len = 0;

	CmdLine_GetNetOption(pLine,0,&time_limit,&txthroughput,(u32 *)&usPort,0,0);

	if((txthroughput> 50)||(txthroughput<1)){
		txthroughput = 40;
	}

	//change to byte/second
	txthroughput= txthroughput*1000*125;//*1000*1000/8
	
	if ((sock_id = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
	{
		iot_printf("SOCK_DGRAM socket error!\n");
		return ;
	}

	iot_printf("app_ip_addr :%x port %d -b %d byte -t %u\n", ip,usPort,txthroughput,time_limit);
	bzero(&addrto, sizeof(struct sockaddr_in));
	addrto.sin_addr.s_addr = ip;
	addrto.sin_family = AF_INET;
	addrto.sin_port = htons(usPort);

	iot_printf("send start.....!\n");
	
	//send 60S	
	tick1=hal_get_os_ms_time();
	tickstart = HAL_TIME_US();
	freemem = lwip_mem_free_size_get();
	memset(buffer,1,1470);
	TotaLen =0;
	//
	//set live time to lmac
	//note:  because Lmac_SetRetryTxLiveTime not call task, just set value , 
	//       so we can direct call this function
	//       not all lmac function can be called in AT cmd, some times, we need used "hmac wsm" "task call"
	//Lmac_SetRetryTxLiveTime(5000*1000/*5s*/,2500*1000,7000*1000);//5s, 2.5s, 7s

	while(b_iperf_run>0)
	{
		cnt++;
		if(TotaLen < txthroughput) {			
			*(int *)buffer=htonl(PacketID++);
			*(int *)(buffer+4)=htonl((HAL_TIME_US()-tickstart)/1000000);
			*(int *)(buffer+8)=htonl((HAL_TIME_US()-tickstart)%1000000);
			//PacketID=0;
			ret = lwip_sendto(sock_id, buffer, 1460, 0, (struct sockaddr *)&addrto, sizeof(struct sockaddr_in));
			if (ret < 0) {
				printf("sendto failed");
				hal_sleep(20);
			}
			if(ret<0)
			{
				iot_printf("send error.....!\n");
				break;
			}
			else
			{
				//iot_printf("ok\n");
			}
			
			TotaLen+=1460;
			if(lwip_mem_free_size_get()<freemem/4){
				int loop =500;
				while(lwip_mem_free_size_get()<freemem/4){
					hal_sleep(2);
					if(loop-- <0)
						break;
				}
			}

			tick2=hal_get_os_ms_time();
			if((tick2-tick1)>1){
				if((TotaLen/(tick2-tick1))*1000>=txthroughput){
					if((txthroughput)>(10*1460*1000))
						hal_sleep(1);
					else if(txthroughput>(2*1460*1000))
						hal_sleep(10);
					else 
						hal_sleep(5);
						
				}
			}
			else{
				if((txthroughput/1000)<=TotaLen){
					if((txthroughput/1000) < 1460*10)
						hal_sleep(1);
				}
			}
		}
		else {			
			hal_sleep(50);
		}
		tick2=hal_get_os_ms_time();
		if(tick2-tick1>1000){
			iot_printf("Time:[%d sec],txbyte %d [%d]Kbps\n",timeindex,TotaLen,(TotaLen*8/1000));
			cnt=0;
			tot_pkt_len+=TotaLen;
			TotaLen=0;
			tick1=hal_get_os_ms_time();
			timeindex = timeindex + 1;
			if (time_limit && (timeindex >= time_limit)){
				iot_printf("Time:[0 - %d sec],txbyte %u averg [%d]Kbps\n\n",timeindex,tot_pkt_len,(tot_pkt_len*8/1000/timeindex));
				break;
			}
		}
		if(!atbm_wifi_is_connect_ok())
			break;
	}
	
	*(int *)buffer=htonl(-PacketID);
	*(int *)(buffer+4)=htonl((HAL_TIME_US()-tickstart)/1000000);
	*(int *)(buffer+8)=htonl((HAL_TIME_US()-tickstart)%1000000);
	//PacketID=0;
	ret = lwip_sendto(sock_id, buffer, 1460, 0, (struct sockaddr *)&addrto, sizeof(struct sockaddr_in));
	hal_sleep(100);
	close(sock_id);
	Lmac_ResetRetryTxLiveTime();
	iot_printf("iperf close and quit!!\n");
	b_iperf_run  = -1;
	return ;
}



static void AT_TXIperfStop(char* pLine)
{
	int loop  =100;
	if(b_iperf_run>=0){
		b_iperf_run = 0;
		while(b_iperf_run>=0){
			hal_sleep(100);
			loop--;
			if(loop<=0){				
				iot_printf("==> stop iperf fail\n");
				return;
			}
		}
	}
	iot_printf("==> stop iperf success\n");
	hal_sleep(100);
}

/*
TCP: "AT+iperfs"
UDP: "AT+iperfs -u"
*/
static void AT_RXIperf(char* pLine)
{	
	char *str;
	int udp=0;
	
	AT_TXIperfStop(NULL);
	b_iperf_run  =1;
	sys_thread_new("iperfs", iperf_server, (void *)pLine,CONFIG_IPERFS_STK_SIZE*2,CONFIG_IPERFS_THREAD_PRIORITY);
}
/*AT+iperfc_udp*/
static void AT_TXIperfUdp(char* pLine)
{
	AT_TXIperfStop(NULL);	
	
	b_iperf_run  =1;
	sys_thread_new("iperfc_u", iperf_client_udp, (void *)pLine,CONFIG_IPERFS_STK_SIZE*2,CONFIG_IPERFC_THREAD_PRIORITY);
	hal_sleep(1000);
}


static void AT_TXIperfTcp(char* pLine)
{
	AT_TXIperfStop(NULL);
	b_iperf_run  =1;
	sys_thread_new("iperfc", iperf_client_tcp, (void *)pLine,CONFIG_IPERFS_STK_SIZE*2,CONFIG_IPERFC_THREAD_PRIORITY);
	hal_sleep(1000);
}

/*
添加了一个通过tftp OTA升级code的功能，步骤如下:
// fw_update1.bin   为iccm.bin,注意需要将名称修改为fw_update1.bin  
1. AT+tftp 192.168.x.x fw_update1.bin  
// fw_update2.bin   为flash.bin，注意需要将名称修改为fw_update2.bin  
2. AT+tftp 192.168.x.x fw_update2.bin
// fw_update3.bin   为任意的长度小于512的bin文件，内容不关心，注意需要将名称修改为fw_update3.bin  ，
//主要是用来触发重启系统开始更新code的操作
2. AT+tftp 192.168.x.x fw_update3.bin
*/
FLASH_FUNC int Tftp_APP_Init(u32 ip,char *filename);
static void AT_Tftp(char* pLine)
{	
	char *str = CmdLine_GetToken(&pLine);	
	char *filename = CmdLine_GetToken(&pLine);	
	Tftp_APP_Init(inet_addr(str),filename);
}

/***********************************************************************************************/
/**************************************TCP/IP功能AT指令******************************************/
/***********************************************************************************************/


/**
  *  Client received callback function.
  * param  arg: contain the ip link information
  * param  pdata: received data
  * param  len: the lenght of received data
  */
FLASH_FUNC void at_tcpclient_recv_cb(void *arg, char *pdata, unsigned short len)
{  
	int linkId;
	struct atbmlink *atbmlink = (struct atbmlink *)arg;
#ifdef CONFIG_8266_AT_CMD

	linkId = atbmconn_get_link_id(atbmlink);		
	//UART_SendString("+IPD,%d,%d:", linkId, len);
	//UART_DIRECT_Sendbuff(pdata,len);
	{
		char *buffer=(char*)malloc(100);
		if (buffer != NULL){	
			sprintf((char *)buffer,"+IPD,%d,%d:", linkId, len);
			UART_TSPT_SendData(buffer, strlen(buffer), pdata,len, NULL, 0);
			free(buffer);
		}
	}

#else
	if(SOCKETMUX_flag)
	{
		linkId = atbmconn_get_link_id(atbmlink);
		char *buffer=(char*)malloc(40);	
		if (buffer != NULL){
			memset(buffer, 0, 40);
			sprintf((char *)buffer,"LinkID %d, len %d:", linkId, len);
#ifdef CONFIG_SHENGTENG			
			UART_TSPT_SendData(buffer, strlen(buffer), pdata,len, NULL, 0);
#else
			UART_TSPT_SendData(buffer, strlen(buffer), pdata,len, "\n", 1);
#endif
			free(buffer);
		}
	}
	else
	{
		if(IPMODE == TRUE){
			UART_DIRECT_Sendbuff(pdata, len);
		}else{
			char *buffer=(char*)malloc(40); 
			if (buffer != NULL){
				memset(buffer, 0, 40);
				sprintf((char *)buffer,"LinkID 0, len %d:", len);
#ifdef CONFIG_SHENGTENG			
				UART_TSPT_SendData(buffer, strlen(buffer), pdata,len, NULL, 0);
#else
				UART_TSPT_SendData(buffer, strlen(buffer), pdata,len, "\n", 1);
#endif
				free(buffer);
			}
		}
	}
#endif
}

/*
 * AT+SOCKETCONN - 建立TCP 连接, UDP传输, SSL传输
 */
FLASH_FUNC void AT_socketconn(char* pLine)
{
    char *temp;
    char *str;
    u8_t len;
    enum atbmconn_type linkType = ATBMCONN_INVALID;
    char ipTemp[128];
    u32_t re_port, lo_port;
    u32_t ip = 0;
    u32_t linkID = ATBM_CONN_MAX_CNT;
    int ret;
	struct atbmconn *atbmconn;

	//这边一定是DHCP解析成功，获取IP地址以后
	if(!atbm_wifi_is_connect_ok())
	{
		iot_printf("wifi is not connect\n");
		UART_Send_status(-1);
		return;
	}

	if(!atbm_wifi_is_get_ipaddr_ok()){
		iot_printf("ipaddr is not get\n");
		UART_Send_status(-1);
		return;		
	}

	//如果是多连接就进行ID号解析，单连接默认为0
	if(SOCKETMUX_flag){
		//获取ID
		CmdLine_GetInteger(&pLine, &linkID);
	}else{
		linkID = 0;
	}

	if(linkID >= ATBM_CONN_MAX_CNT){
		UART_SendString("ID ERROR\n");
		UART_Send_status(-1);
		return;
	}

	temp  = CmdLine_GetToken(&pLine);            //获取连接类型
	str = CmdLine_GetToken(&pLine);              //获取远端IP地址
	CmdLine_GetInteger(&pLine,&re_port);         //获取远端端口号
	len = strlen(str);
	if(len > (sizeof(ipTemp)-1)){
		len= (sizeof(ipTemp)-1);
	}
	memcpy(ipTemp,str,len);
	ipTemp[len] = 0;

	if(memcmp("TCP",temp,strlen("TCP")) ==0){
		linkType = ATBMCONN_TCP;
	}else if(memcmp("UDP",temp,strlen("UDP")) == 0){
		linkType = ATBMCONN_UDP;
	}else{
		Command_SetPolling(1);
		UART_TSPT_SendStr("Link type ERROR\n");
		UART_Send_status(-1);
		Command_SetPolling(0);
		return;
	}

	ip = inet_addr(ipTemp);
	if((ip == 0xffffffff) && (os_memcmp(ipTemp,"255.255.255.255",16) != 0)){
		get_host_by_name(ipTemp, &ip);
	}

	//iot_printf("ip = %x\n",ip);
	switch(linkType)
	{
		case ATBMCONN_TCP:
			atbmconn = atbmconn_connect(ip, re_port, linkID, &ret);
			if(atbmconn == NULL){
				Command_SetPolling(1);
				Console_SetPolling(1);
				UART_Send_status(-1);
				Command_SetPolling(0);
				Console_SetPolling(0);
				return;
			}
			atbmconn_regist_recv_cb(atbmconn, at_tcpclient_recv_cb);
			UART_Send_status(0);
			break;

		case ATBMCONN_UDP:
			CmdLine_GetInteger(&pLine,&lo_port);            //获取本地端口号
			atbmconn = atbmconn_create_server(ATBMCONN_UDP, lo_port, linkID, ip, re_port);
			if(atbmconn == NULL){
				Command_SetPolling(1);
				Console_SetPolling(1);
				UART_Send_status(-1);
				Command_SetPolling(0);
				Console_SetPolling(0);
				return;
			}
			atbmconn_regist_recv_cb(atbmconn, at_tcpclient_recv_cb);
			UART_Send_status(0);
			break;
		default:
			UART_SendString("unsuppot Type\n");
			UART_Send_status(-1);
		  	break;
	}
}

FLASH_FUNC void AT_socketserver(char* pLine)
{
	u32_t server_on = 0;
	u32_t server_port = 0;
	int i;
	struct atbmconn *atbmconn;
	
	if(SOCKETMUX_flag == FALSE){
		UART_Send_status(1);
		return;
	}
	CmdLine_GetInteger(&pLine,&server_on);         	//mode
	CmdLine_GetInteger(&pLine,&server_port);		//mode
	if(server_on){		//creat severt
		if(server_port == 0){
			UART_SendString("ERR port\n");
			UART_Send_status(-1);
			return;
		}
		atbmconn = atbmconn_create_server(ATBMCONN_TCP, server_port, 0, 0, 0);
		if(atbmconn == NULL){
			Command_SetPolling(1);
			Console_SetPolling(1);
			UART_Send_status(-1);
			Command_SetPolling(0);
			Console_SetPolling(0);
			return;	
		}
		atbmconn_regist_recv_cb(atbmconn, at_tcpclient_recv_cb);
	}else{
		if(server_port == 0){
			atbmconn_close_all_server();
		}else{
			atbmconn_close_server(NULL, server_port);
		}
	}
	
	UART_Send_status(0);
}

FLASH_FUNC void  Net_Uart(void *arg)
{
	u32_t getLen = 0;
	int fail_cnt = 0;
	int ret = 0, offset = 0;
	struct atbmlink *atbmlink;
		
	Uart_TSPT_buffer_len = 0;
	memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
	Command_ClearRxFifo();
	atbmconn_through_mode_set(1);
	while(IPMODE){
		CMD_UART_INTR_En(1);
		getLen += UART_TSPT_NetData_GetLine_PassThough((u8 *)UART_TSPT_RxStr+getLen, TSPT_RX_BUF_SIZE-getLen, 3);
		if(getLen > 0){
			if((getLen==3 && UART_TSPT_RxStr[0]=='+' && UART_TSPT_RxStr[1]=='+' && UART_TSPT_RxStr[2]=='+')
				|| (getLen==4 && UART_TSPT_RxStr[0]=='+' && UART_TSPT_RxStr[1]=='+' 
					&& UART_TSPT_RxStr[2]=='+' && UART_TSPT_RxStr[3]=='\n')
				|| (getLen==5 && UART_TSPT_RxStr[0]=='+' && UART_TSPT_RxStr[1]=='+' 
					&& UART_TSPT_RxStr[2]=='+' && UART_TSPT_RxStr[3]=='\r' && UART_TSPT_RxStr[4]=='\n')){
				UART_SendString("\nEND PASS MODE\n");
				IPMODE = FALSE;
				break;
			}
			atbmlink = atbmconn_link_status(0);
			if(atbmlink != NULL && atbmlink->type != ATBMCONN_INVALID){
				fail_cnt = 0;
				offset = 0;
				while(offset < getLen){
					ret = atbmconn_send(0, UART_TSPT_RxStr+offset, getLen-offset);
					if(ret < 0){
						break;
					}
					offset += ret; 
					if(offset < getLen){
						hal_sleep(10);
						fail_cnt ++;
						if(fail_cnt >= 3){
							break;
						}
					}
				}

				Uart_TSPT_buffer_len = 0;
				memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
				getLen = 0;
				fail_cnt = 0;
			}else{
				fail_cnt ++;
				if(fail_cnt >= 5){
					Uart_TSPT_buffer_len = 0;
					memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
					getLen = 0;	
					fail_cnt = 0;
				}
			}
		}
	}
	atbmconn_through_mode_set(0);
}

/*
 *   1.单连接时：(CIPMUX_flag = 0)
 *     AT+CIPSEND = <length>
 *   2.多连接时：(CIPMUX_flag = 1)
 *     AT+CIPSEND = <link ID>,<length>
 *   3.如果是 UDP 传输，可以设置远端IP和端口：
 *     AT+CIPSEND = [<link ID>,] <length>[,<remote IP>,<remote port>]
 */
FLASH_FUNC void AT_socketsend(char* pLine)
{
	u32_t linkID = ATBM_CONN_MAX_CNT;
	u32_t sendLen = 0;
	u32_t getLen = 0;
	int ret = 0;

	if(IPMODE == TRUE){
		UART_Send_status(0);
		Net_Uart(NULL);
	}else{
		if(SOCKETMUX_flag){
			CmdLine_GetInteger(&pLine, &linkID);
		}else{
			linkID = 0;
		}
		if(linkID >= ATBM_CONN_MAX_CNT){
			UART_SendString("ID ERROR\n");
			UART_Send_status(1);
			return;			
		}
		
		CmdLine_GetInteger(&pLine, &sendLen);
		
		if(sendLen > ATBM_CONN_SEND_SIZE){
			UART_SendString("too long\n");
			UART_Send_status(1);
			return;
		}else if(sendLen == 0){
			UART_SendString("sendLen err\n");
			UART_Send_status(1);
			return;
		}
			
		if(NULL == atbmconn_link_status(linkID)){
			UART_SendString("linkID no connect\n");
			UART_Send_status(1);
			return;			
		}

		Uart_TSPT_buffer_len = 0;
		memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
		Command_ClearRxFifo();
		UART_TSPT_SendStr("> ");
		CMD_UART_INTR_En(1);
		getLen = UART_TSPT_NetData_GetLine_Ex((u8 *)UART_TSPT_RxStr, (int)sendLen, 5000);
		if(getLen >= sendLen){
			ret = atbmconn_send(linkID, UART_TSPT_RxStr, sendLen);
		}
		Command_ClearRxFifo();
		if(ret == sendLen){
			UART_SendString("SEND OK\n");
		}else{
			UART_SendString("SEND FAIL\n");
		}
	}
}
extern char last_r_n;

FLASH_FUNC void AT_socketfastsend(char* pLine)
{
	u32_t linkID = ATBM_CONN_MAX_CNT;
	u32_t sendLen = 0;
	u32_t getLen = 0;
	int ret = 0;

	if(IPMODE == TRUE){
		UART_Send_status(0);
		Net_Uart(NULL);
	}else{
		if(SOCKETMUX_flag){
			CmdLine_GetInteger(&pLine, &linkID);
		}else{
			linkID = 0;
		}
		if(linkID >= ATBM_CONN_MAX_CNT){
			UART_SendString("ID ERROR\n");
			UART_Send_status(1);
			return; 		
		}
		
		CmdLine_GetInteger(&pLine, &sendLen);
		
		if(sendLen > ATBM_CONN_SEND_SIZE){
			UART_SendString("too long\n");
			UART_Send_status(1);
			return;
		}else if(sendLen == 0){
			UART_SendString("sendLen err\n");
			UART_Send_status(1);
			return;
		}
			
		if(NULL == atbmconn_link_status(linkID)){
			UART_SendString("linkID no connect\n");
			UART_Send_status(1);
			return; 		
		}

		Uart_TSPT_buffer_len = 0;
		memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
		//Command_ClearRxFifo();
		//UART_TSPT_SendStr("> ");
		CMD_UART_INTR_En(1);
		if(last_r_n== '\r')			{
			getLen = UART_TSPT_NetData_GetLine_Ex((u8 *)UART_TSPT_RxStr, (int)sendLen+1, 100);
			
			if (UART_TSPT_RxStr[0] != '\n')
			{
				getLen = 0;
			}
			if(getLen >= (sendLen+1)){
				getLen--;
				memmove(UART_TSPT_RxStr,UART_TSPT_RxStr+1,getLen);
			}
			else{
				getLen = 0;
			}
		}
		else {
			getLen = UART_TSPT_NetData_GetLine_Ex((u8 *)UART_TSPT_RxStr, (int)sendLen, 100);	
		}
		if(getLen >= sendLen){
			ret = atbmconn_send((int)linkID, UART_TSPT_RxStr, (u16)sendLen);
		}
		Command_ClearRxFifo();
		if(ret == sendLen){
			UART_SendString("SEND OK\n");
		}else{
			UART_SendString("SEND FAIL\n");
		}
		
	}
}

NO_FLASH_IRQ_FUNC void AT_socketmode_end()
{
	IPMODE = FALSE;
}

FLASH_FUNC void AT_socketmode(char* pLine)
{
	u32_t flag;
	
	if(SOCKETMUX_flag == 1)
	{
		UART_Send_status(1);
		return;
	}
	else
	{
	    CmdLine_GetInteger(&pLine, &flag);
	    if(flag == 1)
	    {
	    	IPMODE = TRUE;
	    }
	    else if(flag == 0)
	    {
	    	IPMODE = FALSE;
	    }
	    else if(flag == 2)
		{
			Command_SetPolling(1);
			UART_SendString("+SOCKETMODE: %d\n", IPMODE);
			Command_SetPolling(0);
		}
	    else
	    {
	    	UART_Send_status(1);
	    	return;
	    }
		UART_Send_status(0);
	}
}

/*
 *   CIPMUX = 2 查询
 *   CIPMUX = 1 多链接
 *   CIPMUX = 0 单连接
 *
 */
FLASH_FUNC void AT_socketmux(char* pLine)
{
	u32_t flag;
	char temp[32] = {0};
	
	CmdLine_GetInteger(&pLine, &flag);

	if(flag == 0)
	{
		SOCKETMUX_flag = FALSE;
	}

	else if(flag == 1)
	{
		SOCKETMUX_flag = TRUE;
		IPMODE = FALSE;
	}

	else if(flag == 2)
	{
		Command_SetPolling(1);
		UART_SendString("+SOCKETMUX: %d\n", SOCKETMUX_flag);
		Command_SetPolling(0);
	}
	else
	{
		UART_Send_status(1);
		return;
	}
	UART_Send_status(0);
}

FLASH_FUNC void AT_socketclose(char* pLine)
{
    u32_t linkID;
	int i;
	
    if(SOCKETMUX_flag){
    	CmdLine_GetInteger(&pLine, &linkID);
    }else{
    	linkID = 0;
    }
	
    if(linkID > ATBM_CONN_MAX_CNT){
    	UART_Send_status(1);
		return;
	}
	if(linkID == ATBM_CONN_MAX_CNT){
		for(i=0; i<ATBM_CONN_MAX_CNT; i++){
			atbmconn_disconnect_pre(NULL, i);
		}
	}else{
		atbmconn_disconnect_pre(NULL, linkID);
	}
	if(SOCKETMUX_flag){
		UART_SendString("Close linkID <%d>\n", linkID);
	}
	
	UART_Send_status(0);
}


FLASH_FUNC void AT_socketstatus(char* pLine)
{
	int i=0;
	char temp[64];
	char *type;
	struct atbmlink *atbmlink;
	
	for(i=0; i<ATBM_CONN_MAX_CNT; i++){
		atbmlink = atbmconn_link_status(i);
		if(atbmlink != NULL){
			type = (atbmlink->type==ATBMCONN_TCP)? "TCP":"UDP";
			Command_SetPolling(1);
			Console_SetPolling(1);
			UART_SendString("\"+SOCKETSTATUS\":%d,\"%s\",\"%d.%d.%d.%d\",%d,%d\n",
					i, type, ip4_addr1(&atbmlink->remote_ip), ip4_addr2(&atbmlink->remote_ip),
					ip4_addr3(&atbmlink->remote_ip), ip4_addr4(&atbmlink->remote_ip),
					atbmlink->remote_port, atbmlink->type);
			Command_SetPolling(0);
			Console_SetPolling(0);
		}
	}

	UART_Send_status(0);
}

FLASH_FUNC void AT_servermaxconn(char* pLine)
{
	int maxconn = 0;
	int ret;
	
	CmdLine_GetInteger(&pLine, (u32 *)&maxconn);
	if(maxconn == 0){
		ret = atbmconn_max_conn_get();
		Command_SetPolling(1);
		UART_SendString("+SERVERMAXCONN: %d\r\n", ret);
		Command_SetPolling(0);
		UART_Send_status(0);
	}else{
		ret = atbmconn_max_conn_set(maxconn);
		UART_Send_status(ret);
	}
}

/*unit: ms*/
FLASH_FUNC void AT_socketsto(char* pLine)
{
	UART_Send_status(0);
}

/***********************************************************************************************/
/***********************************************************************************************/
/***********************************************************************************************/
/*
   SNTP query internal function.
*/
FLASH_FUNC void sntp_query_func()
{
    time_t time = 0;
    uint8 u8cnt = 0;
    /*Set ntp server*/
	sntp_setservername(0, "cn.ntp.org.cn");
	sntp_setservername(1, "us.pool.ntp.org");
	sntp_setservername(2, "cn.pool.ntp.org");

	/*Set time zone, here set as East 8 time zone, Beijing time*/
	//sntp_set_timezone(8);

    /*start sntp query*/
	sntp_init();	
	
	/*get ntp time and print converted date*/
	while((!sntp_is_done()) &&(u8cnt < 15))
	{
		time = sntp_get_current_timestamp();	
		//wifi_printk(WIFI_ATCMD,"sntp_sample_codes time:%u  date:%s\n", time, sntp_get_real_time(time));
		hal_sleep(200);
		u8cnt++;
	}	
//	wifi_printk(WIFI_ATCMD,"sntp_sample_codes time:%u  date:%s\n", time, sntp_get_real_time(time));
	sntp_stop();
}



/*
    sntp using tcp/ip socket, sys_thread_new is required, after time quiry succeed, a timer will work.
*/
#define CONFIG_SNTP_STK_SIZE (1024*3)

FLASH_FUNC void  sntp_query_thread(void *param)
{				
	 sntp_query_func();	
	 
}
FLASH_FUNC void sntp_query_Init(void)
{	
	if(sntp_enabled()){
		iot_printf("sntp_query not end,retry again\n");
		return ;
	}
	//wifi_printk(WIFI_ATCMD,"sntpthread++ \n");	
	sys_thread_new("sntp", sntp_query_thread, NULL,CONFIG_SNTP_STK_SIZE,CONFIG_TCPAPP_THREAD_PRIORITY);
}

/*
 *AT+SNTP_SET	设置时区,NTP Serve
 *sample:	AT+SNTP_SET  ZONE  8
  zone range [0:23]
 *This cmd is optional, used when time zone set is required, default set is Beijing time zone.
 *
 */
FLASH_FUNC void AT_SntpSet(char* pLine)
{
		u32 tmpdata = 0;

		signed char s8TimeZone = 8;
		char *str = NULL;
		//char server_name[32]={0};
		if(!memcmp("ZONE",pLine,strlen("ZONE")))
		{				
			str = CmdLine_GetToken(&pLine);
			if(str !=NULL)
			{
				CmdLine_GetInteger(&pLine, &tmpdata);
			}
			//wifi_printk(WIFI_ATCMD,"SNTP time zone set : %d\n",tmpdata);	
			#if 0
			if((tmpdata >= -11)&&(tmpdata <= 13))
			{
				s8TimeZone = (signed char)tmpdata;
				//wifi_printk(WIFI_ATCMD,"AT_SntpSet tmpdata %d\n",tmpdata);	
				sntp_set_timezone(s8TimeZone);
			}
			#endif		
			if(tmpdata < 24)
			{
				if(tmpdata > 12)
				{
					s8TimeZone = (signed char)(tmpdata - 24);				
				}else
				{
					s8TimeZone = (signed char)tmpdata;
				}
				wifi_printk(WIFI_ATCMD,"AT_SntpSet tmpdata %d\n",s8TimeZone);	
				sntp_set_timezone(s8TimeZone);
				
				UART_Send_status(0);
				return;
			}					
		}	
		
		UART_Send_status(1);
}


/*
 * AT+SNTP_GET	获取SNTP 时间
 * sample:	AT+SNTP_GET
 */
FLASH_FUNC void AT_SntpGet(char* pLine)
{	
	UN_USED_PARAMS(*pLine);
    uint32 time = 0;

	if(!atbm_wifi_is_connect_ok())
	{
		iot_printf("wifi is not connect\n");
		UART_Send_status(-1);
		return;
	}

	if(!atbm_wifi_is_get_ipaddr_ok()){
		iot_printf("ipaddr is not get\n");
		UART_Send_status(-1);
		return;		
	}
	
	sntp_query_Init();  
	
	hal_sleep(1000);
	
	time = sntp_get_current_timestamp();	
	
	UART_SendString("time:%u  date:%s\n", time, sntp_get_real_time(time));
	//stop will call in sntp thread
	//sntp_stop(); 

}

void AT_test(char* pLine){
	//UN_USED_PARAMS(*pLine);
#if CONFIG_ATBM_PRODUCT_TEST
	u32 channel=1;
	if(pLine){
		CmdLine_GetInteger(&pLine, &channel);
		if((channel < 1) ||(channel>11))
			channel = 1;
	}
	sta_scan_atbm_product_test(channel); 
#endif //#if CONFIG_ATBM_PRODUCT_TEST
}

FLASH_FUNC void AT_DhcpSetTmp(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
	u32 enable=1;
//	ret =parse_gpio_dir_cmd(pLine);
	
	CmdLine_GetInteger(&pLine, &enable);
	if((enable != 0)&&(enable != 1)){
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;
	}
	
	if(atbm_wifi_is_iftype_ap()) {
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;
	}
	
	if(enable)	{	
		int static_ipaddr = 0;
		iot_boot_volatile_sect.STA_tcpip_param.static_ip = 0;			
		//clear ip addr
		LOCK_TCPIP_CORE();
		netif_set_addr(atbm_wifi_get_netdev(),(ip4_addr_t *)&static_ipaddr,(ip4_addr_t *)&static_ipaddr,(ip4_addr_t *)&static_ipaddr);
		dhcp_start(atbm_wifi_get_netdev());
		UNLOCK_TCPIP_CORE();
	}
	else {		
		iot_boot_volatile_sect.STA_tcpip_param.static_ip = 1;
		//set  IP address     
		LOCK_TCPIP_CORE();
		netif_set_addr(atbm_wifi_get_netdev(),
			(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_ipaddr,
			(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_ipmask,
			(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_gwaddr);
		UNLOCK_TCPIP_CORE();
	}
	iot_boot_volatile_save_flag.valid_STA_tcpip_param = 0;

	UART_Send_status(0);
}


FLASH_FUNC void AT_DhcpSet(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
	u32 enable=1;
	
	CmdLine_GetInteger(&pLine, &enable);	
	if((enable != 0)&&(enable != 1)){
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;
	}
	if(atbm_wifi_is_iftype_ap()) {
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;
	}
	if(enable)	{	
		int static_ipaddr = 0;
		iot_boot_volatile_sect.STA_tcpip_param.static_ip = 0;			
		//clear ip addr
		LOCK_TCPIP_CORE();
		netif_set_addr(atbm_wifi_get_netdev(),(ip4_addr_t *)&static_ipaddr,(ip4_addr_t *)&static_ipaddr,(ip4_addr_t *)&static_ipaddr);
        dhcp_start(atbm_wifi_get_netdev());
		UNLOCK_TCPIP_CORE();
	}
	else {		
		iot_boot_volatile_sect.STA_tcpip_param.static_ip = 1;
		//set  IP address     
		LOCK_TCPIP_CORE();
		netif_set_addr(atbm_wifi_get_netdev(),
			(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_ipaddr,
			(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_ipmask,
			(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_gwaddr);
        UNLOCK_TCPIP_CORE();
		
	}
	iot_boot_volatile_save_flag.valid_STA_tcpip_param = BOOT_VALID_FLAG;
	
	atbmwifi_flash_param_staipconfig_change();
	
	UART_Send_status(0);
}

#ifdef AT_SSLCONN
//AT+SSLCONN=192.168.100.101,8003
static FLASH_FUNC void AT_sslcon(char *pLine)
{
      char *addr = NULL;
      char *port = NULL;
      int ret;

      addr = CmdLine_GetToken(&pLine);
      port = CmdLine_GetToken(&pLine);

      memset(cli_connect.svr_info.Host, 0 ,strlen(cli_connect.svr_info.Host));
      memset(cli_connect.svr_info.Port, 0 ,strlen(cli_connect.svr_info.Port));
      os_memcpy(cli_connect.svr_info.Host, addr, strlen(addr));
      os_memcpy(cli_connect.svr_info.Port, port, strlen(port)); 
      iot_printf("addr = %s,port = %s\n", cli_connect.svr_info.Host, cli_connect.svr_info.Port);

      ret = atbm_mbedtls_connect_thread_create(&cli_connect);
	  UART_Send_status(ret);  
}
//AT+SSLSEND=100
//XXXXXXXXXXXXXXXXXXX
static FLASH_FUNC void AT_sslsend(char *pLine)
{
	u32_t sendLen = 0;
	u32_t getLen = 0;
	int ret=0;
	
	CmdLine_GetInteger(&pLine, &sendLen);
	
	if(sendLen > ATBM_CONN_SEND_SIZE){
		UART_TSPT_SendStr("too long\n");
		return;
	}else if(sendLen==0){
		UART_TSPT_SendStr("sendlen err\n");
		return;
	}

	Uart_TSPT_buffer_len = 0;
	memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
	Command_ClearRxFifo();
	UART_TSPT_SendStr("> ");
	CMD_UART_INTR_En(1);
	getLen = UART_TSPT_NetData_GetLine_Ex((u8 *)UART_TSPT_RxStr, (int)sendLen, 5000);

	if(getLen >= sendLen){
		ret = atbm_mbedtls_write(&cli_connect, (u8 *)UART_TSPT_RxStr, (size_t)sendLen);
	}
	Command_ClearRxFifo();
	if(ret > 0){
		UART_SendString("SEND OK\n");
	}else{
		UART_SendString("SEND FAIL\n");
	}
}
//AT+SSLCLOSE
static FLASH_FUNC void AT_sslclose(char *pLine)
{
	atbm_mbedtls_client_disconnect_pre(&cli_connect);
	atbm_mbedtls_wait_thread_exit();
	UART_Send_status(0); 
}
#endif //#ifdef AT_SSLCONN

static FLASH_FUNC void AT_http_ota(char *pLine)
{
	char *posChar = NULL;

	UART_Send_status(0);
	posChar = strstr(pLine, "http");  /*URL input*/
	if (posChar)
	{
		sample_http_ota_APP_Init(pLine);
	}else
	{
		sample_http_ota_APP_Init(NULL);
	}
}


FLASH_FUNC static void do_dhcp(char *pLine)
{
#if LWIP_DHCP
	LOCK_TCPIP_CORE();
	if(dhcp_start(g_wifinetif[0]) != ERR_OK)
		iot_printf("dhcp start error\n");
	else
		iot_printf("dhcp start successfully\n");	
	UNLOCK_TCPIP_CORE();
#endif //#if LWIP_DHCP
}
/*ifconfig ip 192.168.1.221  netmask 255.255.255.0 gw 192.168.1.2*/
FLASH_FUNC static void do_ifconfig(char *pLine)
{
	ip4_addr_t netmask, gw, ip_addr;
	int idx = 1;
	char * str;
	
	if (!memcmp("ip",pLine,2))
	{
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("ip",str,2)) {			
			str = CmdLine_GetToken(&pLine);
			ip_addr.addr = inet_addr(str);
			netif_set_ipaddr(g_wifinetif[0], &ip_addr);
			idx += 2;
		}
		
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("netmask",str,7)) {
			str = CmdLine_GetToken(&pLine);
			netmask.addr = inet_addr(str);
			netif_set_netmask(g_wifinetif[0], &netmask);
			idx += 2;
		}
		
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("gw",str,2)) {
			str = CmdLine_GetToken(&pLine);
			gw.addr = inet_addr(str);
			netif_set_gw(g_wifinetif[0], &gw);
			idx += 2;
		}
	}
#ifdef CONFIG_SHENGTENG
	u8 mac_addr[6] = {0};
	UART_SendString("ip: %s\r", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr));
	UART_SendString("netmask: %s\r", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->netmask.addr));
	UART_SendString("gw: %s\r", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->gw.addr));
	atbm_wifi_get_mac_addr(mac_addr);
	UART_SendString("mac:"MACSTR"\n", MAC2STR(mac_addr));
	UART_Send_status(0);
#else //CONFIG_SHENGTENG
	#if LWIP_IPV4 && LWIP_IPV6
	DEBUG(1, 0, "ip: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.u_addr.ip4.addr));
	DEBUG(1, 0, "ipv6(link): %s, ", inet6_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip6_addr[0]));
	DEBUG(1, 0, "ipv6(global): %s, ", inet6_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip6_addr[1]));
	DEBUG(1, 0, "netmask: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->netmask.u_addr.ip4.addr));
	DEBUG(1, 0, "gw: %s\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->gw.u_addr.ip4.addr));
	#else
	DEBUG(1, 0, "ip: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr));
	DEBUG(1, 0, "netmask: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->netmask.addr));
	DEBUG(1, 0, "gw: %s\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->gw.addr));
	#endif
#endif //CONFIG_SHENGTENG

#if CONFIG_APSTA_NAPT
	if(atbm_wifi_is_iftype_ap_and_sta()){
		#if LWIP_IPV4 && LWIP_IPV6
		DEBUG(1, 0, "ip: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip_addr.u_addr.ip4.addr));
		DEBUG(1, 0, "ipv6: %s, ", inet6_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip6_addr[0]));
		DEBUG(1, 0, "netmask: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->netmask.u_addr.ip4.addr));
		DEBUG(1, 0, "gw: %s\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->gw.u_addr.ip4.addr));
		#else
		DEBUG(1, 0, "ip: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip_addr.addr));
		DEBUG(1, 0, "netmask: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->netmask.addr));
		DEBUG(1, 0, "gw: %s\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->gw.addr));
		#endif
	}
#endif //CONFIG_APSTA_NAPT

}
#if CONFIG_DOUBLE_IP
/*ifconfig ip 192.168.1.221  netmask 255.255.255.0 gw 192.168.1.2*/
FLASH_FUNC static void do_ifconfig_doublenetif(char *pLine)
{
	ip4_addr_t netmask, gw, ip_addr;
	int idx = 1;
	char * str;
	
	if (!memcmp("ip",pLine,2))
	{
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("ip",str,2)) {			
			str = CmdLine_GetToken(&pLine);
			ip_addr.addr = inet_addr(str);
			netif_set_ipaddr(g_wifinetif[1], &ip_addr);
			idx += 2;
		}
		
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("netmask",str,7)) {
			str = CmdLine_GetToken(&pLine);
			netmask.addr = inet_addr(str);
			netif_set_netmask(g_wifinetif[1], &netmask);
			idx += 2;
		}
		
		str = CmdLine_GetToken(&pLine);
		if (!memcmp("gw",str,2)) {
			str = CmdLine_GetToken(&pLine);
			gw.addr = inet_addr(str);
			netif_set_gw(g_wifinetif[1], &gw);
			idx += 2;
		}
        iot_printf("ifconfig2 set and save static ip\n");       
        memcpy(iot_boot_volatile_sect.STA_static_tcpip_param.static_ipaddr,  (unsigned char*)&ip_addr, sizeof(ip_addr));
        memcpy(iot_boot_volatile_sect.STA_static_tcpip_param.static_ipmask,  (unsigned char*)&netmask, sizeof(netmask));
        memcpy(iot_boot_volatile_sect.STA_static_tcpip_param.static_gwaddr,  (unsigned char*)&gw, sizeof(gw));
        iot_boot_volatile_sect.STA_static_tcpip_param.static_ip = 1;
        iot_boot_volatile_save_flag.valid_STA_static_tcpip_param = BOOT_VALID_FLAG;	   
    	atbmwifi_flash_param_sta_static_ipconfig_change();	
	}


    
#if LWIP_IPV4 && LWIP_IPV6
	DEBUG(1, 0, "ip: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip_addr.u_addr.ip4.addr));
	DEBUG(1, 0, "ipv6(link): %s, ", inet6_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip6_addr[0]));
	DEBUG(1, 0, "ipv6(global): %s, ", inet6_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip6_addr[1]));
	DEBUG(1, 0, "netmask: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->netmask.u_addr.ip4.addr));
	DEBUG(1, 0, "gw: %s\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->gw.u_addr.ip4.addr));
#else
	DEBUG(1, 0, "ip: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->ip_addr.addr));
	DEBUG(1, 0, "netmask: %s, ", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->netmask.addr));
	DEBUG(1, 0, "gw: %s\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[1]->gw.addr));
#endif
}
#endif  //#if CONFIG_DOUBLE_IP
#if LWIP_RAW

#define PING_ID        0x0100
static u16_t    PING_LEN = 18;      /** ping additional data size to include in the packet */
static u16_t    ping_seq_num;
u16_t inet_chksum(const void *dataptr, u16_t len);
FLASH_FUNC static void ping_build( struct icmp_echo_hdr *iecho, u16_t len )
{
    int i;

    ICMPH_TYPE_SET( iecho, ICMP_ECHO );
    ICMPH_CODE_SET( iecho, 0 );
    iecho->chksum = 0;
    iecho->id = PING_ID;
    iecho->seqno = htons( ++ping_seq_num );

    /* fill the additional data buffer with some data */
    for ( i = 0; i < PING_LEN; i++ )
    {
        ( (char*) iecho )[sizeof(struct icmp_echo_hdr) + i] = 'a'+i;
    }

    iecho->chksum = inet_chksum((void*) iecho, len );
	
}

FLASH_FUNC  err_t ping_send( int socket_s, ip4_addr_t *addr )
{
    int err;
    struct icmp_echo_hdr *iecho;
    struct sockaddr_in d_addr;
    size_t ping_size = sizeof(struct icmp_echo_hdr) + PING_LEN;

    // Allocate memory for packet
    if ( ( iecho = os_malloc( ping_size ) ) == NULL)
    {
    	iot_printf("meme alloc failed\n");
        return ERR_MEM;
    }
	
    ping_build( iecho, ping_size );

    // Send the ping request
    d_addr.sin_len = sizeof( d_addr );
    d_addr.sin_family = AF_INET;
    d_addr.sin_addr.s_addr = addr->addr;

    err = lwip_sendto( socket_s, (const void*)iecho, ping_size, 0, (struct sockaddr*) &d_addr, sizeof( d_addr ) );

    // free packet
    os_free( (void*)iecho );

    return ( err ? ERR_OK : ERR_VAL );
}

FLASH_FUNC static err_t ping_recv( int socket_s )
{
    char buf[64];
    int fromlen, len;
    struct sockaddr_in from;
    struct ip_hdr *iphdr;
    struct icmp_echo_hdr *iecho;

    while ( ( len = lwip_recvfrom( socket_s, buf, sizeof( buf ), 0,
            (struct sockaddr*) &from, (socklen_t*) &fromlen ) ) > 0 )
    {
        if ( len >= (int)( sizeof(struct ip_hdr) + sizeof(struct icmp_echo_hdr) ) )
        {
            iphdr = (struct ip_hdr *) buf;
            iecho = (struct icmp_echo_hdr *) ( buf + ( IPH_HL( iphdr ) * 4 ) );

            if ( ( iecho->id == PING_ID ) &&
                 ( iecho->seqno == htons( ping_seq_num ) ) &&
                 ( ICMPH_TYPE( iecho ) == ICMP_ER ) )
            {
                return ERR_OK; // Echo reply received - return success
            }
        }
    }

    return ERR_TIMEOUT; // No valid echo reply received before timeout
}


#if LWIP_IPV4 && LWIP_IPV6
void ping_ipv6_build(struct icmp6_echo_hdr *icmph)
{
	int i;

	icmph->type = ICMP6_TYPE_EREQ;
	icmph->code = 0;
	icmph->chksum = 0;
	icmph->id = PING_ID;
	icmph->seqno = htons( ++ping_seq_num );    

    /* fill the additional data buffer with some data */
    for ( i = 0; i < PING_LEN; i++ )
    {
        ( (char*) icmph )[sizeof(struct icmp6_echo_hdr) + i] = 'a'+i;
    }
}
FLASH_FUNC static err_t ping_ipv6_send( int socket_s, struct sockaddr_in6 *d_addr )
{
    int err;
    struct icmp6_echo_hdr *iecho;
    size_t ping_size = sizeof(struct icmp6_echo_hdr) + PING_LEN;

    // Allocate memory for packet
    if ( ( iecho = os_malloc( ping_size ) ) == NULL)
    {
    	iot_printf("meme alloc failed\n");
        return ERR_MEM;
    }
	
    ping_ipv6_build( iecho );

    err = lwip_sendto( socket_s, (const void*)iecho, ping_size, 0, (struct sockaddr*) d_addr, sizeof( *d_addr ) );

    // free packet
    os_free( (void*)iecho );

    return ( err ? ERR_OK : ERR_VAL );
}

FLASH_FUNC static err_t ping_ipv6_recv( int socket_s )
{
    char buf[64];
    int len;
    struct ip6_hdr *iphdr;
    struct icmp6_echo_hdr *iecho;

    while ( ( len = lwip_recvfrom( socket_s, buf, sizeof( buf ), 0,
            NULL, NULL ) ) > 0 )
    {
        if ( len >= (int)( sizeof(struct ip6_hdr) + sizeof(struct icmp6_echo_hdr) ) )
        {
            iphdr = (struct ip6_hdr *) buf;
            iecho = (struct icmp6_echo_hdr *) ( buf + 40 );

            if ( ( iecho->id == PING_ID ) &&
                 ( iecho->seqno == htons( ping_seq_num ) ) &&
                 ( iecho->type == ICMP6_TYPE_EREP ) )
            {
                return ERR_OK; // Echo reply received - return success
            }
        }
    }

    return ERR_TIMEOUT; // No valid echo reply received before timeout
}

FLASH_FUNC  void do_ipv6_ping(char* pLine)
{
    int socket_s = -1;
    int recv_timeout = 1000;
	int i = 0;
	u32_t send_time;
	err_t result;
	u32_t ip;
	ip4_addr_t ipaddr; 
	char *target;
	int csum_offset, sz_opt;
	struct addrinfo hints, *ai;
	struct sockaddr_in6 whereto;	/* who to ping */
	int count = 10;
	PING_LEN = 18;

	target = CmdLine_GetToken(&pLine);	
	CmdLine_GetNetOption(pLine,&PING_LEN,0,0,0,&count,0);

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET6;
	if (getaddrinfo(target, NULL, &hints, &ai)) {
		iot_printf("unknown host\n");
		return;
	}

	memcpy(&whereto, ai->ai_addr, sizeof(whereto));
	whereto.sin6_port = htons(IPPROTO_ICMPV6);
	freeaddrinfo(ai);

    // Open a local socket for pinging
    if ( ( socket_s = lwip_socket( AF_INET6, SOCK_RAW, IPPROTO_ICMPV6) ) < 0 )
    {
        iot_printf("unable to create socket for Ping\r\n");
        return;
    }

    // Set the receive timeout on local socket so pings will time out.
    lwip_setsockopt( socket_s, SOL_SOCKET, SO_RCVTIMEO, &recv_timeout, sizeof( recv_timeout ) );
#if 0
	csum_offset = 2;
	sz_opt = sizeof(int);

	if (lwip_setsockopt(socket_s, IPPROTO_RAW, IPV6_CHECKSUM, &csum_offset, sz_opt) < 0) {
		/* checksum should be enabled by default and setting this
		 * option might fail anyway.
		 */
		fprintf(stderr, "setsockopt(RAW_CHECKSUM) failed - try to continue.");
	}
#endif


    do {
        // Send a ping
        if ( ping_ipv6_send( socket_s, &whereto ) != ERR_OK )
        {
            UART_SendString("Unable to send Ping\r\n");
			closesocket(socket_s);
            return;
        }

        // Record time ping was sent
        send_time = hal_time_get();

        // Wait for ping reply
        result = ping_ipv6_recv( socket_s );
		
        // iot_printf result
        if ( ERR_OK ==  result)
        {
            UART_SendString("ping %d size %dbytes reply %dms\r\n",i+1, PING_LEN, (int)( hal_time_get() - send_time ));
        }
        else
        {
            UART_SendString("ping timeout\r\n");
        }

        hal_sleep(500);
    } while ((++i)<count);

	
	closesocket(socket_s);

	UART_SendString("Ping completed!\n");
}
#endif

#ifdef CONFIG_8266_AT_CMD
FLASH_FUNC  void do_ping(char* pLine)
{
    int socket_s = -1;
    int recv_timeout = 1000;
	int i = 0;
	u32_t send_time;
	err_t result;
	u32_t ip;
	ip4_addr_t ipaddr; 
	char *str;

	str = CmdLine_GetToken_String(&pLine);
	if (str[0] == 0)
	{
		UART_SendString("\nERROR\n");
		return;
	}
	ipaddr.addr = inet_addr(str);
	ip = inet_addr(str);

	if((ip == 0xffffffff) && (os_memcmp(str,"255.255.255.255",16) != 0))
	{
		get_host_by_name(str,&(ipaddr.addr));
	}
	else
	{
		ipaddr.addr = ip;
	}

    // Open a local socket for pinging
    if ( ( socket_s = lwip_socket( AF_INET, SOCK_RAW, IP_PROTO_ICMP ) ) < 0 )
    {
		UART_SendString("\nERROR\n");
        return;
    }

    // Set the receive timeout on local socket so pings will time out.
    lwip_setsockopt( socket_s, SOL_SOCKET, SO_RCVTIMEO, &recv_timeout, sizeof( recv_timeout ) );
	
    do {
        // Send a ping
        if ( ping_send( socket_s, (ip4_addr_t*) &ipaddr.addr ) != ERR_OK )
        {
			UART_SendString("\nERROR\n");
			closesocket(socket_s);
            return;
        }

        // Record time ping was sent
        send_time = hal_time_get();

        // Wait for ping reply
        result = ping_recv( socket_s );
		
        // iot_printf result
        if ( ERR_OK ==  result)
        {
            UART_SendString("+%d\n",(int)( hal_time_get() - send_time ));
			UART_SendString("OK\n");
        }
        else
        {
            UART_SendString("+timeout\n");
			UART_SendString("ERROR\n");
        }

    } while (0);

	closesocket(socket_s);
}

#else

FLASH_FUNC  void do_ping(char* pLine)
{
    int socket_s = -1;
    int recv_timeout = 1000;
	int i = 0;
	u32_t send_time;
	err_t result;
	u32_t ip;
	ip4_addr_t ipaddr; 
	char *str;
	u32 count = 10;
	PING_LEN = 18;

	str = CmdLine_GetToken(&pLine);	
	ipaddr.addr = inet_addr(str);
	ip = inet_addr(str);

	CmdLine_GetNetOption(pLine,(u32 *)&PING_LEN,NULL,NULL,NULL,&count,NULL);

	if((ip == 0xffffffff) && (os_memcmp(str,"255.255.255.255",16) != 0))
	{
		get_host_by_name(str,&(ipaddr.addr));
	}
	else
	{
		ipaddr.addr = ip;
	}

    // Open a local socket for pinging
    if ( ( socket_s = lwip_socket( AF_INET, SOCK_RAW, IP_PROTO_ICMP ) ) < 0 )
    {
        iot_printf("unable to create socket for Ping\r\n");
        return;
    }

    // Set the receive timeout on local socket so pings will time out.
    lwip_setsockopt( socket_s, SOL_SOCKET, SO_RCVTIMEO, &recv_timeout, sizeof( recv_timeout ) );

    UART_SendString("ping: %u.%u.%u.%u\r\n", 
			(unsigned char) ( ( htonl(ipaddr.addr) >> 24 ) & 0xff ),
            (unsigned char) ( ( htonl(ipaddr.addr) >> 16 ) & 0xff ),
            (unsigned char) ( ( htonl(ipaddr.addr) >> 8 ) & 0xff ),
            (unsigned char) ( ( htonl(ipaddr.addr) >> 0 ) & 0xff ));


    do {
        // Send a ping
        if ( ping_send( socket_s, (ip4_addr_t*) &ipaddr.addr ) != ERR_OK )
        {
            UART_SendString("Unable to send Ping\r\n");
			closesocket(socket_s);
            return;
        }

        // Record time ping was sent
        send_time = hal_time_get();

        // Wait for ping reply
        result = ping_recv( socket_s );
		
        // iot_printf result
        if ( ERR_OK ==  result)
        {
            UART_SendString("ping %d %dbytes reply %dms\r\n",i+1, PING_LEN, (int)( hal_time_get() - send_time ));
        }
        else
        {
            UART_SendString("ping timeout\r\n");
        }

        hal_sleep(500);
    } while ((++i)<count);

	
	closesocket(socket_s);

	UART_SendString("Ping completed!\n");
}
#endif //CONFIG_8266_AT_CMD
#endif //#if LWIP_RAW


/*
 * @brief  域名解析
 *
 */
FLASH_FUNC int get_host_by_name(char *hostname, uint32_t *addr)
{
	char err_t;
	ip_addr_t ip_addr;
	#if LWIP_IPV4 && LWIP_IPV6
	IP_SET_TYPE(&ip_addr, IPADDR_TYPE_V4);
	#endif

	/**
	 * Execute a DNS query, only one IP address is returned
	 *
	 * @param name a string representation of the DNS host name to query
	 * @param addr a preallocated ip_addr_t where to store the resolved IP address
	 * @return ERR_OK: resolving succeeded
	 *         ERR_MEM: memory error, try again later
	 *         ERR_ARG: dns client not initialized or invalid hostname
	 *         ERR_VAL: dns server response was invalid
	 */
	mutex_lock(&socket_mutex);
	err_t = netconn_gethostbyname(hostname, &ip_addr);
	mutex_unlock(&socket_mutex);
	if (err_t == ERR_OK)
	{
		#if LWIP_IPV4 && LWIP_IPV6
		*addr = ip_addr.u_addr.ip4.addr;
		#else
		*addr = ip_addr.addr;
		#endif
		return 0;
	}

	return  - 1;
}


FLASH_FUNC void do_dns_query(char* pLine)
{
	uint32_t addr;
	int ret=-1;
	char *hostname;
	char strTmp[64] = {0};


	hostname = CmdLine_GetToken(&pLine);	
	if (NULL == hostname)
	{
		iot_printf("input param error\r\n");
		goto __err;
	}

	iot_printf("dns query start %s\n",hostname);

    //需要指定dns server的地址?
    //dns_setserver(u8_t numdns,struct ip_addr * dnsserver);

    ret = get_host_by_name(hostname, &addr);
	if (ret == 0)
	{
		sprintf(strTmp, "ipaddr:%d.%d.%d.%d\n", ip4_addr1(&addr), ip4_addr2(&addr), ip4_addr3(&addr), ip4_addr4(&addr));
		//iot_printf("get %s, ipaddr:: %d.%d.%d.%d\n", hostname, ip4_addr1(&addr), ip4_addr2(&addr), ip4_addr3(&addr), ip4_addr4(&addr));
		//UART_Send_status(ret);
		UART_SendString(strTmp);
		UART_Send_status(0);
		return;
	}
__err:
	UART_SendString("DNS FAIL\n");
	UART_Send_status(ret);


}

static  struct cli_cmd_struct ATCommands_net[] =
{
	{.cmd = "dhcp",					   .fn = do_dhcp, 				.next = (void*)0},
	{.cmd = "AT+IFCONFIG",			   .fn = do_ifconfig,			.next = (void*)0},
#if CONFIG_DOUBLE_IP
	{.cmd = "AT+IFCONFIG2",			   .fn = do_ifconfig_doublenetif,		.next = (void*)0},
#endif  //#if CONFIG_DOUBLE_IP
#if LWIP_RAW
#if LWIP_IPV4 && LWIP_IPV6
	{.cmd = "AT+PING6",				   .fn = do_ipv6_ping,			.next = (void*)0},
#endif
	{.cmd = "AT+PING",				   .fn = do_ping,				.next = (void*)0},
#endif //#if LWIP_RAW
	{.cmd = "AT+DNS",				   .fn = do_dns_query,			.next = (void*)0},
	//{.cmd ="AT+tcpipSt",			   .fn = AT_TcpIpStatus,		.next = (void*)0},
	{.cmd ="AT+iperf_stop", 		   .fn = AT_TXIperfStop,		.next = (void*)0},
	{.cmd ="AT+iperfc", 			   .fn = AT_TXIperfTcp,		.next = (void*)0},
	{.cmd ="AT+iperfc_udp", 		   .fn = AT_TXIperfUdp,		.next = (void*)0},
	{.cmd ="AT+iperfs", 			   .fn = AT_RXIperf,		.next = (void*)0},
#ifdef AT_IPERF_SSL
	{.cmd ="AT+iperfSSL", 			   .fn = AT_IperfSslTest,		.next = (void*)0},
#endif//AT_IPERF_SSL
	{.cmd ="AT+SOCKETMUX",		 	   .fn = AT_socketmux,			.next = (void*)0},
	{.cmd ="AT+SOCKETMODE",			   .fn = AT_socketmode,			.next = (void*)0},
	{.cmd ="AT+SOCKETCONN",			   .fn = AT_socketconn,			.next = (void*)0},
	{.cmd ="AT+SOCKETSERVER",		   .fn = AT_socketserver,	    .next = (void*)0},
	{.cmd ="AT+SOCKETCLOSE",		   .fn = AT_socketclose,		.next = (void*)0},
	{.cmd ="AT+SOCKETSEND",			   .fn = AT_socketsend,			.next = (void*)0},
	{.cmd ="AT+SOCKETFASTSEND",		   .fn = AT_socketfastsend,			.next = (void*)0},
	{.cmd ="AT+SOCKETSTATUS",		   .fn = AT_socketstatus,		.next = (void*)0},
	{.cmd ="AT+SOCKETSTO",		       .fn = AT_socketsto,		    .next = (void*)0},
	{.cmd ="AT+SERVERMAXCONN",		   .fn = AT_servermaxconn,		.next = (void*)0},
#ifdef AT_SSLCONN
	{.cmd ="AT+SSLCONN",		       .fn = AT_sslcon,		        .next = (void*)0},
	{.cmd ="AT+SSLSEND",		       .fn = AT_sslsend,		    .next = (void*)0},
	{.cmd ="AT+SSLCLOSE",		       .fn = AT_sslclose,		    .next = (void*)0},
#endif //AT_SSLCONN
	{.cmd ="AT+SNTP_SET",			   .fn = AT_SntpSet,            .next = (void*)0},
	{.cmd ="AT+SNTP_GET",			   .fn = AT_SntpGet,            .next = (void*)0},
	{.cmd ="AT+WIFI_DHCP_TMP",		   .fn = AT_DhcpSetTmp, 	    .next = (void*)0},
	{.cmd ="AT+WIFI_DHCP",			   .fn = AT_DhcpSet, 		    .next = (void*)0},
#ifdef CONFIG_OTA_SUPPORT
	{.cmd ="AT+tftp",				   .fn = AT_Tftp,				.next = (void*)0},
	{.cmd ="AT+HTTP_OTA",		  	   .fn = AT_http_ota,	    .next = (void*)0},
#endif  //CONFIG_OTA_SUPPORT
#ifdef CONFIG_ALI_YUN
	{.cmd ="AT+ALIYUN_TEST",		   .fn = AT_Aliyun_test,	    .next = (void*)0},
#endif //#ifdef CONFIG_ALI_YUN
	{.cmd ="AT+POC_TCP",			   .fn = AT_PocTcp,				.next = (void*)0},

}; 
extern hal_mutex_t 		g_UART_TSPT_mutex;

FLASH_FUNC void ATCmd_init_net(void)
{
	 cli_add_cmds(ATCommands_net,sizeof(ATCommands_net)/sizeof(ATCommands_net[0]));
	 hal_create_mutex(&g_UART_TSPT_mutex);
}
