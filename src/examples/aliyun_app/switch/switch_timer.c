/**************************************************************************************************************
 * altobeam iot switch demo app file 
 *
 * Copyright (c) 2019, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6431 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "mutex.h"
#include "app_flash_param.h"
#include "flash.h"
#include "cJSON.h"
#include "gpio.h"
#include "pin_mux.h"
#include "switch_demo.h"
#include "switch_timer.h"

DTCM_ZI struct system_timer *expire_timer[TIMER_MAX_NUM];

extern STRUCT_MULTI_SIWTH  multi_switch;

FLASH_FUNC const struct system_timer *GetTimerID(TimerName num)
{
	if(num >= TIMER_MAX_NUM)
		return NULL;
	
	return (expire_timer[num]);
}

/**
 * Create polling task timer to detect keys.
 *
 * @param [in] void.
 * @return void.
 *
 * @author zhihuang.yu
 * @date 2018.08.23

 */
/*
	TIMER LIST
*/
static TimerList *pTimerListHeader = NULL;
static mutex_t Timer_mutex;


DTCM_ZI static TimerList pTimerArry[TIMER_MAX_NUM];
static u8 pTimerArryCnt = 0;


#define SWITCH_TIMER_ADDR  (FLASH_USR_DATA_SECTION_ADDR + DEVICE_SECTOR_SIZE)
#define FLASH_ADDR_MASK 0X3FFFFF
SEC_TEXT_L0_FUNC void flash_switch_timer_write(u32 addr,u8 *data,int len)
{
	int i =0;
	for(i=addr; i<addr + len;i+=DEVICE_SECTOR_SIZE)
	{
		flash_sector_erase(i&FLASH_ADDR_MASK);
	}	
	//device program time
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{		
		if(flash_page_program((i+addr)&FLASH_ADDR_MASK,(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		{
			iot_printf("flash_page_program error! page addr=0x%x  i=%d\t", addr, i);
			break;
		}
	}
}

SEC_TEXT_L0_FUNC void flash_switch_timer_save(void)
{
	//TimerList *flash_data = (struct TimerStruct *)0x1200a000;   0x12045000
	 TimerList *flash_data = (struct TimerStruct *)SWITCH_TIMER_ADDR;
#if 0
	  HAL_Printf("before flash save flash addr:0x%x SWITCH_TIMER_ADDR:0x%x\n" ,flash_data, SWITCH_TIMER_ADDR);	 
	  for(i = 0; i<TIMER_MAX_NUM; i++)
		{
		  HAL_Printf("%d ",pTimerArry[i].type);
		}
	  HAL_Printf("\n timer_valid_flag\n ");

	  for(i = 0; i<TIMER_MAX_NUM; i++)
		{
		  HAL_Printf("%d ",pTimerArry[i].timer_valid_flag);
		}
	  HAL_Printf("end flash save\n");
#endif
	if(memcmp(flash_data, (unsigned char*)&pTimerArry[0],sizeof(pTimerArry))){
		HAL_Printf("flash_param_config_save len=%d\n",sizeof(pTimerArry));
		flash_switch_timer_write(SWITCH_TIMER_ADDR,(unsigned char*)&pTimerArry[0],sizeof(pTimerArry));
	}
}


SEC_TEXT_L0_FUNC void flash_switch_timer_get(void)
{

	int i = 0;
	TimerList *flash_data = (TimerList *)SWITCH_TIMER_ADDR;
	pTimerArryCnt = 0;

	if(!memcmp(flash_data,(unsigned char*)&pTimerArry[0],sizeof(pTimerArry)))
	{
		HAL_Printf("-->found equal timer setiing\n");
	}else
	{
	    HAL_Printf("\n-->get timer setiing from flash type:\n");
		memcpy((unsigned char*)&pTimerArry[0], flash_data, sizeof(pTimerArry));
	}	

	for(i = 0; i<TIMER_MAX_NUM; i++)
	{
		if(pTimerArry[i].timer_valid_flag == 1)
		{
			HAL_Printf("timer[%d] enableTime:%s do_val:%d type:%d\n", i, pTimerArry[i].EnableTime, pTimerArry[i].do_val, pTimerArry[i].type);
			pTimerArryCnt = pTimerArryCnt + 1;
			//HAL_Printf("[get_current_time] date is[%s] pTimerArryCnt:%d \n",pTimerArry[i].EnableTime, pTimerArryCnt);		
		}		
	}	  
	HAL_Printf("end flash get\n");
  
	//iot_printf("%s\n", _g_lightMgr.jlp.mac);

}


/*
	可能会有多个定时器有做一样的操作，或则相反的动作
	所以将同一时刻的数据保存在数组中
	
	time 通过UTC获取到
	week以及month通过ntsp 获取到

	返回值：
		-1 pTimerListHeader为空
		1  触发定时动作开始     ，后面要跟着函数delete_timer_node(time);
		0  没有触发定时动作
*/
FLASH_FUNC char Compare_Now_Time_do(char *time,u8 week,u8 month,TimerList *pTimerItem)
{
		TimerList *nextList = NULL;
		int32_t cmpVal = 0,ListCnt = 0;
		//u8 valList[32]={-1};
		if(time == NULL){
			HAL_Printf("[Compare_Now_Time_do] [] & valList[%d] is NULL \n",time);
			return -1;
		}
		//HAL_Printf("[%s] %d \n",__func__,__LINE__);
		mutex_lock(&Timer_mutex);
		
		HAL_Printf("[Now_Time] time = %s pTimerArryCnt = %d\n",time,pTimerArryCnt);
		for(nextList = &pTimerArry[0];    ListCnt < pTimerArryCnt;    ListCnt++,nextList = &(pTimerArry[ListCnt])){
			
			//HAL_Printf("*timer :[%s] ListCnt = %d, pTimerArryCnt = %d nextList->type = %d nextList->timer_valid_flag:%d\n",time,ListCnt,pTimerArryCnt, nextList->type, nextList->timer_valid_flag);
			hal_sleep(5);
			switch(nextList->type)
			{
				case ONCE:{
					//HAL_Printf("[ONCE compare] time+11 = %s nextList->EnableTime = %s\n",time+11,nextList->EnableTime);
					cmpVal = strncmp(time+11,nextList->EnableTime,5);					
					if((cmpVal == 0)&&(nextList->timer_valid_flag))
					{
						memcpy(pTimerItem, nextList, sizeof(TimerList));
						nextList->timer_valid_flag = 0;	
						HAL_Printf("[ONCE arrival ] time+11 = %s nextList->EnableTime = %s ListCnt =%d \n", time+11,nextList->EnableTime, ListCnt);
                      						
						mutex_unlock(&Timer_mutex);
						return 0;
					}
				}break;
				case REPEAT:{
					if(nextList->weekly[week] == 1){
						//HAL_Printf("[%s] %d time+11 = %s nextList->EnableTime = %s \n",__func__,__LINE__,time+11,nextList->EnableTime);
						//cmpVal = strncmp(time+11,nextList->EnableTime,5);
						//HAL_Printf("[REPEAT compare] time+11 = %s  EnableTime = %s \n",time+11,nextList->EnableTime);
						cmpVal = strncmp(time+11,nextList->EnableTime,5);
						//HAL_Printf("[REPEAT]cmpVal = %d time = %s nextList->EnableTime = %s\n",cmpVal,time,nextList->EnableTime);			
						if((cmpVal == 0)&&(nextList->timer_valid_flag)){
							memcpy(pTimerItem, nextList, sizeof(TimerList));
							HAL_Printf("[REPEAT arrival] time+11 = %s nextList->EnableTime = %s  ListCnt=%d \n", time+11,nextList->EnableTime,ListCnt);
							mutex_unlock(&Timer_mutex);
							return 0;
						}
					}	
				}break;
				case DURATION:{//colink is not do something
					cmpVal = strncmp(time,nextList->EnableTime,16);
					//HAL_Printf("[delay]cmpVal = %d time = %s nextList->EnableTime = %s\n",cmpVal,time,nextList->EnableTime);
					
					if((cmpVal >= 0)&&(nextList->timer_valid_flag)){
						nextList->startDodelay[1]--;
						
						if(nextList->startFlag == 1)
							nextList->endDoDelay[1]--;
						
						if(nextList->startDodelay[1] == 0){
							nextList->startDodelay[1] = nextList->startDodelay[0];
							memcpy(pTimerItem, nextList, sizeof(TimerList));
							nextList->startFlag = 1;
							//HAL_Printf("[%s] %d *valList = %d \n",__func__,__LINE__,*valList);
							mutex_unlock(&Timer_mutex);
							return 0;
						}
						
						if(nextList->endDoDelay[1] == 0){
							memcpy(pTimerItem, nextList, sizeof(TimerList));
							nextList->endDoDelay[1] = nextList->endDoDelay[0];
							nextList->startFlag = 0;
							//HAL_Printf("[%s] %d *valList = %d \n",__func__,__LINE__,*valList);
							mutex_unlock(&Timer_mutex);
							return 0;
						}
					}
				}break;
				case DELAY:{//延时器设备接收到的时间是未来执行动作的时间
					cmpVal = strncmp(time,nextList->EnableTime,16);	
					//HAL_Printf("[delay]cmpVal = %d time = %s nextList->EnableTime = %s\n",cmpVal,time,nextList->EnableTime);
					if((cmpVal >= 0)&&(nextList->timer_valid_flag)){
						memcpy(pTimerItem, nextList, sizeof(TimerList));
						//HAL_Printf("[%s] %d *valList = %d \n",__func__,__LINE__,*valList);
						mutex_unlock(&Timer_mutex);
						return 0;
						/*
						if(nextList->startDodelay[1])
							nextList->startDodelay[1]--;
						if(nextList->startDodelay[1] == 0){
							*valList = nextList->do_val;
							HAL_Printf("[%s] %d *valList = %d \n",__func__,__LINE__,*valList);
							mutex_unlock(&Timer_mutex);
							return 0;
						}
						*/
					}

				}break;
				default:					
					HAL_Printf("[Compare_Now_Time_do] type[%d] \n",nextList->type);
					break;
			}
			//nextList = nextList->next;
		//	ListCnt = ListCnt+1;
		}

		

		mutex_unlock(&Timer_mutex);
		return -1;
}

FLASH_FUNC void Create_TimerList()
{
	mutex_init(&Timer_mutex);
	hal_memset(pTimerArry,0,sizeof(TimerList)*TIMER_MAX_NUM);
	pTimerArryCnt = 0;
	flash_switch_timer_get();
}
FLASH_FUNC void Delete_TimerList()
{
	
	mutex_lock(&Timer_mutex);
	HAL_Printf("[Delete_TimerList] delete all ! %d  \n",sizeof(pTimerArry));
	hal_memset(pTimerArry,0,sizeof(TimerList)*TIMER_MAX_NUM);
	pTimerArryCnt = 0;
	mutex_unlock(&Timer_mutex);

}
FLASH_FUNC bool add_timer_node(TimerList *TListnode)
{

	TimerList complat;

	//u8 valList[32]={-1};
	if(TListnode == NULL || pTimerArryCnt > TIMER_MAX_NUM){
		HAL_Printf("[add_timer_node] pTimerArryCnt[%d] is too many  & valList[%d] is NULL \n",pTimerArryCnt,TListnode);
		return -1;
	}
	hal_memset(&complat,0,sizeof(TimerList));
	mutex_lock(&Timer_mutex);
	//HAL_Printf("[add_timer_node] +++\n");	
	hal_memcpy(&(pTimerArry[pTimerArryCnt]),TListnode,sizeof(TimerList));
	pTimerArry[pTimerArryCnt].timer_valid_flag = 1;
	//HAL_Printf("[add_timer_node] ---\n");
	pTimerArryCnt++;
	flash_switch_timer_save();
	/*
	for(nextList = &pTimerArry[0],ListCnt = 0;ListCnt < TIMER_MAX_NUM;ListCnt++,nextList = (&pTimerArry[ListCnt])){

		if(hal_memcmp(nextList,&complat,sizeof(TimerList) ) == 0){
			hal_memcpy(nextList,TListnode,sizeof(TimerList));
			pTimerArryCnt++;
			
			mutex_unlock(&Timer_mutex);
			HAL_Printf("\ncurrent timer List count is [%d]\n",pTimerArryCnt);
			
			return true;
		}

	}
	*/
     /*save timer to flash when timer changed*/
	
//	flash_ewlink_timer_get();
	mutex_unlock(&Timer_mutex);
	return false;
}
FLASH_FUNC bool delete_timer_node(char *EnableTime)
{
	TimerList *nextList = NULL;
	u8 ListCnt = 0;
	if(EnableTime == NULL){
		HAL_Printf("[delete_timer_node] [] & EnableTime[%d] is NULL \n",EnableTime);
		return -1;
	}
	mutex_lock(&Timer_mutex);
	
	flash_switch_timer_save();
#if 0
	for(nextList = &pTimerArry[0],ListCnt = 0;ListCnt < pTimerArryCnt;ListCnt++,nextList = &pTimerArry[ListCnt]){
		HAL_Printf("[%s] %d nextList->type = %d nextList->timer_valid_flag:%d ListCnt:%d \n",__func__,__LINE__,nextList->type,nextList->timer_valid_flag, ListCnt);
		switch(nextList->type)
		{
			case ONCE:{
				HAL_Printf("[%s] %d nextList->EnableTime = %s EnableTime = %s \n",__func__,__LINE__,nextList->EnableTime,EnableTime);
				if((hal_memcmp(nextList->EnableTime,EnableTime,16) <= 0)&&(nextList->timer_valid_flag)){
					HAL_Printf("[%s] %d nextList->timer_valid_flag:%d  \n",__func__,__LINE__, nextList->timer_valid_flag);
					hal_memset(nextList,0,sizeof(TimerList));
					HAL_Printf("[%s] %d nextList->timer_valid_flag:%d  \n",__func__,__LINE__, nextList->timer_valid_flag);
					for(;ListCnt < pTimerArryCnt;ListCnt++){
						if((ListCnt+1) < pTimerArryCnt){
							nextList = &(pTimerArry[ListCnt]);
							hal_memcpy(nextList,&pTimerArry[ListCnt+1],sizeof(TimerList));
							//
						}
						//ListCnt = ListCnt+1;
					}
					//hal_memset(&pTimerArry[ListCnt],0,sizeof(TimerList));
					pTimerArryCnt--;
					printf("save timer!!!\n");
					flash_switch_timer_save();
					mutex_unlock(&Timer_mutex);
					return true;
				}
				}break;
			case REPEAT:{ // 重复的不删除
				
				}break;
			case DURATION:{

				}break;
			case DELAY:{
				HAL_Printf("[%s] %d nextList->EnableTime = %s EnableTime = %s \n",__func__,__LINE__,nextList->EnableTime,EnableTime);
				if((hal_memcmp(nextList->EnableTime,EnableTime,16) <= 0)&&(nextList->timer_valid_flag)){
					//if(nextList->startDodelay[1] <= 0){
						hal_memset(nextList,0,sizeof(TimerList));
						//HAL_Printf("[%s] %d \n",__func__,__LINE__);
						for(;ListCnt < pTimerArryCnt;ListCnt++){
							if((ListCnt+1) < pTimerArryCnt){
								nextList = &(pTimerArry[ListCnt]);
								hal_memcpy(nextList,&nextList[ListCnt+1],sizeof(TimerList));
							}
						}
						pTimerArryCnt--;
						//hal_memset(&pTimerArry[ListCnt],0,sizeof(TimerList));
						flash_switch_timer_save();
						mutex_unlock(&Timer_mutex);
						return true;
					//}
				}
				}break;
			default:
				break;
				
		}
		

	}

#endif
	//HAL_Printf("[%s] %d \n",__func__,__LINE__);
	mutex_unlock(&Timer_mutex);
	return false;
}
//FLASH_FUNC bool delete_all_timer_node();
FLASH_FUNC void Timer_node_Info()
{

	TimerList *CurrentList = NULL;
	u8 ListCnt = 0;
	//u8 valList[32]={-1};
	u8 i = 0;
	//mutex_lock(&Timer_mutex);
	
	HAL_Printf("\ncurrent timer List count is [%d]\n",pTimerArryCnt);
	for(CurrentList = &(pTimerArry[0]),ListCnt = 0;ListCnt < pTimerArryCnt;ListCnt++,CurrentList = (&pTimerArry[ListCnt])){
		HAL_Printf("\n**********************************\n");
		HAL_Printf("*timer[%d] type:[%d] \n",ListCnt,CurrentList->type);
		HAL_Printf("*timer EnableTime:[%s] \n",CurrentList->EnableTime);
		HAL_Printf("*timer weekly:");
		for(i = 0 ; i < 8 ;i++){
			HAL_Printf("%d ",CurrentList->weekly[i]);
		}
		HAL_Printf("\n");
		HAL_Printf("*timer do_val:[%d] \n",CurrentList->do_val);
		HAL_Printf("*timer startDelay:[%d] startDo:[%d]\n",CurrentList->startDodelay[0],CurrentList->startDo);
		HAL_Printf("*timer endDelay:[%d] endtDo:[%d]\n",CurrentList->endDoDelay[0],CurrentList->endDo);
		HAL_Printf("**********************\n");
		//hal_sleep(100);
	}
	
	//mutex_unlock(&Timer_mutex);
	//return false;
}


/**
* Button polling callback handler.
* Judging and processing small lamps according to the detected key level.
*
* @param [in] pxTimer - Callback function parameters, this time empty.
* @return void.
*
* @author zhihuang.yu
* @date 2018.08.23

*/
#define KEY_PRESS 0
#define KEY_RELX 1

FLASH_FUNC void scanButtonTimerCallback(void *arg)
{
	static int32_t _last_key_state[MULTI_SWITH_PORT_NUM] ={ -1,-1,-1,-1};
	static uint32_t conut[MULTI_SWITH_PORT_NUM] = {0};
	struct system_timer * timer_id = GetTimerID(TIMER_CHECK_BUTTON_STATUS);
	uint32_t key_state = 0;	
	bool ApTouch =0;
	int out_let=0;


	for(out_let =0; out_let<MULTI_SWITH_PORT_NUM;out_let++){
		
		key_state = gpio_input_value(multi_switch.cur_switch_ctrls.outlet[out_let].button_gpio_idx); /**< Get the level of the button*/

		if(!multi_switch.cur_switch_ctrls.outlet[out_let].pin_enabled){
			continue ;
		}

		if(-1 == _last_key_state[out_let] && KEY_RELX == key_state)
		{
			continue ;
		}


		if(conut[out_let] > 50)
		{
			if (KEY_PRESS == key_state && KEY_PRESS == _last_key_state[out_let]) 
			{
				iot_printf("long press up\n");
			}
		}
		else if(conut[out_let] == 50)
		{
			if(!Alink_IsSmartconfigRun()){
				iot_printf("%s %d Alink_startSmartconfig\n",__func__,__LINE__);
				Alink_startSmartconfig();
				ApTouch = 1;
			}
		}
		else
		{
			if ((KEY_RELX == key_state) && (KEY_PRESS == _last_key_state[out_let]) )
			{
				iot_printf("short press up \n");
				if(Alink_IsSmartconfigRun()){
					Alink_stopSmartconfig();
				}

				iot_printf("VVVVVVVV press switch from %d\n",multi_switch.cur_switch_ctrls.outlet[out_let].on_off);
				Switch_on_off_control(!multi_switch.cur_switch_ctrls.outlet[out_let].on_off,out_let); //fixme, default the first
			}
		}

		if(KEY_PRESS == key_state)
		{
			conut[out_let]++;
		}
		else
		{
			conut[out_let] = 0;
		}

		_last_key_state[out_let] = key_state;
	}
	//printf("key_state %d conut %d\n",key_state,conut);
	//iot_printf("expire_timer %x\n",expire_timer);
	if(timer_id != NULL){
		if(ApTouch)/*锟斤拷锟斤拷*/
			System_timer_start(timer_id, 2000);
		else
			System_timer_start(timer_id, 100);
	}
}


/**
 * Create polling task timer to detect keys.
 *
 * @param [in] void.
 * @return void.
 *
 * @author zhihuang.yu
 * @date 2018.08.23
 */
FLASH_FUNC void startButtonScanTimer(void)
{
		
	if(expire_timer[TIMER_CHECK_BUTTON_STATUS]==NULL)
		expire_timer[TIMER_CHECK_BUTTON_STATUS] = System_timer_malloc(scanButtonTimerCallback, NULL);
		
	//timeout value is 100 ms.
	if(expire_timer[TIMER_CHECK_BUTTON_STATUS] != NULL){
		System_timer_start(expire_timer[TIMER_CHECK_BUTTON_STATUS], 100);
		iot_printf("timer start ! \n");
	}
}

