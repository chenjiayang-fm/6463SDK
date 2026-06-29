/*
 * sntp.c
 *
 *  Created on: 2018-9-11
 *      Author: eason.li
 */
#include "app_AT_cmd.h"

#include "app_wifi.h"
#include "debug.h"
#include "atbm_wifi_driver_api_export.h"
#include "hal.h"
#include "os_api.h"
#include "hmac_timer.h"
#include "sntp.h"
#include "light_timer.h"
#include "light_demo.h"
/*
#define AP_MODE   1
#define STA_MODE  0

struct System_timer * sntp_timer;

FLASH_FUNC void user_wifi_init()
{

	if((!atbm_wifi_is_iftype_station())&&(!atbm_wifi_is_iftype_p2p_client())) {
		iot_printf( "not support scan in AP mode, change to STA mode\n");
		atbm_wifi_change_mode(STA_MODE);
	}
	atbm_wifi_disconnect();
	atbm_wifi_set_config(WIFI_SSID, strlen(WIFI_SSID), WIFI_PASSWORD, strlen(WIFI_PASSWORD),KEY_WPA2, 0);
	atbmwifi_flash_param_wificonfig_change();
	atbm_wifi_connect_ap();
}

FLASH_FUNC int wifi_station_connect()
{
	atbmwifi_wait_connect();
	atbm_wifi_wait_get_ipaddr_ok();
	return TRUE;
}
*/
//static i = 1;
FLASH_FUNC u8 GetWeekDay(char *weekday,char *cWeekday)
{
	u8 uWeekday = 0;
	if(strncasecmp(weekday, "Mon", 3) == 0){
		uWeekday = 1;
		strcpy(cWeekday,"01");
	}else if(strncasecmp(weekday, "Tue", 3) == 0){
		uWeekday = 2;
		strcpy(cWeekday,"02");
	}else if(strncasecmp(weekday, "Wed", 3) == 0){
		uWeekday = 3;
		strcpy(cWeekday,"03");
	}else if(strncasecmp(weekday, "Thu", 3) == 0){
		uWeekday = 4;
		strcpy(cWeekday,"04");
	}else if(strncasecmp(weekday, "Fri", 3) == 0){
		uWeekday = 5;
		strcpy(cWeekday,"05");
	}else if(strncasecmp(weekday, "Sat", 3) == 0){
		uWeekday = 6;
		strcpy(cWeekday,"06");
	}else{
		uWeekday = 7;
		strcpy(cWeekday,"07");
	}

	return uWeekday;
}

FLASH_FUNC u8 GetMonth(char *Month,char *cMonth)
{
	u8 uMonth = 0;
	if(strncasecmp(Month, "Jan", 3) == 0){
		uMonth = 1;
		strcpy(cMonth,"01");
	}else if(strncasecmp(Month, "Feb", 3) == 0){
		uMonth = 2;
		strcpy(cMonth,"02");
	}else if(strncasecmp(Month, "Mar", 3) == 0){
		uMonth = 3;
		strcpy(cMonth,"03");
	}else if(strncasecmp(Month, "Apr", 3) == 0){
		uMonth = 4;
		strcpy(cMonth,"04");
	}else if(strncasecmp(Month, "May", 3) == 0){
		uMonth = 5;
		strcpy(cMonth,"05");
	}else if(strncasecmp(Month, "Jun", 3) == 0){
		uMonth = 6;
		strcpy(cMonth,"06");
	}else if(strncasecmp(Month, "Jul", 3) == 0){
		uMonth = 7;
		strcpy(cMonth,"07");
	}else if(strncasecmp(Month, "Aug", 3) == 0){
		uMonth = 8;
		strcpy(cMonth,"08");
	}else if(strncasecmp(Month, "Sep", 3) == 0){
		uMonth = 9;
		strcpy(cMonth,"09");
	}else if(strncasecmp(Month, "Oct", 3) == 0){
		uMonth = 10;
		strcpy(cMonth,"10");
	}else if(strncasecmp(Month, "Nov", 3) == 0){
		uMonth = 11;
		strcpy(cMonth,"11");
	}else{
		uMonth = 12;
		strcpy(cMonth,"12");
	}

	return uMonth;
}


FLASH_FUNC int get_current_time(u8 *uWeekday,u8 *uMonth,char *UtcTime)
{
	time_t time;
	char *pDate = NULL;

	char * pMonth;
	char *pDay;
	char *pTime;
	char *pYear;
	char Month[8]={0};
	char cMonth[3] = {0};

	//获取周时间
	
	char Weekday[8]={0};
	char cWeekday[3] = {0};

	//获取日期
	char Day[8]={0};
	//获取时间
	char CurTime[10]={0};
	//获取年份
	char Year[8]={0};
	
	int len;
	/*get ntp time and print converted date*/
	//int timezone = sntp_get_timezone();
	//iot_printf("current timezone:%d \n", timezone);
	time = sntp_get_current_timestamp();
	if (time == 0)
		return 0;
	pDate = sntp_get_real_time(time);
//	printf("time:%u  date:%s\n", time,pDate);

	pMonth = strchr(pDate, ' ');
		//printf("szDate:%s, szDate len:%d , pMonth len: %d \n", szDate, strlen(szDate), strlen(pMonth));
	len = pMonth - pDate;
	memset(Weekday, 0, sizeof(Weekday));
	memcpy(Weekday, pDate, len);
	*uWeekday = GetWeekDay(Weekday,cWeekday);
	//获取月份 get month
	pDay = strchr(pMonth + 1, ' ');
	len = pDay - (pMonth + 1);
	memset(Month, 0, sizeof(Month));
	memcpy(Month, pMonth + 1, len);
	*uMonth = GetMonth(Month,cMonth);
	//get day
	pTime = strchr(pDay + 1, ' ');
	len = pTime - (pDay + 1);
	memset(Day, 0, sizeof(Day));
	memcpy(Day, pDay + 1, len);
	//get time
	pYear = strchr(pTime + 1, ' ');
	len = pYear - (pTime + 1);
	memset(CurTime, 0, sizeof(CurTime));
	memcpy(CurTime, pTime + 1, 8);
	//get year
	memset(Year, 0, sizeof(Year));
	memcpy(Year, pYear + 1, 4);
	if(memcmp(Year,"2000",4) < 0){
		//iot_printf("[get_current_time] Year is[%s]",UtcTime);
		return -1;
	}
	sprintf(UtcTime,"%s-%s-%sT%s",Year,cMonth,Day,CurTime);
	//iot_printf("[get_current_time] UTC TIME is[%s],Year[%s]",UtcTime,Year);
	return 0;
}

FLASH_FUNC void user_sntp_init()
{

    /*Set ntp server*/
	sntp_setservername(0, "cn.ntp.org.cn");
	sntp_setservername(1, "us.pool.ntp.org");
	sntp_setservername(2, "cn.pool.ntp.org");
	//sntop_init
	sntp_init();
	/*Set time zone, here set as East 8 time zone, Beijing time*/
	sntp_set_timezone(0);

}

FLASH_FUNC void user_get_sntp_again()
{
	sntp_stop();
	mdelay(10);
	sntp_init();
}

FLASH_FUNC void user_set_sntp_time_zone(u8 zone)
{
	sntp_stop();
	mdelay(10);
	sntp_init();
	sntp_set_timezone(zone);
}
extern void Switch_on_off_Light(u8 status);

FLASH_FUNC void sntp_system_task()
{
	u8 week,month;
	char ret = -1,utcTime[20]={0};
	int loop = 10;
	TimerList stTimerItem;
	
	HAL_Printf("user_sntp_init\n");
	
	while((atbm_wifi_is_get_ipaddr_ok() != 1))
	{
		hal_sleep(1000);
	}	
	
	user_sntp_init();
	sntp_set_timezone(ALI_TIME_ZONE_OFFSET);
	sleep(2000);
	while(sntp_get_current_timestamp()==0){
		hal_sleep(5000);
		HAL_Printf("user_sntp_retry %d\n",10-loop);
		//sntp_set_timezone(0);
		user_get_sntp_again();
		if(loop--<0){
			HAL_Printf("sntp_get_current_timestamp error!!!!!!!!!\n");
			break;
		}
	}
	//Timer_node_Info();
	while(1){
		ret = get_current_time(&week,&month,utcTime);
		if((ret == 0) && (Compare_Now_Time_do(utcTime,week,month,&stTimerItem) == 0)){
			//HAL_Printf("[Timer work]:val = [%s] valList = %d outlet:%d\n",utcTime,valList[0], valList[1]);
			//do switch on off	
			TimerArrivalHandler(&stTimerItem);
			if (stTimerItem.type == REPEAT){
				hal_sleep(30000);
			}
			delete_timer_node(utcTime);
           // Timer_node_Info();
			//update timer on flash
		}		
		loop++;
		hal_sleep(30000);
		if(loop > 60*24*2){
			loop = 0;			
			user_get_sntp_again();
			HAL_Printf("user_set_sntp_time again\n");
		}
	}
}

FLASH_FUNC void sntp_system_thread(void)
{
	static sys_thread_t sntp_thread = NULL;
	Create_TimerList();
/*
	hal_thread_t 	thread; 
	thread.fn 		= sntp_system_task; 
	thread.name 		= "sntp_system_task";
	thread.stack_size 	= TASK_TCPIP_THREAD_STACK_SIZE; 
	thread.arg 		= NULL; 
	thread.prio 		= CONFIG_MAIN_TASK_PRIORITY;//CONFIG_TCPAPP_THREAD_PRIORITY;
	thread.task		= NULL;
	thread.ptos		= NULL;
	hal_create_thread(&thread);
*/
	if(sntp_thread == NULL)
		sntp_thread = sys_thread_new("sntp_task",sntp_system_task,NULL,TASK_TCPIP_THREAD_STACK_SIZE,CONFIG_MAIN_TASK_PRIORITY);
	
	
}