/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "lmac_os.h"
#include "platform.h"
#include "app_AT_cmd.h"
#include "atbm_wifi_driver_api_export.h"
#include "sys_test.h"
#include "wifi_api.h"

#define SYS_MEMORY_WR_CPU_CALC_TEST	0
#define MBEDTLS_SELF_TEST			0

extern void atbm_sleep_show();
extern void CmdLine_StateDump(char *arg);
#if MBEDTLS_SELF_TEST
extern int mbedtls_aes_througput_test();
extern int mbedtls_aes_self_test( int verbose );
extern int mbedtls_sha1_self_test( int verbose );
extern int mbedtls_md5_self_test( int verbose );
#endif
extern void xTaskAllStackShow();
extern int UART_TSPT_NetData_GetLine_Dma(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout);
extern void hal_uart_dma_init(u8 uart_no);
extern void change_cpu_freq(UINT8 cpu_frq);
#if USE_HI_SDIO
extern void HiSdio_Show();
extern void HIF_sdioInit(void);
#endif
extern void PS_Change_BcnWakeupAdapter(bool is_adapter);

#if MBEDTLS_SELF_TEST
FLASH_FUNC void AT_mbedtls_test(char* param)
{
	UN_USED_PARAMS(*param);
#ifdef CONFIG_MBEDTLS_SUPPORT
	mbedtls_aes_througput_test();
	mbedtls_aes_self_test(1);
	mbedtls_sha1_self_test(1);
	mbedtls_md5_self_test(1);
#endif //#ifdef CONFIG_MBEDTLS_SUPPORT
	//sys_test();
	UART_Send_status(0);
	return;
}
#endif

extern PLATFORM_LOCAL    sPlatformLocal;
static int test_type;
static void sleep_test_process(char* param)
{
	u32 test_cnt=0;
	struct atbmwifi_etf_tx_cfg etf_tx_cfg;
	//UN_USED_PARAMS(*param);

	memset(&etf_tx_cfg, 0, sizeof(etf_tx_cfg));
	etf_tx_cfg.channel = 1;
	etf_tx_cfg.rate = 10;

	atbm_wifi_disconnect_call_task();
	
	if(test_type==0){
		iot_printf("***********etf_tx_test**type0***************\n");
		while(1){
			iot_printf("[A]***********etf_tx_rx_test*****test_cnt %d*******\n",test_cnt);
			atbm_wifi_etf_tx_start_call_task(&etf_tx_cfg);
			hal_sleep(500);
			atbm_wifi_etf_tx_stop_call_task();
			atbm_wifi_set_deauth(0);
			atbm_wifi_disconnect_call_task();
			hal_sleep(500);
			test_cnt++;
			atbm_wifi_etf_rx_start_call_task(1,0);		
			hal_sleep(500);
			atbm_wifi_etf_rx_stop_call_task();	
			atbm_wifi_set_deauth(0);
			atbm_wifi_disconnect_call_task();	
			hal_sleep(500);
		}
	}
	else if(test_type==1){
		iot_printf("***********etf_tx_test**type1***************\n");
		while(1){
			iot_printf("[B]***********etf_tx_test*****test_cnt %d*******\n",test_cnt);
			atbm_wifi_etf_tx_start_call_task(&etf_tx_cfg);
			hal_sleep(500);
			atbm_wifi_etf_tx_stop_call_task();
			atbm_wifi_set_deauth(0);
			atbm_wifi_disconnect_call_task();
			hal_sleep(500);
			test_cnt++;
			//atbmwifi_etf_stop_rx();		
			//hal_sleep(500);
		}
	}
	else if(test_type==2){
		iot_printf("***********etf_tx_test**type2***************\n");
		while(1){
			iot_printf("[C]***********etf_rx_test*****test_cnt %d*******\n",test_cnt);
			//atbm_wifi_etf_tx_start_call_task(&etf_tx_cfg);
			//hal_sleep(500);
			//atbm_wifi_etf_tx_stop_call_task();
			//atbm_wifi_set_deauth(0);
			//atbm_wifi_disconnect_call_task();
			//hal_sleep(500);
			test_cnt++;
			atbm_wifi_etf_rx_start_call_task(1,0);		
			hal_sleep(500);
			atbm_wifi_etf_rx_stop_call_task();	
			atbm_wifi_set_deauth(0);
			atbm_wifi_disconnect_call_task();	
			hal_sleep(500);
		}
	}
	else if(test_type==3){
		iot_printf("***********etf_tx_test**type3***************\n");
		while(1){
			iot_printf("[D]***********etf_notx_norx_test*****test_cnt %d*******\n",test_cnt);
			//atbm_wifi_etf_tx_start_call_task(&etf_tx_cfg);
			//hal_sleep(500);
			//atbm_wifi_etf_tx_stop_call_task();
			//atbm_wifi_set_deauth(0);
			//atbm_wifi_disconnect_call_task();
			//hal_sleep(500);
			test_cnt++;
			//atbm_wifi_etf_rx_start_call_task(1,0);		
			hal_sleep(500);
			//atbm_wifi_etf_rx_stop_call_task();	
			//atbm_wifi_set_deauth(0);
			//atbm_wifi_disconnect_call_task();	
			//hal_sleep(500);
		}
	}
	else {
		iot_printf("***********etf_tx_test**type%d****ERROR!!!\n",test_type);
	}
}
FLASH_FUNC void AT_sleep_test(char* param)
{
	UN_USED_PARAMS(*param);
#if 0	
		// disable all interrupt source - PHY,PAC timers, ...
	u32 intMaskBak = HW_READ_REG(SMU_INTR_MASK);
	//iot_printf("AT_sleep_test PWR_GotoLightSleep start\n");
	SYS_PowerSuspend();
	PWR_GotoLightSleep(100000);	
	hal_ps_resume();
	lmac_Wakeup();
	System_timer_PowerResume();
	OS_Ticket_Init();
	
	HW_WRITE_REG(SMU_INTR_MASK, intMaskBak);
	iot_printf("AT_sleep_test done[%d]us\n",sPlatformLocal.RTCSleepTime);

	//iot_printf("AT_sleep_test AtbmGotoSleep\n");
	//test
	AtbmGotoSleep(100000);
	//AtbmGotoSleep(100000);
	//IRQ_RegisterHandler(DEV_INT_NUM_RTC_ALARM,		lmac_RTC);
	//PWR_StartRTC(10000/1000);
#endif //0
	CmdLine_GetSignInteger(&param, &test_type);
	if((test_type>=0)&&(test_type<4)){
		sys_thread_new("powertest", (lwip_thread_fn)sleep_test_process, 0,1024,2);
	}
	return;
}



FLASH_FUNC void AT_sys_exceptinon(char* arg)
{
	uint32	Addr;

	if (CmdLine_GetHex(&arg, &Addr))
	{
		uint32	Data;

		Addr &= (~0x03);
		if (CmdLine_GetHex(&arg, &Data))
		{
			*(uint32 *)Addr = Data;
			DBG_Printf("  [%08x] <= %08x\n", Addr, Data);
			return;
		}
	}
}
void (*test_func)();
FLASH_FUNC void AT_sys_exceptinon2(char* arg)
{
	uint32	Addr=0x1000;
	CmdLine_GetHex(&arg, &Addr);
	
	DBG_Printf("  jump Addr %x\n", Addr);
	test_func = (void *)Addr;
	test_func();	
}
static int test_init = 0;
//AT_rtc_wdt
FLASH_FUNC void AT_rtc_wdt(char* arg)
{
	u8 *testdata=(u8 *)SRAM_ADDRESS;
	int len =4 ;
	
	CmdLine_GetSignInteger(&arg, &len);
	//CmdLine_GetHex(&arg, &start);
	/*
	uint32	start=1;

	if(start==1)
	hal_wdt_rtc_start();
	else if(start==0)
	hal_wdt_rtc_close();
	else
	hal_wdt_rtc_feed();
	*/

	//uart 1 used dma,
	if(test_init==0){
		test_init =1;
		hal_uart_dma_init(1);
	}
	//hal_uart_dma_clear_fifo();
	UART_TSPT_NetData_GetLine_Dma(testdata,len,7000);

}
FLASH_FUNC void sdio_test_thread(void *param){
#if USE_HI_SDIO
	/*SDIO init*/
	HIF_sdioInit();
#endif
	DBG_Printf("sdio_test_thread \n");
	
}
FLASH_FUNC void AT_SDIO_TEST(char *pLine)
{	
	/*SDIO MUX*/
	//SDIO_DAT2
	HW_WRITE_REG_BIT(0x1740000c,3,0,1);
	//SDIO_DAT3
	HW_WRITE_REG_BIT(0x1740000c,19,16,1);
	//SDIO_CMD
	HW_WRITE_REG_BIT(0x17400010,3,0,1);
	//SDIO_CLK
	HW_WRITE_REG_BIT(0x17400010,19,16,1);
	//SDIO_DAT0
	HW_WRITE_REG_BIT(0x17400014,3,0,1);
	//SDIO_DAT1
	HW_WRITE_REG_BIT(0x17400014,19,16,1);

   	sys_thread_new("sdio_thread", sdio_test_thread, pLine,2048,3);

}


void AT_SDIO_Reset(char *pLine)
{
#if USE_HI_SDIO
	SDIO_ForceRst();
#endif
}
#if BLE_HOST_MODE
//#include "transport/ram/ble_hci_ram.h"
void AT_Ble_log_upload(char* arg)
{	int b_Ble_log_upload = 1 ;
	
	CmdLine_GetSignInteger(&arg, &b_Ble_log_upload);
	ble_wifi_config_share->bBleLogUpload = b_Ble_log_upload;
	ble_wifi_config_share->bPtaDbg = b_Ble_log_upload;
	
	ble_wifi_config_share->DbgPut = ble_wifi_config_share->DbgGet = 0;
	//ble_pta_debug_enable
}
#endif
#if SPIN_LOCK_TEST
u32 test_bit_mask;
int test_last_th;
int test_run;
int test_run_mask=0;
int test_all_cnt=0;
DTCM_ZI u32 test_cnt[8];
struct hal_spin_lock_s testspin;
static u32 tick1,tick2;

void iot_test_thread(void *param){
	uint32 test_th = (uint32)param;
	int time;
	int timecnt=0;
	
	test_run=1;
	tick1 = hal_get_os_ms_time();
	
	Console_SetPolling(1);
	test_run_mask |=   BIT(test_th);
	while(test_run){
		time=(rand()%10+1);
		//iot_printf("SleepTime(%d ms)\n",time);
	
		hal_sleep(time/2);
		hal_sys_spin_lock(&testspin);
		test_cnt[test_th]++;
		test_all_cnt++;
		test_bit_mask |= BIT(test_th);
		test_bit_mask &= ~BIT(7-test_th);		
		test_last_th = test_th;
		test_bit_mask &= ~(0xf<<8);
		test_bit_mask |= test_th<<8;
		test_bit_mask &= ~(0xffff<<16);
		test_bit_mask |= test_all_cnt<<16;
		tick2 = hal_get_os_ms_time();
		hal_sleep(time/4);
		
		if(test_last_th!=test_th){
			iot_printf("test err!\n");
			//iot_printf("th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
		}
		if(test_all_cnt!=(test_cnt[0]+test_cnt[1]+test_cnt[2]+test_cnt[3]
								+test_cnt[4]+test_cnt[5]+test_cnt[6]+test_cnt[7])){
			iot_printf("test err2!\n");
			//iot_printf("th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
		}
								
		if((test_bit_mask& BIT(test_th))==0){
			iot_printf("test err3!\n");
			//iot_printf("th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
		}
					
		if((test_bit_mask& BIT(7-test_th))){
			iot_printf("test err4!\n");
			iot_printf("th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
		}
		if((test_bit_mask>>16)!=(test_all_cnt&0xffff)){
			iot_printf("test err5! %x %x\n",(test_bit_mask>>16),test_all_cnt);
			iot_printf("th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
		}

		if(tick2-tick1 > 1000){
			iot_printf("%d.th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",timecnt,test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
			tick1 = hal_get_os_ms_time();
			timecnt++;
		}
		hal_sys_spin_unlock(&testspin);
		
		if(timecnt>30)
			test_run=0;
	}
	
	iot_printf("===>end::th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",test_th,test_cnt[test_th],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
					
	test_run_mask &= ~BIT(test_th);
	if(test_run_mask==0){
		iot_printf("===hal_sys_spin_lock_free %x\n",testspin.xSemaphore);
		hal_sys_spin_lock_free(&testspin);
	}
	
}


FLASH_FUNC void AT_IOT_TEST(char *pLine)
{
	hal_sys_spin_lock_init(&testspin);
	test_bit_mask=0;
	test_all_cnt=0;
	bzero(test_cnt,sizeof(test_cnt));

	
	sys_thread_new("ioth1", iot_test_thread, 0,1024,3);
	sys_thread_new("ioth2", iot_test_thread, 1,1024,2);
	sys_thread_new("ioth3", iot_test_thread, 2,1024,4);
	sys_thread_new("ioth4", iot_test_thread, 3,1024,3);
	sys_thread_new("ioth5", iot_test_thread, 4,1024,2);
	sys_thread_new("ioth6", iot_test_thread, 5,1024,7);
	sys_thread_new("ioth7", iot_test_thread, 6,1024,3);
	//hal_sys_spin_lock_free(&testspin);
}
FLASH_FUNC void AT_IOT_Show(char *pLine)
{
	for(int i=0;i<8;i++){
		iot_printf(":th[%d]%d,mask %x,last %d | spincnt %d,wait %d\n",i,test_cnt[i],test_bit_mask,test_last_th,testspin.spin_cnt,testspin.wait_spin_cnt);
	}
}


#endif  //SPIN_LOCK_TEST

#if SYS_MEMORY_WR_CPU_CALC_TEST
static hal_bh_t Task_Test1_bh;
static hal_bh_t Task_Test2_bh;
static bool b_test_start =0;
static u32  test_start_time =0;
NO_FLASH_OS_FUNC void iot_test_thread2(void *param){
	int loop = 0;
	while (1) {	
		hal_pend_semaphore(&Task_Test2_bh.sem, HAL_SUSPEND);
		hal_raise_bh(&Task_Test1_bh);
		if(loop++ > 10000)
			break;
    }	
	hal_sleep(100);
	iot_printf("AT_TASK_TEST1 time %d\n",(s32)lmac_Time()-(s32)test_start_time);
	hal_sleep(100);
}
NO_FLASH_OS_FUNC void iot_test_thread1(void *param){
	int loop = 0;
	while (1) {	
		hal_pend_semaphore(&Task_Test1_bh.sem, HAL_SUSPEND);
		hal_raise_bh(&Task_Test2_bh);
		if(loop++ > 10000)
			break;
    }
	iot_printf("AT_TASK_TEST time %d\n",(s32)lmac_Time()-(s32)test_start_time);
	hal_sleep(100);
}
//
///task switch test
//
FLASH_FUNC void AT_TASK_TEST(char *pLine)
{
	iot_printf("AT_TASK_TEST start\n");
	Task_Test2_bh.th.fn		= iot_test_thread2;
	Task_Test2_bh.th.name 	= "lmac";
	Task_Test2_bh.th.stack_size = CONFIG_LMAC_STK_SIZE; 
	Task_Test2_bh.th.arg		= &Task_Test2_bh;
	Task_Test2_bh.th.prio 	= CONFIG_LMAC_THREAD_PRIORITY;
	Task_Test2_bh.th.task 	= NULL;
	Task_Test2_bh.th.ptos 	= NULL; 

	if(hal_create_bh(&Task_Test2_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"Task_Test2_bh fail\n");
		return; 
	}
	Task_Test1_bh.th.fn		= iot_test_thread1;
	Task_Test1_bh.th.name 	= "lmac";
	Task_Test1_bh.th.stack_size = CONFIG_LMAC_STK_SIZE; 
	Task_Test1_bh.th.arg		= &Task_Test1_bh;
	Task_Test1_bh.th.prio 	= CONFIG_LMAC_THREAD_PRIORITY;
	Task_Test1_bh.th.task 	= NULL;
	Task_Test1_bh.th.ptos 	= NULL; 

	if(hal_create_bh(&Task_Test1_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"Task_Test1_bh fail\n");
		return; 
	}
	test_start_time = lmac_Time();
	hal_raise_bh(&Task_Test1_bh);
}
#endif

//打开自动跟踪beacon 退避功能用于减少功耗
//AT+SLEEP_ADAPTER 1
FLASH_FUNC void AT_SleepAdapter(char *pLine)
{	int tmpdata;
	//UN_USED_PARAMS(*param);
	
	CmdLine_GetSignInteger(&pLine, &tmpdata);
	PS_Change_BcnWakeupAdapter(tmpdata);
}

//用于测试AT+SLEEP_ADAPTER 1 与AT+SLEEP_ADAPTER 0 对于休眠时间的影响
//10s时间交替测试并打印结果 
static hal_bh_t Task_Test1_bh;
static bool Task_Test1_bh_start=0;

static void iot_test_thread(void* param)
{
	u32 total_wakeuptime = 0,i;
	double deg;

	iot_printf("iot_test_thread++\n");
	while (Task_Test1_bh_start) {
	//
	///AT+SLEEP_ADAPTER 1
	//
		PS_Change_BcnWakeupAdapter(1);
		hal_sleep(10000);
		Console_SetPolling(1);
		hal_system_set_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
		iot_printf("\n\nWakeupAdapter===>\n");
		for (i = 0;i < MAX_SLEEP_DBG_CNT;i++) {
			total_wakeuptime += sleep_dbg.sleep_wakeup_time[i];
		}
		deg = (double)total_wakeuptime / (double)((sleep_dbg.sleep_time_us + total_wakeuptime) / 100);
		iot_printf(" sleep_time_us    :	%d  wakeup_us :%d =%.2f%%\n", sleep_dbg.sleep_time_us, total_wakeuptime, deg);
		iot_printf(" sleep_time_tick  :	%d\n", sleep_dbg.sleep_time_tick);
		iot_printf(" beacon_loss_cnt  :	%d\n", sleep_dbg.beacon_loss_cnt);
		iot_printf(" tim_unicast_cnt  :	%d\n", sleep_dbg.tim_unicast_cnt);
		iot_printf(" unicast_loss_cnt  :	%d\n", sleep_dbg.unicast_loss_cnt);
		iot_printf(" tim_multicase_cnt  :	%d\n", sleep_dbg.tim_multicase_cnt);
		iot_printf(" multicast_loss_cnt  :	%d\n", sleep_dbg.multicast_loss_cnt);
		iot_printf(" beacon_listen_intvl  :	%d\n", iot_boot_volatile_sect.wifi_param.beacon_listen_intvl);
		iot_printf(" sleep_time_cnt  :	%d\n\n", sleep_dbg.sleep_time_cnt);

		memset(&sleep_dbg, 0, sizeof(sleep_dbg));
		total_wakeuptime =0;
		//memset(&sleep_dump, 0, sizeof(sleep_dump));
		hal_system_clear_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
		PS_Change_BcnWakeupAdapter(0);
		hal_sleep(10000);

	
	//
	///AT+SLEEP_ADAPTER 0 
	//
		hal_system_set_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);		
		iot_printf("\n\nWakeupNoAdapter===>\n");
		for (i = 0;i < MAX_SLEEP_DBG_CNT;i++) {
			total_wakeuptime += sleep_dbg.sleep_wakeup_time[i];
		}
		deg = (double)total_wakeuptime / (double)((sleep_dbg.sleep_time_us + total_wakeuptime) / 100);
		iot_printf(" sleep_time_us    :	%d  wakeup_us :%d =%.2f%%\n", sleep_dbg.sleep_time_us, total_wakeuptime, deg);
		iot_printf(" sleep_time_tick  :	%d\n", sleep_dbg.sleep_time_tick);
		iot_printf(" beacon_loss_cnt  :	%d\n", sleep_dbg.beacon_loss_cnt);
		iot_printf(" tim_unicast_cnt  :	%d\n", sleep_dbg.tim_unicast_cnt);
		iot_printf(" unicast_loss_cnt  :	%d\n", sleep_dbg.unicast_loss_cnt);
		iot_printf(" tim_multicase_cnt  :	%d\n", sleep_dbg.tim_multicase_cnt);
		iot_printf(" multicast_loss_cnt  :	%d\n", sleep_dbg.multicast_loss_cnt);
		iot_printf(" beacon_listen_intvl  :	%d\n", iot_boot_volatile_sect.wifi_param.beacon_listen_intvl);
		iot_printf(" sleep_time_cnt  :	%d\n\n\n", sleep_dbg.sleep_time_cnt);

		memset(&sleep_dbg, 0, sizeof(sleep_dbg));
		total_wakeuptime =0;
		//memset(&sleep_dump, 0, sizeof(sleep_dump));
		hal_system_clear_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
	}
	iot_printf("iot_test_thread--\n");

}
//用于测试AT+SLEEP_ADAPTER 1 与AT+SLEEP_ADAPTER 0 对于休眠时间的影响
//AT+SLEEP_ATEST 1
FLASH_FUNC void AT_SleepAdapterTest(char *pLine)
{	int tmpdata;
	//UN_USED_PARAMS(*param);
	
	CmdLine_GetSignInteger(&pLine, &tmpdata);
	if(tmpdata && !Task_Test1_bh_start){
		//start test
		Task_Test1_bh.th.fn		= iot_test_thread;
		Task_Test1_bh.th.name 	= "lmac";
		Task_Test1_bh.th.stack_size = CONFIG_LMAC_STK_SIZE; 
		Task_Test1_bh.th.arg		= &Task_Test1_bh;
		Task_Test1_bh.th.prio 	= CONFIG_LMAC_THREAD_PRIORITY;
		Task_Test1_bh.th.task 	= NULL;
		Task_Test1_bh.th.ptos 	= NULL; 

		if(hal_create_bh(&Task_Test1_bh) != HAL_SUCCESS){
			wifi_printk(WIFI_OS,"Task_Test1_bh fail\n");
			return; 
		}
		hal_raise_bh(&Task_Test1_bh);
		Task_Test1_bh_start = 1;
	}
	else {
		//stop test
		Task_Test1_bh_start =0;
	}
}

#if CONFIG_APSTA_NAPT

bool atbm_napt_add(u16 port,u8 ip);
void atbm_napt_show();
//AT+ADD_NAP_IP 5001 200
/*
how to run iperf -s
1. sta1 connect to napt_AP ,ip is 192.168.43.200, run <AT+iperfs>
2.napt_STA connect to intelnet AP ,ip is 192.168.1.100
3. run napt_AP AT cmd:
<AT+ADD_NAP_IP 5001 200> 200 is the ip for sta1
atbm_napt_add 5001 :200 success
TCP new_port 15001 | tcp 192.168.1.100:15001 >> 192.168.43.200:5001
udp new_port 15002 | udp 192.168.1.100:15002 >> 192.168.43.200:5001
3. run windows cmd, cmd may run map ip
iperf -c 192.168.1.100 -p 15001 -i 1
*/
FLASH_FUNC void AT_ADD_NAP_IP(char *pLine)
{	
	int porttmp=0;
	int iptmp=0;
	//ip is the ipadd for STA connect to  napt_AP 
	//  if sta ip is 192.168.43.111,iptmp=111
	//  if sta ip is x.x.x.100,iptmp=100
	//UN_USED_PARAMS(*param);
	
	CmdLine_GetInteger(&pLine, &porttmp);
	CmdLine_GetInteger(&pLine, &iptmp);
	if(porttmp&&iptmp ){
		DBG_Printf("atbm_napt_add %d :%d success\n",porttmp,iptmp);
		atbm_napt_add(porttmp,iptmp);
	}
	else { 
		DBG_Printf("AT_ADD_NAP_IP error!!\n");
	}
	atbm_napt_show();
}
#endif  //#if CONFIG_APSTA_NAPT

void AT_task_dump(char *pLine)
{
	hal_TaskSuspendAll();
	xTaskAllStackShow();
	hal_TaskResumeAll();

}
void AT_wifi_dump(char *pLine)
{
	hal_TaskSuspendAll();
	CmdLine_StateDump(NULL);
	hal_TaskResumeAll();
}
#include "ti.h"

#if SYS_MEMORY_WR_CPU_CALC_TEST
NOCACHE_NOFLASH_FUNC void memory_test_rd(u32 test_addr)
{
	u32 istate =0;
	int loop;
	int regdata;
	int time_start,time_end;
	//----CPU SRAM
	istate = OS_DisableFiqIrq();
	time_start = APB_READ_TIME();
	loop = 100000;
	while(loop--){
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
		regdata = HW_READ_REG(test_addr);
	}
	time_end = APB_READ_TIME();
	iot_printf("CPU RD(%x) RUN %d\n",test_addr,(time_end-time_start));	
	OS_RestoreFiqIrq(istate);

}


NOCACHE_NOFLASH_FUNC void memory_test_wr(u32 test_addr)
{
	u32 istate =0;
	int loop;
	int regdata=0;
	int time_start,time_end;
	//----CPU SRAM
	istate = OS_DisableFiqIrq();
	time_start = APB_READ_TIME();
	loop = 100000;
	while(loop--){
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);
		HW_WRITE_REG(test_addr,regdata);	
		
	}
	time_end = APB_READ_TIME();
	iot_printf("CPU WR(%x) RUN %d\n",test_addr,(time_end-time_start));	
	OS_RestoreFiqIrq(istate);

}
NOCACHE_NOFLASH_FUNC  __attribute__((used,no_execit)) void memory_test_wrd(u32 test_addr)
{
	u32 istate =0;
	int loop;
	int regdata;
	int time_start,time_end;
	//----CPU SRAM
	istate = OS_DisableFiqIrq();
	time_start = APB_READ_TIME();
	loop = 100000;
	while(loop--){
		regdata = HW_READ_REG(test_addr);		
		HW_WRITE_REG(test_addr,regdata);
		regdata = HW_READ_REG(test_addr+4);
		HW_WRITE_REG(test_addr+4,regdata);
		regdata = HW_READ_REG(test_addr+8);
		HW_WRITE_REG(test_addr+8,regdata);
		regdata = HW_READ_REG(test_addr+0xc);
		HW_WRITE_REG(test_addr+0xc,regdata);
		regdata = HW_READ_REG(test_addr+0x10);
		HW_WRITE_REG(test_addr+0x10,regdata);
		regdata = HW_READ_REG(test_addr);
		HW_WRITE_REG(test_addr,regdata);
		regdata = HW_READ_REG(test_addr+4);
		HW_WRITE_REG(test_addr+4,regdata);
		regdata = HW_READ_REG(test_addr+8);
		HW_WRITE_REG(test_addr+8,regdata);
		regdata = HW_READ_REG(test_addr+0xc);
		HW_WRITE_REG(test_addr+0xc,regdata);
		regdata = HW_READ_REG(test_addr+0x10);
		HW_WRITE_REG(test_addr+0x10,regdata);
		regdata = HW_READ_REG(test_addr);
		HW_WRITE_REG(test_addr,regdata);
		regdata = HW_READ_REG(test_addr+4);
		HW_WRITE_REG(test_addr+4,regdata);
		regdata = HW_READ_REG(test_addr+8);
		HW_WRITE_REG(test_addr+8,regdata);
		regdata = HW_READ_REG(test_addr+0xc);
		HW_WRITE_REG(test_addr+0xc,regdata);
		regdata = HW_READ_REG(test_addr+0x10);
		HW_WRITE_REG(test_addr+0x10,regdata);
		regdata = HW_READ_REG(test_addr);
		HW_WRITE_REG(test_addr,regdata);
	}
	time_end = APB_READ_TIME();
	iot_printf("CPU WRD(%x) RUN %d\n",test_addr,(time_end-time_start));	
	OS_RestoreFiqIrq(istate);

}
#endif

//打开关闭CPU standy 功能
//AT+CPU_STANDBY 1
extern bool g_cpustandby;
void AT_CPU_standby(char* arg)
{
	s32 bstandby=1;
	
	CmdLine_GetSignInteger(&arg, &bstandby);
	iot_printf("CPU standby %d\n",bstandby);
	g_cpustandby = !!bstandby;
	//CmdLine_GetHex(&arg, &start);
	
}

#if SYS_MEMORY_WR_CPU_CALC_TEST
#define ciL    (sizeof(uint32))         /* chars in limb  */
#define biL    (ciL << 3)               /* bits  in limb  */
#define MULADDC_INIT                    \
{                                       \
uint64 r;                           \
uint64 r0, r1;

#define MULADDC_CORE                    \
	r = *(s++) * (uint64)b;          \
	r0 = (uint32)r;                   \
	r1 = (uint32)(r >> biL);         \
	r0 += c;  r1 += (r0 < c);          \
	r0 += *d; r1 += (r0 < *d);          \
	c = r1; *(d++) = r0;

#define MULADDC_STOP                    \
}

__attribute__ ((optimize("O3"))) NOCACHE_NOFLASH_FUNC void test_funcs(int i, uint32* s, uint32* d, uint32 b)
{

	uint32 c = 0, t = 0;

	for (; i >= 16; i -= 16) {
		MULADDC_INIT
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_CORE   MULADDC_CORE
		MULADDC_STOP
	}

	do {
		*d += c; c = (*d < c); d++;
	} while (c != 0);

}

__attribute__ ((optimize("O3"))) NOCACHE_NOFLASH_FUNC void test_cpu_calc(void)
{
	unsigned int start, end;
	int j = 0;
	uint32 S[256] = {100};
	uint32 D[256] = {100};

	start = hal_time_get();
	for (j = 0; j < 10000; j++)
	{
		S[0] = 100;
		D[0] = 100;
		test_funcs(256, &S, &D, 10);
	}

	end = hal_time_get();
	iot_printf("cpu time:%d\n\n", (end - start));
	start = hal_time_get();
	for (j = 0; j < 20000; j++)
	{
		S[0] = 100;
		D[0] = 100;
		test_funcs(256, &S, &D, 10);

	}
	end = hal_time_get();
	iot_printf("cpu time:%d\n\n", (end - start));

}

#include "apb.h"
NOCACHE_NOFLASH_FUNC void AT_cpu_memory_flash_test(char *pLine)
{
	u32 istate =0;
	volatile int loop;
	int regdata=0;
	int time_start,time_end;

	Console_SetPolling(1);
	test_cpu_calc();
	//os_wdt_disable();
	// //----CPU
	// iot_printf("CPU_FRQ_TO_160MHZ\n");
	// change_cpu_freq(CPU_FRQ_TO_160MHZ);	
	memory_test_rd(0x800000);
	memory_test_wr(0x800000);
	memory_test_wrd(0x800000);
	//----CPU SRAM
	memory_test_rd(SRAM_ADDRESS);
	memory_test_wr(SRAM_ADDRESS);
		
	// iot_printf("CPU_FRQ_TO_320MHZ\n");
	// change_cpu_freq(CPU_FRQ_TO_320MHZ);	
	// memory_test_rd(0x800000);
	// memory_test_wr(0x800000);
	// memory_test_wrd(0x800000);
	// //----CPU SRAM
	// memory_test_rd(SRAM_ADDRESS);
	// memory_test_wr(SRAM_ADDRESS);
	///----CPU SRAM2
	//memory_test_rd(0x9400000);
	//memory_test_wr(0x9400000);
	
	///----CPU SRAM2
	memory_test_rd(SM2_BASE_ADDR);
	memory_test_wr(SM2_BASE_ADDR);
	
		
	///----CPU PIT
	memory_test_rd(TM_CNTR_US);
	memory_test_wr(TM_CNTR_US);
	
	///----CPU PIT
	memory_test_rd(TM_CNTR_US);
	memory_test_rd(PAC_REGS);
	memory_test_rd(PHY_RDT_BASE_ADDR);
	memory_test_rd(PAC_RXC_REGS);	
	
	
	//----flash
	istate = OS_DisableFiqIrq();
	time_start = APB_READ_TIME();
	loop = 100000;
	while(loop--){
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
		regdata = HW_READ_REG(FLASH_BASE);
	}
	time_end = APB_READ_TIME();
	iot_printf("CPU FLASH RUN %d [%x]\n",(time_end-time_start),regdata);	
	OS_RestoreFiqIrq(istate);

	AT_TASK_TEST(0);
	//os_wdt_enable();

	
}
#endif

extern u8 g_dcxo_clk_time;
FLASH_FUNC void AT_DCXOTime(char *pLine)
{	u32 tmpdata;
	//UN_USED_PARAMS(*param);
	
	CmdLine_GetHex(&pLine, &tmpdata);
	if(tmpdata > 0xf0){
		iot_printf("dcxo time = %x too big drop\n",tmpdata);
		return;
	}
	g_dcxo_clk_time = tmpdata;
	iot_printf("dcxo time = %x\n",g_dcxo_clk_time);

}

struct cli_cmd_struct ATCommands_Test[] =
{
#if MBEDTLS_SELF_TEST
	{.cmd ="AT+MBED_TEST",				.fn = AT_mbedtls_test, 			.next = (void*)0},
#endif
	{.cmd ="AT+SYS_EXCEPTION",			.fn = AT_sys_exceptinon, 		.next = (void*)0},
	{.cmd ="AT+SYS_EXCEPTION2",			.fn = AT_sys_exceptinon2, 		.next = (void*)0},
#if SYS_MEMORY_WR_CPU_CALC_TEST
	{.cmd ="AT+CPU_TEST",				.fn = AT_cpu_memory_flash_test, 			.next = (void*)0},	
#endif
	{.cmd ="AT+CPU_STANDBY",			.fn = AT_CPU_standby, 			.next = (void*)0},	
	{.cmd ="AT+SLEEP_TEST",				.fn = AT_sleep_test, 			.next = (void*)0},
	{.cmd ="AT+SDIO_TEST",				.fn = AT_SDIO_TEST,				.next= (void*)0},
	{.cmd ="AT+SDIO_RESET",				.fn = AT_SDIO_Reset,		.next= (void*)0},
#if BLE_HOST_MODE
	{.cmd ="AT+BLELOG",					.fn = AT_Ble_log_upload,		.next= (void*)0},	
#endif //BLE_HOST_MODE
	{.cmd ="AT+SLEEP_ATEST",				.fn = AT_SleepAdapterTest,			.next = (void*)0},
	//
	{.cmd ="AT+SLEEP_ADAPTER",				.fn = AT_SleepAdapter,			.next = (void*)0},
	{.cmd ="AT+taskDump", 				.fn = AT_task_dump, 		.next = (void*)0},
	{.cmd ="AT+WifiDump", 				.fn = AT_wifi_dump, 		.next = (void*)0},
	{.cmd ="AT+RTCWDT", 					.fn = AT_rtc_wdt, 		.next = (void*)0},
#if CONFIG_APSTA_NAPT
	{.cmd ="AT+ADD_NAP_IP",				.fn = AT_ADD_NAP_IP, 		.next = (void*)0},
#endif  //#if CONFIG_APSTA_NAPT
#if SPIN_LOCK_TEST
	{.cmd ="AT+IOT_TEST",				.fn = AT_IOT_TEST, 			.next= (void*)0},
	{.cmd ="AT+IOT_SHOW",				.fn = AT_IOT_Show,			.next= (void*)0},
#endif  //#if SPIN_LOCK_TEST
	{.cmd ="AT+DCXO_TIME",				.fn = AT_DCXOTime,			.next= (void*)0},

};

FLASH_FUNC void ATCmd_init_test(void)
{
	cli_add_cmds(ATCommands_Test,sizeof(ATCommands_Test)/sizeof(ATCommands_Test[0]));
	return;
}

