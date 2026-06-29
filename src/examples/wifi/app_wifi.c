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
#include "wifi_api.h" 
#include "atbm_etf.h"
#include "os_api.h"
#include "hal.h"
//rtos-comm/driver/uart/uart.h
#include "uart/uart.h"

//


uint32 uiSdkConfigMakefileOption =  CONFIG_OPTION_JOY_LINK |
									CONFIG_OPTION_ALI_YUN |
									CONFIG_OPTION_AWS_YUN |
									CONFIG_OPTION_SSFS |
									CONFIG_OPTION_MQTT_AT_CMD |
									CONFIG_OPTION_WEBSOCKET |
									CONFIG_OPTION_AT_SSLCONN |
									CONFIG_OPTION_MBEDTLS_SUPPORT |
									CONFIG_OPTION_CSJON_ENABLE |
									CONFIG_OPTION_PS_ENABLE |
									CONFIG_OPTION_UART_ECHO |
									CONFIG_OPTION_UART_CMD_DEBUG |
									CONFIG_OPTION_ADC_ENABLE |
									CONFIG_OPTION_I2CMASTER_ENABLE |
									CONFIG_OPTION_OTA_SUPPORT |
									CONFIG_OPTION_AT_CMD_SUPPORT |
									CONFIG_OPTION_EWLINK_SMARTCONFIG |
									CONFIG_OPTION_ALI_LIGHT |
									CONFIG_OPTION_8266_AT_CMD |
									CONFIG_OPTION_SPI_FUNC |
									CONFIG_OPTION_SPI_SLAVE_FUNC |
									CONFIG_OPTION_SHENGTENG |
									CONFIG_OPTION_UART_NUM_SWAP |
									CONFIG_OPTION_USE_IO1_0_UART |
									CONFIG_OPTION_APSTA_NAPT |
									CONFIG_OPTION_SAE |
									CONFIG_OPTION_IEEE80211W |
									CONFIG_OPTION_INDEPENDENT_APSTA |
									CONFIG_OPTION_SPI_MASTER_NO_LWIP;
extern uint32 uiLibConfigMakefileOption;

extern u8 BSP_Reboot_Reason();
extern void lmac_Main(void);
extern void ATCmd_init(void);
extern void ATCmd_loop(void);
extern void user_app_init();
extern void atbm_uart0_init_once(void);
extern int atbmwifi_is_etf_testmode();
extern struct netif * g_wifinetif[MAX_VMAC_NUM];
extern void flash_write_user_key_v2(void);
extern void atbmwifi_etf_init();
extern void ATBM_init_hardware_hash_cipher();
extern void Tmr_TickInit();
extern void _pre_user_app_init();
extern void enable_interrupt(int intr_no);
extern void atbm_wifi_set_dcdc_config(enum DCDC_CONFIG dcdc_config);
extern void atbm_wifi_bgn_mode(void);
extern void atbm_wifi_tx_power_limit_by_rate();
extern void atbm_wifi_tx_power_limit_by_country();

PASRAM_SHARE  u8 sram_pool[1];
DTCM_ALLOC u8 heap_pool[1];
PSRAM_ALLOC u8 psram_pool[1];

#if WIFI_PASSWORD_FLASH_ENC
const u8 wifi_pwd_aes_customer_key_sample[16] = 
{
	0x26, 0x25, 0xC8, 0xE4,
	0xE8, 0x79, 0xE6, 0x8A,
	0xB5, 0x78, 0x91, 0xB7,
	0xE9, 0x54, 0x56, 0x16
};
#endif

hal_bh_t app_bh;
hal_bh_t lmac_bh;
hal_bh_t hmac_bh;
hal_thread_t ble_bh;


//socket used in socket
mutex_t socket_mutex;

FLASH_FUNC void  OS_TaskHMac (void *param);
void TcpIp_InitDone(void * param)
{
	//wifi_printk(WIFI_OS,"TcpIp_InitDone++ \n");
}
//tcp/ip task
void network_init(void)
{
	mutex_init(&socket_mutex);
	//iot_printf("network_init++\n");
	tcpip_init(NULL, NULL);
}

//WiFi hmac task
void  OS_TaskHMac (void *param)
{
	//iot_printf("OS_TaskHMac\n");

	//wait lmac init
	hal_sleep(10);
	
	atbmwifi_init();
}

//WiFi lmac task
void  OS_TaskLMac(void *param)
{
	//wifi_save_ande_printk_Stack();	
	//TaskDebug_Put();
	lmac_Main();
}

#if CPU2_ENABLE
/*
如果定义了 BLE_HOST_MODE 那么 CPU2 一定运行的是BLE 程序
如果没有定义 BLE_HOST_MODE ,但是定义了CPU2_ENABLE, CPU2 运行的是客户自定义的程序, 具体程序可以看CPU2_demo
*/
#if BLE_HOST_MODE	 
#if FPGA
#include "firmware_ble_fpga.h"
#else //chip
#include "firmware_ble.h"
#endif //FPGA
 
#include "transport/ram/ble_hci_ram.h"
#else //free mode
#include "../CPU2_Demo/CPU2_firmware.h"
#endif 

 
#define BLE_ITCM_ADDR					(0x20060000)
#define BLE_DTCM_ADDR					(0x20800000)    
 

struct HCI_CONFIG_SHARE_PARAM *ble_wifi_config_share=NULL;

extern char PASRAM_BLE_SHARE;
extern char SRAM_SHARE_SIZE;
//将运行BLE control的代码放置到BLE CPU中
void Move_bleCode_ITCM() 
{
	HW_WRITE_REG_BIT(0x161000c0, 6, 4, 0x1); 
	HW_WRITE_REG_BIT(0x161000c0, 2, 0, 0x7);
//	iot_printf("Move_bleCode_ITCM %d,%d debugbuf %x\n",sizeof(fw_code), sizeof(fw_data),debugbuf);
	memcpy((u8 *)BLE_ITCM_ADDR,(u8 *)&fw_code[0], sizeof(fw_code));
	memcpy((u8 *)BLE_DTCM_ADDR,(u8 *)&fw_data[0], sizeof(fw_data)); 
#if BLE_HOST_MODE	
	//clear cpu1 & CPU2 share memory
	//iot_printf("PASRAM_BLE_SHARE %x,%d\n",&PASRAM_BLE_SHARE, &SRAM_SHARE_SIZE);
//	memset((u8 *)&PASRAM_BLE_SHARE,0, (int)&SRAM_SHARE_SIZE);
	//PASRAM_BLE_SHARE[] 
	if(sizeof(struct HCI_CMD_SHARE_PARAM)*3+sizeof(struct HCI_ACL_SHARE_PARAM)*2+sizeof(struct BLE_TIME_SYNC_PARAM)+sizeof(struct HCI_CONFIG_SHARE_PARAM) > (int)&SRAM_SHARE_SIZE)
	{
		lmac_Break_1(__func__,0x01, sizeof(struct HCI_CMD_SHARE_PARAM)*3+sizeof(struct HCI_ACL_SHARE_PARAM)*2+sizeof(struct BLE_TIME_SYNC_PARAM)+sizeof(struct HCI_CONFIG_SHARE_PARAM)); 
	}
#endif //#if BLE_HOST_MODE	
	//HW_WRITE_REG_BIT(0x161000c0, 2, 0, 0x7);
	//HW_WRITE_REG_BIT(0x161000c0, 6, 4, 0x1);
}

uint8 ble_Off=0;

#define BLE_OPEN 0
#define BLE_CLOSED 1
#define BLE_CLOSING 2


//设置寄存器启动BLE CPU
void ble_cpu_start_itcm(void)
{
	HW_WRITE_REG_BIT(0x161000c0, 31, 16, 6);
	HW_WRITE_REG_BIT(0x161000c0, 2, 0, 0x7);
	HW_WRITE_REG_BIT(0x161000c0, 6, 4, 0x0);
}

void ble_cpu_start_rom(void) 
{
//	iot_printf("BLE CPU START ROM\n");
	HW_WRITE_REG_BIT(0x161000c0, 31, 16, 0x8);
	HW_WRITE_REG_BIT(0x161000c0, 2, 0, 0x7);
	HW_WRITE_REG_BIT(0x161000c0, 6, 4, 0x0);
} 

void ble_wifi_share_mem()
{
	ble_wifi_config_share = (struct HCI_CONFIG_SHARE_PARAM *)&PASRAM_BLE_SHARE;
	ble_wifi_config_share->debug[5] = 0;
	ble_wifi_config_share->debug[0] = 0;
	ble_wifi_config_share->bBleLogUpload = 1;
	ble_wifi_config_share->DbgPut = ble_wifi_config_share->DbgGet = 0;

}
#define BT_LIGHT_SLEEP			 	 			BIT(4)
#define APB_SMU_SYS_ST			 				 (APB_SMU_REGS + 0x1030)
 
/*BLE host task*/  
void  OS_TaskBLE (void *param) 
{
    u32 regdata;
 	ble_hci_sync_init();
    regdata = HW_READ_REG(APB_SMU_SYS_ST);
    regdata &= ~ BT_LIGHT_SLEEP;
    HW_WRITE_REG(APB_SMU_SYS_ST, regdata);  
    HW_WRITE_REG(0x161000e0, 0xFFFFFFFF); 
	
	Move_bleCode_ITCM();
	//hal_sleep(100); 
	ble_cpu_start_itcm();
#if BLE_HOST_MODE
	hal_sleep(10);
	nimble_main();
    iot_printf("-------> OS_TaskBLE exit <--------- \n");
#endif  //BLE_HOST_MODE	

    ble_Off = BLE_CLOSED;
	//关闭ble的CPU edim eilm
    HW_WRITE_REG_BIT(0x161000c0, 2, 0, 0x0);	
    //HW_WRITE_REG_BIT(0x161000c0, 6, 4, 0x1);
//    memset((u8 *)&PASRAM_BLE_SHARE, 0, (int)&SRAM_SHARE_SIZE);

}
#endif//CPU2_ENABLE


#if BLE_HOST_MODE
#include "transport/ram/ble_hci_ram.h"
#else
struct BLE_TIME_SYNC_PARAM{
	volatile u32 ll_sleep_expiry;
	volatile u32 host_time_base;
	volatile u32 delta_time;
	volatile u32 g_VarChan1RegVal;
	volatile u32 pitSleep;
	volatile u32 rtcGet0;
	volatile u32 rtcGet1;
	volatile u32 rtcSet0;
	volatile u32 rtcSet1;
	volatile u32 rtcTime;
	volatile u16 Rx_cali_value_2G4[NUM_BB_GAIN_STEPS];
	volatile u16 Rx_cali_rf_value_2G[2];
	volatile u16 freq_MHz_value;
	volatile s16 s16temp_2G;
	volatile u8 current_rf_use_RxLowEnergy;
	//0:not use deltagain and tpc
	//1:use deltagain and use tpc
	//2:not use deltagain and use tpc
	//3:use deltagain and not use tpc
	volatile u8 use_efuse_and_tpc;//host contrl use deltagain and tpc
	volatile u8 usr_delta_gain_2g_valid;//use user 2.4G deltagain to replace data of efuse
	volatile u8 usr_delta_gain_2g[3];
	volatile u8 temp_is_5G;
};
struct BLE_TIME_SYNC_PARAM *ble_time_sync_share = NULL;
#endif

#if CONFIG_UART_USE_NEW
#include "uart_config.h"
#endif //CONFIG_UART_USE_NEW

uint32 hal_get_apb_time(void);
uint32 hal_get_cpu2_sleep(void);
uint32 hal_get_apb_time_base(void);

  
//this function is use in wifi lib can not modify it
uint32 ble_cpu_sleep_time(void) 
{
#if CPU2_ENABLE
    if(ble_Off){
       // iot_printf("ble no exit\n");
        return 0x7FFFFFFF;
    }
#endif
#if BLE_HOST_MODE
	int32 u32BleSleepTime;

	if (ble_time_sync_share != NULL){
		u32BleSleepTime = (int32_t)(ble_time_sync_share->ll_sleep_expiry - hal_get_apb_time() + ble_time_sync_share->delta_time);
	} else {
		u32BleSleepTime = 0x7FFFFFFF;
	}
	if(u32BleSleepTime < 0){
		return 0;
	}
	if(hal_get_cpu2_sleep() == 0){
		return 0;
	}
	return (uint32)u32BleSleepTime;
#else
	return 0x7FFFFFFF;
#endif
}   

bool atbmwifi_with_ble()
{
#if BLE_HOST_MODE
	return true;
#else
	return false;
#endif
}

        
//this function is use in wifi lib can not modify it
void ble_cpu_restart_itcm(void)
{
#if CPU2_ENABLE
    if(ble_Off){
       // iot_printf("ble close\n");
        return;
    }
#endif        

#if CPU2_ENABLE
#if BLE_HOST_MODE 
	//BLE 有retention功能
	ble_time_sync_share->host_time_base = hal_get_apb_time_base();
#else
	//休眠之后如果不是ble 系统直接重启就行,ITCM不需要重新copy,只需要重新copy DTCM
	memcpy((u8 *)BLE_DTCM_ADDR,(u8 *)&fw_data[0], sizeof(fw_data)); 
#endif

	ble_cpu_start_itcm();	//start ap cpu
#endif //#if CPU2_ENABLE
}

void BlePrintTask()
{
#if CPU2_ENABLE
	int loop =0;
	static int timecnt=0;
	//if((timecnt++ % 1000)==0){
	//	iot_printf("bBleLog %d, DbgPut %d,DbgGet %d\n",ble_wifi_config_share->bBleLogUpload,ble_wifi_config_share->DbgPut,ble_wifi_config_share->DbgGet);
	//}
	if(ble_wifi_config_share == NULL){
		return;
	}
	if(ble_wifi_config_share->bBleLogUpload){
		if(((int)((int)ble_wifi_config_share->DbgPut - (int)ble_wifi_config_share->DbgGet)>2)
			||((timecnt++ & 0xff)==0)){
			while(ble_wifi_config_share->DbgGet != ble_wifi_config_share->DbgPut){
				u8 Data = ble_wifi_config_share->DbgBuffer[ble_wifi_config_share->DbgGet&(BLE_DBG_BUFFLEN-1)];
#if CONFIG_UART_USE_NEW
				if(hal_uart_write_sw_fifo(CONSOLE_UART_NUM, Data, 0)==HAL_FAILURE){
					break;
				}
#else //old uart
				Console_Putc(Data);
#endif  //CONFIG_UART_USE_NEW

				ble_wifi_config_share->DbgGet++;
				
				if(loop++>BLE_DBG_BUFFLEN){
					break;
				}
			}
		}
	}
#endif
}

void ble_pta_print(uint16 ChannelID)
{
#if BLE_HOST_MODE  
	if(ble_wifi_config_share == NULL){
		return;
	}
	//ble_wifi_config_share->bPtaDbg = 1;
	if(ble_wifi_config_share->bPtaDbg){
		iot_printf("WiFi:%d:tim%d\n", ChannelID,(HAL_TIME_US()>>10)&0x3ff);	
	}
#endif//BLE_HOST_MODE
} 


/*WIFI PTA code used on BT chip and WIFI chip PTA*/
void bt_pta_wifi_set_state(bool wifi_active)
{
    /*
    当WIFI优先级低且对蓝牙有干扰时，关闭wifi，寄存器如下:
    force_wifi_confim	    a501034	 4	0	RW
    force_wifi_confim_value	a501034	 5	0	RW
    force_wifi_confim = 1;
    force_wifi_confim_value 0;
    Wifi正常工作：
    force_wifi_confim = 0;
    */
    if(wifi_active)
    {
        HW_WRITE_REG_BIT(0xa501034, 4, 4, 0x0);
    }else
    {
        HW_WRITE_REG_BIT(0xa501034, 4, 4, 0x1);
        HW_WRITE_REG_BIT(0xa501034, 5, 5, 0x0);
    }
}

/*
Reboot Reason:
0、外部重上电等
1、睡眠状态下RC_WDT重启
2、唤醒状态下RC_WDT重启（未触发CRASH）
3、软件主动调用REBOOT重启
4、软件跑异常RC_WDT重启
f、OTP异常读数后无法判定原因的重启
*/
void  OS_TaskApp(void *param)
{		
	
#if !defined(EW_MUITI_SWITCH_FIRMWARE)	
	enable_interrupt(DEV_INT_NUM_UART);
#endif

	iot_printf("\n\n\n#######################################################\n");
	iot_printf("# 		                                     #\n");
	iot_printf("# 		  ALTOBEAM IOT  WIFI                 #\n");
	iot_printf("# 		                                     #\n");
	iot_printf("#######################################################\n");
	Console_SetPolling(1);
	iot_printf("\n\nCfgOpt=sdk0x%08x,Lib0x%08x,diff0x%08x\n", uiSdkConfigMakefileOption, uiLibConfigMakefileOption, 
			(uiSdkConfigMakefileOption ^ uiLibConfigMakefileOption));
	iot_printf("Reboot[%x],5G[%x],ULP[%x]\n", BSP_Reboot_Reason(), atbmwifi_chip_support_5g(), atbmwifi_ultra_lowpower_config());
	Console_SetPolling(0);


	//this is need by andes CPU
	extern void __libc_init_array(void);
	__libc_init_array();

	//atbm_wifi_enable_FEM();

#ifdef DOUBLE_IOCTRL_ATBM_SET
	atbm_wifi_set_dcdc_config(DCDC_CFG_DOUBLE_DCDC_ATBM_DCDC);
#elif defined(DOUBLE_IOCTRL_SET)
	atbm_wifi_set_dcdc_config(DCDC_CFG_DOUBLE_DCDC_GPIO_CONTROL);
#else
	atbm_wifi_set_dcdc_config(DCDC_CFG_SINGLE_DCDC);
#endif
#ifdef CRYSTAL32_CONFIG_OUTER_32K
	atbm_wifi_set_32k_config(CRYSTAL_32K_CFG_EXTERNAL);
#elif defined(CRYSTAL32_CONFIG_INNER_32K)
	atbm_wifi_set_32k_config(CRYSTAL_32K_CFG_INSIDE);
#else
	atbm_wifi_set_32k_config(CRYSTAL_32K_CFG_WITHOUT);
#endif

#ifdef CONFIG_TX_POWER_LIMIT_RATE
    atbm_wifi_tx_power_limit_by_rate();    
#endif
#ifdef CONFIG_TX_POWER_LIMIT_COUNTRY
    atbm_wifi_tx_power_limit_by_country();
#endif

	//atbm_wifi_config_dcdc_1_4v_gpio_value(GPIO33, false); //IO33 Control DCDC1.4V output 0
	//atbm_wifi_bgn_mode(); //used to disable wifi6

	/***********************init wifi******************************/
	lmac_bh.th.fn		= OS_TaskLMac;
	lmac_bh.th.name 	= "lmac";
	lmac_bh.th.stack_size = CONFIG_LMAC_STK_SIZE; 
	lmac_bh.th.arg		= &lmac_bh;
	lmac_bh.th.prio 	= CONFIG_LMAC_THREAD_PRIORITY;
	lmac_bh.th.task 	= NULL;
	lmac_bh.th.ptos 	= NULL; 

	if(hal_create_bh(&lmac_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"lmac_bh fail\n");
		return; 
	}

	hmac_bh.th.fn		= OS_TaskHMac;
	hmac_bh.th.name 	= "hmac";
	hmac_bh.th.stack_size = CONFIG_HMAC_STK_SIZE; 
	hmac_bh.th.arg		= &hmac_bh;
	hmac_bh.th.prio 	= CONFIG_HMAC_THREAD_PRIORITY;
	hmac_bh.th.task 	= NULL; 
	hmac_bh.th.ptos 	= NULL; 

	if(hal_create_bh(&hmac_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"hmac_bh fail\n");  
		return;
	} 
	
#if CPU2_ENABLE
	ble_wifi_share_mem();
	/***********************init BLE******************************/
	ble_bh.fn		= OS_TaskBLE;
	ble_bh.name 		= "ble";
	ble_bh.stack_size = CONFIG_HMAC_STK_SIZE; 
	ble_bh.arg		= &ble_bh;
	ble_bh.prio 		= CONFIG_HMAC_THREAD_PRIORITY;
	ble_bh.task 		= NULL; 
	ble_bh.ptos 		= NULL; 

	if(hal_create_thread(&ble_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"ble_bh fail\n");  
		return;
	}
#else
	//关闭ble的CPU edim eilm
	HW_WRITE_REG_BIT(0x161000c0,2,0,0);
#endif//BLE_HOST_MODE

	/***********************init wifi end******************************/ 
	//wifi_save_ande_printk_Stack();	
	//wait wifi init
	hal_sleep(10);
	//
	atbm_uart0_init_once();

	network_init();	

	ATBM_init_hardware_hash_cipher();

 	//
	ATCmd_init();
	//
#if CONFIG_ATBM_PRODUCT_TEST
	if(atbmwifi_is_etf_testmode()==0)
#endif //#if CONFIG_ATBM_PRODUCT_TEST
	{
		user_app_init();
	}

	/*AT cmd loop function,this function will not return*/
	ATCmd_loop();

}



#if CPU2_ENABLE
void OS_BlEApp(void)
{
    iot_printf("# 		   OS_BlEApp        #\n");
    if(ble_Off != BLE_CLOSED){
        iot_printf("# 		   ble running        #\n");
        return;
    }
            
    ble_Off = 0;
    ble_wifi_share_mem();

	ble_bh.fn		= OS_TaskBLE;
	ble_bh.name 		= "ble";
	ble_bh.stack_size = CONFIG_HMAC_STK_SIZE; 
	ble_bh.arg		= &ble_bh;
	ble_bh.prio 		= CONFIG_HMAC_THREAD_PRIORITY;
	ble_bh.task 		= NULL; 
	ble_bh.ptos 		= NULL; 

	if(hal_create_thread(&ble_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"ble_bh fail\n");  
		return;
	}
}
void OS_BlEOff(void)
{
    iot_printf("# 		   OS_BlEOff        #\n");
    if(ble_Off != BLE_OPEN){
        return;
    }
    ble_Off = BLE_CLOSING;         
   nimble_port_atbmos_free();    
    //hal_destroy_bh(&ble_bh);
}

#endif

#define INIT_STACK_LEN (1024*2)

/****** main() function *******/  
/**************************************************************************************************
this is APP_Init function
used to 
1. start os
2. start heap/stack pool
3. initial all os task
4. load flash config file
***************************************************************************************************/
FLASH_FUNC void APP_Init(void)
{
	extern char STACK_NZI_BEGIN;/*define in ld script file*/
 #if WIFI_PASSWORD_FLASH_ENC   
    unsigned char  sample_aes_key[16];
 #endif   
	u32 heap_pool_len = (u32)DTCM_LEN - ((u32)&heap_pool[0] - DTCM_ADDRESS);
	u32 sram_pool_len = SRAM_ADDRESS +  (u32)SRAM_LEN - 64/*just for debug*/  - (u32)&sram_pool[0]; 
	u32 psram_pool_len = 0;
#if PSRAM_SUPPORT
	psram_pool_len = (u32)PSRAM_LEN - ((u32)&psram_pool[0] - PSRAM_ADDRESS);
#endif
#if BLE_HOST_MODE
	ble_hci_ram_share_init();
#else
	extern char PASRAM_BLE_SHARE;
	ble_time_sync_share = (struct BLE_TIME_SYNC_PARAM *)&PASRAM_BLE_SHARE;
#endif
	_pre_user_app_init();
	
	iot_printf("sram %p sramlen %d heap_pool %p heap_len %d\n",sram_pool,sram_pool_len,heap_pool,heap_pool_len);

	//heap_pool_len = 0x1000;
#if CONFIG_ATBM_PRODUCT_TEST_NO_UART 
	hal_uart_dbg_close();
#endif //CONFIG_ATBM_PRODUCT_TEST_NO_UART

		
#if CONFIG_ATBM_PRODUCT_TEST
	atbmwifi_etf_init();	
#endif	//CONFIG_ATBM_PRODUCT_TEST

#if WIFI_PASSWORD_FLASH_ENC
    memcpy(sample_aes_key, wifi_pwd_aes_customer_key_sample, 16);  
    /*may change customer key more  here*/
    sample_aes_key[0] = 0x58;
    hal_aes_set_customer_key(sample_aes_key, 16);
#endif   

	flash_param_config_init();
	//atbm_wifi_not_connect_ap_auto();

	//check usr key valid
	flash_init_check_user_key();
	flash_init_check_user_delta_param();

	UART_change_params(iot_boot_volatile_sect.uart_param.uart_Baudrate,
						iot_boot_volatile_sect.uart_param.uart_DataBits, 
						iot_boot_volatile_sect.uart_param.uart_StopBits,
						iot_boot_volatile_sect.uart_param.uart_Parity);

	hal_init_os((unsigned char*)sram_pool,sram_pool_len,(unsigned char*)heap_pool,heap_pool_len,(unsigned char*)psram_pool,psram_pool_len);

	app_bh.th.fn 		= OS_TaskApp;
	app_bh.th.name 		= "main";
	app_bh.th.stack_size = CONFIG_MAIN_STACK_SIZE+2048;
	app_bh.th.arg 		= &app_bh; 
	app_bh.th.prio 		= CONFIG_MAIN_TASK_PRIORITY;  
	app_bh.th.task		= NULL;
	app_bh.th.ptos		= NULL;	

	if(hal_create_bh(&app_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"app_bh fail\n");
		return;
    } 
	
	
	//os tick  	
	Tmr_TickInit();		/* Initialize tick ISR */

	//start os
	hal_start_os();

}

