/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "hmac_timer.h"
#include "sntp.h"
#include "linked-list.h"
#include "os_alarm.h"
#include "uart/uart.h"

#include "app_flash_param.h"

struct flash_alarm_config {
	u16 valid;
	u16 alarm_type;
	int event;
	struct hal_alarm_tm time;	
};

struct flash_alarm_config_all {
	struct flash_alarm_config config[HAL_ALARM_MAX_NUM];	
};

struct flash_alarm_config_all g_alarm_config;

int hal_alarm_save2flash();

bool hal_alarm_compare(struct hal_alarm_tm *time1,struct hal_alarm_tm *time2);
FLASH_FUNC struct hal_alarm_tm * hal_get_current_real_date();

FLASH_FUNC static void hal_alarm_event(void *arg)
{
	struct flash_alarm_config * pconfig = (struct flash_alarm_config * )arg;
    uint32 time = hal_get_current_real_time();
	
	int event = (int) pconfig->event;
	iot_printf("hal_alarm_event:[%d]:%s\n", event,sntp_get_real_time(time));
	switch(event){
		case 1:
		iot_printf("����\n");
		break;
		case 2:
		iot_printf("����2\n");
		break;
		case 3:
		iot_printf("����\n");
		break;
		case 4:
		iot_printf("�ص�\n");
		break;
		case 5:
		iot_printf("����2\n");
		break;
		case 6:
		iot_printf("�ص�2\n");
		break;
	}
	pconfig->valid =0;
	hal_alarm_save2flash();
	return;
}

struct flash_alarm_config * hal_alarm_flash_config_get()
{
	int id =0;
	
	for(id=0;id<HAL_ALARM_MAX_NUM;id++){
		if(g_alarm_config.config[id].valid == BOOT_VALID_FLAG)
			continue;
		return &g_alarm_config.config[id];
	}
	return NULL;
	
}
int hal_alarm_flash_save_config(struct flash_alarm_config *pconfig,struct hal_alarm_tm * ptime,enum HAL_ALARM_PEROID_TYPE type,int event)
{
	
	pconfig->valid = BOOT_VALID_FLAG;
	pconfig->event = event;
	pconfig->alarm_type = type;
	memcpy(&pconfig->time,ptime,sizeof(struct hal_alarm_tm));

	return 0;
}


int hal_alarm_flash_save(struct hal_alarm_tm * ptime,enum HAL_ALARM_PEROID_TYPE type,int event)
{
	int id =0;
	struct flash_alarm_config *pconfig;
	
	for(id=0;id<HAL_ALARM_MAX_NUM;id++){
		if(g_alarm_config.config[id].valid == BOOT_VALID_FLAG)
			continue;
		pconfig = &g_alarm_config.config[id];
		pconfig->valid = BOOT_VALID_FLAG;
		pconfig->event = event;
		pconfig->alarm_type = type;
		memcpy(&pconfig->time,ptime,sizeof(struct hal_alarm_tm));
	}
	return 0;
}

int hal_alarm_save2flash()
{	
	int id =0;
	struct flash_alarm_config *pconfig;
	//struct hal_alarm_tm *time;
	flash_param_write(flash_info.flash_usr_data_section_addr,(u8 *)&g_alarm_config,sizeof(g_alarm_config));
	/*
	for(id=0;id<HAL_ALARM_MAX_NUM;id++){
		if(g_alarm_config.config[id].valid != BOOT_VALID_FLAG)
			continue;
		pconfig = &g_alarm_config.config[id];
		
		time = &pconfig->time;
		iot_printf("alarm_type %d next %d/%d/%d %d:%d:%d\n",pconfig->alarm_type,time->tm_year,time->tm_mon,time->tm_mday,time->tm_hour,time->tm_min,time->tm_sec);
	}*/
	return 0;
}

//�ڶ��β��ԣ���ȡflashʹ��flash�е�����
FLASH_FUNC void hal_alarm_flash_reset_init(void)
{	
	struct flash_alarm_config *pconfig;
	int id;
	int alarm_id;
	struct hal_alarm_tm * pCurrentTime;
	struct hal_alarm_tm *time;

	hal_sync_sntp();
	flash_read(flash_info.flash_usr_data_section_addr, &g_alarm_config, sizeof(struct g_alarm_config));
	//memcpy(&g_alarm_config,(void *)flash_info.flash_usr_data_section_addr,sizeof(g_alarm_config));
	pCurrentTime= hal_get_current_real_date();
	//iot_printf("hal_get_current_real_weekday() %d\n",hal_get_current_real_weekday());
	
	for(id=0;id<HAL_ALARM_MAX_NUM;id++){
		if(g_alarm_config.config[id].valid != BOOT_VALID_FLAG)
			continue;
		pconfig = &g_alarm_config.config[id];
		
		time = &pconfig->time;
		//iot_printf("alarm_type %d next %d/%d/%d %d:%d:%d\n",pconfig->alarm_type,time->tm_year,time->tm_mon,time->tm_mday,time->tm_hour,time->tm_min,time->tm_sec);
		if(pconfig->alarm_type == HAL_ALARM_NO_PEROID){ 		
			enum HAL_ALARM_PEROID_TYPE type ;
			if(pconfig->time.time_type == HAL_ALARM_DAY_TIME){
				type= HAL_ALARM_DAY_PEROID;
			}
			else if(pconfig->time.time_type == HAL_ALARM_MONTH_TIME){
				type= HAL_ALARM_MONTH_PEROID;
			}
			else if(pconfig->time.time_type == HAL_ALARM_WEEK_TIME){
				type= HAL_ALARM_WEEK_PEROID;
			}
			else /*if(pHalAlarmNext->time.time_type == HAL_ALARM_REALTIME)*/{
				if(hal_alarm_compare(&pconfig->time,pCurrentTime) == HAL_TRUE){
					iot_printf("goto __start_alarm!\n");
					//not change just continue
					goto __start_alarm;

				}
				else {
					//just drop alarm
					pconfig->valid=0;
					continue;
				}
			}
			//get the next alarm time
			hal_alarm_get_next_time(&pconfig->time,pCurrentTime,type);
		
		}
		else {
			//get the next alarm time
			hal_alarm_get_next_time(&pconfig->time,pCurrentTime,pconfig->alarm_type);
		}	

__start_alarm:
		alarm_id=hal_set_alarm(&pconfig->time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
		if(alarm_id <0){
			iot_printf("hal_set_alarm err(%d)!\n",alarm_id);
			pconfig->valid = 0;
		}		
	}
	
	hal_alarm_show();

}

//���ڲ���alarm �ϵ�֮�󱣴�alarm �ָ��Ĵ���
//��һ�β��ԣ���ʼ��alarm�����ұ��浽flash��
FLASH_FUNC void hal_alarm_flash_init(void)
{	
	struct hal_alarm_tm time;
	struct flash_alarm_config *pconfig;
	int alarm_id;
	
	//memcpy(&g_alarm_config,(void *)flash_info.flash_usr_data_section_addr,sizeof(g_alarm_config));


	hal_sync_sntp();
	iot_printf("hal_get_current_real_weekday() %d\n",hal_get_current_real_weekday());

	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,8,1,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,1);
		
	pconfig=hal_alarm_flash_config_get();
	hal_alarm_get_next_week_date(&time,0,8,2,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,2);
	
	pconfig=hal_alarm_flash_config_get();
	hal_alarm_get_next_week_date(&time,0,18,0,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,3);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,3);
	
	pconfig=hal_alarm_flash_config_get();
	hal_alarm_get_next_week_date(&time,0,20,0,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,4);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,4);
	
	pconfig=hal_alarm_flash_config_get();
	hal_alarm_get_next_week_date(&time,0,19,0,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,5);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,5);
	
	pconfig=hal_alarm_flash_config_get();
	hal_alarm_get_next_week_date(&time,0,20,1,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,6);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,6);

	
	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,12,15,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,1);
	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,12,10,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,2);
	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,12,9,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,3);
	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,12,5,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,4);
	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,12,20,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,5);
	pconfig=hal_alarm_flash_config_get();		
	hal_alarm_get_next_week_date(&time,1,12,7,0);
	alarm_id=hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_event,pconfig);
	if(alarm_id >=0) 
		hal_alarm_flash_save_config(pconfig,&time,HAL_ALARM_WEEK_PEROID,6);

	hal_alarm_save2flash();
	hal_alarm_show();
}



FLASH_FUNC static void hal_alarm_callfunc(void *arg)
{
	char *ptr = (char*)(arg);
	iot_printf("[SYS] hal_set_alarm2() success, %s\n", ptr);
	return;
}

FLASH_FUNC void hal_alarm_test(void)
{
	struct hal_alarm_tm time;

	hal_sync_sntp();
/*
	time.tm_year = 2018;
	time.tm_mon = 8;
	time.tm_mday= 20;
	time.tm_hour= 22;
	time.tm_min = 44;
	time.tm_sec = 0;
	iot_printf("hal_set_alarm 1:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_DAY_PEROID,hal_alarm_callfunc,"111");
	time.tm_year = 2018;
	time.tm_mon = 8;
	time.tm_mday= 21;
	time.tm_hour= 21;
	time.tm_min = 30;
	time.tm_sec = 0;
	iot_printf("hal_set_alarm2:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_DAY_PEROID,hal_alarm_callfunc,"222");
	time.tm_year = 2018;
	time.tm_mon = 8;
	time.tm_mday= 21;
	time.tm_hour= 19;
	time.tm_min = 55;
	time.tm_sec = 1;
	iot_printf("hal_set_alarm3:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_DAY_PEROID,hal_alarm_callfunc,"333");
	time.tm_year = 2018;
	time.tm_mon = 8;
	time.tm_mday= 21;
	time.tm_hour= 19;
	time.tm_min = 52;
	time.tm_sec = 1;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_DAY_PEROID,hal_alarm_callfunc,"444");
	time.tm_year = 2018;
	time.tm_mon = 8;
	time.tm_mday= 22;
	time.tm_hour= 0;
	time.tm_min = 21;
	time.tm_sec = 1;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_DAY_PEROID,hal_alarm_callfunc,"555");
	time.tm_year = 2018;
	time.tm_mon = 8;
	time.tm_mday= 21-7;
	time.tm_hour= 19;
	time.tm_min = 50;
	time.tm_sec = 1;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"666");
*/
	iot_printf("hal_get_current_real_weekday() %d\n",hal_get_current_real_weekday());
	hal_alarm_get_next_week_date(&time,1,0,1,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"111");
	iot_printf("hal_set_alarm1:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	hal_alarm_get_next_week_date(&time,2,0,2,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"211");
	iot_printf("hal_set_alarm2:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,3,0,3,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"311");
	iot_printf("hal_set_alarm3:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,4,0,4,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"411");
	iot_printf("hal_set_alarm4:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,5,0,5,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"511");
	iot_printf("hal_set_alarm5:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,6,0,6,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"611");
	iot_printf("hal_set_alarm6:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,7,0,7,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"711");
	iot_printf("hal_set_alarm7:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	hal_alarm_show();

	time.tm_year = 2018;
	time.tm_mon = 10;
	time.tm_mday= 1;
	time.tm_hour= 0;
	time.tm_min = 2;
	time.tm_sec = 1;
	//time.time_type = 1;

	iot_printf("====>hal_set_current_real_date:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_current_real_date(&time);
	iot_printf("hal_get_current_real_weekday() %d\n",hal_get_current_real_weekday());
	
	hal_alarm_show();
	
	hal_alarm_get_next_week_date(&time,1,2,1,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"121");
	iot_printf("hal_set_alarm1:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	hal_alarm_get_next_week_date(&time,2,2,2,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"221");
	iot_printf("hal_set_alarm2:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,3,2,3,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"321");
	iot_printf("hal_set_alarm3:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,4,2,4,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"421");
	iot_printf("hal_set_alarm4:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,5,2,5,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"521");
	iot_printf("hal_set_alarm5:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,6,2,6,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"621");
	iot_printf("hal_set_alarm6:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_get_next_week_date(&time,7,2,7,0);
	hal_set_alarm(&time,HAL_ALARM_WEEK_PEROID,hal_alarm_callfunc,"721");
	iot_printf("hal_set_alarm7:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	
	hal_alarm_show();

	time.tm_year = 2019;
	time.tm_mon = 1;
	time.tm_mday= 31;
	time.tm_hour= 19;
	time.tm_min = 50;
	time.tm_sec = 1;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_MONTH_PEROID,hal_alarm_callfunc,"801");
	
	time.tm_year = 2019;
	time.tm_mon = 1;
	time.tm_mday= 31;
	time.tm_hour= 19;
	time.tm_min = 52;
	time.tm_sec = 1;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_MONTH_PEROID,hal_alarm_callfunc,"802");
	
	time.tm_year = 2019;
	time.tm_mon = 1;
	time.tm_mday= 31;
	time.tm_hour= 19;
	time.tm_min = 12;
	time.tm_sec = 1;
	time.time_type = HAL_ALARM_REALTIME;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_NO_PEROID,hal_alarm_callfunc,"803");
	
	time.tm_year = 2019;
	time.tm_mon = 1;
	time.tm_mday= 31;
	time.tm_hour= 19;
	time.tm_min = 51;
	time.tm_sec = 10;
	time.time_type = HAL_ALARM_REALTIME;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_NO_PEROID,hal_alarm_callfunc,"804");
	
	time.tm_year = 2019;
	time.tm_mon = 2;
	time.tm_mday= 2;
	time.tm_hour= 19;
	time.tm_min = 51;
	time.tm_sec = 15;
	time.time_type = HAL_ALARM_MONTH_TIME;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_NO_PEROID,hal_alarm_callfunc,"805");

	time.tm_year = 2019;
	time.tm_mon = 2;
	time.tm_mday= 2;
	time.tm_hour= 19;
	time.tm_min = 51;
	time.tm_sec = 20;
	time.time_type = HAL_ALARM_WEEK_TIME;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_NO_PEROID,hal_alarm_callfunc,"806");

	
	time.tm_year = 2019;
	time.tm_mon = 1;
	time.tm_mday= 2;
	time.tm_hour= 19;
	time.tm_min = 51;
	time.tm_sec = 30;
	time.time_type = HAL_ALARM_DAY_TIME;
	iot_printf("hal_set_alarm4:<%d:%d:%d>\n",time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_alarm(&time,HAL_ALARM_NO_PEROID,hal_alarm_callfunc,"807");
	
	hal_alarm_show();

	time.tm_year = 2018;
	time.tm_mon = 11;
	time.tm_mday= 30;
	time.tm_hour= 19;
	time.tm_min = 51;
	time.tm_sec = 1;

	iot_printf("====>hal_set_current_real_date:<%d:%d:%d><%d:%d:%d>\n",time.tm_year,time.tm_mon,time.tm_mday,time.tm_hour,time.tm_min ,time.tm_sec );
	hal_set_current_real_date(&time);

	hal_alarm_show();


	return;
}

