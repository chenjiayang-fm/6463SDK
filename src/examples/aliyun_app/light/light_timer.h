/*
 * colink_timer.h
 *
 *  Created on: 2018-9-26
 *      Author: zhihuang.yu
 */

#ifndef __LIGHT_TIMER_H_
#define __LIGHT_TIMER_H_

#define TIMER_MAX_NUM 8

typedef enum{
	TIMER_CHECK_KEY_STATUS = 0,
	TIMER_CHECK_AP_TOUCH = 1,
	TIMER_GET_UTC_TIME = 2

}TimerName; 

typedef enum{
	ONCE = 0,
	REPEAT,
	DURATION,
	DELAY
}EnableType;


struct TimerStruct{
	bool enabled; // 使能
	char type;	// 类型：单次 重复 循环EnableType
	bool timer_valid_flag;
	/*
		循环定时器 duration
		第一次：
		在EnableTime 的时间基础上每隔startDodelay的时间执行一下startDo
		在EnableTime 的时间基础上每隔startDodelay+endDoDelay的时间执行一下endDo

		第二次：
		在EnableTime 的时间基础上每隔startDodelay*2的时间执行一下startDo
		在EnableTime 的时间基础上每隔(startDodelay+endDoDelay)*2的时间执行一下endDo

		.....
	*/
	bool startDo;
	bool startFlag;
	bool endDo;
	int startDodelay[2]; 
	int endDoDelay[2];
	u8 weekly[8];// 重复定时  ，数组weekely[0]~weekly[6] 对应周日~周六，有就置一
	/*
		once 只有一次
		repeat 每周特定的时间执行一个动作
	*/
	bool do_val; //  on off 
	//int TimezoneOffset;
	unsigned short ColorTemperature;
	unsigned char  Brightness;
	//char Targets[20];
	unsigned char  WorkMode;
	unsigned char  LightMode;	
	//unsigned char u8OutletIdx;
	/*
		使能时间 , 
		如果是重复类型 时间需要转换 通过colinkSsprintf(EnableTime,"%2d:%d",hour,minitor);
	*/
	char EnableTime[20];
	
	
	
	struct TimerStruct *next;
	
};

typedef struct{
	uint32_t NodeCnt;
	struct TimerStruct *next;
}TimerListHeader;


typedef struct TimerStruct TimerList;



extern struct system_timer * expire_timer[TIMER_MAX_NUM];








FLASH_FUNC const struct system_timer *GetTimerID(TimerName num);

FLASH_FUNC void startKeyScanTimer(void);
FLASH_FUNC void ApTouchTimeoutCheck(void);
FLASH_FUNC void Get_UTC_time(void);





FLASH_FUNC char Compare_Now_Time_do(char *time,u8 week,u8 month,TimerList *pTimerItem);
FLASH_FUNC void Create_TimerList();
FLASH_FUNC void Delete_TimerList();
FLASH_FUNC bool add_timer_node(TimerList *TListnode);
FLASH_FUNC bool delete_timer_node(char *EnableTime);
FLASH_FUNC bool delete_all_timer_node();
FLASH_FUNC void Timer_node_Info();


#endif
