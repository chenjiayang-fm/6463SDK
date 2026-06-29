/**************************************************************************************************************
 * altobeam iot switch demo app file 
 *
 * Copyright (c) 2019, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6431 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "app_flash_param.h"
#include "atbm_wifi_driver_api_export.h"
#include "cJSON.h"
#include "gpio.h"
#include "pin_mux.h"
#include "switch_demo.h"
#include "switch_timer.h"


#define NOT_USED_POINTER(X) (*(volatile typeof(X)*)&(X) = (X))

extern struct wifi_configure *hmac_cfg;
extern struct iot_device_param flash_user_key_bak;



#define POWER_SWITCH_ADDR_OFFSET	0x002000u	 //legacy
#define POWER_SWITCH_ADDR  (FLASH_USR_DATA_SECTION_ADDR + POWER_SWITCH_ADDR_OFFSET)

#define MULTI_SWITCH_ADDR_OFFSET	0x002000u	
#define MULTI_SWITCH_ADDR  (FLASH_USR_DATA_SECTION_ADDR + POWER_SWITCH_ADDR_OFFSET)

static enum smartconfig_state smartconfig_enable =SMART_CONFIG_IDEL;
STRUCT_MULTI_SIWTH  multi_switch;

FLASH_FUNC static void cbConnectLoss(void)
{
	//switchON();
	iot_printf("cbConnectLoss\n");
	set_Device_Current_State(STATUS_B);

}
FLASH_FUNC static void cbConnectFailEvent(void)
{
	iot_printf("cbConnectFailEvent \n");
	set_Device_Current_State(STATUS_B);
}



FLASH_FUNC static void  cbWifiConnect(void)
{
	iot_printf("WIFI_CONNECT_SUCCESS\n");
	set_Device_Current_State(STATUS_C);
}


FLASH_FUNC void SwitchSavetoFlash(STRUCT_MULTI_SIWTH  *pmulti_switch)
{		
	flash_sector_erase(MULTI_SWITCH_ADDR);
	flash_page_program(MULTI_SWITCH_ADDR,(UINT32*)pmulti_switch,sizeof(STRUCT_MULTI_SIWTH));
}

FLASH_FUNC void LoadSwitchFromFlash(void)
{	
	flash_read(MULTI_SWITCH_ADDR,(STRUCT_MULTI_SIWTH * )&multi_switch, sizeof(STRUCT_MULTI_SIWTH));
}
//{\"ch0\":18,\"ch1\":23,\"ch2\":19,\"ch3\":22,\"bt0\":3,\"bt1\":2,\"bt2\":12,\"bt3\":11,\"led\":14,\"led_on\":\"high\",\"ch_on\":\"high\"}
FLASH_FUNC  int ALinkSwitchLoadConfig(const char *str_swtich_ctrl)
{
	int ret = 0;
	const char *buffG;
	cJSON *root = NULL;
	cJSON * item_Switch=NULL;

	if(str_swtich_ctrl == NULL)
	{
	 iot_printf("ALinkLightControlLoadConfig: strLight_ctrl is NULL \n");
	 return -1;
	}

	iot_printf("str_swtich_ctrl %s\n",str_swtich_ctrl);

	/* Parse Root */
	root = cJSON_Parse(str_swtich_ctrl);
	if (root == NULL || !cJSON_IsObject(root)) {
	  iot_printf("JSON Parse Error");
	  return -1;
	}
	
	multi_switch.cur_switch_ctrls.outlet[0].pin_enabled = 0;
	multi_switch.cur_switch_ctrls.outlet[1].pin_enabled = 0;
	multi_switch.cur_switch_ctrls.outlet[2].pin_enabled = 0;
	multi_switch.cur_switch_ctrls.outlet[3].pin_enabled = 0;
	
	ret = 0;
	
	item_Switch = cJSON_GetObjectItem(root, "ch0");
	if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
		multi_switch.cur_switch_ctrls.outlet[0].pin_enabled= 0;
	}
	else {
		multi_switch.cur_switch_ctrls.outlet[0].outlet_gpio_idx = item_Switch->valueint;	
		multi_switch.cur_switch_ctrls.outlet[0].pin_enabled = 1;		
		
		item_Switch = cJSON_GetObjectItem(root, "bt0");
		if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
			ret= -1;
			goto __free;
		}
		else {
			multi_switch.cur_switch_ctrls.outlet[0].button_gpio_idx = item_Switch->valueint;	
		}
	}

	item_Switch = cJSON_GetObjectItem(root, "ch1");
	if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
		multi_switch.cur_switch_ctrls.outlet[1].pin_enabled= 0;
	}
	else {
		multi_switch.cur_switch_ctrls.outlet[1].outlet_gpio_idx = item_Switch->valueint;	
		multi_switch.cur_switch_ctrls.outlet[1].pin_enabled = 1;		
		
		item_Switch = cJSON_GetObjectItem(root, "bt1");
		if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
			ret= -1;
			goto __free;
		}
		else {			
			multi_switch.cur_switch_ctrls.outlet[1].button_gpio_idx = item_Switch->valueint;	
		 }
	}

	item_Switch = cJSON_GetObjectItem(root, "ch2");
	if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
		multi_switch.cur_switch_ctrls.outlet[2].pin_enabled= 0;
	}
	else {
		multi_switch.cur_switch_ctrls.outlet[2].outlet_gpio_idx = item_Switch->valueint;	
		multi_switch.cur_switch_ctrls.outlet[2].pin_enabled = 1;		
		
		item_Switch = cJSON_GetObjectItem(root, "bt2");
		if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
			ret= -1;
			goto __free;
		}
		else {			
			multi_switch.cur_switch_ctrls.outlet[2].button_gpio_idx = item_Switch->valueint;	
		 }
	}

	item_Switch = cJSON_GetObjectItem(root, "ch3");
	if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
		multi_switch.cur_switch_ctrls.outlet[3].pin_enabled= 0;
	}
	else {
		multi_switch.cur_switch_ctrls.outlet[3].outlet_gpio_idx = item_Switch->valueint;	
		multi_switch.cur_switch_ctrls.outlet[3].pin_enabled = 1;		
		
		item_Switch = cJSON_GetObjectItem(root, "bt3");
		if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
			ret= -1;
			goto __free;
		}
		else {				
			multi_switch.cur_switch_ctrls.outlet[3].button_gpio_idx = item_Switch->valueint;	
		 }
	}
	
	item_Switch = cJSON_GetObjectItem(root, "led");
	if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {		
		ret= -1;
		goto __free;
	}
	else {
		multi_switch.led_gpio_idx =  item_Switch->valueint;		 
		item_Switch = cJSON_GetObjectItem(root, "led_on");
		if (item_Switch == NULL || !cJSON_IsString(item_Switch)) {		
			ret= -1;
			goto __free;
		}
		else {
			 buffG	= item_Switch->valuestring;
			 if(buffG){
				 if(0 == strcmp(buffG , "high"))
				 {
					multi_switch.led_gpio_polarity = switch_pin_high_on;
				 }
				 else
				 {				 
					multi_switch.led_gpio_polarity = switch_pin_low_on;	 
				 }
				 iot_printf("led_gpio_polarity  %d \n",multi_switch.led_gpio_polarity);
			 }
			 else {			 
				 ret= -1;
				 goto __free;
			 }
		}
	}

	item_Switch = cJSON_GetObjectItem(root, "ch_on");
	if (item_Switch == NULL || !cJSON_IsString(item_Switch)) {		
		
		ret= -1;
		goto __free;
	}
	else {
		 buffG	= item_Switch->valuestring;
		 if(buffG){
			 if(0 == strcmp(buffG , "high"))
			 {
				multi_switch.cur_switch_ctrls.outlet[0].pin_polarity	= switch_pin_high_on;
				multi_switch.cur_switch_ctrls.outlet[1].pin_polarity	= switch_pin_high_on;
				multi_switch.cur_switch_ctrls.outlet[2].pin_polarity	= switch_pin_high_on;
				multi_switch.cur_switch_ctrls.outlet[3].pin_polarity	= switch_pin_high_on;	 
				 
			 }
			 else
			 {				 
				 multi_switch.cur_switch_ctrls.outlet[0].pin_polarity	 = switch_pin_low_on;
				 multi_switch.cur_switch_ctrls.outlet[1].pin_polarity	 = switch_pin_low_on;
				 multi_switch.cur_switch_ctrls.outlet[2].pin_polarity	 = switch_pin_low_on;
				 multi_switch.cur_switch_ctrls.outlet[3].pin_polarity	 = switch_pin_low_on;	 
			 }
			 iot_printf("outlet pin_polarity %d \n",multi_switch.cur_switch_ctrls.outlet[0].pin_polarity);
		 }
		 else {			 
			 ret= -1;
			 goto __free;
		 }
	}
	
	multi_switch.valid = BOOT_VALID_FLAG;

__free:
	 //SwitchSavetoFlash(&multi_switch);  
	 cJSON_Delete(root);
 	  
	 return ret;
 
}

//{"product_key": "a1gfWyNUYDY", "device_name": "test7", "device_secret": "BAKUZLoTeILI1wf27CXzPo9aJQilJZa5"} 
FLASH_FUNC  int ALinkSwitchLoadKey(const char *str_swtich_ctrl)
{
	int ret = 0;
	const char *buffG;
	cJSON *root = NULL;
	cJSON * item_Switch=NULL;

	if(str_swtich_ctrl == NULL)
	{
		iot_printf("ALinkLightControlLoadConfig: strLight_ctrl is NULL \n");
		return -1;
	}

	iot_printf("str_swtich_ctrl %s\n",str_swtich_ctrl);

	/* Parse Root */
	root = cJSON_Parse(str_swtich_ctrl);
	if (root == NULL || !cJSON_IsObject(root)) {
		iot_printf("JSON Parse Error");
		return -1;
	}
	ret = 0;
	item_Switch = cJSON_GetObjectItem(root, "product_key");
	if (item_Switch == NULL || !cJSON_IsString(item_Switch)) {		
		//light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_Switch->valuestring;
		 iot_printf("SetProductKey %s\n",buffG);
		 HAL_SetProductKey(buffG);
	}
	
	item_Switch = cJSON_GetObjectItem(root, "device_name");
	if (item_Switch == NULL || !cJSON_IsString(item_Switch)) {		
		//light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_Switch->valuestring;
		 iot_printf("device_name %s\n",buffG);
		 HAL_SetDeviceName(buffG);
	}
	
	item_Switch = cJSON_GetObjectItem(root, "device_secret");
	if (item_Switch == NULL || !cJSON_IsString(item_Switch)) {		
	//	light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_Switch->valuestring;
		 iot_printf("device_secret %s\n",buffG);
		 HAL_SetDeviceSecret(buffG);
	}

	 //SwitchSavetoFlash(&multi_switch);  
	 cJSON_Delete(root);

		//product secret
	 HAL_SetProductSecret(SWITCH_PRODUCT_SECRET);

	  
	 return ret;
 
}


/**
* Turn on the small lamp processing function.
* Turn on the lights and change the variables that represent the status of the lights.
* @param [in] void.
* @return void.
*
* @author zhihuang.yu
* @date 2018.08.23
*/
FLASH_FUNC void led_switchON(void)
{	
	gpio_output_value(LED_PIN, (multi_switch.led_gpio_polarity == switch_pin_high_on));
}


/**
* Turn off the small lamp processing function.
* Turn off the lights and change the variables that represent the status of the lights.
* @param [in] void.
* @return void.
*
* @author zhihuang.yu
* @date 2018.08.23
*/
FLASH_FUNC void led_switchOFF(void)
{	
	gpio_output_value(LED_PIN,!(multi_switch.led_gpio_polarity == switch_pin_high_on));
}

FLASH_FUNC  void TimerArrivalHandler(TimerList *pstTimerItem)
{
	u8 outletIdx = 0;
	
	multi_switch.cur_switch_ctrls.outlet[outletIdx].on_off = pstTimerItem->do_val;
	
	if(multi_switch.cur_switch_ctrls.outlet[outletIdx].pin_enabled)
	{	
		if(multi_switch.cur_switch_ctrls.outlet[outletIdx].pin_polarity == switch_pin_high_on)
		{
			gpio_output_value(multi_switch.cur_switch_ctrls.outlet[outletIdx].outlet_gpio_idx, multi_switch.cur_switch_ctrls.outlet[outletIdx].on_off);
		}
		else
		{
			gpio_output_value(multi_switch.cur_switch_ctrls.outlet[outletIdx].outlet_gpio_idx, (1 - multi_switch.cur_switch_ctrls.outlet[outletIdx].on_off));
		}			
		  
	}

	SwitchSavetoFlash((STRUCT_MULTI_SIWTH *)&multi_switch);
	//LoadMultISwitchControlStatus();		
}

FLASH_FUNC int SwitchNetPostJson(char *buffer)
{
	static u8 switch1_on_off = 0;
	if (multi_switch.cur_switch_ctrls.outlet[0].on_off != switch1_on_off)
	{
		switch1_on_off = multi_switch.cur_switch_ctrls.outlet[0].on_off;
		sprintf(buffer,"{\"PowerSwitch\":%d}",multi_switch.cur_switch_ctrls.outlet[0].on_off);
		return 0;
	}
	return -1;
}
FLASH_FUNC  void SwitchTimerSetJson(const cJSON *timers_p)
{
	TimerList TimerNode;
	char *RepeatStr = NULL;
	char WeekStr[128];
	cJSON *one_timer_p = NULL;
	cJSON *timer_do_p = NULL;
	cJSON *timer_startDo_p = NULL;
	cJSON *timer_endDo_p = NULL;
	cJSON *json_temp_p = NULL;
	uint8_t timer_num = 0;
	uint8_t i = 0;
	char *pjson_temp_p = NULL;
	int welen, len;
	int year,mon,day,hour,min,sec,minsec;

	HAL_Printf("len = %d \n",sizeof(TimerNode));
	hal_memset(&TimerNode,0,sizeof(TimerList));
	if(timers_p == NULL){
		HAL_Printf("LightTimerSetJson: timers_ps is NULL \n");
		return;
	}


	//HAL_Printf("[colinkTimerSet],timer_p:[%s],json_root:[%d] \n",timers_p,timers_p);
	timer_num = cJSON_GetArraySize(timers_p);
	//Console_SetPolling(1);
	HAL_Printf("[LightTimerSetJson]timer_num = %d\n",timer_num);
	//Console_SetPolling(0);
	//{"LocalTimer":[{"Timer":"4 2 * * *","PowerSwitch":1,"Enable":1,"IsValid":1},{"Timer":"2 2 * * 2","PowerSwitch":1,"Enable":1,"IsValid":1},{"PowerSwitch":0,"Timer":"","Enable":0,"IsValid":0},{"PowerSwitch":0,"Timer":"","Enable":0,"IsValid":0}]}
	Delete_TimerList();
	
	if(timer_num > TIMER_MAX_NUM){
		timer_num = TIMER_MAX_NUM;
	}
	
	for (i = 0; i < timer_num; i++)
	{
		one_timer_p = cJSON_GetArrayItem(timers_p, i);		

		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "IsValid");
		if(json_temp_p)
			TimerNode.timer_valid_flag = json_temp_p->valueint;
		else 
			TimerNode.timer_valid_flag = 0;
		
		HAL_Printf("IsValid %d ",TimerNode.timer_valid_flag);
		if(TimerNode.timer_valid_flag ==0)
			continue;		

		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "Enable");
		if(json_temp_p)
			TimerNode.enabled = json_temp_p->valueint;
		else
			TimerNode.enabled =0;
		HAL_Printf("Enable %d ",TimerNode.enabled);
		if(TimerNode.enabled ==0)
			continue;	
		
		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "PowerSwitch");
		if(json_temp_p)
			TimerNode.do_val = json_temp_p->valueint;
		else
			TimerNode.do_val = multi_switch.cur_switch_ctrls.outlet[0].on_off;
		
		HAL_Printf("PowerSwitch %d ",TimerNode.do_val);

		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "Timer");
		if(json_temp_p)
		{
			if (strstr(json_temp_p->valuestring, "* *"))
			{
				if (strstr(json_temp_p->valuestring, "* * *"))
				{
					TimerNode.type = ONCE;
					sscanf(json_temp_p->valuestring,"%d %d * * *",&min,&hour); 	
					HAL_Printf("[ONCE]hour = %d , min = %d ",hour,min);
				
				}else
				{

					TimerNode.type = REPEAT;
					sscanf(json_temp_p->valuestring,"%d %d * * %s",&min,&hour,WeekStr); 	
					HAL_Printf("[REPEAT]hour = %d , min = %d , WeekStr = %s ",hour,min,WeekStr);
						
					len = strlen(WeekStr);
					for(welen = 0;welen < len;welen+=2){
						TimerNode.weekly[WeekStr[welen]-0x30] = 1;
					}
				}
				hal_memset(WeekStr,0,16);
				if(hour < 10 && min < 10){
					sprintf(WeekStr,"0%d:0%d",hour,min);
				}else if(hour >= 10 && min >= 10){
					sprintf(WeekStr,"%d:%d",hour,min);
				}else if(hour >= 10 && min < 10){
					sprintf(WeekStr,"%d:0%d",hour,min);
				}else if(hour < 10 && min >= 10){
					sprintf(WeekStr,"0%d:%d",hour,min);
				}
				memcpy(TimerNode.EnableTime,WeekStr,5);
			}
			
		}
		if(TimerNode.enabled && TimerNode.timer_valid_flag){
			add_timer_node(&TimerNode);
		}
		hal_memset(&TimerNode,0,sizeof(TimerList));
		
	}

	//HAL_Printf("[%s]%d \n",__func__,__LINE__);
	//Timer_node_Info();
	//Timer_node_Info();

}
static void *switchCountDownListTimer = NULL;
static u32 switchCountDownListpower = 0;

void switch_CountDownList(void *param)
{
	multi_switch.cur_switch_ctrls.outlet[0].on_off = (u8)switchCountDownListpower;
	iot_printf("PowerSwitch: %d", switchCountDownListpower);
	
	multi_switch_control((STRUCT_MULTI_SWITCH_CONTROL*)&(multi_switch.cur_switch_ctrls));
	SwitchSavetoFlash((STRUCT_MULTI_SIWTH *)&multi_switch);
}

//{"PowerSwitch":1}
FLASH_FUNC int SwitchNetSetJson(char *request)
{
	cJSON *root = NULL;
	cJSON * item_Switch=NULL;
	cJSON * item_Contents=NULL;
	u32 sec = 0;
	u8 content[128];

	iot_printf("SwitchNetSetJson\n");
	/* Parse Root */
	root = cJSON_Parse(request);
	if (root == NULL || !cJSON_IsObject(root)) {
		iot_printf("JSON Parse Error");
		return -1;
	}
	item_Switch = cJSON_GetObjectItem(root, "PowerSwitch");
	if (item_Switch == NULL || !cJSON_IsNumber(item_Switch)) {
	 
	}
	else {
		//light_power_off
		multi_switch.cur_switch_ctrls.outlet[0].on_off = item_Switch->valueint;
		iot_printf("PowerSwitch: %d", item_Switch->valueint);
		
		multi_switch_control((STRUCT_MULTI_SWITCH_CONTROL*)(&multi_switch.cur_switch_ctrls));
		SwitchSavetoFlash((STRUCT_MULTI_SIWTH *)&multi_switch);
	}
	//{"CountDownList":{"Target":"PowerSwitch","Contents":"PowerSwitch-0-1-3660-1560397868991","PowerSwitch":0}}
	item_Switch = cJSON_GetObjectItem(root, "CountDownList");
	if (item_Switch != NULL) {
		item_Contents = cJSON_GetObjectItemCaseSensitive(item_Switch, "Contents");
		if (item_Contents){		
			if (item_Contents->valuestring != "")
			{
				sscanf(item_Contents->valuestring, "PowerSwitch-%d-1-%d-%s", &switchCountDownListpower, &sec, content);
				if (switchCountDownListTimer == NULL) {
					switchCountDownListTimer = HAL_Timer_Create("CountDownList", (void (*)(void *))switch_CountDownList, NULL);
				}
				if (switchCountDownListTimer) {
					HAL_Timer_Stop(switchCountDownListTimer);
					HAL_Timer_Start(switchCountDownListTimer, sec * 1000);
				}
				iot_printf("switchpower=%d,sec=%d\n",switchCountDownListpower, sec);
			}else
			{
				if (switchCountDownListTimer) {
					HAL_Timer_Stop(switchCountDownListTimer);
				}
			}
		}
		else {
			iot_printf("Saturation: ERR\n");
			goto __free;
		}
	}


	item_Switch = cJSON_GetObjectItem(root, "LocalTimer");
	if (item_Switch != NULL) {
		SwitchTimerSetJson(item_Switch);
	}
__free:

	cJSON_Delete(root);
	return 0;
}

/*
Function: multi_switch_control

description:
GPIO PIN control according to parsed control structure light_ctrl
light_ctrl is parsed from configuration JSON message from server.
this API is common PIN control API for all lights.
*/
FLASH_FUNC int multi_switch_control(STRUCT_MULTI_SWITCH_CONTROL *pswitch_ctrl)
{
	unsigned char u8Iter = 0;


	for(u8Iter = 0; u8Iter < MULTI_SWITH_PORT_NUM; u8Iter++)
	{ 
	   if(pswitch_ctrl->outlet[u8Iter].pin_enabled)
		{
			if(pswitch_ctrl->outlet[u8Iter].pin_polarity == switch_pin_high_on)
			{
				iot_printf("outlet_gpio_idx[%d]=%d,on_off %d\n",u8Iter,pswitch_ctrl->outlet[u8Iter].outlet_gpio_idx,pswitch_ctrl->outlet[u8Iter].on_off);
				gpio_output_value(pswitch_ctrl->outlet[u8Iter].outlet_gpio_idx,  pswitch_ctrl->outlet[u8Iter].on_off);
			}
			else
			{
				iot_printf("outlet_222idx[%d]=%d,on_off %d\n",u8Iter,pswitch_ctrl->outlet[u8Iter].outlet_gpio_idx,pswitch_ctrl->outlet[u8Iter].on_off);
				gpio_output_value(pswitch_ctrl->outlet[u8Iter].outlet_gpio_idx, (1-(pswitch_ctrl->outlet[u8Iter].on_off)));
			}
		}
	}

	return 0;
}





FLASH_FUNC void Switch_on_off_control(u8 status, u8 outletIdx)
{
	multi_switch.cur_switch_ctrls.outlet[outletIdx].on_off = status;
	if(multi_switch.cur_switch_ctrls.outlet[outletIdx].pin_enabled)
	{	
		if(multi_switch.cur_switch_ctrls.outlet[outletIdx].pin_polarity == switch_pin_high_on)
		{
			gpio_output_value(multi_switch.cur_switch_ctrls.outlet[outletIdx].outlet_gpio_idx, multi_switch.cur_switch_ctrls.outlet[outletIdx].on_off);
		}
		else
		{
			gpio_output_value(multi_switch.cur_switch_ctrls.outlet[outletIdx].outlet_gpio_idx, (1 - multi_switch.cur_switch_ctrls.outlet[outletIdx].on_off));
		}		
		  
	}
	SwitchSavetoFlash((STRUCT_MULTI_SIWTH *)&multi_switch);
}



/**
* Initialize button and small light.
*
* @param [in] void.
* @return void.
*
* @author zhihuang.yu
* @date 2018.08.23

*/
void multi_switch_init()
{
	iot_printf("multi_switch_init \n");
	multi_switch.cur_switch_ctrls.outlet[0].outlet_gpio_idx = OUTLET_1_PIN;
	multi_switch.cur_switch_ctrls.outlet[1].outlet_gpio_idx = OUTLET_2_PIN;
	multi_switch.cur_switch_ctrls.outlet[2].outlet_gpio_idx = OUTLET_3_PIN;
	multi_switch.cur_switch_ctrls.outlet[3].outlet_gpio_idx = OUTLET_4_PIN;
	multi_switch.cur_switch_ctrls.outlet[0].pin_enabled   = 1;
	multi_switch.cur_switch_ctrls.outlet[1].pin_enabled   = 0;
	multi_switch.cur_switch_ctrls.outlet[2].pin_enabled   = 0;
	multi_switch.cur_switch_ctrls.outlet[3].pin_enabled   = 0;
	//multi_switch.cur_switch_ctrls.outlet[0].pin_polarity	  = switch_pin_high_on;
	//multi_switch.cur_switch_ctrls.outlet[1].pin_polarity	  = switch_pin_high_on;
	//multi_switch.cur_switch_ctrls.outlet[2].pin_polarity	  = switch_pin_high_on;
	//multi_switch.cur_switch_ctrls.outlet[3].pin_polarity	  = switch_pin_high_on;
	//for LED simulator, LED low level, light on...
	multi_switch.cur_switch_ctrls.outlet[0].pin_polarity	= switch_pin_low_on;
	multi_switch.cur_switch_ctrls.outlet[1].pin_polarity	= switch_pin_low_on;
	multi_switch.cur_switch_ctrls.outlet[2].pin_polarity	= switch_pin_low_on;
	multi_switch.cur_switch_ctrls.outlet[3].pin_polarity	= switch_pin_low_on;

	//led status, wifi online status.		
	multi_switch.led_gpio_idx = SWITCH_LED_PIN;
	multi_switch.led_gpio_polarity = switch_pin_low_on;
	multi_switch.valid = BOOT_VALID_FLAG;
}

FLASH_FUNC void Switch_power_up_control()
{
	uint8 u8Iter = 0;
	int ret = 0;

	
	/*multi switch keyAndLedInit*/
	iot_printf("LoadSwitchFromFlash first!\r\n");
	LoadSwitchFromFlash();		

	iot_printf("XXXX Load CurrentStatus:%d %d\n", multi_switch.cur_switch_ctrls.outlet[0].on_off, multi_switch.cur_switch_ctrls.outlet[1].on_off);


   /*read pin mux from flash and parse pin mux.*/
   //if(multi_switch.valid != BOOT_VALID_FLAG)
   {
		ret = ALinkSwitchLoadConfig(PRODUCT_PIN_MAP);
		if(ret<0)
		{
			multi_switch_init();
			iot_printf("error in ParseProductPinMux!\n");
		}
		multi_switch.valid = BOOT_VALID_FLAG;
   	}
    

	for(u8Iter = 0; u8Iter < MULTI_SWITH_PORT_NUM; u8Iter++)
	{ 
		if(multi_switch.cur_switch_ctrls.outlet[u8Iter].pin_enabled)
		{
			iot_printf("outlet_gpio_idx[%d] %d\n",u8Iter,multi_switch.cur_switch_ctrls.outlet[u8Iter].outlet_gpio_idx);
			gpio_set_pin_func(multi_switch.cur_switch_ctrls.outlet[u8Iter].outlet_gpio_idx, GPIO_FUNC);			
			gpio_output_config(multi_switch.cur_switch_ctrls.outlet[u8Iter].outlet_gpio_idx);	
			gpio_pull_value(multi_switch.cur_switch_ctrls.outlet[u8Iter].outlet_gpio_idx,0);

			iot_printf("button_gpio_idx[%d] %d\n",u8Iter,multi_switch.cur_switch_ctrls.outlet[u8Iter].button_gpio_idx);
			gpio_set_pin_func(multi_switch.cur_switch_ctrls.outlet[u8Iter].button_gpio_idx, GPIO_FUNC);
			gpio_input_config(multi_switch.cur_switch_ctrls.outlet[u8Iter].button_gpio_idx);
			gpio_pull_value(multi_switch.cur_switch_ctrls.outlet[u8Iter].button_gpio_idx,1);
		}
	}	
	gpio_set_pin_func(multi_switch.led_gpio_idx  , GPIO_FUNC);
	gpio_output_config(multi_switch.led_gpio_idx);
	gpio_pull_value(multi_switch.led_gpio_idx  ,1);
	led_switchON();

	 
	multi_switch_control((STRUCT_MULTI_SWITCH_CONTROL*)(&multi_switch.cur_switch_ctrls));
	//iot_printf("up control done CurrentStatus:%d %d\n", multi_switch.cur_switch_ctrls.outlet[0].on_off, multi_switch.cur_switch_ctrls.outlet[1].on_off);

	startButtonScanTimer();
	LedStatusDisplay();

}
/*
wifi disconnect 			---> led off
wifi connect 			---> led on
wifi smartconfig 		---> fast flicker
wifi connect /intelnet off	---> slow flicker
*/
void switch_smartconfig_led()
{
	static int i=0;
	if(++i&1){
		led_switchOFF();
	}
	else {
		led_switchON();
	}
}


status_string status_str[] = {
	{STATUS_A,"STATUS_A"},
	{STATUS_B,"STATUS_B"},
	{STATUS_C,"STATUS_C"},
	{STATUS_D,"STATUS_D"},
	{STATUS_E,"STATUS_E"},
	{STATUS_F,"STATUS_F"},
	{NULL_STATUS,"NULL_STATUS"}
};


void device_string(DEV_STATUS status)
{
	int stat = 0;
	for(;stat < NULL_STATUS;stat++){
		if(status_str[stat].status == status){	
			iot_printf("Now Current status is [%s] \n",status_str[stat].buffer);
			return;
		}
	}
	iot_printf("[ %s ] Now Current status is [%s] \n",__func__, status_str[stat].buffer);
}	

static DEV_STATUS DeviceState = NULL_STATUS;

FLASH_FUNC void set_Device_Current_State(DEV_STATUS val)
{

	device_string(val);
	DeviceState = val;

}

FLASH_FUNC DEV_STATUS get_Device_Current_State(void)
{
	return DeviceState;
}

FLASH_FUNC void LedStatusDisplayTask(void)
{
	DEV_STATUS CurrentStatus,old_status = NULL_STATUS;
	int loop=0;
	int st_bck=0;
	while(1){
		CurrentStatus = get_Device_Current_State();
		if((st_bck != CurrentStatus)||(loop++>200)){
			st_bck = CurrentStatus;
			loop=0;
			iot_printf("CurrentStatus:%d %s\n", CurrentStatus,status_str[CurrentStatus].buffer);
		}
		switch(CurrentStatus)
		{
		case STATUS_A:{            //online
			led_switchON();     
			//power_switchON(); //need power switch on?
			// colinkPrintf("LedStatusDisplayTask : now is STATUS_A \n");
					  }break;
		case STATUS_B:{            //quick flcker, not connected with AP
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(30);
			led_switchOFF();
			hal_sleep(100);
			//colinkPrintf("LedStatusDisplayTask : now is STATUS_B \n");
					  }break;
		case STATUS_C:{            //double flicker, not connected with host.
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(100);
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(100);
			led_switchOFF();
			hal_sleep(100);
			//colinkPrintf("LedStatusDisplayTask : now is STATUS_C \n");
					  }break;
		case STATUS_D:{         //slow flocker, ssid not set.
			led_switchOFF();
			hal_sleep(500);
			led_switchON();
			hal_sleep(500);
			led_switchOFF();
			hal_sleep(500);
			//colinkPrintf("LedStatusDisplayTask : now is STATUS_D \n");
					  }break;
		case STATUS_E:{           //upgrade mode
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(100);
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(100);
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(100);
			led_switchOFF();
			hal_sleep(100);
			//colinkPrintf("LedStatusDisplayTask : now is STATUS_E \n");
					  }break;
		case STATUS_F:{               //flicker, configure
			led_switchOFF();
			hal_sleep(100);
			led_switchON();
			hal_sleep(100);
			//colinkPrintf("LedStatusDisplayTask : now is STATUS_F \n");
					  }break;
		default:{
			//colinkPrintf("LedStatusDisplayTask : now is NULL_STATUS \n");
			hal_sleep(500);
				}break;

		}
		//old_status = CurrentStatus;
		hal_sleep(300);

	}

}

FLASH_FUNC void LedStatusDisplay(void)
{
	hal_thread_t 	thread; 
	thread.fn 		= LedStatusDisplayTask; 
	thread.name 		= "LedStatusDisplayTask";
	thread.stack_size 	= 512; 
	thread.arg 		= NULL; 
	thread.prio 		= configGPIO_TASK_PRIORITY;//CONFIG_TCPAPP_THREAD_PRIORITY;
	thread.task		= NULL;
	thread.ptos		= NULL;
	hal_create_thread(&thread);
}

FLASH_FUNC void  Alink_smart_monitor_thread(void *param)
{
	int timeout=0;
	unsigned int time_ms, timestamp_ms;
	enum HAL_SLEEP_MODE sleep_back=hal_get_sleep_mode();
	NOT_USED_POINTER(param);
	time_ms = hal_time_get();
	hal_set_sleep_mode(HAL_NO_SLEEP);

	set_Device_Current_State(STATUS_B);
	while(smartconfig_enable==SMART_CONFIG_RUNNING)  //atbm_wifi_wait_get_ipaddr_ok is 10s blocking function.
	{
		if((atbm_wifi_is_get_ipaddr_ok()))  //atbm_wifi_wait_get_ipaddr_ok is blocking function.
		{
			iot_printf("ew smartconfig_notify..sleep_back %d.\n",sleep_back);
			hal_set_sleep_mode(sleep_back);
			smartconfig_enable = SMART_CONFIG_IDEL;			
			return;
		}
		timeout++;
		hal_sleep(10);
		
		timestamp_ms = hal_time_get();
		//iot_printf("smartconfig_timeout i:%d time:%d...\n", i, timestamp_ms);
		
		if(timestamp_ms > (time_ms + 180000))
		{
			break;
		}
	}
	smartconfig_enable = SMART_CONFIG_STOPING;

	awss_stop();
	iot_printf("smartconfig_timeout...\n");
	
	//reconnect last connect AP if smartconfig fail
	if(atbm_wifi_is_connect_ok()==0){
		atbm_wifi_connect_ap();
	}	
	while(atbm_wifi_is_get_ipaddr_ok() != 1)
	{
		hal_sleep(1000);
	}	
	solo_example();
	smartconfig_enable = SMART_CONFIG_IDEL;
	//light_Intensity_control(LIGHT_CW_PIN,155);
}




#define CONFIG_ALI_SMART_CFG_STK_SIZE 1024

void Alink_startSmartconfig()
{
	if(smartconfig_enable==SMART_CONFIG_IDEL){
		smartconfig_enable =SMART_CONFIG_RUNNING;
		awss_test_main();
		sys_thread_new("ali_smt_monitor", Alink_smart_monitor_thread, NULL,CONFIG_ALI_SMART_CFG_STK_SIZE,CONFIG_LMAC_THREAD_PRIORITY);
	}
}
void Alink_stopSmartconfig()
{
	if((smartconfig_enable !=SMART_CONFIG_STOPING)
		&&(smartconfig_enable !=SMART_CONFIG_IDEL)){
		awss_thread_delete();
		smartconfig_enable =SMART_CONFIG_STOPING;		
	}
}
bool Alink_IsSmartconfigRun()
{
	return (smartconfig_enable !=SMART_CONFIG_IDEL);
}


/*
!!! NOTE:  ALI_TIME_ZONE_OFFSET may need change if not used in china
*/
FLASH_FUNC void Alink_network_init(void)
{
	int iter = 0;

	Console_SetPolling(1);
	iot_printf("Alink_network_init: ALI_TIME_ZONE_OFFSET may need change if not used in china\n");
	os_memcpy(&flash_user_key_bak,&iot_boot_const_sect.device_param, sizeof(flash_user_key_bak));
	ALinkSwitchLoadKey(flash_user_key_bak.key_data);
	Switch_power_up_control();
    Console_SetPolling(1);
	sntp_system_thread();
	
	set_Device_Current_State(NULL_STATUS);
	atbmwifi_RegisterEventHandler(WIFI_CONNECT_GOT_IP,cbWifiConnect);
	atbmwifi_RegisterEventHandler(WIFI_CONNECT_LOSS,cbConnectLoss);
	atbmwifi_RegisterEventHandler(WIFI_CONNECT_FAIL,cbConnectFailEvent);

wait_init:
	iot_printf("wait_init\n");
	Console_SetPolling(0);
	if(hmac_cfg == NULL || atbm_wifi_is_enabled() == 0){
		hal_sleep(50);
		iot_printf("wait init! \n");
		goto wait_init;
	}
	hal_sleep(200);
	hal_set_sleep_mode(HAL_MODEM_SLEEP);
	

	//if wifi not set,just start smartconfig
	if(iot_boot_volatile_sect.valid_wifi_param != BOOT_VALID_FLAG){
		iot_printf("Alink_startSmartconfig! first\n");
		goto  __start_smart;
	}
	
	atbm_wifi_connect_ap_auto();
	//
	if(atbm_wifi_is_iftype_station() == 1){
		//connect AP if not connect
		//if(atbm_wifi_is_connect_ok()==0){
		//	atbm_wifi_connect_ap();
		//}
		
		iot_printf("\n atbm_wifi_wait_connect ! \n");
		//	hal_sleep(5000);		
		while((atbm_wifi_is_get_ipaddr_ok() != 1)&&(iter < 25))
		{
			hal_sleep(1000);
			iot_printf("wait atbm_wifi_is_connect_ok iter:%d! \n", iter);
			iter = iter + 1;
		}	
		hal_sleep(100);
		if(atbm_wifi_is_connect_ok() != 1){
			//set_AP_Touch_Flag(true);
			//ATBMtouch_flag = true;
			iot_printf("\n  Alink_startSmartconfig2 \n");		
			goto __start_smart;
		}
		else{
			solo_example();
		}
	}
	else{
__start_smart:
		//set_ApControl_InitState(false);			
		iot_printf("\n  Alink_startSmartconfig! \n");		
		Alink_startSmartconfig();
	}


}

