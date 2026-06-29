/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "hal.h"
#include "debug.h"
#include "app_wifi.h"
#include "gpio.h"
//#include "uart.h"
#include "os_api.h"
#include "app_AT_cmd.h"
#include "wsm_api.h"
#include "wifi_api.h"
#include "hmac_config.h"
#include "atbm_rc80211_hmac.h"
#include "atbm_wifi_driver_api_export.h"
#include "ieee80211.h"

#if (USE_HI_SDIO)
#include "hi_sdio.h"
#endif

#ifdef STR
#undef STR
#endif
#ifndef STR
#define _STR(s)  #s
#define STR(s)  _STR(s)
#endif

#define CONN_TIMEOUT_NOTIFY       (20*1000)//20S

typedef void (*LMAC_EVENT_HANDLER)(void);

typedef struct heart_pkt_info{
	hal_thread_t connect_thread;
	hal_thread_t send_thread;
	hal_semaphore_t connect_sem;
	hal_semaphore_t send_sem;
	hal_mutex_t connecting_mutex;
	struct system_timer *send_timer;
	u32 connect_period;
	u32 send_period;
	u32 socket_c;
	char text[128];
	u32 server;
	u16 port;
	u8 connect_err_cnt;
	u8 timer_start;
	u32 is_used;
}heart_pkt_info;



static bool s_is_start_keepalive_first = true;
static heart_pkt_info heart_info;
static u32 tcp_keepalive_preset = 0;
static gpio_deal_handler_p gpio_deal_handler_tab[GPIO_CHANNEL_MAX+1];
struct weak_timer_s g_weak_timer;

static int conn_process_status = WIFI_FINDING_SSID;
static int conn_process_status_tmp = WIFI_FINDING_SSID;
static int conn_process_err = WIFI_NO_ERROR;
static unsigned int conn_ok_time = 0;
static struct system_timer *conn_timer;
PUBLIC bool fast_cfg_get_config = false;

PRIVATE int file_offset = 0;
PRIVATE struct ota_fw_header *pota_header = NULL;
#ifdef SUPPORT_MATTER
PRIVATE bool matter_ota_header_check = false;
PRIVATE u8 matter_ota_buf_cache[OTA_FW_HEAD_LEN] = {0};
PRIVATE u32 matter_buf_cache_len = 0;
#endif

extern bool g_smt_sniffer_enable;
extern u32 s_gpioWakeupStatusFlagMask_bak;
extern struct netif *g_wifinetif[MAX_VMAC_NUM];
#if (USE_HI_SDIO)
extern u8 wakeup_host_reason;
extern struct HI_SDIO_LINUX_CFG Hif_cfg;
extern struct HI_SDIO_Keepalive_Info KeepAlive_Info[MAX_KEEPALIVE_NUM];
extern void check_magic_pkt_match(UDP_HDR *pUdpHdr);
extern void check_netpattern_match(IP_HDR *pIPHdr, TCP_HDR *pTcpHdr, UDP_HDR *pUdpHdr, u16 sport, bool is_tcp);
#endif

typedef int (*fnptr_t)(unsigned c, void **helper);
extern NO_FLASH_OS_FUNC int do_printf(const char *fmt, va_list args, fnptr_t fn, void *ptr);

#ifdef CONFIG_MP3
extern 	void FLASH_FUNC user_init(void);
#endif
extern FLASH_FUNC void TCP_APP_Init(void);
extern FLASH_FUNC void UDP_APP_Init(void);
extern FLASH_FUNC void Joylink_Plug_APP_Init(void);
extern FLASH_FUNC void Demo_APP_Init(void);
#ifdef ATBM_MBEDTLS_OPEN
extern FLASH_FUNC int atbm_mbedtls_init( void );
#endif
extern uint32 lmac_Time(void);
extern bool OS_Time_After(u32 tick/*ms*/);
extern int TCP_Client_Txrx_Create(u16 port,u32 ip,u8 low_power);
extern void Console_SetPolling(int Polling);
extern void powersave_init();
extern int atbmwifi_config_LNA_PA(u8 gpio_lna, u8 gpio_pa);
extern int close_socket(int socket_num);
extern void PS_ChangeNextWakeupForBeaconSmall();

PRIVATE void atbmwifi_ps_gpiowakeup_callback(void);
extern const char SYS_SwTitle[];
__attribute__((used)) FLASH_SDK_CONFIG uint8 bin_infomation[256]={
	"2GHZ " __DATE__ " " __TIME__ " " 
	"atbm_iot SDK version:" STR(IOT_SDK_VER) " " 
	"flash map size:" STR(FLASH_SIZE) "Mbyte" " " 
	"ota VERSION:" "1.1.0" " " 
	"PRODUCT_TYPE:" "RESERVED" " "
	"MajorfwVer:" STR(SVN_VER) " " "SubfwVer:" STR(SVN_VER)  " "};

FLASH_FUNC void print_bin_infomation()
{
	iot_printf("\n%s gitver:[%s]standby,SPR%d,MICRO%d,rxbcnAdap%d\n", bin_infomation,SYS_SwTitle,ENABLE_SPR_SUPPORT,ENABLE_MICRO_SLEEP,ENABLE_RXBEACON_ADAPTER);
}

int HAL_Firmware_Persistence_Start(void)
{
	pota_header = malloc(sizeof(struct ota_fw_header));
	if(pota_header == NULL){
			iot_printf("\n<ERR>Firmware_ota alloc fail\n");
			return -1;
	}
	flash_updatafw1_block_erase();
	flash_updatafw2_block_erase();
	pota_header->fw1_length=0;
	file_offset= 0;
#ifdef SUPPORT_MATTER
	matter_ota_header_check = false;
#endif
	return 0;
}

int HAL_Firmware_Persistence_Write(uint8 *buffer, uint32_t length)
{
	if(pota_header == NULL){
		iot_printf("\n<ERR>%s Write fail\n",__func__);
		return -1;
	}

	if((file_offset == 0) && (pota_header->fw1_length==0)){
		if(length != OTA_FW_HEAD_LEN){
			iot_printf("\n<ERR>%s hdr length:%d err\n",__func__, length);
			return -1;
		}
		memcpy(pota_header,buffer,sizeof(struct ota_fw_header));
		if ((pota_header->magic_data0 != magic_header0) || (pota_header->magic_data1 != magic_header1) || (pota_header->version != 4338)){
			iot_printf("\n<ERR>%s hdr magic data:%x %x %u err\n",__func__, pota_header->magic_data0, pota_header->magic_data1, pota_header->version);
			memset(pota_header, 0, sizeof(struct ota_fw_header));
			return -1;
		}
		return 0;
	}

	if(file_offset < pota_header->fw1_length){
		flash_updatafw1_write(file_offset,buffer,length);
		if((file_offset+length) > pota_header->fw1_length){			
			iot_printf("\n<ERR>%s fail len %d %d\n",__func__,length,(file_offset+length));
			return -1;
		}
	}
	else {
		flash_updatafw2_write(file_offset-pota_header->fw1_length,buffer,length);
	}
	file_offset+= length;
	return 0;
}

#ifdef SUPPORT_MATTER
int HAL_Firmware_Persistence_Write_By_Matter(uint8 *buffer, uint32_t length)
{
	int ret = 0;
	u32 need_len = 0;
	u32 copy_len = 0;

	if(pota_header == NULL){
		iot_printf("\n<ERR>%s Write fail\n",__func__);
		return -1;
	}

	while (length && (length!=0x5678)){
		need_len = OTA_FW_HEAD_LEN - matter_buf_cache_len;
		copy_len = (length >= need_len)?need_len:length;
		memcpy(&matter_ota_buf_cache[matter_buf_cache_len], buffer, copy_len);
		matter_buf_cache_len += copy_len;
		need_len -= copy_len;
		length -= copy_len;
		buffer += copy_len;
		if (!need_len){
			if((file_offset == 0) && ((pota_header->fw1_length==0) || (!matter_ota_header_check))){
				memcpy(pota_header,&matter_ota_buf_cache[0],sizeof(struct ota_fw_header));
				matter_buf_cache_len = 0;
				if ((pota_header->magic_data0 != magic_header0) || (pota_header->magic_data1 != magic_header1) || (pota_header->version != 4338)){
					iot_printf("\n<ERR>%s hdr magic data:%x %x %u err\n",__func__, pota_header->magic_data0, pota_header->magic_data1, pota_header->version);
					memset(pota_header, 0, sizeof(struct ota_fw_header));
					return -1;
				}
				matter_ota_header_check = true;
			}
			else {
				if(file_offset < pota_header->fw1_length){
					ret = flash_updatafw1_write(file_offset,&matter_ota_buf_cache[0],matter_buf_cache_len);
					if (ret){
						iot_printf("fw1_write fail, offset%x,ret%d\n", file_offset,ret);
						return -2;
					}
					if((file_offset+matter_buf_cache_len) > pota_header->fw1_length){
						iot_printf("\n<ERR>%s fail len %d %d\n",__func__,matter_buf_cache_len,(file_offset+matter_buf_cache_len));
						return -3;
					}
				}
				else {
					ret = flash_updatafw2_write(file_offset-pota_header->fw1_length,&matter_ota_buf_cache[0],matter_buf_cache_len);
					if (ret){
						iot_printf("fw2_write fail, offset%x,fw1_len%x,ret%d\n", file_offset,pota_header->fw1_length,ret);
						return -4;
					}
				}
				file_offset+= matter_buf_cache_len;
				matter_buf_cache_len = 0;
			}
		}
	}
	if ((length==0x5678) && matter_buf_cache_len){
		if(file_offset < pota_header->fw1_length){
			ret = flash_updatafw1_write(file_offset,&matter_ota_buf_cache[0],matter_buf_cache_len);
			if (ret){
				iot_printf("fin fw1_write fail, offset%x,ret%d\n", file_offset,ret);
				return -5;
			}
			if((file_offset+matter_buf_cache_len) > pota_header->fw1_length){
				iot_printf("\n<ERR>%s fail len %d %d\n",__func__,matter_buf_cache_len,(file_offset+matter_buf_cache_len));
				return -6;
			}
		}
		else {
			ret = flash_updatafw2_write(file_offset-pota_header->fw1_length,&matter_ota_buf_cache[0],matter_buf_cache_len);
			if (ret){
				iot_printf("fin fw2_write fail, offset%x,fw1_len%x,ret%d\n", file_offset,pota_header->fw1_length,ret);
				return -7;
			}
		}
		file_offset+= matter_buf_cache_len;
		matter_buf_cache_len = 0;
	}

	return 0;
}
#endif

int HAL_Firmware_Persistence_Stop(void)
{
	if(pota_header==NULL){
		iot_printf("\n<ERR>Firmware_ota Write fail\n");
		return -1;
	}

#ifdef SUPPORT_MATTER
	if (HAL_Firmware_Persistence_Write_By_Matter(NULL, 0x5678) != 0){
		iot_printf("\n<ERR>final flash write fail!\n");
		return -1;
	}
#endif

	if (flash_updatafwFlag_reboot(0) != 0){
		iot_printf("\n<ERR>flash_updatafwFlag_reboot fail\n");
		return -1;
	}

	if(pota_header){
		free(pota_header);
		pota_header = NULL;
	}
	return 0;
}


/***************************************************************************************************************************/
/*********************************         weak_timer_s           ***********************************************************/
/***************************************************************************************************************************/

/*
弱定时器:
定时器超时时间可以是timeout_start~timeout_end之间的任意值;
主要是为了尽量避免弱定时器主动唤醒cpu,
1.当超时时间规定的时间内有其他原因唤醒了cpu,那么就在该时刻产生中断
2.当超时时间规定的时间内没有其他原因唤醒cpu,那么就在timeout_end时刻产生中断
3.非周期性timeout,需要每次重新设置
4,如果重复设置前一次超时设置将被覆盖
timeout:[time_start~time_end+10ms(10ms为系统调度的最大时间,一般是1ms)]
time_start[500ms~100000ms]
time_end must >= time_start+10ms
*/

void app_weak_timer_start(u32 timeout_start/*ms*/,u32 timeout_end/*ms*/,weak_callback cb)
{
	g_weak_timer.time_start = timeout_start+hal_time_get();
	g_weak_timer.time_end = timeout_end+hal_time_get();
	g_weak_timer.cb = cb;
	g_weak_timer.enable = 1;
}
void app_weak_timer_stop()
{
	g_weak_timer.enable = 0;
}
/*OS idle hoock*/
void vApplicationIdleHook( void )
{
	/* This hook function does nothing but increment a counter. */
	if(g_weak_timer.enable  && !OS_Time_After(g_weak_timer.time_start)){
		g_weak_timer.enable=0;
		g_weak_timer.cb(NULL);
	}
}
//callback demo
void weak_time_callback()
{

	iot_printf("weak_time_callback %d [%d,%d] %d\n",hal_time_get(),g_weak_timer.time_start,g_weak_timer.time_end,((signed int)g_weak_timer.time_end - (signed int)hal_time_get() >= 0));
	//if(OS_Time_After(g_weak_timer.time_start)||!OS_Time_After(g_weak_timer.time_end+10)){
	//	lmac_Break(__func__,0x1233455 );
	//}
	app_weak_timer_start(900,1500,weak_time_callback);

}

#if defined(SUPPORT_MATTER) || defined(SUPPORT_IPV6) || (LWIP_IPV6==1)
extern void nd6_tmr_check(void);
void lwip_nd6_tmr_check(void)
{
	nd6_tmr_check();
	app_weak_timer_start(1000,1200,lwip_nd6_tmr_check);
}
void weak_time_nd6_callback()
{
	app_weak_timer_start(1000,1200,lwip_nd6_tmr_check);
}
#endif
/***************************************************************************************************************************
客户使用的init 函数
这个函数是优先与wifi以及系统初始化函数调用的，具体请看APP_Init() 函数
添加该函数，主要用于客户需要在系统初始化之前设置的变量或者参数，
典型应用是用来关闭printf打印出来的打印信息，通常用于MCU +AT cmd 模式
**************************************************************************************************************************/
FLASH_FUNC void _pre_user_app_init()
{
	//close all iot_printf/ printf 
	//UART_TSPT_Sendxxx function not close by this function
	//
	//hal_uart_dbg_close();
}

void App_OnSuspendChanged(uint32_t oldVal, uint32_t newVal) 
{
	/* 1. Fast response (e.g. update UI/log) */
	iot_printf("[APP] Suspend State: 0x%X -> 0x%X\n", oldVal, newVal);
}
//extern void aws_mqtt_app_main(void);
/************************************************************************************************************************
user app main function, 
if you need AT cmd, this function can't loop , must return,
if you not need AT cmd,  just do any thing in this function
this function run in app_main task stack is 2048byte
**************************************************************************************************************************/
/***************************************************************************************************************************
客户使用的main 函数
在这个函数里客户可以添加自己的代码，
需要注意的是AT 指令的处理函数是在这个函数之后运行的
所以如果需要使用AT 指令不能在这个函数里死循环，
如果有死循环的操作需要创建新的task，在task中处理；
如果不需要使用 AT 指令那可以随意添加任意代码；
在user_app_init 还创建了tcp/udp/web 的demo code 如果不需要可以直接删
***************************************************************************************************************************/
FLASH_FUNC void user_app_init(){

	//hal_uart_dbg_close();

	/*demo1
	a simple tcp/ip demo code*/
	//Demo_APP_Init();
	//TCP_APP_Init();	

	/*a simple udp demo code*/
	//UDP_APP_Init();

	/* demo2
	a simple web_server   demo code 
	used netconn_xxx function
	*/
	//web_server_init();
	

	/* demo3 a simple web_server	demo code 
	   used lwip_xxx socket function
	*/
	//web_server_socket_init();

	//hailin_http_ota_APP_Init();
	/*demo4  mbedtls */
#ifdef ATBM_MBEDTLS_OPEN
	//atbm_mbedtls_init();
#endif	

	/*demo5  tftp */
	// Tftp_APP_Init


	/*demo6 JD joylink plug app*/
	//Joylink_Plug_APP_Init();


	/*demo7 http OTA*/
	//sample_http_ota_APP_Init();


    /*demo8 device driver sample: I2C, SPI, UART, GPIO...*/
	//sample_device_if();


	//
	///to do add user self code here
	//
	//hal_ps_gpio_wakeup_set(23,true);
	print_bin_infomation();

	//
	///app_weak_time demo
	//
	//app_weak_timer_start(900,1500,weak_time_callback);
	//
	///initial app_work_init function
	//
	app_work_init();

	//
	///initial powersave function
	//
	powersave_init();

	//
	///register wakeupIO check function
	//
	//GPIO_WAKEUP_TASK_EVENT 会在ps--->wakeup--->check_wkio
	//自动设置app_work_SetEvent(GPIO_WAKEUP_TASK_EVENT),
	//在wakeup之后在worktask中调用atbmwifi_ps_gpiowakeup_callback
	//
	app_work_RegisterEventHandler(GPIO_WAKEUP_TASK_EVENT, atbmwifi_ps_gpiowakeup_callback);	

	//
	///config default null-data\eapol fixed rate
	//
	atbm_wifi_set_special_rate_for_customer(RATE_INDEX_A_6M, RATE_INDEX_B_1M);

	//AP may wakeup sta each dtim packet even no data. ignore part of DTIM packet.
	//atbm_wifi_ignore_part_nodata_tim_enable(false, 12, 5);

#ifdef SUPPORT_MATTER
	//start matter
	hal_sleep(1000);
	extern void app_matter_main();
	app_matter_main();
	weak_time_nd6_callback();
#endif
	atbm_wifi_RegisterSuspendCallback(App_OnSuspendChanged);
	//aws_mqtt_app_main();
}

//Passive-Call Function, used to set if enable rtc wakeup when clear wifi cfg and goto sleep
FLASH_FUNC void atbmwifi_update_rtc_wakeup(int enable)
{
	#if (USE_HI_SDIO==1)
	#if CLEAR_WIFI_CFG_WITH_RTC
	PWR_LightSleep_RTCWakeup(enable);
	#endif
	#endif
}

//Passive-Call Function, used to set scan policy, such as scan cnt and scan period
//scan_cnt: current scan count
//scan_expire: current scan interval, unit s
//in_reconnect: indicate if in reconnect process after wifi disconnected
//pre_detect: prepare scan info, cnt and expire before start reconnect
FLASH_FUNC2 void atbmwifi_sta_scan_config(u16 *scan_cnt, u16 *scan_expire, bool in_reconnect, bool pre_detect)
{
	u16 tmp_scan_cnt = *scan_cnt;
	u16 tmp_scan_expire = *scan_expire;

	if (pre_detect){
		tmp_scan_expire = 1; //default scan interval 1s
		#if (USE_HI_SDIO)
		if (conn_ok_time != 0){
			if (HI_SDIO_Host_In_Rmmod()){
				u32 now_time = lmac_Time()>>10;
				u32 diff_last = now_time - conn_ok_time;
				//if time after last connect ok less than 8s, donot use short-time reconnect 
				if (diff_last < 8000){
					tmp_scan_expire = 36;
				}
			}
		}
		#endif
	}
	else {
		if (in_reconnect){
			#if (USE_HI_SDIO)
			if (HI_SDIO_Host_In_Rmmod()){
				if(tmp_scan_cnt == 150){
					iot_printf("reconnect times up to max 150\n");
					wakeup_host_reason = WAKEUP_TYPE_CONNECT;
					HI_SDIO_Notify_WakeUp();
				}
				if (tmp_scan_cnt >= 3 && tmp_scan_expire != 36){
					tmp_scan_expire = 36;
				}
			}
			#endif //#if (USE_HI_SDIO)
		}
		else {
			//normal connection 1s
		}

		tmp_scan_cnt++;
		if (tmp_scan_cnt > 30) {
			#if (USE_HI_SDIO)
			if (!HI_SDIO_Host_In_Rmmod())
			#endif
			{
				tmp_scan_expire = 36;
			}
		}
	}

	if (g_smt_sniffer_enable)
		tmp_scan_expire = 1;

	*scan_cnt = tmp_scan_cnt;
	*scan_expire = tmp_scan_expire;
}

//Passive-Call Function, used to check tcp port filter
//RET: -1 -- drop; false -- 6441; true -- host
//NOTE: if return true, must HOST_SDIO_INIT_DONE == true ,
int atbmwifi_tcpfilter(u16 dport, u16 sport, TCP_HDR *pTcpHdr, IP_HDR *pIPHdr, bool ipv6)
{
	int i=0;

#if (USE_HI_SDIO)
	if (!ipv6)//only ipv4 packet can wakeup
	{
		//Netpattern wakeup packet match check
		check_netpattern_match(pIPHdr, pTcpHdr, NULL, ntohs(sport), true);
	}
	//Sleep keepalive wakeup packet match check
	if (heart_info.is_used && heart_info.port == ntohs(sport)){
		if (HOST_SDIO_can_wakeup_host()){
			u16 header_len = (ntohs(pTcpHdr->_hdrlen_rsvd_flags) >> 12) * 4;
			char *data = (char *)(pTcpHdr) + header_len;
			if (memcmp(heart_info.text, data, strlen(heart_info.text)) == 0){
				wakeup_host_reason = WAKEUP_TYPE_NETWORK;
				HI_SDIO_Notify_WakeUp();
			}
		}
		return false;
	}
	//IP filter tcp struct match check
	if (Hif_cfg.tcp_filter.des_cnt > HI_SDIO_TCP_FILTER_PORT_MAX_CNT){
		Hif_cfg.tcp_filter.des_cnt = 0;
	}
	if (Hif_cfg.tcp_filter.src_cnt > HI_SDIO_TCP_FILTER_PORT_MAX_CNT){
		Hif_cfg.tcp_filter.src_cnt = 0;
	}
	//IP header is Big Endian!
	for (i=0; i<Hif_cfg.tcp_filter.des_cnt; i++){
		if (Hif_cfg.tcp_filter.des_tcpport[i] == dport){
			return false;
		}
	}
	for (i=0; i<Hif_cfg.tcp_filter.src_cnt; i++){
		if (Hif_cfg.tcp_filter.src_tcpport[i] == sport){
			return false;
		}
	}
	//Keepalive tcp struct match check
	for (i=0; i<MAX_KEEPALIVE_NUM; i++){
		if (KeepAlive_Info[i].is_created && KeepAlive_Info[i].is_tcp && KeepAlive_Info[i].port == ntohs(sport)){
			return false;
		}
	}
	if (HOST_SDIO_can_wakeup_host()){
		//drop this packet
		return -1;
	}
	else if (HOST_SDIO_INIT_DONE()){
		//push to host
		return true;
	}
#endif
	return false;
}

//Passive-Call Function, used to check udp port filter
//RET: -1 -- drop; false -- 6441; true -- host
//NOTE: if return 1, must HOST_SDIO_INIT_DONE == 1 ,
int atbmwifi_udpfilter(u16 dport, u16 sport, UDP_HDR *pUdpHdr, IP_HDR *pIPHdr, bool ipv6)
{
	int i=0;

#if (USE_HI_SDIO)
	//Magic packet match check
	check_magic_pkt_match(pUdpHdr);
	if (!ipv6)//only ipv4 packet can wakeup
	{
		//Netpattern wakeup packet match check
		check_netpattern_match(pIPHdr, NULL, pUdpHdr, ntohs(sport), false);
	}
	//IP filter udp struct match check
	if (Hif_cfg.tcp_filter.des_cnt > HI_SDIO_TCP_FILTER_PORT_MAX_CNT){
		Hif_cfg.tcp_filter.des_cnt = 0;
	}
	if (Hif_cfg.tcp_filter.src_cnt > HI_SDIO_TCP_FILTER_PORT_MAX_CNT){
		Hif_cfg.tcp_filter.src_cnt = 0;
	}
	//IP header is Big Endian!
	for (i=0; i<Hif_cfg.tcp_filter.des_cnt; i++){
		if (Hif_cfg.tcp_filter.des_tcpport[i] == dport){
			return false;
		}
		///all to 6441
		if (Hif_cfg.tcp_filter.des_tcpport[i] == htons(55555)){
			return false;
		}
	}
	//IP header is Big Endian!
	for (i=0; i<Hif_cfg.tcp_filter.src_cnt; i++){
		if (Hif_cfg.tcp_filter.src_tcpport[i] == sport){
			return false;
		}
		///all to 6441
		if (Hif_cfg.tcp_filter.src_tcpport[i] == htons(55555)){
			return false;
		}
	}
	//Keepalive udp struct match check
	for (i=0; i<MAX_KEEPALIVE_NUM; i++){
		if (KeepAlive_Info[i].is_created && !KeepAlive_Info[i].is_tcp && KeepAlive_Info[i].port == ntohs(sport)){
			return false;
		}
	}
	//dhcp
	if (dport==htons(68) || dport==htons(67) || sport==htons(68) || sport==htons(67)){
		return false;
	}
	//sntp server
	if (sport == htons(123)){
		return false;
	}
	if (HOST_SDIO_can_wakeup_host()){
		//dns
		if (dport == htons(53) || sport == htons(53)){
			return false;
		}
		//drop this packet
		return -1;
	}
	else if (HOST_SDIO_INIT_DONE()){
		//push to host
		return true;
	}
#endif
	return false;
}

//Passive-Call Function, used to check arp filter
//RET: false -- 6441; true -- host
//NOTE: if return 1, must HOST_SDIO_INIT_DONE == 1 ,
bool atbmwifi_arpfilter()
{
#if (USE_HI_SDIO)
	if (HOST_SDIO_can_wakeup_host()){
		return false;
	}
	else if (HOST_SDIO_INIT_DONE()){
		return !!(Hif_cfg.tcp_filter.Flags&HI_SDIO_FILTER_F_ARP);
	}
#endif
	return false;
}

//Passive-Call Function, used to check icmp filter
//RET: false -- 6441; true -- host
//NOTE: if return 1, must HOST_SDIO_INIT_DONE == 1 ,
bool atbmwifi_icmpfilter()
{
#if (USE_HI_SDIO)
	if (HOST_SDIO_can_wakeup_host()){
		return false;
	}
	else if (HOST_SDIO_INIT_DONE()){
		return !!(Hif_cfg.tcp_filter.Flags&HI_SDIO_FILTER_F_ICMP);
	}
#endif
	return false;
}

//Passive-Call Function, used to check dhcp port filter
//RET: false -- 6441; true -- host
//NOTE: if return 1, must HOST_SDIO_INIT_DONE == 1 ,
bool atbmwifi_dnsfilter(u16 dport,u16 sport)
{
#if (USE_HI_SDIO)
	if (HOST_SDIO_can_wakeup_host()){
		return false;
	}
	else if (HOST_SDIO_INIT_DONE()){
		if ((dport == htons(53) || sport == htons(53))
		&& (Hif_cfg.tcp_filter.Flags&HI_SDIO_FILTER_F_DNS)){
			return true;
		}
		else {
			return false;
		}
	}
#endif
	return false;
}

// Passive-Call Function, used to check IGMP filter
// RET: false -- iot; true -- host
// NOTE: if return 1, must HOST_SDIO_INIT_DONE == 1
bool atbmwifi_igmpfilter()
{
#if (USE_HI_SDIO)
	if (HOST_SDIO_can_wakeup_host())
	{
		return false;
	}
	else if (HOST_SDIO_INIT_DONE())
	{
		return !!(Hif_cfg.tcp_filter.Flags & HI_SDIO_FILTER_F_IGMP);
	}
#endif
	return false;
}

PRIVATE void atbmwifi_client_create_thread(void *arg)
{
	heart_pkt_info *heart_info = (heart_pkt_info *)arg;

	while (1){
		hal_pend_semaphore(&heart_info->connect_sem, -1);
		hal_wait_for_mutex(&heart_info->connecting_mutex, -1);
		tcp_keepalive_preset = 0;
		heart_info->socket_c = TCP_Client_Txrx_Create(heart_info->port, heart_info->server, 1);
		if(heart_info->socket_c == -1){
			heart_info->connect_err_cnt++;
			wifi_printk(WIFI_DBG_ERROR, "reconnect failed cnt: %d\n", heart_info->connect_err_cnt);
			if (heart_info->connect_err_cnt > 60)// sixty times
			{
				wifi_printk(WIFI_DBG_ERROR, "reconnect count up to max 60\n");
				//heart_info->timer_start = 0;
				#if (USE_HI_SDIO)
				if (HOST_SDIO_can_wakeup_host()){
					wakeup_host_reason = WAKEUP_TYPE_KEEPALIVE;
					HI_SDIO_Notify_WakeUp();
				}
				#endif //#if (USE_HI_SDIO)
			}
			System_timer_start(heart_info->send_timer, heart_info->connect_period);
		}
		else {
			heart_info->connect_err_cnt = 0;
			System_timer_start(heart_info->send_timer, heart_info->send_period);
		}
		hal_release_mutex(&heart_info->connecting_mutex);
	}
}

PRIVATE void atbmwifi_send_msg_thread(void *arg)
{
	int ret = 0;
	heart_pkt_info *heart_info = (heart_pkt_info *)arg;

	while (1){
		hal_pend_semaphore(&heart_info->send_sem, -1);
		heart_info->timer_start = 1;
		if (heart_info->connect_err_cnt == 0){
			if (strlen((char *)heart_info->text) > 0){
				ret = send(heart_info->socket_c, heart_info->text, strlen((char *)heart_info->text), MSG_DONTWAIT);
				if (ret < 0){
					wifi_printk(WIFI_DBG_ERROR, "send error\n");
					close_socket(heart_info->socket_c);
					heart_info->socket_c = -1;
					hal_post_semaphore(&heart_info->connect_sem);
				}
				else {
					//just change next beacon wakeup time to 3 beacon later,not all beacon ivl time
					PS_ChangeNextWakeupForBeaconSmall();
					System_timer_start(heart_info->send_timer, heart_info->send_period);
				}
			}
			else {
				heart_info->timer_start = 0;
			}
		}
		else {
			hal_post_semaphore(&heart_info->connect_sem);
		}
	}
}

PRIVATE void atbmwifi_heart_packet_timer(void *arg)
{
	hal_post_semaphore(&heart_info.send_sem);
}

//Passive-Call Function, used to notify keepalive start when wifi is connected
void atbmwifi_keepalive_preset_check(void)
{
	if (tcp_keepalive_preset){
		hal_post_semaphore(&heart_info.connect_sem);
	}
}

//Positive-Call Function, used to create and start tcp keepalive
FLASH_FUNC int atbm_wifi_start_tcp_heart_packet(u8 *text, u32 period, char *server, u16 port)
{
	u32 ip;

	inet_aton(server, &ip);
	ip = ntohl(ip);

	if (!atbm_wifi_is_connect_ok()){
		wifi_printk(WIFI_DBG_ERROR,"wifi is not connected, pre save keepalive config\n");
		tcp_keepalive_preset = 1;
	}

	if (s_is_start_keepalive_first){
		memset(&heart_info, 0, sizeof(heart_info));
		heart_info.connect_period = 60 * 1000;//one minute once
		heart_info.server = ip;
		heart_info.port = port;
		heart_info.is_used = 1;

		if (!tcp_keepalive_preset){
			heart_info.socket_c = TCP_Client_Txrx_Create(heart_info.port, heart_info.server, 1);
			if(heart_info.socket_c == -1){
				wifi_printk(WIFI_DBG_ERROR, "TCP_Client_Txrx_Create error\n");
				goto err;
			}
		}

		if (heart_info.send_timer == NULL){
			heart_info.send_timer = System_timer_malloc(atbmwifi_heart_packet_timer, &heart_info);
			if (heart_info.send_timer == NULL){
				wifi_printk(WIFI_DBG_ERROR, "System_timer_malloc error\n");
				close_socket(heart_info.socket_c);
				goto err;
			}
		}

		hal_create_mutex(&heart_info.connecting_mutex);
		hal_create_semaphore(&heart_info.connect_sem, 0, 1);
		hal_create_semaphore(&heart_info.send_sem, 0, 1);

		memset(&heart_info.connect_thread, 0, sizeof(heart_info.connect_thread));
		heart_info.connect_thread.fn = atbmwifi_client_create_thread;
		heart_info.connect_thread.arg = &heart_info;
		heart_info.connect_thread.name = "create_client";
		heart_info.connect_thread.prio = 7;
		heart_info.connect_thread.stack_size = 2 * 1024;
		hal_create_thread(&heart_info.connect_thread);

		memset(&heart_info.send_thread, 0, sizeof(heart_info.send_thread));
		heart_info.send_thread.fn = atbmwifi_send_msg_thread;
		heart_info.send_thread.arg = &heart_info;
		heart_info.send_thread.name = "send_msg";
		heart_info.send_thread.prio = 7;
		heart_info.send_thread.stack_size = 2 * 1024;
		hal_create_thread(&heart_info.send_thread);

		s_is_start_keepalive_first = false;
	}

	if (text != NULL){
		strcpy((char *)heart_info.text, text);
	}

	if (tcp_keepalive_preset){
		if (heart_info.server != ip || heart_info.port != port){
			heart_info.server = ip;
			heart_info.port = port;
		}
		heart_info.send_period = period;
		return 0;
	}

	if (heart_info.server != ip || heart_info.port != port || 
		heart_info.socket_c == -1 || heart_info.connect_err_cnt > 0){
		hal_wait_for_mutex(&heart_info.connecting_mutex, -1);
		System_timer_cancel(heart_info.send_timer);
		close_socket(heart_info.socket_c);
		heart_info.socket_c = -1;
		heart_info.connect_err_cnt = 0;
		heart_info.server = ip;
		heart_info.port = port;
		heart_info.send_period = period;
		hal_release_mutex(&heart_info.connecting_mutex);
		hal_post_semaphore(&heart_info.connect_sem);
	}
	else if (heart_info.send_timer != NULL &&
		(heart_info.send_period != period || heart_info.timer_start == 0)){
		heart_info.send_period = period;
		System_timer_start(heart_info.send_timer, heart_info.send_period);
	}

	return 0;
err:
	heart_info.socket_c = -1;
	if (tcp_keepalive_preset){
		tcp_keepalive_preset = 0;
	}
	return -1;
}

//Positive-Call Function, used to stop and clear tcp keepalive
FLASH_FUNC void atbm_wifi_stop_tcp_heart_packet()
{
	if (!s_is_start_keepalive_first){
		if (heart_info.send_timer != NULL){
			System_timer_cancel(heart_info.send_timer);
			System_timer_free(heart_info.send_timer);
			heart_info.send_timer = NULL;
		}
		hal_destroy_thread(&heart_info.connect_thread);
		hal_destroy_thread(&heart_info.send_thread);
		hal_destroy_mutex(&heart_info.connecting_mutex);
		hal_destroy_semaphore(&heart_info.connect_sem);
		hal_destroy_semaphore(&heart_info.send_sem);
		if(heart_info.socket_c != -1){
			close_socket(heart_info.socket_c);
			heart_info.socket_c = -1;
		}
		heart_info.is_used = 0;
		s_is_start_keepalive_first = true;
	}
}

PRIVATE void atbmwifi_wakeup_io_handler(UINT32 channel_no)
{
	if (gpio_deal_handler_tab[channel_no]){
		gpio_deal_handler_tab[channel_no](channel_no);
	}
}

//Positive-Call Function, used to register wakeup io and cb function
int atbm_wifi_wkup_io_set_register(gpio_deal_int *gpio_int, u8 set_cnt)
{
	int i;
	int ret;
	u8 internal_id;

	if (gpio_int == NULL || set_cnt > 15){
		iot_printf("invalid parameters gpio_int NULL or set_cnt %d > 15\n", set_cnt);
		return -1;
	}

	for (i=0; i<set_cnt; i++){
		if (gpio_int[i].int_mode != GPIO_INT_HIGH_LEVEL && gpio_int[i].int_mode != GPIO_INT_LOW_LEVEL
			&& gpio_int[i].int_mode != GPIO_INT_NEGATIVE_EDGE && gpio_int[i].int_mode != GPIO_INT_POSITIVE_EDGE
			&& gpio_int[i].int_mode != GPIO_INT_DUAL_EDGE){
			iot_printf("not support int mode %x\n", gpio_int[i].int_mode);
			return -1;
		}
		internal_id = gpio_int[i].gpio_id;
		if (gpio_internel2wkup_id(internal_id) == GPIO_WKID_INVALID){
			iot_printf("not support wakeup customer io %d\n", gpio_int[i].gpio_id);
			return -1;
		}
		gpio_deal_handler_tab[internal_id] = gpio_int[i].handler;
		gpio_set_pin_func(internal_id, GPIO_FUNC);
		gpio_input_config(internal_id);
		gpio_pull_value(internal_id, gpio_int[i].low_level);
		gpio_interrupt_config(internal_id, gpio_int[i].int_mode, (void *)atbmwifi_wakeup_io_handler);
		ret = hal_ps_gpio_wakeup_set(internal_id, gpio_int[i].low_level);
		if (ret){
			iot_printf("hal_ps_gpio_wakeup_set failed\n");
			return -1;
		}
	}

	return 0;
}

//Positive-Call Function, used to unregister wakeup io and cb function
int atbm_wifi_wkup_io_set_unregister(gpio_deal_int *gpio_int, u8 set_cnt)
{
	int i;
	int ret;
	u8 internal_id;

	if (gpio_int == NULL || set_cnt > 15){
		iot_printf("invalid parameters gpio_int NULL or set_cnt %d > 15\n", set_cnt);
		return -1;
	}

	for (i=0; i<set_cnt; i++){
		if (!gpio_int[i].is_internal){
			if (gpio_int[i].gpio_id >= 8 && gpio_int[i].gpio_id <= 12){
				iot_printf("invalid wakeup customer io %d\n", gpio_int[i].gpio_id);
				return -1;
			}
			internal_id = gpio_custom2internal_id(gpio_int[i].gpio_id);
		}
		else {
			internal_id = gpio_int[i].gpio_id;
		}
		gpio_deal_handler_tab[internal_id] = NULL;
		gpio_interrupt_disable(internal_id);
		ret = hal_ps_gpio_wakeup_remove(internal_id);
		if (ret){
			iot_printf("hal_ps_gpio_wakeup_remove failed\n");
			return -1;
		}
	}

	return 0;
}

//Passive-Call Function, used to check wakeup-io map and deal with wakeup-duty
void atbmwifi_wkup_gpio_interrupt_check(u32 wkio_map)
{
	int i;
	u8 internal_id;

	for (i=0; i<31; i++){
		if (wkio_map & BIT(i)){
			internal_id = gpio_wkup_id2internal_id(i);
			if (internal_id != GPIO_WKID_INVALID){
				atbmwifi_wakeup_io_handler(internal_id);
			}
		}
	}
}

//this function call in wifi app_work task
PRIVATE void atbmwifi_ps_gpiowakeup_callback(void)
{
	atbmwifi_wkup_gpio_interrupt_check(s_gpioWakeupStatusFlagMask_bak);
}

static int log_vprintf_help(unsigned c, void **ptr)
{
	//ptr = ptr; /* to avoid unused varible warning */
	putchar(c);

	return 0;
}

int log_vprintf(const char *fmt, va_list args)
{
	return do_printf(fmt, args, log_vprintf_help, (void *)0);
}

int log_printf(const char *fmt, ...)
{
	va_list args;
	int ret_val;

	va_start(args, fmt);
	ret_val = log_vprintf(fmt, args);
	va_end(args);

	return ret_val;
}

extern bool support_mgmt_frame_cb;
struct atbm_fast_cfg_ie *lmac_get_atbm_fast_cfg_ie(uint8 *start, u16 len)
{
	size_t left = len;
	u8 *pos = start;
	u8 id, elen;
	struct atbm_fast_cfg_ie *atbm_priv_ie = NULL;
	
	while (left >= 2){
		id = *pos++;
		elen = *pos++;
		left -= 2;

		if (elen > left)
			break;	
		
		if(id != WLAN_EID_VENDOR_SPECIFIC){
			left -= elen;
			pos += elen;
			continue;
		}

		if(elen != (sizeof(struct atbm_fast_cfg_ie) - 2)){
			left -= elen;
			pos += elen;
			continue;			
		}

		if(ATBM_GET_BE32(pos) != ATBM_PRIVATE_OUI){
			left -= elen;
			pos += elen;
			continue;				
		}

		atbm_priv_ie = (struct atbm_fast_cfg_ie *)(pos - 2);
		return atbm_priv_ie;
	}

	return atbm_priv_ie;
}

//Passive-Call Function, reserved for customer implement, which needs to deal with management frames.
//depend on: support_mgmt_frame_cb == true, defalut false
//notes: please donot cost too much time or do too much in this function.
void atbmwifi_mgmt_frame_callback(u8 *buff, u16 len, u8 rssi)
{
	//reserved for customer implement
	//iot_printf("MGMT_CB\n");
    struct atbmwifi_ieee80211_mgmt *mgmt = ( struct atbmwifi_ieee80211_mgmt *)buff;
	struct atbm_fast_cfg_ie * atbm_priv_ie;
	if((mgmt->frame_control != 0x80) && (len > 26)){
		
		//reserved for customer implement
		len -= (mgmt->u.probe_req.variable - (uint8*)mgmt); /* take off header */
		
		iot_printf("MGMT_CB %x\n",mgmt->frame_control);
	    atbm_priv_ie = lmac_get_atbm_fast_cfg_ie((uint8 *)(&mgmt->u.probe_req.variable[0]), len);
		if(!atbm_priv_ie){
			return;
		}
		
		iot_printf("rx_atbm_priv_ie [%s]:[%s]\n",atbm_priv_ie->ssid,atbm_priv_ie->password);
		
		//int tmpdata = 0;
		//char * str;

		atbm_wifi_set_config(atbm_priv_ie->ssid, atbm_priv_ie->ssid_len, atbm_priv_ie->password, atbm_priv_ie->password_len, KEY_WPA2, 0, NULL);
		//save to flash
		atbmwifi_flash_param_wificonfig_change_force();
		fast_cfg_get_config = true;
		support_mgmt_frame_cb=0;
	}
}

extern bool support_nulldata_frame_cb;
//Passive-Call Function, reserved for customer implement, which needs to deal with dnull&qosdnull frames.
//depend on: support_nulldata_frame_cb == true, defalut false
//notes: please donot cost too much time or do too much in this function.
void atbmwifi_nulldata_frame_callback(u8 *buff, u16 len)
{
	//struct atbmwifi_ieee80211_hdr *data_hdr = (struct atbmwifi_ieee80211_hdr *)buff;
	return;
}

PRIVATE void atbmwifi_conn_timeout_timer(void *arg)
{
	if (conn_process_status_tmp < WIFI_CONNECTED){
		atbmwifi_reason_event_indicate(WIFI_CONN_ERR_REASON, conn_process_status_tmp);
	}
}

//Passive-Call Function, used to clear conn status info when start connect
void atbmwifi_sta_conn_process_status_clear(void)
{
	static bool first = true;

	conn_process_status = WIFI_FINDING_SSID;
	conn_process_status_tmp = WIFI_FINDING_SSID;
	conn_process_err = WIFI_NO_ERROR;

	if (first){
		conn_timer = System_timer_malloc(atbmwifi_conn_timeout_timer, NULL);
		first = false;
	}
	System_timer_cancel(conn_timer);
	System_timer_start(conn_timer, CONN_TIMEOUT_NOTIFY);
}

//Passive-Call Function, used to update conn status and conn error notify
void atbmwifi_update_conn_process_status(enum WIFI_CONN_STATUS status, enum WIFI_CONN_ERR conn_err)
{
	static u32 last_policy_err_notify = 0;
	static u32 not_found_cnt = 0;
	u32 delta = 0;
	bool can_notify = false;

	if (conn_err == WIFI_NO_ERROR){
		if (conn_process_status_tmp <= conn_process_status){
			conn_process_status = status;
			conn_process_status_tmp = conn_process_status;
		}
		else {
			conn_process_status = status;
		}
		if (status == WIFI_CONNECTED){
			System_timer_cancel(conn_timer);
			conn_ok_time = lmac_Time()>>10;
			atbmwifi_keepalive_preset_check();
		}
	}
	else if (status == conn_process_status){
		if (conn_process_err == WIFI_ENC_POLICY_ERR && conn_err == WIFI_NOT_FOUND){
			conn_process_err = WIFI_ENC_POLICY_ERR;
		}
		else {
			conn_process_err = conn_err;
		}
		if (conn_err == WIFI_ENC_POLICY_ERR){
			delta = lmac_Time() - last_policy_err_notify;
			if (delta > 3000000){
				atbmwifi_event_indicate(0,WIFI_CONNECT_FAIL);
				last_policy_err_notify = lmac_Time();
				can_notify = true;
			}
		}else if (conn_process_err == WIFI_NOT_FOUND){
			not_found_cnt++;
			if (not_found_cnt >= 3){
				not_found_cnt = 0;
				atbmwifi_event_indicate(0,WIFI_CONNECT_FAIL);
				can_notify = true;
			}
		}
		else if (conn_err == WIFI_PWD_ERR){
			atbmwifi_event_indicate(0,WIFI_CONNECT_FAIL);
			can_notify = true;
		}
		else if (conn_err == WIFI_AUTH_ASSOC_TIMEOUT)
		{
			atbmwifi_event_indicate(0,WIFI_CONNECT_FAIL);
			// no host event indication
		}
		if (can_notify){
			atbmwifi_reason_event_indicate(WIFI_CONN_ERR_REASON, status);
		}
	}
}

//Passive-Call Function, used to notify for saving something when exception occurs. 
void atbmwifi_exception_notify(u32 pc, u32 reason)
{
	Console_SetPolling(1);
	iot_printf("CRASH Exception PC: 0x%x\n", pc);
	switch (reason){
		case 0:
			iot_printf("General Exception\n");
			break;
		case 1:
			iot_printf("Hardware WDT Exception\n");
			break;
		case 2:
			iot_printf("Software WDT Exception\n");
			break;
		default:
			iot_printf("Unknown Exception reason type\n");
			break;
	}
	Console_SetPolling(0);
}

//Passive-Call Function [in irq or lmac_timer], used to notify voltage changed status.
void atbmwifi_voltage_detect_normal_notify(bool vol_normal)
{
	Console_SetPolling(1);
	if (vol_normal)
	{
		DBG_Printf("Cipher Normal Voltage.\n");
	}
	else
	{
		DBG_Printf("Cipher Lower Voltage.\n");
	}
	Console_SetPolling(0);
}

//Passive-Call Function, used to config FEM LNA&PA Gpio, based on atbm_wifi_enable_FEM().
void atbmwifi_fem_config(void)
{
	//passive-call function, forbid being called by user positively.
	atbmwifi_config_LNA_PA(GPIO4,GPIO5);
}

//Passive-Call, must not change
void atbmwifi_create_ipv6_linklocal_address(struct netif *netif)
{
#if LWIP_IPV4 && LWIP_IPV6
	netif_create_ip6_linklocal_address(netif, 1);
#endif
}

//Passive-Call, must not change
void atbmwifi_get_ip_info(u32 *ipaddr,u32 *netmask,u32 *gw)
{
#if LWIP_IPV4 && LWIP_IPV6
	*ipaddr = g_wifinetif[0]->ip_addr.u_addr.ip4.addr;
	*netmask = g_wifinetif[0]->netmask.u_addr.ip4.addr;
	*gw = g_wifinetif[0]->gw.u_addr.ip4.addr;
#else
	*ipaddr = g_wifinetif[0]->ip_addr.addr;
	*netmask = g_wifinetif[0]->netmask.addr;
	*gw = g_wifinetif[0]->gw.addr;
#endif
}

//Passive-Call Function, used to do something for ble-block
//notes: Function in IRQ, must not cost too much time or do too much in this function.
void atbmwifi_ble_block_notify(void)
{
	system_reboot();
	return;
}

#ifdef SUPPORT_MATTER
struct netif *atbm_wifi_get_sta_netif()
{
	return g_wifinetif[MATTER_NETIF_IDEX];
}
#endif/*SUPPORT_MATTER*/

