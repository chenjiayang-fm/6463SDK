/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  redistribute it and/or modify
 *
*****************************************************************************************************************/

#ifndef _FLASH_CONFIG_PARAM_H_
#define _FLASH_CONFIG_PARAM_H_

#include "flash.h"

 
#define FLASH_1M  1
#define FLASH_2M  2
#define FLASH_2M_FS  3
#define FLASH_4M  4
#define FLASH_8M  8

/*
! this file define how to map flash code
!FLASH_USE_1MBYTE_SIZE the max flash size is 1M
!FLASH_USE_2MBYTE_SIZE the max flash size is 2M
*/
#ifdef FLASH_USE_1MBYTE_SIZE
#define FLASH_SIZE FLASH_1M
#include "app_flash_param_1M.h"
#elif defined(FLASH_USE_2MBYTE_SIZE)
#define FLASH_SIZE FLASH_2M
#include "app_flash_param_2M.h"
#elif defined(FLASH_USE_FS_2MFBYTE_SIZE)
#define FLASH_SIZE FLASH_2M_FS
#include "app_flash_param_2M_fs.h"
#elif defined(FLASH_USE_4MBYTE_SIZE)
#define FLASH_SIZE FLASH_4M
#include "app_flash_param_4M.h"
#elif defined(FLASH_USE_8MBYTE_SIZE)
#define FLASH_SIZE FLASH_8M
#include "app_flash_param_8M.h"
#else
//#define FLASH_SIZE FLASH_1M
#include "app_flash_param_1M.h"
#endif //FLASH_USE_1MBYTE_SIZE
#define BOOT_IOREG_VALID_FLAG 				0x32A8

#define BOOT_VALID_FLAG 				0x32A7
#define BOOTLOAD_VALID_FLAG 				(BOOT_VALID_FLAG+1)
#define FLASH_SECTOR_SIZE		0x001000u

/*set 1: wifi password AES enc/dec used,  set 0: no enc/dec used */
#define WIFI_PASSWORD_FLASH_ENC 0
/******************************************************/
struct iot_flash_info{
	u32 flash_boot_code_section_addr;
	u32 flash_boot_param_section_addr;
	u32 flash_code_section_addr;
	u32 flash_code1_section_addr;
	//u32 flash_code2_section_addr;
	u32 flash_code1_section_len;
	//u32 flash_code2_section_len;
	u32 flash_code_flag_section_addr;
	u32 flash_code1_update_section_addr;
	u32 flash_code1_update_section_len;
	u32 flash_code2_update_section_addr;
	u32 flash_code2_update_section_len;
	u32 flash_code_update_flag_section_addr;
	u32 flash_usr_data_section_addr;
	u32 flash_usr_data_section_len;
	u32 flash_usr_data_section2_addr;
	u32 flash_usr_data_section2_len;
	u32 boot_valid_flag;
	u32 flash_offset_mask;
	u32 flash_usr_key_bak_addr;
	u32 flash_usr_key_bak_len;
	u32 flash_boot_param_section2_addr;
	u32 flash_boot_param_section2_len;
	u32 flash_boot_param_section2_bak_addr;
	u32 flash_boot_param_section2_bak_len;
	u32	flash_reboot_user_flag_addr;
	u32	flash_reboot_user_flag_len;
	u32	flash_const_user_param_addr;
};

enum CACHE_TYPE{
	NO_CACHE=0,
	CACHE_ITCM_32K=0x1,
	CACHE_ITCM_64K=0x2,
	CACHE_AHB_32K=0x4,
	CACHE_AHB_64K=0x8,
};

#define BOOT_LOAD_VERSION 1
//FLASH_CODE_CONFIG_SECTION_ADDR
struct config_bin{
	u16 valid_boot_param;
	u16 version;//ç‰^ao¬a?· BOOT_LOAD_VERSION
	u16 cache_type;
	u16 mapp_type;//ä??ç•™
	u32 itcm_addr;
	u32 itcm_len;
	u32 dtcm_addr;
	u32 dtcm_len;
	u32 ivb_addr;
	u16 flash_type;
	u16 flash_enc_enable;
};

#define OTA_HASH_ECDSA_SIGN_CHECK 0
#if OTA_HASH_ECDSA_SIGN_CHECK
#define OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER 0 //配置1 把签名信心放置在OTA bin的头部空白reserve部分，兼容旧固件
#endif
#if OTA_HASH_ECDSA_SIGN_CHECK
#define OTA_HASH_ECDSA_SIGN_LENGTH 104  //104bytes struct OtaFwHashEcdsaSignHeader
#define OTA_SHA_256_FLAG   1001
#define OTA_ECDSA_256_FLAG 2001

#define OTA_HASH_ERR  -1
#define OTA_ECDSA_ERR -2
#define OTA_NO_HASH   -3
#define OTA_NO_EDCSA  -4

struct OtaFwHashEcdsaSignHeader
{	
	unsigned int  sha256_flag;   
	unsigned int  ecdsa_flag;
	unsigned char fw_bin_hash[32];
	unsigned char fw_bin_sign[64];
};

#endif
struct iot_updata_param {
	u32 iot_flag;
	u32 iot_version;
	u32 iot_checksum;
	u32 iot_updataCnt;
	u32 iot_CODE1_len;
	u32 iot_CODE2_len;
};

struct iot_boot_param {
	u8 iot_info[32];
	u32 iot_version;
	int msgwaittimer;//wait fw download msg timer
	
	u8 bootdelay;
	u8 smartconfig;/*if used smart config before connect ap*/
	u8 b_usedMacaddr;/*if used Macaddr in flash*/
	u8 flash_size;
	
	u8 wifiMacaddr[6];/*mac addr used for wifi*/
	u8 reserve[1];	
	u8 b_SetupCount;
};


struct iot_uart_param {
	u32	uart_Baudrate;
	u8	uart_DataBits;
	u8	uart_Parity;
	u8	uart_StopBits;
	u8  flow_ctl;
};

struct iot_tcpip_param {
	u16 static_ipaddr[2];
	u16 static_ipmask[2];
	u16 static_gwaddr[2];
	u16 static_dnsaddr1[2];
	u16 static_dnsaddr2[2];
	u16 iot_listen_port;
	u16 iot_connect_rport;
	u16 iot_connect_lport;
	u8 static_ip;/*1:static_ip,0 dhcp */
	u8 static_dns;
};
#define BEACON_LISTEN_INTVL_MAX 20

/**
 * enum mfp_options - Management frame protection (IEEE 802.11w) options
 */
enum mfp_options {
	NO_MGMT_FRAME_PROTECTION = 0,
	MGMT_FRAME_PROTECTION_OPTIONAL = 1,
	MGMT_FRAME_PROTECTION_REQUIRED = 2
};

#define PWD_AES_ENC_FLAG 0x36
struct wifi_configure {
	char ssid[32];		//8 word
	u8 ssid_len;
	u8 password_len;
	char bssid[6/*ETH_ALEN*/]; //2 word
	char password[64];			//16 word
	
	u8 privacy;
	u8 psk_set;
	u8 bssid_set;
	u8 wifi_auto_connect;
	
	u8 ap_mode;

#define FLAG_FIX_RATECONTROL BIT(7)
	u8 hw_fix_rate_id;
	u16 key_mgmt;
	
	int pairwise_cipher;
	int group_cipher;
	int wpa;				//5 word
	u8  psk[32];			// 8 word
	
	u8 key_id;
	u8 reserve2; //value == 0x36 as aes enc flag 
	u16 auth_alg;
	
	u8 country_id;
	u8 channel_no;  
	u8 ap_hidden_ssid;
	u8 reserve3[1];		//2 word
//#ifdef CONFIG_WPS
	u8 dev_password[12];
	int dev_password_len;
	int pbc;
	int pin;
//#endif
	u8 wifimode;/*0:sta mode ,other ap mode*/
	u8 system_sleep_mode; //standby power save enable
	u8 beacon_listen_intvl;//
	u8 reserve[1];    //1 word
//#ifdef CONFIG_SAE
	char *sae_password_id;
	int *sae_groups;
//#endif
//#ifdef CONFIG_IEEE80211W
	enum mfp_options ieee80211w;
	int group_mgmt_cipher;
	int sae_require_mfp;
//#endif /* CONFIG_IEEE80211W */

};
//34 word

struct TCP_socket_configure {
	char connect_class[4];
	char connect_addr[128];
	u32_t connect_port;
};

struct iot_device_param {
	u8 key_data[512];
	u16 revert;
	u16 chksum;
};

#define FLASH_CODE_ENCODED_FLAG 0x23247788
struct iot_flashcode_enc_param {
	u32	flashCodeEncoded;
	u8  flashEncKey[16];
};

//129
#define IOT_BOOT_INITREG_LENMAX 63
struct iot_bootInitRegister{
	u32 len;
	u32 addr[IOT_BOOT_INITREG_LENMAX];
	u32	revert;
	u32 value[IOT_BOOT_INITREG_LENMAX];
	u32	chksum;
};

/*
FLASH_BOOT_SECTION_ADDR
*/
struct flash_boot_const_section{
	struct iot_uart_param  no_use_uart_param;	
	int no_use_valid_uart_param;
	struct iot_boot_param  no_use_boot_param;
	int no_use_valid_boot_param;
	struct iot_device_param device_param;	
	int valid_device_param;

};

struct iot_dhcpd_param{
	u32 start;		/* Start address of leases, network order */
	u32 end;		/* End of leases, network order */
	u32 lease_time; //minutes
};

#define FLASH_VOLATILE_VERION 0x64630001

#define flash_default_wifi_mode_sta 0
#define flash_default_wifi_mode_ap 1
#define flash_default_wifi_mode_apsta 2

struct flash_boot_volatile_section{
	u32 flash_boot_volatile_version;
	u8  default_wifi_mode;/*0:sta mode ,other ap mode*/
	u8  reserved_8b[3];
	u32 reserved_32b[2];
	struct iot_tcpip_param STA_tcpip_param; //7word
	int valid_STA_tcpip_param;
	struct iot_tcpip_param AP_tcpip_param; //7word
	int valid_AP_tcpip_param;
	struct wifi_configure  wifi_param;	//42 word
	int valid_wifi_param;
	struct wifi_configure  wifi_param_ap;	//42 word
	int valid_wifi_ap_param;
	struct TCP_socket_configure  TCP_socket_param;	//34 word
	int valid_TCP_socket_param;
	struct iot_bootInitRegister iot_bootInitRegister_param; //129 word
	int valid_iot_bootInitRegister;
	struct iot_uart_param  uart_param;	
	int valid_uart_param;
	struct iot_boot_param  boot_param;
	int valid_boot_param;
	struct iot_flashcode_enc_param flashcode_enc_param; 
	int valid_flashcode_enc_param;
	struct iot_dhcpd_param	dhcpd_param;
	int valid_dhcpd_param;
#if CONFIG_DOUBLE_IP
    struct iot_tcpip_param STA_static_tcpip_param; //7word
	int valid_STA_static_tcpip_param;
#endif
	int checksum;
};

struct flash_boot_volatile_section_save_flag{
	int valid_STA_tcpip_param;
	int valid_AP_tcpip_param;
	int valid_wifi_param;
	int valid_TCP_socket_param;
	int valid_iot_bootInitRegister;
	int valid_uart_param;
	int valid_boot_param;
	int valid_flashcode_enc_param;
	int valid_dhcpd_param;
#if CONFIG_DOUBLE_IP
	int valid_STA_static_tcpip_param;
#endif
};
extern 	struct flash_boot_volatile_section_save_flag iot_boot_volatile_save_flag;
#ifndef SMU_SYS_ST
#define SMU_SYS_ST					(0x16100000 + 0x1030)
#define SMU_SYS_ST_RESET_FLAG		BIT(3)
#define SMU_SYS_ST_MARK_DATA	    BIT(0)
#define SMU_SYS_SMARTCONFIG_REBOOT_FLAG		BIT(4)
#define SMU_SYS_REBOOT_FLAG		BIT(5)
#endif

enum{
	CERT_TYPE_CERT,
	CERT_TYPE_PRIV_KEY,
	CERT_TYPE_ROOT_CA
};

extern struct iot_flash_info flash_info;
extern  struct flash_boot_volatile_section iot_boot_volatile_sect;
extern  struct flash_boot_const_section iot_boot_const_sect;
SEC_TEXT_L0_FUNC void flash_param_config_save();
SEC_TEXT_L0_FUNC int  atbmwifi_flash_param_config_restore(void);
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_wificonfig_change();
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_uartconfig_change();
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_staipconfig_change();
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_apipconfig_change();
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_bootconfig_change();
SEC_TEXT_L0_FUNC void atbmwifi_flash_param_deviceinfo_change();
FLASH_FUNC void atbmwifi_flash_param_dhcpdconfig_change();
SEC_TEXT_L0_FUNC int atbmwifi_flash_param_user_change(u8 *data, int len);
SEC_TEXT_L0_FUNC void atbmwifi_flash_reboot_user_flag_set(int iRebootUserFlag);
FLASH_FUNC void flash_init_check_user_delta_param(void);
SEC_TEXT_L0_FUNC int flash_param_read(u32 addr,u8 *data,int len);

SEC_TEXT_L0_FUNC int flash_param_write(u32 addr,u8 *data,int len);
//UPDATE_CODE1 write
SEC_TEXT_L0_FUNC int flash_updatafw1_write(u32 offset,u8 *data,int len);
//UPDATE_CODE2 write
SEC_TEXT_L0_FUNC int flash_updatafw2_write(u32 offset,u8 *data,int len);
//update_param2 write
/*
如果更新的code 不对返回HAL_ERR_UNAVAILABLE
如果flash 操作错误，返回HAL_FAILURE
成功返回HAL_SUCCESS
*/
SEC_TEXT_L0_FUNC int flash_updatafwFlag_write();
/*
如果更新的code 不对返回HAL_ERR_UNAVAILABLE
如果flash 操作错误，返回HAL_FAILURE
参数reboot=1，更新完成之后reboot 系统
成功返回HAL_SUCCESS
*/
SEC_TEXT_L0_FUNC int flash_updatafwFlag_reboot(int reboot);
u16_t fw_chksum(void *dataptr, u16_t len, u32 *check_all_zero);
void flash_KeyChksum_get(u16 *key_chksum1, u16 *key_chksum2);

/*parameters:
is_enc:
set 1, AES enc
set 0 AES dec*/
SEC_TEXT_SPEC_SDIO_FUNC void hal_aes_pwd(unsigned char *password, unsigned char *out_data, unsigned char len, int is_enc);

//internal used function.
NO_FLASH_OS_FUNC void    hal_aes_set_customer_key(unsigned char *user_key, unsigned char len);
NO_FLASH_OS_FUNC int hal_aes_not_encrypted_check(unsigned char *user_key, unsigned char len);


//UPDATE_CODE1 _erase
SEC_TEXT_L0_FUNC void flash_updatafw1_block_erase();
//UPDATE_CODE2 _erase
SEC_TEXT_L0_FUNC void flash_updatafw2_block_erase();
#if ((CHIP_TYPE>=CHIP_ARES_B))
FLASH_FUNC int atbmwifi_flash_chip_deepSleep();
#endif
void flash_param_get_wifi_config(u8 wifi_mode);
void atbmwifi_flash_param_wificonfig_change_force();
void flash_user_delta_param_reset();
void flash_user_key_reset();


#ifdef CONFIG_JOY_LINK
#define CONFIG_OPTION_JOY_LINK               (1<<0)
#else
#define CONFIG_OPTION_JOY_LINK               (0<<0)
#endif

#ifdef CONFIG_ALI_YUN
#define CONFIG_OPTION_ALI_YUN                (1<<1)
#else
#define CONFIG_OPTION_ALI_YUN                (0<<1) 
#endif

#ifdef CONFIG_AWS_YUN
#define CONFIG_OPTION_AWS_YUN                (1<<2) 
#else
#define CONFIG_OPTION_AWS_YUN                (0<<2) 
#endif

#ifdef CONFIG_SSFS
#define CONFIG_OPTION_SSFS                   (1<<3) 
#else
#define CONFIG_OPTION_SSFS                   (0<<3)  
#endif

#ifdef CONFIG_MQTT_AT_CMD
#define CONFIG_OPTION_MQTT_AT_CMD            (1<<4) 
#else
#define CONFIG_OPTION_MQTT_AT_CMD            (0<<4)  
#endif

#ifdef CONFIG_WEBSOCKET
#define CONFIG_OPTION_WEBSOCKET              (1<<5) 
#else
#define CONFIG_OPTION_WEBSOCKET              (0<<5)  
#endif

#ifdef AT_SSLCONN
#define CONFIG_OPTION_AT_SSLCONN             (1<<6) 
#else
#define CONFIG_OPTION_AT_SSLCONN             (0<<6)  
#endif

#ifdef CONFIG_MBEDTLS_SUPPORT
#define CONFIG_OPTION_MBEDTLS_SUPPORT        (1<<7) 
#else
#define CONFIG_OPTION_MBEDTLS_SUPPORT        (0<<7)  
#endif

#ifdef CONFIG_CSJON_ENABLE
#define CONFIG_OPTION_CSJON_ENABLE           (1<<8) 
#else
#define CONFIG_OPTION_CSJON_ENABLE           (0<<8)  
#endif

#ifdef CONFIG_PS_ENABLE
#define CONFIG_OPTION_PS_ENABLE              (1<<9) 
#else
#define CONFIG_OPTION_PS_ENABLE              (0<<9)  
#endif

#ifdef CONFIG_UART_ECHO
#define CONFIG_OPTION_UART_ECHO              (1<<10) 
#else
#define CONFIG_OPTION_UART_ECHO              (0<<10)  
#endif

#ifdef CONFIG_UART_CMD_DEBUG
#define CONFIG_OPTION_UART_CMD_DEBUG         (1<<11) 
#else
#define CONFIG_OPTION_UART_CMD_DEBUG         (0<<11)  
#endif

#ifdef CONFIG_ADC_ENABLE
#define CONFIG_OPTION_ADC_ENABLE             (1<<12) 
#else
#define CONFIG_OPTION_ADC_ENABLE             (0<<12)  
#endif

#ifdef CONFIG_I2CMASTER_ENABLE
#define CONFIG_OPTION_I2CMASTER_ENABLE       (1<<13) 
#else
#define CONFIG_OPTION_I2CMASTER_ENABLE       (0<<13)  
#endif

#ifdef CONFIG_OTA_SUPPORT
#define CONFIG_OPTION_OTA_SUPPORT            (1<<14) 
#else
#define CONFIG_OPTION_OTA_SUPPORT            (0<<14)  
#endif

#ifdef CONFIG_AT_CMD_SUPPORT
#define CONFIG_OPTION_AT_CMD_SUPPORT         (1<<15) 
#else
#define CONFIG_OPTION_AT_CMD_SUPPORT         (0<<15)  
#endif

#ifdef CONFIG_EWLINK_SMARTCONFIG
#define CONFIG_OPTION_EWLINK_SMARTCONFIG     (1<<16) 
#else
#define CONFIG_OPTION_EWLINK_SMARTCONFIG     (0<<16)  
#endif

#ifdef CONFIG_ALI_LIGHT
#define CONFIG_OPTION_ALI_LIGHT              (1<<17) 
#else
#define CONFIG_OPTION_ALI_LIGHT              (0<<17)  
#endif

#ifdef CONFIG_8266_AT_CMD
#define CONFIG_OPTION_8266_AT_CMD            (1<<18) 
#else
#define CONFIG_OPTION_8266_AT_CMD            (0<<18)  
#endif

#ifdef CONFIG_SPI_FUNC
#define CONFIG_OPTION_SPI_FUNC               (1<<19) 
#else
#define CONFIG_OPTION_SPI_FUNC               (0<<19)  
#endif

#ifdef CONFIG_SPI_SLAVE_FUNC
#define CONFIG_OPTION_SPI_SLAVE_FUNC         (1<<20) 
#else
#define CONFIG_OPTION_SPI_SLAVE_FUNC         (0<<20)  
#endif

#ifdef CONFIG_SHENGTENG
#define CONFIG_OPTION_SHENGTENG              (1<<21) 
#else
#define CONFIG_OPTION_SHENGTENG              (0<<21)  
#endif

#ifdef CONFIG_UART_NUM_SWAP
#define CONFIG_OPTION_UART_NUM_SWAP          (1<<22) 
#else
#define CONFIG_OPTION_UART_NUM_SWAP          (0<<22)  
#endif

#if (USE_IO1_0_UART == 1)
#define CONFIG_OPTION_USE_IO1_0_UART         (1<<23) 
#else
#define CONFIG_OPTION_USE_IO1_0_UART         (0<<23)  
#endif

#if (CONFIG_APSTA_NAPT == 1)
#define CONFIG_OPTION_APSTA_NAPT             (1<<24) 
#else
#define CONFIG_OPTION_APSTA_NAPT             (0<<24)  
#endif

#if (CONFIG_SAE == 1)
#define CONFIG_OPTION_SAE                 	 (1<<25) 
#else
#define CONFIG_OPTION_SAE                 	 (0<<25)  
#endif

#if (CONFIG_IEEE80211W == 1)
#define CONFIG_OPTION_IEEE80211W             (1<<26) 
#else
#define CONFIG_OPTION_IEEE80211W             (0<<26)  
#endif

#if (CONFIG_INDEPENDENT_APSTA == 1)
#define CONFIG_OPTION_INDEPENDENT_APSTA      (1<<27) 
#else
#define CONFIG_OPTION_INDEPENDENT_APSTA      (0<<27)  
#endif

#if (SPI_MASTER_NO_LWIP == 1)
#define CONFIG_OPTION_SPI_MASTER_NO_LWIP     (1<<28) 
#else
#define CONFIG_OPTION_SPI_MASTER_NO_LWIP     (0<<28)  
#endif


#endif /*_FLASH_CONFIG_PARAM_H*/
