/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/


#include "app_AT_cmd.h"
#include "cmd_line.h"
#include "atbm_wifi_driver_api_export.h"
#include "gpio.h"
#include "debug.h"
#if USE_HI_SDIO
#include "hi_sdio.h"
#endif  //USE_HI_SDIO

extern FLASH_FUNC void AT_WifiStatus(char *Args);
extern 	char* sntp_get_real_time(time_t t);
int DCXOCodeWrite(uint8 data);
void Updata_efuse_or_manual_dcxo_value(uint8 data);
uint32 sntp_get_current_timestamp();
void PHY_RF_TPC_Cal();
//void PHY_Initial_Ppa_Table();
 extern  void xTaskAllStackShow();
uint8 DCXOCodeRead(void);
extern void Console_SetPolling(int Polling);
extern void PWR_GotoDeepSleep(uint32 SleepTime);
extern int PS_Change_PsLevel(u8 level);
extern void atbm_sleep_show();
extern void PWR_LightSleep_RTCWakeup(u32 enable);
extern void PWR_LightSleep_DisFlashLP(u32 disable);
extern void CmdLine_StateDump(char *arg);
extern void atbm_wifi_deep_sleep_cfg(enum deepsleep_wakeup_mode mode, bool wakeup_low_level);
void PHY_RF_Update_TX_Power(u8 rate_index, s8 power_db, bool is_40m, bool is_5G);
extern s8 PHY_RF_Get_TX_Power(u8 rate_index, bool is_40m, bool is_5G);
extern PUBLIC void PWR_RTC_TestMode_Set(bool enable, u8 mode);
extern NO_FLASH_PS_FUNC void PWR_RTC_Data_Save();
extern void PWR_RTC_Data_Info_Show();
extern PUBLIC void PWR_RTC_TestMode_Show();
#if ( configUSE_TICKLESS_IDLE != 0 )
extern char *pcTaskGetTaskNameByHandle( u32 TaskHandle);
#endif
extern NORELOC   void CmdLine_SuspendSleepTimeout(void);
extern void bt_pta_wifi_set_state(bool wifi_active);
extern void ITCM PTA_Init(void);
extern NOCACHE_NOFLASH_FUNC void hal_wdt_rtc_feed_internal();
extern NOCACHE_NOFLASH_FUNC void hal_wdt_rtc_start_internal();
extern NO_FLASH_PS_FUNC void AtbmGotoSleep(uint32 u32miniSleepTime,uint8 wakeuptask/*lmac=1,hmac=2*/);
extern void PS_Change_BcnWakeupAdapter(bool is_adapter);

#if ENABLE_WDT
typedef void (*TIMER_CALLBACK)(void * CallRef);
typedef struct lmac_TIMER_S lmac_TIMER;
struct lmac_TIMER_S
{
    lmac_TIMER *      pNext;     /* Must be the first field */
    lmac_TIMER *      pLast;
    uint32          TimeAtTimeout;
    TIMER_CALLBACK  Callback;
    void *          CallRef;
};

extern PUBLIC void SEC_TEXT_L0_FUNC lmac_StartTimer(lmac_TIMER *pTimer, int Interval);
extern FLASH_FUNC PUBLIC void   lmac_InitTimer(lmac_TIMER *pTimer, TIMER_CALLBACK pCallback, void * CallRef);
extern PUBLIC bool SEC_TEXT_L0_FUNC lmac_CancelTimer(lmac_TIMER *pTimer);
#endif


FLASH_FUNC void AT_reboot(char *Args)
{
	UN_USED_PARAMS(*Args);
	system_reboot();
}


/*显示memory 分配情况，如果需要更详细的，请打开宏DEBUG_MALLOC_LIST and DEBUG_MALLOC*/
FLASH_FUNC void AT_MemoryStatus(char *Args)
{
	UN_USED_PARAMS(*Args);
	sys_heapShow(MEM_HEAP);
	sys_heapShow(MEM_SRAM);
	sys_heapShow(MEM_PSRAM);
}





/**
  *****************************************************************************
  * @Name   : 系统状态任务,cpu 占用率,
  * 第一次是初始化结果是不对的,第二次开始正常
  *  
  *****************************************************************************
**/
#define TASK_STATE_SHOW_NUM 20
DTCM2_ZI uint32 g_taskRunTimeCounter[TASK_STATE_SHOW_NUM];
DTCM2_ZI uint32 g_taskAvoidSlep[TASK_STATE_SHOW_NUM];
DTCM2_ZI uint16 g_taskRunTimeTaskidMap[TASK_STATE_SHOW_NUM];//save xTaskNumber who save RunTimeCounte in g_taskRunTimeCounter[i] 
DTCM2_ZI uint32 g_taskTotalRunTime=0;
FLASH_FUNC void rtos_state_task(int print)
{
	//EventBits_t EventStateValue;
	#if ( configUSE_TRACE_FACILITY == 1 )
	char *tmp;
	const char task_state[] = {'r','R','B','S','D'};  
    volatile UBaseType_t uxArraySize, x,i,taskRunTimeTaskid;
    uint32_t ulTotalRunTime,ulStatsAsPercentage;
	TaskStatus_t *pxTaskStatusArray;

	Console_SetPolling(1);
	uxArraySize = uxTaskGetNumberOfTasks();  //获取任务总数
	pxTaskStatusArray = (TaskStatus_t *)kmalloc(uxArraySize * sizeof(TaskStatus_t));
	if (pxTaskStatusArray != NULL)
	{
		uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, &ulTotalRunTime );  //获取任务状态信息
		#if ( configGENERATE_RUN_TIME_STATS == 1 )
		if(print){
			iot_printf("taskstate:   r-run  R-ready  B-suspend  S-standy  D-delete %d,%d,%d\r\n",portGET_RUN_TIME_COUNTER_VALUE(),ulTotalRunTime,g_taskTotalRunTime);
			iot_printf("Name		State  ID      Pri  stack   CPU		SleepCancel\r\n");
		}
		else {
			g_taskTotalRunTime = 0;
		}
		if ( (s32)((s32)ulTotalRunTime - (s32)g_taskTotalRunTime) > 0 )
		{
			tmp = kmalloc(128);
			if (tmp != NULL)
			{
				//格式化输出每个任务状态信息
				if(print)
				{
					for ( x = 0; x < uxArraySize; x++ )
					{
						//if(pxTaskStatusArray[x].xTaskNumber >= TASK_STATE_SHOW_NUM)
						//	continue;
						taskRunTimeTaskid = TASK_STATE_SHOW_NUM;
						for ( i = 0; i < uxArraySize; i++ ){
							if(pxTaskStatusArray[x].xTaskNumber == g_taskRunTimeTaskidMap[i]){
								taskRunTimeTaskid = i;
							}
						}
						if(taskRunTimeTaskid == TASK_STATE_SHOW_NUM)
							ulStatsAsPercentage =(uint64_t)(pxTaskStatusArray[ x ].ulRunTimeCounter - 0)*100 / (ulTotalRunTime - g_taskTotalRunTime);  //计算任务运行时间与总运行时间百分比
						else 
							ulStatsAsPercentage =(uint64_t)(pxTaskStatusArray[ x ].ulRunTimeCounter - g_taskRunTimeCounter[taskRunTimeTaskid])*100 / (ulTotalRunTime - g_taskTotalRunTime);  //计算任务运行时间与总运行时间百分比
						
						
						if ( ulStatsAsPercentage > 0UL )
						{
							sprintf(tmp, "%12s%6c%6d%8d%8d    %d%%		%d", pxTaskStatusArray[x].pcTaskName,\
							                                          task_state[pxTaskStatusArray[x].eCurrentState],\
							                                          pxTaskStatusArray[x].xTaskNumber,\
							                                          pxTaskStatusArray[x].uxCurrentPriority,\
							                                          pxTaskStatusArray[x].usStackHighWaterMark,\
							                                          ulStatsAsPercentage,
							                                          pxTaskStatusArray[x].ulAvoidSleepCounter-g_taskAvoidSlep[taskRunTimeTaskid]);
						}
						else  //任务运行时间不足总时间的1%
						{
							sprintf(tmp, "%12s%6c%6d%8d%8d    t<1%%	%d",pxTaskStatusArray[x].pcTaskName,\
							                                          task_state[pxTaskStatusArray[x].eCurrentState],\
							                                          pxTaskStatusArray[x].xTaskNumber,\
							                                          pxTaskStatusArray[x].uxCurrentPriority,\
							                                          pxTaskStatusArray[x].usStackHighWaterMark,
							                                          pxTaskStatusArray[x].ulAvoidSleepCounter-g_taskAvoidSlep[taskRunTimeTaskid]);
						}
						iot_printf("%s\r\n", tmp);
					}
				}

				if(uxArraySize > TASK_STATE_SHOW_NUM)
					uxArraySize = TASK_STATE_SHOW_NUM;
				
				for ( x = 0; x < TASK_STATE_SHOW_NUM; x++ )
				{
					//if(pxTaskStatusArray[x].xTaskNumber >= TASK_STATE_SHOW_NUM)
					//	continue;
					if(x < uxArraySize){
						g_taskRunTimeCounter[x] 	= pxTaskStatusArray[x].ulRunTimeCounter;
						g_taskRunTimeTaskidMap[x]	= pxTaskStatusArray[x].xTaskNumber;
						g_taskAvoidSlep[x]			= pxTaskStatusArray[x].ulAvoidSleepCounter;
					}
					else {
						g_taskRunTimeCounter[x] 	= 0;
						g_taskAvoidSlep[x]			= 0;
						g_taskRunTimeTaskidMap[x]	= -1;
					}
				}
				g_taskTotalRunTime = ulTotalRunTime;
				
			}
			kfree(tmp);
		} 
		#endif
	}
	kfree(pxTaskStatusArray);
	Console_SetPolling(0);
	// RTOS_RunTimeStop();
	#endif
}

/*
#define OS_IRQ_CHECK 		BIT(0)
#define OS_SEMP_CHECK 		BIT(1)
#define OS_SLEEP_CHECK 		BIT(2)
#define OS_ERROR_CHECK 		BIT(3)
#define OS_TASKSWITCH_CHECK BIT(4)
*/
/*打开cpu 占用率等debug 信息*/
FLASH_FUNC void AT_SetDbgMask(char *Args)
{
	CmdLine_GetHex(&Args, &os_debug_mask);
	/*
	iot_printf("InpItemPut %d\n",Hif_Internal.InpItemPut);
	iot_printf("InpItemhmacPut %d\n",Hif_Internal.InpItemhmacPut);
	iot_printf("InpItemGet %d\n",Hif_Internal.InpItemGet);
	iot_printf("OutItemPut %d\n",Hif_Internal.OutItemPut);
	iot_printf("OutItemHmacGet %d\n",Hif_Internal.OutItemHmacGet);
	iot_printf("OutItemGet %d\n",Hif_Internal.OutItemGet);
	iot_printf("num_pending %d num_queued %d\n",g_hw_prv.tx_queue[2].num_pending,g_hw_prv.tx_queue[2].num_queued);
	*/
}
#if 0
void AT_TOP(char *Args)
{	
	char *RunTimeInfo;	
	TickType_t tTickNow;
	int ch;

	RunTimeInfo = kmalloc(1024);
	if(RunTimeInfo == NULL)
	{
		iot_printf(" @@malloc buffer return error !!\r\n");
		return -1;		
	}		
	memset(RunTimeInfo,0,1024);
#if 0
	while((ch = strstr(Args, "hp")) != EOF) {
		switch(ch){
		case 'h':
			iot_printf("DESCRIPTION :\r\n");
			iot_printf("\ttop -h\t: help information\r\n");
			iot_printf("\ttop -p\t: Shows the performance of all tasks from the last time you entered this command (top -p) until now\r\n");
			iot_printf("\ttop \t: Shows the performance of all tasks during the period from RTOS startup until now\r\n");
			iot_printf("\r\nNOTE: \r\n");
			iot_printf("\t%% Time :\r\n");
			iot_printf("\t       Shows the amount of time each task has spent in the Running state (how much CPU time each task has consumed).\r\n");
			iot_printf("\tAbs Time :\r\n");
			iot_printf("\t      The corresponding unit is about 38us (1024/27 us) \r\n");
			return 0;
		case 'p' :
			tTickNow = xTaskGetTickCount();			
			vTaskGetRunTimePeriodStats(RunTimeInfo); 
			iot_printf(" SYSTEM TICK : %u h -%2u min - %2u sec - %3u ms\r\n", \
					(unsigned int)  (tTickNow / (1000 *3600) ),
					(unsigned int)  (tTickNow % (1000 *3600) / (60 * 1000)),
					(unsigned int)  (tTickNow % (1000 *3600) %  (60 * 1000) / 1000),
					(unsigned int)  (tTickNow % 1000) );
			iot_printf("Task\t\t ID\t\t  Cost Time\t\t%% Time\r\n");
			iot_printf("****************************************************************\r\n");
			iot_printf("%s\r\n",RunTimeInfo);
			free(RunTimeInfo);
			return 0;
		default:
			iot_printf("Invalid parameter %c\r\n", ch);
			return -1;
		}
	}
#endif
	vTaskGetRunTimeStats(RunTimeInfo); 
	iot_printf("Task\t\t ID\t\t  Abs Time\t\t%% Time\r\n");
	iot_printf("****************************************************************\r\n");
	iot_printf("%s\r\n",RunTimeInfo);

	free(RunTimeInfo);

}
void AT_PS(char *Args)
{	
	char *RunTimeInfo;	
	TickType_t tTickNow;
	int ch;

	RunTimeInfo = kmalloc(1024);
	if(RunTimeInfo == NULL)
	{
		iot_printf(" @@malloc buffer return error !!\r\n");
		return -1;		
	}		
	memset(RunTimeInfo,0,1024);
	vTaskList(RunTimeInfo);
	iot_printf("Task\t\tState\tPority\t  Stack\tID\r\n");
	iot_printf("****************************************************************\r\n");
	iot_printf("%s\r\n",RunTimeInfo);
}
#endif

void cpu_status(){
	//AT_TOP(NULL);
	rtos_state_task(1);
}
void AT_DMA(char *pLine)
{
   	//sys_thread_new("dma_thread", dma_thread, pLine,1024,CONFIG_LMAC_THREAD_PRIORITY);
   	sys_thread_new("cpu_status", cpu_status, pLine,1024,CONFIG_HMAC_THREAD_PRIORITY);
	//dma_thread(NULL);

}

//#endif
FLASH_FUNC void AT_OSTaskShow(char *Args)
{	
	//iot_printf("g_taskTotalRunTime %d\n",g_taskTotalRunTime);  
	rtos_state_task(0);
	hal_sleep(1000);
	rtos_state_task(1);
}

FLASH_FUNC void AT_StandbySleep(char *pLine)
{	
   //sleep infinit or timeout 
   UN_USED_PARAMS(*pLine);
   u8 enable=1;
   atbm_wifi_set_ps_mode_call_task(enable);
}

FLASH_FUNC void AT_StandbyWakeup(char *pLine){	
  //wakeup form standby sleep state
	UN_USED_PARAMS(*pLine);
	u8 enable=0;
	atbm_wifi_set_ps_mode_call_task(enable);
	UART_Send_status(0);
}



FLASH_FUNC void AT_LightSleep(char *pLine)
{	
   //sleep infinit or timeout 
	uint32 enable;
	//str = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &enable);
	enable = !!enable;

	iot_printf("AT_LightSleep:%d\n", enable);
	if(enable){
		hal_set_sleep_mode(HAL_LIGHT_SLEEP);
	}
	else {
		hal_set_sleep_mode(HAL_NO_SLEEP);
	}
	atbmwifi_flash_param_wificonfig_change_force();	
	
	UART_Send_status(0);
}

extern bool RTCTimeTest0;
extern u32 RTC_DATA_BAK[2][4];
extern void NO_FLASH_PS_FUNC PWR_StartRTC(uint32 sleep_time_us/*us*/);
FLASH_FUNC void AT_CheckRtcUS(char *pLine)
{
	uint32 us;
	uint32 cnt;
	uint32 ms;
	uint32 mode;

	CmdLine_GetInteger(&pLine, &us);
	CmdLine_GetInteger(&pLine, &cnt);
	CmdLine_GetInteger(&pLine, &mode);
	HW_WRITE_REG_BIT(0x16100110, 11, 0, 0xfff);
	ms = us/3000 + 1;
	iot_printf("AT_CheckRtcUS:%u us.\n", us);
	memset(&RTC_DATA_BAK, 0, sizeof(RTC_DATA_BAK));
	PWR_RTC_TestMode_Set(true,mode);
	while (cnt--){
		RTCTimeTest0 = true;
		PWR_StartRTC(us);
		while (RTCTimeTest0){
			hal_sleep(ms);
		}
	}
	PWR_RTC_TestMode_Set(false,mode);
	iot_printf("[MIN] pit=%9u,rtc=%9u,delta_ppm=%9u ppm\n", RTC_DATA_BAK[0][0], RTC_DATA_BAK[0][2], RTC_DATA_BAK[0][3]);
	iot_printf("[MAX] pit=%9u,rtc=%9u,delta_ppm=%9u ppm\n", RTC_DATA_BAK[1][0], RTC_DATA_BAK[1][2], RTC_DATA_BAK[1][3]);
	UART_Send_status(0);
}

FLASH_FUNC void AT_CheckRtcS(char *pLine)
{
#if 0
	extern uint32 save_rtc_cnt;
	uint32 ss;
	uint32 mode;

	CmdLine_GetInteger(&pLine, &ss);
	CmdLine_GetInteger(&pLine, &mode);

	if (ss >= 110){
		iot_printf("rtc_S_test %u S too big < 110.\n", ss);
		UART_Send_status(-1);
		return;
	}

	atbm_wifi_disconnect_call_task();
	HW_WRITE_REG_BIT(0x16100110, 11, 0, 0xfff);
	Console_SetPolling(1);
	iot_printf("AT_CheckRtcS:%u S.\n", ss);
	save_rtc_cnt = 0;
	PWR_RTC_TestMode_Set(true,mode);
	RTCTimeTest0 = true;
	PWR_StartRTC(ss*1000*1000);
	while (ss--){
		PWR_RTC_Data_Save();
		hal_sleep(1000);
	}
	while (RTCTimeTest0){
		hal_sleep(100);
	}
	PWR_RTC_Data_Info_Show();
	Console_SetPolling(0);
	PWR_RTC_TestMode_Set(false,mode);
	UART_Send_status(0);
#else
	UART_Send_status(HAL_ERR_NOT_PRESENT);
#endif
}

FLASH_FUNC void AT_RtcTestModeSet(char *pLine)
{
	uint32 test_mode_en;
	uint32 mode;

	CmdLine_GetInteger(&pLine, &test_mode_en);
	CmdLine_GetInteger(&pLine, &mode);
	PWR_RTC_TestMode_Set(test_mode_en, mode);
	UART_Send_status(0);
}

FLASH_FUNC void AT_RtcTestModeShow(char *pLine)
{
	PWR_RTC_TestMode_Show();
	UART_Send_status(0);
}

extern u32 g_16101084TmpREG;
extern u32 g_16101148TmpREG;
void AT_Sleep_debug(char *pLine)
{
	int i,j;
	u8 low_level=0;
	u8 gpio_pull=0;
	u8 gpio_input=0;
	u8 internal_id=0;
	u32 total_wakeuptime=0;
	u32 wakeupIO=0;
	u32 check_bit=0;
	double deg;
	/*
	WIFI_HMAC_WAKEUP=0,
	WIFI_LMAC_WAKEUP,
	WIFI_DTIM_WAKEUP,
	LWIP_WAKEUP,
	APP_TASK_WAKEUP,
	GPIO_WAKEUP,
	*/
	Console_SetPolling(1);

	iot_printf("lmacEvent%x LmacPowrBusy %x,SysPowBusy %x\n",atbmwifi_is_taskbusy(),atbmwifi_is_powerbusy(),hal_system_get_powerbusy());
	for(i=0;i<MAX_SLEEP_DBG_CNT;i++){
		if(WIFI_HMAC_WAKEUP == i){
			iot_printf("hmac :");
		}
		else if(WIFI_LMAC_WAKEUP == i){
			iot_printf("lmac :");
		}
		else if(WIFI_DTIM_WAKEUP == i){
			iot_printf("dtim:");
		}
		else if(LWIP_WAKEUP == i){
			iot_printf("lwip:");
		}
		else if(APP_TASK_WAKEUP == i){
			iot_printf("app :");
		}
		else if(GPIO_WAKEUP == i){
			iot_printf("gpio:");
		}
		else if(ATCMD_WAKEUP == i){
			iot_printf("atcmd:");
		}
		else if(BLE_WAKEUP == i){
			iot_printf("ble :");
		}
		iot_printf("[%d] wakeupcnt :   %d\n", i, sleep_dbg.sleep_wakeup_cnt[i]);
		iot_printf("     [%d] wakeuptime:	%d\n",i,sleep_dbg.sleep_wakeup_time[i]);	
		iot_printf("     [%d] wakeupfunc:   0x%x\n",i,sleep_dbg.sleep_wakeup_func[i]);	
		if (APP_TASK_WAKEUP == i){
			atbmwifi_task_wake_time_show();
		}
		total_wakeuptime+= sleep_dbg.sleep_wakeup_time[i];
	}
	if(sleep_dbg.last_wakeup_task_name != NULL){
		iot_printf("wakeup_task_name:	%s\n",sleep_dbg.last_wakeup_task_name);	
	}
	iot_printf(" last_wakeup_action:	%d\n",sleep_dbg.last_wakeup_action);
	deg = (double)total_wakeuptime/(double)((sleep_dbg.sleep_time_us+total_wakeuptime)/100);
	iot_printf(" sleep_time_us    :	%d  wakeup_us :%d =%.2f%%\n",sleep_dbg.sleep_time_us,total_wakeuptime,deg);	
	iot_printf(" PWR  : ((%d*110)+(%d*2000*9000)+(%d*600*21000)+(%d*41700))/(%d+%d)=%duA\n",
			sleep_dbg.sleep_time_us,sleep_dbg.sleep_time_cnt,sleep_dbg.sleep_time_cnt,total_wakeuptime-(sleep_dbg.sleep_time_cnt*600),sleep_dbg.sleep_time_us,total_wakeuptime,
			((sleep_dbg.sleep_time_us/10*11)+(sleep_dbg.sleep_time_cnt*2000*90)+(sleep_dbg.sleep_time_cnt*600*210) +(total_wakeuptime-(sleep_dbg.sleep_time_cnt*400))*417)/((sleep_dbg.sleep_time_us+total_wakeuptime)/100));	
	iot_printf(" sleep_time_tick  :	%d\n",sleep_dbg.sleep_time_tick);	
	iot_printf(" beacon_loss_cnt  :	%d\n",sleep_dbg.beacon_loss_cnt);
	iot_printf(" beacon_rx_cnt    :	%d\n",sleep_dbg.beacon_rx_cnt);
	iot_printf(" tim_unicast_cnt  :	%d\n",sleep_dbg.tim_unicast_cnt);
	iot_printf(" unicast_loss_cnt  :	%d\n",sleep_dbg.unicast_loss_cnt);
	iot_printf(" tim_multicase_cnt  :	%d\n",sleep_dbg.tim_multicase_cnt); 
	iot_printf(" multicast_loss_cnt  :	%d\n",sleep_dbg.multicast_loss_cnt);
	iot_printf(" beacon_listen_intvl  :	%d\n",iot_boot_volatile_sect.wifi_param.beacon_listen_intvl);	
	iot_printf(" sleep_time_cnt  :	%d\n",sleep_dbg.sleep_time_cnt);
	iot_printf(" sleep_mode  	:	%d\n",hal_get_sleep_mode());
	iot_printf("SleepSet WakeupIO:\n");
	for (i=0; i<31; i++){
		if (i < 16){
			wakeupIO = g_16101084TmpREG;//WKIO_bak
			check_bit = i;
		}
		else {
			wakeupIO = g_16101148TmpREG;//WKIO_bak
			check_bit = i - 16;
		}
		if (wakeupIO & BIT(check_bit)){
			internal_id = gpio_wkup_id2internal_id(i);
			if (internal_id != GPIO_WKID_INVALID){
				low_level = (wakeupIO & BIT(check_bit+16))?1:0;
				gpio_input = get_gpio_dir_value(internal_id)?0:1;
				gpio_pull = get_gpio_pull_value(internal_id);
				iot_printf("WKID:%d InterID:%d LowLevel:%d Input:%d Pull:%d value %d ",
					i,internal_id,low_level,gpio_input,gpio_pull,gpio_input_value(internal_id));
				if(gpio_input_value(internal_id) == !low_level){
					iot_printf("wakeup\n");
				}
				else {
					iot_printf("sleep\n");
				}
			}
		}
	}
	iot_printf("---\n\n");
	Console_SetPolling(1);
	hal_sleep(1);
	Console_SetPolling(0);
	Console_SetPolling(1);
	iot_printf("Deauth count: %d\n", sleep_dbg.deauth_count);
	iot_printf("All recv beacon threshold count:\n");
	iot_printf("[<1ms]: %d, [<1.3ms]: %d, [<1.8ms]: %d, [<2.5ms]:%d, [<5ms]: %d, [<10ms]: %d, [>=10ms]: %d\n",
		sleep_dbg.recv_beacon_threshold_all[0],sleep_dbg.recv_beacon_threshold_all[1],
		sleep_dbg.recv_beacon_threshold_all[2],sleep_dbg.recv_beacon_threshold_all[3],
		sleep_dbg.recv_beacon_threshold_all[4],sleep_dbg.recv_beacon_threshold_all[5],
		sleep_dbg.recv_beacon_threshold_all[6]);
	iot_printf("New4 recv beacon threshold count:\n");
	for (i=0;i<MAX_BEACON_SET_COUNT;i++){
		iot_printf("[<1ms]: %d, [<1.3ms]: %d, [<1.8ms]: %d, [<2.5ms]:%d, [<5ms]: %d, [<10ms]: %d, [>=10ms]: %d\n",
			sleep_dbg.recv_beacon_threshold[i][0],sleep_dbg.recv_beacon_threshold[i][1],
			sleep_dbg.recv_beacon_threshold[i][2],sleep_dbg.recv_beacon_threshold[i][3],
			sleep_dbg.recv_beacon_threshold[i][4],sleep_dbg.recv_beacon_threshold[i][5],
			sleep_dbg.recv_beacon_threshold[i][6]);
	}
	iot_printf("Prevent Sleep:\n");
	iot_printf("cond1-cond11:[%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u]\n", 
		sleep_dbg.lightsleep_prevent_condition1,
		sleep_dbg.lightsleep_prevent_condition2,
		sleep_dbg.lightsleep_prevent_condition3,
		sleep_dbg.lightsleep_prevent_condition4,
		sleep_dbg.lightsleep_prevent_condition5,
		sleep_dbg.lightsleep_prevent_condition6,
		sleep_dbg.lightsleep_prevent_condition7,
		sleep_dbg.lightsleep_prevent_condition8,
		sleep_dbg.lightsleep_prevent_condition9,
		sleep_dbg.lightsleep_prevent_condition10,
		sleep_dbg.lightsleep_prevent_condition11);
	iot_printf("cond_event[%u:%u,%x,%x,%x]\n", 
		sleep_dbg.lightsleep_prevent_condition5_event1,
		sleep_dbg.lightsleep_prevent_condition5_event2,
		sleep_dbg.lightsleep_prevent_condition7_event,
		sleep_dbg.lightsleep_prevent_condition8_event,
		sleep_dbg.lightsleep_prevent_condition9_event);
	for (i=0;(i<LIGHTSLEEP_PREVENT_COND10_EVT_MAX)&&(i<sleep_dbg.lightsleep_prevent_condition10);i++)
	{
		if (sleep_dbg.lightsleep_prevent_condition10_event_idx[i] == 1)
		{
			DBG_Printf("evt10[%u,%x,%s]\n", 
				sleep_dbg.lightsleep_prevent_condition10_event_idx[i],
				sleep_dbg.lightsleep_prevent_condition10_event[i],
				pcTaskGetTaskNameByHandle(sleep_dbg.lightsleep_prevent_condition10_event[i]));
		}
		else
		{
			DBG_Printf("evt10[%u,%x]\n", 
				sleep_dbg.lightsleep_prevent_condition10_event_idx[i],
				sleep_dbg.lightsleep_prevent_condition10_event[i]);
		}
	}
#if CONFIG_DEBUG_PS_DUMP
	iot_printf("\nsleepdump:%d:\n",sleep_dbg.sleep_time_cnt&MAX_SLEEP_DUMP_MASK);
	//i=sleep_dump.startsleep_cnt;
	for (j=0;(j<MAX_SLEEP_DUMP_COUNT) && (sleep_dump.startsleep_cnt<=sleep_dbg.sleep_time_cnt);j++,sleep_dump.startsleep_cnt++){
		i = sleep_dump.startsleep_cnt & MAX_SLEEP_DUMP_MASK;
		iot_printf("[%d]%d>%d:%d|%d-%x\n",
			i,
			(int)(((s16)sleep_dump.time[i] - (s16)sleep_dump.starttime)<<2),
			sleep_dump.sleep_time_tick[i]*8, sleep_dump.wakeup_time_tick[i]*8,
			sleep_dump.last_wakeup_action[i], sleep_dump.callfunc[i]
			);
	}

	memset(&sleep_dump,0,sizeof(sleep_dump));
	sleep_dump.starttime = hal_get_os_ms_time()>>2;
	sleep_dump.startsleep_cnt = sleep_dbg.sleep_time_cnt;
#endif  //#if CONFIG_DEBUG_PS_DUMP
#if CONFIG_DEBUG_BCN_DUMP
	if (atbm_wifi_is_connect_ok())
	{
		iot_printf("\nBCN_Info[%u]:\n",sleep_bcn_dump.BeaconRxRunCount);
		for (i=0;(i<MAX_SLEEP_BCN_DUMP_COUNT)&&(i<sleep_bcn_dump.BeaconRxRunCount);i++)
		{
			iot_printf("REp[%u:%u],slp[%u,%u],dtm[%u,%u,%u],bcn[%u:%u,%d,%d|%d,%d,%d,%d],rx%u,flg[%d:%d:%d],dly%u\n",
				sleep_bcn_dump.BcnRxExpectTime[i]%(10*1024*1024),sleep_bcn_dump.BcnNextIdleTime[i],
				sleep_bcn_dump.BcnSleepExpectTime[i],sleep_bcn_dump.BcnSleepRealTime[i],
				sleep_bcn_dump.BcnRxDtimTime[i]%(10*1024*1024),sleep_bcn_dump.start_rx_time[i]*16,sleep_bcn_dump.close_rx_time[i]*16,
				sleep_bcn_dump.beaconlost[i],sleep_bcn_dump.BcnSeqNum[i],sleep_bcn_dump.BcnStampOffset[i],(int)sleep_bcn_dump.delta[i]*8,
				(int)sleep_bcn_dump.ps_debug_rx_bcn_swdelay_time[i]*32,//软件dtim 定时器收beacon耗时
				(int)sleep_bcn_dump.ps_debug_rx_bcn_rxstartHwtime[i]*32,//软件觉得应该收到beacon的时间和真正收到beacon的延时
				(int)sleep_bcn_dump.ps_debug_rx_bcn_swdelay_time3[i]*32,//软件收到beacon中断时间
				(int)sleep_bcn_dump.ps_debug_rx_bcn_sw_time[i]*32,//软件收到beacon处理时间
				sleep_bcn_dump.rx_frame_cnt[i],
				(int)sleep_bcn_dump.Wkflag[i].isBcnHwclose,(int)sleep_bcn_dump.Wkflag[i].isBcnbufMul,(int)sleep_bcn_dump.Wkflag[i].isBcnbufUnicast,
				sleep_bcn_dump.BcnRxDelayNextTime[i]
				);
		} 
	}
	memset(&sleep_bcn_dump,0,sizeof(sleep_bcn_dump));
#endif  //#if CONFIG_DEBUG_BCN_DUMP

	Console_SetPolling(0);
}
void AT_Sleep_debug_clear(char *pLine)
{
	memset(&sleep_dbg,0,sizeof(sleep_dbg));
	DBG_SET_SLEEP_CLEAR();
	CmdLine_SuspendSleepTimeout();
}
//AT+SLEEP_DBG_AUTO 180 :单位秒
//自动测试AT cmd 用于测试一段时间内休眠情况与丢beacon情况
void AT_Sleep_debug_auto(char *pLine)
{
    uint32 low=30;
	CmdLine_GetInteger(&pLine, &low);
	memset(&sleep_dbg,0,sizeof(sleep_dbg));
	DBG_SET_SLEEP_CLEAR();
	iot_printf("SLEEP_DBG%d\n",low);
	//clear uart busy flags
	CmdLine_SuspendSleepTimeout();
	//sleep ,start test
	hal_sleep(low*1000);
	//set uart busy flags
	CmdLine_DelayPowerSave();
	//print test result
	AT_Sleep_debug(NULL);
}
//AT+WAKEUP_GPIO 4 0 //gpio4 high level wakeup
FLASH_FUNC void AT_LightSleepWakeupGpio(char *pLine)
{	
   //sleep infinit or timeout 
	uint32 custom_pin;
    uint32 low;
	//str = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &custom_pin);
	CmdLine_GetInteger(&pLine, &low);
	
	iot_printf("light sleep gpio_wakeup_set:custom_pin %d low %d\n", custom_pin,low);
	#if (USE_HI_SDIO==0)
	#if DEMO_WAKEUP_CONTROL
	if (custom_pin == 1){
		iot_printf("IO1 has been used by demo_wakeupBT!!! please try other pin IO.\n");
		UART_Send_status(-1);
		return;
	}
	#endif
	#endif
	hal_ps_gpio_wakeup_clear();
	if(hal_ps_gpio_wakeup_set(custom_pin,!!low)<0){
		UART_Send_status(-1);
		return;
	}	
	
	UART_Send_status(0);
}
//AT+WAKEUP_RTC 0 //un-used RTC wakeup 
//AT+WAKEUP_RTC 1 //used RTC wakeup
FLASH_FUNC void AT_LightSleepWakeupRTC(char *pLine)
{	
   //sleep infinit or timeout 
	uint32 enable;
	
	CmdLine_GetInteger(&pLine, &enable);
	
	if((enable!=0)&&(enable!=1)){
		UART_Send_status(-1);
		return;
	}
	if(hal_ps_gpio_wakeup_get()==0){
		iot_printf("please set lightsleep wakeup gpio first\n");
		UART_Send_status(-1);
		return;
	}
	
	iot_printf("\n\n<<<light sleep rtc_wakeup_set: %d, we will disconnect wifi auto>>>\n\n", enable);
	//atbm_wifi_disconnect_call_task();
	PWR_LightSleep_RTCWakeup(enable);
	UART_Send_status(0);
}

//AT+DIS_FLASH_LP 1 //un-used flash ps
//AT+DIS_FLASH_LP 0 //used flash ps
FLASH_FUNC void AT_LightSleepFlashLP(char *pLine)
{
	uint32 disable;

	CmdLine_GetHex(&pLine, &disable);

	if((disable!=0)&&(disable!=1)){
		UART_Send_status(-1);
		return;
	}

	PWR_LightSleep_DisFlashLP(disable);
	UART_Send_status(0);
}


FLASH_FUNC void AT_ModemSleep(char *pLine)
{	
   //sleep infinit or timeout 
	uint32 enable;
	//str = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &enable);
	enable = !!enable;

	iot_printf("AT_ModemSleep:%d\n", enable);
	if(enable){
		hal_set_sleep_mode(HAL_MODEM_SLEEP);
	}
	else {
		hal_set_sleep_mode(HAL_NO_SLEEP);
	}
	atbmwifi_flash_param_wificonfig_change_force();	

	//atbm_wifi_set_ps_mode_call_task(enable);
	
	UART_Send_status(0);
}

/*AT+DEEP_SLEEP 1~4294967 second*/
FLASH_FUNC void AT_DeepSleep(char *pLine)
{
	uint32 second;/*second*/

	CmdLine_GetInteger(&pLine, &second);
	PWR_GotoDeepSleep(second*1000);
}

//mode:enum deepsleep_wakeup_mode mode:0-DEEP_SLEEP0;1-DEEP_SLEEP1;2-DEEP_SLEEP2
FLASH_FUNC void AT_DeepSleepCfg(char *pLine)
{
	uint32 mode;
	uint32 low_level;

	CmdLine_GetInteger(&pLine, &mode);
	CmdLine_GetInteger(&pLine, &low_level);
	atbm_wifi_deep_sleep_cfg(mode, !!low_level);
}

FLASH_FUNC void AT_LongSleep(char *pLine)
{
	uint32 second;/*second*/
	CmdLine_GetInteger(&pLine, &second);

	if (atbm_wifi_is_connect_ok()){
		iot_printf("disconnect wifi\n");
		atbm_wifi_disconnect();
	}
	if ((atbm_wifi_get_32k_config() == CRYSTAL_32K_CFG_EXTERNAL) || (atbm_wifi_get_32k_config() == CRYSTAL_32K_CFG_INSIDE))
	{
		iot_printf("Start LongSleep\n");
		atbm_wifi_goto_long_sleep(second*1000);
		iot_printf("Stop LongSleeep\n");
	}else
	{
		iot_printf("not support long sleep\n");
	}
}

/*
level 0 :max throughput 
level 1 :max ps time
*/
FLASH_FUNC void AT_WifiSleepLevel(char *pLine)
{
	uint32 level;/*second*/
	//str = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &level);
	
	if(level > 1){	
		UART_Send_status(1);
		return;
	}
	PS_Change_PsLevel(level);
	UART_Send_status(0);
}

/*Copy backed flash boot params to boot params section */	
FLASH_FUNC void AT_RestoreFactory(char *Args)
{	
	UN_USED_PARAMS(*Args);
   //set params to default value.  
   int ret = 0;
   ret = atbmwifi_flash_param_config_restore();
   
   UART_Send_status(ret);
}

/*保存相关参数到flash中*/
FLASH_FUNC void AT_SaveFlash(char *Args)
{
	UN_USED_PARAMS(*Args);
	UART_Send_status(HAL_ERR_NOT_PRESENT);
	//
}
 void _enable_interrupt_info (unsigned int source)
{
  unsigned int hart_id = read_csr(NDS_MHARTID);
  volatile unsigned int *current_ptr = (volatile unsigned int *)(NDS_PLIC_BASE +
                                                                 PLIC_ENABLE_OFFSET +
                                                                 (hart_id << PLIC_ENABLE_SHIFT_PER_TARGET) +
                                                                 ((source >> 5) << 2));
  unsigned int current = *current_ptr;
//  current = current | (1 << (source & 0x1F));
  DBG_Printf("cpu INTEN:0x%x check source bit:%d\n", current, source);
  //*current_ptr = current;
}

FLASH_FUNC void print_gpio_info()
{
    unsigned int IntMask;
    atcgpio100_reg_p dev = (atcgpio100_reg_p)CPE_GPIO_BASE;
    DBG_Printf("GPIO[0:31] info\n"); 
    DBG_Printf("din:0x%x\n", dev->din);
    DBG_Printf("dout:0x%x\n", dev->dout);
    DBG_Printf("dir0:0x%x\n", dev->dir0);
    DBG_Printf("dir1:0x%x\n", dev->dir1);

    DBG_Printf("IntrEn:0x%x\n", dev->IntrEn);
    DBG_Printf("IntrSt:0x%x\n", dev->IntrSt);
    DBG_Printf("IntrMode0:0x%x\n", dev->IntrMode0);
    DBG_Printf("IntrMode1:0x%x\n", dev->IntrMode1);
    DBG_Printf("IntrMode2:0x%x\n", dev->IntrMode2);
    DBG_Printf("IntrMode3:0x%x\n", dev->IntrMode3);


    DBG_Printf("G2din:0x%x\n", dev->G2din);
    DBG_Printf("G2dout:0x%x\n", dev->G2dout);
    DBG_Printf("G2dir0:0x%x\n", dev->G2dir0);
    DBG_Printf("G2dir1:0x%x\n", dev->G2dir1);

    DBG_Printf("IntrG2En:0x%x\n", dev->G2IntrEn);
    DBG_Printf("IntrG2St:0x%x\n", dev->G2IntrSt);
    DBG_Printf("IntrMode4:0x%x\n", dev->IntrMode4);
    DBG_Printf("IntrMode5:0x%x\n", dev->IntrMode5);    
    IntMask = HW_READ_REG(APB_SMU_REGS+0x8);
    DBG_Printf("HW IntMask:0x%x BIT23 mask GPIO\n", IntMask);
}

FLASH_FUNC int gpio_get_pin_func(int pin)
{

	if(pin > GPIO_CHANNEL_MAX){
		return HAL_FAILURE;
	}
	u32 regaddr;
    u8 pull_value;
    u8 func;
    regaddr = 0x17400000+(pin/2)*4+4;
	if(pin >= 38)
	{
		regaddr = 0x17400140+((pin-38)/2)*4;
	}
	if(pin&1){		
       func = HW_READ_REG_BIT(regaddr,19,16);
       pull_value = HW_READ_REG_BIT(regaddr,28,27);
	}
	else {		
       func = HW_READ_REG_BIT(regaddr,3,0);
        pull_value = HW_READ_REG_BIT(regaddr,12,11);
	}
    //DBG_Printf("Gpio pin:%d func:%d pull_value:%d\n",pin, func, pull_value);
	return HAL_SUCCESS;
}

//AT+GET_GPIO_INFO PIN xx
FLASH_FUNC void AT_GetGPIOInfo(char *pLine)
{	
	
	char strTmp[64] = {0};
    uint8 gpio_pin;
    uint32 tmpdata = 0;
    uint8 gpio_pull;
    
    char *str = NULL;
    if (!memcmp("PIN",pLine,strlen("PIN")))
    {   
        str = CmdLine_GetToken(&pLine);
        if(str !=NULL)
        {
            CmdLine_GetInteger(&pLine, &tmpdata);
        }
        gpio_pin  = (uint8)tmpdata;           
    }else
    {
        return;
    }      
    print_gpio_info();
    gpio_get_pin_func(gpio_pin);   
    _enable_interrupt_info (IRQ_GPIO_VECTOR);
   
}

FLASH_FUNC void AT_GetVer(char *Args)
{	
	UN_USED_PARAMS(*Args);
	char strTmp[64] = {0};	

	CmdLine_GetPlatformVar(strTmp, sizeof(strTmp));
	UART_SendString("%s", strTmp);
#ifdef CONFIG_SHENGTENG
	UART_Send_status(0);
#endif
}


FLASH_FUNC void AT_GetSdkVer(char *Args)
{	
	UN_USED_PARAMS(*Args);
	char strTmp[64] = {0};	

	sprintf(strTmp, "SDK_VER:%s,TIME:%s %s\n", IOT_SDK_VER, __DATE__, __TIME__);
	UART_SendString("%s", strTmp);
#ifdef CONFIG_SHENGTENG
	UART_Send_status(0);
#endif
}

extern const char SYS_SwTitle[];
extern const u16 FLASH_REAL_SIZE;
FLASH_FUNC void AT_GetSysStatus(char *Args)
{	
	UN_USED_PARAMS(*Args);
	
	UART_SendString("\n\n%s\n",SYS_SwTitle);
	UART_SendString("atbm_iot SDK version %s\n",IOT_SDK_VER);
	UART_SendString("flash map size %dMbyte\n",FLASH_REAL_SIZE);	
	UART_SendString("OS	: freeRTOS\n");
	UART_SendString("wifi	: 11AX 1X1 20M\n");
    AT_WifiStatus(NULL);
	UART_SendString("\ncpu	: %dhz\n",(inw(0x16100010)&0x1)?"160M":"320M");
	UART_SendString("memory total: %d byte\n",sys_mem_total_size_get());
	UART_SendString("memory free: %d byte\n",hal_sys_mem_free_size_get());
	UART_SendString("TCPIP	: LWIP\n");
	UART_SendString("lwip config: lwipopts.h\n");
}

/*
use this AT cmd must ,get sntp  one time

*/
FLASH_FUNC void AT_GetSysTime(char *Args)
{	
    uint32 time = hal_get_current_real_time();
	if(sntp_get_current_timestamp()){
		UART_SendString("+ok=date:%s\n", sntp_get_real_time(time));
	}
	else {
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		UART_SendString("you may need \"AT+SNTP_GET\" first\n", sntp_get_real_time(time));
	}
}

FLASH_FUNC void AT_Help(char *Args)
{	
	UN_USED_PARAMS(*Args);
	char strTmp[64] = {0};	

	CmdLine_GetPlatformVar(strTmp, sizeof(strTmp));
	UART_SendString("%s\n", strTmp);
}

FLASH_FUNC void AT_Set_Transmit_Power(char *Args)
{
	int i = 0;
	u32 rate_idx = 0;
	u32 band_40m = 0;
	u32 band_5G = 0;
	s32 power_db = 0;
	s8 power_db_old = 0;
	int rateIdxMax = 33;

	CmdLine_GetSignInteger(&Args, (int*)&rate_idx);
#if LIMIT_POWER_CONTROL
	if((rate_idx != 0xff) && ((rate_idx != 0xfe)) && (rate_idx > 12))
	{
		DBG_Printf(
			"Invalid rate index %d, refer:\n"
			"0->1M/2M/5.5M/11M\n"
			"1->6M/MCS0/SU-MCS0\n"
			"2->9M/12M/MCS1/SU-MCS1\n"
			"3->18M/MCS2/SU-MCS2\n"
			"4->24M/MCS3/SU-MCS3\n"
			"5->36M/MCS4/SU-MCS4\n"
			"6->48M/MCS5/SU-MCS5\n"
			"7->54M/MCS6/SU-MCS6\n"
			"8->MCS7/SU-MCS7\n"
			"9->MCS8 SU\n"
			"10->MCS9 SU\n"
			"11->MCS10 SU\n"
			"12->MCS11 SU\n"
			"254->ALL get current power\n"
			"255->ALL change step power\n");
		UART_Send_status(1);
		return;
	}
#else
	if((rate_idx != 0xff) && ((rate_idx != 0xfe)) && (rate_idx > rateIdxMax))
	{
		DBG_Printf(
			"Invalid rate index, refer:\n"
			"0->1M/2M\n"		
			"1->5.5M/11M\n"		
			"2->6M/MCS0/MCS32\n"		
			"3->9M\n"
			"4->12M/MCS1\n"
			"5->18M/MCS2\n"
			"6->24M/MCS3\n"
			"7->36M/MCS4\n"
			"8->48M/MCS5\n"
			"9->54M/MCS6\n"
			"10->MCS7\n"
			"11->VHT MCS0\n"
			"12->VHT MCS1\n"
			"13->VHT MCS2\n"
			"14->VHT MCS3\n"
			"15->VHT MCS4\n"
			"16->VHT MCS5\n"
			"17->VHT MCS6\n"
			"18->VHT MCS7\n"
			"19->VHT MCS8\n"
			"20->VHT MCS9\n"
			"21->SU MCS0\n"
			"22->SU MCS1\n"
			"23->SU MCS2\n"
			"24->SU MCS3\n"
			"25->SU MCS4\n"
			"26->SU MCS5\n"
			"27->SU MCS6\n"
			"28->SU MCS7\n"
			"29->SU MCS8\n"
			"30->SU MCS9\n"
			"31->SU MCS10\n"
			"32->SU MCS11\n"
			"32->SU MCS11\n"
			"33->MCS0 ER_SU H-106-tone\n"
			"255->ALL change delta power\n");
		UART_Send_status(1);
		return;
	}
#endif

	CmdLine_GetSignInteger(&Args, &power_db);
#if LIMIT_POWER_CONTROL
	if ((power_db < -5) || (power_db > 5))
	{
		DBG_Printf("Invalid tx power step %d refer[-5:5]\n", power_db);
		UART_Send_status(1);
		return;
	}
#else
	if ((power_db < -20) || (power_db > 30))
	{
		DBG_Printf("Invalid tx power %d refer[-20:30]\n", power_db);
		UART_Send_status(1);
		return;
	}
#endif

	CmdLine_GetSignInteger(&Args,(int *) &band_40m);
	CmdLine_GetSignInteger(&Args,(int *) &band_5G);

	if (rate_idx == 0xff)
	{
#if LIMIT_POWER_CONTROL
		for (i=0;i<=12;i++)
		{
			PHY_RF_Update_TX_Power(i, power_db, !!band_40m, !!band_5G);
			UART_SendString("txpwr changed bw_40m %d rate_idx %u step [%d].\n", !!band_40m, i, power_db);
		}
#else
		for (i=0;i<=rateIdxMax;i++)
		{
			power_db_old = PHY_RF_Get_TX_Power(i, !!band_40m, !!band_5G);
			PHY_RF_Update_TX_Power(i, power_db, !!band_40m, !!band_5G);
			UART_SendString("txpwr changed %s %s rate_idx %u [%d -> %d] dB\n", (!!band_5G)?"5G":"2G4", (!!band_40m)?"40M":"20M", i, power_db_old, PHY_RF_Get_TX_Power(i, !!band_40m, !!band_5G));
		}
#endif
	}
	else if (rate_idx == 0xfe)
	{
#if LIMIT_POWER_CONTROL
		for (i=0;i<=12;i++)
		{
			power_db_old = PHY_RF_Get_TX_Power(i, !!band_40m, !!band_5G);
			UART_SendString("txpwr %s rate_idx %u [%d] dB\n", band_40m?"bw_40m":"bw_20m", i, power_db_old);
		}
#else
		for (i=0;i<=rateIdxMax;i++)
		{
			power_db_old = PHY_RF_Get_TX_Power(i, !!band_40m, !!band_5G);
			UART_SendString("txpwr bw_40m %d rate_idx %u [%d] dB\n", !!band_40m, i, power_db_old);
		}
#endif
	}
	else
	{
#if LIMIT_POWER_CONTROL
		PHY_RF_Update_TX_Power(rate_idx, power_db, !!band_40m, !!band_5G);
		UART_SendString("txpwr changed bw_40m %d rate_idx %u step [%d].\n", !!band_40m, rate_idx, power_db);
#else
		power_db_old = PHY_RF_Get_TX_Power(rate_idx, !!band_40m, !!band_5G);
		PHY_RF_Update_TX_Power(rate_idx, power_db, !!band_40m, !!band_5G);
		UART_SendString("txpwr changed %s %s rate_idx %u [%d -> %d] dB\n", (!!band_5G)?"5G":"2G4", (!!band_40m)?"40M":"20M", rate_idx, power_db_old, PHY_RF_Get_TX_Power(rate_idx, !!band_40m, !!band_5G));
#endif
	}
	UART_Send_status(0);
}




/*
 * MCS_LUT_20M_OFDM save OFDM rate power target 
 */
#define AT_TXPWR_RATE_MCS_IDX_MAX_24G   33 //和速率id不一样，是功率表
#define AT_TXPWR_RATE_MCS_IDX_MAX_5G    33 //和速率id不一样，是功率表
#define AT_TXPWR_RATE_MCS_IDX_5G_START   2 //和速率id不一样，是功率表

/* tx power(dB) config table indexed by rate_idx (0..33), all rates = 15 dB */
static s8 g_tx_pwr_cfg_new_db_2G4[] = {
	21, /* 0  -> 1M/2M */
	21, /* 1  -> 5.5M/11M */
	21, /* 2  -> 6M/MCS0/MCS32 */
	20, /* 3  -> 9M */
	19, /* 4  -> 12M/MCS1 */
	19, /* 5  -> 18M/MCS2 */
	19, /* 6  -> 24M/MCS3 */
	19, /* 7  -> 36M/MCS4 */
	19, /* 8  -> 48M/MCS5 */
	18, /* 9  -> 54M/MCS6 */
	18, /* 10 -> MCS7 */
	21, /* 11 -> VHT MCS0 */
	19, /* 12 -> VHT MCS1 */
	19, /* 13 -> VHT MCS2 */
	19, /* 14 -> VHT MCS3 */
	19, /* 15 -> VHT MCS4 */
	19, /* 16 -> VHT MCS5 */
	18, /* 17 -> VHT MCS6 */
	18, /* 18 -> VHT MCS7 */
	17, /* 19 -> VHT MCS8 */
	15, /* 20 -> VHT MCS9 */
	21, /* 21 -> SU MCS0 */
	19, /* 22 -> SU MCS1 */
	19, /* 23 -> SU MCS2 */
	19, /* 24 -> SU MCS3 */
	19, /* 25 -> SU MCS4 */
	19, /* 26 -> SU MCS5 */
	18, /* 27 -> SU MCS6 */
	18, /* 28 -> SU MCS7 */
	17, /* 29 -> SU MCS8 */
	15, /* 30 -> SU MCS9 */
	15, /* 31 -> SU MCS10 */
	15, /* 32 -> SU MCS11 */
	15, /* 33 -> MCS0 ER_SU H-106-tone (MCS_LUT_20M_OFDM[31]) */
};


static s8 g_tx_pwr_cfg_new_db_5G[] = {
	0, /* 0  -> 1M/2M, 5G no DSSS (unused) */
	0, /* 1  -> 5.5M/11M, 5G no DSSS (unused) */
	19, /* 2  -> 6M/MCS0/MCS32 */
	19, /* 3  -> 9M */
	19, /* 4  -> 12M/MCS1 */
	18, /* 5  -> 18M/MCS2 */
	17, /* 6  -> 24M/MCS3 */
	16, /* 7  -> 36M/MCS4 */
	15, /* 8  -> 48M/MCS5 */
	13, /* 9  -> 54M/MCS6 */
	12, /* 10 -> MCS7 */
	19, /* 11 -> VHT MCS0 */
	19, /* 12 -> VHT MCS1 */
	18, /* 13 -> VHT MCS2 */
	17, /* 14 -> VHT MCS3 */
	16, /* 15 -> VHT MCS4 */
	15, /* 16 -> VHT MCS5 */
	13, /* 17 -> VHT MCS6 */
	12, /* 18 -> VHT MCS7 */
	10, /* 19 -> VHT MCS8 */
	 8, /* 20 -> VHT MCS9 */
	19, /* 21 -> SU MCS0 */
	19, /* 22 -> SU MCS1 */
	18, /* 23 -> SU MCS2 */
	17, /* 24 -> SU MCS3 */
	16, /* 25 -> SU MCS4 */
	15, /* 26 -> SU MCS5 */
	13, /* 27 -> SU MCS6 */
	12, /* 28 -> SU MCS7 */
	10, /* 29 -> SU MCS8 */
	 8, /* 30 -> SU MCS9 */
	 8, /* 31 -> SU MCS10 */
	 8, /* 32 -> SU MCS11 */
	 0, /* 33 -> MCS0 ER_SU H-106-tone,  not support 106 tone) */
};



/* 每个速率降低3dB的表*/
static FLASH_FUNC void at_txpwr_build_dec3db_table(void)
{
	int i;
    for (i = 0; i < AT_TXPWR_RATE_MCS_IDX_MAX_24G; i++) {
		g_tx_pwr_cfg_new_db_2G4[i] = g_tx_pwr_cfg_new_db_2G4[i] - 3; //decrease 3dB
	}
}

/*
 * AT_TX_Power_Sample
 * Set 2.4G/20M tx power of every OFDM rate to  the value defined in MCS_LUT_20M_OFDM, 
 * then print the result.
 */
FLASH_FUNC void AT_TX_Power_Sample(char *Args)
{
	UN_USED_PARAMS(*Args);
	int rate_idx;
	int tab_idx;
	s8 power_db_old;
	s8 power_db_set;
	bool band_40m = 0; /* MCS_LUT_20M_OFDM is the 20M table */
	bool band_5G  = 0; /* and 2.4G band */
    
	//at_txpwr_build_dec3db_table();  //sample 2.4G all rates reduce 3dB   
	
	/* step1+2: read old, update to predefined table value */
	UART_SendString("apply new-MCS_LUT_20M_OFDM table:\n");
	for (rate_idx = 0; rate_idx < AT_TXPWR_RATE_MCS_IDX_MAX_24G; rate_idx++) {
		tab_idx = rate_idx;
		power_db_set = g_tx_pwr_cfg_new_db_2G4[tab_idx];

		power_db_old = PHY_RF_Get_TX_Power((u8)rate_idx, band_40m, band_5G);
		PHY_RF_Update_TX_Power((u8)rate_idx, power_db_set, band_40m, band_5G);

		UART_SendString("txpwr changed %s %s idx %2u [%d -> %d] dB (new_lut=%d)\n",
			band_5G ? "5G" : "2G4", band_40m ? "40M" : "20M",
			rate_idx, power_db_old,
			PHY_RF_Get_TX_Power((u8)rate_idx, band_40m, band_5G),
			(u8)g_tx_pwr_cfg_new_db_2G4[tab_idx]);
	}    
    /*debug: print current 2.4G power after config */
    UART_SendString("txpwr after config:\n");
    for (rate_idx = 0; rate_idx < AT_TXPWR_RATE_MCS_IDX_MAX_24G; rate_idx++) {
    	UART_SendString("  %s %s idx %2u : %d dB\n",
    		band_5G ? "5G" : "2G4", band_40m ? "40M" : "20M",
    		rate_idx, PHY_RF_Get_TX_Power((u8)rate_idx, band_40m, band_5G));
    }


    UART_SendString("apply new 5G-MCS_LUT_20M_OFDM table:\n");
    band_5G = 1;
    for (rate_idx = AT_TXPWR_RATE_MCS_IDX_5G_START; rate_idx < AT_TXPWR_RATE_MCS_IDX_MAX_5G; rate_idx++) {
        tab_idx = rate_idx;
        power_db_set = g_tx_pwr_cfg_new_db_5G[tab_idx];

        power_db_old = PHY_RF_Get_TX_Power((u8)rate_idx, band_40m, band_5G);
        PHY_RF_Update_TX_Power((u8)rate_idx, power_db_set, band_40m, band_5G);

        UART_SendString("txpwr changed %s %s idx %2u [%d -> %d] dB (new_lut=%d)\n",
            band_5G ? "5G" : "2G4", band_40m ? "40M" : "20M",
            rate_idx, power_db_old,
            PHY_RF_Get_TX_Power((u8)rate_idx, band_40m, band_5G),
            (u8)g_tx_pwr_cfg_new_db_5G[tab_idx]);
    }
    
    /* debug: print current 5G power after config */
    UART_SendString("5G txpwr after config:\n");
    for (rate_idx = AT_TXPWR_RATE_MCS_IDX_5G_START; rate_idx < AT_TXPWR_RATE_MCS_IDX_MAX_5G; rate_idx++) {
        UART_SendString("  %s %s idx %2u : %d dB\n",
            band_5G ? "5G" : "2G4", band_40m ? "40M" : "20M",
            rate_idx, PHY_RF_Get_TX_Power((u8)rate_idx, band_40m, band_5G));
    }

	UART_Send_status(0);
}


FLASH_FUNC void AT_DCXOCode_Read(char *Args)
{
	u32 dcxo;
	dcxo = DCXOCodeRead();
	UART_SendString("DCXO = %d",dcxo);
}

//
//dcxo :[0,127]
FLASH_FUNC void AT_DCXOCode_Write(char *Args)
{
	uint32 dcxo;
	CmdLine_GetInteger(&Args, &dcxo);
	iot_printf("dcxo=%d\n",dcxo);
	if(dcxo > 127)
	{
		UART_Send_status(1);
		return;
	}
	else
	{
		DCXOCodeWrite(dcxo);
		Updata_efuse_or_manual_dcxo_value(dcxo);
		UART_Send_status(0);
	}

}
FLASH_FUNC void AT_fwChksum_read(char *Args)
{
	uint32 startAddr = FLASH_BASE;
	uint32 endAddr = FLASH_BASE+0x100000;
	uint32 tmpValue;

	if (CmdLine_GetHex(&Args, &tmpValue))
	{
		startAddr = tmpValue;
	}
	if (CmdLine_GetHex(&Args, &tmpValue))
	{
		endAddr = tmpValue;
	}
	if ((startAddr > endAddr)||
		(startAddr+4 > endAddr)||
		(startAddr > (FLASH_BASE + 0x200000))||
		(startAddr+0xffff < endAddr))
	{
		UART_Send_status(1);
		return;
	}
	UART_SendString("fwchksum=0x%x\n", fw_chksum((void *)startAddr, endAddr - startAddr, NULL));
}
FLASH_FUNC void AT_KeyChksum_read(char *Args)
{
	u16 key_chksum1, key_chksum2;
	flash_KeyChksum_get(&key_chksum1, &key_chksum2);

	UART_SendString("key1chksum=0x%x,key2chksum=0x%x\n", key_chksum1, key_chksum2);
}

#if 0 //#ifdef BLE_LIB
void AT_BLE_FT_Init(char *Args)
{
    unsigned char *ble_mac_addr;
    unsigned char chip_ver = 0;

    radio_initBle_TO(TXPWR_0DBM, &ble_mac_addr,100);
    chip_ver = BLE_FT_GetVersion();
    radio_standby();
    gpio_interrupt_disable(22);

    iot_printf("\n#Ble FT Init OK!#\n");
    iot_printf("\n#Ble v%x Mac=%02X:%02X:%02X:%02X:%02X:%02X#\n", chip_ver, ble_mac_addr[5],ble_mac_addr[4],ble_mac_addr[3],ble_mac_addr[2],ble_mac_addr[1],ble_mac_addr[0]);
}

void AT_BLE_FT_Carrier(char *Args)
{
	u32 freq,power;
	CmdLine_GetInteger(&Args,&freq);
	CmdLine_GetHex(&Args,&power);
	iot_printf("freq = %d,power = 0x%x\n",freq,power);

    radio_resume();
	BLE_FT_Carrier(freq,power);
}

void AT_BLE_FT_TxGain(char *Args)
{
	u32 txgain;
	CmdLine_GetHex(&Args,&txgain);
	iot_printf("txgain = 0x%x\n",txgain);

    radio_resume();
	BLE_FT_TxGain(txgain);
}

void AT_BLE_FT_TestRx(char *Args)
{
    unsigned char num;

    radio_resume();
    iot_printf("-----\n");
    num = BLE_FT_TestRx(20,10000);
    iot_printf("+++++\n");
    radio_standby();

    if (num > 100)
        num -= 100;
	iot_printf("Rx number = %d\n",num);
}

void AT_BLE_FT_Exit(char *Args)
{
    ble_Start();
}

void AT_BLE_test_PRBS9(char *Args)
{
	u32 freq,power;
	CmdLine_GetInteger(&Args,&freq);
	CmdLine_GetHex(&Args,&power);
	iot_printf("freq = %d,power = 0x%x\n",freq,power);

    radio_resume();
    test_PRBS9(freq,power);
}

void AT_BLE_FT_resume(char *Args)
{
	radio_resume();
}

void AT_BLE_FT_standby(char *Args)
{
	radio_standby();
}

void AT_BLE_ADV(char *Args)
{
	unsigned char* adv = "altobeam";
	while(1)
	{
		ble_set_adv_data(adv, strlen(adv));
		hal_sleep(2);
	}
}

#endif //BLE_LIB

void AT_BLE_START(char *Args)
{
	iot_printf("AT_BLE_START\n");
	HW_WRITE_REG_BIT(0x161000c0, 6, 4, 0x0);
	HW_WRITE_REG_BIT(0x161000c0, 2, 0, 0x7);
}

void sysdbg_time_test(void);
void AT_SYS_TIME(char *Args)
{
	sysdbg_time_test();
}


/*BT WIFI PTA sample AT command */
u32 Gpio_wifi_output;
u32 Gpio_bt_active;
u32 Gpio_bt_freq;	
u32 Gpio_bt_prio;
/*
    BT WIFI PTA GPIO INT handler,  when BT's requst GPIO level changed.
    1, set WIFI mode
    2, output wifi active or suspend state to BT.
*/
void atbmwifi_ext_pta_gpio_handler(UINT32 channel_no)
{
    u8 u8BT_active = 0;
    u8 u8BT_Freq = 0;
    u8 u8BT_Prio = 0;   
    u8 u8WIFI_Active = 0;
    u8BT_active = gpio_input_value(channel_no);    
    if(u8BT_active)
    {        
       u8BT_Freq = gpio_input_value(Gpio_bt_freq);
       u8BT_Prio = gpio_input_value(Gpio_bt_prio);
       if((u8BT_Freq == 1)&&(u8BT_Prio == 1))  
       {
            u8WIFI_Active = 0;
            gpio_output_value(Gpio_wifi_output,u8WIFI_Active);   //WIFI disable   
            bt_pta_wifi_set_state(u8WIFI_Active);  
       }
       else
       {
            u8WIFI_Active = 1;
            gpio_output_value(Gpio_wifi_output,u8WIFI_Active);             
            bt_pta_wifi_set_state(u8WIFI_Active);  
       }
    }
    else
    {  
       u8WIFI_Active = 1;
       gpio_output_value(Gpio_wifi_output,1);        //WIFI active
       bt_pta_wifi_set_state(u8WIFI_Active);  
    }     
   // DBG_Printf("=> BT GPIO %d, value:%d freq:%d prio:%d wifi_Act:%d\n", channel_no, gpio_input_value(channel_no), u8BT_Freq, u8BT_Prio, u8WIFI_Active);    
}


/*
Using sample:
set GPIO16 as BT active request.
set GPIO17 as BT priority indication, 0：low priority，          1: high priority
set GPIO18 as WIFI active state output to BT chip
set GPIO19 as BT FREQ indication,    0：outside the WIFI band， 1: within the WIFI band

AT+SET_PTA_WIFI_GPIO 16 17 18 19
*/
void AT_PTA_SET_WIFI_GPIO(char *Args)
{		
    CmdLine_GetInteger(&Args, &Gpio_bt_active);	
    CmdLine_GetInteger(&Args, &Gpio_bt_prio);
    CmdLine_GetInteger(&Args, &Gpio_wifi_output);
    CmdLine_GetInteger(&Args, &Gpio_bt_freq);
    
    /*set Gpio_wifi_output pin as output GPIO*/
    gpio_set_pin_func(Gpio_wifi_output, GPIO_FUNC);  
    gpio_output_config(Gpio_wifi_output);
    gpio_pull_value(Gpio_wifi_output, GPIO_PULL_DOWN);

     /*set Gpio_bt_active, Gpio_bt_freq, Gpio_bt_prio
     pins as input GPIO*/
    gpio_set_pin_func(Gpio_bt_active, GPIO_FUNC);
    gpio_set_pin_func(Gpio_bt_freq, GPIO_FUNC);
    gpio_set_pin_func(Gpio_bt_prio, GPIO_FUNC);    
    gpio_input_config(Gpio_bt_active);
    gpio_input_config(Gpio_bt_freq);
    gpio_input_config(Gpio_bt_prio);    
    gpio_pull_value(Gpio_bt_active, GPIO_PULL_DOWN);
    gpio_pull_value(Gpio_bt_freq, GPIO_PULL_DOWN);
    gpio_pull_value(Gpio_bt_prio, GPIO_PULL_DOWN);  
   
    /*set Gpio_bt_active pin interrupt process handler*/
    gpio_interrupt_config(Gpio_bt_active, GPIO_INT_DUAL_EDGE, atbmwifi_ext_pta_gpio_handler);    
    iot_printf("PAT wifi set gpio_wifi_output:%d gpio_bt_active:%d gpio_bt_freq:%d gpio_bt_prio:%d\n",Gpio_wifi_output, Gpio_bt_active, Gpio_bt_freq, Gpio_bt_prio);	

   /*Set WIFI PTA registers, enable PTA*/
    PTA_Init();
    gpio_init();
}



//Simulate BT request from BT chip's GPIO, PTA debug code, 
#if 0  
u32 Gpio_bt_wifi_input;
u32 Gpio_bt_active_output;
u32 Gpio_bt_freq_output;	
u32 Gpio_bt_prio_output;
void atbmwifi_ext_bt_gpio_handler(UINT32 channel_no)
{
    u8 u8BT_active = 0;
    u8 u8BT_Freq = 0;
    u8 u8BT_Prio = 0;   
    u8 u8WIFI_Active = 0;
    u8BT_active = get_gpio_output_value(Gpio_bt_active_output); 
    u8BT_Freq = get_gpio_output_value(Gpio_bt_freq_output); 
    u8BT_Prio = get_gpio_output_value(Gpio_bt_prio_output); 
    DBG_Printf("=> WIFI GPIO %d, value:%d freq:%d prio:%d wifi_Act:%d\n", channel_no, gpio_input_value(channel_no), u8BT_Freq, u8BT_Prio, u8WIFI_Active);    
}

int pta_bt_mode = 0;
void test_pta_bt_gpio_set(u8 bt_act, u8 bt_freq, u8 bt_prio)
{
     iot_printf("==> PAT BT gpio_bt_active:%d gpio_bt_freq:%d gpio_bt_prio:%d\n",bt_act, bt_freq, bt_prio);  
     gpio_output_value(Gpio_bt_active_output,bt_act); 
     gpio_output_value(Gpio_bt_freq_output,bt_freq); 
     gpio_output_value(Gpio_bt_prio_output,bt_prio); 
}
void test_bt_gpio_func()
{  
     iot_printf("test bt gpio start\n");
     int i = 0;
     while(1)
    {    
        test_pta_bt_gpio_set(1, 1, 1);
        hal_sleep(2000);    
        test_pta_bt_gpio_set(0, 0, 0);
      // 	hal_sleep(100 - (i/1000) );           
        hal_sleep(2000);    

   
        test_pta_bt_gpio_set(1, 0, 1);
        hal_sleep(2000);    
        test_pta_bt_gpio_set(0, 0, 0);
        hal_sleep(2000); 

        
        test_pta_bt_gpio_set(1, 1, 0);
        hal_sleep(2000);    
        test_pta_bt_gpio_set(0, 0, 0);
        i++;
        if(i%1000 == 0)
        {
           iot_printf("test bt gpio wake time:%d \n", 100 - (i/1000));
        }
    	// hal_sleep(30000);    
    }
}
FLASH_FUNC void  pta_bt_example_app_thread(void *param)
{	
	int ret = TRUE;
	wifi_printk(WIFI_OS,"pta_bt_example_app_thread++++++++++\n");
	ret = atbmwifi_wait_connect(g_wifinetif[0]);
	if(ret == TRUE){		
		hal_sleep(3000);          
        if(pta_bt_mode)
		test_bt_gpio_func();		 
	}	
}
FLASH_FUNC void bt_app_main(void)
{
	iot_printf("PTA bt_app_main++ %d\n",1024);
	sys_thread_new("pta_bt_sample", pta_bt_example_app_thread, NULL,4096,CONFIG_TCPAPP_THREAD_PRIORITY);
}
/*sample: AT+SET_PTA_BT_GPIO 16 17 18 19*/
void AT_PTA_SET_BT_GPIO_DBG(char *Args)
{		
    CmdLine_GetInteger(&Args, &Gpio_bt_active_output);
    CmdLine_GetInteger(&Args, &Gpio_bt_prio_output);
    CmdLine_GetInteger(&Args, &Gpio_bt_wifi_input);
    CmdLine_GetInteger(&Args, &Gpio_bt_freq_output);
    
    gpio_set_pin_func(Gpio_bt_wifi_input, GPIO_FUNC);  
    gpio_set_pin_func(Gpio_bt_active_output, GPIO_FUNC);    
    gpio_set_pin_func(Gpio_bt_freq_output, GPIO_FUNC);
    gpio_set_pin_func(Gpio_bt_prio_output, GPIO_FUNC); 
    
    gpio_output_config(Gpio_bt_active_output);
    gpio_output_config(Gpio_bt_freq_output);
    gpio_output_config(Gpio_bt_prio_output);    
    gpio_pull_value(Gpio_bt_active_output, GPIO_PULL_DOWN);
    gpio_pull_value(Gpio_bt_freq_output, GPIO_PULL_DOWN);
    gpio_pull_value(Gpio_bt_prio_output, GPIO_PULL_DOWN);   
  
    gpio_input_config(Gpio_bt_wifi_input);    
    gpio_pull_value(Gpio_bt_wifi_input, GPIO_PULL_DOWN);
    /*set Gpio_bt_active pin interrupt process handler*/
    gpio_interrupt_config(Gpio_bt_wifi_input, GPIO_INT_DUAL_EDGE, atbmwifi_ext_bt_gpio_handler);    
    iot_printf("xxx PAT BT set gpio_wifi_output:%d gpio_bt_active:%d gpio_bt_freq:%d gpio_bt_prio:%d\n",Gpio_bt_wifi_input, Gpio_bt_active_output, Gpio_bt_freq_output, Gpio_bt_prio_output);	
    pta_bt_mode = 1;
      gpio_init();
    
}
#endif


void PTA_ForceReqStart(void);
void PTA_ForceReqStop(void);
void PTA_ForceWIFI(void);
void PTA_BATimeOutOff(void);

void AT_PTA_FREQ_ON(char *Args)
{
	PTA_ForceReqStart();
}

void AT_PTA_FREQ_OFF(char *Args)
{
	PTA_ForceReqStop();
}

//void pta_abort_show(void);
void AT_PTA_ABORT_SHOW(char *Args)
{
	//pta_abort_show();
}


//void test_scan_show(void);
void AT_BLE_SCAN_SHOW(char *Args)
{
	//test_scan_show();
}

void flash_param_config_reset(void);

void AT_FLASH_RESET(char *Args)
{
	flash_param_config_reset();
}
void AT_PTA_FWIFI(char *Args)
{
	PTA_ForceWIFI();
}

void AT_PTA_BATimeOutOff(char *Args)
{
	PTA_BATimeOutOff();
}


#if BLE_HOST_MODE

#define BLE_HCI_LE_PHY_1M                           (1)
void ble_dtm_tx_start(char *pLine){
	uint32 channel;
	uint32 length;
	uint32 Packet_Payload;
	uint32 phy_mode = 0;
	CmdLine_GetHex(&pLine, &channel);
	CmdLine_GetHex(&pLine, &length);
	CmdLine_GetHex(&pLine, &Packet_Payload);
	CmdLine_GetHex(&pLine, &phy_mode);
	if(phy_mode <= 0 || phy_mode > 4){
		phy_mode = BLE_HCI_LE_PHY_1M;
	}
	printf("channel = %0x, length = %0x, Packet_Payload = %0x phy_mode = %0x\n\n",channel,length,Packet_Payload,phy_mode);
	AT_WDisConnect(NULL);
	ble_hs_dtm_tx_test(channel,length,Packet_Payload,phy_mode);
}

void ble_dtm_rx_start(char *pLine){
	uint32 channel;
	uint32 phy_mode = 0;
	CmdLine_GetHex(&pLine, &channel);
	CmdLine_GetHex(&pLine, &phy_mode);
	if(phy_mode <= 0 || phy_mode > 4){
		phy_mode = BLE_HCI_LE_PHY_1M;
	}
	AT_WDisConnect(NULL);
	ble_hs_dtm_rx_test(channel,phy_mode);
}

void ble_dtm_stop(char *pLine){
	int rc;
	rc = ble_hs_dtm_end();
	printf("rc = %d\n",rc);
}

void ble_smart_cfg_startup(void);
void ble_smart_cfg_stop(void);

void ble_smart_start(char *pLine)
{
	ble_smart_cfg_startup();
	UART_Send_status(0);
}

void ble_smart_stop(char *pLine)
{
	ble_smart_cfg_stop();
	UART_Send_status(0);
}

void ble_mouse_startup(void);
void ble_mouse_start(char *pLine)
{
	ble_mouse_startup();
	UART_Send_status(0);
}

#endif
extern uint32  sleep_print;
FLASH_FUNC void AT_SLEEP_PRINT(char *pLine)
{	
   //sleep infinit or timeout 
	uint32 enable;
	//str = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &enable);

	iot_printf("AT_SLEEP_PRINT:%d\n", enable);
	sleep_print = enable;
	UART_Send_status(0);
}

#if ENABLE_WDT

static lmac_TIMER RCFeedTimer;
static u32 RCWdtTestUs = 0;
u32 RtcSleepTimeSet = 0;
extern u32 wdt_rc_timeout_us_internal;
void RCWDTFeedTimer(void *args)
{
	DBG_Printf("feed [%u ms]...\n", lmac_Time()/1024);
	hal_wdt_rtc_feed_internal();
	lmac_StartTimer(&RCFeedTimer, RCWdtTestUs);
}

FLASH_FUNC void AT_RcWdtTest(char *pLine)
{
	uint32 auto_feed;
	uint32 lightsleep;
	uint32 long_lightsleep;
	uint32 feed_after_lightsleep;
	uint32 lightsleep_with_gpio;
	uint32 wakeup_io;

	DBG_Printf("Please close auto-start wdt firstly.\n");
	return;

	CmdLine_GetInteger(&pLine, &RCWdtTestUs);
	CmdLine_GetInteger(&pLine, &auto_feed);
	CmdLine_GetInteger(&pLine, &lightsleep);
	CmdLine_GetInteger(&pLine, &long_lightsleep);
	CmdLine_GetInteger(&pLine, &feed_after_lightsleep);
	CmdLine_GetInteger(&pLine, &lightsleep_with_gpio);
	CmdLine_GetInteger(&pLine, &wakeup_io);
	hal_set_sleep_mode(HAL_NO_SLEEP);
	wdt_rc_timeout_us_internal = RCWdtTestUs;
	iot_printf("Start RC-WDT:%u us\n", wdt_rc_timeout_us_internal);
	lmac_InitTimer(&RCFeedTimer, RCWDTFeedTimer, NULL);
	hal_wdt_rtc_start_internal();
	if (auto_feed){
		lmac_StartTimer(&RCFeedTimer, RCWdtTestUs-2000);
	}
	if (lightsleep){
		if (atbm_wifi_is_connect_ok()){
			iot_printf("disconnect wifi\n");
			atbm_wifi_disconnect();
		}
		if (!feed_after_lightsleep){
			lmac_CancelTimer(&RCFeedTimer);
		}
		if (lightsleep_with_gpio){
			iot_printf("setGPIO=%d.\n", wakeup_io);
			hal_ps_gpio_wakeup_clear();
			hal_ps_gpio_wakeup_set(wakeup_io,0);
			PWR_LightSleep_RTCWakeup(false);
		}
		if (long_lightsleep){
			RtcSleepTimeSet = RCWdtTestUs+10000;
		}
		else {
			RtcSleepTimeSet = RCWdtTestUs-10000;
		}
		AtbmGotoSleep(RtcSleepTimeSet,0);
		iot_printf("SleepOver[%u ms]\n", lmac_Time()/1024);
		if (feed_after_lightsleep){
			hal_wdt_rtc_feed_internal();
			lmac_StartTimer(&RCFeedTimer, RCWdtTestUs-2000);
		}
	}
	UART_Send_status(0);
}
#endif

FLASH_FUNC void AT_sys_test(char* arg)
{
	atbm_sleep_show();
	Console_SetPolling(1);
#if USE_HI_SDIO
	HiSdio_Show();
#endif  //USE_HI_SDIO
	CmdLine_StateDump(NULL);
	UART_Send_status(0);
	return;
}

#if DRIVER_NEW_FEATURE_TEST
extern void DriverNewFeatureTest(u32 test_number, u8 test_data0);
FLASH_FUNC void AT_driver_new_feature_test(char *pLine)
{
	u32 test_case_no = 0;
	u32 test_data0 = 0;

	CmdLine_GetInteger(&pLine, &test_case_no);
	CmdLine_GetInteger(&pLine, &test_data0);
	DriverNewFeatureTest(test_case_no,test_data0);
}
#endif

FLASH_FUNC void AT_rc_reboot_test(char* arg)
{
	atbm_wifi_update_customer_wdt_timeout(4000);
	atbm_wifi_enable_customer_wdt(true);
}

#if CPU2_ENABLE
FLASH_FUNC void AT_Ble_Enable(char *Args)
{
	int enable;
	CmdLine_GetInteger(&Args, &enable);
    
	iot_printf("AT_Ble_Enable:%d\n", enable);
	if(enable){
		OS_BlEApp();
	}
	else {
		OS_BlEOff();
	}

    iot_printf("AT_Ble_Enable  end-----\n");
}
#endif

FLASH_FUNC void AT_SYS_BLOCK_Test(char* arg)
{
	OS_DisableFiqIrq_Internal();
	while (1);
}

struct cli_cmd_struct ATCommands_System[] =
{
	{.cmd ="AT+HELP",			.fn = AT_Help,			 .next = (void*)0},
	{.cmd ="AT+GET_VER",		.fn = AT_GetVer,		 .next = (void*)0},
	{.cmd ="AT+GET_SDK_VER",	.fn = AT_GetSdkVer,		 .next = (void*)0},
	{.cmd ="AT+GET_SYS_STATUS", .fn = AT_GetSysStatus, 	.next = (void*)0},
	{.cmd ="AT+REBOOT", 		.fn = AT_reboot,		 .next = (void*)0},
	{.cmd ="AT+RESTORE",		.fn = AT_RestoreFactory, .next = (void*)0},
	{.cmd ="AT+LIGHT_SLEEP",	.fn = AT_LightSleep,.next = (void*)0},
	{.cmd ="AT+RTC_US",			.fn = AT_CheckRtcUS,.next = (void*)0},
	{.cmd ="AT+RTC_S",			.fn = AT_CheckRtcS,.next = (void*)0},
	{.cmd ="AT+RTC_TEST_MODE",	.fn = AT_RtcTestModeSet,.next = (void*)0},
	{.cmd ="AT+RTC_MODE_SHOW",	.fn = AT_RtcTestModeShow,.next = (void*)0},
	{.cmd ="AT+SLEEP_DBG",		.fn = AT_Sleep_debug,.next = (void*)0},
	{.cmd ="AT+SLEEP_DBG_CLR",	.fn = AT_Sleep_debug_clear,.next = (void*)0},
	{.cmd ="AT+SLEEP_DBG_AUTO",	.fn = AT_Sleep_debug_auto,.next = (void*)0},
	{.cmd ="AT+WAKEUP_GPIO",	.fn = AT_LightSleepWakeupGpio,.next = (void*)0},
	{.cmd ="AT+WAKEUP_RTC",		.fn = AT_LightSleepWakeupRTC,.next = (void*)0},
	{.cmd ="AT+DIS_FLASH_LP", 	.fn = AT_LightSleepFlashLP,.next = (void*)0},
	{.cmd ="AT+DEEP_SLEEP", 		.fn = AT_DeepSleep, 	 .next = (void*)0},
	{.cmd ="AT+DEEP_SLEEP_CFG", 	.fn = AT_DeepSleepCfg, 	 .next = (void*)0},
	{.cmd ="AT+MODEM_SLEEP", 		.fn = AT_ModemSleep, 	 .next = (void*)0},
	{.cmd ="AT+LONG_SLEEP", 		.fn = AT_LongSleep, 	 .next = (void*)0},
	//{.cmd ="AT+LIGHT_SLEEP_PRE",	.fn = AT_LightSleepPre,.next = (void*)0},	
	{.cmd ="AT+WIFI_SLEEP_LEVEL",	.fn = AT_WifiSleepLevel,	.next = (void*)0 },
	{.cmd ="AT+GET_SYS_TIME",    	.fn = AT_GetSysTime,	.next = (void*)0},
	//{.cmd ="AT+flashsave",		.fn = AT_SaveFlash,		.next = (void*)0},	/*save param to flash*/
	{.cmd ="AT+memoryShow", 		   .fn = AT_MemoryStatus,		    .next = (void*)0},
	{.cmd ="AT+taskShow",			   .fn = AT_OSTaskShow, 		    .next = (void*)0},
	{.cmd ="AT+SetDbgMask", 		   .fn = AT_SetDbgMask, 		    .next = (void*)0},
	{.cmd ="AT+TX_POWER",              .fn = AT_Set_Transmit_Power, 	.next = (void*)0},
	{.cmd ="AT+TX_POWER_SAMPLE",       .fn = AT_TX_Power_Sample,         .next = (void*)0},
	{.cmd ="AT+R_DCXO", 	           .fn = AT_DCXOCode_Read, 	        .next = (void*)0},
	{.cmd ="AT+W_DCXO", 	           .fn = AT_DCXOCode_Write, 	    .next = (void*)0},
	{.cmd ="AT+FWCHKSUM", 			   .fn = AT_fwChksum_read, 		.next = (void*)0},
	{.cmd ="AT+KEYCHKSUM",			   .fn = AT_KeyChksum_read,		.next = (void*)0},
	{.cmd ="AT+GET_GPIO_INFO",	       .fn = AT_GetGPIOInfo,		 .next = (void*)0},	
	//{.cmd ="AT+SET_PTA_BT_GPIO",	       .fn = AT_PTA_SET_BT_GPIO_DBG,		 .next = (void*)0},	
	{.cmd ="AT+SET_PTA_WIFI_GPIO",	       .fn = AT_PTA_SET_WIFI_GPIO,		 .next = (void*)0},
#ifdef BLE_LIB
	{.cmd ="AT+BLEFT_Carrier", 	       .fn = AT_BLE_FT_Carrier, 	        .next = (void*)0},
	{.cmd ="AT+BLEFT_TxGain",          .fn = AT_BLE_FT_TxGain, 	            .next = (void*)0},
	{.cmd ="AT+BLEFT_TestRx",          .fn = AT_BLE_FT_TestRx, 	            .next = (void*)0},
	{.cmd ="AT+BLEFT_Init", 	       .fn = AT_BLE_FT_Init, 	            .next = (void*)0},
	{.cmd ="AT+BLEFT_Exit",            .fn = AT_BLE_FT_Exit, 	            .next = (void*)0},
	{.cmd ="AT+BLE_TEST_PRBS9",        .fn = AT_BLE_test_PRBS9, 	            .next = (void*)0},
	{.cmd ="AT+BLE_RESUME",            .fn = AT_BLE_FT_resume, 	            .next = (void*)0},
	{.cmd ="AT+BLE_STANDBY",           .fn = AT_BLE_FT_standby, 	            .next = (void*)0},
	{.cmd ="AT+BLE_ADV",               .fn = AT_BLE_ADV, 	            .next = (void*)0},
#endif
	{.cmd ="AT+BLE_START",             .fn = AT_BLE_START, 	            .next = (void*)0},
	{.cmd ="AT+SYS_TIME",			   .fn = AT_SYS_TIME,				.next = (void*)0},
	{.cmd ="AT+PTA_FREQ_ON",           .fn = AT_PTA_FREQ_ON, 	            .next = (void*)0},
	{.cmd ="AT+PTA_FREQ_OFF",		   .fn = AT_PTA_FREQ_OFF,				.next = (void*)0},
	{.cmd ="AT+BLE_SCAN_SHOW",		   .fn = AT_BLE_SCAN_SHOW,				.next = (void*)0},
	{.cmd ="AT+PTA_ABORT_SHOW",		   .fn = AT_PTA_ABORT_SHOW,				.next = (void*)0},
	{.cmd ="AT+FLASH_RESET",		   .fn = AT_FLASH_RESET,				.next = (void*)0},
	{.cmd ="AT+PTA_FWIFI",		   		.fn = AT_PTA_FWIFI,				.next = (void*)0},
	{.cmd ="AT+PTA_BAToOff",		   .fn = AT_PTA_BATimeOutOff,				.next = (void*)0},
#if BLE_HOST_MODE
	{.cmd ="AT+DTM_TX_START",			.fn = ble_dtm_tx_start,			 .next = (void*)0},
	{.cmd ="AT+DTM_RX_START",			.fn = ble_dtm_rx_start,			 .next = (void*)0},
	{.cmd ="AT+DTM_STOP",			    .fn = ble_dtm_stop,			 	 .next = (void*)0},
	{.cmd ="AT+BLE_SMT_START",			.fn = ble_smart_start, 			 .next = (void*)0},
	{.cmd ="AT+BLE_SMT_STOP",			.fn = ble_smart_stop, 			 .next = (void*)0},
	{.cmd ="AT+BLE_MOUSE_START",		.fn = ble_mouse_start, 	 	.next = (void*)0},
	{.cmd ="AT+BLE_ENABLE",				.fn = AT_Ble_Enable,		.next = (void*)0 },
#endif
	{.cmd ="AT+SLEEP_PRINT",             .fn = AT_SLEEP_PRINT, 	            .next = (void*)0},
#if ENABLE_WDT
	{.cmd ="AT+RC_WDT_TEST",             .fn = AT_RcWdtTest, 	            .next = (void*)0},
#endif
	{.cmd ="AT+SYS_TEST",				.fn = AT_sys_test, 			.next = (void*)0},
#if DRIVER_NEW_FEATURE_TEST
	{.cmd ="AT+DRV_FEATURE_TEST",		.fn = AT_driver_new_feature_test,.next = (void*)0},
#endif
	{.cmd ="AT+RC_REBOOT_TEST",			.fn = AT_rc_reboot_test, 			.next = (void*)0},
	{.cmd ="AT+SYS_BLOCK_TEST",			.fn = AT_SYS_BLOCK_Test, 			.next = (void*)0},
};


FLASH_FUNC void ATCmd_init_sys(void)
{
	cli_add_cmds(ATCommands_System,sizeof(ATCommands_System)/sizeof(ATCommands_System[0]));
}
