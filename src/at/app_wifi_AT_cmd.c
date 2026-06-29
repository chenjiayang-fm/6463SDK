/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "app_AT_cmd.h"
#include "app_flash_param.h"
#include "wifi_api.h"
#include "atbm_etf.h"
#include "uart/uart.h"
//#include "atbm_joylink_app.h"
#include "app_net_AT_cmd.h"
#include "lwip/sockets.h"
#include "lwip/api.h"
#include "lwip/tcpip.h"
#ifdef CONFIG_8266_AT_CMD
#include "app_new_AT_cmd.h"
#endif
#include "lwip/dns.h"
#include "lwip/dhcp.h"
#include "atbm_wifi_driver_api_export.h"
#include "ieee80211.h"
#include "gpio.h"

#if CONFIG_ATBM_PRODUCT_TEST
extern uint8 ETF_bStartTx;
extern uint8 ETF_bStartRx;
#endif
//extern void LCD_test_FPS();
extern uint8 g_etf_rx_mode;
extern uint8 g_EtfTxPrecompSel;
extern bool support_mgmt_frame_cb;
extern bool fast_cfg_get_config;
#if TEST_AGC_TYPE
extern s8 AGC_TARGET_POWER;
#endif

extern int atbm_wifi_ap_touch_start(int type);
extern void atbm_wifi_ap_touch_Stop(bool sync);
extern void atbmwifi_disable_dhcp_server();
extern void atbmwifi_enable_dhcp_server();
extern void set_fixed_rate(int tx_rate, bool rate_down);
sint32 PHY_RF_Get_temprature( void );

void SaveDelta_gain_tmp_dxco_Param();
void Set_adaptive(u32 set_adaptive_flag);
void LMAC_SetCtsToSelf_Enable(u8 InterfaceId,u8 enable);
void LMAC_SetRTSThreshold(u8 InterfaceId,u32 RTSThreshold);
void Lmac_SetRetryTxLiveTime(u32 MaxTxLongLifeTime/*us*/,u32 MaxTxShortLifeTime/*us*/);
void PHY_RF_Set_Freq_value(u8 set_channel_number, u32 set_freq_value);
void PHY_Set_agc_flag(u8 force_agc_gain);
void PHY_get_cca_and_idle_api();
void PHY_RF_Get_Freq_value( void );
int parse_ip_cmd(char *pLine);
int parse_country_code_cmd(char *pLine, int *countryid);
extern void atbm_console_matter_cmd_exec(int argc, char **argv);
extern void BSS_LOST_DEBUG_Print(u8 bss_lost_debug_cnt_thr);
extern void PHY_RF_ADC_data();
void cfg80211_gen_new_bssid(const u8 *bssid, u8 max_bssid,u8 mbssid_index, u8 *new_bssid);
extern void Agc_cmd(u32 agc_gain_flag, s32 agc_initial_gain, s32 agc_init_gain_rssi_thr);


extern void atbm_wifi_micro_sleep_enable(bool enable);
extern void atbm_wifi_NS_bcn_check_enable(bool enable);
extern FLASH_FUNC  err_t ping_send( int socket_s, ip4_addr_t *addr );
extern PUBLIC void ITCM_PRI2_FLASH_FUNC PS_ClearMeasureBufferedTimeCnt(void) ;
extern PUBLIC void ITCM_PRI2_FLASH_FUNC PS_MeasureBufferedTimeStart(uint32 enable);
extern bool OS_Time_After(u32 tick/*ms*/);
extern PUBLIC uint32 ITCM_PRI2_FLASH_FUNC PS_GetMeasureBufferedTimeStart(void);
extern PUBLIC uint32 ITCM_PRI2_FLASH_FUNC PS_GetMeasureBufferedTimeCnt(void);
extern void atbm_wifi_set_he_vht_support_flag(u32 support_set);
extern void atbm_wifi_force_power_max_10dBm(bool enable);


#define NOT_USED_POINTER(X) (*(volatile typeof(X)*)&(X) = (X))

FLASH_FUNC char *get_keymgmt_str(u8 key_mgmt)
{
	char *mgmtStr;

	switch (key_mgmt){
		case KEY_NONE:
			mgmtStr = "NONE";
			break;
		case KEY_WEP:
			mgmtStr = "WEP";
			break;
		case KEY_WEP_SHARE:
			mgmtStr = "WEP_SHARE";
			break;
		case KEY_WPA:
			mgmtStr = "WPA_PSK";
			break;
		case KEY_WPA2:
			mgmtStr = "WPA_WPA2_PSK";
			break;
		case KEY_WPA3:
			mgmtStr = "WPA3_PSK";
			break;
		default:
			mgmtStr = "unknown";
			break;

	}
	
	return mgmtStr;
}


FLASH_FUNC u8 do_config_keymgmt(char *pLine)
{
	u8 key_mgmt =0;

	if (!memcmp("NONE",pLine,strlen("NONE")))
	{
		key_mgmt = KEY_NONE;
	}
	else if(!memcmp("WEP",pLine,strlen("WEP")))
	{
		key_mgmt = KEY_WEP;
	}
	else if(!memcmp("WEP_SHARE",pLine,strlen("WEP_SHARE")))
	{
		key_mgmt = KEY_WEP_SHARE;
	}
	else if(!memcmp("WPA_PSK",pLine,strlen("WPA_PSK")))
	{
		key_mgmt = KEY_WPA;
	}
	else if(!memcmp("WPA2_PSK",pLine,strlen("WPA2_PSK")))
	{
		key_mgmt = KEY_WPA2;
	}
	else if(!memcmp("WPA_WPA2_PSK",pLine,strlen("WPA_WPA2_PSK")))
	{
		key_mgmt = KEY_WPA2;
	}else if(!memcmp("SAE",pLine,strlen("SAE")))
	{
		key_mgmt = KEY_WPA3;
	}
	wifi_printk(WIFI_ATCMD,"key_mgmt %s %d\n",pLine,key_mgmt);
	return key_mgmt;
}

FLASH_FUNC void AT_WifiConfig(char *pLine)
{
	uint32 tmpdata = 0;
	char * str;
	u32 password_ascii[33];	
	u8 key_mgmt =0;
	u8 password_len = 0;
	u8 *password = 0;
	u8 key_id = 0;
	u8 *ssid = 0;
	u8 ssid_len = 0;
	u8 bssid[6];

	memset(bssid, 0, 6);
	
	pLine = CmdLine_SkipSpace(pLine);

	wifi_printk(WIFI_ATCMD,"\nAT_WifiConfig %s\n",pLine);
	if (!memcmp("KEY_MGMT",pLine,strlen("KEY_MGMT")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		//wifi_printk(WIFI_ATCMD,"KEY_MGMT %s\n",str);
		//
		key_mgmt = do_config_keymgmt(str);
	}else
	{
		p_err("KEY_MGMT err(NULL)!\n");
		return;
	}
	
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PWD",pLine,strlen("PWD")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		//
		switch(key_mgmt){

			case KEY_WPA:
			case KEY_WPA2:
			case KEY_WPA3:
				if((tmpdata<8)||(tmpdata>64)){

					p_err("keylen err(%d)!\n",tmpdata);
					return;
				}
				break;

			case KEY_WEP:
			case KEY_WEP_SHARE:
				if((tmpdata!=5)&&(tmpdata!=13)&&(tmpdata!=10)&&(tmpdata!=26)){

					p_err("keylen err! need len=5 or 13 ,but now[%d]\n",tmpdata);
					return;
				}
				/*
				//todo add hex mode
				if((tmpdata==10)||(tmpdata==26)){
					//hex to ascii
					hexstr2bin( (u8 *)password_ascii,str,tmpdata);
					str = (char*)password_ascii;
					tmpdata = tmpdata/2;
				}*/
				break;
			case KEY_NONE:
			default:
				p_err("key mgmt err!\n");
				return;
				//break;

		}
		
		password = (u8 *)str;
		password_len = tmpdata;
	}
	
	if ((key_mgmt > KEY_NONE) && (password_len == 0))
	{
		p_err("key mgmt err!\n");
		return;
	}
	
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("KEYID",pLine,strlen("KEYID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		//
		CmdLine_GetInteger(&str, &tmpdata);
		wifi_printk(WIFI_ATCMD,"KEYID %d %s\n",tmpdata,str );
		//
		switch(key_mgmt){

			case KEY_WEP:
			case KEY_WEP_SHARE:
				key_id = tmpdata;
				if(/*(key_id<0)||*/(key_id>3)){
					p_err("keyid err!\n");
					return;
				}
				break;
			case KEY_WPA:
			case KEY_WPA2:
			case KEY_NONE:
			default:
				p_err("key mgmt err!\n");
				return;
				//break;

		}
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("SSID",pLine,strlen("SSID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		//wifi_printk(WIFI_ATCMD,"PWD1str %s pLine %s\n",str,pLine);
		//wifi_printk(WIFI_ATCMD,"PWD2str %s\n",str);
		//
		tmpdata = strlen(str);
		if((tmpdata <1)||(tmpdata > 32)){

			p_err("ssid err!\n");
			return;
		}
		ssid = (u8 *)str;
		ssid_len = tmpdata;
		wifi_printk(WIFI_ATCMD,"ssid %.*s\n",ssid_len,ssid );
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("BSSID",pLine,strlen("BSSID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		if((tmpdata != 17)){

			p_err("bssid err!\n");
			return;
		}
		str2mac(str, bssid);
		wifi_printk(WIFI_ATCMD,"bssid "MACSTR"\n",MAC2STR(bssid));
	}

	if (ssid_len == 0)
	{
		p_err("ssid err(NULL)!\n");
		return;
	}


	atbm_wifi_set_config(ssid, ssid_len, password, password_len, key_mgmt, key_id, bssid);
}

FLASH_FUNC void AT_WifiModeChange(char *pLine)
{
	wifi_printk(WIFI_ATCMD,"AT_WifiModeChange\n");
	if (!memcmp("AP_MODE",pLine,strlen("AP_MODE")))	{
			atbm_wifi_change_mode(flash_default_wifi_mode_ap);
	}
	else if (!memcmp("STA_MODE",pLine,strlen("STA_MODE")))	{
			atbm_wifi_change_mode(flash_default_wifi_mode_sta);		
	}
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
	else if (!memcmp("APSTA_MODE",pLine,strlen("APSTA_MODE")))	{
			atbm_wifi_change_mode(flash_default_wifi_mode_apsta);		
	}
#endif
	else {
		wifi_printk(WIFI_ATCMD,"\nparam error! must be AP_MODE or STA_MODE\n");
	}
}

FLASH_FUNC void do_WifiConfig_Auto(char *pLine)
{
	uint32 tmpdata = 0;
	char * str;
	u8 password_len = 0;
	u8 *password = 0;
	u8 *ssid = 0;
	u8 ssid_len = 0;

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PWD",pLine,strlen("PWD")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		//
		password = (u8 *)str;
		password_len = tmpdata;
	}

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("SSID",pLine,strlen("SSID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		//wifi_printk(WIFI_ATCMD,"PWD1str %s pLine %s\n",str,pLine);
		//wifi_printk(WIFI_ATCMD,"PWD2str %s\n",str);
		//
		tmpdata = strlen(str);
		if((tmpdata <1)||(tmpdata > 32)){

			p_err("ssid err!\n");
			return;
		}
		ssid = (u8 *)str;
		ssid_len = tmpdata;
		wifi_printk(WIFI_ATCMD,"ssid %.*s\n",ssid_len,ssid );
	}

	atbm_wifi_set_config(ssid, ssid_len, password, password_len, KEY_WPA2, 0, NULL);

}

FLASH_FUNC void AT_WConnect_Auto(char *pLine)
{
	if(!atbm_wifi_is_enabled()){
		wifi_printk(WIFI_ATCMD,"not support not enabled!\n");
		UART_Send_status(1);
		return;
	}
	
	if(atbm_wifi_is_iftype_station()){
		atbm_wifi_disconnect_call_task();
		do_WifiConfig_Auto(pLine);
		
		atbm_wifi_connect_ap_autoMgmt();
		//save to flash
	}	
	atbmwifi_flash_param_wificonfig_change_force();
	
	UART_Send_status(0);

}

FLASH_FUNC void AT_AP_TOUCH_START(char *pLine)
{
	//UN_USED_PARAMS(*Args);
	int ret;
	if (!memcmp("AP_NOTIFY",pLine,strlen("AP_NOTIFY")))	{
		ret = atbm_wifi_ap_touch_start(AP_TOUCH_TYPE_AP_NOTIFY);
	}
	else {
		ret = atbm_wifi_ap_touch_start(AP_TOUCH_TYPE_NO_NOTIFY);
	}

#ifdef CONFIG_8266_AT_CMD
	if(ret == 0)
	{
		UART_SendString("\nOK\n");
	}else
	{
		UART_SendString("\nERROR\n");
	}
#else
	UART_Send_status(ret);
#endif
}
FLASH_FUNC void AT_AP_TOUCH_STOP(char *Args)
{
	UN_USED_PARAMS(*Args);
	iot_printf("\r\n AT_AP_TOUCH_STOP\r\n");
	atbm_wifi_ap_touch_Stop(1);
    hal_sleep(500);
#ifdef CONFIG_8266_AT_CMD
	UART_SendString("\nOK\n");
#else
	UART_Send_status(0);
#endif
}

FLASH_FUNC void AT_WifiStatus(char *Args)
{
	u8 mac_addr[6] ={0};
	u8 ssid[32] ={0};
	int ssid_len;
	struct atbmwifi_configure config;
	UN_USED_PARAMS(*Args);
	atbm_wifi_get_mac_addr(mac_addr);
	if(atbm_wifi_is_iftype_ap()){
#ifdef CONFIG_SHENGTENG
		UART_SendString("[AP mode]\r");
		UART_SendString("mac:"MACSTR"\r",MAC2STR(mac_addr));
		UART_SendString("channel:%d\n",atbm_wifi_get_channel());
		UART_Send_status(0);
#else
		UART_SendString("[AP mode] \n");
		UART_SendString("mac	:"MACSTR"\n",MAC2STR(mac_addr));
		UART_SendString("channel	:%d \n",atbm_wifi_get_channel());
		atbm_wifi_get_connected_ssid(ssid, &ssid_len);
		UART_SendString("ssid:[%.*s]\n",ssid_len, ssid);
		UART_SendString("r_mode  :%s  \n", atbm_wifi_get_ap_work_mode());
#endif
	}
	else if(atbm_wifi_is_iftype_station()){
#ifdef CONFIG_SHENGTENG
		UART_SendString("[STA mode]\r");
		UART_SendString("mac:["MACSTR"]\r",MAC2STR(mac_addr));
		if(atbm_wifi_is_connect_ok()){
			UART_SendString("status:[connect]\r");
		}
		else {
			UART_SendString("status:[not connect]\r");
		}
		atbm_wifi_get_connected_ssid(ssid, &ssid_len);
		UART_SendString("ssid:[%.*s]\r",ssid_len, ssid);

		atbm_wifi_get_connected_destAddr(mac_addr);
		UART_SendString("bssid:["MACSTR"]\r",MAC2STR(mac_addr));
		UART_SendString("channel:%d\r",atbm_wifi_get_channel());

		atbm_wifi_get_config(&config);
		UART_SendString("rssi:%d\r",atbm_wifi_get_rssi());
		//UART_SendString("pwd:[%s]\r", config.password);
		UART_SendString("enctype:%s\n", get_keymgmt_str(config.key_mgmt));
		UART_Send_status(0);

        
#else //CONFIG_SHENGTENG
		UART_SendString("[STA mode] \n");
		UART_SendString("mac	:["MACSTR"] \n",MAC2STR(mac_addr));
		if(atbm_wifi_is_connect_ok()){
			UART_SendString("status	:[connect]\n");
		}
		else {
			UART_SendString("status	:[not connect]\n");
		}
		atbm_wifi_get_connected_ssid(ssid, &ssid_len);
		if (ssid[0] == 0xff)
			ssid[0] = 0;
		UART_SendString("ssid	:[%.*s] \n",ssid_len, ssid);
		
		atbm_wifi_get_connected_destAddr(mac_addr);
		UART_SendString("bssid	:["MACSTR"]\n",MAC2STR(mac_addr));
		UART_SendString("channel :%d \n",atbm_wifi_get_channel());
		
		atbm_wifi_get_config(&config);
		UART_SendString("rssi    :%d \n",atbm_wifi_get_rssi());
		//UART_SendString("pwd     :[%s] \n", config.password);
		UART_SendString("enctype :%s  \n", get_keymgmt_str(config.key_mgmt));
		UART_SendString("r_mode  :%s  \n", atbm_wifi_get_sta_work_mode());
		

#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
		if (atbm_wifi_is_iftype_ap_and_sta())
		{
			atbm_wifi_get_ap_mac_addr(mac_addr);
			UART_SendString("\n[AP mode] \n");
			UART_SendString("mac	:"MACSTR"\n",MAC2STR(mac_addr));
			UART_SendString("channel	:%d \n",atbm_wifi_get_channel());		
			atbm_wifi_get_ap_config(&config);
			UART_SendString("ssid	:[%.*s]\n",config.ssid_len, config.ssid);
			//UART_SendString("pwd	:[%s]\r", config.password);
			UART_SendString("enctype	:%s\n", get_keymgmt_str(config.key_mgmt));
		}
#endif	//CONFIG_APSTA_NAPT	

#endif	//CONFIG_SHENGTENG	
	}
	else {
		UART_SendString("WIFI MODE[%d] ERROR!!\n",atbm_wifi_get_iftype());
	}
}

/*
connect AP AT cmd
*************************************************************************************************************************
<type1>: "KEY_MGMT" 
			<values>: "NONE" "WEP" "WEP_SHARE" "WPA_PSK" "WPA2_PSK" "WPA_WPA2_PSK" "SAE"
<type2>: "PWD" 
			<values>: "xxxxxxxxxxxx"
<type3>: "KEYID" 
			<values>: "0" "1" "2" "3" //just support for WEP or WEP_SHARE
<type4>: "SSID" 
			<values>: "xxxAP"
*************************************************************************************************************************
example:
1. connect open AP:
	AT+WIFI_JOIN_AP KEY_MGMT NONE SSID wifi_test_ap15
2. connect wpa psk AP:
	AT+WIFI_JOIN_AP KEY_MGMT WPA_WPA2_PSK PWD 1234567890 SSID wifi_test_ap15

	AT+WIFI_JOIN_AP KEY_MGMT  WEP   PWD 12345 SSID wifi_test_ap29_2
*************************************************************************************************************************
*/
FLASH_FUNC void AT_WConnectTmp(char *pLine)
{
	if(!atbm_wifi_is_enabled()){
		wifi_printk(WIFI_ATCMD,"not support not enabled!\n");
		UART_Send_status(1);
		return;
	}
	//int tmpdata = 0;
	//char * str;
	if(atbm_wifi_is_iftype_station()){
		atbm_wifi_disconnect_call_task();
		AT_WifiConfig(pLine);
		atbm_wifi_connect_ap();
		//save to flash
	}
	
	UART_Send_status(0);
}
//AT+WIFI_FAST_JOIN_AP CHANNEL 1 KEY_MGMT WPA_WPA2_PSK PWD 1234567890 SSID wifi_test_ap15

FLASH_FUNC void AT_WConnectFast(char *pLine)
{
	uint32 channel=1;
	if(!atbm_wifi_is_enabled()){
		wifi_printk(WIFI_ATCMD,"not support not enabled!\n");
		UART_Send_status(1);
		return;
	}

	pLine = CmdLine_SkipSpace(pLine);

	wifi_printk(WIFI_ATCMD,"AT_WConnectFast %s\n",pLine);
	if (!memcmp("CHANNEL",pLine,strlen("CHANNEL")))
	{	
		char *str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &channel);
		wifi_printk(WIFI_ATCMD,"channel %d\n",channel);
	}
	else {
		wifi_printk(WIFI_ATCMD,"<err> need set channel!\n");
		UART_Send_status(1);
		return;
	}
	//int tmpdata = 0;
	//char * str;
	if(atbm_wifi_is_iftype_station()){
		atbm_wifi_disconnect_call_task();
		AT_WifiConfig(pLine);
		atbm_wifi_connect_ap_fast(channel);
		//save to flash
	}
	
	atbmwifi_flash_param_wificonfig_change_force();
	UART_Send_status(0);
}

/*
connect AP AT cmd
*************************************************************************************************************************
<type1>: "KEY_MGMT" 
			<values>: "NONE" "WEP" "WEP_SHARE" "WPA_PSK" "WPA2_PSK" "WPA_WPA2_PSK" "SAE"
<type2>: "PWD" 
			<values>: "xxxxxxxxxxxx"
<type3>: "KEYID" 
			<values>: "0" "1" "2" "3" //just support for WEP or WEP_SHARE
<type4>: "SSID" 
			<values>: "xxxAP"
*************************************************************************************************************************
example:
1. connect open AP:
	AT+WIFI_JOIN_AP KEY_MGMT NONE SSID wifi_test_ap15
2. connect wpa psk AP:
	AT+WIFI_JOIN_AP KEY_MGMT WPA_WPA2_PSK PWD 1234567890 SSID wifi_test_ap15

	AT+WIFI_JOIN_AP KEY_MGMT  WEP   PWD 12345 SSID wifi_test_ap29_2
*************************************************************************************************************************
*/
void AT_WConnect(char *pLine)
{	
	if(!atbm_wifi_is_enabled()){
		wifi_printk(WIFI_ATCMD,"not support not enabled!\n");
		UART_Send_status(1);
		return;
	}
	
	
	if(atbm_wifi_is_iftype_station()){
		atbm_wifi_disconnect_call_task();
		AT_WifiConfig(pLine);
		atbm_wifi_connect_ap();
		//save to flash
	}	
	else {
		UART_Send_status(-1);
		return;
	}
	atbmwifi_flash_param_wificonfig_change_force();
	
	UART_Send_status(0);
}

FLASH_FUNC void AT_WDisConnect(char *pLine)
{		
	UN_USED_PARAMS(*pLine);
	atbm_wifi_disconnect_call_task();
	atbmwifi_reason_event_indicate(WIFI_DISCONN_REASON, WIFI_HOST_DISCONNECT);
	UART_Send_status(0);
}

static int at_scan_array = 0;
static int at_scan_num = 0;

/*scan AP. the scan ap result will iot_printf auto*/
FLASH_FUNC void AT_WifiScan(char *Args)
{	
	int ret;
	
	UN_USED_PARAMS(*Args);
	atbmwifi_scan_printf(1);
	ret = atbm_wifi_scan();
	UART_Send_status(ret);
}
void atbm_wifi_scanRet_cb(struct atbmwifi_scan_result *scan_result)
{
	int i,j,k;
	int scanNum = 0;

	if(at_scan_num == 0){
		scanNum = scan_result->len;
	}else{
		scanNum = (scan_result->len > at_scan_num)? at_scan_num : scan_result->len;
	}

	if(at_scan_array){
		k = 0;
		for(j=0; j>-127; j--){
			for (i =0; i < scan_result->len; i++){
				if(scan_result->info[i].rssi == j){
					k ++;
#ifdef CONFIG_SHENGTENG
					UART_SendString("SSID: %.*s\r", scan_result->info[i].ssidlen,scan_result->info[i].ssid);	
					UART_SendString("channel %d\r", scan_result->info[i].channel); 
					UART_SendString("rssi %d\r", scan_result->info[i].rssi);
					UART_SendString("MAC "MACSTR"\r",MAC2STR(scan_result->info[i].bssid));
					if(k == scanNum){
						UART_SendString("ht[%d] wpa[%d] rsn[%d] enc[%d]\n", 
							scan_result->info[i].ht, scan_result->info[i].wpa, 
							scan_result->info[i].rsn,scan_result->info[i].encrypt);
					}else{
						UART_SendString("ht[%d] wpa[%d] rsn[%d] enc[%d]\r", 
							scan_result->info[i].ht, scan_result->info[i].wpa, 
							scan_result->info[i].rsn,scan_result->info[i].encrypt);
					}				
#else
					UART_SendString("SSID: %.*s\n", scan_result->info[i].ssidlen,scan_result->info[i].ssid);	
					UART_SendString("	  channel %d\n", scan_result->info[i].channel); 
					UART_SendString("	  rssi %d\n", scan_result->info[i].rssi);
					UART_SendString("	  MAC "MACSTR"\n",MAC2STR(scan_result->info[i].bssid));
					UART_SendString("	  ht[%d] wpa[%d] rsn[%d] enc[%d]\n", 
						scan_result->info[i].ht, scan_result->info[i].wpa, 
						scan_result->info[i].rsn,scan_result->info[i].encrypt);
#endif
					if(k >= scanNum){
						break;
					}
				}
			}
			if(k >= scanNum){
				break;
			}	
		}
	}else{
		for (i =0; i < scanNum; i++)
		{
#ifdef CONFIG_SHENGTENG
			UART_SendString("SSID: %.*s\r", scan_result->info[i].ssidlen,scan_result->info[i].ssid);	
			UART_SendString("channel %d\r", scan_result->info[i].channel); 
			UART_SendString("rssi %d\r", scan_result->info[i].rssi);
			UART_SendString("MAC "MACSTR"\r",MAC2STR(scan_result->info[i].bssid));
			if(i == (scanNum-1)){
				UART_SendString("ht[%d] wpa[%d] rsn[%d] enc[%d]\n", 
					scan_result->info[i].ht, scan_result->info[i].wpa, 
					scan_result->info[i].rsn,scan_result->info[i].encrypt);
			}else{
				UART_SendString("ht[%d] wpa[%d] rsn[%d] enc[%d]\r", 
					scan_result->info[i].ht, scan_result->info[i].wpa, 
					scan_result->info[i].rsn,scan_result->info[i].encrypt);
			}
#else
			UART_SendString("SSID: %.*s\n", scan_result->info[i].ssidlen,scan_result->info[i].ssid);	
			UART_SendString("	  channel %d\n", scan_result->info[i].channel); 
			UART_SendString("	  rssi %d\n", scan_result->info[i].rssi);
			UART_SendString("	  MAC "MACSTR"\n",MAC2STR(scan_result->info[i].bssid));
			UART_SendString("	  ht[%d] wpa[%d] rsn[%d] enc[%d]\n", 
				scan_result->info[i].ht, scan_result->info[i].wpa, 
				scan_result->info[i].rsn,scan_result->info[i].encrypt);
#endif
		}
	}
	
	UART_Send_status(0);

	at_scan_array = 0;
	at_scan_num = 0;
	atbmwifi_scan_printf(0);
}

#if SMARTCONFIG_SUPPORT
typedef struct smartcfg_scan_channel_struct
{
  unsigned char ch_num;
  unsigned char bssid[40][6];
  unsigned char channels[40];	
}st_scaned_channls;

st_scaned_channls *airkiss_scaned_chs = NULL;
unsigned char  atbm_wifi_get_scaned_ch(unsigned char *bssid)
{
	unsigned char ch = 0;
	int j;
	if(airkiss_scaned_chs == NULL)
	{
	  return 0; //invalid channel.
	}
	
	for(j =0; j < airkiss_scaned_chs->ch_num; j++)
	{
		if(memcmp(&airkiss_scaned_chs->bssid[j][0], bssid, 6) ==0)
		{
			ch =  airkiss_scaned_chs->channels[j];
			iot_printf("Get scanned ch:%d\n",ch);
			break;
		}				 
	}
	if(airkiss_scaned_chs != NULL)
	{
		free(airkiss_scaned_chs);
		airkiss_scaned_chs = NULL;
	}	
	return ch;  
}

FLASH_FUNC  void atbm_wifi_scanRet_cb_smartconfig(struct atbmwifi_scan_result *scan_result)
{
	int i = 0, j = 0;

	Console_SetPolling(1);
	if(airkiss_scaned_chs == NULL)
	{
		airkiss_scaned_chs = (st_scaned_channls *)malloc(sizeof(struct smartcfg_scan_channel_struct));	
		
		if(airkiss_scaned_chs!=NULL)
		{
			memset(airkiss_scaned_chs, '\0', sizeof(struct smartcfg_scan_channel_struct));
		}else
		{
			return;
		}
	}
	else
	{
		memset(airkiss_scaned_chs, '\0', sizeof(struct smartcfg_scan_channel_struct));
	}
	for (i =0; i < scan_result->len; i++)
	{

		if(airkiss_scaned_chs->ch_num >= 39)
		{
			break;
		}

		for(j =0; j < airkiss_scaned_chs->ch_num + 1; j++)
		{
			if(memcmp(&airkiss_scaned_chs->bssid[j][0], scan_result->info[i].bssid, 6) ==0)
			{
				break;
			}
			else{					  		
				memcpy(&airkiss_scaned_chs->bssid[airkiss_scaned_chs->ch_num][0],scan_result->info[i].bssid, 6);
				airkiss_scaned_chs->channels[airkiss_scaned_chs->ch_num] = scan_result->info[i].channel;	
				iot_printf("Scan add bssid0:0x%x, ch:%d ssid:%.*s \n", airkiss_scaned_chs->bssid[airkiss_scaned_chs->ch_num][0],scan_result->info[i].channel,scan_result->info[airkiss_scaned_chs->ch_num].ssidlen,scan_result->info[airkiss_scaned_chs->ch_num].ssid);
				airkiss_scaned_chs->ch_num++;
				break;
			}
		}
	}
	iot_printf("smart scan add num:%d\n", airkiss_scaned_chs->ch_num);
	Console_SetPolling(0);

}
#endif

//AT+WIFI_GET_SCANED
//AT+WIFI_GET_SCANED ARRAY
//AT+WIFI_GET_SCANED ARRAY NUM 10
//AT+WIFI_GET_SCANED NUM 10
FLASH_FUNC void AT_WifiScanResult(char *pLine)
{	
	char *str;
	int ret;
	
	if (!memcmp("ARRAY",pLine,strlen("ARRAY"))){
		at_scan_array = 1;
		CmdLine_GetToken(&pLine);
	}else{
		at_scan_array = 0;
	}
	
	if (!memcmp("NUM",pLine,strlen("NUM"))){
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, (u32 *)&at_scan_num);
	}else{
		at_scan_num = 0;
	}
	
	ret = atbm_wifi_process_scan_result(atbm_wifi_scanRet_cb);
	if(ret){
		UART_Send_status(ret);
	}
}

#define CONFIG_SMART_CFG_STK_SIZE 2048
#define CONFIG_SMART_CFG_THREAD_PRIORITY CONFIG_WORK_QUEUE_PRIORITY
uint32 AT_smart_config_flag = 0;
extern u8 ap_touch;

#if SMARTCONFIG_SUPPORT
extern int smartConfigLinkedNotify_sample(void);
FLASH_FUNC void  smart_cfg_thread(void *param)
{
	int i = 0;
	unsigned int timestamp_ms, timeMid_ms;
	NOT_USED_POINTER(param);
	timeMid_ms = hal_time_get();
	while((AT_smart_config_flag & (SMART_EXIT_PRE|SMART_START|SMART_EXITED)) == SMART_START) //atbm_wifi_wait_get_ipaddr_ok is 10s blocking function.
	{
		if((atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok()))  //atbm_wifi_wait_get_ipaddr_ok is blocking function.
		{
#ifdef CONFIG_8266_AT_CMD
				UART_TSPT_SendStr("smartconfig connected wifi\n");
				UART_TSPT_SendStr("WIFI CONNECTED\n");
				UART_TSPT_SendStr("WIFI GOT IP\n");
#endif		
				iot_printf("\nsmartconfig_notify...\n");
				smartConfigLinkedNotify_sample();
				break;
		}
		hal_sleep(100);
		timestamp_ms = hal_time_get();
		//iot_printf("smartconfig_timeout i:%d time:%d...\n", i, timestamp_ms);
		//if(timestamp_ms > (time_ms + 180000))
		//{
		//	atbm_wifi_smart_config_stop();
		//	break;
		//}
		
		if ((timestamp_ms > (timeMid_ms + 60000)) || (((timeMid_ms + 60000) > timeMid_ms) && (timeMid_ms > timestamp_ms)))
		{
			timeMid_ms = timestamp_ms;
			if(AT_smart_config_flag & SMART_SUCCESS){
				continue;
			}
			atbm_wifi_smart_config_stop();
			hal_sleep(1000);
			
			iot_printf("\n########\n########  smartconfig_restart ########\n########\n");
			atbm_wifi_smart_config_start(ATBM_SMARTCONF_CONFIGURE);
			hal_sleep(100);
		}
	}
	if(airkiss_scaned_chs != NULL)
	{
		free(airkiss_scaned_chs);
		airkiss_scaned_chs = NULL;
	}	
	
	AT_smart_config_flag |= SMART_EXITED;
	iot_printf("smartconfig_end...\n");
}
FLASH_FUNC void smart_cfg_event_success(void)
{
	AT_smart_config_flag |= SMART_SUCCESS;
#ifdef CONFIG_8266_AT_CMD
	{
		struct atbmwifi_configure config;
		atbm_wifi_get_config(&config);
		UART_SendString("Smartconfig type:%d\nSmart get wifi info\nssid:%.*s\npassword:%s\n", NEW_AIRKISS, config.ssid_len, config.ssid, config.password);
	}
#endif
}

FLASH_FUNC void smart_cfg_monitor_thread(char *pLine)
{
   	sys_thread_new("smart_monitor_thread", smart_cfg_thread, pLine,CONFIG_SMART_CFG_STK_SIZE,CONFIG_SMART_CFG_THREAD_PRIORITY);
}
FLASH_FUNC int AT_SmartStart_Proc(char *Args)
{	
	int ret = -1;
	int loop = 10, loop2= 5;
	UN_USED_PARAMS(*Args);
	//iot_printf("flag:%d", AT_smart_config_flag);
	if (ap_touch != 0)
	{
		iot_printf("aptouch started already\n");
#ifndef CONFIG_8266_AT_CMD
		UART_Send_status(1);
#endif
		return -1;
	}
	if (!atbm_wifi_is_iftype_station())
	{
		atbm_wifi_change_mode(0);
		hal_sleep(300);
	}
	if(AT_smart_config_flag & SMART_START)
	{
		iot_printf("smart_config started already, wait done or 180s timeout...\n");
#ifndef CONFIG_8266_AT_CMD
		UART_Send_status(1);
#endif		
	}else
	{    
#ifndef CONFIG_8266_AT_CMD
		UART_Send_status(0);
#endif
		/*first can ssid and BSSID for fix from DS channel detection.*/
		atbm_wifi_disconnect_call_task();
		hal_sleep(100);
		 
		do{
			if(atbm_wifi_is_smartconfig_enable()){
				break;
			}
			if(atbm_wifi_scan() == 0)
			{
				hal_sleep(200);
				while(atbm_wifi_scan_is_done() == -1){
					//iot_printf("wait scan done1\n");
					hal_sleep(500);
					loop--;
					if (loop <= 0)
					{
						iot_printf("smart_config scan timeout\n");
						break;
					}
				}
				atbm_wifi_process_scan_result(atbm_wifi_scanRet_cb_smartconfig);
				break;
			}
			else
			{
				hal_sleep(1000);
			}
			loop2--;
			if (loop2 <=0)
				break;
		}while(1);
		iot_printf("smartconfig start...\n");
		iot_boot_volatile_save_flag.valid_wifi_param = BOOT_VALID_FLAG;
		atbmwifi_RegisterEventHandler(WIFI_SMARTCONFIG_SUCCESS, smart_cfg_event_success);
		AT_smart_config_flag = SMART_START;
		smart_cfg_monitor_thread(Args);
		atbm_wifi_smart_config_start(ATBM_SMARTCONF_CONFIGURE);
		ret = 0;
	}
	return ret;
}

FLASH_FUNC void AT_SmartConfigStart(char *Args)
{	
	//UN_USED_PARAMS(*Args);
	int ret;
	ret = AT_SmartStart_Proc(Args);
}
FLASH_FUNC void AT_SmartStop_Proc(char *Args)
{	
	int loop = 20;
	UN_USED_PARAMS(*Args);
#ifdef CONFIG_8266_AT_CMD
	iot_boot_volatile_save_flag.valid_wifi_param = 0;
#endif	

	//atbmwifi_RegisterEventHandler(WIFI_SMARTCONFIG_SUCCESS, NULL);
	atbm_wifi_smart_config_stop();
	if ((AT_smart_config_flag & SMART_START) == 0)
	{
		AT_smart_config_flag = 0;
		return;
	}
	AT_smart_config_flag |= SMART_EXIT_PRE;

	while((AT_smart_config_flag & SMART_EXITED) == 0)
	{
		hal_sleep(200);
		loop--;
		if (loop == 0){
			iot_printf("ATSmartStop timeout\n");
			break;
		}
	}
	AT_smart_config_flag = 0;  /*for AT command thread */
}
FLASH_FUNC void AT_SmartConfigStop(char *Args)
{	
	AT_SmartStop_Proc(Args);
	UART_Send_status(0);
}
#endif

/*添加了设置fix发送rate */
/*
#define RATE_INDEX_B_1M           		0
#define RATE_INDEX_B_2M           		1
#define RATE_INDEX_B_5_5M         		2
#define RATE_INDEX_B_11M          		3
#define RATE_INDEX_PBCC_22M       		4     // not supported/unused
#define RATE_INDEX_PBCC_33M       		5     // not supported/unused
#define RATE_INDEX_A_6M           		6
#define RATE_INDEX_A_9M           		7
#define RATE_INDEX_A_12M          		8
#define RATE_INDEX_A_18M          		9
#define RATE_INDEX_A_24M          		10
#define RATE_INDEX_A_36M          		11
#define RATE_INDEX_A_48M          		12
#define RATE_INDEX_A_54M          		13
#define RATE_INDEX_N_6_5M         		14
#define RATE_INDEX_N_13M          		15
#define RATE_INDEX_N_19_5M        		16
#define RATE_INDEX_N_26M          		17
#define RATE_INDEX_N_39M          		18
#define RATE_INDEX_N_52M          		19
#define RATE_INDEX_N_58_5M        		20
#define RATE_INDEX_N_65M          		21
#define RATE_INDEX_N_MCS32_6M     		22
#define RATE_INDEX_HE_MCSER0			23
#define RATE_INDEX_HE_MCSER1			24
#define RATE_INDEX_HE_MCSER2            25
#define RATE_INDEX_HE_MCS0              26
#define RATE_INDEX_HE_MCS1              27
#define RATE_INDEX_HE_MCS2              28
#define RATE_INDEX_HE_MCS3              29
#define RATE_INDEX_HE_MCS4              30
#define RATE_INDEX_HE_MCS5              31
#define RATE_INDEX_HE_MCS6              32
#define RATE_INDEX_HE_MCS7              33
#define RATE_INDEX_HE_MCS8              34
#define RATE_INDEX_HE_MCS9              35
#define RATE_INDEX_HE_MCS10             36
#define RATE_INDEX_HE_MCS11             37
*/
FLASH_FUNC void AT_WifiFixTxRate(char *Args)
{
	uint32 hw_fix_rate_id =0;

	CmdLine_GetInteger(&Args, &hw_fix_rate_id);
	if ((hw_fix_rate_id == 0xff) || (hw_fix_rate_id <= 46/* NUM_RATE_INDICES*/))
	{
		set_fixed_rate(hw_fix_rate_id, false);
		iot_printf("FixTxRate %d\n",hw_fix_rate_id);
	}
	else
	{
		iot_printf("not support rate!\n");
		iot_printf("B_1M   =0 \n");
		iot_printf("B_2M   =1 \n");
		iot_printf("B_5.5M =2 \n");
		iot_printf("B_11M  =3 \n");
		iot_printf("A_6M   =6 \n");
		iot_printf("A_9M   =7 \n");
		iot_printf("A_12M  =8 \n");
		iot_printf("A_18M  =9 \n");
		iot_printf("A_24M  =10\n");
		iot_printf("A_36M  =11\n");
		iot_printf("A_48M  =12\n");
		iot_printf("A_54M  =13\n");
		iot_printf("N_6.5M =14\n");
		iot_printf("N_13M  =15\n");
		iot_printf("N_19.5M=16\n");
		iot_printf("N_26M  =17\n");
		iot_printf("N_39M  =18\n");
		iot_printf("N_52M  =19\n");
		iot_printf("N_58.5M=20\n");
		iot_printf("N_65M  =21\n");
		iot_printf("HE_MCSER0  =23\n");
		iot_printf("HE_MCSER1  =24\n");
		iot_printf("HE_MCSER2  =25\n");
		iot_printf("HE_MCS0  =26 ...\n");
		iot_printf("HE_MCS11  =37\n");
		iot_printf("VHT_MCS0  =38\n");
		iot_printf("VHT_MCS9  =47\n");
		iot_printf("FREE   =255\n");
	}
}

//AT+WIFI_RCT
//与固定速率的区分开，这个at cmd只是设置速率控制的最高速率,并不固定速率不降
FLASH_FUNC void AT_WifiFixRateControl(char *Args)
{
	uint32 hw_fix_rate_id =0;

	CmdLine_GetInteger(&Args, &hw_fix_rate_id);
	if ((hw_fix_rate_id == 0xff) || (hw_fix_rate_id <= 37/* NUM_RATE_INDICES*/))
	{
		set_fixed_rate(hw_fix_rate_id, true);
		iot_printf("FixRateControl %d\n",hw_fix_rate_id);
	}
	else
	{
		iot_printf("not support rate!\n");
		iot_printf("B_1M   =0 \n");
		iot_printf("B_2M   =1 \n");
		iot_printf("B_5.5M =2 \n");
		iot_printf("B_11M  =3 \n");
		iot_printf("A_6M   =6 \n");
		iot_printf("A_9M   =7 \n");
		iot_printf("A_12M  =8 \n");
		iot_printf("A_18M  =9 \n");
		iot_printf("A_24M  =10\n");
		iot_printf("A_36M  =11\n");
		iot_printf("A_48M  =12\n");
		iot_printf("A_54M  =13\n");
		iot_printf("N_6.5M =14\n");
		iot_printf("N_13M  =15\n");
		iot_printf("N_19.5M=16\n");
		iot_printf("N_26M  =17\n");
		iot_printf("N_39M  =18\n");
		iot_printf("N_52M  =19\n");
		iot_printf("N_58.5M=20\n");
		iot_printf("N_65M  =21\n");
		iot_printf("HE_MCSER0  =23\n");
		iot_printf("HE_MCSER1  =24\n");
		iot_printf("HE_MCSER2  =25\n");
		iot_printf("HE_MCS0  =26 ...\n");
		iot_printf("HE_MCS11  =37\n");
		iot_printf("FREE   =255\n");
	}
}

FLASH_FUNC void AT_WifiCtsEnable(char *Args)
{

	uint32 enable =0;
	
    CmdLine_GetInteger(&Args, &enable);
	iot_printf("LMAC_SetCtsToSelf_Enable %d\n",enable);

	LMAC_SetCtsToSelf_Enable(0,enable);
}

//AT+WIFI_RTS_THRESHOLD 100
FLASH_FUNC void AT_WifiRtsEnable(char *Args)
{

	uint32 enable =0;
	
    CmdLine_GetInteger(&Args, &enable);
	iot_printf("LMAC_SetRTSThresholds %d\n",enable);

	LMAC_SetRTSThreshold(0,enable);
}

extern void low_level_init(struct netif *netif);

FLASH_FUNC void wifi_set_ip_params(unsigned char mode,  unsigned char savaflag)	
{  
	LOCK_TCPIP_CORE();
	dhcp_stop(atbm_wifi_get_netdev());
	//set  IP address     
	netif_set_addr(atbm_wifi_get_netdev(),
		(ip4_addr_t *)&ip_params_user_set.static_ipaddr,
		(ip4_addr_t *)&ip_params_user_set.static_ipmask,
		(ip4_addr_t *)&ip_params_user_set.static_gwaddr);
	low_level_init(atbm_wifi_get_netdev());
	
	//AP DHCPD restart if opened
	if(mode == NL80211_IFTYPE_AP)
	{
		atbmwifi_disable_dhcp_server();
		atbmwifi_enable_dhcp_server();
	}else
	{		
		iot_boot_volatile_sect.STA_tcpip_param.static_ip = 1;
		netif_set_up(atbm_wifi_get_netdev());
	}
	UNLOCK_TCPIP_CORE();
	if(mode == NL80211_IFTYPE_AP)
	{	
		memcpy((unsigned char *)&iot_boot_volatile_sect.AP_tcpip_param,   (unsigned char *)&ip_params_user_set, sizeof(ip_params_user_set));
		/* iot_printf("Ip params: IP:%x %x GW:%x %x\n",iot_boot_volatile_sect.AP_tcpip_param.iot_connect_ip[0], iot_boot_volatile_sect.AP_tcpip_param.iot_connect_ip[1], \
			iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr[0], iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr[1]);
			*/
		
	}
	else       	
	{
		memcpy((unsigned char *)&iot_boot_volatile_sect.STA_tcpip_param,   (unsigned char *)&ip_params_user_set, sizeof(ip_params_user_set));
		/*iot_printf("Ip params: IP:%x %x GW:%x %x\n",iot_boot_volatile_sect.STA_tcpip_param.iot_connect_ip[0], iot_boot_volatile_sect.STA_tcpip_param.iot_connect_ip[1], \
			iot_boot_volatile_sect.STA_tcpip_param.static_gwaddr[0], iot_boot_volatile_sect.STA_tcpip_param.static_gwaddr[1]);
			*/
	}	

	if(savaflag){
		if(mode == NL80211_IFTYPE_AP){
			atbmwifi_flash_param_apipconfig_change();
		}else{
			atbmwifi_flash_param_staipconfig_change();
		}	
	}
}

#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
FLASH_FUNC void wifi_set_ap_ip_params(unsigned char mode,  unsigned char savaflag)	
{  
	LOCK_TCPIP_CORE();
	dhcp_stop(atbm_wifi_get_ap_netdev());
	//set  IP address     
	netif_set_addr(atbm_wifi_get_ap_netdev(),
		(ip4_addr_t *)&ip_params_user_set.static_ipaddr,
		(ip4_addr_t *)&ip_params_user_set.static_ipmask,
		(ip4_addr_t *)&ip_params_user_set.static_gwaddr);
	low_level_init(atbm_wifi_get_ap_netdev());
	
	//AP DHCPD restart if opened
	atbmwifi_disable_dhcp_server();
	atbmwifi_enable_dhcp_server();
	UNLOCK_TCPIP_CORE();

	memcpy((unsigned char *)&iot_boot_volatile_sect.AP_tcpip_param,   (unsigned char *)&ip_params_user_set, sizeof(ip_params_user_set));
	/* iot_printf("Ip params: IP:%x %x GW:%x %x\n",iot_boot_volatile_sect.AP_tcpip_param.iot_connect_ip[0], iot_boot_volatile_sect.AP_tcpip_param.iot_connect_ip[1], \
	iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr[0], iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr[1]);
	*/
		
	if(savaflag){
		atbmwifi_flash_param_apipconfig_change();	
	}
}
#endif

FLASH_FUNC int wifi_set_mac(unsigned char *mac_buf, unsigned char savaflag)	
{	 

	atbm_wifi_set_mac_addr(mac_buf);	 //Here using the same interface function, will update when AP+station supported.

	if(savaflag)
	{
		//update MAC address to flash etc  
		iot_boot_volatile_sect.boot_param.b_usedMacaddr = 1;
		memcpy(iot_boot_volatile_sect.boot_param.wifiMacaddr, mac_buf, 6);	
		atbmwifi_flash_param_bootconfig_change();	
	}
	return 0;
}




FLASH_FUNC void AT_WifiSoftAPCfg(char *pLine)
{	
	UN_USED_PARAMS(*pLine);
}




FLASH_FUNC void AT_ChannelSetTmp(char *pLine)
{	
	
	int ret = 0;
	int channel_no = 0; 
	
	ret  = parse_channel_no_cmd(pLine, &channel_no);
	if(!ret)
	{
		atbm_wifi_set_channel((u8)channel_no);
	  	wifi_printk(WIFI_ATCMD, "channel_no :%d\n", channel_no);
		//iot_boot_volatile_sect.wifi_param.channel_no = (u8)channel_no;
	 	//atbmwifi_flash_param_wificonfig_change();
	}	
	UART_Send_status(ret);
}	

FLASH_FUNC void AT_ChannelSet(char *pLine)
{	

	int ret = 0;
	int channel_no = 0;	
	
	ret  = parse_channel_no_cmd(pLine, &channel_no);
    if(!ret)
    {
    	atbm_wifi_set_channel((u8)channel_no);
  	  iot_boot_volatile_sect.wifi_param.channel_no = (u8)channel_no;
     wifi_printk(WIFI_ATCMD, "iot_boot_volatile_sect.wifi_param.channel_no :%d\n", iot_boot_volatile_sect.wifi_param.channel_no);
	
      atbmwifi_flash_param_wificonfig_change_force();
    }	
	UART_Send_status(ret);
}	
FLASH_FUNC void AT_CountryIdSetTmp(char *pLine)
{	
  	int ret = 0;	
	int country_id = 0;
	
	ret  = parse_country_code_cmd(pLine, &country_id);
	 
	UART_Send_status(ret);
}
//AT+WIFI_COUNTRY CODE CN
FLASH_FUNC void AT_CountryIdSet(char *pLine)
{	
	
	int ret = 0;
	int country_id = 0;	
	
	ret  = parse_country_code_cmd(pLine, &country_id);
    if(!ret)
    {
    	iot_boot_volatile_sect.wifi_param.country_id = (u8)country_id;
		 wifi_printk(WIFI_ATCMD, "iot_boot_volatile_sect.wifi_param.country_id :%d\n", iot_boot_volatile_sect.wifi_param.country_id );
     	atbmwifi_flash_param_wificonfig_change_force();
    }	
	UART_Send_status(ret);
}

FLASH_FUNC void AT_CountryIdGet(char *pLine)
{	
	int country_id  = atbm_wifi_get_country();
	if(country_id < country_MAX){
		UART_SendString("+OK=%s\n",get_country_str(country_id));
	}
	else {
		UART_Send_status(HAL_ERR_UNAVAILABLE);
	}
}



FLASH_FUNC void AT_RestoreMacSet(char *pLine)
{		
	UN_USED_PARAMS(*pLine);
	int ret = 0;
	
	ret = atbm_wifi_use_efuse_mac();
	if (ret == 0)
	{
		iot_boot_volatile_sect.boot_param.b_usedMacaddr = 0;	
		atbmwifi_flash_param_bootconfig_change();	
	}
	UART_Send_status(ret);
}

int parse_mac_cmd(char *pLine, unsigned char *buf);
FLASH_FUNC void AT_ApMacSet(char *pLine)
{		
	unsigned char mac_addr[6] = {0};
	int ret = 0;
	ret = parse_mac_cmd(pLine, mac_addr);

	if(!ret)
	{	 	
		wifi_set_mac(mac_addr,FLASH_SAVA_FLAG);			
	}
	UART_Send_status(ret);
}

 

FLASH_FUNC void AT_ApMacSetTmp(char *pLine)
{	
	unsigned char mac_addr[6] = {0};
	int ret = 0;
	ret = parse_mac_cmd(pLine, mac_addr);
	if(!ret)
	{
	  wifi_set_mac(mac_addr,  FLASH_UNSAVA_FLAG);	
	}
	UART_Send_status(ret);
}




FLASH_FUNC void AT_StaMacSet(char *pLine)
{	
	unsigned char mac_addr[6] = {0};
	int ret = 0;
	ret = parse_mac_cmd(pLine, mac_addr);

	if(!ret)
	{
		wifi_set_mac(mac_addr, FLASH_SAVA_FLAG);			
	}
	UART_Send_status(ret);
}


FLASH_FUNC void AT_StaMacSetTmp(char *pLine)
{	
	unsigned char mac_addr[6] = {0};
	int ret = 0;
	
	ret = parse_mac_cmd(pLine, mac_addr);

	if(!ret)
	{
		wifi_set_mac(mac_addr, FLASH_UNSAVA_FLAG);			
	}
	UART_Send_status(ret);
}




FLASH_FUNC void AT_ApIpSet(char *pLine)
{	
	int ret = 0;
 	ret =parse_ip_cmd(pLine);
	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_AP_tcpip_param = BOOT_VALID_FLAG;
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
		if (atbm_wifi_is_iftype_ap_and_sta())
		{
			wifi_set_ap_ip_params(NL80211_IFTYPE_AP,  FLASH_SAVA_FLAG);
		}else
		{
			wifi_set_ip_params(NL80211_IFTYPE_AP,  FLASH_SAVA_FLAG);
		}
#else
		wifi_set_ip_params(NL80211_IFTYPE_AP,  FLASH_SAVA_FLAG);
#endif
	}
	UART_Send_status(ret);
}


FLASH_FUNC void AT_DnsSet(char *pLine)
{	
	int ret = 0;

	ret = parse_dns_cmd(pLine);
	if(!ret)
	{	
		fresh_dns_static();
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = BOOT_VALID_FLAG;
		atbmwifi_flash_param_staipconfig_change();
	}
	UART_Send_status(ret);
}

FLASH_FUNC void AT_DnsGet(char *pLine)
{
	const ip_addr_t *dns1=NULL; 
	const ip_addr_t *dns2=NULL;
	char str1[IPADDR_STRLEN_MAX] = {0};
	char str2[IPADDR_STRLEN_MAX] = {0};

	dns1 = dns_getserver(0);
	dns2 = dns_getserver(1);
	if((dns1==NULL) || (dns2==NULL)){
		UART_Send_status(1);
		return;
	}
	
	memcpy(str1, ipaddr_ntoa(dns1), IPADDR_STRLEN_MAX);
	memcpy(str2, ipaddr_ntoa(dns2), IPADDR_STRLEN_MAX);

	UART_SendString("STATIC: %d, DNS1: %s, DNS2: %s\n", 
					iot_boot_volatile_sect.STA_tcpip_param.static_dns, 
					str1, str2);
	
	UART_Send_status(0);
}


FLASH_FUNC void AT_ApIpSetTmp(char *pLine)
{		
	int ret = 0;
	ret =parse_ip_cmd(pLine);

	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_AP_tcpip_param = 0;
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
		if (atbm_wifi_is_iftype_ap_and_sta())
		{
			wifi_set_ap_ip_params(NL80211_IFTYPE_AP,  FLASH_UNSAVA_FLAG);
		}else
		{
			wifi_set_ip_params(NL80211_IFTYPE_AP,  FLASH_UNSAVA_FLAG);
		}
#else
		wifi_set_ip_params(NL80211_IFTYPE_AP,  FLASH_UNSAVA_FLAG);
#endif
	}
	UART_Send_status(ret);
}

FLASH_FUNC void AT_StaIpSet(char *pLine)
{	

	int ret = 0;	
	ret = parse_ip_cmd(pLine);

	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = BOOT_VALID_FLAG;
		wifi_set_ip_params(NL80211_IFTYPE_STATION,  FLASH_SAVA_FLAG);
	}
	UART_Send_status(ret);
}


FLASH_FUNC void AT_StaIpSetTmp(char *pLine)
{	
	int ret = 0;
	ret =parse_ip_cmd(pLine);
	
	if(!ret)
	{
		iot_boot_volatile_save_flag.valid_STA_tcpip_param = 0;
		wifi_set_ip_params(NL80211_IFTYPE_STATION,  FLASH_UNSAVA_FLAG);
	}
	UART_Send_status(ret);
}



FLASH_FUNC void AT_WifiSetModeTmp(char *pLine)
{	
	int ret = 0;

	AT_WifiModeChange(pLine);

	UART_Send_status(ret);

}
FLASH_FUNC void AT_WifiSetMode(char *pLine)
{	
	//unsigned char wifi_mode = 0;

	int ret = 0;

	if (!memcmp("AP_MODE",pLine,strlen("AP_MODE")))	{	
		iot_printf("set Ap mode\n");	
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;
	}
	else if(!memcmp("STA_MODE",pLine,strlen("STA_MODE"))){
		iot_printf("set sta mode\n");
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_sta;
	}
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
	else if (!memcmp("APSTA_MODE",pLine,strlen("APSTA_MODE")))	{
		iot_printf("set ap+sta mode\n");
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_apsta;
	}
#endif
	else	{
		UART_Send_status(-1);
		return;
	}		
	
	flash_param_get_wifi_config(iot_boot_volatile_sect.default_wifi_mode);
	atbmwifi_flash_param_wificonfig_change_force();	
	AT_WifiModeChange(pLine);	
	/*
	if(!ret)
	{
	atbm_wifi_change_mode(wifi_mode);
	}*/
	UART_Send_status(ret);
}

#if CONFIG_APSTA_NAPT
FLASH_FUNC void AT_WifiApConfig(char *pLine)
{
	uint32 tmpdata = 0;
	char * str;
	u32 password_ascii[33];	
	u8 key_mgmt =0;
	u8 password_len = 0;
	u8 *password = 0;
	u8 key_id = 0;
	u8 *ssid = 0;
	u8 ssid_len = 0;
	u8 bssid[6];

	memset(bssid, 0, 6);
	
	pLine = CmdLine_SkipSpace(pLine);

	//wifi_printk(WIFI_ATCMD,"\nAT_WifiConfig %s\n",pLine);
	if (!memcmp("KEY_MGMT",pLine,strlen("KEY_MGMT")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		//wifi_printk(WIFI_ATCMD,"KEY_MGMT %s\n",str);
		//
		key_mgmt = do_config_keymgmt(str);
	}else
	{
		p_err("KEY_MGMT err(NULL)!\n");
		return;
	}
	
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PWD",pLine,strlen("PWD")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		//
		switch(key_mgmt){

			case KEY_WPA:
			case KEY_WPA2:
				if((tmpdata<8)||(tmpdata>=64)){

					p_err("keylen err(%d)!\n",tmpdata);
					return;
				}
				break;

			case KEY_WEP:
			case KEY_WEP_SHARE:
				if((tmpdata!=5)&&(tmpdata!=13)&&(tmpdata!=10)&&(tmpdata!=26)){

					p_err("keylen err! need len=5 or 13 ,but now[%d]\n",tmpdata);
					return;
				}
				//todo add hex mode
				if((tmpdata==10)||(tmpdata==26)){
					//hex to ascii
					hexstr2bin( (u8 *)password_ascii,str,tmpdata);
					str = (char*)password_ascii;
					tmpdata = tmpdata/2;
				}
				break;
			case KEY_NONE:
			default:
				p_err("key mgmt err!\n");
				return;
				//break;

		}
		
		password = (u8 *)str;
		password_len = tmpdata;
	}
	
	if ((key_mgmt > KEY_NONE) && (password_len == 0))
	{
		p_err("key mgmt err!\n");
		return;
	}
	
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("KEYID",pLine,strlen("KEYID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		//
		CmdLine_GetInteger(&str, &tmpdata);
		wifi_printk(WIFI_ATCMD,"KEYID %d %s\n",tmpdata,str );
		//
		switch(key_mgmt){

			case KEY_WEP:
			case KEY_WEP_SHARE:
				key_id = tmpdata;
				if(/*(key_id<0)||*/(key_id>3)){
					p_err("keyid err!\n");
					return;
				}
				break;
			case KEY_WPA:
			case KEY_WPA2:
			case KEY_NONE:
			default:
				p_err("key mgmt err!\n");
				return;
				//break;

		}
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("SSID",pLine,strlen("SSID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		//wifi_printk(WIFI_ATCMD,"PWD1str %s pLine %s\n",str,pLine);
		//wifi_printk(WIFI_ATCMD,"PWD2str %s\n",str);
		//
		tmpdata = strlen(str);
		if((tmpdata <1)||(tmpdata > 32)){

			p_err("ssid err!\n");
			return;
		}
		ssid = (u8 *)str;
		ssid_len = tmpdata;
		wifi_printk(WIFI_ATCMD,"ssid_len %.*s\n",ssid_len,ssid );
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("BSSID",pLine,strlen("BSSID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken_String(&pLine);
		tmpdata = strlen(str);
		if((tmpdata != 17)){

			p_err("bssid err!\n");
			return;
		}
		str2mac(str, bssid);
		wifi_printk(WIFI_ATCMD,"bssid "MACSTR"\n",MAC2STR(bssid));
	}

	if (ssid_len == 0)
	{
		p_err("ssid err(NULL)!\n");
		return;
	}

	atbm_wifi_set_ap_config(ssid, ssid_len, password, password_len, key_mgmt, key_id, bssid);
}
#endif //CONFIG_APSTA_NAPT

/*
AP config AT cmd
*************************************************************************************************************************
<type1>: "KEY_MGMT" 
			<values>: "NONE" "WEP" "WEP_SHARE" "WPA_PSK" "WPA2_PSK" "WPA_WPA2_PSK"
<type2>: "PWD" 
			<values>: "xxxxxxxxxxxx"
<type3>: "KEYID" 
			<values>: "0" "1" "2" "3" //just support for WEP or WEP_SHARE
<type4>: "SSID" 
			<values>: "xxxAP"
*************************************************************************************************************************
example:
1. connect open AP:
	AT+WIFI_AP_CFG KEY_MGMT NONE SSID atbm_iot_ap_open
2. connect wpa psk AP:
	AT+WIFI_AP_CFG KEY_MGMT WPA_WPA2_PSK PWD 1234567890 SSID wifi_test_ap15

	AT+WIFI_AP_CFG KEY_MGMT  WEP   PWD 12345 SSID wifi_test_ap29_2
*************************************************************************************************************************
*/

FLASH_FUNC void AT_WifiApfg(char *pLine)
{	
	int ret = 0;
	
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
	if (atbm_wifi_is_iftype_ap_and_sta())
	{
		flash_param_get_wifi_config(flash_default_wifi_mode_apsta);
		AT_WifiApConfig(pLine);
		if(!ret){
			atbm_wifi_change_wifimode(flash_default_wifi_mode_apsta);
			atbmwifi_flash_param_wificonfig_change_force();	
		}
	}else
	{
		flash_param_get_wifi_config(flash_default_wifi_mode_ap);
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;	
		
		AT_WifiConfig(pLine);

		atbm_wifi_change_wifimode(flash_default_wifi_mode_ap);
		
		atbmwifi_flash_param_wificonfig_change_force();	
	}
	
#else //CONFIG_APSTA_NAPT
	if(!ret)
	{
		if(atbm_wifi_is_iftype_station()){
			atbm_wifi_stop_station_call_task();
		}
		else {
			atbm_wifi_stopap_call_task();
		}
		flash_param_get_wifi_config(flash_default_wifi_mode_ap);
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;	
		
		AT_WifiConfig(pLine);

		atbm_wifi_startap_call_task();
		
		//iot_printf("set Ap mode to flash\n",iot_boot_volatile_sect.valid_wifi_param);
		//must save bootconfig and wifi config
		iot_boot_volatile_sect.valid_wifi_param= BOOT_VALID_FLAG;
		atbmwifi_flash_param_wificonfig_change_force();	
	}
#endif //CONFIG_APSTA_NAPT
	UART_Send_status(ret);
}
FLASH_FUNC void AT_WifiApfgTmp(char *pLine)
{	
	int ret = 0;
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
	if (atbm_wifi_is_iftype_ap_and_sta())
	{
		flash_param_get_wifi_config(flash_default_wifi_mode_apsta);
		AT_WifiApConfig(pLine);
		if(!ret)
		{
			atbm_wifi_change_wifimode(flash_default_wifi_mode_apsta);
		}
	}else
	{
		flash_param_get_wifi_config(flash_default_wifi_mode_ap);
		AT_WifiConfig(pLine);
		atbm_wifi_change_wifimode(flash_default_wifi_mode_ap);
	}
#else
	flash_param_get_wifi_config(flash_default_wifi_mode_ap);
	AT_WifiConfig(pLine);
	if(!ret)
	{
		if(atbm_wifi_is_iftype_station()){
			atbm_wifi_stop_station_call_task();
		}
		else {
			atbm_wifi_stopap_call_task();
		}

		atbm_wifi_startap_call_task();
	}
#endif
	UART_Send_status(ret);
}		

FLASH_FUNC void AT_WifiStaList(char *pLine)
{	
	struct atbmwifi_stainfo info[5]={0};  
	int i;
	int realsta_num = 0;
	UN_USED_PARAMS(*pLine);
	//support num of station is 4
	realsta_num = atbm_wifi_get_sta_info(info, 5);
	for (i = 0; i < realsta_num; i++)
	{
		UART_SendString("No[%d]. station mac %02x:%02x:%02x:%02x:%02x:%02x connected\n", i,
			info[i].macAddr[0],info[i].macAddr[1],info[i].macAddr[2],info[i].macAddr[3],
			info[i].macAddr[4],info[i].macAddr[5]);
	}	
}	


FLASH_FUNC void AT_wmode()
{
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
	if(atbm_wifi_is_iftype_only_sta()){
		UART_TSPT_SendStr("+ok=STA\n");
	}else if(atbm_wifi_is_iftype_only_ap()){
		UART_TSPT_SendStr("+ok=AP\n");
	}else if(atbm_wifi_is_iftype_ap_and_sta()){
		UART_TSPT_SendStr("+ok=APSTA\n");
	}
#else //not CONFIG_APSTA_NAPT
   if(atbm_wifi_is_iftype_ap())
   {
	   UART_TSPT_SendStr("+ok=AP\n");
   }
   else  if(atbm_wifi_is_iftype_station())
   {
	   UART_TSPT_SendStr("+ok=STA\n");
   }
#endif //CONFIG_APSTA_NAPT
}

FLASH_FUNC void AT_WifiETF_Send_singleTone(char *pLine)
{
	int channel;
	int flag = 0;
	//hal_uart_dbg_open();

	if (CmdLine_GetSignInteger(&pLine, &channel))
	{
		CmdLine_GetSignInteger(&pLine, &flag);
		#if CONFIG_ATBM_PRODUCT_TEST
		if(ETF_bStartTx || ETF_bStartRx){
			printk("Error! already ETF_bStartRx/ETF_bStartTx, please stop first!\n");
			UART_Send_status(1);
		}
		else
		#endif
		{
			atbm_wifi_disconnect_call_task();
			if (atbm_wifi_etf_tx_single_tone_call_task(channel) == 0)
			{
				UART_Send_status(0);
			}else
			{
				UART_Send_status(1);
			}
		}
	}else
	{
		UART_Send_status(1);
	}
	//if (flag == 0)
	//	hal_uart_dbg_close();
}



/*
//AT+WIFI_ETF_START_TX  CH 7 MODE 3 RATE 11  40M 0 LDPC 1 [LEN 1024] [PRECOM 0]
channel: [1,14]
mode: 0:11b;1:11g:2:11n:3:11ax HE-SU;4:HE-ER_SU
rate:
	11b: [0,1,2,3] --> [1M, 2M, 5.5M, 11M]
	11g: [0,1,2,3,4,5,6,7] --> [6M, 9M, 12M, 18M, 24M, 36M, 48M, 54M]
	11n: [0,1,2,3,4,5,6,7] --> [mcs0, ..... mcs7]
	11ax: [0,11] --> [mcs0, mcs11]
	tips:HE-ER_SU only supported mcs0~mcs2
bw: 0:20M;1:40M;
ldpc:0:BBC;1:LDPC
	tips:HE 20M mcs10/mcs11,40M mcs0-mcs11 ldpc must be 1
precomp：option，0：normal；1：srrc/fcc/ce
*/
FLASH_FUNC void AT_WifiETF_StartTx(char *pLine)
{		
	int ret = 0;	
	u8 channel =0;
	int rate = 0;
	u8 is40M = 0;
	u8 ldpc = 0;
	u8 mode = 0;
	u32 data_len = 0;
	u8 precomp = 0;

	
	//hal_uart_dbg_open();

	#if CONFIG_ATBM_PRODUCT_TEST
	if(ETF_bStartTx || ETF_bStartRx){
		printk("Error! already ETF_bStartRx/ETF_bStartTx, please stop first!\n");
		UART_Send_status(1);
	}
	else
	#endif
	{
		atbm_wifi_disconnect_call_task();
		
		ret  = parse_EtfStartTxCmd(pLine, &channel,&mode, &rate, &is40M, &ldpc, &data_len, &precomp);
	    if(!ret)
	    {
			struct atbmwifi_etf_tx_cfg etf_tx_cfg;

			memset(&etf_tx_cfg, 0, sizeof(etf_tx_cfg));
			etf_tx_cfg.channel = channel;
			etf_tx_cfg.rate = rate;
			etf_tx_cfg.is40M = is40M;
			etf_tx_cfg.mode = mode;
			etf_tx_cfg.ldpc = ldpc;
			etf_tx_cfg.dataLen = data_len;
			g_EtfTxPrecompSel = precomp;
			if(atbm_wifi_etf_tx_start_call_task(&etf_tx_cfg)==0)
			{
				UART_Send_status(0);
			}
			else {
				g_EtfTxPrecompSel = 0;
				UART_Send_status(1);
			}
				
	    }	
		else {
			UART_Send_status(1);
		}
	}
	//hal_uart_dbg_close();
}

/*
FLASH_FUNC void AT_TX_RATIO(char *Args)
{		
	u32 ratio = 100;

	(CmdLine_GetInteger(&Args, &ratio));
	if (ratio <= 10)
	{
		Set_start_tx_duty_ratio(ratio);
	}
	printk("tx duty ratio %d/10.\n", ratio);
		
}

*/
FLASH_FUNC void AT_WifiETF_StopTx(char *pLine)
{	
	atbm_wifi_etf_tx_stop_call_task();
	UART_Send_status(0);
	hal_uart_dbg_open();
}
extern int parse_etf_rx_cmd(char *pLine,	u8 *Txchannel, u8 *Txis40M, u8 *RxMode);
//AT+WIFI_ETF_START_RX CH 7 40M 0 MODE 0
FLASH_FUNC void AT_WifiETF_StartRx(char *pLine)
{	
	int ret = 0;
	u8 channel =0;
	u8 is40M = 0;
	u8 mode = 0;//0：接收ofdm包；1：接收dsss包；2：接收ofdm+dsss包；

	if((pLine==NULL) || (strlen(pLine) < 10)){
		UART_Send_status(1);
		return;
	}
	
	ret  = parse_etf_rx_cmd(pLine, &channel, &is40M, &mode);
	if(!ret)
	{
		#if CONFIG_ATBM_PRODUCT_TEST
		if(ETF_bStartTx || ETF_bStartRx){
			printk("Error! already ETF_bStartRx/ETF_bStartTx, please stop first!\n");
			UART_Send_status(1);
		}
		else
		#endif
		{
			hal_set_sleep_mode(HAL_NO_SLEEP);
			atbm_wifi_set_deauth(0);
			atbm_wifi_disconnect_call_task();
			g_etf_rx_mode = mode;
			if(atbm_wifi_etf_rx_start_call_task(channel, is40M)==0)
			{		
				UART_Send_status(0);
			}
			else 
			{
				UART_Send_status(1);
			}
		}
	}
	else 
	{
		UART_Send_status(1);
	}
}
FLASH_FUNC void AT_WifiETF_StopRx(char *pLine)
{	
//	hal_set_sleep_mode(HAL_LIGHT_SLEEP);
	atbm_wifi_etf_rx_stop_call_task();
	UART_Send_status(0);
}
//clear rx cnt, start cnt 0
FLASH_FUNC void AT_WifiETF_ResetRxCnt(char *pLine)
{	
	if(atbmwifi_etf_reset_rx()==0)
	{
		UART_Send_status(0);
	}
	else 
	{
		UART_Send_status(1);
	}
}

FLASH_FUNC void AT_WifiETF_GetFwInfo(char *pLine)
{	
	#ifndef VERSION
	#define VERSION "0.0.0"
	#endif
	//AT_GetSysStatus(pLine);
	UART_SendString("AT version:1.0.0.0("__DATE__ " " __TIME__ ")\n" "SDK version:%s\ncompile time:"__DATE__ " " __TIME__ " VERSION:V%s\n""OK\n",IOT_SDK_VER,VERSION);
}

#ifdef CONFIG_WPS

FLASH_FUNC void AT_Wifi_WPS(char *pLine)
{	
	int ret = 0;
	struct atbmwifi_vif *priv;
	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "wps: error, priv is NULL\n");
		goto _error;
	}

	if (!memcmp("PBC",pLine,strlen("PBC")) || !memcmp("pbc",pLine,strlen("pbc")))	{	
		iot_printf("WPS: start PBC\n");
		atbm_wifi_clear_config();
		ret = atbmwps_start_pbc(priv, NULL);
	}
	else if(!memcmp("PIN",pLine,strlen("PIN")) || !memcmp("pin",pLine,strlen("pin"))){
		iot_printf("WPS: start PIN %s\n", pLine);
		CmdLine_GetToken(&pLine);
		atbm_wifi_clear_config();
		ret = atbmwps_start_pin(priv, pLine, NULL, 0);
	}
	else if(!memcmp("STOP",pLine,strlen("STOP"))){
		iot_printf("WPS: stop\n");
		ret = atbmwps_cancel(priv, pLine, NULL, 0);
	}
	else{
		iot_printf("WPS: commond parameter invalid\n");
	}	

_error:
	UART_Send_status(ret);
	return;

} 
#endif

FLASH_FUNC void AT_wsmac()
{
	char buffer[64]={0};
	u8 macAddr[6] = {0};
	atbm_wifi_get_mac_addr(macAddr);
	sprintf(buffer,"+ok="MACSTR_HAILIN"\n",MAC2STR(macAddr));
	UART_TSPT_SendStr((char *)buffer);
}

FLASH_FUNC void AT_adaptive(char *pLine)
{
	u32 set_adaptive_flag;

	if (!memcmp("on",pLine,strlen("on")))	{
		set_adaptive_flag = 1;
	}else if (!memcmp("off",pLine,strlen("off")))	{
		set_adaptive_flag = 0;
	}else{
		UART_Send_status(HAL_ERR_NOT_PRESENT);
		return;
	}
	Set_adaptive(set_adaptive_flag);
	UART_Send_status(0);
}


DeltaGainTempDcxo UserDeltaData;
extern void Set_User_DeltaGain_Replace_Efuse(bool b5G, u8 delta_gain[13]);

FLASH_FUNC void AT_ywl_setDeltaGain(char *Args)
{
	int deltaGain[3] = {0};
	u8 delta_gain[13] = {0};
	int ret =1;
	unsigned int cpu_sr = 0;
	int i=0;

	if(CmdLine_GetSignInteger(&Args, &deltaGain[0]) &&
		CmdLine_GetSignInteger(&Args, &deltaGain[1]) &&
		CmdLine_GetSignInteger(&Args, &deltaGain[2]))
	{
		if ((deltaGain[0] > 31) || (deltaGain[0] < -31))
		{
			ret = 1;
			goto out;
		}
		if ((deltaGain[1] > 31) || (deltaGain[1] < -31))
		{
			ret = 1;
			goto out;
		}
		if ((deltaGain[2] > 31) || (deltaGain[2] < -31))
		{
			ret = 1;
			goto out;
		}	

		for(i=0;i<3;i++)
		{
			if(deltaGain[i] < 0)
				UserDeltaData.deltaGain[i] = deltaGain[i] + 64;
			else
				UserDeltaData.deltaGain[i] = deltaGain[i];
			delta_gain[i] = UserDeltaData.deltaGain[i];
		}

		Set_User_DeltaGain_Replace_Efuse(false, delta_gain);
		
		ret = 0;
		UserDeltaData.deltaGainValid = BOOT_VALID_FLAG;
		memcpy(&UserDeltaData.deltaGain[0], &deltaGain[0], sizeof(UserDeltaData.deltaGain));
		UserDeltaData.chksum = fw_chksum(&UserDeltaData, sizeof(UserDeltaData) - 4, NULL);
		cpu_sr = hal_irq_save();
		atbmwifi_flash_param_user_change((u8 *)&UserDeltaData, sizeof(UserDeltaData));
		SaveDelta_gain_tmp_dxco_Param();
		hal_irq_restore(cpu_sr);
		
 	}
out:
	UART_Send_status(ret);
}

FLASH_FUNC void AT_ywl_setDeltaGain_5G(char *Args)
{
	int deltaGain[10] = {0};
	u8 delta_gain[13] = {0};
	int ret =1;
	unsigned int cpu_sr = 0;
	int i=0;

	for(i=0;i<10;i++){
		if(!CmdLine_GetSignInteger(&Args, &deltaGain[i]))
		{
			ret = 1;
			goto out;
		}
		else 
		{
			if ((deltaGain[i] > 31) || (deltaGain[i] < -31))
			{
				ret = 1;
				goto out;
			}
		}
	}

	for(i=0;i<10;i++)
	{
		if(deltaGain[i] < 0)
			UserDeltaData.deltaGai5g[i] = deltaGain[i] + 64;
		else
			UserDeltaData.deltaGai5g[i] = deltaGain[i];
		delta_gain[i+3] = UserDeltaData.deltaGai5g[i];
	}

	Set_User_DeltaGain_Replace_Efuse(true, delta_gain);
	
	ret = 0;
	UserDeltaData.deltaGain5gValid = BOOT_VALID_FLAG;
	memcpy(&UserDeltaData.deltaGain[0], &deltaGain[0], sizeof(UserDeltaData.deltaGain));
	UserDeltaData.chksum = fw_chksum(&UserDeltaData, sizeof(UserDeltaData) - 4, NULL);
	cpu_sr = hal_irq_save();
	atbmwifi_flash_param_user_change((u8 *)&UserDeltaData, sizeof(UserDeltaData));
	SaveDelta_gain_tmp_dxco_Param();
	hal_irq_restore(cpu_sr);

out:
	UART_Send_status(ret);
}


FLASH_FUNC void AT_stop_dcxo_cali(char *Args)
{
	//UN_USED_PARAMS(*Args);
	//lmac_CancelTimer(&sLmcLocal.DcxoTimer);
	//Stop_cfo_dcxo_cali();
	//Manual_control_cfo_dcxo_cali(1);
	//UART_Send_status(0);
}
FLASH_FUNC void AT_start_dcxo_cali(char *Args)
{
	UN_USED_PARAMS(*Args);
	//lmac_StartTimer(&sLmcLocal.DcxoTimer, 10000);///10ms
	//Manual_control_cfo_dcxo_cali(0);
	UART_Send_status(0);
}



FLASH_FUNC void AT_ywl_showGain(char *Args)
{
	int u8Iter;
	if (UserDeltaData.deltaGainValid == BOOT_VALID_FLAG)
	{
		UART_SendString("deltaGain:");
		for(u8Iter = 0; u8Iter < 3; u8Iter++)
		{
			UART_SendString("%d ", UserDeltaData.deltaGain[u8Iter]);
		}
		UART_SendString("\n");
	}

	if (UserDeltaData.deltaGain5gValid == BOOT_VALID_FLAG)
	{
		UART_SendString("5G deltaGain:");
		for(u8Iter = 0; u8Iter < 10; u8Iter++)
		{
			UART_SendString("%d ", UserDeltaData.deltaGai5g[u8Iter]);
		}
		UART_SendString("\n");
	}
	
	UART_Send_status(0);
}
//增加读取温度接口
FLASH_FUNC void AT_read_temp(char *Args)
{
	sint32 stempC;
	enum HAL_SLEEP_MODE sleep_back=hal_get_sleep_mode();
	hal_set_sleep_mode(HAL_NO_SLEEP);
	
	stempC = PHY_RF_Get_temprature();
	
	hal_set_sleep_mode(sleep_back);
	UART_SendString("temperature:%d\n", stempC);	
	UART_Send_status(0);
}

FLASH_FUNC void AT_Set_Freq(char *Args)
{
	enum HAL_SLEEP_MODE sleep_back=hal_get_sleep_mode();
	hal_set_sleep_mode(HAL_NO_SLEEP);
	
	uint32 ch;
	uint32 freq_value;
	CmdLine_GetInteger(&Args, &ch);
	CmdLine_GetInteger(&Args, &freq_value);
	if ((ch>14) || (freq_value < 2350) || (freq_value > 2550))
	{
		DBG_Printf("ch%d,freq%u is not valid\n",ch, freq_value);
	}
	else
	{
		DBG_Printf("ch%d,freq%uMHz\n",ch,freq_value);
		PHY_RF_Set_Freq_value(ch, freq_value);
	}
	//PHY_RF_Get_Freq_value();
	hal_set_sleep_mode(sleep_back);
	UART_Send_status(0);
}
FLASH_FUNC void AT_Get_Freq(char *Args)
{
	enum HAL_SLEEP_MODE sleep_back=hal_get_sleep_mode();
	hal_set_sleep_mode(HAL_NO_SLEEP);
	
	PHY_RF_Get_Freq_value();
	hal_set_sleep_mode(sleep_back);
	UART_Send_status(0);
}

#ifdef CONFIG_P2P
FLASH_FUNC void AT_WifiP2P_start(char *pLine)
{
	int ret = 0;
	struct atbmwifi_vif *priv;
	
	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}

	atbm_p2p_start(priv);
	
_error:
	UART_Send_status(ret);
	return;
}

//AT+WIFI_P2P_FIND TIMEOUT 10
FLASH_FUNC void AT_WifiP2P_find(char *pLine)
{
	int ret = -1;
	struct atbmwifi_vif *priv;
	char *str;
	int timeout;
	
	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}

	if (!memcmp("TIMEOUT",pLine,strlen("TIMEOUT")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str,&timeout);
		wifi_printk(WIFI_ATCMD,"find TIMEOUT %d, %s\n", timeout, str);
	}
	else{
		timeout = 0;
		goto _error;
	}

	ret = atbm_p2p_find_only(priv, timeout);

_error:
	UART_Send_status(ret);
	return;
}

//AT+WIFI_P2P_FIND_ACCEPT GO_INT 7
FLASH_FUNC void AT_WifiP2P_find_accept(char *pLine)
{
	int ret = 0;
	struct atbmwifi_vif *priv;
	char *str;
	int go_intent;
	
	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}

	if (!memcmp("GO_INT",pLine,strlen("GO_INT")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		
		CmdLine_GetInteger(&str,&go_intent);
	}else{
		go_intent = 0xFF;
	}

	ret = atbm_p2p_find_wait_connect(priv, go_intent);

_error:
	UART_Send_status(ret);
	return;
}


FLASH_FUNC void AT_WifiP2P_find_stop(char *pLine)
{
	int ret = 0;
	struct atbmwifi_vif *priv;
	
	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}
	
	atbm_p2p_stop_find(priv);

_error:
	UART_Send_status(ret);
	return;
}

FLASH_FUNC void AT_WifiP2P_show_peers(char *pLine)
{
	int ret = 0;
	struct atbmwifi_vif *priv;
	
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}
	
	ret = atbm_p2p_get_peers(priv);

_error:
	UART_Send_status(ret);
	return;
}


FLASH_FUNC void AT_WifiP2P_go_start(char *pLine)
{
	int ret = 0;
	struct atbmwifi_vif *priv;
	
	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}

	ret = atbm_p2p_go_start(priv);
	
_error:
	UART_Send_status(ret);
	return;
}

//AT+WIFI_P2P_CONNECT ADDR 00:01:02:03:04:05 GO_INT 7 PBC
FLASH_FUNC void AT_WifiP2P_connect(char *pLine)
{
	unsigned char mac_addr[6] = {0};
	int ret = 0;
	struct atbmwifi_vif *priv;
	int go_intent=15;
	char *str;
	unsigned char str_len = 0;
	u8 wps_method = 3/*WPS_PBC*/;
	u8 *pin = NULL;

	Console_SetPolling(1);
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}
	
	if (!memcmp("ADDR",pLine,strlen("ADDR")))
	{	
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		str_len = (unsigned char)strlen(str);
		if(str_len < 17)
		{
			ret = -1;
			goto _error;
		}
		ret = str2mac(str, mac_addr); 
	}
	else
	{
		ret = -1;
		goto _error;
	}

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("GO_INT",pLine,strlen("GO_INT")))
	{	
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &go_intent);
	}
	else
	{
		ret = -1;
		goto _error;
	}

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PBC",pLine,strlen("PBC")) || !memcmp("pbc",pLine,strlen("pbc")))	{	
		iot_printf("WPS: PBC\n");
		wps_method = 3/*WPS_PBC*/;
	}
	else if(!memcmp("PIN",pLine,strlen("PIN")) || !memcmp("pin",pLine,strlen("pin"))){
		iot_printf("WPS: start PIN %s\n", pLine);
		CmdLine_GetToken(&pLine);
		wps_method = 1/*WPS_PIN_DISPLAY*/;
		pin = pLine;
	}
	else if(!memcmp("KEY",pLine,strlen("KEY")) || !memcmp("key",pLine,strlen("key"))){
		iot_printf("WPS: start KEYPAD %s\n", pLine);
		CmdLine_GetToken(&pLine);
		wps_method = 2/*WPS_PIN_KEYPAD*/;
		pin = pLine;
	}
	else if(!memcmp("P2PS",pLine,strlen("P2PS")) || !memcmp("p2ps",pLine,strlen("p2ps"))){
		iot_printf("WPS: P2PS\n");
		wps_method = 5/*WPS_P2PS*/;
	}
	else{
		ret = -1;
		goto _error;
	}

	atbm_p2p_stop_find(priv);
	hal_sleep(200);
	ret = atbm_p2p_auto_connect(priv, mac_addr, wps_method, pin, go_intent);

_error:
	UART_Send_status(ret);
	return;
}

FLASH_FUNC void AT_WifiP2P_stop(char *pLine)
{
	int ret = 0;
	struct atbmwifi_vif *priv;
	
	priv = atbmwifi_Get_global_variable();
	if(priv == NULL){
		wifi_printk(WIFI_DBG_ERROR, "p2p: error, priv is NULL\n");
		ret = -1;
		goto _error;
	}

	ret = atbm_p2p_deinit(priv);

_error:
	UART_Send_status(ret);
	return;
}
#endif

void AT_BeaconListenIntvl(char *pLine)
{
	u32 beacon_intvl =0;
	pLine = CmdLine_SkipSpace(pLine);
	
	//wifi_printk(WIFI_ATCMD,"请注意设置该参数可能会导致收不到广播包，可能会导致ping 不通\n");
	wifi_printk(WIFI_ATCMD,"NOTE: this cmd may let rx multicast frame drop, ping/arp may timeout\n");
	wifi_printk(WIFI_ATCMD,"AT_BeaconListenIntvl %s\n",pLine);

	CmdLine_GetInteger(&pLine, &beacon_intvl);
	wifi_printk(WIFI_ATCMD,"beacon_intvl %d\n",beacon_intvl);
	if((u8)beacon_intvl>20){
		wifi_printk(WIFI_ATCMD,"beacon_intvl %d too big\n",beacon_intvl);
		UART_Send_status(1);
		return ;
	}
	iot_boot_volatile_sect.wifi_param.beacon_listen_intvl = (u8)beacon_intvl;
	atbm_wifi_set_BcnListenIntvl((u8)beacon_intvl);
	atbmwifi_flash_param_wificonfig_change_force(); 
	UART_Send_status(0);
}

//AT+WIFI_HEART_PKT  TEXT wakeup  PERIOD 1000  SERVER  192.168.1.1  PORT 5001
void AT_TCPHeartPacket(char *pLine)
{
	u32 period = 0;
	u32 port = 0;
	u8 *text;
	char *server;
	char *str;

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("TEXT",pLine,strlen("TEXT"))){
		str = CmdLine_GetToken(&pLine);
		text = (u8 *)CmdLine_GetToken_String(&pLine);
	}
	else {
		p_err("TEXT err(NULL)!\n");
		goto err;
	}

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PERIOD",pLine,strlen("PERIOD"))){
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str,&period);/*ms*/
	}
	else {
		p_err("PERIOD err(NULL)!\n");
		goto err;
	}

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("SERVER",pLine,strlen("SERVER"))){
		str = CmdLine_GetToken(&pLine);
		server = CmdLine_GetToken_String(&pLine);
	}
	else {
		p_err("SERVER err(NULL)!\n");
		goto err;
	}

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PORT",pLine,strlen("PORT"))){
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str,&port);
	}
	else {
		DBG_Printf("PORT err(NULL)!\n");
		goto err;
	}

	if (atbm_wifi_start_tcp_heart_packet(text, period, server, port)){
		wifi_printk(WIFI_DBG_ERROR,"atbm_wifi_start_tcp_heart_packet err \n");
		goto err;
	}

	UART_Send_status(0);
	return;

err:
	UART_Send_status(1);
	return;
}

void AT_TCPHeartPacketClose(char *Args)
{
	atbm_wifi_stop_tcp_heart_packet();
}

FLASH_FUNC void AT_AGC_GAIN(char *Args)
{
#if TEST_AGC_TYPE
	s32 agc_initial_gain_value=0;
	u32 set_agc_gain_flag=0;
	s32 agc_init_gain_rssi_thr;
	//u32 agc_digital_dB_2G;
	//u32 agc_digital_dB_5G;
	CmdLine_GetSignInteger(&Args, (int *)&set_agc_gain_flag);
	CmdLine_GetSignInteger(&Args, &agc_initial_gain_value);	
	CmdLine_GetSignInteger(&Args, &agc_init_gain_rssi_thr);
	//CmdLine_GetSignInteger(&arg, &agc_digital_dB_2G);
	//CmdLine_GetSignInteger(&arg, &agc_digital_dB_5G);

	Agc_cmd(set_agc_gain_flag, agc_initial_gain_value, agc_init_gain_rssi_thr);
#endif //TEST_AGC_TYPE
}


#if RF_PHY_DEBUG
FLASH_FUNC void AT_ADC_DATA(char *Args)
{
	u32 data_num;
	CmdLine_GetInteger(&Args, &data_num);
	PHY_RF_ADC_data(data_num);
}
#endif

FLASH_FUNC void AT_SET_TX_TIME(char *Args)
{
	u32 retry_long_time;
	u32 retry_short_time;
	CmdLine_GetInteger(&Args, &retry_long_time);
	CmdLine_GetInteger(&Args, &retry_short_time);
	if ((retry_short_time <= retry_long_time) && (retry_short_time>=50) && (retry_long_time <= 15000))
	{
		Lmac_SetRetryTxLiveTime(retry_long_time*1000, retry_short_time*1000);
	}
	else
	{
		DBG_Printf("unvld,no ");
	}
	DBG_Printf("set tx time[%u,%u]ms\n", retry_long_time,retry_short_time);
	
}

extern void ITCM_PRI3_FLASH_FUNC Phy_debug_print(char *arg);
FLASH_FUNC void AT_DefaultPrint_Enable(char *Args)
{
	Phy_debug_print(Args);
}

#include "i2c.h"

//AT+I2C_RMEM DevAddr[HEX] MemAddr[HEX] MemAddrSize[DEC] PerMemDataSize[DEC] ReadDataSize[DEC]
//for example, slave 6441, deviceAddr 0x40, per memAddr contains 4bytes data
//read 8bytes Data from start MemAddr 0x17400004, 
//AT+I2C_RMEM 40 17400004 4 4 8
FLASH_FUNC void AT_I2C_ReadMemory(char *Args)
{
	u32 devaddr;
	u32 ReadMemAddr;
	u32 MemAddrSize;
	u32 PerMemDataSize;
	u32 ReadMemSize;
	I2C_InitTypeDef i2c_config;
	u8 *data = NULL;
	int ret = 0;
	int i = 0;

	CmdLine_GetHex(&Args, &devaddr);
	CmdLine_GetHex(&Args, &ReadMemAddr);
	CmdLine_GetInteger(&Args, &MemAddrSize);
	CmdLine_GetInteger(&Args, &PerMemDataSize);
	CmdLine_GetInteger(&Args, &ReadMemSize);

	if (ReadMemSize == 0)
	{
		ReadMemSize = 256;
	}
	if(ReadMemSize > 1024){
		ReadMemSize = 1024;
	}

	data = malloc(ReadMemSize);
	if (data == NULL){
		iot_printf("malloc fail\n");
		return;
	}
   

	i2c_config.I2C_Mode = I2C_Master;
    i2c_config.I2C_MasterNo = I2C0;
	i2c_config.I2C_ClockSpeed = Standard_mode;
	i2c_config.I2C_Address_Mode = _7_bit;
	i2c_config.Mask = Mask_SDA_IO4_SCL_IO5;
	i2c_config.I2C_GENERALCALL_Addr = 1;
	i2c_config.I2C_STRAT_MODE = 1;
	i2c_config.I2C_STOP_MODE = 1;

	ret = HAL_I2C_Master_Mem_Read(&i2c_config, devaddr, ReadMemAddr, MemAddrSize, PerMemDataSize, data, ReadMemSize, 10*1000);
	if (ret < 0){
		free(data);
		iot_printf("HAL_I2C_Master_Mem_Read fail\n");
		return;
	}

	DBG_Printf("Memory at %X:\n", ReadMemAddr);
	for (i=0; i<ReadMemSize; i++){
		if (i%4==0){
			DBG_Printf("\n");
		}
		DBG_Printf("%02x ", data[i]);
	}
	DBG_Printf("\n");

	free(data);

	UART_Send_status(0);
}

//AT+I2C_WMEM DevAddr[HEX] MemAddr[HEX] MemAddrSize[DEC] PerMemDataSize[DEC] WriteData[HEX]
//for example, slave 6441, deviceAddr 0x40, per memAddr contains 4bytes data
//write Data 0x26092609 to 0x1740000c
//AT+I2C_WMEM 40 1740000c 4 4 26091609
//note: command only support write one memaddr data!!!
FLASH_FUNC void AT_I2C_WriteMemory(char *Args)
{
	u32 devaddr;
	u32 WriteMemAddr;
	u32 MemAddrSize;
	u32 PerMemDataSize;
	u32 WriteMemData;
	I2C_InitTypeDef i2c_config;
	int ret = 0;

	CmdLine_GetHex(&Args, &devaddr);
	CmdLine_GetHex(&Args, &WriteMemAddr);
	CmdLine_GetInteger(&Args, &MemAddrSize);
	CmdLine_GetInteger(&Args, &PerMemDataSize);
	CmdLine_GetHex(&Args, &WriteMemData);

	i2c_config.I2C_Mode = I2C_Master;
    i2c_config.I2C_MasterNo = I2C0;
	i2c_config.I2C_ClockSpeed = Standard_mode;
	i2c_config.I2C_Address_Mode = _7_bit;
	i2c_config.Mask = Mask_SDA_IO4_SCL_IO5;
	i2c_config.I2C_GENERALCALL_Addr = 1;
	i2c_config.I2C_STRAT_MODE = 1;
	i2c_config.I2C_STOP_MODE = 1;

	ret = HAL_I2C_Master_Mem_Write(&i2c_config, devaddr, WriteMemAddr, MemAddrSize, PerMemDataSize, (u8 *)&WriteMemData, PerMemDataSize, 10*1000);
	if (ret < 0){
		iot_printf("HAL_I2C_Master_Mem_Write fail\n");
		return;
	}
	DBG_Printf("Write Memory at %X: %X\n", WriteMemAddr, WriteMemData);

	UART_Send_status(0);
}

FLASH_FUNC void AT_MGMTFrameCbEnable(char *Args)
{
	uint32 enable;

	CmdLine_GetInteger(&Args, &enable);
	if (enable){
		support_mgmt_frame_cb = true;
	}
	else {
		support_mgmt_frame_cb = false;
	}
	UART_Send_status(0);
}

FLASH_FUNC void AT_APKeepaliveItvlSet(char *Args)
{
	uint32 time;

	CmdLine_GetInteger(&Args, &time);//s
	atbm_wifi_set_ap_keepalive_itvl(time);
	UART_Send_status(0);
}

FLASH_FUNC void AT_SmartScan(char *pLine)
{
	struct atbmwifi_smart_scan_cfg scan_cfg;
	uint32 scan_wait_itvl;
	uint32 min_scan_time_per_ch;
	uint32 max_scan_time_per_ch;
	uint8 ch_set[14];
	uint32 ch_num;
	uint32 probe_req_num;
	uint32 positive_scan;
	uint8 ch_count = 0;
	uint32 ch_get;
	char *str;

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("SCAN_ITVL",pLine,strlen("SCAN_ITVL")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &scan_wait_itvl);
		iot_printf("scan wait itvl %d\n",scan_wait_itvl);
	}
	else {
		p_err("SCAN_ITVL err(NULL)!\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("MIN",pLine,strlen("MIN")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &min_scan_time_per_ch);
		iot_printf("min scan time per ch %d\n",min_scan_time_per_ch);
	}
	else {
		p_err("MIN err(NULL)!\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("MAX",pLine,strlen("MAX")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &max_scan_time_per_ch);
		iot_printf("max scan time per ch %d\n",max_scan_time_per_ch);
	}
	else {
		p_err("MAX err(NULL)!\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("CH_NUM",pLine,strlen("CH_NUM")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &ch_num);
		iot_printf("scan channel num %d\n",ch_num);
	}
	else {
		p_err("CH_NUM err(NULL)!\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("CH",pLine,strlen("CH")))
	{
		str = CmdLine_GetToken(&pLine);
		for (ch_count=0; ch_count<ch_num; ch_count++)
		{
			str = CmdLine_GetToken(&pLine);
			CmdLine_GetInteger(&str, &ch_get);
			ch_set[ch_count] = ch_get;
			iot_printf("scan channel add %d\n",ch_get);
		}
	}
	else {
		p_err("CH err(NULL)!\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PROBE_REQ_NUM",pLine,strlen("PROBE_REQ_NUM")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &probe_req_num);
		iot_printf("max probe request num of per channel %d\n",probe_req_num);
	}
	else {
		p_err("PROBE_REQ_NUM err(NULL)!\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("POSITIVE",pLine,strlen("POSITIVE")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&str, &positive_scan);
		iot_printf("positive scan %d\n",positive_scan);
	}
	else {
		p_err("POSITIVE err(NULL)!\n");
		return;
	}

	memset(&scan_cfg, 0, sizeof(struct atbmwifi_smart_scan_cfg));
	scan_cfg.ch_num = ch_num;
	scan_cfg.ch_set = (u8 *)&ch_set;
	scan_cfg.min_scan_time_per_ch = min_scan_time_per_ch;
	scan_cfg.max_scan_time_per_ch = max_scan_time_per_ch;
	scan_cfg.scan_wait_itvl = scan_wait_itvl;
	scan_cfg.probe_req_num = probe_req_num;
	scan_cfg.positive_scan = positive_scan;
	if (atbm_wifi_scan_for_user_call_back(&scan_cfg) == 0)
	{
		UART_Send_status(0);
	}
	else {
		UART_Send_status(-1);
	}
}

FLASH_FUNC void AT_ChangeBeaconTmo(char *Args)
{
	u32 tmo;

	CmdLine_GetInteger(&Args, &tmo);
	atbm_wifi_change_beacon_recv_timeout(tmo);
}

FLASH_FUNC void AT_BeaconLostSet(char *Args)
{
	u32 cnt;
	u32 timeout;

	CmdLine_GetInteger(&Args, &cnt);
	CmdLine_GetInteger(&Args, &timeout);//us

	if (cnt > 255){
		iot_printf("invalid lost cnt: %d, should no more than 255\n", cnt);
		return;
	}
	atbm_wifi_set_max_beacon_lost((u8)cnt, timeout);
}

FLASH_FUNC void AT_BcnLostNullDataSendSet(char *Args)
{
	u32 cnt;
	u32 itvl;

	CmdLine_GetInteger(&Args, &cnt);
	CmdLine_GetInteger(&Args, &itvl);//us
	atbm_wifi_set_nulldata_send_in_bcn_lost(cnt, itvl);
}

#ifdef CONFIG_SPI_FUNC
FLASH_FUNC void AT_SPI_WRITE(char *Args)
{
	u32 value;
	u32 count;

	CmdLine_GetInteger(&Args, &value);
	CmdLine_GetInteger(&Args, &count);
	spi_write_value_buffer(value, count);
}

FLASH_FUNC void AT_SPI_READ(char *Args)
{
	u32 count;
	CmdLine_GetInteger(&Args, &count);
	spi_read_value_buffer(count);
}
#endif

FLASH_FUNC void AT_MaxSaveScannedAP(char *Args)
{
	u32 count;
	CmdLine_GetInteger(&Args, &count);
	atbm_wifi_set_max_save_scanned_ap(count);
}

FLASH_FUNC void AT_ApKeepaliveEnable(char *Args)
{
	u32 enable;
	CmdLine_GetInteger(&Args, &enable);
	atbm_wifi_set_ap_keepalive_enable(enable);
}

FLASH_FUNC void AT_LongWaitBcnAfterLost(char *Args)
{
	u32 lost_cnt;
	CmdLine_GetInteger(&Args, &lost_cnt);
	atbm_wifi_set_long_wait_beacon_lost_limit(lost_cnt);
}

// AT+RTS_CONFIG duration threshold 1
//AT+RTS_CONFIG 500 500 1
FLASH_FUNC void AT_RTSConfig(char *Args)
{
	u32 duration;
	u32 threshold;
	u32 user_enable;
	CmdLine_GetInteger(&Args, &duration);
	CmdLine_GetInteger(&Args, &threshold);
	CmdLine_GetInteger(&Args, &user_enable);
	atbm_wifi_set_rts_config(duration, threshold, user_enable);
}

FLASH_FUNC void AT_AmpduConfig(char *Args)
{
	u32 ampdu_num;
	CmdLine_GetInteger(&Args, &ampdu_num);
    atbm_wifi_set_ampdu_config(ampdu_num);
}

FLASH_FUNC void AT_AmpduEnable(char *Args)
{
	u32 enable;
	CmdLine_GetInteger(&Args, &enable);
	atbm_wifi_set_ampdu_enable(!!enable);
}

FLASH_FUNC void AT_SetTxOpLimit(char *Args)
{
	u32 time_us;
	CmdLine_GetInteger(&Args, &time_us);
	atbm_wifi_set_txop_limit(time_us);
}

FLASH_FUNC void AT_FlashConfigReset(char *Args)
{
	flash_param_config_reset();
	flash_user_delta_param_reset();
	flash_user_key_reset();
}

/*
   UDP RX running or MDNS packets too much will lead to memory reduced to serial exhaustion state
   so set the threshold to drop rx packet from LMAC
   for example:
   memory less than 32k, drop half multi data packet
   memory less than 20k, drop all multi data packet
   default disable,  set by hmac from AT command
   
   AT+RX_LIMIT_CONFIG 32 20 1
   
   parameters:  
           u32 g_rx_multi_half_drop_th;  //half drop threshold unit Kbytes   
           u32 g_rx_multi_all_drop_th;   //all drop thresh, hmac set the thresh,  unit Kbytes       .
           u32 rx_drop_en;       //enable or disable    		  
*/
FLASH_FUNC void AT_RxLimitConfig(char *Args)
{
	u32 rx_drop_all_threshold;
	u32 rx_drop_half_threshold;	
    u32 rx_drop_en;
	CmdLine_GetInteger(&Args, &rx_drop_half_threshold);
	CmdLine_GetInteger(&Args, &rx_drop_all_threshold);
    CmdLine_GetInteger(&Args, &rx_drop_en);
    iot_printf("limit rx mem threshlod half:%d all:%d en:%d\n",rx_drop_half_threshold, rx_drop_all_threshold,rx_drop_en);
	atbm_wifi_rx_drop_config(rx_drop_half_threshold*1000, rx_drop_all_threshold*1000, rx_drop_en);
}

/*
   Decrease tx power When signal be good and signal is strong based on RX RSSI checking.    
   Parameters:  
           u32 rx_rssi_level;          //when Rx RSSI power bigger than this level, start decrease TX power
                                        if tx_power_decrease_en == 1, rx rssi stronger than rx_rssi_level each 5 db, will decrease tx power 3db
                                        if tx_power_decrease_en == 2, decrease tx power as tx_decrease_fix_value set.
           u32 tx_decrease_fix_value;  //be valid only when tx_power_decrease_en == 2, all tx rates decrease fixed tx power unit in dB .
           u32 tx_power_dec_mode_en;   //enable or disable TX power decrease function; 0: disable 1, enable, 2, use fixed value mode(power decrease value) 
           
   sample #1:  AT+TX_POWER_DEC -40      0  1     //when Rx RSSI power bigger than -40dbm, rx rssi stronger than rx_rssi_level each 5 db, will decrease tx power 3db
   sample #2:  AT+TX_POWER_DEC -40      6  2     //fixed decrease 6db when Rx RSSI power bigger than -40dbm  
*/
void AT_TxPowerDecrease(char *Args)
{	
	u32 rx_rssi_level;	
    u32 tx_decrease_fix_value;	
    u32 tx_power_dec_mode_en;
	CmdLine_GetInteger(&Args, &rx_rssi_level);
    CmdLine_GetInteger(&Args, &tx_decrease_fix_value);
	CmdLine_GetInteger(&Args, &tx_power_dec_mode_en);
    iot_printf("TX_POWER_DEC rx_rssi_level:%d fix_value:%d en mode:%d\n",rx_rssi_level, tx_decrease_fix_value, tx_power_dec_mode_en);
	atbm_wifi_tx_power_decrease(rx_rssi_level, tx_decrease_fix_value, tx_power_dec_mode_en);
}


//example: AT+WMM 2 2 7
//AT+WMM aifs cwmin cwmax
FLASH_FUNC void AT_WMM_Param(char *Args)
{
	u32 aifns;		/* AIFSN parameters */
	u32 cwMin;		/* cwmin in exponential form */
	u32 cwMax;		/* cwmin in exponential form */
	int i=0;
	struct config_edca_params edca_params[4];

	memset(&edca_params,0,sizeof(edca_params));
	
	CmdLine_GetInteger(&Args, &aifns);
	CmdLine_GetInteger(&Args, &cwMin);
	CmdLine_GetInteger(&Args, &cwMax);
	iot_printf("WMM_Param aifs %d cw[%d-%d]\n",aifns,cwMin,cwMax);
	for(i=0;i<4;i++){
		edca_params[i].aifns = aifns;
		edca_params[i].cwMin = cwMin;
		edca_params[i].cwMax = cwMax;
	}
	atbm_wifi_set_wmm_param_call_back((struct config_edca_params *)&edca_params);
}

FLASH_FUNC void AT_ReorderTimeout(char *Args)
{
	u32 timeout;

	CmdLine_GetInteger(&Args, &timeout);
	if (timeout > 0xffff){
		iot_printf("reorder timeout out of limit\n");
		return;
	}
	atbm_wifi_update_reorder_timeout(timeout);
}

FLASH_FUNC void  fast_cfg_recv_thread(void *param)
{
	u32 startMs;
	u8 lastStatus;
		
	startMs = hal_time_get();
	lastStatus = atbm_wifi_is_connect_ok();
	
	while(support_mgmt_frame_cb && ((int)(hal_time_get()-startMs) < 60000)) //atbm_wifi_wait_get_ipaddr_ok is 10s blocking function.
	{
		if(lastStatus && (0 == atbm_wifi_is_connect_ok())){
			atbm_wifi_disconnect_call_task();
			atbmwifi_fast_cfg_channel(1);			
		}
		else{
			hal_sleep(200);
		}
		lastStatus = atbm_wifi_is_connect_ok();
	}

	if(support_mgmt_frame_cb){
		if(0 == atbm_wifi_is_connect_ok()){
			atbmwifi_monitor_disable();
		}
		support_mgmt_frame_cb = false;
	}
	else if(fast_cfg_get_config){
		atbmwifi_monitor_disable();
		atbm_wifi_disconnect_call_task();
		atbm_wifi_connect_ap_autoMgmt();
	}
}

FLASH_FUNC void AT_FastCfgRecv(char *Args)
{
	u32 enable;

	CmdLine_GetInteger(&Args, &enable);
	
	if (enable){
		if(support_mgmt_frame_cb == true){
			iot_printf("fast cfg recv is already start\n");
			UART_Send_status(1);
			return;
		}

		if(0 == atbm_wifi_is_connect_ok()){
			atbm_wifi_disconnect_call_task();
			atbmwifi_fast_cfg_channel(1);
		}
		support_mgmt_frame_cb = true;
		fast_cfg_get_config = false;
		sys_thread_new("FAST_CFG", fast_cfg_recv_thread, NULL, 1024, CONFIG_SMART_CFG_THREAD_PRIORITY);		
	}
	else {
		if(support_mgmt_frame_cb){
			if(0 == atbm_wifi_is_connect_ok()){
				atbmwifi_monitor_disable();
			}
			support_mgmt_frame_cb = false;
			fast_cfg_get_config = false;
		}
	}

	UART_Send_status(0);
}

PUBLIC bool fast_cfg_send_flag = false;
FLASH_FUNC void fast_cfg_send_thread(void *param)
{
	struct atbmwifi_configure config;
	struct atbm_fast_cfg_ie cfg_ie;
	u32 startMs;
	int ret;
		
	atbm_wifi_get_config(&config);
	os_memset(&cfg_ie, 0, sizeof(struct atbm_fast_cfg_ie));
	cfg_ie.ie_id = WLAN_EID_VENDOR_SPECIFIC;
	cfg_ie.ie_len = sizeof(struct atbm_fast_cfg_ie) - 2;
	cfg_ie.OUI[0] = (ATBM_PRIVATE_OUI>>24) & 0xFF;
	cfg_ie.OUI[1] = (ATBM_PRIVATE_OUI>>16) & 0xFF;
	cfg_ie.OUI[2] = (ATBM_PRIVATE_OUI>>8) & 0xFF;
	cfg_ie.OUI[3] = ATBM_PRIVATE_OUI & 0xFF;
	cfg_ie.ssid_len = config.ssid_len;
	os_memcpy(cfg_ie.ssid, config.ssid, config.ssid_len);
	cfg_ie.password_len = config.password_len;
	os_memcpy(cfg_ie.password, config.password, config.password_len);

	startMs = hal_time_get();
	while(fast_cfg_send_flag && ((int)(hal_time_get()-startMs) < 60000)){
		atbm_wifi_scan_fast_cfg_send((u8 *)"ATBM_FAST_CFG", (u8)strlen("ATBM_FAST_CFG"), 
									(void *)&cfg_ie, sizeof(struct atbm_fast_cfg_ie));
		hal_sleep(5000);
		atbm_wifi_process_scan_result(NULL);
	}
	atbm_wifi_scan_fast_cfg_free();
	
	if(0 == atbm_wifi_is_connect_ok()){
		atbm_wifi_connect_ap_autoMgmt();
	}

	fast_cfg_send_flag = false;
}

FLASH_FUNC void AT_FastCfgSend(char *Args)
{
	u32 enable;

	CmdLine_GetInteger(&Args, &enable);
	if (enable){
		if(fast_cfg_send_flag == true){
			iot_printf("fast cfg send is already start\n");
			UART_Send_status(1);
			return;
		}
		fast_cfg_send_flag = true;
	}
	else {
		fast_cfg_send_flag = false;
	}

	if(fast_cfg_send_flag){
		sys_thread_new("FAST_CFG", fast_cfg_send_thread, NULL, 1024, CONFIG_SMART_CFG_THREAD_PRIORITY);	
	}
	UART_Send_status(0);
}

/*
AT+WIFI_DECFAIL_DEAUTH
AT+WIFI_DECFAIL_DEAUTH 0
AT+WIFI_DECFAIL_DEAUTH 1
*/
FLASH_FUNC void AT_WifiDecFailDeauth(char *Args)
{
	char *token = NULL;
	bool enable = true;

	Args = CmdLine_SkipSpace(Args);
	if ((Args == NULL) || (Args[0] == '\0') || (Args[0] == '?')){
		iot_printf("WIFI_DECFAIL_DEAUTH=%d\n", atbm_wifi_get_decfail_auto_deauth());
		UART_Send_status(0);
		return;
	}

	token = CmdLine_GetToken(&Args);
	if ((token == NULL) || (token[1] != '\0') || ((token[0] != '0') && (token[0] != '1'))){
		p_err("invalid input, use 0 or 1\n");
		UART_Send_status(-1);
		return;
	}

	enable = (token[0] == '1');
	atbm_wifi_set_decfail_auto_deauth(enable);
	iot_printf("set WIFI_DECFAIL_DEAUTH=%d\n", enable);
	UART_Send_status(0);
}


FLASH_FUNC void AT_AP_WORK_MODE(char *Args)
{
	u32 work_mode;
	CmdLine_GetInteger(&Args, &work_mode);
	atbm_wifi_set_ap_work_mode(work_mode);
}

FLASH_FUNC void AT_WIFI_STOP(char *Args)
{	
	atbmwifi_stop();
}

FLASH_FUNC void AT_WIFI_START(char *Args)
{	
	atbmwifi_start(0);
}


FLASH_FUNC void AT_TEST_T1(char *pLine)
{
	char bssid[6];
	uint32 max_bssid;
	uint32 mbssid_index;
	char new_bssid[6];
	char *str;
		pLine = CmdLine_SkipSpace(pLine);
		str = CmdLine_GetToken_String(&pLine);
		if((strlen(str) != 17)){

			DBG_Printf("bssid err!\n");
			return;
		}
		str2mac(str, (unsigned char *)bssid);
	CmdLine_GetInteger(&pLine, &max_bssid);
	CmdLine_GetInteger(&pLine, &mbssid_index);

	cfg80211_gen_new_bssid((const u8 *)bssid, max_bssid, mbssid_index,(u8 *) new_bssid);

	DBG_Printf("bssid:"MACSTR",max_bssid=%d,mbssid_index=%d,"MACSTR"\n", MAC2STR(bssid), max_bssid, mbssid_index, MAC2STR(new_bssid));
	
}


#ifdef MEMORY_MAP_TEST
extern void memory_map_data_test();
FLASH_FUNC void AT_TEST_MemoryMap(char *pLine)
{
	memory_map_data_test();
}
#endif

extern FLASH_FUNC u8 atbm_wifi_is_5G_station(void);
FLASH_FUNC void AT_WifiInfo(char *Args)
{
	if(atbm_wifi_is_iftype_station() && atbm_wifi_is_connect_ok()){
		uint32 max_rate;
		uint32 bw;
		uint32 time;
		uint32 mode;
		char tmpBuf[8] = {0};
		int index = 0;
		char *rateStr[48] ={"B_1M	   ","B_2M	   ","B_5_5M    ","B_11M	   ","PBCC_22M  ","PBCC_33M  ","A_6M	   ",
 							"A_9M	   ","A_12M	   ","A_18M	   ","A_24M	   ","A_36M	   ","A_48M	   ","A_54M	   ",
 							"N_6_5M    ","N_13M	   ","N_19_5M   ","N_26M	   ","N_39M	   ","N_52M	   ","N_58_5M   ",
 							"N_65M	   ","N_MCS32_6M","HE_MCSER0 ","HE_MCSER1 ","HE_MCSER2 ",
 							"HE_MCS0   ","HE_MCS1   ","HE_MCS2   ","HE_MCS3   ","HE_MCS4   ",
 							"HE_MCS5   ","HE_MCS6   ","HE_MCS7   ","HE_MCS8   ","HE_MCS9   ",
 							"HE_MCS10  ","HE_MCS11  ","VHT_MCS0   ","VHT_MCS1   ","VHT_MCS2   ",
 							"VHT_MCS3   ","VHT_MCS4   ","VHT_MCS5   ","VHT_MCS6   ","VHT_MCS7   ",
 							"VHT_MCS8   ","VHT_MCS9   "};
		atbm_wifi_get_connected_max_rate(&max_rate, &bw);
		time = atbm_wifi_get_connected_time();
		mode = atbm_wifi_get_connected_bgnmode();
		UART_SendString("[STA mode] \n");
		if (mode & BIT(0))
		{
			tmpBuf[index++] = 'b';
		}
		if (mode & BIT(1))
		{
#if ENABLE_5GHZ
			if (atbm_wifi_is_5G_station())
				tmpBuf[index++] = 'a';
			else
#endif
				tmpBuf[index++] = 'g';
		}
		if (mode & BIT(2))
		{
			tmpBuf[index++] = 'n';
		}
		if (mode & BIT(4) && atbm_wifi_is_5G_station()) //2G有VHT属性，这里不展示
		{
			tmpBuf[index++] = 'a';
			tmpBuf[index++] = 'c';
		}
		if (mode & BIT(3))
		{
			tmpBuf[index++] = 'a';
			tmpBuf[index++] = 'x';
		}
		UART_SendString("PHY           :[%s] \n", tmpBuf);
		UART_SendString("Connect Time  :[%d]s\n", time);
		UART_SendString("max_rate      :[%s] \n", rateStr[max_rate]);
		UART_SendString("bw            :[%s] \n", bw?"40M":"20M");
	}
	UART_Send_status(0);
}

#define MAX_ARGS 10
static int tokenize_cmd(char *cmd, char *argv[])
{
	char *pos;
	int argc = 0;

	pos = cmd;
	for (;;)
	{
		while (*pos == ' ')
		{
			pos++;
		}
		if (*pos == '\0')
		{
			break;
		}
		if (*pos == '"')
		{
			argv[argc] = pos + 1;
			char *pos2 = strrchr(pos, '"');
			if (pos2)
			{
				*pos2 = '\0';
				pos = pos2 + 1;
			}
		}
		else
		{
			argv[argc] = pos;
		}
		argc++;
		if (argc == MAX_ARGS)
		{
			break;
		}
		while (*pos != '\0' && *pos != ' ')
		{
			pos++;
		}
		if (*pos == ' ')
		{
			*pos++ = '\0';
		}
	}

	return argc;
}

FLASH_FUNC void AT_Matter(char *Args)
{
	int argc;
	char *argv[MAX_ARGS];

	argc = tokenize_cmd(Args, argv);
	atbm_console_matter_cmd_exec(argc, argv);
}

//Default enable
FLASH_FUNC void AT_MicroSleep(char *Args)
{
	int enable;
	CmdLine_GetInteger(&Args, (uint32 *)&enable);
	atbm_wifi_micro_sleep_enable((bool)enable);
}

extern int g_DutyCycle;
extern int g_PacketInterval;
//有效范围【10，100】，step 10
//AT+ETF_DUTY_CYCLE 50 0
FLASH_FUNC void AT_EtfDutyCycle(char *Args)
{
	uint32 Duty;
	uint32 idleItvl;
	CmdLine_GetInteger(&Args, (uint32 *)&Duty);
	CmdLine_GetInteger(&Args, &idleItvl);
	
#if PHY_TX_FIXED_PACKET_LENGTH
	//有效范围【10，100】，step 10
	//AT+ETF_DUTY_CYCLE 50

	if((Duty < 10) || (Duty > 100))
		Duty = 1;

	g_DutyCycle = Duty/10;
#else
	
	if (Duty == 0){
		if (idleItvl < 2){
			idleItvl = 2;
		}
		g_PacketInterval = idleItvl;
		g_DutyCycle = 0;
	}
	else
	{
		if (Duty < 2){
			Duty = 2;
		}
		if (Duty >= 100){
			Duty = 98;
		}
		g_DutyCycle = (int)Duty;
	}
#endif	


	UART_SendString("%d %d\r\n", g_DutyCycle, g_PacketInterval);

}


FLASH_FUNC void AT_BcnRecv11bOnly(char *Args)
{
	int enable;
	CmdLine_GetInteger(&Args, (u32*)&enable);
	atbm_wifi_recv_beacon_with_11b_only(!!enable);
}

FLASH_FUNC void AT_NS_BcnCheck(char *Args)
{
	int enable;
	CmdLine_GetInteger(&Args, (u32*)&enable);
	atbm_wifi_NS_bcn_check_enable(!!enable);
}
#define PS_ANKER_MEASUREBUFFEREDTIME 1
#if PS_ANKER_MEASUREBUFFEREDTIME
FLASH_FUNC  int  do_testping(char* pLine)
{
    int socket_s = -1;
    int recv_timeout = 1000;
	int i = 0;
	u32_t send_time;
	err_t result;
	u32_t ip;
	ip4_addr_t ipaddr; 
	char *str;
	
	str = CmdLine_GetToken(&pLine);	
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
        iot_printf("unable to create socket for Ping\r\n");
        return -1;
    }

    // Set the receive timeout on local socket so pings will time out.
    lwip_setsockopt( socket_s, SOL_SOCKET, SO_RCVTIMEO, &recv_timeout, sizeof( recv_timeout ) );

    UART_SendString("ping: %u.%u.%u.%u\r\n", 
			(unsigned char) ( ( htonl(ipaddr.addr) >> 24 ) & 0xff ),
            (unsigned char) ( ( htonl(ipaddr.addr) >> 16 ) & 0xff ),
            (unsigned char) ( ( htonl(ipaddr.addr) >> 8 ) & 0xff ),
            (unsigned char) ( ( htonl(ipaddr.addr) >> 0 ) & 0xff ));

    // Send a ping
    if ( ping_send( socket_s, (ip4_addr_t*) &ipaddr.addr ) != ERR_OK )
    {
        UART_SendString("Unable to send Ping\r\n");
        return socket_s;
    }
	

	UART_SendString("Ping completed!\n");
	return socket_s;
}
FLASH_FUNC void AT_MeasureBufferdCnt(char *Args)
{
    int socket_s = -1;
	u32 enable;
	u32 bufferCnt;
	uint32 now;
	struct cfg80211_bss bss;
	enum HAL_SLEEP_MODE sleepMode;

	sleepMode = hal_get_sleep_mode();

	iot_boot_volatile_sect.wifi_param.beacon_listen_intvl = 1;
	atbm_wifi_set_BcnListenIntvl(iot_boot_volatile_sect.wifi_param.beacon_listen_intvl);
	PS_ClearMeasureBufferedTimeCnt();

	hal_set_sleep_mode(HAL_NO_SLEEP);
	hal_sleep(1);
	socket_s = do_testping(Args);
	hal_set_sleep_mode(HAL_MODEM_SLEEP);
	hal_sleep(1);
	
	PS_MeasureBufferedTimeStart(1);
	now = jiffies;
	
	while((OS_Time_After(now + 2000)))
	{
		enable = PS_GetMeasureBufferedTimeStart();
		if (enable == 0)
		{
			break;
		}
		hal_sleep(10);
	}
	PS_MeasureBufferedTimeStart(0);
	atbm_wifi_set_BcnListenIntvl(iot_boot_volatile_sect.wifi_param.beacon_listen_intvl);
	hal_set_sleep_mode(sleepMode);
	
	closesocket(socket_s);
	atbm_wifi_get_bss(&bss);
	UART_SendString("BitMapBeaconCnt(%d),BeaconListenIntvl(%d),beaconIntvl(%d)\n", PS_GetMeasureBufferedTimeCnt(), iot_boot_volatile_sect.wifi_param.beacon_listen_intvl,
		bss.beacon_interval);
}
#endif//#if PS_ANKER_MEASUREBUFFEREDTIME

#if ENABLE_CPU_MONITOR
extern void Show_CPU_Monitor_Status();
FLASH_FUNC void AT_CpuMonitorStatusShow(char *Args)
{
	Show_CPU_Monitor_Status();
}
#endif

//AT+SWITCH_BW 20 or 10 or 5
extern void PAC_SwitchChannelBandWidth(u8 bandwidth_value);
FLASH_FUNC void AT_SwitchBandwidth(char *Args)
{
	uint32 value;
	CmdLine_GetInteger(&Args, &value);

	if (atbm_wifi_is_connect_ok())
	{
		DBG_Printf("Please disconnect firstly.\n");
		return;
	}
	PAC_SwitchChannelBandWidth((u8)value);
}

//#define WIFI_VHT_SUPPORT_ENABLE	BIT(0)
//#define WIFI_HE_SUPPORT_ENABLE	BIT(1)
FLASH_FUNC void AT_Config_HE_VHT_Support(char *Args)
{
	u32 support_set;
	CmdLine_GetInteger(&Args, &support_set);
	atbm_wifi_set_he_vht_support_flag(support_set);
}

#if DEBUG_CHECK || DEBUG_CHECK_IMM_STOP
FLASH_FUNC void AT_SeqImmStop_Test(char *Args)
{
	u32 enable;
	CmdLine_GetInteger(&Args, &enable);
	CmdLine_SeqStop_Test(enable);
}
#endif

FLASH_FUNC void AT_ForcePowerMax10dBm(char *Args)
{
	int enable;
	CmdLine_GetInteger(&Args, (uint32 *)&enable);
	atbm_wifi_force_power_max_10dBm(!!enable);
	UART_Send_status(0);
}

extern u8 g_dcxo_pup_time;
extern u8 g_dcxo_clk_time;
extern u8 g_dcxo_clk_check_time;
extern u8 g_dpll_pup_time;
extern u8 g_dpll_lock_time;
extern u8 g_dpll_lock_check_time;

FLASH_FUNC void AT_SetDcxoDpllTime(char *Args)
{
	u32 dcxo_pup_time,dcxo_clk_time,dcxo_clk_check_time;
	u32 dpll_pup_time, dpll_lock_time, dpll_lock_check_time;
	CmdLine_GetInteger(&Args, &dcxo_pup_time);
	CmdLine_GetInteger(&Args, &dcxo_clk_time);
	CmdLine_GetInteger(&Args, &dcxo_clk_check_time);
	CmdLine_GetInteger(&Args, &dpll_pup_time);
	CmdLine_GetInteger(&Args, &dpll_lock_time);
	CmdLine_GetInteger(&Args, &dpll_lock_check_time);

	g_dcxo_pup_time = dcxo_pup_time;
	g_dcxo_clk_time = dcxo_clk_time;
	g_dcxo_clk_check_time = dcxo_clk_check_time;
	g_dpll_pup_time = dpll_pup_time;
	g_dpll_lock_time = dpll_lock_time;
	g_dpll_lock_check_time = dpll_lock_check_time;
	DBG_Printf("Update DCXO[%x,%x,%x],DPLL[%x,%x,%x]\n", 
		g_dcxo_pup_time,g_dcxo_clk_time,g_dcxo_clk_check_time,
		g_dpll_pup_time,g_dpll_lock_time,g_dpll_lock_check_time);
	UART_Send_status(0);
}

extern void atbmwifi_advance_bcn_rx_time_set(u32 time);
FLASH_FUNC void AT_advance_bcn_rx(char *Args)
{
	u32 time;

	CmdLine_GetInteger(&Args, &time);
	atbmwifi_advance_bcn_rx_time_set(time);
	UART_Send_status(0);
}

FLASH_FUNC void AT_DebugSampleBcn(char *Args)
{
	extern void PS_SampleBeaconParameterSet(char *Args);
	PS_SampleBeaconParameterSet(Args);
}

extern void atbm_wifi_force_dcdc_1_4v(bool enable);
FLASH_FUNC void AT_ForceDCDC1_4V(char *Args)
{
	u32 force;
	CmdLine_GetInteger(&Args, &force);
	atbm_wifi_force_dcdc_1_4v(!!force);
}

extern void atbm_wifi_set_rf_power_mode(int power_mode, int auto_rssi);
FLASH_FUNC void AT_RFPowerMode(char *Args)
{
	int power_mode;
	int auto_rssi;
	DBG_Printf("refer: 0-normal; BIT[0]-low_energy; BIT[1]-beacon_only;BIT[2]-auto_mode\n");
	CmdLine_GetInteger(&Args, (u32*)&power_mode);
	CmdLine_GetInteger(&Args, (u32*)&auto_rssi);

	atbm_wifi_set_rf_power_mode(power_mode, auto_rssi);
}

FLASH_FUNC void AT_Promis(char *Args)
{
	
	u32 enable;
	u32 channel = 0;
	u8 filter = 0;
	wifi_printk(WIFI_ATCMD,"AT_Promis %s\n",Args);

	if (!atbm_wifi_is_iftype_station())
	{
		iot_printf("ERROR! NOT STA MODE!\n");
		return ;
	}

	CmdLine_GetInteger(&Args, &enable);

	Args = CmdLine_SkipSpace(Args);
	if (!memcmp("CHANNEL",Args,strlen("CHANNEL")))
	{	
		char *str = CmdLine_GetToken(&Args);
		str = CmdLine_GetToken(&Args);
		CmdLine_GetInteger(&str, &channel);
		if (enable)
		{
			//当使能混杂模式时，固定抓包信道
			wifi_printk(WIFI_ATCMD,"channel %d\n",channel);
			atbm_wifi_set_promis_channel(channel);
		}
	}

	Args = CmdLine_SkipSpace(Args);
	if (!memcmp("FILTER",Args,strlen("FILTER")))
	{	
		char *str = CmdLine_GetToken(&Args);
		str = CmdLine_GetToken(&Args);
		CmdLine_GetInteger(&str, (u32*)&filter);
	}
	//设置混杂模式使能，将抓包过滤条件设置下去
	atbm_wifi_set_promis_enable(enable, (const atbm_wifi_promis_ptype_filter *)&filter);
}

#if LMAC_RATE_CONTROL
extern u32 LMC_Get_Eval_Tp();
extern void LMC_Clear_Eval_Tp();
FLASH_FUNC void AT_GetEvalTp(char *Args)
{
	iot_printf(">> %u Kbps\n", LMC_Get_Eval_Tp());
}

FLASH_FUNC void AT_ClearEvalTp(char *Args)
{
	LMC_Clear_Eval_Tp();
	iot_printf(">>OK! Clear!\n");
}

#endif /* LMAC_RATE_CONTROL */

#if SUPPORT_TWT
/*
AT+WIFI_STA_TWT_START 100 30000 0
wakeup_dur:   ms (1-255)
wake_interval: ms (1000-65535*255)
*/
FLASH_FUNC void AT_Wifi_sta_twt_start(char *Args)
{
	u32 wakeup_dur;
	u32 wake_interval;
	u32 debug_level;

	CmdLine_GetInteger(&Args, &wakeup_dur);
	CmdLine_GetInteger(&Args, &wake_interval);
	CmdLine_GetInteger(&Args, &debug_level);

	atbm_wifi_twt_sta_start(wakeup_dur, wake_interval, debug_level);
}
/*
AT+WIFI_STA_ITWT_SETUP <dialog:0-255> <exponent:0-31> <mantissa:0-65535> <min_twt_wk_duration:0-255> 
					<setup_cmd:0-7> <twt:64bits> <requestor:0/1> <trigger:0/1> <implicit:0/1> 
					<flow_type:0/1> <flow_id:0-7> 
					<protection:0/1> <twt_channel:0-255> <twt_control:0-63>

AT+WIFI_STA_ITWT_SETUP 1 10 512 255 1 1 1 1 1 0 1 0 0 0
*/
FLASH_FUNC void AT_Wifi_sta_twt_setup_individual(char *Args)
{
	u32 dialog;
	u32 exponent;
	u32 mantissa;
	u32 min_twt;
	u32 setup_cmd;
	u64 twt;
	u32 requestor;
	u32 trigger;
	u32 implicit;
	u32 flow_type;
	u32 flow_id;
	u32 protection;
	u32 twt_channel;

	u32 control;

	CmdLine_GetInteger(&Args, &dialog);
	CmdLine_GetInteger(&Args, &exponent);
	CmdLine_GetInteger(&Args, &mantissa);
	CmdLine_GetInteger(&Args, &min_twt);
	CmdLine_GetInteger(&Args, &setup_cmd);
	CmdLine_GetInteger(&Args, &twt);
	CmdLine_GetInteger(&Args, &requestor);
	CmdLine_GetInteger(&Args, &trigger);
	CmdLine_GetInteger(&Args, &implicit);
	CmdLine_GetInteger(&Args, &flow_type);
	CmdLine_GetInteger(&Args, &flow_id);
	CmdLine_GetInteger(&Args, &protection);
	CmdLine_GetInteger(&Args, &twt_channel);
	CmdLine_GetInteger(&Args, &control);

	atbm_wifi_twt_sta_setup_individual(dialog, exponent, mantissa,
									   min_twt, setup_cmd, twt,
									   requestor, trigger, implicit,
									   flow_type, flow_id, protection,
									   twt_channel, control);
}

FLASH_FUNC void AT_Wifi_sta_twt_setup_broadcast(char *Args)
{
	return;
}

FLASH_FUNC void AT_Wifi_sta_twt_info(char *Args)
{
	atbm_wifi_twt_sta_info();
	return;
}

FLASH_FUNC void AT_Wifi_sta_twt_teardown(char *Args)
{
	u32 flags;

	CmdLine_GetInteger(&Args, &flags);

	atbm_wifi_twt_sta_teardown(flags);
}

FLASH_FUNC void AT_Wifi_sta_twt_dump(char *Args)
{
	atbm_wifi_twt_sta_dump();
}
#endif

#if SUPPORT_TWO_ANTENNA

extern void atbm_wifi_select_ant(u32 ant_idx, u32 fix_sel_ant_flag, u32 debug_level);
extern void atbm_wifi_set_ant_switch_handler(ANT_SWITCH_CALLBACK_HANDLER callback);
extern void atbm_wifi_ant_switch_enable(bool enable);

void sample_ant_select_callback(int ant_index)
{
    iot_printf("callback ant_index:%d \n", ant_index);
#if 0  //single GPIO control two ant switch sample
    gpio_set_pin_func(GPIO34, GPIO_FUNC);
    gpio_output_config(GPIO34);      
    if(ant_index <= 1){  //0 or 1 set selected ant
         iot_printf("ant_set_callback ant_idx:%d\n", ant_index);
         gpio_output_value(GPIO34, ant_index);
    }else
    {
       iot_printf("ant_set_callback ant_idx:%d set 1\n", ant_index);
       gpio_output_value(GPIO34, 1);
    }
#endif  
}

/*
选择双天线的天线0，动态选择天线，不输出调试信息:
    AT+SELECT_ANT 0 0 0
选择双天线的天线0，固定选择天线0，不输出调试信息:
    AT+SELECT_ANT 0 1 0
选择双天线的天线1，固定选择天线1，输出调试信息:
    AT+SELECT_ANT 1 1 1
*/
FLASH_FUNC void AT_Select_Ant(char *Args)
{
	u32 ant_idx;
	u32 fix_sel_ant_flag;
	u32 debug_level;

	CmdLine_GetInteger(&Args, &ant_idx);
	CmdLine_GetInteger(&Args, &fix_sel_ant_flag);
	CmdLine_GetInteger(&Args, &debug_level);
    
    atbm_wifi_ant_switch_enable(true);
    
    //atbm_wifi_set_ant_switch_handler(sample_ant_select_callback);
    atbm_wifi_set_ant_switch_handler(NULL);

	atbm_wifi_select_ant(ant_idx, fix_sel_ant_flag, debug_level);
}
#endif



struct cli_cmd_struct ATCommands_wifi[] = 
{
	{.cmd ="AT+WIFI_STATUS",		 .fn = AT_WifiStatus, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_INFO",		 	 .fn = AT_WifiInfo, 			.next = (void*)0 },
	{.cmd ="AT+WMODE",				 .fn = AT_wmode,				.next = (void*)0 },	
	{.cmd ="AT+WIFI_SET_MODE_TMP",	 .fn = AT_WifiSetModeTmp,		.next = (void*)0 }, 
	{.cmd ="AT+WIFI_SET_MODE",		 .fn = AT_WifiSetMode,			.next = (void*)0 },	
	{.cmd ="AT+WIFI_JOIN_AP_TMP",	 .fn = AT_WConnectTmp, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_JOIN_AP",		 .fn = AT_WConnect, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_JOIN_AP_FAST",	 .fn = AT_WConnectFast, 		.next = (void*)0 },
	{.cmd ="AT+WIFI_JOIN_AP_AUTO",	 .fn = AT_WConnect_Auto, 			.next = (void*)0 },	
	{.cmd ="AT+WIFI_DISCONNECT",	 .fn = AT_WDisConnect,			.next = (void*)0 },	
	{.cmd ="AT+WIFI_SCAN",			 .fn = AT_WifiScan, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_GET_SCANED",	 .fn = AT_WifiScanResult,		.next = (void*)0 },
	{.cmd ="AT+WIFI_AP_CFG_TMP",	 .fn = AT_WifiApfgTmp,			.next = (void*)0 },
	{.cmd ="AT+WIFI_AP_CFG",		 .fn = AT_WifiApfg, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_AP_STA_LIST",	 .fn = AT_WifiStaList,      	.next = (void*)0 },	
#if SMARTCONFIG_SUPPORT
	{.cmd ="AT+SMART_CFG_START",	 .fn = AT_SmartConfigStart, 	.next = (void*)0 },
	{.cmd ="AT+SMART_CFG_STOP", 	 .fn = AT_SmartConfigStop,		.next = (void*)0 },
#endif
	{.cmd ="AT+AP_TOUCH_START",	     .fn = AT_AP_TOUCH_START,       .next = (void*)0 },
	{.cmd ="AT+AP_TOUCH_STOP",	     .fn = AT_AP_TOUCH_STOP,        .next = (void*)0 },
	{.cmd ="AT+WIFI_STA_MAC_TMP",	 .fn = AT_StaMacSetTmp, 		.next = (void*)0 },
	{.cmd ="AT+WIFI_STA_MAC",	 	 .fn = AT_StaMacSet,			.next = (void*)0 },		
	{.cmd ="AT+WIFI_AP_MAC_TMP",	 .fn = AT_ApMacSetTmp, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_AP_MAC",	     .fn = AT_ApMacSet,				.next = (void*)0 },
	{.cmd ="AT+WIFI_RESET_MAC",	 	 .fn = AT_RestoreMacSet,		.next = (void*)0 },	
	{.cmd ="AT+WIFI_STA_IP_TMP",	 .fn = AT_StaIpSetTmp, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_STA_IP",	 	 .fn = AT_StaIpSet,				.next = (void*)0 },		
	{.cmd ="AT+WIFI_AP_IP_TMP",  	 .fn = AT_ApIpSetTmp, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_AP_IP",  		 .fn = AT_ApIpSet,				.next = (void*)0 },
	{.cmd ="AT+WIFI_SET_DNS",  		 .fn = AT_DnsSet,				.next = (void*)0 },
	{.cmd ="AT+WIFI_GET_DNS",  		 .fn = AT_DnsGet,				.next = (void*)0 },
	{.cmd ="AT+WIFI_CHANNEL_TMP",	 .fn = AT_ChannelSetTmp, 		.next = (void*)0 },
	{.cmd ="AT+WIFI_CHANNEL",		 .fn = AT_ChannelSet, 			.next = (void*)0 },
	{.cmd ="AT+WIFI_COUNTRY_TMP",	 .fn = AT_CountryIdSetTmp,		.next = (void*)0 },
	{.cmd ="AT+WIFI_COUNTRY",	 	 .fn = AT_CountryIdSet,			.next = (void*)0 },
	{.cmd ="AT+WIFI_GET_COUNTRY",	 .fn = AT_CountryIdGet, 		.next = (void*)0 },	 
	//{.cmd ="AT+TX_RATIO",	 .fn = AT_TX_RATIO, 		.next = (void*)0 },	
	{.cmd ="AT+WIFI_ETF_START_TX",	 .fn = AT_WifiETF_StartTx,		.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SINGLETONE", .fn = AT_WifiETF_Send_singleTone,		.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_STOP_TX",	 .fn = AT_WifiETF_StopTx, 		.next = (void*)0 },	
	{.cmd ="AT+WIFI_ETF_START_RX",	 .fn = AT_WifiETF_StartRx,		.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_STOP_RX",	 .fn = AT_WifiETF_StopRx, 		.next = (void*)0 },	
	{.cmd ="AT+WIFI_ETF_RESET_RX",	 .fn = AT_WifiETF_ResetRxCnt,	.next = (void*)0 },
	{.cmd ="AT+WIFI_GET_FWINFO",	 .fn = AT_WifiETF_GetFwInfo,	.next = (void*)0 },
#if CONFIG_ATBM_PRODUCT_TEST	
	{.cmd ="AT+WIFI_ETF",			 .fn = AT_Mp_ETF,				.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_CFG_FILTER", .fn = AT_WifiETF_Cfg_Filter,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_RMEM", 		 .fn = AT_WifiETF_ReadMemory,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SAVE_EFUSE", .fn = AT_WifiETF_Save_Efuse,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_GET_EFUSE",  .fn = AT_WifiETF_Get_Efuse,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_KEY_RECHECK",  	.fn = AT_WifiETF_Key_Recheck,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_GETMAC",  	.fn = AT_WifiETF_Get_Mac,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SETMAC",  	.fn = AT_WifiETF_Set_Mac,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_GETRSSI",  	.fn = AT_WifiETF_Get_Rssi,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_GET_EFUSE_CONDITION", .fn = AT_WifiETF_GetEfuseRemainBits,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_DELTA_GAIN", .fn = AT_WifiETF_SetDeltaGain,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SET_CALI_MODE", .fn = AT_WifiETF_SetCaliMode,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SET_TXIQ_MASK", .fn = AT_WifiETF_SetTxIqMask,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_READ_PDET", .fn = AT_WifiETF_Read_Pdet,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SAVE_FIVE_TUPLE", .fn = AT_WifiETF_Save_Five_Tuple,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SET_DELTAGAIN", .fn = AT_WifiETF_Set_Deltagain,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SET_TPC", .fn = AT_WifiETF_Set_Tpc,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_SAVE_ALLEFUSE", .fn = AT_WifiETF_Save_All_Efuse,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_WREG_BIT", .fn = AT_WifiETF_Write_Reg_Bit,	.next = (void*)0 },
	{.cmd ="AT+WIFI_ETF_RREG_BIT", .fn = AT_WifiETF_Read_Reg_Bit,	.next = (void*)0 },
#endif	
#ifdef CONFIG_WPS
	{.cmd ="AT+WIFI_WPS",			 	 .fn = AT_Wifi_WPS,				.next = (void*)0 },
#endif

	{.cmd ="AT+WSMAC",				     .fn = AT_wsmac,				.next = (void*)0 },
	{.cmd ="AT+ADAPTIVE",				 .fn = AT_adaptive,				.next = (void*)0 },
	{.cmd ="AT+DELTA_GAIN",				 .fn = AT_ywl_setDeltaGain,  	.next = (void*)0},
	{.cmd ="AT+DELTA_GAIN_5G",			 .fn = AT_ywl_setDeltaGain_5G,  	.next = (void*)0},
	{.cmd ="AT+SHOW_GAIN",				 .fn = AT_ywl_showGain,			.next = (void*)0},			
	{.cmd ="AT+READ_TEMP",				 .fn = AT_read_temp,			.next = (void*)0},	
	//{.cmd ="AT+TEST_FPS",				 .fn = LCD_test_FPS,			.next = (void*)0},
	{.cmd ="AT+SET_FREQ",				 .fn = AT_Set_Freq,			.next = (void*)0},
	{.cmd ="AT+GET_FREQ",				 .fn = AT_Get_Freq,			.next = (void*)0},	
	{.cmd ="AT+STOP_DCXO_CALI",			 .fn = AT_stop_dcxo_cali,			.next = (void*)0},			
	{.cmd ="AT+START_DCXO_CALI",		 .fn = AT_start_dcxo_cali,			.next = (void*)0},

#ifdef CONFIG_P2P
	{.cmd ="AT+WIFI_P2P_START",		 	.fn = AT_WifiP2P_start,			.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_FIND",			.fn = AT_WifiP2P_find,			.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_FIND_ACCEPT",	.fn = AT_WifiP2P_find_accept,	.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_FIND_STOP",		.fn = AT_WifiP2P_find_stop,		.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_SHOW_PEERS",	.fn = AT_WifiP2P_show_peers,	.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_GO_START",		.fn = AT_WifiP2P_go_start,		.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_CONNECT",		.fn = AT_WifiP2P_connect,		.next = (void*)0 },
	{.cmd ="AT+WIFI_P2P_STOP",			.fn = AT_WifiP2P_stop,			.next = (void*)0 },
#endif	
	{.cmd ="AT+WIFI_LISTEN_ITVL",		.fn = AT_BeaconListenIntvl,		.next = (void*)0 },
	{.cmd ="AT+WIFI_RATE",				.fn = AT_WifiFixTxRate,		.next = (void*)0 },
	{.cmd ="AT+WIFI_RCT",				.fn = AT_WifiFixRateControl,		.next = (void*)0 },
	{.cmd ="AT+WIFI_CTS_EN",		    .fn = AT_WifiCtsEnable,		.next = (void*)0 },
	{.cmd ="AT+WIFI_RTS_THRESHOLD",		.fn = AT_WifiRtsEnable,		.next = (void*)0 },
	{.cmd ="AT+WIFI_DECFAIL_DEAUTH",	.fn = AT_WifiDecFailDeauth,	.next = (void*)0 },
	{.cmd ="AT+WIFI_HEART_PKT",		.fn = AT_TCPHeartPacket,		.next = (void*)0 },
	{.cmd ="AT+WIFI_HEART_PKT_CLOSE",		.fn = AT_TCPHeartPacketClose,		.next = (void*)0 },
	{.cmd ="AT+AGC",		.fn = AT_AGC_GAIN,		.next = (void*)0 },
#if RF_PHY_DEBUG
	{.cmd ="AT+ADC",		.fn = AT_ADC_DATA,		.next = (void*)0 },
#endif
	//{.cmd ="AT+RTC",		.fn = AT_RTC_TRIM,		.next = (void*)0 },
	{.cmd ="AT+TX_TIME",		.fn = AT_SET_TX_TIME,		.next = (void*)0 },
	{.cmd ="AT+DEFAULT_DEBUG_ENABLE",	.fn = AT_DefaultPrint_Enable,	.next = (void*)0 },
	{.cmd ="AT+I2C_RMEM",	.fn = AT_I2C_ReadMemory,	.next = (void*)0 },
	{.cmd ="AT+I2C_WMEM",	.fn = AT_I2C_WriteMemory,	.next = (void*)0 },
	{.cmd ="AT+MGMT_CB_ENABLE",	.fn = AT_MGMTFrameCbEnable,	.next = (void*)0 },
	{.cmd ="AT+AP_KEEPALIVE_ITVL",	.fn = AT_APKeepaliveItvlSet,	.next = (void*)0 },
	{.cmd ="AT+SMART_SCAN",	.fn = AT_SmartScan,	.next = (void*)0 },
	{.cmd ="AT+BEACON_TMO",	.fn = AT_ChangeBeaconTmo,	.next = (void*)0 },
	{.cmd ="AT+BEACON_LOST",	.fn = AT_BeaconLostSet,	.next = (void*)0 },
	{.cmd ="AT+NULLDATA_IN_BCNLOST",	.fn = AT_BcnLostNullDataSendSet,	.next = (void*)0 },
	#ifdef CONFIG_SPI_FUNC
	{.cmd ="AT+SPI_WRITE",	.fn = AT_SPI_WRITE,	.next = (void*)0 },
	{.cmd ="AT+SPI_READ",	.fn = AT_SPI_READ,	.next = (void*)0 },
	#endif
	{.cmd ="AT+MAX_SAVE_SCANNED_AP",	.fn = AT_MaxSaveScannedAP,	.next = (void*)0 },
	{.cmd ="AT+AP_KEEPALIVE_ENABLE",	.fn = AT_ApKeepaliveEnable,	.next = (void*)0 },
	{.cmd ="AT+BCN_LOST_TO_LONG_RECVING",	.fn = AT_LongWaitBcnAfterLost,	.next = (void*)0 },
	{.cmd ="AT+RTS_CONFIG",	.fn = AT_RTSConfig,	.next = (void*)0 },
	{.cmd ="AT+AMPDU_CONFIG",	.fn = AT_AmpduConfig,	.next = (void*)0 },
	{.cmd ="AT+AMPDU_EN",	.fn = AT_AmpduEnable,	.next = (void*)0 },
	{.cmd ="AT+TXOP_LIMIT",	.fn = AT_SetTxOpLimit,	.next = (void*)0 },
	{.cmd ="AT+RX_LIMIT_CONFIG",	.fn = AT_RxLimitConfig,	.next = (void*)0 },
    {.cmd ="AT+TX_POWER_DEC",    .fn = AT_TxPowerDecrease, .next = (void*)0 },   
	{.cmd ="AT+FLASH_CONFIG_RESET",	.fn = AT_FlashConfigReset,	.next = (void*)0 },
	{.cmd ="AT+WMM",	.fn = AT_WMM_Param,	.next = (void*)0 },
	{.cmd ="AT+REORDER_TMO",	.fn = AT_ReorderTimeout,	.next = (void*)0 },
	{.cmd ="AT+FAST_CFG_RECV",	.fn = AT_FastCfgRecv,	.next = (void*)0 },
	{.cmd ="AT+FAST_CFG_SEND",	.fn = AT_FastCfgSend,	.next = (void*)0 },
	{.cmd ="AT+AP_WORK_MODE",	.fn = AT_AP_WORK_MODE,	.next = (void*)0 },
	{.cmd ="AT+WIFI_STOP",		.fn = AT_WIFI_STOP,		.next = (void*)0 },
	{.cmd ="AT+WIFI_START",		.fn = AT_WIFI_START,		.next = (void*)0 },	
	{.cmd ="AT+T1",				.fn = AT_TEST_T1,		.next = (void*)0 },
#ifdef MEMORY_MAP_TEST
	{.cmd ="AT+MEMORY_MAP_TEST",.fn = AT_TEST_MemoryMap,		.next = (void*)0 },
#endif
	{.cmd ="AT+MATTER",				.fn = AT_Matter,		.next = (void*)0 },
	{.cmd ="AT+MICRO_SLEEP",				.fn = AT_MicroSleep,		.next = (void*)0 },
	{.cmd ="AT+ETF_DUTY_CYCLE",				.fn = AT_EtfDutyCycle,		.next = (void*)0 },
	{.cmd ="AT+RECV_BCN_11BONLY",				.fn = AT_BcnRecv11bOnly,		.next = (void*)0 },
	{.cmd ="AT+NS_BCN",				.fn = AT_NS_BcnCheck,		.next = (void*)0 },
#if SUPPORT_TWO_ANTENNA
	{.cmd ="AT+SELECT_ANT",		.fn = AT_Select_Ant,				.next = (void*)0 },
#endif
#if SUPPORT_TWT
	{.cmd ="AT+WIFI_STA_TWT_START",		.fn = AT_Wifi_sta_twt_start,		.next = (void*)0 }, 
	{.cmd ="AT+WIFI_STA_ITWT_SETUP",	.fn = AT_Wifi_sta_twt_setup_individual,		.next = (void*)0 }, 
	{.cmd ="AT+WIFI_STA_BTWT_SETUP",	.fn = AT_Wifi_sta_twt_setup_broadcast,		.next = (void*)0 }, 
	{.cmd ="AT+WIFI_STA_TWT_INFO",		.fn = AT_Wifi_sta_twt_info,			.next = (void*)0 }, 
	{.cmd ="AT+WIFI_STA_TWT_TEARDOWN",	.fn = AT_Wifi_sta_twt_teardown,		.next = (void*)0 }, 
	{.cmd ="AT+WIFI_STA_TWT_DUMP",		.fn = AT_Wifi_sta_twt_dump,			.next = (void*)0 }, 
#endif
#if PS_ANKER_MEASUREBUFFEREDTIME
	{.cmd ="AT+MEASUREBUFFERDCNT",		 .fn = AT_MeasureBufferdCnt, 			.next = (void*)0 },
#endif //#if PS_ANKER_MEASUREBUFFEREDTIME
#if ENABLE_CPU_MONITOR
	{.cmd ="AT+MONITOR_SHOW",			.fn = AT_CpuMonitorStatusShow,		.next = (void*)0 },
#endif
	{.cmd ="AT+SWITCH_BW",			.fn = AT_SwitchBandwidth,		.next = (void*)0 },
	{.cmd ="AT+HE_VHT_EN",		.fn = AT_Config_HE_VHT_Support,		.next = (void*)0 },
#if DEBUG_CHECK || DEBUG_CHECK_IMM_STOP
	{.cmd ="AT+IMM_STOP_TEST",		.fn = AT_SeqImmStop_Test,		.next = (void*)0 },
#endif
	{.cmd ="AT+POWER_10_FORCE",				.fn = AT_ForcePowerMax10dBm,		.next = (void*)0 },
	{.cmd ="AT+SET_DCXO_TIME",				.fn = AT_SetDcxoDpllTime,		.next = (void*)0 },
	{.cmd ="AT+ADV_BCN_RX",				.fn = AT_advance_bcn_rx,		.next = (void*)0 },
	{.cmd ="AT+SAMPLE_BCN",				.fn = AT_DebugSampleBcn,		.next = (void*)0 },
	{.cmd ="AT+FORCE1_4",				.fn = AT_ForceDCDC1_4V,		.next = (void*)0 },
	{.cmd ="AT+RFPOWER_MODE",				.fn = AT_RFPowerMode,		.next = (void*)0 },
	{.cmd ="AT+PROMIS", 				.fn = AT_Promis,	.next = (void*)0 },
#if LMAC_RATE_CONTROL
	{.cmd ="AT+GET_EVAL_TP",		.fn = AT_GetEvalTp,		.next = (void*)0 },
	{.cmd ="AT+CLEAR_EVAL_TP",		.fn = AT_ClearEvalTp,		.next = (void*)0 },
#endif

};


FLASH_FUNC void ATCmd_init_wifi(void)
{
	cli_add_cmds(ATCommands_wifi,sizeof(ATCommands_wifi)/sizeof(ATCommands_wifi[0]));
}
