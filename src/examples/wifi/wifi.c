/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/


#include <netif.h>
#include "hal.h"
#include "cli.h"
#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "lwip/inet_chksum.h"
#include "wifi_api.h"
#include "os_api.h"
#include "app_AT_cmd.h"

#if defined(CONFIG_TX_POWER_LIMIT_RATE) || defined(CONFIG_TX_POWER_LIMIT_COUNTRY)
#include "config/country_code_pwr_limit.h"  //放到外面
#endif

extern PUBLIC u32 g_internal_thread_handle;

extern err_t ethernetif_init(struct netif *netif);
DTCM_ZI  struct netif * g_wifinetif[MAX_VMAC_NUM];
#if CONFIG_DOUBLE_IP
struct netif double_wifinetif;
#endif  //#if CONFIG_DOUBLE_IP
#define if_netdev2index(_s)	(0)
extern void PS_ResetBeconCheckStatus();
extern void Command_SetPolling(int Polling);
extern void UART_TSPT_SendStr(const char *str);
extern void Console_SetPolling(int Polling);
extern int atbmwifi_netdev2index(struct netif * netdev);
extern void atbmwifi_update_conn_process_status(enum WIFI_CONN_STATUS status, enum WIFI_CONN_ERR conn_err);
extern const ip_addr_t* dns_getserver(u8_t numdns);
extern void netdev_set_macaddr (struct netif * netdev,u8 *mac);
#if CONFIG_DOUBLE_IP
void atbmwifi_add_doublenetif(u8 *mac_addr);
#endif
FLASH_FUNC int  register_netdevice(struct netif * netdev)
{
	int ifindex = atbmwifi_netdev2index(netdev);
	ip4_addr_t ip_addr;

	wifi_printk(WIFI_DBG_MSG,"register_netdevice %p ifindex %d\n",netdev,ifindex);
	
	ip_addr.addr =0;

	if(ifindex >= MAX_VMAC_NUM){
		DEBUG(1,1,"netif index error\n");
		return -1;
	}

	g_wifinetif[ifindex] = netdev;	

	LOCK_TCPIP_CORE();
	if(netif_add(netdev, &ip_addr, &ip_addr, &ip_addr, 0, ethernetif_init, tcpip_input) == NULL){
		DEBUG(1,1,"netif_add failed\n");
		UNLOCK_TCPIP_CORE();
		return -1;
	}
	UNLOCK_TCPIP_CORE();

	if(ifindex == 0){
		LOCK_TCPIP_CORE();
		netif_set_default(netdev);
		UNLOCK_TCPIP_CORE();
	}

#if CONFIG_DOUBLE_IP
	atbmwifi_add_doublenetif(netdev->hwaddr);
#endif  //#if CONFIG_DOUBLE_IP
	return 0;	
}

FLASH_FUNC void unregister_netdevice(struct netif * netdev)
{
	int ifindex =  atbmwifi_netdev2index(netdev);
	netif_set_down(netdev);
	LOCK_TCPIP_CORE();
	netif_set_default(NULL);
	UNLOCK_TCPIP_CORE();
	g_wifinetif[ifindex] = NULL;
	return ;
}
#if CONFIG_DOUBLE_IP
extern struct net_device_ops wifi_net_ops;
void atbmwifi_add_doublenetif(u8 *mac_addr)
{
	ip4_addr_t ip_addr;

	memset(&double_wifinetif, 0, sizeof(struct netif));
	memcpy(double_wifinetif.name, "d0", 2);
	double_wifinetif.netdev_ops = (struct net_device_ops *)&wifi_net_ops;
	netdev_set_macaddr(&double_wifinetif, (unsigned char*)mac_addr);
	g_wifinetif[1] = &double_wifinetif;	
    if(iot_boot_volatile_sect.valid_STA_static_tcpip_param == BOOT_VALID_FLAG)
    {   
        LOCK_TCPIP_CORE();
	    netif_add(&double_wifinetif, (ip4_addr_t *)iot_boot_volatile_sect.STA_static_tcpip_param.static_ipaddr,
                (ip4_addr_t *)iot_boot_volatile_sect.STA_static_tcpip_param.static_ipmask,
                (ip4_addr_t *)iot_boot_volatile_sect.STA_static_tcpip_param.static_gwaddr, 0, ethernetif_init, tcpip_input); 
        UNLOCK_TCPIP_CORE();
    }else{
        
    	ip_addr.addr = 0xffffffff;
    	LOCK_TCPIP_CORE();
    	netif_add(&double_wifinetif, &ip_addr, &ip_addr, &ip_addr, 0, ethernetif_init, tcpip_input);
    	UNLOCK_TCPIP_CORE();
    }
	double_wifinetif.flags |= NETIF_FLAG_UP;
}
#endif  //#if CONFIG_DOUBLE_IP

FLASH_FUNC int atbmwifi_wait_connect(/*struct netif * netdev*/)
{
	while(/*loop-->0*/1)
	{
		if(!atbm_wifi_is_iftype_station()){
			return TRUE;
		}
		if(atbm_wifi_is_connect_ok())
		{
			return TRUE;
		}
		hal_sleep(100);
	}
	return FALSE;
}

FLASH_FUNC int atbm_wifi_wait_get_ipaddr_ok(/*struct netif * netdev*/)
{
	int loop = 300;
	while(loop-->0)
	{
		if(!atbm_wifi_is_iftype_station()){
			return TRUE;
		}
		if(iot_boot_volatile_sect.STA_tcpip_param.static_ip)
		{
			return TRUE;
		}
		else {
			if(dhcp_supplied_address(g_wifinetif[0]) ){
				return TRUE;
			}
		}
		hal_sleep(100);
	}
	return FALSE;
}

FLASH_FUNC u32_t atbm_wifi_get_ipaddr(unsigned char *ipdata)
{
	  // struct ip_addr ipaddr;
	
		if(!atbm_wifi_is_iftype_station()){
				iot_printf(" atbm_wifi_get_ipaddr....return not sta.!\n");
			return 0;
		}
		if(iot_boot_volatile_sect.STA_tcpip_param.static_ip)
		{
			iot_printf(" atbm_wifi_get_ipaddr....return static address.!\n");
			//memcpy((unsigned char *)ipdata, (unsigned char *)iot_boot_volatile_sect.STA_tcpip_param.static_ipaddr, sizeof(u32_t));
			return TRUE;
		}
		else {
			if(dhcp_supplied_address(g_wifinetif[0]) ){
				#if LWIP_IPV4 && LWIP_IPV6
				memcpy((unsigned char *)ipdata,(char *)&g_wifinetif[0]->ip_addr.u_addr.ip4.addr, sizeof(u32_t));
				#else
				memcpy((unsigned char *)ipdata,(char *)&g_wifinetif[0]->ip_addr.addr, sizeof(u32_t));
				#endif
				//iot_printf("input IP %x\r\n",g_wifinetif[0]->ip_addr.addr);
				return TRUE;
			}
		}
	
	return FALSE;
}

FLASH_FUNC int atbm_wifi_is_get_ipaddr_ok(/*struct netif * netdev*/)
{
	//int loop = 1;
	//while(loop-->0)
	{
		if(!atbm_wifi_is_iftype_station()){
			return TRUE;
		}
		if(iot_boot_volatile_sect.STA_tcpip_param.static_ip)
		{
			//When static ip is set, should check connect status
			if (atbm_wifi_is_connect_ok())
			{
				return TRUE;
			}
			else {
				return FALSE;
			}
		}
		else {
			if(dhcp_supplied_address(g_wifinetif[0]) ){
				return TRUE;
			}
		}
		//hal_sleep(100);
	}
	return FALSE;
}



static ATBM_WIFI_EVENT_HANDLER atbmwifi_EventDispatchTable[WIFI_EVENT_MAX] = {0};
FLASH_FUNC void atbmwifi_RegisterEventHandler(enum WIFI_EVENT_ID event, ATBM_WIFI_EVENT_HANDLER EventHandler)
{
    atbmwifi_EventDispatchTable[event] = EventHandler;
}
int g_wifi_status;

int atbmwifi_get_status()
{
	if(atbm_wifi_is_connect_ok()){
		if(dhcp_supplied_address(g_wifinetif[0]) || (iot_boot_volatile_sect.STA_tcpip_param.static_ip==1))
			return WIFI_CONNECT_SUCCESS;
	}
	if(g_wifi_status != WIFI_CONNECT_SUCCESS)
		return g_wifi_status;
	else
		return WIFI_CONNECT_LOSS;
}



extern void dns_setserver(u8_t numdns, const ip_addr_t *dnsserver);
extern int parse_dns_cmd(char *pLine);

FLASH_FUNC void fresh_dns_static(void)
{
#if LWIP_IPV4 && LWIP_IPV6
	ip_addr_t dnsaddr;
	u32 ip_value;
#endif

	if(0 == iot_boot_volatile_sect.STA_tcpip_param.static_dns){
		return;
	}
	
	if((iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1[0] != 0) 
		|| (iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1[1] != 0)){
		#if LWIP_IPV4 && LWIP_IPV6
		memcpy(&ip_value, iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1, 4);
		ip_addr_set_ip4_u32_val(dnsaddr, ip_value);
		dns_setserver(0, &dnsaddr);
		#else
		dns_setserver(0, (ip_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1);
		#endif
	}
	
	if((iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2[0] != 0) 
		|| (iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2[1] != 0)){
		#if LWIP_IPV4 && LWIP_IPV6
		memcpy(&ip_value, iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2, 4);
		ip_addr_set_ip4_u32_val(dnsaddr, ip_value);
		dns_setserver(1, &dnsaddr);
		#else
		dns_setserver(1, (ip_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2);
		#endif
	}

}

#if (USE_HI_SDIO)||(USE_HI_SPI)
extern int LMACtoUMAC_EventIndicationSdio(u8 InterfaceId,u16 EventId,u8 *buffer,int len);
extern bool g_host_can_rx_data;
extern u8 wakeup_host_reason;
#endif
void SdioBuildConnectEvent(struct HostConnectEvent *event)
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	struct atbmwifi_configure config;
	
	atbm_wifi_get_config(&config);
	
	event->connect_flag=0;
	event->bgnMode = atbm_wifi_get_connected_bgnmode();
	if(event->bgnMode & BGN_MODE_11N){
		event->connect_flag |= CONNECT_FLAG_WMM;
	}
	if(atbm_wifi_is_iftype_ap()){
		event->connect_flag |= CONNECT_FLAG_AP;
	}
	#if LWIP_IPV4 && LWIP_IPV6
	event->ipaddr = g_wifinetif[0]->ip_addr.u_addr.ip4.addr;
	event->ipmask = g_wifinetif[0]->netmask.u_addr.ip4.addr;
	event->gwaddr = g_wifinetif[0]->gw.u_addr.ip4.addr;
	#else
	event->ipaddr = g_wifinetif[0]->ip_addr.addr;
	event->ipmask = g_wifinetif[0]->netmask.addr;
	event->gwaddr = g_wifinetif[0]->gw.addr;
	#endif
	event->crypto_pairwise = atbm_wifi_get_crypto_type(0);
	event->crypto_group = atbm_wifi_get_crypto_type(1);
	event->keymgmt	=  config.key_mgmt;
	memcpy(event->ssid ,config.ssid,config.ssid_len);
	event->ssidlen	= config.ssid_len;
	memcpy(&event->dnsaddr[0],(const void *)dns_getserver(0), 4);
	memcpy(&event->dnsaddr[1],(const void *)dns_getserver(1), 4);
	atbm_wifi_get_connected_destAddr(event->bssid);
#endif
}
void SdioIndicateConnectEvent()
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	struct HostConnectEvent event;
	
	SdioBuildConnectEvent(&event);
	LMACtoUMAC_EventIndicationSdio(0,HOST_CONNECT_EVENT_ID,(u8 *)&event,sizeof(event));
#endif
}
void SdioIndicateDisConnectEvent()
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	struct HostDisConnectEvent event;
	u8 destBssid[ETH_ALEN];

	g_host_can_rx_data = false;
	atbm_wifi_get_connected_destAddr(destBssid);
	memcpy(event.bssid ,destBssid,ETH_ALEN);
	event.reason = 1; 
	LMACtoUMAC_EventIndicationSdio(0,HOST_DISCONNECT_EVENT_ID,(u8 *)&event,sizeof(event));
#endif
}

void SdioIndicateStaAddEvent(int *link_id)
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_STA_ADD_EVENT_ID,(u8 *)link_id,sizeof(int));
#endif
}

void SdioIndicateStaLossEvent()
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_STA_LOSS_EVENT_ID,NULL,0);
#endif
}

void SdioIndicateSMTSuccessEvent()
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_SMT_SUCCESS_EVENT_ID,NULL,0);
#endif
}

void SdioIndicateSMTFailEvent()
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_SMT_FAIL_EVENT_ID,NULL,0);
#endif
}

void SdioIndicateWakeupReasonEvent()
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_WAKEUP_REASON_EVENT_ID,&wakeup_host_reason,sizeof(wakeup_host_reason));
#endif
}

void SdioIndicatedisconnReasonEvent(enum WIFI_DISCONN reason)
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_DISCONN_REASON_EVENT_ID,(u8 *)&reason,sizeof(reason));
#endif
}

void SdioIndicateConnErrReasonEvent(enum WIFI_CONN_STATUS reason)
{
#if (USE_HI_SDIO)||(USE_HI_SPI)
	LMACtoUMAC_EventIndicationSdio(0,HOST_CONN_ERR_REASON_EVENT_ID,(u8 *)&reason,sizeof(reason));
#endif
}

FLASH_FUNC int atbmwifi_reason_event_indicate(enum WIFI_REASON reason_type, int reason)
{
#if (USE_HI_SDIO)
	switch (reason_type){
		case WIFI_WAKEUP_REASON:
			SdioIndicateWakeupReasonEvent();
			break;
		case WIFI_CONN_ERR_REASON:
			SdioIndicateConnErrReasonEvent((enum WIFI_CONN_STATUS)reason);
			break;
		case WIFI_DISCONN_REASON:
			SdioIndicatedisconnReasonEvent((enum WIFI_DISCONN)reason);
			break;
	}
#endif //#if (USE_HI_SDIO)
	return 0;
}
//
//NOTE:this function LWIP & WIFI HMAC task
//WIFI_CONNECT_GOT_IP event called by lwip task
//'OTHER' event called by WIFI HMAC task
// be careful!!! 
// <1> may not call wifi config function in this function 
// <1> may not call hal_sleep/delay /wait semaphore  function 
// !!! NOTE : when return this function need set g_internal_thread_handle = 0
#ifdef CONFIG_8266_AT_CMD
#define EVENT_PRINT DBG_Printf
#else

#define EVENT_PRINT(s)  { g_internal_thread_handle = 0; \
							UART_TSPT_SendStr(s); \
						  g_internal_thread_handle = (u32)xTaskGetCurrentTaskHandle();\
						}
#endif
extern void atbm_wifi_matter_event_post(unsigned int eventId);
extern void atbm_wifi_clear_reconnect_flag();
FLASH_FUNC int atbmwifi_event_indicate(int vid, enum WIFI_EVENT_ID event)
{
	ATBM_WIFI_EVENT_HANDLER event_handler;
	static bool connect_flag=0;

	g_internal_thread_handle = (u32)xTaskGetCurrentTaskHandle();

	if(event == WIFI_CONNECT_SUCCESS){
		connect_flag= 1;
		EVENT_PRINT("WIFI_CONNECT_SUCCESS\n");
		atbm_wifi_matter_event_post(MATTER_EVENT_STA_CONNECTED);
	}
	if(event == WIFI_CONNECT_GOT_IP){
		fresh_dns_static();	
		if(connect_flag ==0){
			//this is may a redhcp ,just drop it
			//iot_printf("retry WIFI_CONNECT_GOT_IP,drop \n");
			//g_internal_thread_handle = 0;
			goto __end;
		}

		connect_flag = 0;
		EVENT_PRINT("WIFI_CONNECT_GOT_IP\n");
		HOSTEVENT_INDICATE_CONNECT();
		atbm_wifi_clear_reconnect_flag();
		atbmwifi_update_conn_process_status(WIFI_CONNECTED, WIFI_NO_ERROR);
		atbm_wifi_matter_event_post(MATTER_EVENT_STA_GOT_IP);
		#if LWIP_IPV4 && LWIP_IPV6
		netif_create_ip6_linklocal_address((struct netif *)atbm_wifi_get_netdev(), 1);
		netif_set_ip6_autoconfig_enabled((struct netif *)atbm_wifi_get_netdev(),1);
		atbm_wifi_matter_event_post(MATTER_EVENT_GOT_IP6);
		#endif
		PS_ResetBeconCheckStatus();
	}
	
	if (WIFI_CONNECT_LOSS == event)
	{
		if (event != g_wifi_status)
		{
			u32 ipAddr = 0;
			EVENT_PRINT("WIFI_CONNECT_LOSS\n");
			//set  IP address
			LOCK_TCPIP_CORE();
			netif_set_addr((struct netif *)atbm_wifi_get_netdev(),
				(ip4_addr_t *)&ipAddr,
				(ip4_addr_t *)&ipAddr,
				(ip4_addr_t *)&ipAddr);
			UNLOCK_TCPIP_CORE();
			HOSTEVENT_INDICATE_DISCONNECT();
			atbm_wifi_matter_event_post(MATTER_EVENT_STA_DISCONNECTED);
		}
	}

	if(event == WIFI_SMARTCONFIG_SUCCESS){
		EVENT_PRINT("WIFI_SMARTCONFIG_SUCCESS\n");
		HOSTEVENT_INDICATE_SMTSUCC();

	}
	if(event == WIFI_SMARTCONFIG_FAIL){
		EVENT_PRINT("WIFI_SMARTCONFIG_FAIL\n");
		HOSTEVENT_INDICATE_SMTFAIL();
	}
	if(event == WIFI_SCAN_COMPLETE_EVENT){
		atbm_wifi_matter_event_post(MATTER_EVENT_SCAN_DONE);
	}

	g_wifi_status = event;
	event_handler = atbmwifi_EventDispatchTable[event];
	
	if(event_handler != NULL)
	{	
		(*event_handler)();
	}
	
__end:
	g_internal_thread_handle = 0;
	/*
	switch(event){
	case WIFI_CONNECT_SUCCESS:
		break;
		
	case WIFI_CONNECT_FAIL:
		break;
		
	case WIFI_CONNECT_LOSS:
		break;
		
	case WIFI_CHANGE_MODE_SUCCESS:
		break;
		
	case WIFI_CREATE_AP_SUCCESS:
		break;
		
	case WIFI_SMARTCONFIG_SUCCESS:
		break;
		
	
	case WIFI_SMARTCONFIG_FAIL:
		break;
	case WIFI_SCAN_COMPLETE_EVENT:
		break;
	default:
		break;
	}*/
	return 0;
}

/*start by atbm_wifi_cmd_call_task,  hmac task will call this func*/
void atbmwifi_other_callback_func(uint32 id,u32 param2,u32 param3)
{
}

FLASH_FUNC int atbmwifi_init()
{	
	int ret;
	int i =0;
	
	for(i =0 ;i<MAX_VMAC_NUM;i++){
		g_wifinetif[i] = NULL; 
	}
	wifi_printk(WIFI_DBG_INIT,"atbmwifi_init \n");

	ret = hmac_main();
	if(ret<0){
		KASSERT(0);
		return -1;
	}

	return 0;
}





#if 0
//power target table 11b
NORELOC DTCM_CONST s8 MCS_LUT_BLE_DSSS[] = {
							0x0,//BLE Uncoded 1M
							0x0,//BLE Uncoded 2M
							0x0,//BLE Codes S=2 
							0x0,//BLE Codes S=8
							0x54,//1M/2M/
							0x54,//5.5M/11M/
};
//power target table 11g 11n HE mode
NORELOC DTCM_CONST s8 MCS_LUT_20M_OFDM[OFDM_MCS_LUT_NUM] = {	
							0x54, //6M/MCS0 /MCS32
							0x50, //9M/
							0x4C, //12M/MCS1/
							0x4C, //18M/MCS2/
							0x4C, //24M/MCS3/
							0x4C, //36M/MCS4/
							0x4C, //48M/MCS5/
							0x48, //54M/MCS6/    //7
							0x48,  //MCS7/
							0x54,//VHT MCS0
							0x4C,//VHT MCS1
							0x4C,//VHT MCS2
							0x4C,//VHT MCS3
							0x4C,//VHT MCS4
							0x4C,//VHT MCS5
							0x48,//VHT MCS6
							0x48,//VHT MCS7
							0x44,//VHT MCS8
							0x3C,//VHT MCS9    18
							0x54,//SU/ER_SU242 MCS0
							0x4C,//SU/ER_SU242 MCS1
							0x4C,//SU/ER_SU242 MCS2
							0x4C,//SU MCS3
							0x4C,//SU MCS4
							0x4C,//SU MCS5
							0x48,//SU MCS6
							0x48,//SU MCS7
							0x44,//SU MCS8
							0x3C,//SU MCS9
							0x3C,//SU MCS10
							0x3C,//SU MCS11      // 30
							0x54,//ER_SU106 MCS0
							0x54,//TB MCS0  
							0x4C,//TB MCS1
							0x4C,//TB MCS2
							0x4C,//TB MCS3
							0x4C,//TB MCS4
							0x4C,//TB MCS5
							0x48,//TB MCS6
							0x48,//TB MCS7
							0x44,//TB MCS8
							0x3C,//TB MCS9
							0x3C,//TB MCS10
							0x3C,//TB MCS11
};
#endif

/*
//power limit table by rate from excel set value
const float POWERBYRATE_TARGETPOWER[] = {
    20.50, // 1m_2m
    20.50, // 5.5m_11m
    20.00, // 6m_9m
    19.00, // 12m_18m
    19.00, // 24m_36m
    18.00, // 48m_54m
    19.00, // HT20_mcs0_mcs1
    18.00, // HT20_mcs2_mcs3
    18.00, // HT20_mcs4_mcs5
    17.50, // HT20_mcs6_mcs7
    18.50, // HT40_mcs0_mcs1
    17.50, // HT40_mcs2_mcs3
    17.50, // HT40_mcs4_mcs5
    17.00 // HT40_mcs6_mcs7
};
*/
//#if defined(CONFIG_TX_POWER_LIMIT_RATE) || defined(CONFIG_TX_POWER_LIMIT_COUNTRY)
s32 update_limit_power_by_rate11b(u8 rate_idx)
{
    s32 limit_power = 0xff;
#ifdef CONFIG_TX_POWER_LIMIT_RATE
    if(rate_idx == 4)  //0x54,//1M/2M/
    {
        limit_power = (s32)(POWERBYRATE_TARGETPOWER[0]*4+0.5);
    }
    else if( rate_idx == 5) //	0x54,//5.5M/11M/
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER[1]*4+0.5);
    }
    else
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER[2]*4+0.5);
    }  
#endif


    return limit_power;
}
s32 update_limit_power_by_rate_mcs(u8 rate_idx)
{
    s32 limit_power = 0xff;
#ifdef CONFIG_TX_POWER_LIMIT_RATE
    if(rate_idx <2)  
    {
    limit_power = (s32)(POWERBYRATE_TARGETPOWER[2]*4+0.5);// 6m_9m
    }
    else if( rate_idx < 4) 
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER[3]*4+0.5);
    }
    else if( rate_idx < 6)
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER[4]*4+0.5);
    }
    else if( rate_idx < 8)
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER[5]*4+0.5); //11g 11n 48m--54M
    }else
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER[2]*4+0.5);   //excel no HE mode power target limit, 如果发HE模式按最大功率限制
    }
#endif
    return limit_power;
}

s32 update_limit_power_by_rate_mcs5G(u8 rate_idx)
{
    s32 limit_power = 0xff;
#ifdef CONFIG_TX_POWER_LIMIT_RATE
    if(rate_idx <2)  
    {
       limit_power = (s32)(POWERBYRATE_TARGETPOWER_5G[2]*4+0.5);// 6m_9m
    }
    else if( rate_idx < 4) 
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER_5G[3]*4+0.5);
    }
    else if( rate_idx < 6)
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER_5G[4]*4+0.5);
    }
    else if( rate_idx < 8)
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER_5G[5]*4+0.5); //11g 11n 48m--54M
    }else
    {
         limit_power = (s32)(POWERBYRATE_TARGETPOWER_5G[2]*4+0.5);   //excel no HE mode power target limit, 如果发HE模式按最大功率限制
    }
#endif
    return limit_power;
}


/*
//power limit table by country from excel set value
const uint8_t ddMCS_LUT_20M_DEFAULT[][4] = {
    //11B    11G  11N   11N 40M
    { 0x4F, 0x4F, 0x4C, 0xFF },
    { 0x4F, 0x4F, 0x4C, 0xFF },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0x4A },
    { 0x4F, 0x4F, 0x4C, 0xFF },
    { 0x4F, 0x4F, 0x4C, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0xFF }
};
*/
static unsigned  char power_limit_mode[4];  //11b 11g 11n he, no TB
#define LIMIT_POWER_11B  0
#define LIMIT_POWER_11G  1
#define LIMIT_POWER_11N  2
#define LIMIT_POWER_HE   3
//#define LIMIT_POWER_TB   4
s32 update_limit_power_by_country11B(u8 rate_idx)
{
    s32 limit_power = 0xff;
    limit_power = power_limit_mode[LIMIT_POWER_11B]; 
    return limit_power;
}
s32 update_limit_power_by_country24G(u8 rate_idx)
{
	s32 limit_power = 0xff;
#ifdef CONFIG_TX_POWER_LIMIT_COUNTRY  	
	if(rate_idx <=7 )
	{  
		limit_power = power_limit_mode[LIMIT_POWER_11N];        //11g, MCS_LUT_20M_OFDM    11g follow 11n (for example 0x48, //54M/MCS6/)
	}
	else if(rate_idx <=18 )
	{
		limit_power = power_limit_mode[LIMIT_POWER_11N];   //11N
	} 
	else if(rate_idx <=30 )
	{
		limit_power = power_limit_mode[LIMIT_POWER_HE];  //HE
	}else if(rate_idx <=43)
	{
		limit_power = power_limit_mode[LIMIT_POWER_HE];  //HE TB 客户没有配置TB模式功率限制，从HE模式继承
	} else{
		limit_power = power_limit_mode[LIMIT_POWER_11N];  //default set as 11n MODE
	}
	//iot_printf("idx:%d lpr 0x%x:%d\n",rate_idx, limit_power, limit_power/4);
#endif
	return limit_power;
}

const u8  (*u8pMCS_LUT_Tbl)[4];   
void PHY_PowerCountrySet24G(int country_code)
{
	uint32 uiRegValue;
	uint8 index;
        Console_SetPolling(1);  
#ifdef CONFIG_TX_POWER_LIMIT_COUNTRY   
    u8pMCS_LUT_Tbl = MCS_LUT_20M_DEFAULT;  
	switch(country_code){
	case country_chinese:
        u8pMCS_LUT_Tbl = MCS_LUT_20M_CN4;	
		break;
	case country_usa:
    case country_canada:
    case country_tw:
        u8pMCS_LUT_Tbl = MCS_LUT_20M_US1;		
		break; 
    case country_France:/*1~13*/  
	case country_europe:
        u8pMCS_LUT_Tbl = MCS_LUT_20M_EU2;	
		break;
    case country_kr:     
	case country_australia:/*1~13*/ 
       u8pMCS_LUT_Tbl = MCS_LUT_20M_AU3;	             
		break; 
	case country_japan:/*1~14*/      
        u8pMCS_LUT_Tbl = MCS_LUT_20M_JP5;		
		break;
    case country_Israel:/*1~13*/
        u8pMCS_LUT_Tbl = MCS_LUT_20M_IL6;		
		break;
	case country_xx:/*1~11*/
	case country_xx_extend:   
	case country_Mexico:/*1~11*/                
		break;                 
	default:   
	    u8pMCS_LUT_Tbl = MCS_LUT_20M_DEFAULT;
		break;
	}
      power_limit_mode[LIMIT_POWER_11B] = u8pMCS_LUT_Tbl[0][0];
      power_limit_mode[LIMIT_POWER_11G] = u8pMCS_LUT_Tbl[0][1];
      power_limit_mode[LIMIT_POWER_11N] = u8pMCS_LUT_Tbl[0][2]; 
      power_limit_mode[LIMIT_POWER_HE]  = u8pMCS_LUT_Tbl[0][3]; 
      if(u8pMCS_LUT_Tbl[0][2] == 0xff) //no ch0/ch1, try ch3 for example country_Israel
      {
         power_limit_mode[LIMIT_POWER_11B] = u8pMCS_LUT_Tbl[6][0];
         power_limit_mode[LIMIT_POWER_11G] = u8pMCS_LUT_Tbl[6][1];
         power_limit_mode[LIMIT_POWER_11N] = u8pMCS_LUT_Tbl[6][2];
         power_limit_mode[LIMIT_POWER_HE]  = u8pMCS_LUT_Tbl[6][3]; 
      }
     // power_limit_mode[LIMIT_POWER_HE] =  power_limit_mode[LIMIT_POWER_11N];//excel no HE mode, 参考11n， 6463不支持40M 
 #else
      power_limit_mode[LIMIT_POWER_11B] = 0x54;  //如果外部沒配置限制,缺省配置 21db 作为最大限制值，由于不会调用限制函数，限制值也不会用到. 
      power_limit_mode[LIMIT_POWER_11G] = 0x54;
      power_limit_mode[LIMIT_POWER_11N] = 0x54;
      power_limit_mode[LIMIT_POWER_HE] =  0x54;

 #endif      
      iot_printf("limitpwr B:%x G:%x N:%x He:%x\n", power_limit_mode[LIMIT_POWER_11B], power_limit_mode[LIMIT_POWER_11G],
      power_limit_mode[LIMIT_POWER_11N], power_limit_mode[LIMIT_POWER_HE]); 
      //iot_printf("lpr B:%d G:%d N:%d He:%d\n", power_limit_mode[LIMIT_POWER_11B]/4, power_limit_mode[LIMIT_POWER_11G]/4,
      //power_limit_mode[LIMIT_POWER_11N]/4, power_limit_mode[LIMIT_POWER_HE]/4);
}



#if 1
static unsigned  char power_limit_mode5g[4];  //11A 11N VHT he, no TB
static unsigned  char power_limit_mode5g_high_band[4];  //11A 11N VHT he, no TB

#define LIMIT_POWER_5G_11A  0
#define LIMIT_POWER_5G_11N  1
#define LIMIT_POWER_5G_VHT  2
#define LIMIT_POWER_5G_HE   3
const u8  (*u8pMCS_LUT_Tbl_5G)[4]; 
unsigned int country_limit_total_ch;


void PHY_PowerCountrySet5G(int country_code)
{
	uint32 uiRegValue;
	uint8 index;
    unsigned int country_limit_total_ch_tmp;
        Console_SetPolling(1);  
#ifdef CONFIG_TX_POWER_LIMIT_COUNTRY   
    country_limit_total_ch = sizeof(MCS_LUT_20M_DEFAULT_5G) / sizeof(MCS_LUT_20M_DEFAULT_5G[0]);
    u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_DEFAULT_5G;  
	switch(country_code){
	case country_chinese:
        u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_CN4_5G;
        country_limit_total_ch_tmp = sizeof(MCS_LUT_20M_CN4_5G) / sizeof(MCS_LUT_20M_CN4_5G[0]);
		break;
    case country_tw:
    case country_canada:
	case country_usa:
        u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_US1_5G;
        country_limit_total_ch_tmp = sizeof(MCS_LUT_20M_US1_5G) / sizeof(MCS_LUT_20M_US1_5G[0]);
		break;	
    case country_France:/*1~13*/ 
	case country_europe:
        u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_EU2_5G;	
         country_limit_total_ch_tmp = sizeof(MCS_LUT_20M_EU2_5G) / sizeof(MCS_LUT_20M_EU2_5G[0]);
		break;
    case country_kr:        
	case country_australia:/*1~13*/
         u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_AU3_5G;    
         country_limit_total_ch_tmp = sizeof(MCS_LUT_20M_AU3_5G) / sizeof(MCS_LUT_20M_AU3_5G[0]);
         break;    
	case country_Israel:/*1~13*/	 
         u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_IL6_5G;    
         country_limit_total_ch_tmp = sizeof(MCS_LUT_20M_IL6_5G) / sizeof(MCS_LUT_20M_IL6_5G[0]);
         break;            
	case country_japan:/*1~14*/      
        u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_JP5_5G;
         country_limit_total_ch_tmp = sizeof(MCS_LUT_20M_JP5_5G) / sizeof(MCS_LUT_20M_JP5_5G[0]);
		break;
	case country_xx:/*1~11*/
	case country_xx_extend:   
	case country_Mexico:/*1~11*/                
		break;                 
	default:   
	    u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_DEFAULT_5G;
		break;
	}

     if(country_limit_total_ch_tmp < country_limit_total_ch)
     {
          iot_printf("limit power5G error total CH number use default!\n");
          u8pMCS_LUT_Tbl_5G = MCS_LUT_20M_DEFAULT_5G;        
     }      
      power_limit_mode5g[LIMIT_POWER_5G_11A] = u8pMCS_LUT_Tbl_5G[0][0];
      power_limit_mode5g[LIMIT_POWER_5G_11N] = u8pMCS_LUT_Tbl_5G[0][1];
      power_limit_mode5g[LIMIT_POWER_5G_VHT] = u8pMCS_LUT_Tbl_5G[0][2];
      power_limit_mode5g[LIMIT_POWER_5G_HE] =  u8pMCS_LUT_Tbl_5G[0][3];;//6463不支持40M 

      power_limit_mode5g_high_band[LIMIT_POWER_5G_11A] = u8pMCS_LUT_Tbl_5G[22][0];
      power_limit_mode5g_high_band[LIMIT_POWER_5G_11N] = u8pMCS_LUT_Tbl_5G[22][1];
      power_limit_mode5g_high_band[LIMIT_POWER_5G_VHT] = u8pMCS_LUT_Tbl_5G[22][2];
      power_limit_mode5g_high_band[LIMIT_POWER_5G_HE] =  u8pMCS_LUT_Tbl_5G[22][3];//high band 6463不支持40M 
      
 #else
      power_limit_mode5g[LIMIT_POWER_5G_11A] = 0x54;  //如果外部沒配置限制,缺省配置 21db 作为最大限制值，由于不会调用限制函数，限制值也不会用到. 
      power_limit_mode5g[LIMIT_POWER_5G_11N] = 0x54;
      power_limit_mode5g[LIMIT_POWER_5G_VHT] = 0x54;
      power_limit_mode5g[LIMIT_POWER_5G_HE] =  0x54;
 #endif      
      
      iot_printf("lmtpwr5G A:%x N:%x VHT:%x He:%x code:%d\n", power_limit_mode5g[LIMIT_POWER_5G_11A], power_limit_mode5g[LIMIT_POWER_5G_11N],
      power_limit_mode5g[LIMIT_POWER_5G_VHT], power_limit_mode5g[LIMIT_POWER_5G_HE], country_code); 
      //iot_printf("lpr B:%d G:%d N:%d He:%d\n", power_limit_mode[LIMIT_POWER_11B]/4, power_limit_mode[LIMIT_POWER_11G]/4,
      //power_limit_mode[LIMIT_POWER_11N]/4, power_limit_mode[LIMIT_POWER_HE]/4);
}




s32 update_limit_power_by_country5G(u8 rate_idx, u8 is_high_band)
{
	s32 limit_power = 0xff;
#ifdef CONFIG_TX_POWER_LIMIT_COUNTRY  	
	if(rate_idx <=7 )
	{  if(is_high_band == 1){
	     limit_power =  power_limit_mode5g_high_band[LIMIT_POWER_5G_11N];        //11g
       }else{
		limit_power =  power_limit_mode5g[LIMIT_POWER_5G_11N];        //11g
        }
	}
	else if(rate_idx <=8 )
	{ 
	   if(is_high_band == 1){
	     limit_power =  power_limit_mode5g_high_band[LIMIT_POWER_5G_11N];        //11n
       }else{
		limit_power = power_limit_mode5g[LIMIT_POWER_5G_11N];   //11N
        }
	} 
	else if(rate_idx <=18 )
	{
	 if(is_high_band == 1){
	     limit_power =  power_limit_mode5g_high_band[LIMIT_POWER_5G_VHT];        //he
       }else{
		limit_power = power_limit_mode5g[LIMIT_POWER_5G_VHT];  //HE
        }
	}else if(rate_idx <=30)
	{
	 if(is_high_band == 1){
	     limit_power =  power_limit_mode5g_high_band[LIMIT_POWER_5G_HE];        //he
       }else{
		limit_power = power_limit_mode5g[LIMIT_POWER_5G_HE];  //HE TB 客户没有配置TB模式功率限制，从HE模式继承
        }
	} else{
	     if(is_high_band == 1){
	     limit_power =  power_limit_mode5g_high_band[LIMIT_POWER_5G_HE];        //tB
       }else{
		limit_power = power_limit_mode5g[LIMIT_POWER_5G_HE];  //tB default set as HE MODE
        }
	}
	//iot_printf("5G idx:%d is_high_band:%d lpr 0x%x:%d \n",rate_idx, is_high_band, limit_power, limit_power/4);
#endif
	return limit_power;
}

#endif
