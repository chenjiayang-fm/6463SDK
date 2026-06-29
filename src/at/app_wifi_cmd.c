/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "wifi_api.h"
#include "app_flash_param.h"
#include "app_AT_cmd.h"
#include "lwip/sockets.h"
#include "atbm_wifi_driver_api_export.h"
#ifdef CONFIG_8266_AT_CMD
#include "app_new_AT_cmd.h"
#endif

/* 
*smartconfig control switch
*smt_type should chose follow value:
*ATBM_SMARTCONF_CONFIGURE: use our own smartconfig to configurate ssid and password
*JOYLINK_CONFIGURE: use jingdong weilian smartconfig to configurate ssid and password
*/
#if SMARTCONFIG_SUPPORT
enum smartconfig_type smt_type = ATBM_SMARTCONF_CONFIGURE;

extern void atbm_ht_smt_setting(void);
extern int smartconfig_start(struct smartconfig_config * st_cfg);
extern int smartconfig_stop(void);
extern int smartconfig_start_rx(void *hw_priv,struct pbuf *skb,int channel );
extern void ew_smartconfig_start() ;
#endif
void atbm_wifi_ap_touch_Stop(bool sync);

/*smartconfig or joylink*/
extern struct wifi_configure* hmac_cfg; 


/*connect AP*/
FLASH_FUNC void wifi_ConnectAP(u8 * ssid,int ssidlen,u8 * password,int passwdlen,SECURITY_TYPE key_mgmt)
{
	if(ssidlen > 32){
		iot_printf("ssidlen max=32,please set again\n");
		return;
	}	
	if(passwdlen > 64){
		iot_printf("passwdlen max=64,please set again\n");
		return;
	}
	memset(hmac_cfg->ssid,0,sizeof(hmac_cfg->ssid));
	os_memcpy(hmac_cfg->ssid,ssid,ssidlen);
	hmac_cfg->ssid_len = ssidlen;
	if(passwdlen){
		memset(hmac_cfg->password,0,sizeof(hmac_cfg->password));
		os_memcpy(hmac_cfg->password,password,passwdlen);
	}
	if(KEY_WEP_SHARE != key_mgmt){
		hmac_cfg->auth_alg = WLAN_AUTH_OPEN;
	}
	else {
		hmac_cfg->auth_alg = WLAN_AUTH_SHARED_KEY;
	}
	hmac_cfg->password_len = passwdlen;
	hmac_cfg->privacy = passwdlen?1:0;
	hmac_cfg->key_mgmt = key_mgmt;
	hmac_cfg->key_id = 0;
	hmac_cfg->psk_set = 0;
	wifi_printk(WIFI_ATCMD,"%s ssid[%.*s]\n",__func__,hmac_cfg->ssid_len, hmac_cfg->ssid);
	atbm_wifi_connect_ap();
}



/*
change wifi mode
mode : 0 stamode
mode : 1 APmode
//标识需要进行模式切换，如果之前是sta 就会切换成ap，
如果之前是ap 就会切换为sta，
切换完成之后的连接ap 或者创建ap 配置是根据hmac_cfg 中得到，
如有需要可以在切换核心代码之前添加hmac_cfg的配置
g_vmac->iftype_change = 1;
//启动切换task 开始切换wifi模式
atbmwifi_queue_atcmd_task(ATCMD_TASK_EVENT);	
*/
extern u8 mode_str[2][16];
FLASH_FUNC  int atbm_wifi_change_mode(u8 mode)
{
	//step 1		
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
	if(mode > flash_default_wifi_mode_apsta)
		return -2;
	
	if(atbm_wifi_is_iftype_ap_and_sta() && mode==flash_default_wifi_mode_apsta){
		return -1;
	}
	
	if(atbm_wifi_is_iftype_only_ap() && mode==flash_default_wifi_mode_ap){
		return -1;
	}
	
	if(atbm_wifi_is_iftype_only_sta() && mode==flash_default_wifi_mode_sta){
		return -1;
	}
	flash_param_get_wifi_config(mode);
	atbm_wifi_change_wifimode(mode);
#else //CONFIG_APSTA_NAPT
	if(mode > 1)
		return -2;
	
	if((atbm_wifi_is_iftype_ap()) && (mode==1)){
		return -1;
	}
	if((atbm_wifi_is_iftype_station()) && (mode==0)){
		return -1;
	}
	flash_param_get_wifi_config(mode);
	atbm_wifi_change_wifimode(atbm_wifi_is_iftype_station());
#endif //CONFIG_APSTA_NAPT

	wifi_printk(WIFI_ATCMD,"change wifi to <%s> \n",mode_str[mode]);

	return 0;
}



/*
change wifi powersave mode
*/
FLASH_FUNC void wifi_ChangePsMode(u8 enable)
{
	atbm_wifi_set_ps_mode(enable);
}

#if SMARTCONFIG_SUPPORT
/****************************************************************************
* Function:   	atbm_wifi_smart_config_start
*
* Purpose:   	This function is used to start smart configure
*
* Parameters: none
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/
FLASH_FUNC int atbm_wifi_smart_config_start(enum smartconfig_type type)
{	
	int ret = -1;
	
	if((!atbm_wifi_is_iftype_station())&&(!atbm_wifi_is_iftype_p2p_client())) {	
		iot_printf( "not support scan in AP mode!\n");
		return	-1;		
	}
	if(atbm_wifi_is_smartconfig_enable()){
		iot_printf( "scan_smartconfig now!please try later!");
		return	-1;
    }	
	if(!atbm_wifi_is_enabled()){
		iot_printf( "not support not enabled!\n");
		return	-1;
	}
	smt_type = type;

	switch(type){
		case EWLINK_CONFIGURE:
		{
#ifdef CONFIG_EWLINK_SMARTCONFIG
			ew_smartconfig_start();
#endif  
			
		struct smartconfig_config st_cfg = {
			.type = ATBM_SMARTCONF_CONFIGURE,
			.magic_cnt = 1,
			.magic_time = 70, 
			.payload_time = 12000,
		};	
			
			ret = atbm_wifi_smartconfig_start_call_task(&st_cfg);
			
		}
		break;
		case ATBM_SMARTCONF_CONFIGURE:
		{
			
			struct smartconfig_config st_cfg = {
					.type = ATBM_SMARTCONF_CONFIGURE,
					.magic_cnt = 1,
					.magic_time = 150, 
					.payload_time = 12000,
				};	
			   
			atbm_ht_smt_setting(); 
			iot_printf("ht40_smartconfig_set_rx_cb!\n");
			ret = atbm_wifi_smartconfig_start_call_task(&st_cfg);
			
		}
		break;
		case JOYLINK_CONFIGURE: 
			{
#ifdef CONFIG_JOY_LINK	 
				atbm_joylink_start();
#endif//CONFIG_JOY_LINK
			} 
			break;
		default:
			break;
	}
	return ret;
}
/****************************************************************************
* Function:   	atbm_wifi_smart_config_stop
*
* Purpose:   	This function is used to stop smart configure
*
* Parameters: none
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/
FLASH_FUNC int atbm_wifi_smart_config_stop(void)
{	
	int ret= -1;
	if((!atbm_wifi_is_iftype_station())&&(!atbm_wifi_is_iftype_p2p_client())) {	
		iot_printf("not support scan in AP mode!\n");
		return ret;		
	}	
	if(!atbm_wifi_is_enabled()){
		iot_printf("not support not enabled!\n");
		return ret;
	}
	switch(smt_type){
		case EWLINK_CONFIGURE:
		case ATBM_SMARTCONF_CONFIGURE:
			if(atbm_wifi_is_smartconfig_enable()){
				atbm_wifi_smartconfig_stop_call_task();
		   	}	
			ret = 0;
			break;
		case JOYLINK_CONFIGURE:
#ifdef CONFIG_JOY_LINK	 
			ret = atbm_joylink_stop();
#endif//CONFIG_JOY_LINK
			break;
		default:
			break;
	}
	return ret;
}
#endif

hal_thread_t ap_touch_thread;
hal_thread_t ap_touch_monitor_thread;
u8 ap_touch_type  = AP_TOUCH_TYPE_AP_NOTIFY;
u8 ap_touch  = 0;//ap touch exit , 0: exit ,1 running
u8 ap_touch_stop_sync  = 0;//stop AT cmd set. 1 stop, 2 timeout ,0 running
u8 monitor_task_flag = 0;
u8 ap_touch_Task_flag = 0;
u8 noice_code[MAX_AP_TOUCH_NOICE_LEN+1];
u8 ap_touch_step  = 0;

extern 	uint32 AT_smart_config_flag ;

int atbm_wifi_ap_touch_step1_notify(int sock_id ,struct sockaddr_in * remote);

FLASH_FUNC void atbm_wifi_ap_touch_step1(u8 * recv_buffer)
{
	int sock_id = -1;
	int param = 0;
	struct sockaddr_in local_addr,remote;
	socklen_t remotelen = (socklen_t)sizeof(struct sockaddr);
	struct timeval timeout;

	memset(recv_buffer,0,MAX_AP_TOUCH_MSG_LEN);

	if ((sock_id = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
	{
		iot_printf("SOCK_DGRAM socket error!\n");
		return;
	}

	bzero(&local_addr, sizeof(struct sockaddr_in));
	bzero(&remote, sizeof(struct sockaddr_in));

	local_addr.sin_family = AF_INET;
	local_addr.sin_addr.s_addr = inet_addr("192.168.42.1");
	local_addr.sin_port = htons(9999);
	timeout.tv_sec  = 1;
	timeout.tv_usec = 0;
	param = setsockopt(sock_id, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

	if(param == -1)
	{
		iot_printf("set socket error...!\n");
		goto out;
	}

	param = bind(sock_id,(struct sockaddr*)&local_addr,sizeof(struct sockaddr_in));
	if(param == -1)
	{
		iot_printf("bind error.....!\n");
		goto out;
	}

	iot_printf("ap_touch_Task++1\r\n");
    while(ap_touch)
    {   
	   param = recvfrom(sock_id, recv_buffer, MAX_AP_TOUCH_MSG_LEN, 0,(struct sockaddr *)&remote, (socklen_t *)&remotelen);
	   if(param > 0)
	   {
		   iot_printf("recv_buffer %s\r\n",recv_buffer);
 		   //iot_printf("s_addr %x\r\n",remote.sin_addr.s_addr);
		   //iot_printf("recv_buffer %x\r\n",remote.sin_port);
		   //atbm_wifi_disconnect_call_task();
		   //sendto(sock_id, "yes", 4, 0,(struct sockaddr_in *)&remote, (socklen_t *)&remotelen);
		   //AP_Touch_add_work(AP_TOUCH_DONE_EVNT,recv_buffer);
		   if(atbm_wifi_ap_touch_step1_notify(sock_id,&remote)){
		   		ap_touch_step =2;
		   }
		   break;
	   }
	   else{
		   //lwip_sendto(sock_id, "no", 3, 0,(struct sockaddr_in *)&remote, (socklen_t *)&remotelen);
		   hal_sleep(1000);
	   }   
    }
out:

	iot_printf("ap_touch_Task--\r\n");
    if(sock_id >= 0)
    {
    	lwip_close(sock_id);

    }
}



int atbm_wifi_ap_touch_step1_notify(int sock_id ,struct sockaddr_in * remote)
{
#define NOTIFY_TYPE_AP_MSG_STEP1  		"NOTIFY_TYPE=AP"
#define NOTIFY_TYPE_NO_MSG_STEP1  		"NOTIFY_TYPE=NO"
#define NOTIFY_TYPE_MSG_ACK1    		"ACK=NOTIFY_TYPE="
//#define NOTIFY_TYPE_MSG_STEP2       "NOTIFY_STEP2"
	u8 tx_buffer[MAX_AP_TOUCH_MSG_LEN];
	u8 rx_buffer[MAX_AP_TOUCH_MSG_LEN];	
	int rxlen = 0;
	int loop = 100;
	struct sockaddr_in tx_remote;
	socklen_t remotelen = (socklen_t)sizeof(struct sockaddr);
	//int notify_step = 1;
	iot_printf("remote %s\r\n",inet_ntoa(*(struct in_addr*)&remote->sin_addr));
	
    bzero(&tx_remote, sizeof(struct sockaddr_in));
    tx_remote.sin_family = AF_INET;
    tx_remote.sin_addr.s_addr = remote->sin_addr.s_addr;
    tx_remote.sin_port = remote->sin_port;
	
	//memcpy(&tx_remote,remote,remotelen);
	memset(tx_buffer,0,sizeof(tx_buffer));
	if(ap_touch_type==AP_TOUCH_TYPE_AP_NOTIFY){
		memcpy(tx_buffer,NOTIFY_TYPE_AP_MSG_STEP1,strlen(NOTIFY_TYPE_AP_MSG_STEP1));
	}
	else {
		memcpy(tx_buffer,NOTIFY_TYPE_NO_MSG_STEP1,strlen(NOTIFY_TYPE_NO_MSG_STEP1));
	}
	while(ap_touch && loop >0){
	   
	   sendto(sock_id,tx_buffer,strlen((char *)tx_buffer),0,(struct sockaddr *)&tx_remote,sizeof(struct sockaddr));
	   rxlen = recvfrom(sock_id, rx_buffer, MAX_AP_TOUCH_MSG_LEN, 0,(struct sockaddr *)remote, (socklen_t *)&remotelen);
	   if(rxlen > 0)	   {
	   	
	   		iot_printf("rxr %s\r\n",rx_buffer);
		   if(memcmp(rx_buffer,NOTIFY_TYPE_MSG_ACK1,strlen(NOTIFY_TYPE_MSG_ACK1))==0){			
				//memset(tx_buffer,0,sizeof(tx_buffer));
				//memcpy(tx_buffer,NOTIFY_TYPE_MSG_STEP2,strlen(NOTIFY_TYPE_MSG_STEP2));
				iot_printf("ap_touch_step1_notify OK\r\n");
		   		return true;
		   }
	   }
	   else{
		   //lwip_sendto(sock_id, "no", 3, 0,(struct sockaddr_in *)&remote, (socklen_t *)&remotelen);
		   hal_sleep(500);
	   }   
	   loop--;
	}	
	return false;
}

FLASH_FUNC void atbm_wifi_ap_touch_step4(u8 * recv_buffer)
{
	int sock_id = -1;
	int loop = 40;
	int param = 0;
	struct sockaddr_in local_addr,remote;
	socklen_t remotelen = (socklen_t)sizeof(struct sockaddr);
	struct timeval timeout;
	iot_printf("ap_touch_step4 wait udp notify htons(9998)\r\n");

	memset(recv_buffer,0,MAX_AP_TOUCH_MSG_LEN);

	if ((sock_id = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
	{
		iot_printf("SOCK_DGRAM socket error!\n");
		return;
	}

	bzero(&local_addr, sizeof(struct sockaddr_in));
	bzero(&remote, sizeof(struct sockaddr_in));

	local_addr.sin_family = AF_INET;
	local_addr.sin_addr.s_addr = inet_addr("192.168.42.1");
	local_addr.sin_port = htons(9998);
	timeout.tv_sec  = 1;
	timeout.tv_usec = 0;
	param = setsockopt(sock_id, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

	if(param == -1)
	{
		iot_printf("set socket error...!\n");
		goto out;
	}

	param = bind(sock_id,(struct sockaddr*)&local_addr,sizeof(struct sockaddr_in));
	if(param == -1)
	{
		iot_printf("bind error.....!\n");
		goto out;
	}

	iot_printf("atbm_wifi_ap_touch_step4++1\r\n");
    while((ap_touch)&&(loop>0))
    {   
	   param = recvfrom(sock_id, recv_buffer, MAX_AP_TOUCH_MSG_LEN, 0,(struct sockaddr *)&remote, (socklen_t *)&remotelen);
	   if(param > 0)
	   {
		   iot_printf("step4 rx %s\r\n",recv_buffer);
		   
		   ap_touch_step =5;
		   break;
	   }
	   else{
		   //lwip_sendto(sock_id, "no", 3, 0,(struct sockaddr_in *)&remote, (socklen_t *)&remotelen);
		   hal_sleep(1000);
	   }   
	   loop--;
    }
out:

	iot_printf("atbm_wifi_ap_touch_step4--\r\n");
    if(sock_id >= 0)
    {
    	lwip_close(sock_id);

    }
}
/*
1. analyze the message from weixin,
2. connect the rx ap message
3. msg format"[passwordlen]+ssid+password+noice+bssid"
   bssid format "aa:bb:cc:dd:ee:ff"
   if not use bssid, bssid need in msg, bssid must set [00:00:00:00:00:00]
*/
void atbm_wifi_ap_touch_step2(u8* param)
{
	int mes_len;
	int iter = 0;
	int i = 0,j;
	u8 ssid[33];
	u8 str_bssid[MAX_AP_BSSID_LEN+1];
	int int_bssid[6];
	u8  bssid[6];
	u8 pwd[65];
	u8 msg[MAX_AP_TOUCH_MSG_LEN];
	char* pmsg=(char*)&msg[0];
	u8 ssid_len,pwd_len;
	int flag = 0;

    //Console_SetPolling(1);

	mes_len = strlen((char *)param);
	
	if(mes_len>=sizeof(msg))
		mes_len = sizeof(msg);
	
	if(mes_len < MAX_AP_TOUCH_NOICE_LEN+MAX_AP_BSSID_LEN+1/*min ssidlen*/+3/*head*/){
		iot_printf(" ap_touch message too short\n");
		return;
	}
	memset(str_bssid,  0, sizeof(str_bssid));
	memcpy(str_bssid,  param+mes_len-MAX_AP_BSSID_LEN, MAX_AP_BSSID_LEN);
	mes_len-=MAX_AP_BSSID_LEN;
	if((str_bssid[2]!=':')||(str_bssid[5]!=':')||(str_bssid[8]!=':')||(str_bssid[11]!=':')||(str_bssid[14]!=':')){
		iot_printf(" ap_touch message format err\n");
		return;
	}
	iot_printf("str_bssid %s\n",str_bssid);
	//just beacuse andes libc sscanf bug,sscanf args must int *, 
	//if args not int * , will exception
	sscanf((char *)str_bssid,"%02x:%02x:%02x:%02x:%02x:%02x",&int_bssid[0],&int_bssid[1],&int_bssid[2],
											&int_bssid[3],&int_bssid[4],&int_bssid[5]);
	bssid[0] = int_bssid[0];
	bssid[1] = int_bssid[1];
	bssid[2] = int_bssid[2];
	bssid[3] = int_bssid[3];
	bssid[4] = int_bssid[4];
	bssid[5] = int_bssid[5];
											
	memset(noice_code,  0, sizeof(noice_code));
	memcpy(noice_code,param+mes_len-MAX_AP_TOUCH_NOICE_LEN,MAX_AP_TOUCH_NOICE_LEN);
	mes_len-=MAX_AP_TOUCH_NOICE_LEN;
	iot_printf("message = %s len =%d noice_code %s["MACSTR"]\n",param,mes_len,noice_code,MAC2STR(bssid));
	memset(msg,  0, sizeof(msg));
	memset(ssid, 0, sizeof(ssid));
	memset(pwd,  0, sizeof(pwd));

	memcpy(msg,param,mes_len);

	//step 1: ssid lenth;
	if(msg[2] != ']' && msg[3] == ']')
	{
		//ssid len = xx
		pwd_len = 10*(msg[1] - '0') + (msg[2] - '0');
		mes_len -= 4;
		pmsg+=4;
	}
	else{
		//ssid len = x
		pwd_len = (msg[1] - '0');
		mes_len -= 3;
		pmsg+=3;
	}
	iot_printf("pwd_len = %d\n",pwd_len);
	if(mes_len <= pwd_len){ 			
		iot_printf("\r\n AP TOUCH FAIL4 pwd_len=%d mes_len %d\r\n",pwd_len,mes_len);    
		atbm_wifi_ap_touch_Stop(0);
		return ;
	}	
	
	ssid_len = mes_len - pwd_len;	
	if(ssid_len > 32 || pwd_len > 64){ 			
		iot_printf("\r\n AP TOUCH FAIL4 ssid_len=%d pwd_len=%d mes_len %d\r\n",ssid_len,pwd_len,mes_len);    
		atbm_wifi_ap_touch_Stop(0);
		return ;
	}
	
    iot_printf("pmsg1 [%s]  \n",pmsg);
	memcpy(ssid,pmsg,ssid_len);
	pmsg+=ssid_len;
    iot_printf("pmsg2 [%s]  \n",pmsg);
	memcpy(pwd,pmsg,pwd_len);
	pmsg+=pwd_len;
	
	/*
	 * wifi mode --> sta
	 */
	//atbm_wifi_disconnect_call_task();
	atbm_wifi_not_connect_ap_auto();
	atbm_wifi_stopap_call_task();
    atbm_wifi_change_wifimode(0);
    hal_sleep(1000);

    iot_printf("SSID [%.*s] \n", ssid_len, ssid);
	if(pwd_len == 5){
		iot_printf("PWD  [%.*s] \n",pwd_len, pwd);
		atbm_wifi_set_config(ssid, ssid_len,pwd, pwd_len, KEY_WEP, 0,bssid);
	}
	else if(pwd_len >=8){
		iot_printf("PWD  [%.*s] \n",pwd_len, pwd);
		atbm_wifi_set_config(ssid, ssid_len,pwd, pwd_len, KEY_WPA2, 0,bssid);
	}
	else if(pwd_len >0){
	    iot_printf("\r\n AP TOUCH FAIL pwd_len=%d\r\n",pwd_len);	   
		atbm_wifi_ap_touch_Stop(0);
		return ;
	}
	else {
		iot_printf("PWD NULL \n");
		atbm_wifi_set_config(ssid, ssid_len,(u8 *)"", 0, KEY_NONE, 0,bssid);
	}

	atbm_wifi_connect_ap_autoMgmt();
	
#ifdef CONFIG_8266_AT_CMD
	{
		uint32 config_type;
		struct atbmwifi_configure config;
		atbm_wifi_get_config(&config);
		if(ap_touch_type==AP_TOUCH_TYPE_AP_NOTIFY){ 	
			config_type = NEW_AP_TOUCH_NOTIFY;
		}else
		{
			config_type = NEW_AP_TOUCH;
		}
		UART_SendString("Smartconfig type:%d\nSmart get wifi info\nssid:%.*s\npassword:%.*s\n",
			config_type, config.ssid_len, config.ssid, config.password_len, config.password);
	}
#endif

	while(((atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok()) == 0)&&(iter < 30))
	{
		hal_sleep(1000);
		iot_printf("wait wifi_connect_ok:%d! \n", iter);
		iter = iter + 1;
		if(ap_touch == 0)
		{
			break;
		}
	}
	//just for test
	//AT_WifiStatus(NULL);
	if((iter <30 ) && ap_touch)
	{
	   iot_printf("\r\n AP TOUCH SUCCESS\r\n");
	   ap_touch_step = 3;
	}
	else{		
	    iot_printf("\r\n AP TOUCH FAIL\r\n");	   
		atbm_wifi_ap_touch_Stop(0);
		return ;
	}
	//AP_Touch_add_work(AP_TOUCH_END,NULL);
}


int atbm_wifi_ap_touch_step3(u8 * recv_buffer){
#define SSID_HALF "ATBM_AP_SUCCESS"
	u8 ssid[33];
	int i=0;	
	struct atbmwifi_configure config;
	
	
	set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_ipaddr, 192, 168, 42, 1);
	set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr, 192, 168, 42, 1);
	set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_ipmask, 255, 255, 255, 0);

	
	memset(&ssid,0,sizeof(ssid));
	memcpy(ssid,SSID_HALF,sizeof(SSID_HALF));
	memcpy(ssid+strlen(SSID_HALF),noice_code,MAX_AP_TOUCH_NOICE_LEN);
	
	memset(&config,0,sizeof(config));
	atbm_wifi_get_config(&config);
	
	iot_printf("create touch success AP %s ||noice_code= %s\n",ssid ,noice_code);
	if(atbm_wifi_is_iftype_ap() == 1){
		atbm_wifi_stopap_call_task();
		atbm_wifi_set_config(ssid,strlen((char*)ssid),(u8 *)"12345678",8,4,1,NULL);//3 WPA 4 WPA2
		atbm_wifi_startap_call_task();
	}else{
		atbm_wifi_disconnect_call_task();
		atbm_wifi_set_config(ssid,strlen((char*)ssid),(u8 *)"12345678",8,4,1,NULL);
		atbm_wifi_change_wifimode(1);
	}
	ap_touch_step = 4;
	//120S
	for(i = 0; i < 1200; i++)
	{	
		if (ap_touch == 0)
			break;
		if(atbm_wifi_get_sta_num()){	
			//wait weixin send notify,weixin get the connect success status
			atbm_wifi_ap_touch_step4(recv_buffer);
			break;
		}
		mdelay(100);
	}
	if(config.bssid[0]||config.bssid[1]||config.bssid[2]||
		config.bssid[3]||config.bssid[4]||config.bssid[5])
	{
		atbm_wifi_set_config(config.ssid,config.ssid_len,
			config.password,
			config.password_len,
			config.key_mgmt,
			config.key_id,
			config.bssid);
	}
	else {		
		atbm_wifi_set_config(config.ssid,config.ssid_len,
			config.password,
			config.password_len,
			config.key_mgmt,
			config.key_id,
			NULL);
	}
	iot_printf("\r\n >>>>>>>>>>touch_End_Callback END<<<<<<<<<<<<<\r\n");
	//	
	if(atbm_wifi_is_iftype_ap() == 1){
		//atbm_wifi_stopap_call_task();
		atbm_wifi_change_wifimode(0);
		hal_sleep(500);
	}
	return 0;
}

FLASH_FUNC void atbm_wifi_apTouchScan_cb(struct atbmwifi_scan_result *scan_result)
{
	int i;
	struct atbmwifi_configure config;
	memset(&config,0,sizeof(config));
	atbm_wifi_get_config(&config);


	for (i =0; i < scan_result->len; i++)
	{
		if(ap_touch_stop_sync)
			return;
		
		if (strncmp((char *)config.ssid,(char *) scan_result->info[i].ssid, scan_result->info[i].ssidlen) == 0)
		{
			UART_SendString("\n+AP_TOUCH:2\nFAIL\n");
			return;
		}
	}
	UART_SendString("\n+AP_TOUCH:1\nFAIL\n");
}


FLASH_FUNC void atbm_wifi_ap_touch_Task()
{
	u8	recv_buffer[MAX_AP_TOUCH_MSG_LEN] = {0};
	int iter=0;
	struct atbmwifi_configure config = {0};
	
	ap_touch_Task_flag = 1;
	atbm_wifi_ap_touch_step1(recv_buffer);
	if(ap_touch_step==2){
		atbm_wifi_ap_touch_step2(recv_buffer);
	}

	if(ap_touch_type==AP_TOUCH_TYPE_AP_NOTIFY){		
		if(ap_touch_step==3){
			atbm_wifi_ap_touch_step3(recv_buffer);
		}	
	}
	if(ap_touch_step != 0){
		while(((atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok()) == 0)&&(iter < 200))
		{			
			if(ap_touch_stop_sync)
			{
				goto timeout_stop;
			}
			iot_printf("wait wifi_connect_ok:%d! \n", iter);
			iter = iter + 1;
			hal_sleep(1000);
		}

	}
	if(atbm_wifi_is_iftype_station() && (ap_touch_stop_sync==0)){
		if (atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok())
		{
#if  !defined(CONFIG_8266_AT_CMD)
			UART_SendString("aptouch connected wifi\n");
#else
			UART_SendString("WIFI CONNECTED\n");
			UART_SendString("WIFI GOT IP\n");
			UART_SendString("smartconfig connected wifi\n");
#endif
		}else
		{
			atbm_wifi_get_config(&config);
			if (strncmp((char *)APTOUCH_AP_SSID, (char*)config.ssid, config.ssid_len))
			{
				int scan_count = 10;
				int scan_wait = 10;
				atbmwifi_scan_printf(0);
				while(1){
					iot_printf("atbm_wifi_scan\n");
					if(atbm_wifi_scan() == 0)
					{
						hal_sleep(100);
						while(atbm_wifi_scan_is_done() == -1){
							//iot_printf("wait scan done1\n");
							scan_wait--;
							if (scan_wait == 0)
							{
								UART_SendString("\n+AP_TOUCH:1\nFAIL\n"); //no scan
								goto out;
							}
							hal_sleep(500);
							
							if(ap_touch_stop_sync)
								goto timeout_stop;
						}
							
						iot_printf("atbm_wifi_apTouchScan_cb\n");
						atbm_wifi_process_scan_result(atbm_wifi_apTouchScan_cb);
						break;
					}
					else
					{
						hal_sleep(500);
						if(ap_touch_stop_sync)
							goto timeout_stop;
						scan_count--;
						iot_printf("scan again\n");
						if (scan_count <= 0)
						{
							UART_SendString("\n+AP_TOUCH:1\nFAIL\n"); // no scan
							break;
						}
					}
				}
				
			}
			else
			{
				UART_SendString("\n+AP_TOUCH:3\nFAIL\n");//no ssid = 3 , timeout =2
			}
#if  defined(CONFIG_8266_AT_CMD)			
			UART_SendString("smartconfig connected fail\n");
#endif
		}
	}
	else {
		iot_printf("ap_touch_stop_sync %d\n",ap_touch_stop_sync);
		goto timeout_stop;
		
	}
out:	
	atbm_wifi_ap_touch_Stop(0);
	ap_touch_Task_flag = 0;
	iot_printf("\r\n >>>>>>>>>>atbm_wifi_ap_touch_Task END<<<<<<<<<<<<<\r\n");
	return;

timeout_stop:
	
	if(ap_touch_stop_sync==0){//not connect
		if (strncmp((char *)APTOUCH_AP_SSID, (char*)config.ssid, config.ssid_len)==0)	{
			UART_SendString("\n+AP_TOUCH:3\nFAIL\n");//no ssid = 3 , timeout =2
		}
		else {
			UART_SendString("\n+AP_TOUCH:2\nFAIL\n");//timeout
		}
	}
	else if(ap_touch_stop_sync==2){//timeout stop			
		UART_SendString("\n+AP_TOUCH:2\nFAIL\n");//timeout
	}
#if  defined(CONFIG_8266_AT_CMD)		
	UART_SendString("smartconfig connected fail\n");
#endif
	atbm_wifi_ap_touch_Stop(0);
	ap_touch_Task_flag = 0;
	iot_printf("\r\n >>>>>>>>>>atbm_wifi_ap_touch_Task END2<<<<<<<<<<<<<\r\n");
	return;

}

void ap_touch_monitor_task(void *param)
{
	int ret;
	struct ap_touch_monit_task_msg msg;
	u32 timeStart_ms, stop_ms;
	timeStart_ms = hal_time_get();
	monitor_task_flag = 1;
	while(ap_touch)
	{
		stop_ms = hal_time_get();
		if((s32)stop_ms  - (s32)timeStart_ms > (180000)) {
			ap_touch_stop_sync=2;
			atbm_wifi_ap_touch_Stop(0);
            break;
		}
		hal_sleep(500);
		
	}
	monitor_task_flag = 0;
}

/****************************************************************************
* Function:   	atbm_wifi_ap_touch_start
*
* Purpose:   	This function is used to start ap_touch configure
*
* Parameters: none
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/
FLASH_FUNC int atbm_wifi_ap_touch_start(int type)
{
	if (AT_smart_config_flag != 0)
	{
		iot_printf("smartconfig running\n");
		return -1;
	}
	iot_printf("\n ********AP Touch!******** \n");

	atbm_wifi_ap_touch_Stop(1);

	int ret = -1;
    const u8 *ssid = (u8 *)APTOUCH_AP_SSID;
	
	ap_touch_type  = type;

	if((ap_touch == 1)||monitor_task_flag||ap_touch_Task_flag){
		iot_printf( "ap touch now!please try later!");
		return -1;
	}

	if(!atbm_wifi_is_enabled()){
		iot_printf( "ap touch not support not enabled!\n");
		return -1;
	}

	ap_touch = 1;
    ap_touch_step =1;
	ap_touch_stop_sync = 0;
	atbm_wifi_disconnect_call_task();

	set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_ipaddr, 192, 168, 42, 1);
	set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr, 192, 168, 42, 1);
	set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_ipmask, 255, 255, 255, 0);

	if(atbm_wifi_is_iftype_ap() == 1){
		atbm_wifi_stopap_call_task();
		atbm_wifi_set_config((u8*)ssid,strlen((char*)ssid),(u8*)"12345678",8,4,1,NULL);//3 WPA 4 WPA2
		atbm_wifi_startap_call_task();
	}else{
		atbm_wifi_set_config((u8*)ssid,strlen((char*)ssid),(u8*)"12345678",8,4,1,NULL);
		atbm_wifi_change_wifimode(1);
	}

    //if(AP_Touch_monitor_thread_msg == NULL)
    //{
    //	AP_Touch_monitor_thread_msg = xQueueCreate(8, sizeof(struct ap_touch_monit_task_msg));
    //}else{
    //	iot_printf("AP_Touch_monitor_thread_msg != NULL\n");
    //	return -1;
    //}

	//if(AP_Touch_monitor_thread_msg == NULL){
	//	iot_printf("AP_Touch_monitor_thread_msg create err\n");
	//	return -1;
	//}
	//create task1
	sys_thread_new("AP_TOUCH_MONI", ap_touch_monitor_task, NULL,CONFIG_MAIN_STACK_SIZE,CONFIG_TCPAPP_THREAD_PRIORITY);

    iot_printf("ap_touch_monitor_thread ok\n");

	//create task2
    sys_thread_new("AP_Touch", atbm_wifi_ap_touch_Task, NULL,CONFIG_MAIN_STACK_SIZE,CONFIG_TCPAPP_THREAD_PRIORITY);
	iot_printf("ap_touch_thread ok\n");

	return 0;

}


//sync =1
FLASH_FUNC void atbm_wifi_ap_touch_Stop(bool sync)
{
	int loop = 50;
	//when at cmd sync =1
	if(sync){
		ap_touch_stop_sync = 1;
	}
	
	if(ap_touch == 0)
	{
		return;
	}
	ap_touch_step = 0;
	ap_touch = 0;
	if(sync){
		while(monitor_task_flag == 1 || ap_touch_Task_flag == 1)
		{
			loop--;
			hal_sleep(100);
			if(loop<=0)
			{
				iot_printf("<ERROR>monitor_task_flag = %d, ap_touch_Task_flag = %d\n",monitor_task_flag,ap_touch_Task_flag);
				break;
			}
		}
	}

	if(atbm_wifi_is_iftype_ap() == 1){
		//atbm_wifi_stopap_call_task();
		atbm_wifi_change_wifimode(0);
	}


	iot_printf("\r\n >>>>>>>>>>AP Touch STOP<<<<<<<<<<<<<\r\n");
}

typedef  void (*SNIFFER_CB)(u8 *buf, u16 len);
static SNIFFER_CB sniffer_cb = NULL;
static SNIFFER_CB rx_mgmt_cb = NULL;

FLASH_FUNC void atbm_rx_sniffer_register(SNIFFER_CB cb)
{
	sniffer_cb = cb;
}

FLASH_FUNC void atbm_rx_mgmt_register(SNIFFER_CB cb)
{
	rx_mgmt_cb = cb;
}

#if SMARTCONFIG_SUPPORT
FLASH_FUNC void atbm_wifi_smart_config_rx(void * hw_priv,struct pbuf *skb,int channel)
{
	switch(smt_type){		
		case ATBM_SMARTCONF_CONFIGURE:
			smartconfig_start_rx(hw_priv,skb,channel);  //native be compative with airkiss smartconfig.
			break;
		case EWLINK_CONFIGURE:    //fifo mode, internal used ATBM smartconfig RX when enter monitor phase.
		
#ifdef CONFIG_EWL_LINK	 
			ew_smartconfig_start_rx(hw_priv,skb,channel);
			//smartconfig_start_rx(hw_priv,skb,channel);  
#endif //CONFIG_JOY_LINK
			break;
		case JOYLINK_CONFIGURE: 
#ifdef CONFIG_JOY_LINK	 
			joylink_smnt_datahandler(OS_SKB_DATA(skb), OS_SKB_LEN(skb));
#endif//CONFIG_JOY_LINK
			break;
		case ALIYUN_CONFIGURE:
#if defined(CONFIG_ALI_YUN)	|| defined(CONFIG_ALI_OS)
			HAL_Awss_Rx_hander(skb,channel);
#endif//CONFIG_ALI_YUN
			break;
		case TUYA_CONFIGURE:
			if(sniffer_cb)
				sniffer_cb(OS_SKB_DATA(skb), OS_SKB_LEN(skb));			
			break;
		default:
			break;
	}
}
#endif

#if defined(CONFIG_ALI_OS) || defined(CONFIG_TUYA_YUN)

FLASH_FUNC void atbm_wifi_mgmt_rx(u8 *buff, u16 len, char rssi)
{
#if defined(CONFIG_ALI_OS)
	HAL_Awss_MGMT_Rx_hander(buff, len, rssi);
#endif
	if(rx_mgmt_cb)
		rx_mgmt_cb(buff, len);
}
#endif


