/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#ifdef CONFIG_8266_AT_CMD
#include "lwip/sockets.h"
#include "lwip/api.h"
#include "lwip/lwipopts.h"

#include "lwip/inet.h"

#include "wifi_api.h"
#include "joylink_smnt.h"
#include "os_api.h"
#include "cmd_line.h"
#include "atbmconn.h"
#include "sntp.h"
#include "uart/uart.h"
#include "lwip/dhcp.h"
#include "atbm_etf.h"
#include "net_server.h"

#include "app_AT_cmd.h"
#include "app_flash_param.h"
#include "wifi_api.h"
#include "atbm_etf.h"
#include "uart/uart.h"
//#include "atbm_joylink_app.h"
#include "atbm_wifi_driver_api_export.h"
#ifdef AT_SSLCONN
#include "atbm_mbedtls_app.h"
#endif
#include "atbmconn.h"
#include "app_wifi_config.h"
#include "app_new_AT_cmd.h"
#include "gpio.h"
#include "hi_spi.h"


struct TCP_RECV_BUFFER_S stTcp_recv_buf;

extern 	u8 ap_touch;
extern 	uint32 AT_smart_config_flag;
u8 g_atPassthroughMode = 0;
u8 spi_thread = 0;
int g_TSPT_RxBufSize = TSPT_RX_BUF_SIZE;
extern u32_t Uart_TSPT_Echo_flag;
extern uint32 AT_smart_config_flag;
extern BOOL SOCKETMUX_flag;
extern BOOL IPMODE;
extern u32_t Uart_TSPT_Enable_flag;
extern u32_t Uart_TSPT_buffer_len;
extern char  UART_TSPT_RxStr[TSPT_RX_BUF_SIZE];
extern struct atbmlink *atbmLinkId[ATBM_CONN_MAX_CNT];
extern struct iot_uart_param uart_user_params;
extern FLASH_FUNC void AT_GetSysStatus(char *Args);
extern FLASH_FUNC void AT_WifiStatus(char *Args);
extern FLASH_FUNC int atbmwifi_is_dhcp_server_enable();
extern FLASH_FUNC int atbmwifi_dhcpserver_find_ip_byMac(u32 * addr,u8 * chaddr);
extern FLASH_FUNC void atbmwifi_dhcpserver_get_config(u32 *start,u32 *end, u32 *lease_time);
extern FLASH_FUNC void atbmwifi_dhcpserver_config(struct netif *netif, u32 enable, u32 save_flash, u32 start,u32 end, u32 lease_time);
extern FLASH_FUNC void AT_SmartStop_Proc(char *Args);
extern FLASH_FUNC int AT_SmartStart_Proc(char *Args);
extern FLASH_FUNC	void atbm_wifi_scanRet_cb_smartconfig(struct atbmwifi_scan_result *scan_result);
#ifdef AT_SSLCONN
extern mbedtls_cli_connect_t cli_connect;
extern int atbm_ssl_connect_on;
#endif
extern FLASH_FUNC void smart_cfg_monitor_thread(char *pLine);
extern FLASH_FUNC void at_tcpclient_recv_cb(void *arg, char *pdata, unsigned short len);
extern void Command_SetPolling(int Polling);
extern void UART_TSPT_SendStr(const char *str);
extern 	FLASH_FUNC int atbm_mbedtls_connect_thread_create(void *pArg);
extern 	FLASH_FUNC void  Net_Uart(void *arg);
extern FLASH_FUNC void atbm_mbedtls_wait_thread_exit(void);
extern FLASH_FUNC	int parse_8266_ip_cmd(char *pLine);
#ifdef AT_SSLCONN
extern FLASH_FUNC void atbm_mbedtls_client_flush(mbedtls_cli_connect_t *pCli);
#endif
FLASH_FUNC void at_SSLClient_recv_cb(char *pdata, unsigned short len)
{
	if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
	{

		UART_TSPT_SendData(NULL, 0, pdata  + ATBM_EXTERN_HDR_LEN, len, NULL, 0);
	}else{
		int i ;
		int linkId = 0;
		for (i	= 0; i < ATBM_CONN_MAX_CNT;i++)
		{
			if ((atbmLinkId[i] != NULL) && (ATBMCONN_SSL == atbmLinkId[i]->type))
			{
				linkId = i;
				break;
			}
		}
#ifdef CONFIG_SPI_SLAVE_FUNC
		//if (SPI_USE_LINKID == linkId)
		{
			HI_SPI_TRANFER_HDR *pMsg = (HI_SPI_TRANFER_HDR *)pdata;
			pMsg->MsgLen = len + sizeof(HI_SPI_TRANFER_HDR);
			pMsg->MsgId  = MSG_SPI_TRANFER_DATA;
			pMsg->linkid = linkId;
			//DBG_Printf("+IPD,%d\n", pMsg->MsgLen);
			if (hal_spi_check_complete(SPI_TCP_RECV_THREAD_OUTPUT))
			{
				if (hal_spi_sendMsg(pMsg, SPI_TCP_RECV_THREAD_OUTPUT) == 0)
				{
					if(hal_spi_wait_complete(SPI_TCP_RECV_THREAD_OUTPUT) == 0)
					{
						DBG_Printf("!!! spi send msg wait time out\n");
					}
				}else{
					DBG_Printf("!!! spi send msg error\n");
				}
			}else
			{
				DBG_Printf("!!! drop write to spi data\n");
			}
			return;
		}

#endif
		{
			char buffer[32];
			if(FALSE == SOCKETMUX_flag)
			{
				sprintf((char *)buffer,"+IPD,%d:", len);
			}else
			{
				sprintf((char *)buffer,"+IPD,%d,%d:", linkId, len);
			}

			UART_TSPT_SendData(buffer, strlen(buffer), pdata + ATBM_EXTERN_HDR_LEN,len, NULL, 0);
		}
	}

}
FLASH_FUNC void at_TcpUdpClient_recv_cb(void *arg, char *pdata, unsigned short len)
{  
	if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
	{
		UART_TSPT_SendData(NULL, 0, pdata + ATBM_EXTERN_HDR_LEN,len, NULL, 0);

	}else
	{
		int linkId;
		struct atbmlink *atbmlink = (struct atbmlink *)arg;
		linkId = atbmconn_get_link_id(atbmlink);	
#ifdef CONFIG_SPI_SLAVE_FUNC
		//if (SPI_USE_LINKID == linkId)
		{
			HI_SPI_TRANFER_HDR *pMsg = (HI_SPI_TRANFER_HDR *)pdata;
			pMsg->MsgLen = len + sizeof(HI_SPI_TRANFER_HDR);
			pMsg->MsgId  = MSG_SPI_TRANFER_DATA;
			pMsg->linkid = linkId;
			//pMsg->MsgId = fw_chksum(pdata + sizeof(HI_SPI_MSG_HDR), len);
			//DBG_Printf("+IPD,%d\n", pMsg->MsgLen);
			if (hal_spi_check_complete(SPI_TCP_RECV_THREAD_OUTPUT))
			{
				if (hal_spi_sendMsg(pMsg, SPI_TCP_RECV_THREAD_OUTPUT) == 0)
				{
					if(hal_spi_wait_complete(SPI_TCP_RECV_THREAD_OUTPUT) == 0)
					{
						DBG_Printf("!!! spi send msg wait time out\n");
					}
				}else{
					DBG_Printf("!!! spi send msg error\n");
				}
			}else
			{
				DBG_Printf("!!! drop write to spi data\n");
			}
			return;
		}
#endif		
		if ((stTcp_recv_buf.recvMode) && (ATBMCONN_TCP == atbmlink->type))//被动模式
		{
			if(stTcp_recv_buf.recv_buffer[linkId] == NULL)
			{				
				hal_wait_for_mutex(&stTcp_recv_buf.recv_buf_mutex, HAL_SUSPEND);
				stTcp_recv_buf.recv_buffer[linkId] = (uint8 *)malloc(ATBM_CONN_RCV_SIZE);
				hal_release_mutex(&stTcp_recv_buf.recv_buf_mutex);
			}
			if(stTcp_recv_buf.recv_buffer[linkId] != NULL)
			{

				char *pdataTrue = pdata + ATBM_EXTERN_HDR_LEN;

				if (len > (ATBM_CONN_RCV_SIZE))
				{
					DBG_Printf("!!! tcp rx data len too large, drop\n");
					return;
				}

				hal_wait_for_mutex(&stTcp_recv_buf.recv_buf_mutex, HAL_SUSPEND);
				if (stTcp_recv_buf.putLen[linkId] >= ATBM_CONN_RCV_SIZE || ((stTcp_recv_buf.putLen[linkId] + len)  > ATBM_CONN_RCV_SIZE))
				{
					stTcp_recv_buf.putLen[linkId] = ATBM_CONN_RCV_SIZE;
					DBG_Printf("!!! tcp rx data len too large, drop\n");
				}else
				{
					memcpy(&stTcp_recv_buf.recv_buffer[linkId][stTcp_recv_buf.putLen[linkId]], pdataTrue, len);
					stTcp_recv_buf.putLen[linkId] += len;
				}
														
				if(FALSE == SOCKETMUX_flag)
				{
					UART_SendString("+IPD,%d\n", stTcp_recv_buf.putLen[linkId]);
				}else
				{
					UART_SendString("+IPD,%d,%d\n", linkId, stTcp_recv_buf.putLen[linkId]);
				}
				hal_release_mutex(&stTcp_recv_buf.recv_buf_mutex);		


				return;
			}
		}
		char buffer[32];
		if(FALSE == SOCKETMUX_flag)
		{
			sprintf((char *)buffer,"+IPD,%d:", len);
		}else
		{
			sprintf((char *)buffer,"+IPD,%d,%d:", linkId, len);
		}
		UART_TSPT_SendData(buffer, strlen(buffer), pdata + ATBM_EXTERN_HDR_LEN,len, NULL, 0);

	}
}
u16_t sort_enable = 0;
u16_t bit_mask = 0x7FF;

FLASH_FUNC void atbm_wifi_CWLAP_cb(struct atbmwifi_scan_result *scan_result)
{
	int i, j;
	int enc;
	int pairwise_cipher,group_cipher;
	char outbuf[100];
	int outIndex;

	if (sort_enable){
		for (j = 0; j > -127; j--)
		{
			for (i = 0; i < scan_result->len; i++)
			{
				if (scan_result->info[i].rssi == j)
				{
					if (0 == scan_result->info[i].encrypt)
					{
						enc = NEW_OPEN;
					}else if ((0 == scan_result->info[i].wpa) && (1 == scan_result->info[i].rsn))
					{
						enc = NEW_WPA2_PSK;
					}else if ((1 == scan_result->info[i].wpa) && (1 == scan_result->info[i].rsn))
					{
						enc = NEW_WPA_WPA2_PSK;
					}else if ((1 == scan_result->info[i].wpa) && (0 == scan_result->info[i].rsn))
					{
						enc = NEW_WPA_PSK;
					}else
					{
						enc = NEW_WEP;
					}
					if ((scan_result->info[i].pairwise_cipher & WPA_CIPHER_CCMP) && (scan_result->info[i].pairwise_cipher & WPA_CIPHER_TKIP))
					{
						pairwise_cipher = NEW_CIPHER_TKIP_CCMP;
					}else if (scan_result->info[i].pairwise_cipher & WPA_CIPHER_CCMP)
					{
						pairwise_cipher = NEW_CIPHER_CCMP;
					}else if (scan_result->info[i].pairwise_cipher & WPA_CIPHER_TKIP)
					{
						pairwise_cipher = NEW_CIPHER_TKIP;
					}else
					{
						pairwise_cipher = 0;
					}	
					
					if ((scan_result->info[i].group_cipher & WPA_CIPHER_CCMP) && (scan_result->info[i].group_cipher & WPA_CIPHER_TKIP))
					{
						group_cipher = NEW_CIPHER_TKIP_CCMP;
					}else if (scan_result->info[i].group_cipher & WPA_CIPHER_CCMP)
					{
						group_cipher = NEW_CIPHER_CCMP;
					}else if (scan_result->info[i].group_cipher & WPA_CIPHER_TKIP)
					{
						group_cipher = NEW_CIPHER_TKIP;
					}else
					{
						group_cipher = 0;
					}

					outIndex = 0;
					if(bit_mask & BIT(0))
					{
						outIndex += sprintf(&outbuf[outIndex], "%d", enc);
					}	
					if(bit_mask & BIT(1))
					{
						outIndex += sprintf(&outbuf[outIndex], ",\"%.*s\"", scan_result->info[i].ssidlen, scan_result->info[i].ssid);
					}		
					if(bit_mask & BIT(2))
					{
						outIndex += sprintf(&outbuf[outIndex], ",%d", scan_result->info[i].rssi);
					}		
					if(bit_mask & BIT(3))
					{
						outIndex += sprintf(&outbuf[outIndex], ",\"" MACSTR "\"", MAC2STR(scan_result->info[i].bssid));
					}
					if(bit_mask & BIT(4))
					{
						outIndex += sprintf(&outbuf[outIndex], ",%d", scan_result->info[i].channel);
					}
					if(bit_mask & BIT(5))
					{
						outIndex += sprintf(&outbuf[outIndex], ",0");
					}
					if(bit_mask & BIT(6))
					{
						outIndex += sprintf(&outbuf[outIndex], ",0");
					}
					if(bit_mask & BIT(7))
					{
						outIndex += sprintf(&outbuf[outIndex], ",%d", pairwise_cipher);
					}
					if(bit_mask & BIT(8))
					{
						outIndex += sprintf(&outbuf[outIndex], ",%d", group_cipher);
					}
					if(bit_mask & BIT(9))
					{
						outIndex += sprintf(&outbuf[outIndex], ",%d", ((scan_result->info[i].ht)?7:3));
					}
					if(bit_mask & BIT(10))
					{
						outIndex += sprintf(&outbuf[outIndex], ",0");
					}
					if (outbuf[0] == ',')
					{
						UART_SendString("+CWLAP:(%s)\n", &outbuf[1]);
					}else
					{
						UART_SendString("+CWLAP:(%s)\n", outbuf);
					}

				}
			}
		}
	}else{
		for (i =0; i < scan_result->len; i++)
		{
			if (0 == scan_result->info[i].encrypt)
			{
				enc = NEW_OPEN;
			}else if ((0 == scan_result->info[i].wpa) && (1 == scan_result->info[i].rsn))
			{
				enc = NEW_WPA2_PSK;
			}else if ((1 == scan_result->info[i].wpa) && (1 == scan_result->info[i].rsn))
			{
				enc = NEW_WPA_WPA2_PSK;
			}else if ((1 == scan_result->info[i].wpa) && (0 == scan_result->info[i].rsn))
			{
				enc = NEW_WPA_PSK;
			}else
			{
				enc = NEW_WEP;
			}
			if ((scan_result->info[i].pairwise_cipher & WPA_CIPHER_CCMP) && (scan_result->info[i].pairwise_cipher & WPA_CIPHER_TKIP))

			{
				pairwise_cipher = NEW_CIPHER_TKIP_CCMP;
			}else if (scan_result->info[i].pairwise_cipher & WPA_CIPHER_CCMP)
			{
				pairwise_cipher = NEW_CIPHER_CCMP;
			}else if (scan_result->info[i].pairwise_cipher & WPA_CIPHER_TKIP)
			{
				pairwise_cipher = NEW_CIPHER_TKIP;
			}else
			{
				pairwise_cipher = 0;
			}	
			
			if ((scan_result->info[i].group_cipher & WPA_CIPHER_CCMP) && (scan_result->info[i].group_cipher & WPA_CIPHER_TKIP))

			{
				group_cipher = NEW_CIPHER_TKIP_CCMP;
			}else if (scan_result->info[i].group_cipher & WPA_CIPHER_CCMP)
			{
				group_cipher = NEW_CIPHER_CCMP;
			}else if (scan_result->info[i].group_cipher & WPA_CIPHER_TKIP)
			{
				group_cipher = NEW_CIPHER_TKIP;
			}else
			{
				group_cipher = 0;
			}
			outIndex = 0;
			if(bit_mask & BIT(0))
			{
				outIndex += sprintf(&outbuf[outIndex], "%d", enc);
			}	
			if(bit_mask & BIT(1))
			{
				outIndex += sprintf(&outbuf[outIndex], ",\"%.*s\"", scan_result->info[i].ssidlen, scan_result->info[i].ssid);
			}		
			if(bit_mask & BIT(2))
			{
				outIndex += sprintf(&outbuf[outIndex], ",%d", scan_result->info[i].rssi);
			}		
			if(bit_mask & BIT(3))
			{
				outIndex += sprintf(&outbuf[outIndex], ",\"" MACSTR "\"", MAC2STR(scan_result->info[i].bssid));
			}
			if(bit_mask & BIT(4))
			{
				outIndex += sprintf(&outbuf[outIndex], ",%d", scan_result->info[i].channel);
			}
			if(bit_mask & BIT(5))
			{
				outIndex += sprintf(&outbuf[outIndex], ",0");
			}
			if(bit_mask & BIT(6))
			{
				outIndex += sprintf(&outbuf[outIndex], ",0");
			}
			if(bit_mask & BIT(7))
			{
				outIndex += sprintf(&outbuf[outIndex], ",%d", pairwise_cipher);
			}
			if(bit_mask & BIT(8))
			{
				outIndex += sprintf(&outbuf[outIndex], ",%d", group_cipher);
			}
			if(bit_mask & BIT(9))
			{
				outIndex += sprintf(&outbuf[outIndex], ",%d", ((scan_result->info[i].ht)?7:3));
			}
			if(bit_mask & BIT(10))
			{
				outIndex += sprintf(&outbuf[outIndex], ",0");
			}
			if (outbuf[0] == ',')
			{
				UART_SendString("+CWLAP:(%s)\n", &outbuf[1]);
			}else
			{
				UART_SendString("+CWLAP:(%s)\n", outbuf);
			}
		}
	}
}

FLASH_FUNC void AT_CWLAP(char *pLine)
{	
	uint32 tmpdata = 0;
	char * str;
	u8 *ssid = 0;
	u8 ssid_len = 0;
	u8 bssid[6] = {0};
	int channel = 0xff;
	u32 minChannelTime = 0;
	u32 maxChannelTime = 0;
	u32 scan_type = 0;

	
	str = CmdLine_GetToken_String(&pLine);
	tmpdata = strlen(str);
	if (tmpdata != 0)
	{
		if((tmpdata > 32)){
			wifi_printk(WIFI_ATCMD,"ssid len error\n");
			UART_SendString("\nERROR\n");
			return -1;
		}
		ssid = (u8 *)str;
		ssid_len = tmpdata;

		str = CmdLine_GetToken_String(&pLine);
		if (strlen(str) > 0)
		{
			if (str2mac(str, bssid) != 0)
			{
				wifi_printk(WIFI_ATCMD,"mac addr error\n");
				UART_SendString("\nERROR\n");
				return -1;
			}

			if (CmdLine_GetInteger(&pLine, &channel) == 0)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}
			if(channel > 14)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}
			if (CmdLine_GetInteger(&pLine, &scan_type) == 0)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}
			if (CmdLine_GetInteger(&pLine, &minChannelTime) == 0)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}	
			if (minChannelTime > 1500)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}
			if (minChannelTime < 35)
			{
				minChannelTime = 35;
			}
			if (CmdLine_GetInteger(&pLine, &maxChannelTime) == 0)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}			
			if (maxChannelTime > 1500)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}
			if (maxChannelTime < 35)
			{
				maxChannelTime = 120;
			}
			
			if (minChannelTime >= maxChannelTime)
			{
				UART_SendString("\nERROR\n");
				return -1;
			}
		}
	}
	atbmwifi_scan_printf(0);
	do{
		atbm_wifi_scan_config(ssid, ssid_len, channel, minChannelTime, maxChannelTime);
		if(atbm_wifi_scan() == 0)
		{
			hal_sleep(100);
			while(atbm_wifi_scan_is_done() == -1){
				//iot_printf("wait scan done1\n");
				hal_sleep(500);
			}
			atbm_wifi_process_scan_result(atbm_wifi_CWLAP_cb);
			break;
		}else
		{
			hal_sleep(1000);
		}
	}while(1);
	UART_SendString("\nOK\n");
}
extern void atbmwifi_ieee80211_connection_loss(void *priv);
extern 	int g_wifi_status;

FLASH_FUNC void AT_CWQAP(char *Args)
{	
	UN_USED_PARAMS(*Args);
	atbm_wifi_disconnect_call_task();
	UART_SendString("WIFI DISCONNECT\n");
	UART_SendString("\nOK\n");
}
FLASH_FUNC int do_WifiConfig_Auto_CWJAP(char *pLine)
{
	uint32 tmpdata = 0;
	char * str;
	u8 password_len = 0;
	u8 *password = 0;
	u8 *ssid = 0;
	u8 ssid_len = 0;
	u8 bssid[6] = {0};
	
	//Console_SetPolling(1);
	pLine = CmdLine_SkipSpace(pLine);

	str = CmdLine_GetToken_String(&pLine);
	tmpdata = strlen(str);
	if((tmpdata <1)||(tmpdata > 32)){
		wifi_printk(WIFI_ATCMD,"ssid len error\n");
		return -1;
	}
	ssid = (u8 *)str;
	ssid_len = tmpdata;
	//wifi_printk(WIFI_ATCMD,"ssid_len %d %s\n",ssid_len,ssid );

	pLine = CmdLine_SkipSpace(pLine);
	str = CmdLine_GetToken_String(&pLine);
	tmpdata = strlen(str);
	if((tmpdata > 64)){
		wifi_printk(WIFI_ATCMD,"password len error\n");
		return -1;
	}
	password = (u8 *)str;
	password_len = tmpdata;

	pLine = CmdLine_SkipSpace(pLine);
	str = CmdLine_GetToken_String(&pLine);
	if (strlen(str) > 0)
	{
		if (str2mac(str, bssid) != 0)
		{
			wifi_printk(WIFI_ATCMD,"mac addr error\n");
			return -1;
		}
	}
	//iot_printf("ssid=%s,ssidlen=%d,password=%s,password_len=%d\n", ssid, ssid_len, password, password_len);
	atbm_wifi_set_config(ssid, ssid_len, password, password_len, KEY_WPA2, 0, bssid);
	return 0;
}
FLASH_FUNC void AT_CWJAP(char *pLine)
{	
	int timeout = 1500;
	int wifi_connected = 0;
	
	if(!atbm_wifi_is_enabled()){
		UART_SendString("\nERROR\n");
		return;
	}

	if(!atbm_wifi_is_iftype_station()){
		UART_SendString("\nERROR\n");
		return;
	}	
	if (do_WifiConfig_Auto_CWJAP(pLine) < 0)
	{
		UART_SendString("\nERROR\n");
		return;
	}
	
	atbm_wifi_disconnect_call_task();
	UART_SendString("WIFI DISCONNECT\n");
	atbm_wifi_connect_ap_autoMgmt();
	//save to flash
	iot_boot_volatile_save_flag.valid_wifi_param = BOOT_VALID_FLAG;
	atbmwifi_flash_param_wificonfig_change();

	while(timeout != 0)
	{
		if (atbm_wifi_is_connect_ok())
		{
			if (wifi_connected == 0)
			{
				wifi_connected = 1;
				UART_SendString("WIFI CONNECTED\n");
			}
			if (atbm_wifi_is_get_ipaddr_ok())
			{
				UART_SendString("WIFI GOT IP\n");
				break;
			}
		}
		
		timeout--;
		hal_sleep(10);
	}

	if (timeout == 0)
	{
		UART_SendString("\n+CWJAP:1\nFAIL\n");
	}else
	{
		UART_SendString("\nOK\n");
	}
}

FLASH_FUNC void AT_CWJAP_CUR(char *pLine)
{	
	int timeout = 1500;
	int wifi_connected = 0;
	
	if(!atbm_wifi_is_enabled()){
		UART_SendString("\nERROR\n");
		return;
	}

	if(!atbm_wifi_is_iftype_station()){
		UART_SendString("\nERROR\n");
		return;
	}	
	if (do_WifiConfig_Auto_CWJAP(pLine) < 0)
	{
		UART_SendString("\nERROR\n");
		return;
	}
	
	iot_boot_volatile_save_flag.valid_wifi_param = 0;
	
	atbm_wifi_disconnect_call_task();
	UART_SendString("WIFI DISCONNECT\n");
	atbm_wifi_connect_ap_autoMgmt();

	while(timeout != 0)
	{
		if (atbm_wifi_is_connect_ok())
		{
			if (wifi_connected == 0)
			{
				wifi_connected = 1;
				UART_SendString("WIFI CONNECTED\n");
			}
			if (atbm_wifi_is_get_ipaddr_ok())
			{
				UART_SendString("WIFI GOT IP\n");
				break;
			}
		}
		
		timeout--;
		hal_sleep(10);
	}


	if (timeout == 0)
	{
		UART_SendString("\n+CWJAP_CUR:1\nFAIL\n");
	}else
	{
		UART_SendString("\nOK\n");
	}
}
FLASH_FUNC void AT_CWJAP_CUR_SHOW(char *pLine)
{	
	u8 mac_addr[6] ={0};
	u8 ssid[32] ={0};
	int ssid_len;
	UN_USED_PARAMS(*pLine);
	atbm_wifi_get_mac_addr(mac_addr);
	if(atbm_wifi_is_iftype_station()){
		if(atbm_wifi_is_connect_ok()){
			atbm_wifi_get_connected_ssid(ssid, &ssid_len);
			atbm_wifi_get_connected_destAddr(mac_addr);
			UART_SendString("+CWJAP_CUR:\"%.*s\",\"" MACSTR "\",%d,%d,0\n\nOK\n", ssid_len, ssid, MAC2STR(mac_addr), atbm_wifi_get_channel(), atbm_wifi_get_rssi());
		}else
		{
			UART_SendString("No AP\n\nOK\n");
		}	
	}else
	{
		UART_SendString("AP MODE\n\nOK\n");
	}
}


FLASH_FUNC void AT_CWSTARTSMART(char *pLine)
{	
	uint32 config_type = NEW_AIRKISS;		
	u8 password_len = 0;
	u8 *password = 0;
	u8 *ssid = 0;
	u8 ssid_len = 0;
	
	if (CmdLine_GetInteger(&pLine, &config_type))
	{			
		uint32 tmpdata = 0;
		char * str;
		
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		if((tmpdata <1)||(tmpdata > 32)){
			ssid = NULL;
			ssid_len = 0;
		}else
		{
			ssid = (u8 *)str;
			ssid_len = tmpdata;
		}
		
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		if((tmpdata > 64) || (tmpdata < 8)){
			password = NULL;
			password_len = 0;
		}else
		{
			password = (u8 *)str;
			password_len = tmpdata;
		}
	}else
	{
		config_type = NEW_AIRKISS;
	}

	if (config_type == NEW_WEB_CONFIG)
	{
		if (ssid_len == 0 || password_len == 0)
		{
			ssid = (u8 *)APTOUCH_AP_SSID;
			ssid_len = strlen((char *)APTOUCH_AP_SSID);
			password = "12345678";
			password_len = 8;
		}
		
		iot_boot_volatile_save_flag.valid_wifi_param = 0;
	
		if(atbm_wifi_is_iftype_ap() == 1){
			atbm_wifi_stopap_call_task();
			atbm_wifi_set_config(ssid, ssid_len, password, password_len, KEY_WPA2, 0, 0);
			atbm_wifi_startap_call_task();
		}else{
			atbm_wifi_set_config(ssid, ssid_len, password, password_len, KEY_WPA2, 0, 0);
			atbm_wifi_change_wifimode(1);
		}	
		web_server_init();
		
		UART_SendString("\nOK\n");
	}else if (config_type == NEW_AP_TOUCH)
	{
		int ret;
		ret = atbm_wifi_ap_touch_start(AP_TOUCH_TYPE_NO_NOTIFY);
		
		if(ret == 0)
		{
			UART_SendString("\nOK\n");
		}else
		{
			UART_SendString("\nERROR\n");
		}
	}else if (config_type == NEW_AP_TOUCH_NOTIFY)
	{
		int ret;
		ret = atbm_wifi_ap_touch_start(AP_TOUCH_TYPE_AP_NOTIFY);
		if(ret == 0)
		{
			UART_SendString("\nOK\n");
		}else
		{
			UART_SendString("\nERROR\n");
		}
	}else
	{	
		#if SMARTCONFIG_SUPPORT
		if (AT_SmartStart_Proc(pLine) == 0)
			UART_SendString("\nOK\n");
		else
		#endif
			UART_SendString("\nERROR\n");
	}

}
FLASH_FUNC void AT_CWSTOPSMART(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
	AT_SmartStop_Proc(pLine);
	UART_SendString("\nOK\n");
}
FLASH_FUNC void AT_GMR(char *pLine)
{	
	//AT_GetSysStatus(pLine);
	UART_SendString("AT version:1.0.0.0("__DATE__ " " __TIME__ ")\n" "SDK version:%s\ncompile time:"__DATE__ " " __TIME__ " MFVER:V%s\n""OK\n",IOT_SDK_VER,IOT_SDK_VER);
}
FLASH_FUNC void AT_CWJAP_STATUS(char *pLine)
{	
	u8 mac_addr[6] ={0};
	u8 ssid[32] ={0};
	int ssid_len;
	UN_USED_PARAMS(*pLine);
	atbm_wifi_get_mac_addr(mac_addr);
	if(atbm_wifi_is_iftype_station()){
		if(atbm_wifi_is_connect_ok()){
			atbm_wifi_get_connected_ssid(ssid, &ssid_len);
			atbm_wifi_get_connected_destAddr(mac_addr);
			UART_SendString("+CWJAP:\"%.*s\",\"" MACSTR "\",%d,%d,0\n\nOK\n", ssid_len, ssid, MAC2STR(mac_addr), atbm_wifi_get_channel(), atbm_wifi_get_rssi());
		}else
		{
			UART_SendString("No AP\n\nOK\n");
		}	
	}else
	{
		UART_SendString("AP MODE\n\nOK\n");
	}
}
FLASH_FUNC void AT_CIFSR(char *pLine)
{	
	u8 mac_addr[6] ={0};
	atbm_wifi_get_mac_addr(mac_addr);
    

    
#if LWIP_IPV4 && LWIP_IPV6       
          	if(!atbm_wifi_is_iftype_station()){
		UART_SendString("+CIFSR:APIP,\"%s\"\n+CIFSR:APMAC,\"" MACSTR "\"\n\nOK\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.u_addr.ip4.addr), MAC2STR(mac_addr));
	}else
	{
		UART_SendString("+CIFSR:STAIP,\"%s\"\n+CIFSR:STAMAC,\"" MACSTR "\"\n\nOK\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.u_addr.ip4.addr), MAC2STR(mac_addr));
	}
	#else
           	if(!atbm_wifi_is_iftype_station()){
		UART_SendString("+CIFSR:APIP,\"%s\"\n+CIFSR:APMAC,\"" MACSTR "\"\n\nOK\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr), MAC2STR(mac_addr));
	}else
	{
		UART_SendString("+CIFSR:STAIP,\"%s\"\n+CIFSR:STAMAC,\"" MACSTR "\"\n\nOK\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr), MAC2STR(mac_addr));
	}
	#endif


    

}
FLASH_FUNC void AT_CIPSSLSIZE(char *pLine)
{	
	CmdLine_GetInteger(&pLine, &g_TSPT_RxBufSize);
	UART_SendString("\nOK\n");
}
FLASH_FUNC void AT_CIPSTART(char *pLine)
{
	char *temp;
	char *str;
	u8_t len;
	enum atbmconn_type linkType = ATBMCONN_INVALID;
	char ipTemp[128];
	u32_t re_port, lo_port;
	u32_t ip = 0;
	u32_t linkID;
	int ret = 0;
	struct atbmconn *atbmconn;

	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if(!atbm_wifi_is_connect_ok())
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (!atbm_wifi_wait_get_ipaddr_ok())
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if ((pLine[0] == '"') && SOCKETMUX_flag)
	{
		UART_TSPT_SendStr("\nMUX=1\n\nERROR\n");
		return;
	}
	
	if ((pLine[0] != '"') && (!SOCKETMUX_flag))
	{
		UART_TSPT_SendStr("\nMUX=0\n\nERROR\n");
		return;
	}
	
	if (CIP_MODE_NORMAL != g_atPassthroughMode)
	{
		int j,linkCnt = 0;
		for(j=0; j<ATBM_CONN_MAX_CNT; j++){
			if(atbmLinkId[j] != NULL && atbmLinkId[j]->type != ATBMCONN_INVALID){
				linkCnt++;
			}
		}
		if (linkCnt > 0)
		{
			UART_TSPT_SendStr("\nCIPMODE=1\n\nERROR\n");
			return;
		}
		
	}
	//如果是多连接就进行ID号解析，单连接默认为0
	if(SOCKETMUX_flag){
	  //获取ID
		if (CmdLine_GetInteger(&pLine, &linkID) == FALSE){
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
	}else{
		linkID = 0;
	}

	if(linkID >= ATBM_CONN_MAX_CNT){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	temp	= CmdLine_GetToken_String(&pLine); 		   //获取连接类型
	str = CmdLine_GetToken_String(&pLine);			   //获取远端IP地址
	if(!CmdLine_GetInteger(&pLine,&re_port))	   //获取远端端口号
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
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
		CmdLine_GetInteger(&pLine,&lo_port);			  //获取本地端口号
	}else if(memcmp("SSL",temp,strlen("SSL")) == 0){
	  	linkType = ATBMCONN_SSL;
	}else{
		UART_SendString("\nERROR\n");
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
			ret = -1;
			atbmconn = atbmconn_connect(ip, re_port, linkID, &ret);
			if(atbmconn == NULL){
				if (ret != -2)
				{
					UART_SendString("\nERROR\n\n%d,CLOSED\n", linkID);	
				}
				return;
			}
			atbmconn_regist_recv_cb(atbmconn, at_TcpUdpClient_recv_cb);
			if (stTcp_recv_buf.recvMode)
			{
				hal_wait_for_mutex(&stTcp_recv_buf.recv_buf_mutex, HAL_SUSPEND);
				stTcp_recv_buf.putLen[linkID] = 0;
				hal_release_mutex(&stTcp_recv_buf.recv_buf_mutex);
			}
			ret = 0;
			break;
		case ATBMCONN_UDP:
			atbmconn = atbmconn_create_server(ATBMCONN_UDP, lo_port, linkID, ip, re_port);
			if(atbmconn == NULL){
				UART_SendString("\nERROR\n\n%d,CLOSED\n", linkID);	
				return;
			}
			atbmconn_regist_recv_cb(atbmconn, at_TcpUdpClient_recv_cb);
			ret = 0;
			break;
		case ATBMCONN_SSL:	
#ifdef AT_SSLCONN			
			if (atbmLinkId[linkID] != NULL && atbmLinkId[linkID]->type != ATBMCONN_INVALID)
			{
				UART_TSPT_SendStr("\nALREADY CONNECTED\n\nERROR\n");
				return;
			}
			memset(cli_connect.svr_info.Host, 0 ,strlen(cli_connect.svr_info.Host));
			memset(cli_connect.svr_info.Port, 0 ,strlen(cli_connect.svr_info.Port));
			strncpy(cli_connect.svr_info.Host, ipTemp, (strlen(ipTemp) > sizeof(cli_connect.svr_info.Host)?(sizeof(cli_connect.svr_info.Host)-1):strlen(ipTemp)));
			sprintf(cli_connect.svr_info.Port, "%d", re_port);
			//iot_printf("addr = %s,port = %s\n", cli_connect.svr_info.Host, cli_connect.svr_info.Port);
			cli_connect.linkID = linkID;
			ret = atbm_mbedtls_connect_thread_create(&cli_connect);
			if (ret == 0)
			{
				int retry_cnt = 2000;
				ret = -1;
				while((atbmLinkId[linkID] == NULL) || (atbmLinkId[linkID]->type != ATBMCONN_SSL))
				{
					if (0 >= atbm_ssl_connect_on)
						break;
					hal_sleep(10);
					if(--retry_cnt == 0)
						break;
				}
				if (atbmLinkId[linkID] != NULL && (ATBMCONN_SSL == atbmLinkId[linkID]->type))
					ret = 0;
			}	
#endif
			break;
		default:
			ret = -1;
			break;
	}
	if (ret == -1)
	{
		UART_SendString("\nERROR\n\n%d,CLOSED\n", linkID);	
	}else
	{
		UART_SendString("%d,CONNECT\n\nOK\n", linkID);
	}
	
	Console_SetPolling(0);
}

FLASH_FUNC void AT_CIPMUX(char *pLine)
{	
	u32_t flag;
	
	if (!CmdLine_GetInteger(&pLine, &flag))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if(flag == 0)
	{
		SOCKETMUX_flag = FALSE;
	}
	else if(flag == 1)
	{
		if (CIP_MODE_NORMAL != g_atPassthroughMode)
		{
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		SOCKETMUX_flag = TRUE;
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	UART_SendString("\nOK\n");
}

FLASH_FUNC void AT_CIPMUX_SHOW(char *Args)
{	
	u32_t flag;
	UN_USED_PARAMS(*Args);
	
	if(FALSE == SOCKETMUX_flag)
	{
		flag = 0;
	}
	else
	{
		flag = 1;
	}

	UART_SendString("\n+CIPMUX:%d\nOK\n", flag);
}

FLASH_FUNC void AT_CIPCLOSE(char *pLine)
{	
	u32_t linkID;
	int i;
	char *strNext;

	strNext = CmdLine_SkipSpace(pLine);
	if (strlen(strNext) > 0)
	{
		if (0 == SOCKETMUX_flag)
		{
			UART_SendString("\nMUX=0\n\nERROR\n");
			return;
		}
	}else
	{
		if (SOCKETMUX_flag)
		{
			UART_SendString("\nMUX=1\n\nERROR\n");
			return;
		}
	}
	if(SOCKETMUX_flag){
	   if (!CmdLine_GetInteger(&pLine, &linkID))
	   {
		   UART_TSPT_SendStr("\nERROR\n");
		   return;
	   }
	}else{
	   linkID = 0;
	}

	if(linkID > ATBM_CONN_MAX_CNT){
	   UART_SendString("\nERROR\n");
	   return;
	}
	
	if(linkID == ATBM_CONN_MAX_CNT){
		int Printflag = 1;
		for(i=0; i<ATBM_CONN_MAX_CNT; i++){
			if (NULL != atbmLinkId[i] && atbmLinkId[i]->type != ATBMCONN_INVALID)
			{
				Printflag = 0;
			}
	   		if ((atbmLinkId[i] != NULL) && (ATBMCONN_SSL == atbmLinkId[i]->type ))
			{
#ifdef AT_SSLCONN
				atbm_mbedtls_client_disconnect_pre(&cli_connect);
				atbm_mbedtls_wait_thread_exit();
#endif
			}else
			{
				atbmconn_disconnect_pre(NULL, i);
				atbmconn_wait_recv_thread_exit();
			}
		}
		if (Printflag)
		{
			UART_SendString("\nUNLINK\n\nOK\n");
			return;
		}
		
	}else{
		if (NULL == atbmLinkId[linkID] || atbmLinkId[linkID]->type == ATBMCONN_INVALID)
		{
			UART_SendString("\nUNLINK\n\nOK\n");
			return;
		}

		if ((atbmLinkId[linkID] != NULL) && (ATBMCONN_SSL == atbmLinkId[linkID]->type ))
		{
#ifdef AT_SSLCONN
			atbm_mbedtls_client_disconnect_pre(&cli_connect);
			atbm_mbedtls_wait_thread_exit();
#endif
		}else
		{		
			atbmconn_disconnect_pre(NULL, linkID);
			atbmconn_wait_recv_thread_exit();
		}
	}
	
	UART_SendString("\nOK\n");
}

int cout1,cont2,coun3,coun4;
FLASH_FUNC void AT_CIPSEND(char *pLine)
{	
	int sendID = -1;
	int ret = -1;
	u32_t sendLen = 0;
	u8 *Uart_TSPT_RxStr;
	int rxTrueLen;
	int offset;
	int sndLen;
	int retryCount =20;
	char Ch;

	if (g_TSPT_RxBufSize < 2)
	{
		UART_SendString("\nERROR\n");
		return;
	}

	{
		if (CIP_MODE_NORMAL != g_atPassthroughMode)
		{
			int j;
			sendLen = TSPT_RX_BUF_SIZE;
			g_TSPT_RxBufSize = TSPT_RX_BUF_SIZE;

			for(j=0; j<ATBM_CONN_MAX_CNT; j++){
				if(atbmLinkId[j] != NULL && atbmLinkId[j]->type != ATBMCONN_INVALID){
					sendID = j;
					break;
				}
			}
			if (j == ATBM_CONN_MAX_CNT)
			{
				UART_SendString("\nERROR\n");
				return;
			}
		}else
		{		
			if(SOCKETMUX_flag){
				if (CmdLine_GetInteger(&pLine, (u32 *)&sendID) == FALSE)
				{
					UART_SendString("\nERROR\n");
					return; 		
				}
			}else{
				sendID = 0;
			}
			if (CmdLine_GetInteger(&pLine, &sendLen) == FALSE)
			{
				UART_SendString("\nERROR\n");
				return; 		
			}
		}			

		if(NULL == atbmconn_link_status(sendID)){
			UART_SendString("\nERROR\n");
			return;			
		}
		if(atbmLinkId[sendID] == NULL || atbmLinkId[sendID]->type == ATBMCONN_INVALID)
		{
			UART_SendString("\nERROR\n");
			return;
		}
		if((sendLen == 0) || (sendLen > g_TSPT_RxBufSize)){
			UART_SendString("\nERROR\n");
			return;
		}

		Uart_TSPT_RxStr = (u8 *)malloc(g_TSPT_RxBufSize);
		if (Uart_TSPT_RxStr == NULL)
		{
			UART_SendString("\nMALLOC ERROR\n");
			return;
		}
		UART_SendString("\nOK\n");
#ifdef  CONFIG_UART_CMD_USE_DMA
		hal_uart_dma_clear_fifo();
#endif
		//memset(Uart_TSPT_RxStr, 0, g_TSPT_RxBufSize);
		//clear uart rx buffer
		Command_ClearRxFifo();
		if (CIP_MODE_PASSTHROUGH_PRE == g_atPassthroughMode){
			g_atPassthroughMode = CIP_MODE_PASSTHROUGH;
			atbmconn_through_mode_set(1);
		}

		UART_TSPT_SendStr(">");
		do{
			cout1++;
			CMD_UART_INTR_En(1);
			if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
			{
				rxTrueLen = UART_TSPT_NetData_GetLine_PassThough(Uart_TSPT_RxStr, sendLen, 2);
				if (rxTrueLen == 0)
				{
					//if ((cout1 & 511) == 0)
					//{
					//	iot_printf("recv 0 byte\n");
					//}
					continue;
				}
				//iot_printf("Recv %d bytes\n", rxTrueLen);
				if (rxTrueLen == 3 && Uart_TSPT_RxStr[0] == '+' &&  Uart_TSPT_RxStr[1] == '+' && Uart_TSPT_RxStr[2] == '+' )
				{
					ret = 0xf5;
					break;
				}
			}else
			{		
				//rxTrueLen = UART_TSPT_NetData_GetLine_Ex(Uart_TSPT_RxStr, sendLen, 5000);
#ifdef  CONFIG_UART_CMD_USE_DMA
				rxTrueLen = UART_TSPT_NetData_GetLine_Dma(Uart_TSPT_RxStr, sendLen, 5000);
#else
				rxTrueLen = UART_TSPT_NetData_GetLine_Ex(Uart_TSPT_RxStr, sendLen, 5000);
#endif
				//clear uart rx buffer
				if (Command_ReadRxFifo(&Ch))
				{	
					UART_TSPT_SendStr("\nbusy...\n");					
					Command_ClearRxFifo();
				}
				UART_SendString("\nRecv %d bytes\n", rxTrueLen);
			}
			cont2++;
			retryCount =  3;
			if (rxTrueLen != 0)
			{
retry:
				coun3++;
				ret = -1;
				if (atbmLinkId[sendID] != NULL && atbmLinkId[sendID]->type == ATBMCONN_SSL)
				{
					offset = 0;
					uint32 start = HAL_TIME_US();
					uint32 end;
#ifdef AT_SSLCONN
					do{
						coun4++;
						sndLen = ((rxTrueLen - offset) > 2048)?2048:(rxTrueLen - offset);
						ret = atbm_mbedtls_select_write(&cli_connect, Uart_TSPT_RxStr + offset, sndLen);			
						if (ret < 0){
							iot_printf("\n===>atbmconn_send %d ERROR\n", ret);
							break;
						}
						else if(ret == 0){
							iot_printf("\n===>atbmconn_send %d cntretry\n", sndLen);
							hal_sleep(10);
							end = HAL_TIME_US();
							if (((int)end - (int)start) > 10000000/*10s*/)
							{ 
								iot_printf("\n===>atbmconn_send %d cntretry ERROR\n", ret);
								ret = -1;
								break;
							}
						}
						offset += ret;
					}while(offset < rxTrueLen);
#endif
				}else if(atbmLinkId[sendID] != NULL && atbmLinkId[sendID]->type != ATBMCONN_INVALID)
				{
					offset = 0;
					uint32 start = HAL_TIME_US();
					uint32 end;
					do{
						sndLen = ((rxTrueLen - offset) > 2048)?2048:(rxTrueLen - offset);
						ret = atbmconn_select_send(sendID, Uart_TSPT_RxStr + offset, sndLen);						
						if (ret < 0){
							iot_printf("\n===>atbmconn_send %d ERROR\n", ret);
							break;
						}
						else if(ret == 0){
							iot_printf("\n===>atbmconn_send %d cntretry\n", sndLen);
							hal_sleep(10);
							end = HAL_TIME_US();
							if (((int)end - (int)start) > 10000000/*10s*/)
							{ 
								iot_printf("\n===>atbmconn_send %d cntretry ERROR\n", ret);
								ret = -1;
								break;
							}
						}
						offset += ret;
					}while(offset < rxTrueLen);
				}
				if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
				{
					if (ret <= 0)
					{
						retryCount--;
						if (retryCount > 0)
						{				
							hal_sleep(50);
							iot_printf("send data failed+++\n");
							goto retry;
						}else
						{
#ifdef AT_SSLCONN
							if ((atbmLinkId[sendID] != NULL) && (ATBMCONN_SSL == atbmLinkId[sendID]->type ))
							{
								atbm_mbedtls_client_flush(&cli_connect);
							}
#endif  //AT_SSLCONN
						}
					}
				}//else
				//{
				//	iot_printf("send data  offset=%d,sndlen=%d,rxLen=%d,ret=%d\n",offset, sndLen, rxTrueLen, ret);
				//}
			}else
			{
				ret = -1;
			}
		}while(CIP_MODE_PASSTHROUGH == g_atPassthroughMode);
		
		if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode){
			g_atPassthroughMode = CIP_MODE_PASSTHROUGH_PRE;
			atbmconn_through_mode_set(0);
		}
		
		free(Uart_TSPT_RxStr);
	}
	if (ret == -1)
		UART_TSPT_SendStr("\nERROR\n");
	else if (ret == 0xf5)
		UART_TSPT_SendStr("\nOK\n");
	else
		UART_TSPT_SendStr("\nSEND OK\n");
}
FLASH_FUNC void AT_ATTEST(char *Args)
{	
	UN_USED_PARAMS(*Args);
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_ATE0(char *Args)
{	
	UN_USED_PARAMS(*Args);
	Uart_TSPT_Echo_flag = 0;
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_ATE1(char *Args)
{	
	UN_USED_PARAMS(*Args);
	Uart_TSPT_Echo_flag = 1;
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_RESET(char *Args)
{	
	UN_USED_PARAMS(*Args);
	system_reboot();
	//UART_SendString("\nOK\n");
}


FLASH_FUNC void AT_SPI_RESET(char *pLine)
{	
#ifdef CONFIG_SPI_SLAVE_FUNC
	HiSpi_resetRxTxFifo();
#endif
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPSTATUS(char *Args)
{	
	int stat = 5;
	int i;
	char *buffer;
	int offset = 0;
	char *type;
	UN_USED_PARAMS(*Args);
	if (atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok())
	{
		stat = 2;
	}else
	{
		UART_TSPT_SendStr("STATUS:5\nOK\n");
		return;
	}
	
	for (i	= 0; i < ATBM_CONN_MAX_CNT;i++)
	{
		if (atbmLinkId[i] != NULL)
		{
			stat = 4;
			if (atbmLinkId[i]->type != ATBMCONN_INVALID)
			{			
				stat = 3;
				break;
			}
		}
	}
	
	UART_SendString("STATUS:%d\n", stat);
	if (i != ATBM_CONN_MAX_CNT)
	{
		buffer=(char*)malloc(1024);
		if (buffer != NULL){	
			for (i	= 0; i < ATBM_CONN_MAX_CNT;i++)
			{
				if ((atbmLinkId[i] != NULL) && atbmLinkId[i]->type != ATBMCONN_INVALID)
				{
					type = (atbmLinkId[i]->type == ATBMCONN_SSL)?"SSL":((atbmLinkId[i]->type == ATBMCONN_TCP)?"TCP":"UDP");
					offset += sprintf((char *)buffer + offset, "+CIPSTATUS:%d,\"%s\",\"%d.%d.%d.%d\",%d,%d,%d\n", i, type, ip4_addr1(&atbmLinkId[i]->remote_ip),
						ip4_addr2(&atbmLinkId[i]->remote_ip),
						ip4_addr3(&atbmLinkId[i]->remote_ip), ip4_addr4(&atbmLinkId[i]->remote_ip),
						atbmLinkId[i]->remote_port, atbmLinkId[i]->local_port, atbmLinkId[i]->client_server_flag);
				}
			}
			if (offset != 0)
				UART_DIRECT_Sendbuff(buffer, offset);
			free(buffer);
		}
	}
	UART_TSPT_SendStr("\nOK\n");
}

FLASH_FUNC void AT_CIPSTA_CUR(char *pLine)
{	
	int ret = 0;
	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	ret =parse_8266_ip_cmd(pLine);
	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = 0;
		wifi_set_ip_params(NL80211_IFTYPE_STATION,  FLASH_UNSAVA_FLAG);
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}
FLASH_FUNC void AT_CIPSTA_DEF(char *pLine)
{	
	int ret = 0;
	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	ret =parse_8266_ip_cmd(pLine);
	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = BOOT_VALID_FLAG;
		wifi_set_ip_params(NL80211_IFTYPE_STATION,  FLASH_SAVA_FLAG);
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}
FLASH_FUNC void AT_CIPAP_CUR(char *pLine)
{	
	int ret = 0;
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	ret =parse_8266_ip_cmd(pLine);
	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_AP_tcpip_param = 0;
		wifi_set_ip_params(NL80211_IFTYPE_AP,  FLASH_UNSAVA_FLAG);
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}
FLASH_FUNC void AT_CIPAP_DEF(char *pLine)
{	
	int ret = 0;
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	ret =parse_8266_ip_cmd(pLine);
	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_AP_tcpip_param = BOOT_VALID_FLAG;
		wifi_set_ip_params(NL80211_IFTYPE_AP,  FLASH_SAVA_FLAG);
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}
FLASH_FUNC void AT_CIPSTA_CUR_SHOW(char *pLine)
{	
	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

#if LWIP_IPV4 && LWIP_IPV6       
       UART_SendString("+CIPSTA_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.u_addr.ip4.addr));
	#else
       UART_SendString("+CIPSTA_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr));
	#endif


	//UART_SendString("+CIPSTA_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr));	
	UART_SendString("+CIPSTA_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->gw.addr));
	UART_SendString("+CIPSTA_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->netmask.addr));
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPSTA_DEF_SHOW(char *pLine)
{	
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;
	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	UART_SendString("+CIPSTA_DEF:\"%s\"\n", inet_ntoa(*(struct in_addr*)&flash_volatile_data->STA_tcpip_param.static_ipaddr[0]));	
	UART_SendString("+CIPSTA_DEF:\"%s\"\n", inet_ntoa(*(struct in_addr*)&flash_volatile_data->STA_tcpip_param.static_gwaddr[0]));
	UART_SendString("+CIPSTA_DEF:\"%s\"\n", inet_ntoa(*(struct in_addr*)&flash_volatile_data->STA_tcpip_param.static_ipmask[0]));
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPAP_CUR_SHOW(char *pLine)
{		
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	#if LWIP_IPV4 && LWIP_IPV6       
       UART_SendString("+CIPAP_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.u_addr.ip4.addr));	;
	#else
       UART_SendString("+CIPAP_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr));	
	#endif
	//UART_SendString("+CIPAP_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr));	
	UART_SendString("+CIPAP_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->gw.addr));
	UART_SendString("+CIPAP_CUR:\"%s\"\n", inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->netmask.addr));
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPAP_DEF_SHOW(char *pLine)
{	
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	UART_SendString("+CIPAP_DEF:\"%s\"\n", inet_ntoa(*(struct in_addr*)&flash_volatile_data->AP_tcpip_param.static_ipaddr[0]));	
	UART_SendString("+CIPAP_DEF:\"%s\"\n", inet_ntoa(*(struct in_addr*)&flash_volatile_data->AP_tcpip_param.static_gwaddr[0]));
	UART_SendString("+CIPAP_DEF:\"%s\"\n", inet_ntoa(*(struct in_addr*)&flash_volatile_data->AP_tcpip_param.static_ipmask[0]));
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CWDHCP_CUR(char *pLine)
{
	int mode = 0;
	int enable = 0;
	if (CmdLine_GetInteger(&pLine, &mode) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (CmdLine_GetInteger(&pLine, &enable) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
		
	if (mode == 0)//ap
	{
		if(atbm_wifi_is_iftype_station()) {
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		
		iot_boot_volatile_save_flag.valid_AP_tcpip_param = 0;
		if(enable)	{	
			atbm_wifi_start_dhcp_server();
		}else{
			atbm_wifi_stop_dhcp_server();
		}
	}else if(mode == 1){//sta
		if(atbm_wifi_is_iftype_ap()) {
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = 0;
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
		
	}else {
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	UART_TSPT_SendStr("\nOK\n");
}

FLASH_FUNC void AT_CWDHCP_DEF(char *pLine)
{
	int mode = 0;
	int enable = 0;
	if (CmdLine_GetInteger(&pLine, &mode) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (CmdLine_GetInteger(&pLine, &enable) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	if (mode == 0)//ap
	{
		if(atbm_wifi_is_iftype_station()) {
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		
		iot_boot_volatile_save_flag.valid_AP_tcpip_param = BOOT_VALID_FLAG;
		if(enable)	{	
			atbm_wifi_start_dhcp_server();
		}else{
			atbm_wifi_stop_dhcp_server();
		}
	}else if(mode == 1){//sta
		if(atbm_wifi_is_iftype_ap()) {
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = BOOT_VALID_FLAG;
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
		
		atbmwifi_flash_param_staipconfig_change();
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CWDHCP_CUR_SHOW(char *pLine)
{
	UN_USED_PARAMS(*pLine);
	if(atbm_wifi_is_iftype_station()) {
				
		UART_SendString("\n+CWDHCP_CUR:%d\nOK\n", (iot_boot_volatile_sect.STA_tcpip_param.static_ip) ? 0:2);
	}else
	{
		UART_SendString("\n+CWDHCP_CUR:%d\nOK\n", (atbmwifi_is_dhcp_server_enable()) ? 1:0);
	}
}

FLASH_FUNC void AT_CWDHCP_DEF_SHOW(char *pLine)
{
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;
	UN_USED_PARAMS(*pLine);
	if(atbm_wifi_is_iftype_station()) {

		if (BOOT_VALID_FLAG == flash_volatile_data->valid_STA_tcpip_param)
		{
			UART_SendString("\n+CWDHCP_DEF:%d\nOK\n", (flash_volatile_data->STA_tcpip_param.static_ip) ? 0:2);
		}else
		{
			UART_SendString("\n+CWDHCP_DEF:2\nOK\n");
		}
	}else
	{
		UART_SendString("\n+CWDHCP_DEF:%d\nOK\n", (atbmwifi_is_dhcp_server_enable()) ? 1:0);
	}
}

FLASH_FUNC void AT_WifiModeChange_8266(int mode)
{
	wifi_printk(WIFI_ATCMD,"AT_WifiModeChange\n");
	if (mode == 2)	{
			atbm_wifi_change_mode(1);
	}
	else if (mode == 1)	{
			atbm_wifi_change_mode(0);		
	}
	else {
		wifi_printk(WIFI_ATCMD,"\nparam error! must be AP_MODE or STA_MODE\n");
	}
}

FLASH_FUNC void AT_CWMODE_DEF(char *pLine)
{	
	int mode = 0;

	if ((ap_touch != 0) || (AT_smart_config_flag != 0))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (!CmdLine_GetInteger(&pLine, &mode))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	iot_boot_volatile_save_flag.valid_wifi_param = BOOT_VALID_FLAG;

	if (mode == 2)	{	
		iot_printf("set Ap mode\n");	
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;
		atbmwifi_flash_param_wificonfig_change();	
	}
	else if(mode == 1){
		iot_printf("set sta mode\n");
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_sta;
		atbmwifi_flash_param_wificonfig_change();	
	}
	else	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}		
	AT_WifiModeChange_8266(mode);	

	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CWMODE_CUR(char *pLine)
{	
	int mode = 0;
	if ((ap_touch != 0) || (AT_smart_config_flag != 0))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (!CmdLine_GetInteger(&pLine, &mode))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (mode != 2 && mode != 1)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	iot_boot_volatile_save_flag.valid_wifi_param = 0;

	AT_WifiModeChange_8266(mode);	

	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CWMODE_CUR_SHOW(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
	if(atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("+CWMODE_CUR:2\nOK\n");
		return;
	}
	if((atbm_wifi_is_iftype_station())){
		UART_TSPT_SendStr("+CWMODE_CUR:1\nOK\n");
		return;
	}

	UART_TSPT_SendStr("\nERROR\n");
}
FLASH_FUNC void AT_CWMODE_DEF_SHOW(char *pLine)
{	
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;
	UN_USED_PARAMS(*pLine);

	if (flash_volatile_data->default_wifi_mode == flash_default_wifi_mode_ap)
	{
		//ap
		UART_TSPT_SendStr("+CWMODE_DEF:2\nOK\n");
		return;
	}else if (flash_volatile_data->default_wifi_mode == flash_default_wifi_mode_apsta)
	{
		//ap+sta
		UART_TSPT_SendStr("+CWMODE_DEF:3\nOK\n");
	}
	else
	{
		//sta
		UART_TSPT_SendStr("+CWMODE_DEF:1\nOK\n");
	}
}
FLASH_FUNC void AT_CIPMODE(char *pLine)
{	
	int mode = 0;

	if (!CmdLine_GetInteger(&pLine, &mode))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (mode != 0 && mode != 1)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (0 == mode)
	{
		g_atPassthroughMode = CIP_MODE_NORMAL;
		atbmconn_through_mode_set(0);
	}else if (1 == mode)
	{	
		int j,linkCnt = 0;
		for(j=0; j<ATBM_CONN_MAX_CNT; j++){
			if(atbmLinkId[j] != NULL && atbmLinkId[j]->type != ATBMCONN_INVALID){
				linkCnt++;
			}
		}
		if ((linkCnt > 1))
		{
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		if (TRUE == SOCKETMUX_flag)
		{
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		g_atPassthroughMode = CIP_MODE_PASSTHROUGH_PRE;
		atbmconn_through_mode_set(0);
	}
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPMODE_SHOW(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
	UART_SendString("\n+CIPMODE:%d\nOK\n", ((g_atPassthroughMode > 0)? 1: 0));
}

FLASH_FUNC int parse_uart_cmd_8266(char *pLine, uint8 saveflag)
{
	u32 baudrate,databits,stopbits,parity,flow_ctl;
	char *str = NULL;
	
	if (FALSE == CmdLine_GetInteger(&pLine, &baudrate))
	{
		return -1;
	}
	if((baudrate > 921600)||(baudrate < 9600))
	{
		return -1;
	}

	if (FALSE == CmdLine_GetInteger(&pLine, &databits))
	{
		return -1;
	}
	if ((databits != 5) && (databits != 6)&& (databits != 7)&& (databits != 8))
	{
		return -1;
	}
	
	if (FALSE == CmdLine_GetInteger(&pLine, &stopbits))	
	{
		return -1;
	}
	if ((stopbits != 1) && (stopbits != 2)&& (stopbits != 3))
	{
		return -1;
	}	
	if (FALSE == CmdLine_GetInteger(&pLine, &parity))		
	{
		return -1;
	}
	if ((parity != 0) && (parity != 1)&& (parity != 2))
	{
		return -1;
	}	
	if (FALSE == CmdLine_GetInteger(&pLine, &flow_ctl))		
	{
		return -1;
	}
	if ((flow_ctl != 0) && (flow_ctl != 1)&& (flow_ctl != 2)&& (flow_ctl != 3))
	{
		return -1;
	}	
	uart_user_params.uart_Baudrate	= baudrate;		
	uart_user_params.uart_DataBits	= (uint8)databits;
	uart_user_params.uart_StopBits 	= (uint8)stopbits;		
	uart_user_params.uart_Parity 	= (uint8)parity;
	uart_user_params.flow_ctl		= (uint8)flow_ctl;

	if(saveflag)
	{

			iot_boot_volatile_sect.uart_param.uart_Baudrate = uart_user_params.uart_Baudrate;
			iot_boot_volatile_sect.uart_param.uart_DataBits = uart_user_params.uart_DataBits;
			iot_boot_volatile_sect.uart_param.uart_StopBits = uart_user_params.uart_StopBits;
			iot_boot_volatile_sect.uart_param.uart_Parity   = uart_user_params.uart_Parity;
			iot_boot_volatile_sect.uart_param.flow_ctl		= uart_user_params.flow_ctl;
			atbmwifi_flash_param_uartconfig_change();
	}	
	return 0;
}

FLASH_FUNC void AT_UART_DEF(char *pLine)
{	
	uint8 saveflag = 1;
	int ret = 0;
	ret = parse_uart_cmd_8266(pLine, saveflag);	

	if (ret == 0)
	{
		iot_boot_volatile_save_flag.valid_uart_param = BOOT_VALID_FLAG;
		UART_change_params(uart_user_params.uart_Baudrate,uart_user_params.uart_DataBits, uart_user_params.uart_StopBits, uart_user_params.uart_Parity);
		CMD_UART(RtsCts_Set)(uart_user_params.flow_ctl);
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}
/**
AT+UART_CUR=9600,8,1,0,3
*/
FLASH_FUNC void AT_UART_CUR(char *pLine)
{
	uint8 saveflag = 0;
	int ret = 0;
	ret = parse_uart_cmd_8266(pLine, saveflag);	
	if (ret == 0)
	{
		iot_boot_volatile_save_flag.valid_uart_param = 0;
		UART_change_params(uart_user_params.uart_Baudrate,uart_user_params.uart_DataBits, uart_user_params.uart_StopBits, uart_user_params.uart_Parity);
		CMD_UART(RtsCts_Set)(uart_user_params.flow_ctl);
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}

FLASH_FUNC void AT_UART_CUR_SHOW(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
	UART_SendString("+UART_CUR:%d,%d,%d,%d,%d\n", 
		uart_user_params.uart_Baudrate, uart_user_params.uart_DataBits, uart_user_params.uart_StopBits, uart_user_params.uart_Parity, uart_user_params.flow_ctl);	
	UART_TSPT_SendStr("\nOK\n");
}

FLASH_FUNC void AT_UART_DEF_SHOW(char *pLine)
{	
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;

	UN_USED_PARAMS(*pLine);
	UART_SendString("+UART_DEF:%d,%d,%d,%d,%d\n", 
		flash_volatile_data->uart_param.uart_Baudrate, flash_volatile_data->uart_param.uart_DataBits, 
		flash_volatile_data->uart_param.uart_StopBits, flash_volatile_data->uart_param.uart_Parity, flash_volatile_data->uart_param.flow_ctl);
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPSERVER(char* pLine)
{
	u32_t server_on = 0;
	u32_t server_port = 0;
	int i;
	struct atbmconn *atbmconn;
	
	if(SOCKETMUX_flag == FALSE){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if(CmdLine_GetInteger(&pLine,&server_on) == 0)        	//mode
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	CmdLine_GetInteger(&pLine,&server_port);
	
	if(server_on){		//creat severt
		if(server_port == 0){
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		atbmconn = atbmconn_create_server(ATBMCONN_TCP, server_port, 0, 0, 0);
		if(atbmconn == NULL){
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}
		atbmconn_regist_recv_cb(atbmconn, at_tcpclient_recv_cb);
	}else{
		if(server_port == 0){
			atbmconn_close_all_server();
		}else{
			if (atbmconn_close_server(NULL, server_port) < 0)
			{
				UART_TSPT_SendStr("\nERROR\n");
				return;
			}
		}
	}
	
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPSERVERMAXCONN(char* pLine)
{
	int maxconn = 0;
	
	if(CmdLine_GetInteger(&pLine, (u32 *)&maxconn) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (atbmconn_max_conn_set(maxconn) < 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_CIPSERVERMAXCONN_SHOW(char* pLine)
{
	int ret;
	UN_USED_PARAMS(*pLine);
	ret = atbmconn_max_conn_get();
	UART_SendString("+CIPSERVERMAXCONN:%d\nOK\n", ret);
}

//AT+CWSAP_CUR=<ssid>,<pwd>,<chl>,<ecn>[,<max conn>][,<ssid hidden>]
FLASH_FUNC int do_WifiConfig_SAP(char *pLine)
{
	uint32 tmpdata = 0;
	char * str;
	u8 password_len = 0;
	u8 *password = 0;
	u8 *ssid = 0;
	u8 ssid_len = 0;
	u32 ch = 0;
	u32 enc = 0;
	u32 max_conn = 0;
	u32 ssid_hidden = 0;
	
	pLine = CmdLine_SkipSpace(pLine);
	str = CmdLine_GetToken_String(&pLine);
	tmpdata = strlen(str);
	if((tmpdata <1)||(tmpdata > 32)){
		wifi_printk(WIFI_ATCMD,"ssid len error\n");
		return -1;
	}
	ssid = (u8 *)str;
	ssid_len = tmpdata;

	pLine = CmdLine_SkipSpace(pLine);
	str = CmdLine_GetToken_String(&pLine);
	tmpdata = strlen(str);
	if((tmpdata > 64) || (tmpdata < 8)){
		wifi_printk(WIFI_ATCMD,"password len error\n");
		return -1;
	}
	password = (u8 *)str;
	password_len = tmpdata;

	pLine = CmdLine_SkipSpace(pLine);
	if (CmdLine_GetInteger(&pLine, &ch) == FALSE)
	{
		wifi_printk(WIFI_ATCMD,"ch error\n");
		return -1;
	}
	if (ch >= 14)
	{
		wifi_printk(WIFI_ATCMD,"ch num error\n");
		return -1;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (CmdLine_GetInteger(&pLine, &enc) == FALSE)
	{
		wifi_printk(WIFI_ATCMD,"enc type error\n");
		return -1;
	}
	if ((enc != 0) && (enc != 2) && (enc != 3) && (enc != 4))
	{
		wifi_printk(WIFI_ATCMD,"enc type value error\n");
		return -1;
	}
	if (0 == enc)
	{
		enc = KEY_NONE;
	}else if (2 == enc)
	{
		enc = KEY_WPA;
	}else
	{
		enc = KEY_WPA2;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (CmdLine_GetInteger(&pLine, &max_conn))
	{
		pLine = CmdLine_SkipSpace(pLine);
		CmdLine_GetInteger(&pLine, &ssid_hidden);
		if (ssid_hidden !=0 && ssid_hidden != 1)
		{
			wifi_printk(WIFI_ATCMD,"ssid hidden error\n");
			return -1;
		}
		atbm_wifi_set_hidden_ssid((u8)ssid_hidden);
	}
	atbm_wifi_set_config(ssid, ssid_len, password, password_len, enc, 0, 0);
	atbm_wifi_set_channel((u8)ch);
	return 0;
}

FLASH_FUNC void AT_CWSAP_DEF(char *pLine)
{	
	int ret = 0;

	iot_boot_volatile_save_flag.valid_wifi_param = BOOT_VALID_FLAG;
	ret = do_WifiConfig_SAP(pLine);
	if(!ret)
	{
		if(atbm_wifi_is_iftype_station()){
			atbm_wifi_stop_station_call_task();
			atbm_wifi_startap_call_task();
		}
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;		
		atbmwifi_flash_param_wificonfig_change();	
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}
FLASH_FUNC void AT_CWSAP_CUR(char *pLine)
{	
	int ret = 0;

	iot_boot_volatile_save_flag.valid_wifi_param = 0;
	ret = do_WifiConfig_SAP(pLine);
	if(!ret)
	{
		if(atbm_wifi_is_iftype_station()){
			atbm_wifi_stop_station_call_task();
			atbm_wifi_startap_call_task();
		}
		
		UART_TSPT_SendStr("\nOK\n");
	}else
	{
		UART_TSPT_SendStr("\nERROR\n");
	}
}		
FLASH_FUNC void AT_CWSAP_CUR_SHOW(char *pLine)
{	
	struct atbmwifi_configure config;
	u32 ch;
	u32 enc;
	
	UN_USED_PARAMS(*pLine);
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	atbm_wifi_get_config(&config);
	ch = (u32)atbm_wifi_get_channel();
	if (KEY_WPA == config.key_mgmt)
	{
		enc = 2;
	}else if (KEY_NONE == config.key_mgmt)
	{
		enc = 0;
	}else
	{
		enc = 3;
	}

	UART_SendString("+CWSAP_CUR:\"%.*s\",\"%.*s\",%d,%d,%d,%d\nOK\n", config.ssid_len,config.ssid, config.password_len, config.password,
			ch, enc, 4, atbm_wifi_get_hidden_ssid());
}		
FLASH_FUNC void AT_CWSAP_DEF_SHOW(char *pLine)
{	
	u32 enc;
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;
	UN_USED_PARAMS(*pLine);
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	if (BOOT_VALID_FLAG == flash_volatile_data->valid_wifi_param)
	{
		if (KEY_WPA == flash_volatile_data->wifi_param.key_mgmt)
		{
			enc = 2;
		}else if (KEY_NONE == flash_volatile_data->wifi_param.key_mgmt)
		{
			enc = 0;
		}else
		{
			enc = 3;
		}	
		UART_SendString("+CWSAP_DEF:\"%.*s\",\"%.*s\",%d,%d,%d,%d\nOK\n",
			flash_volatile_data->wifi_param.ssid_len,
			flash_volatile_data->wifi_param.ssid, 
			flash_volatile_data->wifi_param.password_len, 
			flash_volatile_data->wifi_param.password,
			flash_volatile_data->wifi_param.channel_no, enc, 4, flash_volatile_data->wifi_param.ap_hidden_ssid);
	}else
	{
		UART_SendString("+CWSAP_DEF:\"%s\",\"%s\",%d,%d,%d,%d\nOK\n",
			DEFAULT_AP_SSID,
			DEFAULT_AP_PWD, 
			DEFAULT_CHANNEL_VALUE, 3, 4, 0);
	}
}		

FLASH_FUNC void AT_CWLIF(char *pLine)
{	
	struct atbmwifi_stainfo info[5]={0};  
	int i;
	int realsta_num = 0;
	u32 ipaddr;
	UN_USED_PARAMS(*pLine);
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	//support num of station is 4
	realsta_num = atbm_wifi_get_sta_info(info, 5);
	for (i = 0; i < realsta_num; i++)
	{
		if (atbmwifi_dhcpserver_find_ip_byMac(&ipaddr, info[i].macAddr) == 0)
		{
			UART_SendString("+CWLIF:\"%d.%d.%d.%d\",\"%02x:%02x:%02x:%02x:%02x:%02x\"\n", 
				ip4_addr1(&ipaddr), ip4_addr2(&ipaddr), ip4_addr3(&ipaddr), ip4_addr4(&ipaddr),
				info[i].macAddr[0],info[i].macAddr[1],info[i].macAddr[2],info[i].macAddr[3],
				info[i].macAddr[4],info[i].macAddr[5]);
		}else
		{
			UART_SendString("+CWLIF:\"0.0.0.0\",\"%02x:%02x:%02x:%02x:%02x:%02x\"\n",
				info[i].macAddr[0],info[i].macAddr[1],info[i].macAddr[2],info[i].macAddr[3],
				info[i].macAddr[4],info[i].macAddr[5]);
		}
	}	
	UART_TSPT_SendStr("\nOK\n");
}	
FLASH_FUNC void do_CWDHCPS_Proc(u32 save_flash, char *pLine)
{
	u32 enable;
	u32 lease_time;
	u32 start_IP;
	u32 end_IP;
	char *str;
	struct netif *netif;

	netif = atbm_wifi_get_netdev();

	
	pLine = CmdLine_SkipSpace(pLine);
	if (CmdLine_GetInteger(&pLine, &enable) == FALSE)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if ((enable != 0) && (enable != 1))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (enable == 0)
	{
		atbmwifi_dhcpserver_config(netif, enable, save_flash, 0, 0, 0);
		UART_TSPT_SendStr("\nOK\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (CmdLine_GetInteger(&pLine, &lease_time) == FALSE)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (lease_time < 1 || lease_time > 2880)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	str = CmdLine_GetToken_String(&pLine);
	if (strlen(str) < 7)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	start_IP = inet_addr(str); 

    #if LWIP_IPV4 && LWIP_IPV6           
    if ((netif->ip_addr.u_addr.ip4.addr & 0xffffff) != (start_IP & 0xffffff))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	#else
     if ((netif->ip_addr.addr & 0xffffff) != (start_IP & 0xffffff))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	#endif
	
	
	str = CmdLine_GetToken_String(&pLine);
	if (strlen(str) < 7)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	end_IP = inet_addr(str); 
    
        
#if LWIP_IPV4 && LWIP_IPV6           
     if ((netif->ip_addr.u_addr.ip4.addr & 0xffffff) != (end_IP & 0xffffff))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
  #else
      if ((netif->ip_addr.addr & 0xffffff) != (end_IP & 0xffffff))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
  #endif

	
	if ((start_IP >> 24) >= (end_IP >> 24))
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	atbmwifi_dhcpserver_config(netif, enable, save_flash, start_IP, end_IP, lease_time);
	UART_TSPT_SendStr("\nOK\n");
}


//AT+CWDHCPS_CUR=<enable>,<lease time>,<start IP>,<end IP>
FLASH_FUNC void AT_CWDHCPS_CUR(char *pLine)
{
	u32 save_flash = 0;	
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	iot_boot_volatile_save_flag.valid_dhcpd_param = 0;
	do_CWDHCPS_Proc(save_flash, pLine);
}
FLASH_FUNC void AT_CWDHCPS_DEF(char *pLine)
{
	u32 save_flash = 1;
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	iot_boot_volatile_save_flag.valid_dhcpd_param = BOOT_VALID_FLAG;
	do_CWDHCPS_Proc(save_flash, pLine);
}
FLASH_FUNC void AT_CWDHCPS_CUR_SHOW(char *pLine)
{
	u32 start,end, lease_time;
	UN_USED_PARAMS(*pLine);
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	atbmwifi_dhcpserver_get_config(&start, &end, &lease_time);
	
	UART_SendString("+CWDHCPS_CUR=%d,\"%d.%d.%d.%d\",\"%d.%d.%d.%d\"\nOK\n",lease_time,
		ip4_addr1(&start), ip4_addr2(&start), ip4_addr3(&start), ip4_addr4(&start),
		ip4_addr1(&end), ip4_addr2(&end), ip4_addr3(&end), ip4_addr4(&end));
}
FLASH_FUNC void AT_CWDHCPS_DEF_SHOW(char *pLine)
{
	struct flash_boot_volatile_section *flash_volatile_data = (struct flash_boot_volatile_section *)flash_info.flash_boot_param_section2_addr;
	u32 start,end, lease_time;
	UN_USED_PARAMS(*pLine);
	if(!atbm_wifi_is_iftype_ap()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	
	if (BOOT_VALID_FLAG == flash_volatile_data->valid_dhcpd_param)
	{
		lease_time 	= flash_volatile_data->dhcpd_param.lease_time;
		start 		= flash_volatile_data->dhcpd_param.start;
		end			= flash_volatile_data->dhcpd_param.end;
		UART_SendString("+CWDHCPS_DEF=%d,\"%d.%d.%d.%d\",\"%d.%d.%d.%d\"\nOK\n",lease_time,
			ip4_addr1(&start), ip4_addr2(&start), ip4_addr3(&start), ip4_addr4(&start),
			ip4_addr1(&end), ip4_addr2(&end), ip4_addr3(&end), ip4_addr4(&end));
	}else
	{
		UART_SendString("+CWDHCPS_DEF=60,\"192.168.43.200\",\"192.168.43.240\"\nOK\n");
	}
}

#ifdef CONFIG_SPI_SLAVE_FUNC

FLASH_FUNC void AT_send_PassThough(uint32 linkid, u8 *rxData, int rxTrueLen)
{	
	int ret = -1;
	int offset;
	int sndLen;

	if(NULL == atbmconn_link_status(linkid)){
		iot_printf("SPI_USE_LINKID NULL\n");
		return;			
	}
	if(atbmLinkId[linkid] == NULL || atbmLinkId[linkid]->type == ATBMCONN_INVALID)
	{
		iot_printf("SPI_USE_LINKID ATBMCONN_INVALID\n");
		return;
	}
		
	if (rxTrueLen == 0)
	{
		iot_printf("rxTrueLen = 0\n");
		return;
	}
	//iot_printf("recv data len %d\n", rxTrueLen);
	//dump_mem(rxData, rxTrueLen);
	
	//iot_printf("start send data %d\n", __LINE__);
	if (atbmLinkId[linkid] != NULL && atbmLinkId[linkid]->type == ATBMCONN_SSL)
	{
		offset = 0;
		uint32 start = HAL_TIME_US();
		uint32 end;
#ifdef AT_SSLCONN
		do{
			//iot_printf("start send data %d\n", __LINE__);
			sndLen = ((rxTrueLen - offset) > 2048)?2048:(rxTrueLen - offset);
			ret = atbm_mbedtls_select_write(&cli_connect, rxData + offset, sndLen);			
			if (ret < 0){
				iot_printf("\n===>atbmconn_send %d ERROR\n", ret);
				break;
			}
			else if(ret == 0){
				iot_printf("\n===>atbmconn_send %d cntretry\n", sndLen);
				hal_sleep(10);
				end = HAL_TIME_US();
				if (((int)end - (int)start) > 10000000/*10s*/)
				{ 
					iot_printf("\n===>atbmconn_send %d cntretry ERROR\n", ret);
					ret = -1;
					break;
				}
			}
			offset += ret;
		}while(offset < rxTrueLen);
#endif
	}else if(atbmLinkId[linkid] != NULL && atbmLinkId[linkid]->type != ATBMCONN_INVALID)
	{
		offset = 0;
		uint32 start = HAL_TIME_US();
		uint32 end;
		do{
			//iot_printf("start send data %d\n", __LINE__);
			sndLen = ((rxTrueLen - offset) > 2048)?2048:(rxTrueLen - offset);
			ret = atbmconn_select_send(linkid, rxData + offset, sndLen);						
			if (ret < 0){
				iot_printf("\n===>atbmconn_send %d ERROR\n", ret);
				break;
			}
			else if(ret == 0){
				iot_printf("\n===>atbmconn_send %d cntretry\n", sndLen);
				hal_sleep(10);
				end = HAL_TIME_US();
				if (((int)end - (int)start) > 10000000/*10s*/)
				{ 
					iot_printf("\n===>atbmconn_send %d cntretry ERROR\n", ret);
					ret = -1;
					break;
				}
			}
			offset += ret;
		}while(offset < rxTrueLen);
	}
}
#endif


FLASH_FUNC void AT_DBG_OPEN(char *Args)
{	
	UN_USED_PARAMS(*Args);
	hal_uart_dbg_open();
	UART_TSPT_SendStr("\nOK\n");
}
FLASH_FUNC void AT_DBG_CLOSE(char *Args)
{	
	UN_USED_PARAMS(*Args);
	hal_uart_dbg_close();
	UART_TSPT_SendStr("\nOK\n");
}

/**
 AT+WAKEUPGPIO=<enable>,<trigger_GPIO>,<trigger_level>[,<awake_GPIO>,<awake_level>]
 用法：AT+WAKEUPGPIO=1,4,0    参数中，1为enable,0表示disable; 4为唤醒的IO， 0为唤醒的电平为低电平。
 */

FLASH_FUNC void AT_WAKEUPGPIO(char *pLine)
{
	u32_t enable, trigger_gpio, trigger_level;
	u32_t awake_gpio, awake_level;

	if(CmdLine_GetInteger(&pLine, &enable) == 0)
	{
		UART_TSPT_SendStr("ERROR\n");
		return;
	}
	if(CmdLine_GetInteger(&pLine, &trigger_gpio) == 0)
	{
		UART_TSPT_SendStr("ERROR\n");
		return;
	}
	if(CmdLine_GetInteger(&pLine, &trigger_level) == 0)
	{
		UART_TSPT_SendStr("ERROR\n");
		return;
	}

	if(((enable != 0) && (enable != 1))
	  || ((trigger_level != 0) && (trigger_level != 1)))
	{
		UART_TSPT_SendStr("ERROR\n");
		return;
	}
	if(enable == 0)
	{
		hal_ps_gpio_wakeup_clear();
		UART_TSPT_SendStr("OK\n");
		return;
	}
	if(gpio_custom2wkup_id(trigger_gpio)==GPIO_WKID_INVALID){		
		UART_TSPT_SendStr("ERROR\n");
		return;
	}
	trigger_gpio = gpio_custom2internal_id(trigger_gpio);
	//if((trigger_gpio >= 0 && trigger_gpio <= 3) || (trigger_gpio >= 20 && trigger_gpio <= 23))
	{
		hal_ps_gpio_wakeup_clear();
		if(hal_ps_gpio_wakeup_set(trigger_gpio, !trigger_level) == 0){
			UART_TSPT_SendStr("OK\n");
			return;
		}
	}
	UART_TSPT_SendStr("ERROR\n");
}

FLASH_FUNC void AT_CIPDOMAIN(char* pLine)
{
	uint32_t addr;
	int ret = -1;
	char *hostname;
	char strTmp[64] ={ 0 };

	hostname = CmdLine_GetToken_String(&pLine);
	if(NULL == hostname)
	{
		UART_SendString("ERROR\n");
		return;
	}

	iot_printf("dns query start %s\n", hostname);

	ret = get_host_by_name(hostname, &addr);
	if(ret == 0)
	{
		char *pip;
		pip = inet_ntoa(addr);
		if(pip != NULL){
			UART_SendString("+CIPDOMAIN:\"%s\"\nOK\n", pip);
			return;
		}
	}
	
	UART_SendString("DNS Fail\n");
	UART_SendString("ERROR\n");
}




extern void dns_setserver(u8_t numdns, const ip_addr_t *dnsserver);

FLASH_FUNC void AT_CIPDNS_CUR(char *pLine)
{
	u32_t enable;
	char * dns1_svr = NULL;
	char * dns2_srv = NULL;
	u32_t dns1 = 0, dns2 = 0;
	ip_addr_t dns_server;

	IP4_ADDR(&dns_server, 208, 67, 222, 222);

	if(CmdLine_GetInteger(&pLine, &enable) == 0)
	{
		UART_TSPT_SendStr("ERROR\n");
		return;
	}
	if((enable != 0) && (enable != 1))
	{
		UART_TSPT_SendStr("ERROR\n");
		return;
	}

	if(0 == enable)
	{
		iot_boot_volatile_sect.STA_tcpip_param.static_dns = 0;
		dns_setserver(0, &dns_server);
		UART_TSPT_SendStr("OK\n");
		return;
	}

	iot_boot_volatile_sect.STA_tcpip_param.static_dns = 1;

	dns1_svr = CmdLine_GetToken_String(&pLine);
	if(dns1_svr[0] != 0)
	{
		dns1 = inet_addr(dns1_svr);

		if((dns1 == 0) || (dns1 == 0xFFFFFFFF))
		{
			UART_TSPT_SendStr("ERROR\n");
			return;
		}
	    memcpy(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1, &dns1,sizeof(u32));
	}else{
	    memcpy(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1, &dns_server,sizeof(u32));
	}

	dns2_srv = CmdLine_GetToken_String(&pLine);
	if(dns2_srv[0] != 0)
	{
		dns2 = inet_addr(dns2_srv);
		if((dns2 == 0) || (dns2 == 0xFFFFFFFF)){
			UART_TSPT_SendStr("ERROR\n");
			return;
		}
		memcpy(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2, &dns2,sizeof(u32));
	}else{
		memset(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2, 0,sizeof(u32));
	}
	fresh_dns_static();
	UART_TSPT_SendStr("OK\n");
}

FLASH_FUNC void AT_CIPDNS_CUR_SHOW(char *pLine)
{
	ip_addr_t *dns1 = NULL;
	ip_addr_t *dns2 = NULL;
	char str1[IPADDR_STRLEN_MAX] ={ 0 };
	char str2[IPADDR_STRLEN_MAX] ={ 0 };

	dns1 = dns_getserver(0);
	dns2 = dns_getserver(1);
	if((dns1 == NULL) || (dns2 == NULL))
	{
		UART_SendString("ERROR\n");
		return;
	}

	memcpy(str1, ipaddr_ntoa(dns1), IPADDR_STRLEN_MAX);

	UART_SendString("+CIPDNS_CUR:\"%s\"\n", str1);
	if((*(uint32*)dns2 != 0) && (*(uint32*)dns2 != 0xFFFFFFFF))
	{
		memcpy(str2, ipaddr_ntoa(dns2), IPADDR_STRLEN_MAX);
		UART_SendString("+CIPDNS_CUR:\"%s\"\n", str2);
	}
	UART_SendString("OK\n");
}

FLASH_FUNC void AT_CIPSTAMAC_CUR_SHOW(char *pLine)
{
	u8 macAddr[6] = { 0 };
	
	UN_USED_PARAMS(*pLine);
	
	atbm_wifi_get_mac_addr(macAddr);
	UART_SendString("+CIPSTAMAC_CUR:\"" MACSTR "\"\nOK\n", MAC2STR(macAddr));
}

FLASH_FUNC void AT_CWLAPOPT(char *pLine)
{
	u32 value;
	if (CmdLine_GetInteger(&pLine, &value) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (value != 0 && value != 1)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	sort_enable = value;
	
	if (CmdLine_GetInteger(&pLine, &value) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}

	bit_mask = value;
	UART_SendString("\nOK\n");
}
char host_name[32] = "";
FLASH_FUNC void AT_CWHOSTNAME(char *pLine)
{
	struct netif *netif;
	char *str;
	str = CmdLine_GetToken_String(&pLine);
	if(strlen(str) < 1){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	netif = atbm_wifi_get_netdev();
	memcpy(host_name,str,sizeof(host_name));
	netif_set_hostname(netif,host_name);
	UART_TSPT_SendStr("\nOK\n");
}

FLASH_FUNC void AT_CWHOSTNAME_SHOW(char *pLine)
{
	char * hostname;
	struct netif *netif;
	UN_USED_PARAMS(*pLine);
	if(!atbm_wifi_is_iftype_station()){
		UART_TSPT_SendStr("\n+CWHOSTNAME:<null>\nOK\n");
		return;
	}
	netif = atbm_wifi_get_netdev();
	UART_SendString("\n+CWHOSTNAME:%s\nOK\n",netif->hostname);
}
FLASH_FUNC void AT_CIPRECVMODE(char *pLine)
{
	u32 value;
	if (CmdLine_GetInteger(&pLine, &value) == 0)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	if (value != 0 && value != 1)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	stTcp_recv_buf.recvMode = value;
	UART_TSPT_SendStr("\nOK\n");
}

FLASH_FUNC void AT_CIPRECVMODE_SHOW(char *pLine)
{
	UN_USED_PARAMS(*pLine);
	UART_SendString("+CIPRECVMODE:%d\nOK\n", stTcp_recv_buf.recvMode);
}

FLASH_FUNC void AT_CIPRECVDATA(char *pLine)
{
	u32 linkid = 0;
	char tmpBuf[32];
	int oldLen;
	
	if(TRUE == SOCKETMUX_flag)
	{
		if (CmdLine_GetInteger(&pLine, &linkid) == 0)
		{
			UART_TSPT_SendStr("\nERROR\n");
			return;
		}	
	}

	hal_wait_for_mutex(&stTcp_recv_buf.recv_buf_mutex, HAL_SUSPEND);
	if ((stTcp_recv_buf.recv_buffer[linkid] != NULL) && (stTcp_recv_buf.putLen[linkid] <= ATBM_CONN_RCV_SIZE))
	{
		oldLen = stTcp_recv_buf.putLen[linkid];
		sprintf(tmpBuf, "+CIPRECVDATA,%d:", oldLen);
		UART_TSPT_SendData(tmpBuf, strlen(tmpBuf), stTcp_recv_buf.recv_buffer[linkid], oldLen,NULL,NULL);
		stTcp_recv_buf.putLen[linkid] = 0;
	}else
	{
		UART_SendString("+CIPRECVDATA,0:");
	}
	hal_release_mutex(&stTcp_recv_buf.recv_buf_mutex);
	
	UART_TSPT_SendStr("\nOK\n");
}

FLASH_FUNC void AT_CIPSTAMAC_CUR(char *pLine)
{	
	unsigned char mac_addr[6] = {0};
	int ret = 0;
	char *str;
	int str_len;
	
	str = CmdLine_GetToken_String(&pLine);
	str_len = (unsigned char)strlen(str);
	if(str_len < 17)
	{
		UART_TSPT_SendStr("\nERROR\n");
		return;
	}
	ret = str2mac(str,mac_addr); 
	if(!ret)
	{
		wifi_set_mac(mac_addr, FLASH_UNSAVA_FLAG);			
		UART_TSPT_SendStr("\nOK\n");
		return;
	}
	UART_TSPT_SendStr("\nERROR\n");
}

struct cli_cmd_struct ATCommands_new[] = 
{
	{.cmd ="AT",		 		.fn = AT_ATTEST, 			.next = (void*)0},
	{.cmd ="ATE0",				.fn = AT_ATE0,				.next = (void*)0},
	{.cmd ="ATE1",				.fn = AT_ATE1,				.next = (void*)0},
	{.cmd ="AT+CWLAP",		 	.fn = AT_CWLAP, 			.next = (void*)0},
	{.cmd ="AT+CWQAP",		 	.fn = AT_CWQAP,				.next = (void*)0},
	{.cmd ="AT+CWJAP",		 	.fn = AT_CWJAP,				.next = (void*)0},
	{.cmd ="AT+CWJAP_DEF",		.fn = AT_CWJAP, 			.next = (void*)0},
	{.cmd ="AT+CWJAP_CUR",		.fn = AT_CWJAP_CUR,			.next = (void*)0},	
	{.cmd ="AT+CWJAP_CUR?",		.fn = AT_CWJAP_CUR_SHOW,	.next = (void*)0},
	{.cmd ="AT+CWSTARTSMART",	.fn = AT_CWSTARTSMART,		.next = (void*)0},
	{.cmd ="AT+CWSTOPSMART",	.fn = AT_CWSTOPSMART, 		.next = (void*)0},
	{.cmd ="AT+GMR",		 	.fn = AT_GMR,				.next = (void*)0},
	{.cmd ="AT+CWJAP?",			.fn = AT_CWJAP_STATUS,		.next = (void*)0},
	{.cmd ="AT+CWJAP_DEF?", 	.fn = AT_CWJAP_STATUS,		.next = (void*)0},
	{.cmd ="AT+CIFSR", 			.fn = AT_CIFSR,				.next = (void*)0},
	{.cmd ="AT+CIPSSLSIZE",		.fn = AT_CIPSSLSIZE,		.next = (void*)0},
	{.cmd ="AT+CIPSTART",		.fn = AT_CIPSTART,			.next = (void*)0},
	{.cmd ="AT+CIPCLOSE",		.fn = AT_CIPCLOSE,			.next = (void*)0},
	{.cmd ="AT+CIPSEND",		.fn = AT_CIPSEND,			.next = (void*)0},
	{.cmd ="AT+CIPMUX",			.fn = AT_CIPMUX,			.next = (void*)0},
	{.cmd ="AT+CIPMUX?", 		.fn = AT_CIPMUX_SHOW,		.next = (void*)0},
	{.cmd ="AT+RST", 			.fn = AT_RESET,				.next = (void*)0},
	{.cmd ="AT+SPI_RESET",		.fn = AT_SPI_RESET, 		.next = (void*)0},
	{.cmd ="AT+CIPSTATUS",		.fn = AT_CIPSTATUS, 		.next = (void*)0},
	{.cmd ="AT+CIPSTA_CUR",		.fn = AT_CIPSTA_CUR, 		.next = (void*)0},
	{.cmd ="AT+CIPSTA_DEF", 	.fn = AT_CIPSTA_DEF,		.next = (void*)0},
	{.cmd ="AT+CIPAP_CUR", 		.fn = AT_CIPAP_CUR,			.next = (void*)0},
	{.cmd ="AT+CIPAP_DEF", 		.fn = AT_CIPAP_DEF,			.next = (void*)0},
	{.cmd ="AT+CIPSTA_CUR?", 	.fn = AT_CIPSTA_CUR_SHOW,	.next = (void*)0},
	{.cmd ="AT+CIPSTA_DEF?", 	.fn = AT_CIPSTA_DEF_SHOW,	.next = (void*)0},
	{.cmd ="AT+CIPAP_CUR?",		.fn = AT_CIPAP_CUR_SHOW, 	.next = (void*)0},
	{.cmd ="AT+CIPAP_DEF?",		.fn = AT_CIPAP_DEF_SHOW, 	.next = (void*)0},
	{.cmd ="AT+CWDHCP_CUR", 	.fn = AT_CWDHCP_CUR,		.next = (void*)0},
	{.cmd ="AT+CWDHCP_DEF", 	.fn = AT_CWDHCP_DEF,		.next = (void*)0},
	{.cmd ="AT+CWDHCP_CUR?", 	.fn = AT_CWDHCP_CUR_SHOW,	.next = (void*)0},
	{.cmd ="AT+CWDHCP_DEF?", 	.fn = AT_CWDHCP_DEF_SHOW,	.next = (void*)0},
	{.cmd ="AT+CWMODE_CUR", 	.fn = AT_CWMODE_CUR,		.next = (void*)0},
	{.cmd ="AT+CWMODE_DEF", 	.fn = AT_CWMODE_DEF,		.next = (void*)0},
	{.cmd ="AT+CWMODE_CUR?", 	.fn = AT_CWMODE_CUR_SHOW,	.next = (void*)0},
	{.cmd ="AT+CWMODE_DEF?", 	.fn = AT_CWMODE_DEF_SHOW,	.next = (void*)0},
	{.cmd ="AT+CIPMODE", 		.fn = AT_CIPMODE,			.next = (void*)0},
	{.cmd ="AT+CIPMODE?",		.fn = AT_CIPMODE_SHOW,		.next = (void*)0},

	{.cmd ="AT+UART_CUR",		.fn = AT_UART_CUR,			.next = (void*)0},
	{.cmd ="AT+UART_DEF",		.fn = AT_UART_DEF,  		.next = (void*)0},
	{.cmd ="AT+UART_CUR?",		.fn = AT_UART_CUR_SHOW,	 	.next = (void*)0},
	{.cmd ="AT+UART_DEF?",		.fn = AT_UART_DEF_SHOW,		.next = (void*)0},
	
	{.cmd ="AT+CIPSERVER",		.fn = AT_CIPSERVER,						.next = (void*)0},
	{.cmd ="AT+CIPSERVERMAXCONN",	.fn = AT_CIPSERVERMAXCONN, 			.next = (void*)0},	
	{.cmd ="AT+CIPSERVERMAXCONN?",	.fn = AT_CIPSERVERMAXCONN_SHOW,		.next = (void*)0},	

	{.cmd ="AT+CWSAP_CUR",		.fn = AT_CWSAP_CUR,			.next = (void*)0},
	{.cmd ="AT+CWSAP_CUR?",		.fn = AT_CWSAP_CUR_SHOW, 	.next = (void*)0},

	{.cmd ="AT+CWSAP_DEF",		.fn = AT_CWSAP_DEF, 		.next = (void*)0},
	{.cmd ="AT+CWSAP_DEF?",		.fn = AT_CWSAP_DEF_SHOW, 	.next = (void*)0},

	{.cmd ="AT+CWLIF",			.fn = AT_CWLIF, 			.next = (void*)0},
	{.cmd ="AT+CWDHCPS_CUR",	.fn = AT_CWDHCPS_CUR, 		.next = (void*)0},
	{.cmd ="AT+CWDHCPS_CUR?",	.fn = AT_CWDHCPS_CUR_SHOW, 	.next = (void*)0},
	{.cmd ="AT+CWDHCPS_DEF",	.fn = AT_CWDHCPS_DEF, 		.next = (void*)0},
	{.cmd ="AT+CWDHCPS_DEF?",	.fn = AT_CWDHCPS_DEF_SHOW, 	.next = (void*)0},

	{.cmd ="AT+DBG_OPEN",		.fn = AT_DBG_OPEN, 			.next = (void*)0},
	{.cmd ="AT+DBG_CLOSE",		.fn = AT_DBG_CLOSE,			.next = (void*)0},

    { .cmd = "AT+WAKEUPGPIO", 		.fn = AT_WAKEUPGPIO, 	.next = (void*)0},
    { .cmd = "AT+CIPDOMAIN", 		.fn = AT_CIPDOMAIN, 	.next = (void*)0},
    { .cmd = "AT+CIPDNS_CUR", 		.fn = AT_CIPDNS_CUR, 	.next = (void*)0},
    { .cmd = "AT+CIPDNS_CUR?",		.fn = AT_CIPDNS_CUR_SHOW, 	 .next = (void*)0},
	{ .cmd = "AT+CIPSTAMAC_CUR",	.fn = AT_CIPSTAMAC_CUR, .next = (void*)0},
	{ .cmd = "AT+CIPSTAMAC_CUR?",   .fn = AT_CIPSTAMAC_CUR_SHOW, .next = (void*)0},
    { .cmd = "AT+CWLAPOPT", 	    .fn = AT_CWLAPOPT, 			 .next = (void*)0},
    { .cmd = "AT+CWHOSTNAME",       .fn = AT_CWHOSTNAME,         .next = (void*)0},
    { .cmd = "AT+CWHOSTNAME?",      .fn = AT_CWHOSTNAME_SHOW,    .next = (void*)0},
    
    { .cmd = "AT+CIPRECVMODE",      .fn = AT_CIPRECVMODE,    .next = (void*)0},
	{ .cmd = "AT+CIPRECVMODE?",		.fn = AT_CIPRECVMODE_SHOW,	 .next = (void*)0},
	{ .cmd = "AT+CIPRECVDATA", 		.fn = AT_CIPRECVDATA,	 .next = (void*)0},	
};


	
FLASH_FUNC void ATCmd_init_new(void)
{
	cli_add_cmds(ATCommands_new,sizeof(ATCommands_new)/sizeof(ATCommands_new[0]));
#ifdef CONFIG_SPI_FUNC
	sys_thread_new("hal_spi_task", hal_spi_task, NULL, 4 * 1024, CONFIG_TCPAPP_THREAD_PRIORITY);
#endif

	memset(&stTcp_recv_buf, 0, sizeof(stTcp_recv_buf));
	hal_create_mutex(&stTcp_recv_buf.recv_buf_mutex);
}
#endif
