/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  redistribute it and/or modify
 *
*****************************************************************************************************************/

#include "hal.h"
#include "os_net_type.h"
#include "app_flash_param.h"
#include "atbm_wifi_driver_api_export.h"
#include "app_wifi_config.h"
#include "atbm_etf.h"
#if OTA_HASH_ECDSA_SIGN_CHECK
#include "cipher/p256m.h"
#include "cipher/atbm_hash.h"
#endif

#if defined(CONFIG_ALI_OS) || defined(CONFIG_TUYA_YUN)
#define BLOCK_ERASE_EXTERN   1
#else
#define BLOCK_ERASE_EXTERN   0
#endif
/*所有的flash code block都erase，在函数中等待的时间太长有时候会导致，wifi 断网，所有把等待函数分散到每次写函数中*/
//just erase updata flag SECTOR
u16_t fw_chksum(void *dataptr, u16_t len, u32 *check_all_zero);

#if OTA_HASH_ECDSA_SIGN_CHECK
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
struct OtaFwHashEcdsaSignHeader gOtaEdcsaHeader;
#endif
#endif

struct cert_save_info{
	u8 data[2048];
	u16 length;
	u8 reserved[2];
};

#if (USED_FLASH_CERT||USE_HI_SDIO)
PRIVATE struct cert_save_info cert_info;
PRIVATE struct cert_save_info priv_key_info;
PRIVATE struct cert_save_info root_ca_info;
#endif //USED_FLASH_CERT

struct iot_updata_param_flag {
	struct iot_updata_param iot_updata;
	struct iot_updata_param updata_rx;
};
extern struct wifi_configure *softap_cfg;
extern struct wifi_configure *hmac_cfg;
extern  struct flash_boot_volatile_section iot_boot_volatile_sect;
extern struct flash_boot_volatile_section iot_boot_volatile_bak_sect;
extern  struct flash_boot_const_section iot_boot_const_sect;

//set for assoc request listen_itvl param, default 3
extern  u16 g_assoc_listen_itvl;

extern void Console_SetPolling(int Polling);
struct flash_boot_volatile_section_save_flag iot_boot_volatile_save_flag;


struct iot_device_param flash_user_key_bak;
struct iot_uart_param uart_user_params;
#ifdef CONFIG_SAE
extern int sae_default_groups[];
#endif
const u16 FLASH_REAL_SIZE = FLASH_SIZE;

void atbm_wifi_not_connect_ap_auto()
{
	iot_boot_volatile_sect.wifi_param.wifi_auto_connect =0;
}

void atbm_wifi_connect_ap_auto()
{
	iot_boot_volatile_sect.wifi_param.wifi_auto_connect =1;
}

void flash_param_config_init()
{
	int origiBlock_valid = 1;
	int bakBlock_valid = 1;
	u32 check_all_zero;
	struct flash_boot_volatile_section flash_volatile_data_read;
	struct flash_boot_volatile_section flash_volatile_data_bak_read;
	struct flash_boot_const_section flash_const_data_read;
	struct flash_boot_volatile_section *flash_volatile_data = NULL;
	struct flash_boot_volatile_section *flash_volatile_data_bak = NULL;
	struct flash_boot_const_section *flash_const_data = NULL;

#if WIFI_PASSWORD_FLASH_ENC  
    unsigned char aes_ram[64];
    int encryped = 0; 

#endif

	flash_read(flash_info.flash_boot_param_section2_addr,  (u32 *)&flash_volatile_data_read, sizeof(struct flash_boot_volatile_section));
	flash_read(flash_info.flash_boot_param_section2_bak_addr,  (u32 *)&flash_volatile_data_bak_read, sizeof(struct flash_boot_volatile_section));
	flash_read(flash_info.flash_boot_param_section_addr,  (u32 *)&flash_const_data_read, sizeof(struct flash_boot_const_section));

	flash_volatile_data = &flash_volatile_data_read;
	flash_volatile_data_bak = &flash_volatile_data_bak_read;
	flash_const_data = &flash_const_data_read;
#if 0
      os_memcpy(enc_data, flash_volatile_data,sizeof(struct flash_boot_volatile_section));  
       
       ATBM_set_hardware(ATBM_CHIPER_TYPE_AES128,ATBM_CHIPER_MODE_CTR, (u8 *)key,(128/8), (u8 *)iv,flash_volatile_data,enc_data,sizeof(struct flash_boot_volatile_section),1,0);
       ATBM_set_hardware(ATBM_CHIPER_TYPE_AES128,ATBM_CHIPER_MODE_CTR, (u8 *)key,(128/8), (u8 *)iv,enc_data,flash_volatile_data,sizeof(struct flash_boot_volatile_section),0,0);
#endif

	os_memcpy(&iot_boot_volatile_sect,flash_volatile_data,sizeof(struct flash_boot_volatile_section));
	os_memcpy(&iot_boot_volatile_bak_sect,flash_volatile_data_bak,sizeof(struct flash_boot_volatile_section));
	os_memcpy(&iot_boot_const_sect,flash_const_data,sizeof(struct flash_boot_const_section));

#if 0 
    flash_read(flash_info.flash_boot_param_section2_addr,  (u32 *)&enc_data, sizeof(struct flash_boot_volatile_section));   
     ret =  os_memcmp(enc_data, flash_volatile_data, sizeof(struct flash_boot_volatile_section));     
    iot_printf(" ret:%d\n", ret);
#endif

	//checksum for both origin and bak, if both of them checksum fail, we use original param.
	if(origiBlock_valid){
		if (fw_chksum(&iot_boot_volatile_sect, sizeof(struct flash_boot_volatile_section)-4, &check_all_zero) != iot_boot_volatile_sect.checksum)
		{
			origiBlock_valid = 0;
		}
		else if (iot_boot_volatile_sect.checksum == 0 && check_all_zero)
		{
			iot_printf("iot_boot_volatile_sect is 0\n");
			origiBlock_valid = 0;
		}
	}
	if (bakBlock_valid){
		if (fw_chksum(&iot_boot_volatile_bak_sect, sizeof(struct flash_boot_volatile_section)-4, &check_all_zero) != iot_boot_volatile_bak_sect.checksum)
		{
			bakBlock_valid = 0;
		}
		else if (iot_boot_volatile_bak_sect.checksum == 0 && check_all_zero)
		{
			iot_printf("iot_boot_volatile_bak_sect is 0\n");
			bakBlock_valid = 0;
		}
	}
	if ((origiBlock_valid == 0) && (bakBlock_valid == 0))
	{
		iot_printf("O&B, param both invalid, use O\n");
	}
	else if ((origiBlock_valid == 1) && (bakBlock_valid == 0))
	{
		iot_printf("O param valid, B param invalid\n");
		flash_param_write(flash_info.flash_boot_param_section2_bak_addr,(u8 *)&iot_boot_volatile_sect,sizeof(struct flash_boot_volatile_section));
	}
	else if ((origiBlock_valid == 0) && (bakBlock_valid == 1))
	{
		iot_printf("O param invalid, B param valid\n");
		os_memcpy(&iot_boot_volatile_sect, &iot_boot_volatile_bak_sect, sizeof(iot_boot_volatile_sect));
		flash_param_write(flash_info.flash_boot_param_section2_addr,(u8 *)&iot_boot_volatile_bak_sect,sizeof(struct flash_boot_volatile_section));
	}
	else{
		iot_printf("O&B, boot param both valid\n");
		if (iot_boot_volatile_sect.checksum != iot_boot_volatile_bak_sect.checksum)
		{
			iot_printf("update backup param\n");
			flash_param_write(flash_info.flash_boot_param_section2_bak_addr,(u8 *)&iot_boot_volatile_sect,sizeof(struct flash_boot_volatile_section));
		}
	}

	//发生参数区版本变化或boot_param非VALID时强制更新版本为当次版本，并更新校验和写入原始区和备份区
	if ((flash_volatile_data->flash_boot_volatile_version != FLASH_VOLATILE_VERION)
		|| (iot_boot_volatile_sect.valid_boot_param != BOOT_VALID_FLAG)){
		iot_boot_volatile_sect.flash_boot_volatile_version = FLASH_VOLATILE_VERION;
		iot_boot_volatile_sect.checksum = fw_chksum(&iot_boot_volatile_sect, sizeof(struct flash_boot_volatile_section)-4, NULL);
		flash_param_write(flash_info.flash_boot_param_section2_addr,(u8 *)&iot_boot_volatile_sect,sizeof(struct flash_boot_volatile_section));
		flash_param_write(flash_info.flash_boot_param_section2_bak_addr,(u8 *)&iot_boot_volatile_sect,sizeof(struct flash_boot_volatile_section));
	}

#if WIFI_PASSWORD_FLASH_ENC
	//dec password for wifi connection application.  iot_boot_volatile_sect was read from flash in this funciton, so decrypt it here. 
	encryped = hal_aes_not_encrypted_check(iot_boot_volatile_sect.wifi_param.password, 64);

	if((flash_volatile_data_read.wifi_param.reserve2 == PWD_AES_ENC_FLAG)&&(encryped == 1)){
		hal_aes_pwd(iot_boot_volatile_sect.wifi_param.password, aes_ram,64, 0);
		//copy back to wifi params
		os_memcpy(iot_boot_volatile_sect.wifi_param.password,  aes_ram, 64);
	}
#endif

	//set for assoc request listen_itvl param, default 3
	g_assoc_listen_itvl = 3;

	iot_boot_volatile_save_flag.valid_AP_tcpip_param 		= BOOT_VALID_FLAG;
	iot_boot_volatile_save_flag.valid_boot_param			= BOOT_VALID_FLAG;
	iot_boot_volatile_save_flag.valid_flashcode_enc_param 	= BOOT_VALID_FLAG;
	iot_boot_volatile_save_flag.valid_iot_bootInitRegister = BOOT_VALID_FLAG;
	iot_boot_volatile_save_flag.valid_STA_tcpip_param 		= BOOT_VALID_FLAG;
#if CONFIG_DOUBLE_IP
	iot_boot_volatile_save_flag.valid_STA_static_tcpip_param = BOOT_VALID_FLAG;
#endif
	iot_boot_volatile_save_flag.valid_TCP_socket_param	 	= BOOT_VALID_FLAG;
	iot_boot_volatile_save_flag.valid_uart_param			= BOOT_VALID_FLAG;
	iot_boot_volatile_save_flag.valid_wifi_param			= BOOT_VALID_FLAG;

	hmac_cfg = &iot_boot_volatile_sect.wifi_param;
	//iot_printf("flash_param_config_init1 valid %x wifimode %x\n",iot_boot_volatile_sect.valid_boot_param ,iot_boot_volatile_sect.wifi_param.wifimode);
	iot_boot_volatile_sect.wifi_param.wifi_auto_connect=1;

	if(iot_boot_volatile_sect.valid_boot_param == BOOTLOAD_VALID_FLAG){
		if(iot_boot_volatile_sect.boot_param.flash_size!= FLASH_SIZE){
			iot_printf("\n\n<WARNING> bootloader may err!! flash_size %d %d\n\n",iot_boot_volatile_sect.boot_param.flash_size,FLASH_SIZE);
		}
	}

	if(iot_boot_volatile_sect.valid_boot_param != BOOT_VALID_FLAG){
		iot_boot_volatile_sect.boot_param.iot_version= 0;
		iot_boot_volatile_sect.boot_param.bootdelay = 3;
		//iot_boot_volatile_sect.boot_param.static_ip = 0;
		iot_boot_volatile_sect.boot_param.smartconfig= 0;
		iot_boot_volatile_sect.boot_param.b_usedMacaddr = 0;
		//iot_boot_volatile_sect.default_wifi_mode=flash_default_wifi_mode_sta;
		//iot_boot_volatile_sect.boot_param.msgwaittimer= 60;
	}
	if((iot_boot_volatile_sect.default_wifi_mode != flash_default_wifi_mode_sta) &&
		(iot_boot_volatile_sect.default_wifi_mode != flash_default_wifi_mode_ap) &&
		(iot_boot_volatile_sect.default_wifi_mode != flash_default_wifi_mode_apsta)){
		iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_sta;
	}
#if CONFIG_APSTA_NAPT &&  !CONFIG_INDEPENDENT_APSTA && !NAPT_SPI_BRIDGE
	iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_apsta;
#endif
	DBG_Printf("iot wifi default_wifi_mode %d wifi_auto_connect %d\n",iot_boot_volatile_sect.default_wifi_mode,hmac_cfg->wifi_auto_connect);
	if((iot_boot_volatile_sect.default_wifi_mode==flash_default_wifi_mode_sta) 
#if CONFIG_APSTA_NAPT
		|| (iot_boot_volatile_sect.default_wifi_mode==flash_default_wifi_mode_apsta)
#endif
		) {
		if(iot_boot_volatile_sect.valid_wifi_param != BOOT_VALID_FLAG){
			//DBG_Printf("iot wifi param not set,use default\n");
			os_memcpy(hmac_cfg->ssid,DEFAULT_STA_SSID,strlen(DEFAULT_STA_SSID));
			hmac_cfg->ssid_len = strlen(DEFAULT_STA_SSID);
			os_memcpy(hmac_cfg->password,DEFAULT_STA_PWD,strlen(DEFAULT_STA_PWD));
			hmac_cfg->password_len = strlen(DEFAULT_STA_PWD);
			hmac_cfg->key_mgmt= KEY_WPA2;
			hmac_cfg->privacy = 1;
			memset(hmac_cfg->bssid, 0, 6);
			hmac_cfg->bssid_set = 0;
#ifdef CONFIG_PS_ENABLE
			iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_MODEM_SLEEP;
#else //CONFIG_PS_ENABLE
			iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
#endif //CONFIG_PS_ENABLE
			//iot_boot_volatile_sect.wifi_param.wifimode= 0;
			iot_boot_volatile_sect.wifi_param.beacon_listen_intvl= 0;
			hmac_cfg->country_id = DEFAULT_COUNTRY;
			hmac_cfg->channel_no = DEFAULT_CHANNEL_VALUE;
		}
		else{
			if(hmac_cfg->channel_no == 0){
				hmac_cfg->channel_no = DEFAULT_CHANNEL_VALUE;
			}
			if(hmac_cfg->country_id >= country_MAX){
				hmac_cfg->country_id = DEFAULT_COUNTRY;
			}
		}
		hmac_cfg->ap_mode = 0;
#ifdef CONFIG_SAE
#ifdef CONFIG_IEEE80211W
		hmac_cfg->ieee80211w = MGMT_FRAME_PROTECTION_OPTIONAL;
#endif
		if (KEY_WPA3 == hmac_cfg->key_mgmt)
		{
#ifdef CONFIG_IEEE80211W
			hmac_cfg->ieee80211w = MGMT_FRAME_PROTECTION_REQUIRED;
#endif
		}
		hmac_cfg->sae_password_id = NULL;
		hmac_cfg->sae_groups = (int *)sae_default_groups;
#endif//#ifdef CONFIG_SAE
	}
	else {
		if(iot_boot_volatile_sect.valid_wifi_ap_param != BOOT_VALID_FLAG){
			os_memcpy(hmac_cfg->ssid,DEFAULT_AP_SSID,strlen(DEFAULT_AP_SSID));
			hmac_cfg->ssid_len = strlen(DEFAULT_AP_SSID);
			os_memcpy(hmac_cfg->password,DEFAULT_AP_PWD,strlen(DEFAULT_AP_PWD));
			hmac_cfg->password_len = strlen(DEFAULT_AP_PWD);
			hmac_cfg->key_mgmt= KEY_WPA2;
			hmac_cfg->privacy = 1;
			memset(hmac_cfg->bssid, 0, 6);
			hmac_cfg->bssid_set = 0;
			iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
			//iot_boot_volatile_sect.wifi_param.wifimode= 1;
			hmac_cfg->country_id = DEFAULT_COUNTRY;
			hmac_cfg->channel_no = DEFAULT_CHANNEL_VALUE;
		}else
		{
			if ((hmac_cfg->ssid_len > (sizeof(hmac_cfg->ssid)))
				||(hmac_cfg->password_len > (sizeof(hmac_cfg->password))))
			{
				os_memcpy(hmac_cfg->ssid,DEFAULT_AP_SSID,strlen(DEFAULT_AP_SSID));
				hmac_cfg->ssid_len = strlen(DEFAULT_AP_SSID);
				os_memcpy(hmac_cfg->password,DEFAULT_AP_PWD,strlen(DEFAULT_AP_PWD));
				hmac_cfg->password_len = strlen(DEFAULT_AP_PWD);
				hmac_cfg->key_mgmt= KEY_WPA2;
				hmac_cfg->privacy = 1;
				memset(hmac_cfg->bssid, 0, 6);
				hmac_cfg->bssid_set = 0;
				iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
				//iot_boot_volatile_sect.wifi_param.wifimode= 1;
				hmac_cfg->country_id = DEFAULT_COUNTRY;
				hmac_cfg->channel_no = DEFAULT_CHANNEL_VALUE;
			}
		}
		
		hmac_cfg->ap_mode = 1;
	}

	SET_LMAC_SLEEP_MODE(iot_boot_volatile_sect.wifi_param.system_sleep_mode);
	if((iot_boot_volatile_sect.wifi_param.beacon_listen_intvl == 0)
		|| (iot_boot_volatile_sect.wifi_param.beacon_listen_intvl > BEACON_LISTEN_INTVL_MAX)){
		iot_boot_volatile_sect.wifi_param.beacon_listen_intvl=1;
	}
	hmac_cfg->hw_fix_rate_id = 0xff;
	
	if(iot_boot_volatile_sect.valid_uart_param != BOOT_VALID_FLAG){
		iot_boot_volatile_sect.uart_param.uart_Baudrate= 115200;
		iot_boot_volatile_sect.uart_param.uart_DataBits = 8;
		iot_boot_volatile_sect.uart_param.uart_Parity = 0;
		iot_boot_volatile_sect.uart_param.uart_StopBits = 1;
#ifdef CONFIG_8266_AT_CMD
		iot_boot_volatile_sect.uart_param.flow_ctl = 2;
#else
		iot_boot_volatile_sect.uart_param.flow_ctl = 0;
#endif
	}

	/***************AP mode iot_boot_sect*********************/
	if(iot_boot_volatile_sect.valid_AP_tcpip_param != BOOT_VALID_FLAG){
		iot_boot_volatile_sect.AP_tcpip_param.iot_listen_port = 1234;
		iot_boot_volatile_sect.AP_tcpip_param.iot_connect_rport = 1234;
		iot_boot_volatile_sect.AP_tcpip_param.iot_connect_lport = 1234;
		iot_boot_volatile_sect.AP_tcpip_param.static_ip = 1;
		set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_ipaddr, 192, 168, 43,  1);
		set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_gwaddr, 192, 168, 43,  1);
		set_ip_ipaddr(iot_boot_volatile_sect.AP_tcpip_param.static_ipmask, 255, 255, 255, 0);
	}
	/***************STA mode i iot_boot_sect*********************/
	if(iot_boot_volatile_sect.valid_STA_tcpip_param != BOOT_VALID_FLAG){
		iot_boot_volatile_sect.STA_tcpip_param.iot_listen_port = 1234;
		iot_boot_volatile_sect.STA_tcpip_param.iot_connect_rport = 1234;
		iot_boot_volatile_sect.STA_tcpip_param.iot_connect_lport = 1234;
		iot_boot_volatile_sect.STA_tcpip_param.static_ip = 0;
		iot_boot_volatile_sect.STA_tcpip_param.static_dns = 0;
		set_ip_ipaddr(iot_boot_volatile_sect.STA_tcpip_param.static_ipaddr, 192, 168, 1,  20 );
		set_ip_ipaddr(iot_boot_volatile_sect.STA_tcpip_param.static_gwaddr, 192, 168, 1,  1);
		set_ip_ipaddr(iot_boot_volatile_sect.STA_tcpip_param.static_ipmask, 255, 255, 255, 0);
		set_ip_ipaddr(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr1, 0, 0, 0, 0);
		set_ip_ipaddr(iot_boot_volatile_sect.STA_tcpip_param.static_dnsaddr2, 0, 0, 0, 0);
	}
    /***************STA static ip  iot_boot_sect*********************/
#if CONFIG_DOUBLE_IP
	if( iot_boot_volatile_sect.valid_STA_static_tcpip_param != BOOT_VALID_FLAG){
		iot_boot_volatile_sect.STA_static_tcpip_param.iot_listen_port = 1234;
		iot_boot_volatile_sect.STA_static_tcpip_param.iot_connect_rport = 1234;
		iot_boot_volatile_sect.STA_static_tcpip_param.iot_connect_lport = 1234;
		iot_boot_volatile_sect.STA_static_tcpip_param.static_ip = 0;
		iot_boot_volatile_sect.STA_static_tcpip_param.static_dns = 0;
		set_ip_ipaddr(iot_boot_volatile_sect.STA_static_tcpip_param.static_ipaddr, 192, 168, 1,  21 );
		set_ip_ipaddr(iot_boot_volatile_sect.STA_static_tcpip_param.static_gwaddr, 192, 168, 1,  1);
		set_ip_ipaddr(iot_boot_volatile_sect.STA_static_tcpip_param.static_ipmask, 255, 255, 255, 0);
		set_ip_ipaddr(iot_boot_volatile_sect.STA_static_tcpip_param.static_dnsaddr1, 0, 0, 0, 0);
		set_ip_ipaddr(iot_boot_volatile_sect.STA_static_tcpip_param.static_dnsaddr2, 0, 0, 0, 0);
	}
#endif

	//uart_user_params.uart_Baudrate = 9600;
	uart_user_params.uart_Baudrate = iot_boot_volatile_sect.uart_param.uart_Baudrate;
	uart_user_params.uart_DataBits = iot_boot_volatile_sect.uart_param.uart_DataBits;
	uart_user_params.uart_StopBits = iot_boot_volatile_sect.uart_param.uart_StopBits;
	uart_user_params.uart_Parity   = iot_boot_volatile_sect.uart_param.uart_Parity;
	uart_user_params.flow_ctl	   = iot_boot_volatile_sect.uart_param.flow_ctl;
#if CONFIG_APSTA_NAPT
	softap_cfg = &iot_boot_volatile_sect.wifi_param_ap;
	softap_cfg->hw_fix_rate_id = 0xff;
	if(iot_boot_volatile_sect.valid_wifi_ap_param != BOOT_VALID_FLAG){
		os_memcpy(softap_cfg->ssid,DEFAULT_AP_SSID,strlen(DEFAULT_AP_SSID));
		softap_cfg->ssid_len = strlen(DEFAULT_AP_SSID);
		os_memcpy(softap_cfg->password,DEFAULT_AP_PWD,strlen(DEFAULT_AP_PWD));
		softap_cfg->password_len = strlen(DEFAULT_AP_PWD);
		softap_cfg->key_mgmt= KEY_WPA2;
		softap_cfg->privacy = 1;
		memset(softap_cfg->bssid, 0, 6);
		softap_cfg->bssid_set = 0;
		iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
		softap_cfg->ap_mode = 1;
		//softap_cfg->wifimode = 1;
		softap_cfg->country_id = DEFAULT_COUNTRY;
		softap_cfg->channel_no = DEFAULT_CHANNEL_VALUE;	
		//iot_boot_volatile_sect.valid_wifi_ap_param = BOOT_VALID_FLAG;
	}else{
		if ((softap_cfg->ssid_len > (sizeof(softap_cfg->ssid)))
			||(softap_cfg->password_len > (sizeof(softap_cfg->password))))
		{
			os_memcpy(softap_cfg->ssid,DEFAULT_AP_SSID,strlen(DEFAULT_AP_SSID));
			softap_cfg->ssid_len = strlen(DEFAULT_AP_SSID);
			os_memcpy(softap_cfg->password,DEFAULT_AP_PWD,strlen(DEFAULT_AP_PWD));
			softap_cfg->password_len = strlen(DEFAULT_AP_PWD);
			softap_cfg->key_mgmt= KEY_WPA2;
			softap_cfg->privacy = 1;
			memset(softap_cfg->bssid, 0, 6);
			softap_cfg->bssid_set = 0;
			iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
			//iot_boot_volatile_sect.wifi_param.wifimode= 1;
			softap_cfg->country_id = DEFAULT_COUNTRY;
			softap_cfg->channel_no = DEFAULT_CHANNEL_VALUE;
		}
	}
	softap_cfg->ap_mode = 1;
	softap_cfg->ap_hidden_ssid = 0;
#endif
	
#ifdef CONFIG_EWLINK_SMARTCONFIG
	iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_sta;
	hmac_cfg->ap_mode = 0;
#endif  //CONFIG_EWLINK_SMARTCONFIG
	hmac_cfg->ap_hidden_ssid = 0;
}

FLASH_FUNC void flash_param_config_reset()
{
	os_memset(&iot_boot_volatile_sect, 0x0,sizeof(struct flash_boot_volatile_section));

	flash_param_write(flash_info.flash_boot_param_section2_addr,(u8 *)&iot_boot_volatile_sect,sizeof(iot_boot_volatile_sect));
	flash_param_write(flash_info.flash_boot_param_section2_bak_addr,(u8 *)&iot_boot_volatile_sect,sizeof(iot_boot_volatile_sect));
}
SEC_TEXT_L0_FUNC void flash_param_config_save()
{
	//iot_printf("flash_param_config_saveiot_boot_sect.valid_uart_param: %d \n",iot_boot_volatile_sect.valid_uart_param);
	struct flash_boot_volatile_section flash_volatile_data_read;
	struct flash_boot_volatile_section *flash_volatile_data = NULL;
	struct flash_boot_volatile_section *flash_volatile_data_tmp;
    
#if WIFI_PASSWORD_FLASH_ENC   
    unsigned char aes_ram[64];
#endif
	flash_read(flash_info.flash_boot_param_section2_addr,  (u32 *)&flash_volatile_data_read, sizeof(struct flash_boot_volatile_section));
	flash_volatile_data = &flash_volatile_data_read;

	flash_volatile_data_tmp = (struct flash_boot_volatile_section *)malloc(sizeof(struct flash_boot_volatile_section));
	if (flash_volatile_data_tmp == NULL)
	{
		return;
	}
	os_memcpy(flash_volatile_data_tmp, flash_volatile_data, sizeof(struct flash_boot_volatile_section));

	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_dhcpd_param)
	{
		memcpy(&flash_volatile_data_tmp->dhcpd_param, &iot_boot_volatile_sect.dhcpd_param, sizeof(iot_boot_volatile_sect.dhcpd_param));
		flash_volatile_data_tmp->valid_dhcpd_param = iot_boot_volatile_sect.valid_dhcpd_param;
	}

	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_AP_tcpip_param)
	{
		memcpy(&flash_volatile_data_tmp->AP_tcpip_param, &iot_boot_volatile_sect.AP_tcpip_param, sizeof(iot_boot_volatile_sect.AP_tcpip_param));
		flash_volatile_data_tmp->valid_AP_tcpip_param = iot_boot_volatile_sect.valid_AP_tcpip_param;
	}

	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_boot_param)
	{
		memcpy(&flash_volatile_data_tmp->boot_param, &iot_boot_volatile_sect.boot_param, sizeof(iot_boot_volatile_sect.boot_param));
		flash_volatile_data_tmp->valid_boot_param = iot_boot_volatile_sect.valid_boot_param;
	}	
	//if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_flashcode_enc_param)
	//{
	//	memcpy(&flash_volatile_data_tmp->flashcode_enc_param, &iot_boot_volatile_sect.flashcode_enc_param, sizeof(iot_boot_volatile_sect.flashcode_enc_param));
	//	flash_volatile_data_tmp->valid_flashcode_enc_param = iot_boot_volatile_sect.valid_flashcode_enc_param;
	//}

	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_iot_bootInitRegister)
	{
		memcpy(&flash_volatile_data_tmp->iot_bootInitRegister_param, &iot_boot_volatile_sect.iot_bootInitRegister_param, sizeof(iot_boot_volatile_sect.iot_bootInitRegister_param));
		flash_volatile_data_tmp->valid_iot_bootInitRegister = iot_boot_volatile_sect.valid_iot_bootInitRegister;
	}

	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_STA_tcpip_param)
	{
		memcpy(&flash_volatile_data_tmp->STA_tcpip_param, &iot_boot_volatile_sect.STA_tcpip_param, sizeof(iot_boot_volatile_sect.STA_tcpip_param));
		flash_volatile_data_tmp->valid_STA_tcpip_param = iot_boot_volatile_sect.valid_STA_tcpip_param;
	}
#if CONFIG_DOUBLE_IP
    if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_STA_static_tcpip_param)
    {
         memcpy(&flash_volatile_data_tmp->STA_static_tcpip_param, &iot_boot_volatile_sect.STA_static_tcpip_param, sizeof(iot_boot_volatile_sect.STA_static_tcpip_param));
         flash_volatile_data_tmp->valid_STA_static_tcpip_param = iot_boot_volatile_sect.valid_STA_static_tcpip_param;
		        // iot_printf("########save bootvalid ipaddr:%x", iot_boot_volatile_sect.STA_static_tcpip_param.static_ipaddr[0]);
     }
#endif
	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_TCP_socket_param)
	{
		memcpy(&flash_volatile_data_tmp->TCP_socket_param, &iot_boot_volatile_sect.TCP_socket_param, sizeof(iot_boot_volatile_sect.TCP_socket_param));
		flash_volatile_data_tmp->valid_TCP_socket_param = iot_boot_volatile_sect.valid_TCP_socket_param;
	}
	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_uart_param)
	{
		memcpy(&flash_volatile_data_tmp->uart_param, &iot_boot_volatile_sect.uart_param, sizeof(iot_boot_volatile_sect.uart_param));
		flash_volatile_data_tmp->valid_uart_param = iot_boot_volatile_sect.valid_uart_param;
	}

	if (BOOT_VALID_FLAG == iot_boot_volatile_save_flag.valid_wifi_param)
	{
		//iot_boot_volatile_sect.default_wifi_mode=iot_boot_volatile_sect.wifi_param.wifimode;
		flash_volatile_data_tmp->default_wifi_mode = iot_boot_volatile_sect.default_wifi_mode;

		if(iot_boot_volatile_sect.default_wifi_mode==flash_default_wifi_mode_ap){
			//iot_printf("save wifi_param_ap\n");
			memcpy(&flash_volatile_data_tmp->wifi_param_ap, &iot_boot_volatile_sect.wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
			flash_volatile_data_tmp->valid_wifi_ap_param = BOOT_VALID_FLAG;
		}
		else if (iot_boot_volatile_sect.default_wifi_mode==flash_default_wifi_mode_sta){
			//iot_printf("save wifi_param_sta\n");
			memcpy(&flash_volatile_data_tmp->wifi_param, &iot_boot_volatile_sect.wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
			flash_volatile_data_tmp->valid_wifi_param = BOOT_VALID_FLAG;
		}
		else if (iot_boot_volatile_sect.default_wifi_mode==flash_default_wifi_mode_apsta){
			//iot_printf("save wifi_param_apsta\n");
			memcpy(&flash_volatile_data_tmp->wifi_param, &iot_boot_volatile_sect.wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
			flash_volatile_data_tmp->valid_wifi_param = BOOT_VALID_FLAG;
			memcpy(&flash_volatile_data_tmp->wifi_param_ap, &iot_boot_volatile_sect.wifi_param_ap, sizeof(iot_boot_volatile_sect.wifi_param_ap));
			flash_volatile_data_tmp->valid_wifi_ap_param = BOOT_VALID_FLAG;
		}
		//memcpy(&flash_volatile_data_tmp->wifi_param, &iot_boot_volatile_sect.wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
	}

	if((flash_volatile_data_tmp->valid_wifi_param == BOOT_VALID_FLAG)||
		(flash_volatile_data_tmp->valid_AP_tcpip_param == BOOT_VALID_FLAG)|| 
		(flash_volatile_data_tmp->valid_STA_tcpip_param == BOOT_VALID_FLAG)||
		(flash_volatile_data_tmp->valid_TCP_socket_param == BOOT_VALID_FLAG)||
		(flash_volatile_data_tmp->valid_iot_bootInitRegister == BOOT_IOREG_VALID_FLAG ||
		(flash_volatile_data_tmp->valid_boot_param == BOOT_VALID_FLAG)||
		(flash_volatile_data_tmp->valid_uart_param == BOOT_VALID_FLAG))){
		if(memcmp(flash_volatile_data, flash_volatile_data_tmp,sizeof(struct flash_boot_volatile_section))){


#if WIFI_PASSWORD_FLASH_ENC
                                   //Console_SetPolling(1);                                                                  
                                   //iot_printf("flash_param_config_save before enc key:0x%x 0x%x\n", flash_volatile_data_tmp->wifi_param.password[0], flash_volatile_data_tmp->wifi_param.password[1]);
                                  //  dump_mem(flash_volatile_data_tmp->wifi_param.password, 64);    
                                  hal_aes_pwd(flash_volatile_data_tmp->wifi_param.password, aes_ram, 64, 1);
                                  os_memcpy(flash_volatile_data_tmp->wifi_param.password,  aes_ram, 64);                                       
                                  flash_volatile_data_tmp->wifi_param.reserve2 = PWD_AES_ENC_FLAG;
                                  //iot_printf("flash_param_config_save after  enc key:0x%x 0x%x\n", aes_ram[0], aes_ram[1]);
                                  // dump_mem(flash_volatile_data_tmp->wifi_param.password, 64);  
                                  // Console_SetPolling(0);
                              
#endif  


        
			flash_volatile_data_tmp->checksum = fw_chksum(flash_volatile_data_tmp, sizeof(struct flash_boot_volatile_section)-4, NULL);
			//iot_printf("flash_param_config_save2 len=%d addr %x\n",sizeof(iot_boot_volatile_sect),flash_info.flash_boot_param_section2_addr);
			flash_param_write(flash_info.flash_boot_param_section2_addr,(u8 *)flash_volatile_data_tmp,sizeof(struct flash_boot_volatile_section));
			flash_param_write(flash_info.flash_boot_param_section2_bak_addr,(u8 *)flash_volatile_data_tmp,sizeof(struct flash_boot_volatile_section));
		}
	}
	
	free(flash_volatile_data_tmp);
	
}

SEC_TEXT_L0_FUNC void flash_param_get_wifi_config(u8 wifi_mode)
{
	struct flash_boot_volatile_section flash_volatile_data_read;
	struct flash_boot_volatile_section *flash_volatile_data = NULL;
#if WIFI_PASSWORD_FLASH_ENC
    unsigned char aes_ram[64];
#endif
	flash_read(flash_info.flash_boot_param_section2_addr,  (u32 *)&flash_volatile_data_read, sizeof(struct flash_boot_volatile_section));
	flash_volatile_data = &flash_volatile_data_read;




   #if WIFI_PASSWORD_FLASH_ENC 
        //dec flash saved password, then copy to Global iot_boot_volatile_sect data.  
        if(flash_volatile_data_read.wifi_param.reserve2 == PWD_AES_ENC_FLAG){
            hal_aes_pwd(flash_volatile_data_read.wifi_param.password, aes_ram, 64, 0);
            //copy back to wifi params
            os_memcpy(flash_volatile_data_read.wifi_param.password,aes_ram, 64);
           // iot_printf("flash_param_get_wifi_config after dec key:0x%x 0x%x\n", aes_ram[0], aes_ram[1]);      
        }
#endif


	{		
		if(wifi_mode==flash_default_wifi_mode_ap){
			//iot_printf("get wifi_param_ap\n");
			if (flash_volatile_data->valid_wifi_ap_param == BOOT_VALID_FLAG)
				memcpy(&iot_boot_volatile_sect.wifi_param, &flash_volatile_data->wifi_param_ap, sizeof(iot_boot_volatile_sect.wifi_param));
			if ((iot_boot_volatile_sect.wifi_param.ssid_len > (sizeof(iot_boot_volatile_sect.wifi_param.ssid)))
				||(iot_boot_volatile_sect.wifi_param.password_len > (sizeof(iot_boot_volatile_sect.wifi_param.password))))
			{
				os_memcpy(iot_boot_volatile_sect.wifi_param.ssid,DEFAULT_AP_SSID,strlen(DEFAULT_AP_SSID));
				iot_boot_volatile_sect.wifi_param.ssid_len = strlen(DEFAULT_AP_SSID);
				os_memcpy(iot_boot_volatile_sect.wifi_param.password,DEFAULT_AP_PWD,strlen(DEFAULT_AP_PWD));
				iot_boot_volatile_sect.wifi_param.password_len = strlen(DEFAULT_AP_PWD);
				iot_boot_volatile_sect.wifi_param.key_mgmt= KEY_WPA2;
				iot_boot_volatile_sect.wifi_param.privacy = 1;
				memset(iot_boot_volatile_sect.wifi_param.bssid, 0, 6);
				iot_boot_volatile_sect.wifi_param.bssid_set = 0;
				iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
				//iot_boot_volatile_sect.wifi_param.wifimode= 1;
				iot_boot_volatile_sect.wifi_param.country_id = DEFAULT_COUNTRY;
				iot_boot_volatile_sect.wifi_param.channel_no = DEFAULT_CHANNEL_VALUE;
			}
			iot_boot_volatile_sect.wifi_param.ap_mode = 1;
			iot_boot_volatile_sect.wifi_param.ap_hidden_ssid = 0;
		}
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
		else if(wifi_mode==flash_default_wifi_mode_apsta){
		//	iot_printf("get wifi_param_apsta\n");
			if (flash_volatile_data->valid_wifi_param == BOOT_VALID_FLAG)
			memcpy(&iot_boot_volatile_sect.wifi_param, &flash_volatile_data->wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
			if (flash_volatile_data->valid_wifi_ap_param == BOOT_VALID_FLAG)
			{
				memcpy(&iot_boot_volatile_sect.wifi_param_ap, &flash_volatile_data->wifi_param_ap, sizeof(iot_boot_volatile_sect.wifi_param_ap));
			}
			if ((iot_boot_volatile_sect.wifi_param_ap.ssid_len > (sizeof(iot_boot_volatile_sect.wifi_param_ap.ssid)))
				||(iot_boot_volatile_sect.wifi_param_ap.password_len > (sizeof(iot_boot_volatile_sect.wifi_param_ap.password))))
			{
				os_memcpy(iot_boot_volatile_sect.wifi_param_ap.ssid,DEFAULT_AP_SSID,strlen(DEFAULT_AP_SSID));
				iot_boot_volatile_sect.wifi_param_ap.ssid_len = strlen(DEFAULT_AP_SSID);
				os_memcpy(iot_boot_volatile_sect.wifi_param_ap.password,DEFAULT_AP_PWD,strlen(DEFAULT_AP_PWD));
				iot_boot_volatile_sect.wifi_param_ap.password_len = strlen(DEFAULT_AP_PWD);
				iot_boot_volatile_sect.wifi_param_ap.key_mgmt= KEY_WPA2;
				iot_boot_volatile_sect.wifi_param_ap.privacy = 1;
				memset(iot_boot_volatile_sect.wifi_param_ap.bssid, 0, 6);
				iot_boot_volatile_sect.wifi_param_ap.bssid_set = 0;
				iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
				iot_boot_volatile_sect.wifi_param_ap.country_id = DEFAULT_COUNTRY;
				iot_boot_volatile_sect.wifi_param_ap.channel_no = DEFAULT_CHANNEL_VALUE;
				iot_boot_volatile_sect.wifi_param_ap.ap_mode = 1;
			}
			iot_boot_volatile_sect.wifi_param_ap.ap_hidden_ssid = 0;
		}
#endif
		else
		{
		//	iot_printf("get wifi_param_sta\n");
			if (flash_volatile_data->valid_wifi_param == BOOT_VALID_FLAG)
			memcpy(&iot_boot_volatile_sect.wifi_param, &flash_volatile_data->wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
#ifdef CONFIG_SAE
#ifdef CONFIG_IEEE80211W
			hmac_cfg->ieee80211w = MGMT_FRAME_PROTECTION_OPTIONAL;
#endif
			if (KEY_WPA3 == hmac_cfg->key_mgmt)
			{
#ifdef CONFIG_IEEE80211W
					hmac_cfg->ieee80211w = MGMT_FRAME_PROTECTION_REQUIRED;
#endif
			}
			hmac_cfg->sae_password_id = NULL;
			hmac_cfg->sae_groups = (int *)sae_default_groups;
#endif//#ifdef CONFIG_SAE
		}
		//memcpy(&flash_volatile_data_tmp->wifi_param, &iot_boot_volatile_sect.wifi_param, sizeof(iot_boot_volatile_sect.wifi_param));
	}
}

SEC_TEXT_L0_FUNC void flash_const_param_config_save()
{
	struct flash_boot_const_section flash_const_data_read;
	struct flash_boot_const_section *flash_const_data = NULL;
	if((iot_boot_const_sect.valid_device_param == BOOT_VALID_FLAG)){
		flash_read(flash_info.flash_boot_param_section_addr,  (u32 *)&flash_const_data_read, sizeof(struct flash_boot_const_section));
		flash_const_data = &flash_const_data_read;
		if(memcmp(flash_const_data,&iot_boot_const_sect,sizeof(iot_boot_const_sect))){
			//iot_printf("flash_param_config_save len=%d addr %x\n",sizeof(iot_boot_const_sect),flash_info.flash_boot_param_section_addr);
#if CONFIG_ATBM_PRODUCT_TEST
			if (atbmwifi_is_etf_testmode() == 0)
#endif//#if CONFIG_ATBM_PRODUCT_TEST
			{
				os_memcpy(&iot_boot_const_sect.device_param, &flash_const_data->device_param, sizeof(iot_boot_const_sect.device_param));
				iot_boot_const_sect.valid_device_param = flash_const_data->valid_device_param;
			}
#if CONFIG_ATBM_PRODUCT_TEST
			if (atbmwifi_is_etf_testmode())
				flash_param_write(flash_info.flash_boot_param_section_addr,(u8 *)&iot_boot_const_sect,sizeof(iot_boot_const_sect));
#endif//#if CONFIG_ATBM_PRODUCT_TEST
	
		}
	}
}

/*Copy factory backed boot params to boot params section */ 
SEC_TEXT_L0_FUNC int atbmwifi_flash_param_config_restore(void)
{
#ifdef IOT_RESTORE_FACTORY_SUPPORT
	iot_printf("flash_param_config_save\n");
	struct flash_boot_volatile_section flash_volatile_data_read;
	struct flash_boot_volatile_section flash_volatile_data_back_read;
	struct flash_boot_volatile_section *flash_volatile_data = NULL; 
	struct flash_boot_volatile_section *flash_volatile_data_back = NULL;

	flash_read(flash_info.flash_boot_param_section2_addr, &flash_volatile_data_read, sizeof(struct flash_boot_volatile_section));
	flash_read(flash_info.flash_boot_param_section2_addr + flash_info.flash_boot_param_section2_len, &flash_volatile_data_back_read, sizeof(struct flash_boot_volatile_section));
	flash_volatile_data  = &flash_volatile_data_read;
	flash_volatile_data_back = &flash_volatile_data_back_read;
	os_memcpy(&iot_boot_volatile_sect,flash_volatile_data_back,sizeof(struct flash_boot_section));
	if(os_memcmp(flash_volatile_data,&iot_boot_volatile_sect,sizeof(iot_boot_volatile_sect))){
		iot_printf("flash_param_config_save len=%d\n",sizeof(iot_boot_volatile_sect));
			flash_param_write(flash_info.flash_boot_param_section2_addr,&iot_boot_volatile_sect,sizeof(iot_boot_volatile_sect));
	}	
#endif
	return 0;
}
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_bootconfig_change()
{	
	iot_boot_volatile_sect.valid_boot_param = BOOT_VALID_FLAG;
	flash_param_config_save();
}

SEC_TEXT_L0_FUNC void atbmwifi_flash_param_wificonfig_change()
{	
	iot_boot_volatile_sect.valid_wifi_param = BOOT_VALID_FLAG;
	flash_param_config_save();
}

FLASH_FUNC void atbmwifi_flash_param_wificonfig_change_force()
{	
	iot_boot_volatile_save_flag.valid_wifi_param = BOOT_VALID_FLAG;
	iot_boot_volatile_sect.valid_wifi_param = BOOT_VALID_FLAG;
	flash_param_config_save();
}

SEC_TEXT_L0_FUNC void atbmwifi_flash_param_uartconfig_change()
{
	iot_boot_volatile_sect.valid_uart_param = BOOT_VALID_FLAG;
	flash_param_config_save();
}

SEC_TEXT_L0_FUNC void atbmwifi_flash_param_staipconfig_change()
{
	iot_boot_volatile_sect.valid_STA_tcpip_param = BOOT_VALID_FLAG;
	//iot_printf("flash_param_config_saveiot_boot_sect.valid_STA_tcpip_param: %d \n",iot_boot_volatile_sect.valid_STA_tcpip_param);
	flash_param_config_save();
}
#if CONFIG_DOUBLE_IP
FLASH_FUNC void atbmwifi_flash_param_sta_static_ipconfig_change()
{
	iot_boot_volatile_sect.valid_STA_static_tcpip_param = BOOT_VALID_FLAG;
	iot_printf("flash_param_config_saveiot_boot_sect.valid_STA_static_tcpip_param: %d \n",iot_boot_volatile_sect.valid_STA_static_tcpip_param);
	flash_param_config_save();
}
#endif
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_apipconfig_change()
{
	iot_boot_volatile_sect.valid_AP_tcpip_param = BOOT_VALID_FLAG;
	flash_param_config_save();
}

FLASH_FUNC void atbmwifi_flash_param_dhcpdconfig_change()
{
	iot_boot_volatile_save_flag.valid_dhcpd_param = BOOT_VALID_FLAG;
	iot_boot_volatile_sect.valid_dhcpd_param = BOOT_VALID_FLAG;
	//iot_printf("flash_param_config_saveiot_boot_sect.valid_STA_tcpip_param: %d \n",iot_boot_volatile_sect.valid_STA_tcpip_param);
	flash_param_config_save();
}

//!!!!! can not call this function,wil change KEY
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_deviceinfo_change()
{
	iot_boot_const_sect.valid_device_param = BOOT_VALID_FLAG;

	if (iot_boot_const_sect.device_param.chksum == fw_chksum(&iot_boot_const_sect.device_param.key_data[0], 512, NULL))
	{
		flash_param_write(flash_info.flash_boot_param_section_addr,(u8 *)&iot_boot_const_sect,sizeof(iot_boot_const_sect));

		//flash_param_config_save();
	}
}
//!!!!! can not call this function,wil change user param
SEC_TEXT_L0_FUNC int atbmwifi_flash_param_user_change(u8 *data, int len)
{
	if (len > DEVICE_SECTOR_SIZE)
		return -1;

	flash_param_write(flash_info.flash_const_user_param_addr,data,len);

	//flash_param_config_save();
	return 0;
}

SEC_TEXT_L0_FUNC void atbmwifi_flash_reboot_user_flag_set(int iRebootUserFlag)
{
	//flash_param_write(flash_info.flash_reboot_user_flag_addr,&iRebootUserFlag,sizeof(iRebootUserFlag));
	if (iRebootUserFlag)
	{
		HW_WRITE_REG(SMU_SYS_ST, (HW_READ_REG(SMU_SYS_ST)) |(SMU_SYS_REBOOT_FLAG));
	}
	else
	{
		HW_WRITE_REG(SMU_SYS_ST, (HW_READ_REG(SMU_SYS_ST)) &(~(SMU_SYS_REBOOT_FLAG)));
	}
}

SEC_TEXT_L0_FUNC int flash_param_write(u32 addr,u8 *data,int len)
{

	int i =0;
	//iot_printf("flash_param_write1 %x %x\n",addr,len);

	for(i=addr; i<addr + len;i+=DEVICE_SECTOR_SIZE)
	{
		flash_sector_erase(i);
		atcwdt200_restart_wdt();
	} 	
	//iot_printf("flash_param_write2 %x\n",addr);
	//device program time	
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{
		if(flash_page_program((i+addr),(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		{
			iot_printf("flash__program error! page addr=0x%x\t",i);
			return HAL_FAILURE;
			//break;
		}
		atcwdt200_restart_wdt();
	}
	//iot_printf("flash_param_write3 %x\n",addr);
	return HAL_SUCCESS;
}


SEC_TEXT_L0_FUNC int __flash_param_write(u32 addr,u8 *data,int len)
{

	int i =0;

	//iot_printf("flash_param_write1 %x %x\n",addr,len);

	if((addr & (DEVICE_SECTOR_SIZE-1))==0)
	{
		for(i=addr; i<addr + len;i+=DEVICE_SECTOR_SIZE)
		{
			flash_sector_erase(i);
		} 
	}
	//iot_printf("flash_param_write2 %x\n",addr);
	//device program time	
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{
		if(flash_page_program((i+addr),(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		{
			iot_printf("flash__program error! page addr=0x%x\t",i);
			return HAL_FAILURE;
		}
	}
	//iot_printf("flash_param_write3 %x\n",addr);
	return HAL_SUCCESS;
}
SEC_TEXT_L0_FUNC int flash_param_read(u32 addr,u8 *data,int len)
{

	int i =0;
	int  rlen = len;
//device program time	
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{
		if((len-i)>=DEVICE_PAGE_SIZE)
			rlen = DEVICE_PAGE_SIZE;
		else
			rlen = (len-i);
		
		//iot_printf("flash_param_read %x\n",(i+addr)&flash_info.flash_offset_mask);
		if(flash_fast_read((i+addr),(UINT32 *)(data+i),rlen)!= FLASH_SUCCESS)
		{
			iot_printf("flash__program error! page addr=0x%x\t",i);
			return HAL_FAILURE;
			//break;
		}
	}
	//iot_printf("flash_param_read --\n");
	return HAL_SUCCESS;


}
static struct iot_updata_param_flag iot_updata_flag;

//static struct iot_updata_param  iot_updata;
//UPDATE_CODE1 _erase
SEC_TEXT_L0_FUNC void flash_updatafw1_block_erase()
{

	u32 i =0;
	u32 addr = flash_info.flash_code1_update_section_addr;
	

	iot_printf("flashfw1_erase\n");

	//just erase updata flag SECTOR,
	//防止更新一半时更新出错导致的误更新错误
	flash_sector_erase((flash_info.flash_code_update_flag_section_addr)&(~(DEVICE_SECTOR_SIZE-1)));	
	// erase codeblock1
	for(i=addr; i<(addr+flash_info.flash_code1_update_section_len);i+=DEVICE_BLOCK_SIZE)
	{
		flash_block_erase(i);			
	} 
}

//UPDATE_CODE2 _erase
SEC_TEXT_L0_FUNC void flash_updatafw2_block_erase()
{

	u32 i =0;
	u32 addr = flash_info.flash_code2_update_section_addr;
	
	iot_printf("flashfw2_erase %x\n",flash_info.flash_code_update_flag_section_addr);
#if BLOCK_ERASE_EXTERN
	for(i=addr; i<(addr+flash_info.flash_code2_update_section_len);i+=DEVICE_BLOCK_SIZE)
	{
		flash_block_erase(i);		
	} 
#else //BLOCK_ERASE_EXTERN
	/*所有的flash 都erase，在函数中等待的时间太长有时候会导致，wifi 断网，所有把等待函数分散到每次写函数中*/
	//just erase updata flag SECTOR in flash_updatafw1_block_erase	
	//flash_sector_erase((flash_info.flash_code_update_flag_section_addr)&(~(DEVICE_SECTOR_SIZE-1)));	
#endif //BLOCK_ERASE_EXTERN
}


//UPDATE_CODE1  sector _erase
SEC_TEXT_L0_FUNC void flash_updatafw_sector_erase()
{

	u32 i =0;
	u32 addr = flash_info.flash_code1_update_section_addr;
	//u32 flags =0;
	
	for(i=addr; i<(addr+flash_info.flash_code1_update_section_len);i+=DEVICE_SECTOR_SIZE)
	{
		flash_sector_erase(i);
	} 
}

SEC_TEXT_L0_FUNC u16_t fw_chksum(void *dataptr, u16_t len, u32 *check_all_zero)
{
  u16_t acc;
  u16_t src;
  u8_t *octetptr;

  if (check_all_zero != NULL){
    *check_all_zero = true;
  }

  acc = 0;
  /* dataptr may be at odd or even addresses */
  octetptr = (u8_t*)dataptr;
  while (len > 1) {
    /* declare first octet as most significant
       thus assume network order, ignoring host order */
    src = (*octetptr);
    octetptr++;
    /* declare second octet as least significant */
    src |= (*octetptr)<<8;
    octetptr++;
    acc += src;
    len -= 2;
    if (src != 0 && check_all_zero != NULL){
        *check_all_zero = false;
    }
  }
  if (len > 0) {
    /* accumulate remaining octet */
    src = (*octetptr);
    acc += src;
    if (src != 0 && check_all_zero != NULL){
        *check_all_zero = false;
    }
  }
  /* This maybe a little confusing: reorder sum using htons()
     instead of ntohs() since it has a little less call overhead.
     The caller must invert bits for Internet sum ! */
  return ((u16_t)acc);
}

//UPDATE_CODE1 write
SEC_TEXT_L0_FUNC int flash_updatafw1_write(u32 offset,u8 *data,int len)
{

	int i =0;
	//u32 flags =0;
	u32 baseaddr  = flash_info.flash_code1_update_section_addr;

	if(offset == 0){		
		os_memset(&iot_updata_flag,0,sizeof(struct iot_updata_param	));
	}
	
	if(flash_info.flash_code1_update_section_len < (offset+len)){
		
		iot_printf("%s offset error! page addr=0x%x,len=%d\t",__func__,offset,len);
		return -1;
	}
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{
		if(flash_page_program((i+baseaddr+offset),(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		{
			iot_printf("%s error! page addr=0x%x\t",__func__,i);
			return -2;
		}
	}
	iot_updata_flag.iot_updata.iot_CODE1_len = offset+len;
	iot_updata_flag.iot_updata.iot_checksum += fw_chksum(data, len, NULL);
	return 0;
}
//UPDATE_CODE2 write
#if OTA_HASH_ECDSA_SIGN_CHECK
//sample ecdsa public key
uint8_t ecdh_pub[64] = {
        0x53, 0x66, 0x77, 0xe0, 0x45, 0xb3, 0x50, 0x04, 0x2d, 0x4c, 0x7f, 0xa6, 0xbb, 0x85, 0xfd, 0x33,
        0x29, 0xde, 0xb5, 0x5a, 0xcd, 0xda, 0x19, 0x82, 0x6e, 0x3f, 0x97, 0x89, 0x3d, 0x4c, 0x90, 0xcb,
        0x10, 0xc0, 0x7e, 0x95, 0x11, 0xa3, 0x29, 0xf0, 0xf0, 0x94, 0x13, 0x84, 0x82, 0x6b, 0x72, 0xfd,
        0x53, 0x8a, 0x4d, 0x97, 0x70, 0xe0, 0x35, 0xf3, 0xcc, 0x83, 0x9b, 0xa7, 0xba, 0xaa, 0x7c, 0x2d,
        /*
	    0x2d, 0x7c, 0xaa, 0xba, 0xa7, 0x9b, 0x83, 0xcc, 0xf3, 0x35, 0xe0, 0x70, 0x97, 0x4d, 0x8a,0x53,
		0xfd, 0x72, 0x6b, 0x82, 0x84, 0x13, 0x94, 0xf0, 0xf0, 0x29, 0xa3, 0x11, 0x95, 0x7e, 0xc0,0x10,
		0xcb, 0x90, 0x4c, 0x3d, 0x89, 0x97, 0x3f, 0x6e, 0x82, 0x19, 0xda, 0xcd, 0x5a, 0xb5, 0xde,0x29, 
		0x33, 0xfd, 0x85, 0xbb, 0xa6, 0x7f, 0x4c, 0x2d, 0x04, 0x50, 0xb3, 0x45, 0xe0, 0x77, 0x66, 0x53 */
};
        
SEC_TEXT_L0_FUNC int ota_hash_check_ecdsa_sign_check(struct OtaFwHashEcdsaSignHeader *pHashEcdsaHeader)
{
	  
    u16 i = 0;    
    int ret = 0;
	int left_length;
	u32 read_length;
	u32 min_length;      
	u8 read_data_bak[512];
    u8 ota_hash[32];
    mbedtls_compatible_sha256_context ctx;
    
    read_length = 0;   
	left_length = iot_updata_flag.iot_updata.iot_CODE1_len + iot_updata_flag.iot_updata.iot_CODE2_len + 24;  //24 byte ota update info.   

    //1, calculate sha56 hash from flash ota data
    iot_printf("ota_hash len:%d EcdsaHeaderHash:0x%x\n", left_length, pHashEcdsaHeader->fw_bin_hash[0]);  
    mbedtls_compatible_sha256_init( &ctx );
    if( ( ret = mbedtls_compatible_sha256_starts_ret( &ctx, 0 ) ) != 0 )
        goto exit;    
            
    //hash length: iot_CODE1_len + iot_CODE2_len + 24 byte ota info.
	while (left_length >0){
		min_length = min(left_length,512);
		memset(&read_data_bak, 0, 512);
        
		flash_read(FLASH_CODE1_UPDATA_SECTION_ADDR+read_length, &read_data_bak, min_length);      
		if( ( ret = mbedtls_compatible_sha256_update_ret( &ctx, read_data_bak, min_length ) ) != 0 )
        goto exit;  
        
		left_length -= min_length;
		read_length += min_length;
	}   
    if( ( ret = mbedtls_compatible_sha256_finish_ret( &ctx, ota_hash ) ) != 0 )
            goto exit;
   
        for(i = 0; i<32; i++)
        {           
                iot_printf("0x%x ", ota_hash[i]);
        }       
   
    exit:
        mbedtls_compatible_sha256_free( &ctx );    
        

      //2, check sha256 hash and verify ecdsa signed value..
       if(pHashEcdsaHeader->sha256_flag == OTA_SHA_256_FLAG)  //sha256  hash check.
       {                  
          if(os_memcmp(pHashEcdsaHeader->fw_bin_hash,  ota_hash,sizeof(ota_hash))){
              iot_printf("sha256 hash check error!!\n", pHashEcdsaHeader->fw_bin_hash[0], ota_hash[0]);
              return OTA_HASH_ERR;
          }          
          if(pHashEcdsaHeader->ecdsa_flag == OTA_ECDSA_256_FLAG)  //ecdsa signed value verify.
          {   
                /*
                iot_printf("ecdsa signed value:\n");
                for(i = 0; i<64; i++)
                {
                    iot_printf("0x%x, ", pHashEcdsaHeader->fw_bin_sign[i]);
                }    
                */
                if(p256_ecdsa_verify(&pHashEcdsaHeader->fw_bin_sign[0], ecdh_pub, ota_hash, sizeof(ota_hash)))
                {
                    iot_printf("ecdsa sign verify error! \n");
                    return OTA_ECDSA_ERR;
                }else
                {
                     iot_printf("ecdsa sign verify pass! \n");
                }           
         }
         else
         {
              iot_printf("no ecdsa verify flag!!\n");
              return OTA_NO_EDCSA;
         }            
      }
      else  //no sha256 hash check.
      {
            iot_printf("no sha256 hash flag!!\n");
            return OTA_NO_HASH;
      }            
   return 0;
}
#endif
SEC_TEXT_L0_FUNC int flash_updatafw2_write(u32 offset,u8 *data,int len)
{

	int i =0;
#if OTA_HASH_ECDSA_SIGN_CHECK   
    struct OtaFwHashEcdsaSignHeader *pHashEcdsaHeader = NULL;     /*get OTA hash and edcda info form OTA downloaded bin.*/
    int ota_tail_length;
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
    pHashEcdsaHeader = &gOtaEdcsaHeader;
#endif
#endif
	//u32 flags =0;
#if CONFIG_OTA_COMPRESS_BIN
	u32 baseaddr  = flash_info.flash_code1_update_section_addr + iot_updata_flag.iot_updata.iot_CODE1_len;
#else
	u32 baseaddr  = flash_info.flash_code2_update_section_addr;
#endif
	struct iot_updata_param * piot_data;
	
#if CONFIG_OTA_COMPRESS_BIN
	if((flash_info.flash_code1_update_section_len - iot_updata_flag.iot_updata.iot_CODE1_len) < (offset+len)){
#else
	if(flash_info.flash_code2_update_section_len < (offset+len)){

#endif		
		iot_printf("%s offset error! page addr=0x%x,len=%d\t",__func__,offset,len);
		return -1;
	}
	if((len < sizeof(struct iot_updata_param))||(len & 3)){
		iot_printf("%s len error! 0x%x\t",__func__,len);
		return -2;
	}
	
#if BLOCK_ERASE_EXTERN
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{
		if(flash_page_program((i+baseaddr+offset),(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		{
			iot_printf("%s error! page addr=0x%x\t",__func__,i);
			return -3;
		}
	}
#else
	if(__flash_param_write(baseaddr+offset,data,len)!= FLASH_SUCCESS){
		iot_printf("%s error! page addr=0x%x\t",__func__,i);
		return -3;
	}
#endif 
#if OTA_HASH_ECDSA_SIGN_CHECK
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
   //nothing changed
   piot_data= (struct iot_updata_param * )&data[len-sizeof(struct iot_updata_param)];
#else
    if(len%DEVICE_PAGE_SIZE)
    {
       ota_tail_length = len%DEVICE_PAGE_SIZE;
    }

    if(ota_tail_length == sizeof(struct iot_updata_param)) /*DEVICE_PAGE_SIZE alligned with more 24 bytes iot_updata_param */
    {    
	   piot_data= (struct iot_updata_param * )&data[len-sizeof(struct iot_updata_param)];    
    }
    else if(ota_tail_length == (sizeof(struct iot_updata_param) + sizeof(struct OtaFwHashEcdsaSignHeader))) /*DEVICE_PAGE_SIZE alligned with  iot_updata_param + OtaFwHashEcdsaSignHeader*/
    {
       pHashEcdsaHeader = (struct OtaFwHashEcdsaSignHeader * )&data[len-sizeof(struct OtaFwHashEcdsaSignHeader)];  /*get OtaFwHashEcdsaSignHeader from last OTA bin part.*/
       piot_data= (struct iot_updata_param * )&data[len- sizeof(struct iot_updata_param) - sizeof(struct OtaFwHashEcdsaSignHeader)];
    }else
    {
      piot_data= (struct iot_updata_param * )&data[len-sizeof(struct iot_updata_param)]; /*be compatible with previous code*/
    }
#endif
#else
    piot_data= (struct iot_updata_param * )&data[len-sizeof(struct iot_updata_param)];
#endif
	memcpy(&iot_updata_flag.updata_rx,piot_data,sizeof(iot_updata_flag.updata_rx));
	//os_memcmp(&flags,(struct iot_updata_param *)&iot_data->iot_flag,4);
	if((len%DEVICE_PAGE_SIZE) && (iot_updata_flag.updata_rx.iot_flag== BOOT_VALID_FLAG)){		
		u16 checksum = iot_updata_flag.updata_rx.iot_checksum;
#if OTA_HASH_ECDSA_SIGN_CHECK
        if(pHashEcdsaHeader != NULL)
        {
            iot_printf("sha256_flag: 0x%x ecdsa_flag: 0x%x\n",pHashEcdsaHeader->sha256_flag,  pHashEcdsaHeader->ecdsa_flag);
            if(pHashEcdsaHeader->ecdsa_flag == OTA_ECDSA_256_FLAG)
            {
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
             // if //back compatible            
            //  len = len - OTA_HASH_ECDSA_SIGN_LENGTH;  //ecdsa sign put in header reserved part.
#else
              len = len - OTA_HASH_ECDSA_SIGN_LENGTH;  //checksum not include ota_tail_length, OTA tail added following previous version OTA bin
#endif
              
            }         
        }else
        {
            iot_printf("pHashEcdsaHeader NULL, NO ECDSA sign\n");
            //goto __err;
        }
#endif
		os_memset(&piot_data->iot_checksum,0,sizeof(piot_data->iot_checksum));		
		iot_updata_flag.iot_updata.iot_CODE2_len = offset+len-sizeof(struct iot_updata_param);
		iot_updata_flag.iot_updata.iot_checksum += fw_chksum(data, len, NULL);
		iot_updata_flag.iot_updata.iot_version  = iot_updata_flag.updata_rx.iot_version;
		iot_updata_flag.iot_updata.iot_updataCnt = iot_updata_flag.updata_rx.iot_updataCnt;

		piot_data->iot_checksum = checksum;
		
		Console_SetPolling(1);
#if OTA_HASH_ECDSA_SIGN_CHECK    
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
        if(pHashEcdsaHeader->ecdsa_flag == OTA_ECDSA_256_FLAG)
#else
  		if(pHashEcdsaHeader != NULL)
#endif
        {
            if(ota_hash_check_ecdsa_sign_check(pHashEcdsaHeader))
            {
               iot_printf("ota_hash_check_ecdsa_sign_check failed\n");
               	goto __err;
            } 
            else{
               iot_printf("ota_hash_check_ecdsa_sign_check pass\n");
            }
        }
        else
        {
            iot_printf("ota_hash_check_ecdsa_sign_check failed no found!\n");
            goto __err;
        }
#endif
		if(checksum == (iot_updata_flag.iot_updata.iot_checksum&0xffff)){
			iot_updata_flag.iot_updata.iot_flag 		= BOOT_VALID_FLAG;
			iot_printf("iot_updata.csum OK\n");
		}
		else {
			iot_updata_flag.iot_updata.iot_flag = 0;
			iot_printf("iot_updata.csum FAIL %x %x\n",(iot_updata_flag.iot_updata.iot_checksum&0xffff),checksum);
			goto __err;
			
		}
	}
	else {
		if(len&(DEVICE_PAGE_SIZE-1)){
			//dump_mem(iot_data,sizeof(struct iot_updata_param));
			goto __err;
		}
		iot_updata_flag.iot_updata.iot_CODE2_len = offset+len;
		iot_updata_flag.iot_updata.iot_checksum += fw_chksum(data, len, NULL);
	}
	return 0;

__err:	
	iot_printf("%s ERR2 len 0x%x %x\t",__func__,len,iot_updata_flag.updata_rx.iot_flag);
	//iot_printf("CODE1_len %d\n",iot_updata.iot_CODE1_len);
	//iot_printf("CODE2_len %d\n",iot_updata.iot_CODE2_len);
	iot_printf("csum 0x%x\n",iot_updata_flag.iot_updata.iot_checksum);
	iot_printf("ver %d\n",iot_updata_flag.iot_updata.iot_version);
	//dump_mem(data,len);			
	//iot_printf(".CODE1_len %d\n",iot_data->iot_CODE1_len);
	//iot_printf(".CODE2_len %d\n",iot_data->iot_CODE2_len);
	//iot_printf(".csum 0x%x\n",iot_data.iot_checksum);
	//iot_printf(".ver %d\n",iot_data.iot_version);
	Console_SetPolling(0);
	return -4;
}
//update_param2 write
/*
如果更新的code 不对返回HAL_ERR_UNAVAILABLE
如果flash 操作错误，返回HAL_FAILURE
成功返回HAL_SUCCESS
*/
SEC_TEXT_L0_FUNC int flash_updatafwFlag_write()
{
	return flash_updatafwFlag_reboot(1);
}
/*
如果更新的code 不对返回HAL_ERR_UNAVAILABLE
如果flash 操作错误，返回HAL_FAILURE
参数reboot=1，更新完成之后reboot 系统
成功返回HAL_SUCCESS
*/
SEC_TEXT_L0_FUNC int flash_updatafwFlag_reboot(int reboot)
{
	struct iot_updata_param iot_data1_read;
	struct iot_updata_param * iot_data1 = NULL;

	if(iot_updata_flag.iot_updata.iot_flag != BOOT_VALID_FLAG){
		iot_printf("%s checksum fail\n",__func__);
		return HAL_ERR_UNAVAILABLE;
	}

	flash_read(flash_info.flash_code_flag_section_addr,  (u32 *)&iot_data1_read, sizeof(struct iot_updata_param));
	iot_data1 = &iot_data1_read;

	if(iot_data1->iot_flag == BOOT_VALID_FLAG){
		iot_updata_flag.iot_updata.iot_updataCnt	= iot_data1->iot_updataCnt +1;
	}
	else {
		iot_updata_flag.iot_updata.iot_updataCnt	= 1;
	}
	
	if(flash_page_program(flash_info.flash_code_update_flag_section_addr,(UINT32 *)&iot_updata_flag,DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
	{
		iot_printf("%s error! page addr=0x%x\n",__func__,flash_info.flash_code_update_flag_section_addr);
		return HAL_FAILURE;
	}
	else {
		iot_printf("%s OK\n",__func__);
	}
	iot_updata_flag.iot_updata.iot_flag = 0;
	if(reboot){
		system_reboot();
	}
	return HAL_SUCCESS;
}

FLASH_FUNC void flash_KeyChksum_get(u16 *key_chksum1, u16 *key_chksum2)
{
	flash_read(flash_info.flash_boot_param_section_addr,  (u32 *)&iot_boot_const_sect, sizeof(iot_boot_const_sect));
	*key_chksum1 = fw_chksum(&iot_boot_const_sect.device_param.key_data[0], 512, NULL);

	flash_read(flash_info.flash_usr_key_bak_addr, (u32 *)&flash_user_key_bak, sizeof(flash_user_key_bak));
	*key_chksum2 = fw_chksum(&flash_user_key_bak.key_data[0], 512, NULL);
}
#ifndef CONFIG_ALI_OS 
extern DeltaGainTempDcxo UserDeltaData;
FLASH_FUNC void SaveDelta_gain_tmp_dxco_Param()
{
	flash_sector_erase(FLASH_DELTA_GAIN_TEMP_DCXO_ADDR);
	flash_page_program(FLASH_DELTA_GAIN_TEMP_DCXO_ADDR,(UINT32*)&UserDeltaData, sizeof(UserDeltaData));
}

FLASH_FUNC void LoadDelta_gain_tmp_dxco_Param(void)
{
	flash_read(FLASH_DELTA_GAIN_TEMP_DCXO_ADDR, (u32 *)&UserDeltaData, sizeof(UserDeltaData));
}

FLASH_FUNC void flash_init_check_user_delta_param(void)
{
	int origiBlock_valid = 1;
	int bakBlock_valid = 1;
	DeltaGainTempDcxo tmpsonoffDeltaData;
	int u8Iter=0;
	u32 check_all_zero;
	Console_SetPolling(1);

	flash_read(flash_info.flash_const_user_param_addr, (u32 *)&tmpsonoffDeltaData, sizeof(tmpsonoffDeltaData));
	LoadDelta_gain_tmp_dxco_Param();

	if (fw_chksum(&tmpsonoffDeltaData, sizeof(tmpsonoffDeltaData) - 4, &check_all_zero) != tmpsonoffDeltaData.chksum)
	{
		origiBlock_valid = 0;
	}
	else if (tmpsonoffDeltaData.chksum == 0 && check_all_zero)
	{
		iot_printf("const_user_param_addr sect is 0\n");
		origiBlock_valid = 0;
	}
	if (fw_chksum(&UserDeltaData, sizeof(UserDeltaData) - 4, &check_all_zero) != UserDeltaData.chksum)
	{
		bakBlock_valid = 0;
	}
	else if (UserDeltaData.chksum == 0 && check_all_zero)
	{
		iot_printf("gain_tmp_dxco_Param sect is 0\n");
		bakBlock_valid = 0;
	}
	
	if ((origiBlock_valid == 0) && (bakBlock_valid == 0))
	{
		iot_printf("O&B, delta both invalid \n");
		memset(&UserDeltaData, 0, sizeof(UserDeltaData));
	}else if ((origiBlock_valid == 1) && (bakBlock_valid == 0))
	{
		iot_printf("original delta valid, backup delta invalid\n");
		SaveDelta_gain_tmp_dxco_Param();	
		os_memcpy(&UserDeltaData, &tmpsonoffDeltaData, sizeof(UserDeltaData));
	}else if ((origiBlock_valid == 0) && (bakBlock_valid == 1))
	{
		iot_printf("original delta invalid, backup delta valid\n");
		atbmwifi_flash_param_user_change((u8 *)&UserDeltaData, sizeof(UserDeltaData));
	}else{
		iot_printf("O&B, delta  both valid\n");
	}
	
	if (UserDeltaData.deltaGainValid == BOOT_VALID_FLAG)
	{
		 
	}
	Console_SetPolling(0);
}

void flash_user_delta_param_reset()
{
	DeltaGainTempDcxo tmpsonoffDeltaData;
	memset(&tmpsonoffDeltaData, 0x0, sizeof(DeltaGainTempDcxo));
	flash_param_write(flash_info.flash_const_user_param_addr,(u8 *)&tmpsonoffDeltaData,sizeof(tmpsonoffDeltaData));
}
#endif //ALIOS
FLASH_FUNC void flash_init_check_user_key(void)
{
	int origiBlock_valid = 1;
	int bakBlock_valid = 1;
	int i=0;
	u32 check_all_zero;
	int dbg_is_open=hal_uart_dbg_is_open();
	
	hal_uart_dbg_open();
	Console_SetPolling(1);
	flash_read(flash_info.flash_usr_key_bak_addr, (u32 *)&flash_user_key_bak, sizeof(flash_user_key_bak));
	//can't all zero
	if(iot_boot_const_sect.device_param.chksum ==0){
		for(i=0;i<512;i++){
			if(iot_boot_const_sect.device_param.key_data[i])
				break;
		}
		if(i==512){
			origiBlock_valid = 0;
		}
	}
	if(origiBlock_valid){
		if (fw_chksum(&iot_boot_const_sect.device_param.key_data[0], 512, &check_all_zero) != iot_boot_const_sect.device_param.chksum)
		{
			origiBlock_valid = 0;
		}
		else if (iot_boot_const_sect.device_param.chksum == 0 && check_all_zero)
		{
			iot_printf("iot_boot_const_sect is 0\n");
			origiBlock_valid = 0;
		}
	}
	//dump_mem(&iot_boot_const_sect.device_param.key_data[0],512);
	//iot_printf("key_data i=%d origiBlock_valid%d %s\n",i,origiBlock_valid, &iot_boot_const_sect.device_param.key_data[0]);


	//can't all zero
	if(flash_user_key_bak.chksum ==0){
		for(i=0;i<512;i++){
			if(flash_user_key_bak.key_data[i])
				break;
		}
		if(i==512){
			bakBlock_valid = 0;
		}
	}
	if(bakBlock_valid){
		if (fw_chksum(&flash_user_key_bak.key_data[0], 512, &check_all_zero) != flash_user_key_bak.chksum)
		{
			bakBlock_valid = 0;
		}
		else if (flash_user_key_bak.chksum == 0 && check_all_zero)
		{
			iot_printf("flash_user_key_bak is 0\n");
			bakBlock_valid = 0;
		}
	}
	
	if ((origiBlock_valid == 0) && (bakBlock_valid == 0))
	{
		iot_printf("original and backups, user key both invalid \n");
	}else if ((origiBlock_valid == 1) && (bakBlock_valid == 0))
	{
		iot_printf("back user key valid, backups user key invalid\n");
		flash_param_write(flash_info.flash_usr_key_bak_addr,(u8 *)&iot_boot_const_sect.device_param,sizeof(iot_boot_const_sect.device_param));
		flash_read(flash_info.flash_usr_key_bak_addr,  (u32 *)&flash_user_key_bak, sizeof(flash_user_key_bak));
	}else if ((origiBlock_valid == 0) && (bakBlock_valid == 1))
	{
		iot_printf("original user key invalid, backups user key valid\n");
		os_memcpy(&iot_boot_const_sect.device_param, &flash_user_key_bak, sizeof(iot_boot_const_sect.device_param));
		atbmwifi_flash_param_deviceinfo_change();	
	}else{
		iot_printf("original and backups, user key both valid\n");
		if (iot_boot_const_sect.device_param.chksum != flash_user_key_bak.chksum)
		{
			iot_printf("!!!!!!!!!!!!!!!!!!!!!!!!\n!!! Notice: Key exception!!!\n !!!original and backups, user key not equal!!!\n!!!!!!!!!!!!!!!!!!!!!!!!\n");
		}
	}
#define DEVICEID ((flash_user_key_bak.key_data[12] = 0), &(flash_user_key_bak.key_data[2]))//"100003a26d"//"100003a0d1"
#define APIKEY 	 ((flash_user_key_bak.key_data[49] = 0), &(flash_user_key_bak.key_data[13]))//"2ca02be8-b16e-4dfe-a2a1-1be5f096ddde"
#define MODEL 	 ((flash_user_key_bak.key_data[96] = 0), &(flash_user_key_bak.key_data[86]))//"C05-X01-GL"
	iot_printf("%s\n", DEVICEID);
	iot_printf("%s\n", APIKEY);
	iot_printf("%s\n", MODEL);
	Console_SetPolling(0);
	if(dbg_is_open==0){
		hal_uart_dbg_close();
	}

}

void flash_user_key_reset()
{
	//DeltaGainTempDcxo tmpsonoffDeltaData;
	memset(&flash_user_key_bak, 0x0, sizeof(flash_user_key_bak));
	flash_param_write(flash_info.flash_usr_key_bak_addr,(u8 *)&flash_user_key_bak,sizeof(flash_user_key_bak));
}

FLASH_FUNC void flash_cert_info_init(void)
{
#if (USED_FLASH_CERT||USE_HI_SDIO)
	flash_read(flash_info.flash_usr_data_section_addr, (u32 *)&cert_info, sizeof(struct cert_save_info));
	flash_read(flash_info.flash_usr_data_section_addr+DEVICE_SECTOR_SIZE, (u32 *)&priv_key_info, sizeof(struct cert_save_info));
	flash_read(flash_info.flash_usr_data_section_addr+DEVICE_SECTOR_SIZE*2, (u32 *)&root_ca_info, sizeof(struct cert_save_info));
#endif//#if USED_FLASH_CERT
}
#if (USED_FLASH_CERT||USE_HI_SDIO)

FLASH_FUNC int save_cert_flash_info(u8 cert_type, u8 *data, u16 length, bool first_set, bool remain)
{
	struct cert_save_info *tmp_info;
	u32 tmp_addr = flash_info.flash_usr_data_section_addr;

	switch (cert_type){
		case CERT_TYPE_CERT:
			tmp_info = &cert_info;
			break;
		case CERT_TYPE_PRIV_KEY:
			tmp_info = &priv_key_info;
			tmp_addr += DEVICE_SECTOR_SIZE;
			break;
		case CERT_TYPE_ROOT_CA:
			tmp_info = &root_ca_info;
			tmp_addr += DEVICE_SECTOR_SIZE*2;
			break;
		default:
			iot_printf("cert type %d err\n", cert_type);
			return -1;
	}

	if (first_set){
		memset(tmp_info, 0, sizeof(struct cert_save_info));
	}

	if ((tmp_info->length + length) > 2048){
		iot_printf("cert length overflow\n");
		return -1;
	}

	memcpy(tmp_info->data+tmp_info->length, data, length);
	tmp_info->length += length;

	if (!remain){
		if (flash_param_write(tmp_addr, (u8 *)tmp_info, sizeof(struct cert_save_info))){
			iot_printf("flash write err\n");
			return -1;
		}
	}
	return 0;
}

FLASH_FUNC u8 *get_cert_flash_data(u8 cert_type, u16 *length)
{
	struct cert_save_info *tmp_info;
	switch (cert_type){
		case CERT_TYPE_CERT:
			tmp_info = &cert_info;
			break;
		case CERT_TYPE_PRIV_KEY:
			tmp_info = &priv_key_info;
			break;
		case CERT_TYPE_ROOT_CA:
			tmp_info = &root_ca_info;
			break;
		default:
			iot_printf("cert type %d err\n", cert_type);
			return NULL;
	}

	if (length != NULL){
		*length = tmp_info->length;
	}
	return tmp_info->data;
}
#endif  //#if USED_FLASH_CERT

struct iot_flash_info flash_info = {
	.flash_boot_code_section_addr		=FLASH_BOOT_CODE_SECTION_ADDR,
	.flash_boot_param_section_addr		=FLASH_BOOT_PARAM_SECTION_ADDR,
	.flash_code_section_addr			=FLASH_CODE_SECTION_ADDR,
	.flash_code1_section_addr			=FLASH_CODE1_SECTION_ADDR,
	//.flash_code2_section_addr			=FLASH_CODE2_SECTION_ADDR,
	.flash_code1_section_len			=FLASH_CODE1_SECTION_LEN,
	//.flash_code2_section_len			=FLASH_CODE2_SECTION_LEN,
	.flash_code_flag_section_addr		=FLASH_CODE_FLAG_SECTION_ADDR,
	.flash_code1_update_section_addr	=FLASH_CODE1_UPDATA_SECTION_ADDR,
	.flash_code1_update_section_len		=FLASH_CODE1_UPDATA_SECTION_LEN,
	.flash_code2_update_section_addr	=FLASH_CODE2_UPDATA_SECTION_ADDR,
	.flash_code2_update_section_len		=FLASH_CODE2_UPDATA_SECTION_LEN,
	.flash_code_update_flag_section_addr=FLASH_CODE_UPDATA_FLAG_SECTION_ADDR,
	.flash_usr_data_section_addr		=FLASH_USR_DATA_SECTION_ADDR,
	.flash_usr_data_section_len			=FLASH_USR_DATA_SECTION_LEN,
	.flash_usr_data_section2_addr		=FLASH_USR_DATA_SECTION2_ADDR,
	.flash_usr_data_section2_len 		=FLASH_USR_DATA_SECTION2_LEN,
	.boot_valid_flag					=BOOT_VALID_FLAG,
	.flash_offset_mask					=FLASH_OFFSET_MASK,
	.flash_usr_key_bak_addr				=FLASH_USR_KEY_SECTION_ADDR,
	.flash_usr_key_bak_len				=FLASH_USR_KEY_SECTION_LEN, 
	.flash_boot_param_section2_addr   	=FLASH_BOOT_PARAM_SECTION2_ADDR,
	.flash_boot_param_section2_len		=BLOCK_BOOT_PARAM_LEN,
	.flash_boot_param_section2_bak_addr	=FLASH_BOOT_PARAM_SECTION2_BAK_ADDR,
	.flash_boot_param_section2_bak_len	=FLASH_BOOT_PARAM_SECTION2_BAK_LEN,
	.flash_reboot_user_flag_addr		=FLASH_REBOOT_USER_FLAG_ADDR,
	.flash_reboot_user_flag_len			=FLASH_REBOOT_USER_FLAG_LEN,
	.flash_const_user_param_addr		=FLASH_CONST_USER_PARAM_SECTION_ADDR,
};

