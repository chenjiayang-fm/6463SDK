/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2019, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6431 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#if 1
#include "hal.h"
#include "app_flash_param.h"
#include "cJSON.h"
#include "gpio.h"
#include "pin_mux.h"
#include "light_demo.h"
#include "light_timer.h"
#include "hw_defs.h"

#define NOT_USED_POINTER(X) (*(volatile typeof(X)*)&(X) = (X))

extern struct wifi_configure *hmac_cfg;
extern struct iot_device_param flash_user_key_bak;

#define ALINK_LIGHT_OFFSET	0x002000u	
#define ALINK_LIGHT_ADDR  (FLASH_USR_DATA_SECTION_ADDR + ALINK_LIGHT_OFFSET)
static u8 PostJsonFirst=1;
static u8 rtc_pwm_cw,rtc_pwm_ww,rtc_pwm_r,rtc_pwm_g,rtc_pwm_b;

STRUCT_LIGHTH_CONTROL light_ctrls;
FLASH_FUNC void SaveLightControlStatus(void)
{	 
 //iot_printf("\n*** %s light_smartconfig_cnt %d \n", __func__,light_ctrls.light_smartconfig_cnt);
 flash_sector_erase(ALINK_LIGHT_ADDR);
 flash_page_program(ALINK_LIGHT_ADDR,(UINT32*)&light_ctrls,sizeof(STRUCT_LIGHTH_CONTROL));
}
FLASH_FUNC void LoadLightControlStatus(void)
{	 
 	//iot_printf(" light_smartconfig_cnt :%d \n", ,light_ctrls.light_smartconfig_cnt);
 	flash_read(ALINK_LIGHT_ADDR, &light_ctrls, sizeof(STRUCT_LIGHTH_CONTROL));
}
int PWM_TM_LOAD(int pin)
{
	if(pin <=3)
	{
		return TM1_LOAD(pin);
	}
	else if((pin >=16)&&(pin <=19))
	{
		pin -= 16;
		return TM2_LOAD(pin);
	}
	else if((pin >=20)&&(pin <=23))
	{
		pin -= 20;
		return TM3_LOAD(pin);
	}	
	return 0;
}

int PWM_TM_CTRL(int pin)
{
	if(pin <=3)
	{
		return TM1_CTRL(pin);
	}
	else if((pin >=16)&&(pin <=19))
	{
		pin -= 16;
		return TM2_CTRL(pin);
	}
	else if((pin >=20)&&(pin <=23))
	{
		pin -= 20;
		return TM3_CTRL(pin);
	}	
	return 0;
}



void GPIO_Init_Reg_SaveFlash()
{
	u32 addr;
	int id=0;

	//pwm 
	addr =PWM_TM_CTRL(LIGHT_CW_PIN); 
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	addr =PWM_TM_LOAD(LIGHT_CW_PIN);
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;

	addr =PWM_TM_CTRL(LIGHT_WW_PIN); 
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	addr =PWM_TM_LOAD(LIGHT_WW_PIN);
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;	

	
	addr =PWM_TM_CTRL(LIGHT_R_PIN); 
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	addr =PWM_TM_LOAD(LIGHT_R_PIN);
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;	
	
	addr =PWM_TM_CTRL(LIGHT_B_PIN); 
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	addr =PWM_TM_LOAD(LIGHT_B_PIN);
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;	
	
	addr =PWM_TM_CTRL(LIGHT_G_PIN); 
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	addr =PWM_TM_LOAD(LIGHT_G_PIN);
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;	

	

	addr =TM1_CHNEN; 
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	addr =TM2_CHNEN;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;	
	addr =TM3_CHNEN;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;	
	/////////////
		//pin mux
	addr=0x17400000+(LIGHT_CW_PIN/2)*4+4;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	
	addr=0x17400000+(LIGHT_WW_PIN/2)*4+4;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	
	addr=0x17400000+(LIGHT_R_PIN/2)*4+4;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	
	addr=0x17400000+(LIGHT_B_PIN/2)*4+4;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	
	addr=0x17400000+(LIGHT_G_PIN/2)*4+4;
	iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] =addr;
	iot_boot_volatile_sect.iot_bootInitRegister_param.value[id] =HW_READ_REG(addr);
	id++;
	////////////////////////////////
	iot_boot_volatile_sect.iot_bootInitRegister_param.len = id;
	iot_boot_volatile_sect.valid_iot_bootInitRegister = BOOT_VALID_FLAG+3;
	/*Console_SetPolling(1);
	for(id=0;id<iot_boot_volatile_sect.iot_bootInitRegister_param.len;id++){
		iot_printf("[%d] %x %x\n",id,iot_boot_volatile_sect.iot_bootInitRegister_param.addr[id] ,
			iot_boot_volatile_sect.iot_bootInitRegister_param.value[id]);
	}
	Console_SetPolling(0);*/

	
	flash_param_config_save();
}

void HVS2RGB(u32 H,u32 V,u32 s)
{
	int i=0;
	u32 a,b,c,f;
	u8 R=0,G=0,B=0;
	
	if (s == 0)
		R=G=B=V;
	else
		i = H/60;
	
	f = H*100/60 - i*100;//f*100

	
	H=H*255/360;
	V=V*255/100;
	
	//iot_printf("f %d H%d\n",f,i);
	//f = H - i;
	//a = V * ( 1 - s );
	//b = V * ( 1 - s * f );
	//c = V * ( 1 - s * (1 - f ) );
	a = V * ( 100 - s )/100;
	//iot_printf("a %d ( 100 - s ) %d V * ( 100 - s )=%d\n",a,( 100 - s ),V * ( 100 - s ));
	b = V * ( 100*100 - s * f )/10000;
	//iot_printf("b %d s*f %d ( 100*100 - s * f ) %d\n",b,s * f,( 100*100 - s * f ));
	c = V * ( 100*100 - s * (100 - f ) )/10000;
	//iot_printf("c %d s * (100 - f )=%d\n",c,s * (100 - f ));
	switch(i){
		case 0: R = V; G = c; B = a;
			break;
		case 1: R = b; G = V; B = a;
			break;
		case 2: R = a; G = V; B = c;
			break;
		case 3: R = a; G = b; B = V;
			break;
		case 4: R = c; G = a; B = V;
			break;
		case 5: R = V; G = a; B = b;
			break;
	}
	light_ctrls.blue_pin.pwm_value	= B;
	light_ctrls.green_pin.pwm_value	= G;
	light_ctrls.red_pin.pwm_value	= R;

}
// {"LightType":0}
struct light_ctrl_struct light_ctrl_tmp;

void Light_Set()
{
	light_ctrl_tmp.power_state = light_ctrls.power_state;
	light_ctrl_tmp.pin_polarity= light_ctrls.pin_polarity;
	light_ctrl_tmp.PWM_freq= light_ctrls.PWM_freq;
	light_ctrl_tmp.LightType= light_ctrls.LightType;
	
	light_ctrl_tmp.warm_white_pin.pin_type= light_ctrls.warm_white_pin.pin_type;
	light_ctrl_tmp.cold_white_pin.pin_type = light_ctrls.cold_white_pin.pin_type;
	light_ctrl_tmp.green_pin.pin_type = light_ctrls.green_pin.pin_type;
	light_ctrl_tmp.warm_white_pin.pin_type = light_ctrls.warm_white_pin.pin_type;
	light_ctrl_tmp.cold_white_pin.pin_type = light_ctrls.cold_white_pin.pin_type;


	light_ctrl_tmp.warm_white_pin.pin_enabled = light_ctrls.warm_white_pin.pin_enabled;
	light_ctrl_tmp.cold_white_pin.pin_enabled = light_ctrls.cold_white_pin.pin_enabled;
	light_ctrl_tmp.green_pin.pin_enabled = light_ctrls.green_pin.pin_enabled;
	light_ctrl_tmp.blue_pin.pin_enabled = light_ctrls.blue_pin.pin_enabled;
	light_ctrl_tmp.red_pin.pin_enabled = light_ctrls.red_pin.pin_enabled;
	light_ctrl_tmp.green_pin.pin_enabled = light_ctrls.green_pin.pin_enabled;
	light_ctrl_tmp.blue_pin.pin_enabled = light_ctrls.blue_pin.pin_enabled;
	light_ctrl_tmp.red_pin.pin_enabled = light_ctrls.red_pin.pin_enabled;

	
	if(light_ctrls.WorkMode==LIGHT_WORKMODE_SET){
		if(light_ctrls.LightMode == LIGHT_MODE_MONO){		
			iot_printf("LIGHT_MONO: %d warm_white_pin.pin_enabled  %d\n",light_ctrls.warm_white_pin.pwm_value,light_ctrl_tmp.warm_white_pin.pin_enabled );
			light_ctrl_tmp.warm_white_pin.pwm_value = light_ctrls.warm_white_pin.pwm_value;
			light_ctrl_tmp.cold_white_pin.pwm_value = light_ctrls.cold_white_pin.pwm_value;
			light_ctrl_tmp.green_pin.pwm_value = 0;
			light_ctrl_tmp.blue_pin.pwm_value = 0;
			light_ctrl_tmp.red_pin.pwm_value = 0;
		}
		else {
			iot_printf("LIGHT_RGB: %d",light_ctrls.warm_white_pin.pwm_value);
			light_ctrl_tmp.green_pin.pwm_value = light_ctrls.green_pin.pwm_value;
			light_ctrl_tmp.blue_pin.pwm_value = light_ctrls.blue_pin.pwm_value;
			light_ctrl_tmp.red_pin.pwm_value = light_ctrls.red_pin.pwm_value;
			light_ctrl_tmp.warm_white_pin.pwm_value=0;
			light_ctrl_tmp.cold_white_pin.pwm_value=0;
		}
	}
	else {		
		 
		switch(light_ctrls.WorkMode){
			case LIGHT_WORKMODE_READ:
				light_ctrl_tmp.green_pin.pwm_value =187 ;
				light_ctrl_tmp.blue_pin.pwm_value = 192;
				light_ctrl_tmp.red_pin.pwm_value = 121;
				light_ctrl_tmp.warm_white_pin.pwm_value=0;
				light_ctrl_tmp.cold_white_pin.pwm_value=0;
				break;
				
			case LIGHT_WORKMODE_MOVIE:
				light_ctrl_tmp.green_pin.pwm_value =30 ;
				light_ctrl_tmp.blue_pin.pwm_value = 60;
				light_ctrl_tmp.red_pin.pwm_value = 30;
				light_ctrl_tmp.warm_white_pin.pwm_value=0;
				light_ctrl_tmp.cold_white_pin.pwm_value=0;
				break;
				
			case LIGHT_WORKMODE_NIGHT:
				light_ctrl_tmp.green_pin.pwm_value =8 ;
				light_ctrl_tmp.blue_pin.pwm_value = 5;
				light_ctrl_tmp.red_pin.pwm_value = 6;
				light_ctrl_tmp.warm_white_pin.pwm_value=0;
				light_ctrl_tmp.cold_white_pin.pwm_value=0;
				break;
			case LIGHT_WORKMODE_LIVE:
				light_ctrl_tmp.green_pin.pwm_value =0 ;
				light_ctrl_tmp.blue_pin.pwm_value = 0;
				light_ctrl_tmp.red_pin.pwm_value = 0;
				light_ctrl_tmp.warm_white_pin.pwm_value=100;
				light_ctrl_tmp.cold_white_pin.pwm_value=200;
				break;
			default:
			case LIGHT_WORKMODE_SOFT:
				light_ctrl_tmp.green_pin.pwm_value =84 ;
				light_ctrl_tmp.blue_pin.pwm_value = 60;
				light_ctrl_tmp.red_pin.pwm_value = 35;
				light_ctrl_tmp.warm_white_pin.pwm_value=0;
				light_ctrl_tmp.cold_white_pin.pwm_value=0;
				break;				
		}
	}
	light_pin_control(&light_ctrl_tmp);

}
FLASH_FUNC  void TimerArrivalHandler(TimerList *pstTimerItem)
{
	light_ctrls.power_state= pstTimerItem->do_val;
	HAL_Printf("[Light Timer arrival ]\nLightSwitch: %d", pstTimerItem->do_val);
			
	if(light_ctrls.power_state){
		light_ctrls.WorkMode= pstTimerItem->WorkMode;
		HAL_Printf("WorkMode: %d", pstTimerItem->WorkMode);
		if(light_ctrls.WorkMode == LIGHT_WORKMODE_SET){			
			light_ctrls.LightMode = pstTimerItem->LightMode;
			HAL_Printf("LightMode: %d", pstTimerItem->LightMode);
			if(light_ctrls.LightMode == LIGHT_MODE_MONO){
				
					u32 cold =2500;
					u32 warm =2500;
					u32 ColorTemperature = pstTimerItem->ColorTemperature;
					if(ColorTemperature > 4500){
						ColorTemperature -= 4500;
						warm = warm-ColorTemperature;			
					}
					else {
						ColorTemperature -= 2000;
						cold = ColorTemperature;
					}
					
					light_ctrls.ColorTemperature = pstTimerItem->ColorTemperature;	
					if (pstTimerItem->Brightness < 5)
						pstTimerItem->Brightness = 5;
					light_ctrls.Brightness =  pstTimerItem->Brightness;
					light_ctrls.cold_white_pin.pwm_value = light_ctrls.Brightness*255/100*cold/2500;
					light_ctrls.warm_white_pin.pwm_value = light_ctrls.Brightness*255/100*warm/2500;
					iot_printf("Brightness: %d pwm_value %d\n", pstTimerItem->ColorTemperature,light_ctrls.cold_white_pin.pwm_value);
				
			}
		}
	}
	Light_Set();
}


FLASH_FUNC  void LightTimerSetJson(const cJSON *timers_p)
{
	TimerList TimerNode;
	//char *RepeatStr = NULL;
	char WeekStr[128];
	cJSON *one_timer_p = NULL;
	//cJSON *timer_do_p = NULL;
	//cJSON *timer_startDo_p = NULL;
	//cJSON *timer_endDo_p = NULL;
	cJSON *json_temp_p = NULL;
	uint8_t timer_num = 0;
	uint8_t i = 0;
	//char *pjson_temp_p = NULL;
	int welen, len;
	int hour,min;

	//HAL_Printf("len = %d \n",sizeof(TimerNode));
	hal_memset(&TimerNode,0,sizeof(TimerList));
	if(timers_p == NULL){
		HAL_Printf("LightTimerSetJson: timers_ps is NULL \n");
		return;
	}


	//HAL_Printf("[colinkTimerSet],timer_p:[%s],json_root:[%d] \n",timers_p,timers_p);
	timer_num = cJSON_GetArraySize(timers_p);
	//Console_SetPolling(1);
	HAL_Printf("[LightTimerSetJson]timer_num = %d",timer_num);
	//Console_SetPolling(0);
	/*
	闂佸憡甯炴繛锟解枍鎼淬劌绠ラ柨鐔诲Г缁犳帡鏌涢幇顒傂ョ紒缁橆焽閹壆浠﹂幆褎缍夐梺鍛婃閹凤拷	閻庣偣鍊涢崺鏍ь渻閸屾稑绶為柛鏇ㄥ幗閸婄偤姊洪銊у缂佹梹鎸冲畷绋课旂�顒傤槷闂傚倸娴勯幏鐑姐�閿曪拷鏋栭柕濠忕畱婢癸拷闁哄鏅滅湁缂佺姷鍋ゅ畷姗�晸閿燂拷	*/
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
		
		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "LightSwitch");
		if(json_temp_p)
			TimerNode.do_val = json_temp_p->valueint;
		else
			TimerNode.do_val = light_ctrls.power_state;
		
		HAL_Printf("LightSwitch %d ",TimerNode.do_val);


		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "WorkMode");
		if(json_temp_p)
			TimerNode.WorkMode = json_temp_p->valueint;
		else 
			TimerNode.WorkMode = light_ctrls.WorkMode;
		
		HAL_Printf("WorkMode %d ",TimerNode.WorkMode);



		
		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "ColorTemperature");
		if(json_temp_p)
			TimerNode.ColorTemperature = json_temp_p->valueint;
		else 
			TimerNode.ColorTemperature = light_ctrls.ColorTemperature;
		
		HAL_Printf("ColorTemperature %d ",TimerNode.ColorTemperature);
		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "Brightness");
		if(json_temp_p)
			TimerNode.Brightness = json_temp_p->valueint;
		else 
			TimerNode.Brightness = light_ctrls.Brightness;
		
		HAL_Printf("Brightness %d ",TimerNode.Brightness);
		//json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "Targets");
		//if(json_temp_p){
		//	hal_memcpy(TimerNode.Targets, json_temp_p->valuestring, \
		///	(strlen(json_temp_p->valuestring) > sizeof(TimerNode.Targets)? sizeof(TimerNode.Targets): strlen(json_temp_p->valuestring)));
		//	HAL_Printf("Targets %s ",TimerNode.Targets);
		//}
		json_temp_p = cJSON_GetObjectItemCaseSensitive(one_timer_p, "LightMode");
		if(json_temp_p)
			TimerNode.LightMode = json_temp_p->valueint;
		else 
			TimerNode.LightMode = light_ctrls.LightMode;
		
		HAL_Printf("LightMode: %d\n", TimerNode.LightMode);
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
//{"ColorArr":[{"Saturation":69,"Value":54,"Hue":221,"Enable":1},{"Saturation":59,"Value":54,"Hue":129,"Enable":1},
//{"Saturation":0,"Value":0,"Hue":0,"Enable":0},{"Saturation":0,"Value":0,"Hue":0,"Enable":0},
//{"Saturation":0,"Value":0,"Hue":0,"Enable":0},{"Saturation":0,"Value":0,"Hue":0,"Enable":0}]}
FLASH_FUNC  void LightColorArrSetJson(const cJSON *ColorArr)
{
	cJSON *one_ColorArr = NULL;
	cJSON * item_R=NULL;
	u32 H, V, S;
	u32 enable;
	
	//HAL_Printf("[colinkTimerSet],timer_p:[%s],json_root:[%d] \n",timers_p,timers_p);
	one_ColorArr = cJSON_GetArrayItem(ColorArr, 0);		

	item_R = cJSON_GetObjectItemCaseSensitive(one_ColorArr, "Saturation");
	if (item_R){
		if(!cJSON_IsNumber(item_R)){
			iot_printf("Saturation: ERR");
			goto __free;
		}
		S = item_R->valueint;
		iot_printf("Saturation %d",item_R->valueint);
	}
	else {
			iot_printf("Saturation: ERR\n");
			goto __free;
	}

	item_R = cJSON_GetObjectItemCaseSensitive(one_ColorArr, "Value");
	if (item_R){
		if(!cJSON_IsNumber(item_R)){
			iot_printf("Value: ERR");
			goto __free;
		}
		V = item_R->valueint;
		iot_printf("Value: %d",item_R->valueint);
	}
	else {
			iot_printf("HSV Value: ERR\n");
			goto __free;
	}

	item_R = cJSON_GetObjectItemCaseSensitive(one_ColorArr, "Hue");
	if (item_R){
		if(!cJSON_IsNumber(item_R)){
			iot_printf("Hue: ERR");
			goto __free;
		}
		H= item_R->valueint;
		iot_printf("Hue: %d\n", item_R->valueint);
	}
	else {
		iot_printf("HSV H: ERR\n");
		goto __free;
	}
	
	item_R = cJSON_GetObjectItemCaseSensitive(one_ColorArr, "Enable");
	if (item_R){
		if(!cJSON_IsNumber(item_R)){
			iot_printf("enable: ERR");
			goto __free;
		}
		enable= item_R->valueint;
		iot_printf("enable: %d\n", item_R->valueint);
		if (enable == 0)
			goto __free;
	}
	else {
		iot_printf("enable: ERR\n");
		goto __free;
	}
	light_ctrls.H =H;
	light_ctrls.V =V;
	light_ctrls.S =S;
	HVS2RGB(H,V,S);
	light_ctrls.LightMode = LIGHT_MODE_RGB;	
	light_ctrls.WorkMode=LIGHT_WORKMODE_SET;
	
__free:
	return;
}

FLASH_FUNC int LightNetSetJson(char *request)
{

	cJSON *root = NULL;
	cJSON * item_LightSwitch=NULL;
	cJSON * item_RGB=NULL;
	cJSON * item_R=NULL;
	cJSON * item_timer=NULL;

	iot_printf("LightNetSetJson\n");
	/* Parse Root */
	 root = cJSON_Parse(request);
	 if (root == NULL || !cJSON_IsObject(root)) {
		 iot_printf("JSON Parse Error");
		 return -1;
	 }

	item_LightSwitch = cJSON_GetObjectItem(root, "LightSwitch");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {
		
	}
	else {
		//light_power_off
		light_ctrls.power_state= item_LightSwitch->valueint;
		iot_printf("LightSwitch: %d", item_LightSwitch->valueint);
	}

	item_RGB = cJSON_GetObjectItem(root, "RGBColor");
	if (item_RGB){
			item_R = cJSON_GetObjectItemCaseSensitive(item_RGB, "Red");
		if (item_R){
			if(!cJSON_IsNumber(item_R)){
				iot_printf("item_Red: ERR");
				goto __free;
			}
			light_ctrls.red_pin.pwm_value = item_R->valueint;
			iot_printf("rbg_red %d",light_ctrls.red_pin.pwm_value);
		}

		item_R = cJSON_GetObjectItemCaseSensitive(item_RGB, "Blue");
		if (item_R){
			if(!cJSON_IsNumber(item_R)){
				iot_printf("item_Blue: ERR");
				goto __free;
			}
			light_ctrls.blue_pin.pwm_value  = item_R->valueint;
			iot_printf("rbg_blue: %d",item_R->valueint);
		}

		item_R = cJSON_GetObjectItemCaseSensitive(item_RGB, "Green");
		if (item_R){
			if(!cJSON_IsNumber(item_R)){
				iot_printf("item_Green: ERR");
				goto __free;
			}
			light_ctrls.green_pin.pwm_value= item_R->valueint;
			iot_printf("rbg_blue: %d\n", item_R->valueint);
		}
		
		light_ctrls.LightMode = LIGHT_MODE_RGB;	
		light_ctrls.WorkMode=LIGHT_WORKMODE_SET;
	}

	item_RGB = cJSON_GetObjectItem(root, "ColorArr");
	if (item_RGB){
		LightColorArrSetJson(item_RGB);
	}
	
	// {"HSVColor":{"Saturation":77,"Value":76,"Hue":46}}	
	item_RGB = cJSON_GetObjectItem(root, "HSVColor");
	if (item_RGB){
		u32 H, V, S;
		item_R = cJSON_GetObjectItemCaseSensitive(item_RGB, "Saturation");
		if (item_R){
			if(!cJSON_IsNumber(item_R)){
				iot_printf("Saturation: ERR");
				goto __free;
			}
			S = item_R->valueint;
			iot_printf("Saturation %d",item_R->valueint);
		}
		else {
				iot_printf("Saturation: ERR\n");
				goto __free;
		}

		item_R = cJSON_GetObjectItemCaseSensitive(item_RGB, "Value");
		if (item_R){
			if(!cJSON_IsNumber(item_R)){
				iot_printf("Value: ERR");
				goto __free;
			}
			V = item_R->valueint;
			iot_printf("Value: %d",item_R->valueint);
		}
		else {
				iot_printf("HSV Value: ERR\n");
				goto __free;
		}

		item_R = cJSON_GetObjectItemCaseSensitive(item_RGB, "Hue");
		if (item_R){
			if(!cJSON_IsNumber(item_R)){
				iot_printf("Hue: ERR");
				goto __free;
			}
			H= item_R->valueint;
			iot_printf("Hue: %d\n", item_R->valueint);
		}
		else {
			iot_printf("HSV H: ERR\n");
			goto __free;
		}
		light_ctrls.H =H;
		light_ctrls.V =V;
		light_ctrls.S =S;
		HVS2RGB(H,V,S);
		light_ctrls.LightMode = LIGHT_MODE_RGB;	
		light_ctrls.WorkMode=LIGHT_WORKMODE_SET;
	}
	
	// {"LightType":0}
	item_LightSwitch = cJSON_GetObjectItem(root, "LightType");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {
		
	}
	else {
		light_ctrls.LightType= item_LightSwitch->valueint;
		iot_printf("LightType: %d", item_LightSwitch->valueint);
	}

	
	// {"WorkMode":0}
	item_LightSwitch = cJSON_GetObjectItem(root, "WorkMode");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {
		
	}
	else {
		light_ctrls.WorkMode= item_LightSwitch->valueint;
		iot_printf("WorkMode: %d", item_LightSwitch->valueint);
	}

	// {"LightMode":0}
	item_LightSwitch = cJSON_GetObjectItem(root, "LightMode");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {
		
	}
	else {
		light_ctrls.LightMode= item_LightSwitch->valueint;
		iot_printf("LightMode: %d\n", item_LightSwitch->valueint);	
		goto __free;
	}
	//{"Brightness":91}
	item_LightSwitch = cJSON_GetObjectItem(root, "Brightness");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {
		
	}
	else {
		u32 cold =2500;
		u32 warm =2500;
		u32 ColorTemperature = light_ctrls.ColorTemperature;
		if(ColorTemperature > 4500){
			ColorTemperature -= 4500;
			warm = warm-ColorTemperature;			
		}
		else {
			ColorTemperature -= 2000;
			cold = ColorTemperature;
		}
		
		light_ctrls.Brightness = item_LightSwitch->valueint;
		light_ctrls.cold_white_pin.pwm_value = light_ctrls.Brightness*255/100*cold/2500;
		light_ctrls.warm_white_pin.pwm_value = light_ctrls.Brightness*255/100*warm/2500;
		iot_printf("Brightness: %d pwm_value %d\n", item_LightSwitch->valueint,light_ctrls.cold_white_pin.pwm_value);
		light_ctrls.LightMode = LIGHT_MODE_MONO;		
		light_ctrls.WorkMode=LIGHT_WORKMODE_SET;
	}
	//{"ColorTemperature":5906}
	item_LightSwitch = cJSON_GetObjectItem(root, "ColorTemperature");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {
		
	}
	else {
		u32 cold =2500;
		u32 warm =2500;
		u32 ColorTemperature = item_LightSwitch->valueint;
		if(ColorTemperature > 4500){
			ColorTemperature -= 4500;
			warm = warm-ColorTemperature;			
		}
		else {
			ColorTemperature -= 2000;
			cold = ColorTemperature;
		}
		
		light_ctrls.ColorTemperature = item_LightSwitch->valueint;
		light_ctrls.cold_white_pin.pwm_value = light_ctrls.Brightness*255/100*cold/2500;
		light_ctrls.warm_white_pin.pwm_value = light_ctrls.Brightness*255/100*warm/2500;
		iot_printf("Brightness: %d pwm_value %d\n", item_LightSwitch->valueint,light_ctrls.cold_white_pin.pwm_value);
		light_ctrls.LightMode = LIGHT_MODE_MONO;		
		light_ctrls.WorkMode=LIGHT_WORKMODE_SET;
	}

	item_timer = cJSON_GetObjectItem(root, "LocalTimer");
	if (item_timer != NULL) {
		LightTimerSetJson(item_timer);
		goto __free;
	}


	Light_Set();

__free:
	//SwitchSavetoFlash(&multi_switch);	
	cJSON_Delete(root);

	return 0;

}
FLASH_FUNC int LightNetPostJson(char *buffer)
{
	static u8 all_on = 0;
	static unsigned short Old_ColorTemperature = 0;
	static u8 Old_Brightness = 0;
	static u8 Old_WorkMode = 0;
	static u8 Old_LightMode = 0;
	if(PostJsonFirst==1){
		//sprintf(buffer,"{\"LightSwitch\":%d} {\"LightMode\":%d} {\"LightType\":%d} ",light_ctrls.power_state,light_ctrls.LightMode,LIGHT_TYPE_RBGCW);
		sprintf(buffer,"{\"LightType\":%d}",LIGHT_TYPE_RBGCW);
		PostJsonFirst++; 
		return 0;
	}
	else if(PostJsonFirst==2){
		//sprintf(buffer,"{\"LightSwitch\":%d} {\"LightMode\":%d} {\"LightType\":%d} ",light_ctrls.power_state,light_ctrls.LightMode,LIGHT_TYPE_RBGCW);
		sprintf(buffer,"{\"LightSwitch\":%d}",light_ctrls.power_state);
		all_on = light_ctrls.power_state;
		PostJsonFirst++; 
		return 0;
	}
	else if(PostJsonFirst==3){
		//sprintf(buffer,"{\"LightSwitch\":%d} {\"LightMode\":%d} {\"LightType\":%d} ",light_ctrls.power_state,light_ctrls.LightMode,LIGHT_TYPE_RBGCW);
		sprintf(buffer,"{\"LightMode\":%d}",light_ctrls.LightMode);
		Old_LightMode = light_ctrls.LightMode;
		PostJsonFirst++; 
		return 0;
	}else if(PostJsonFirst==4){
		sprintf(buffer,"{\"WorkMode\":%d}",light_ctrls.WorkMode);
		Old_WorkMode = light_ctrls.WorkMode;
		PostJsonFirst++; 
		return 0;
	}else if(PostJsonFirst==5){
		//sprintf(buffer,"{\"LightSwitch\":%d} {\"LightMode\":%d} {\"LightType\":%d} ",light_ctrls.power_state,light_ctrls.LightMode,LIGHT_TYPE_RBGCW);
		sprintf(buffer,"{\"ColorTemperature\":%d}",light_ctrls.ColorTemperature);
		Old_ColorTemperature = light_ctrls.ColorTemperature;
		PostJsonFirst++; 
		return 0;
	}else if(PostJsonFirst==6){
		//sprintf(buffer,"{\"LightSwitch\":%d} {\"LightMode\":%d} {\"LightType\":%d} ",light_ctrls.power_state,light_ctrls.LightMode,LIGHT_TYPE_RBGCW);
		sprintf(buffer,"{\"Brightness\":%d}",light_ctrls.Brightness);
		Old_Brightness = light_ctrls.Brightness;
		PostJsonFirst++; 
		return 0;
	}
	
	if(light_ctrls.power_state != all_on)
	{
		all_on = light_ctrls.power_state;
        /* Normal Example */
		sprintf(buffer,"{\"LightSwitch\":%d}",light_ctrls.power_state);
		return 0;
    } 
	if (light_ctrls.ColorTemperature != Old_ColorTemperature)
	{
		Old_ColorTemperature = light_ctrls.ColorTemperature;
		sprintf(buffer,"{\"ColorTemperature\":%d}",light_ctrls.ColorTemperature);
		return 0;
	}
	
	if (light_ctrls.Brightness != Old_Brightness)
	{
		Old_Brightness = light_ctrls.Brightness;
		sprintf(buffer,"{\"Brightness\":%d}",light_ctrls.Brightness);
		return 0;
	}
	//if (light_ctrls.WorkMode != Old_WorkMode)
	//{
	//	Old_WorkMode = light_ctrls.WorkMode;
	//	sprintf(buffer,"{\"WorkMode\":%d}",light_ctrls.WorkMode);
	//	return 0;
	//}
	if (light_ctrls.LightMode != Old_LightMode)
	{
		Old_LightMode = light_ctrls.LightMode;
		sprintf(buffer,"{\"LightMode\":%d}",light_ctrls.LightMode);
		return 0;
	}
	return -1;
}
 //{"light":"high","clod":1,"warm":1,"rgb":1,"pwm_freq":1000}
FLASH_FUNC  int ALinkLightControlLoadConfig(const char *str_ligh_ctrl)
{
	int ret = 0;
	const char *buffG;
	cJSON *root = NULL;
	cJSON * item_LightSwitch=NULL;
	int  len;
	
	if(str_ligh_ctrl == NULL) 
	{
	 	iot_printf("ALinkLightControlLoadConfig: strLight_ctrl is NULL \n");
	 	return -1;
	}
	len = strlen(str_ligh_ctrl);
	///find the config head {
	if(len > 256)
		len = 256;
	
	while(--len>0){
		if(*str_ligh_ctrl == '{'){
			break;
		}		
		str_ligh_ctrl++;
	}
	

	iot_printf("str_ligh_ctrl %s\n",str_ligh_ctrl);

	/* Parse Root */
	root = cJSON_Parse(str_ligh_ctrl);
	if (root == NULL || !cJSON_IsObject(root)) {
	  iot_printf("JSON Parse Error");
	  return -1;
	}
	
	ret = 0;
	item_LightSwitch = cJSON_GetObjectItem(root, "light");
	if (item_LightSwitch == NULL || !cJSON_IsString(item_LightSwitch)) {		
		light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_LightSwitch->valuestring;
		 if(buffG){
			 if(0 == strcmp(buffG , "high"))
			 {
				 light_ctrls.pin_polarity= light_pin_high_on;	 
				 
			 }else
			 {
				 light_ctrls.pin_polarity = light_pin_low_on;	 
			 }
			 iot_printf("pin_polarity json %d \n",light_ctrls.pin_polarity);
		 }
		 else {
			 light_ctrls.pin_polarity= light_pin_high_on;
		 }
	}
	
	item_LightSwitch = cJSON_GetObjectItem(root, "clod");
	if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {		
		light_ctrls.cold_white_pin.pin_enabled= 0;
	}
	else {
		light_ctrls.cold_white_pin.pin_enabled= item_LightSwitch->valueint;		
	 }

	 
	 item_LightSwitch = cJSON_GetObjectItem(root, "warm");
	 if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {		 
		 light_ctrls.warm_white_pin.pin_enabled= 0;
	 }
	 else {
		 light_ctrls.warm_white_pin.pin_enabled= item_LightSwitch->valueint;	 
	  }

	 item_LightSwitch = cJSON_GetObjectItem(root, "rgb");
	 if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {		 
		 light_ctrls.red_pin.pin_enabled= 0;
		 light_ctrls.green_pin.pin_enabled= 0;
		 light_ctrls.blue_pin.pin_enabled= 0;
	 }
	 else {
		 light_ctrls.red_pin.pin_enabled= item_LightSwitch->valueint;	 
		 light_ctrls.green_pin.pin_enabled= item_LightSwitch->valueint;	 
		 light_ctrls.blue_pin.pin_enabled= item_LightSwitch->valueint;	 
	  }

	 
	 item_LightSwitch = cJSON_GetObjectItem(root, "pwm_freq");
	 if (item_LightSwitch == NULL || !cJSON_IsNumber(item_LightSwitch)) {		 
		 light_ctrls.PWM_freq= 1000;
	 }
	 else {
		 light_ctrls.PWM_freq= item_LightSwitch->valueint;	  
	  }

	 //must one light on
	 if(light_ctrls.valid != BOOT_VALID_FLAG){
		 light_ctrls.cold_white_pin.pin_type  = light_pin_pwm;
		 light_ctrls.warm_white_pin.pin_type  = light_pin_pwm;
		 light_ctrls.cold_white_pin.pwm_value = 100; //at least one light.
		 light_ctrls.warm_white_pin.pwm_value = 0;
		 light_ctrls.red_pin.pwm_value = 0; //at least one light.
		 light_ctrls.green_pin.pwm_value = 0;
		 light_ctrls.blue_pin.pwm_value = 0; 
		 light_ctrls.power_state = light_power_on;
		 light_ctrls.light_smartconfig_cnt = 0;  
		 light_ctrls.red_pin.pin_enabled= 1;	 
		 light_ctrls.green_pin.pin_enabled= 1;	 
		 light_ctrls.blue_pin.pin_enabled= 1;	
		 light_ctrls.warm_white_pin.pin_enabled= 1;	 
		 light_ctrls.cold_white_pin.pin_enabled= 1;	 
		 light_ctrls.valid = BOOT_VALID_FLAG;
	 }


	 //SwitchSavetoFlash(&multi_switch);  
	 cJSON_Delete(root);
 	  
	 return ret;
 
}

//{"product_key": "a1gfWyNUYDY", "device_name": "test7", "device_secret": "BAKUZLoTeILI1wf27CXzPo9aJQilJZa5"} 

FLASH_FUNC  int ALinkLightControlLoadKey(const char *str_ligh_ctrl)
{
	int ret = 0;
	const char *buffG;
	cJSON *root = NULL;
	cJSON * item_LightSwitch=NULL;

	if(str_ligh_ctrl == NULL)
	{
	 iot_printf("ALinkLightControlLoadConfig: strLight_ctrl is NULL \n");
	 return -1;
	}

	iot_printf("str_ligh_ctrl %s\n",str_ligh_ctrl);

	/* Parse Root */
	root = cJSON_Parse(str_ligh_ctrl);
	if (root == NULL || !cJSON_IsObject(root)) {
	  iot_printf("JSON Parse Error");
	  return -1;
	}
	ret = 0;
	item_LightSwitch = cJSON_GetObjectItem(root, "product_key");
	if (item_LightSwitch == NULL || !cJSON_IsString(item_LightSwitch)) {		
		light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_LightSwitch->valuestring;
		 iot_printf("SetProductKey %s\n",buffG);
		 HAL_SetProductKey(buffG);
	}
	
	item_LightSwitch = cJSON_GetObjectItem(root, "device_name");
	if (item_LightSwitch == NULL || !cJSON_IsString(item_LightSwitch)) {		
		light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_LightSwitch->valuestring;
		 iot_printf("device_name %s\n",buffG);
		 HAL_SetDeviceName(buffG);
	}
	
	item_LightSwitch = cJSON_GetObjectItem(root, "device_secret");
	if (item_LightSwitch == NULL || !cJSON_IsString(item_LightSwitch)) {		
		light_ctrls.pin_polarity= light_pin_high_on;
	}
	else {
		 buffG  = item_LightSwitch->valuestring;
		 iot_printf("device_secret %s\n",buffG);
		 HAL_SetDeviceSecret(buffG);
	}

	 //SwitchSavetoFlash(&multi_switch);  
	 cJSON_Delete(root);
 	  
	 //product secret
	 HAL_SetProductSecret(LIGHT_PRODUCT_SECRET);  
	 
	 iot_printf("PRODUCT_SECRET %s\n",LIGHT_PRODUCT_SECRET);
	 return ret;
 
}
 
 /*
 Function: light_pin_control
 description:
 GPIO PIN control  according to parsed control structure light_ctrl; 
 light_ctrl is parsed from	JSON message from server.	 
 this function is common PIN control API for all lights.
 */
FLASH_FUNC int light_pin_control(STRUCT_LIGHTH_CONTROL *plight_ctrl)
{
	unsigned short PWM16_Hi;
	
	iot_printf("light_pin_control State:%d \n", (int)(plight_ctrl->power_state));
	/*flash PWM value */
	iot_printf("light_pin_control PWM:Cold:%d Warm:%d R:%d G:%d B:%d\n", \
	 plight_ctrl->cold_white_pin.pwm_value, plight_ctrl->warm_white_pin.pwm_value,  plight_ctrl->red_pin.pwm_value,  plight_ctrl->green_pin.pwm_value, plight_ctrl->blue_pin.pwm_value);

	//Console_SetPolling(1);
	if(plight_ctrl->power_state == light_power_on)
	{
	 //iot_printf("XXXXXX light_pin_control power on cw:%d pin_type %d\n", plight_ctrl->cold_white_pin.pin_enabled,plight_ctrl->cold_white_pin.pin_type);
		
		 //if(plight_ctrl->cold_white_pin.pin_enabled)
		 {			 
			 //if(plight_ctrl->cold_white_pin.pin_type == light_pin_on_off) /* 0:1*/
			// {
			//	 gpio_output_value(LIGHT_CW_PIN,plight_ctrl->cold_white_pin.on_off);
			 //}
			// else  //pwm
			 {
				 PWM16_Hi =   plight_ctrl->cold_white_pin.pwm_value ;			//(Hi/256)*65536)
				 //pwm_stop(LIGHT_CW_PIN);	 
				 light_Intensity_control(LIGHT_CW_PIN,PWM16_Hi);
				// iot_printf(" pwm cw :%d pin_polarity %d\n", plight_ctrl->cold_white_pin.pwm_value,plight_ctrl->pin_polarity);
			 }	 
		 }
		 
		// if(plight_ctrl->warm_white_pin.pin_enabled)
		 {
			// if(plight_ctrl->warm_white_pin.pin_type == light_pin_on_off) /* 0:1*/
			// {
			//	 gpio_output_value(LIGHT_WW_PIN,plight_ctrl->warm_white_pin.on_off);
			// }
			 //else  //pwm
			 {
				 PWM16_Hi =  plight_ctrl->warm_white_pin.pwm_value ;			 //(Hi/256)*65536)
				 //pwm_stop(LIGHT_WW_PIN);			
				 light_Intensity_control(LIGHT_WW_PIN,PWM16_Hi);
				// iot_printf(" pwm ww:%d \n", plight_ctrl->warm_white_pin.pwm_value);
			 } 
		 }

		 /*RGB only pwm, no on off state?*/
		 if(plight_ctrl->red_pin.pin_enabled)
		 {
			 PWM16_Hi =  plight_ctrl->red_pin.pwm_value ;				 //(Hi/256)*65536)
			 //pwm_stop(LIGHT_R_PIN);
			 light_Intensity_control(LIGHT_R_PIN, PWM16_Hi);
			// iot_printf(" pwm R:%d\n", plight_ctrl->red_pin.pwm_value);
		 }
		 //iot_printf(" red pin_enabled:%d\n", plight_ctrl->red_pin.pin_enabled);

		 if(plight_ctrl->green_pin.pin_enabled)
		 {

			 PWM16_Hi =  plight_ctrl->green_pin.pwm_value ; 			 //(Hi/256)*65536)
			 //pwm_stop(LIGHT_G_PIN);
			 light_Intensity_control(LIGHT_G_PIN, PWM16_Hi);
			// iot_printf(" pwm G:%d\n", plight_ctrl->green_pin.pwm_value);
		 }

		 //iot_printf(" blue pin_enabled:%d\n", plight_ctrl->blue_pin.pin_enabled);
		 if(plight_ctrl->blue_pin.pin_enabled)
		 {	 
			 PWM16_Hi =  plight_ctrl->blue_pin.pwm_value ;				 //(Hi/256)*65536)
			 //pwm_stop(LIGHT_B_PIN);
			 light_Intensity_control(LIGHT_B_PIN, PWM16_Hi);
			 //iot_printf(" pwm B:%d\n", plight_ctrl->blue_pin.pwm_value);
		 }

	}
	else
	{	 
	 	light_on_off(0);
	}

	//light_on_off(0);

	//iotLightUpdateStatus();
	SaveLightControlStatus();
	GPIO_Init_Reg_SaveFlash();
	return 0;
}

FLASH_FUNC void light_init()
{
	light_ctrls.pin_polarity = light_pin_high_on;
	
	light_ctrls.power_state = light_power_on;
	light_ctrls.cold_white_pin.pin_enabled = 1;
	light_ctrls.warm_white_pin.pin_enabled = 1;	
	light_ctrls.red_pin.pin_enabled = 1;	
	light_ctrls.green_pin.pin_enabled = 1;	
	light_ctrls.blue_pin.pin_enabled = 1;	//not on RGB mode ????	
	//must one light on
	light_ctrls.cold_white_pin.pwm_value = 255; //at least one light.
	light_ctrls.warm_white_pin.pwm_value = 0;
	light_ctrls.cold_white_pin.pin_type = light_pin_pwm;
	light_ctrls.warm_white_pin.pin_type = light_pin_pwm;
				
	light_ctrls.valid = BOOT_VALID_FLAG;	
	iot_printf("light_init\n");
	light_ctrls.light_smartconfig_cnt = 0;	
	light_ctrls.PWM_freq = 1000;
	SaveLightControlStatus();
}



void light_smartconfig_led()
{
	static u32 count =0;
	static u8 PIN = LIGHT_CW_PIN;
	count++;
#if 0
	if(count&1){
		light_Intensity_control(LIGHT_CW_PIN,0);
	}
	else
	{	
		light_Intensity_control(LIGHT_CW_PIN,100);
	}
	hal_sleep(500);
#else

	switch((count>>8)&7){
		case 0:
		case 5:
			if(PIN != LIGHT_R_PIN){
				PIN = LIGHT_R_PIN;
				light_Intensity_control(LIGHT_CW_PIN,0);
				light_Intensity_control(LIGHT_WW_PIN,0);
				light_Intensity_control(LIGHT_B_PIN,hal_os_get_time_ms());
				light_Intensity_control(LIGHT_G_PIN,hal_os_get_time_ms()>>6);
			}
			break;
		case 1:
		case 6:
			if(PIN != LIGHT_B_PIN){
				PIN = LIGHT_B_PIN;
				light_Intensity_control(LIGHT_CW_PIN,0);
				light_Intensity_control(LIGHT_WW_PIN,0);
			}
			break;
		case 2:
			if(PIN != LIGHT_CW_PIN){
				PIN = LIGHT_CW_PIN;
				light_Intensity_control(LIGHT_R_PIN,0);
				light_Intensity_control(LIGHT_B_PIN,0);
				light_Intensity_control(LIGHT_G_PIN,0);
			}
			break;
		case 3:
		case 7:
			if(PIN != LIGHT_G_PIN){
				PIN = LIGHT_G_PIN;
				light_Intensity_control(LIGHT_CW_PIN,0);
				light_Intensity_control(LIGHT_WW_PIN,0);		
			}
			break;
		case 4:	
		default:		
			if(PIN != LIGHT_WW_PIN){
				PIN = LIGHT_WW_PIN;
				light_Intensity_control(LIGHT_R_PIN,0);
				light_Intensity_control(LIGHT_B_PIN,0);
				light_Intensity_control(LIGHT_G_PIN,0);
			}
			break;			
	}
	
	//iot_printf("PIN %d %d %d %d\n",PIN,(count)&0xff,count,((count>>8) & 7));
	if((count&0xff)<0x80){
		light_Intensity_control(PIN,(count)&0xff/2);
	}
	else {
		light_Intensity_control(PIN,(0xff-((count)&0xff))/2);
	}
	count+=8;
	hal_sleep(10);
#endif
}
struct system_timer *  light_smconfig_timer = NULL;
//clear cnt when system start after 3 S
void light_smartconfig_timeout(){	
	iot_printf("light_smartconfig_timeout\n");		
	light_smartconfig_cnt_clear();	
}

// when system restart after 3 times short time,start smartconfig
int light_smartconfig_check()
{	
	int loop =3;
	light_smartconfig_cnt_add();
	iot_printf("light_smartconfig_cnt %d\n",light_ctrls.light_smartconfig_cnt);	
	if(light_ctrls.light_smartconfig_cnt >= 3){		
		//to do start smartconfig		
		light_ctrls.light_smartconfig_cnt=0;	
		//write flash		
		SaveLightControlStatus();

		while(--loop>0)
		{
			light_smartconfig_led();
			light_smartconfig_led();
		}
		return 1;	
	}

	if(light_smconfig_timer==NULL){		
		light_smconfig_timer = System_timer_setup(5*1000,light_smartconfig_timeout, NULL);	
	}	
	return 0;
}
//add cnt when system start
void light_smartconfig_cnt_add()
{	
	light_ctrls.light_smartconfig_cnt++;
	SaveLightControlStatus();
}
//add cnt when system start after 3 S
void light_smartconfig_cnt_clear()
{	
	light_ctrls.light_smartconfig_cnt=0;	
	//write flash
	SaveLightControlStatus();
}
//alway power on
FLASH_FUNC void light_power_up_control(void)
{
	iot_printf("**************LIGHT GPIO INIT****************\n");
	LoadLightControlStatus();	

	//if(light_ctrls.valid != BOOT_VALID_FLAG)
	{
		//iot_printf("light_ctrls.valid != BOOT_VALID_FLAG\n");
		if(ALinkLightControlLoadConfig(PRODUCT_PIN_MAP)<0)
		{
			if(light_ctrls.valid != BOOT_VALID_FLAG){
				light_init();	
			}
		}
		else {

		}
	}
	iot_printf("light_init valid %x, power_state %d ,pin_polarity %d ,white_pin %d ,warm_pin %d ,red_pin %d ,green_pin %d,blue_pin %d ,smt_cnt %d ,PWM_freq %d\n",
			light_ctrls.valid,
			light_ctrls.power_state ,
			light_ctrls.pin_polarity,
			light_ctrls.cold_white_pin.pin_enabled,
			light_ctrls.warm_white_pin.pin_enabled,
			light_ctrls.red_pin.pin_enabled,
			light_ctrls.green_pin.pin_enabled,
			light_ctrls.blue_pin.pin_enabled,
			light_ctrls.light_smartconfig_cnt,
			light_ctrls.PWM_freq);

	LightGPIO_Init();
	light_ctrls.power_state = light_power_on;
    /*
	light_ctrls.power_state = light_power_on;
	light_ctrls.cold_white_pin.pwm_value = 76; //at least one light.
	light_ctrls.warm_white_pin.pwm_value = 0;
	light_ctrls.red_pin.pwm_value = 0; //at least one light.
	light_ctrls.green_pin.pwm_value = 0;
	light_ctrls.blue_pin.pwm_value = 0;
    */
	//SaveLightControlStatus();
	//light_on_off(0);
	//light_Intensity_control(LIGHT_CW_PIN,100);
	//iot_printf("\n XXXXXXX *** %s ***\n", __func__);
	Light_Set();
}


/*
used in led product test .must check all led
*/
FLASH_FUNC void light_LED_product_test(void)
{
	if(light_ctrls.red_pin.pin_enabled)
	{
		light_Intensity_control(LIGHT_R_PIN,100);
		hal_sleep(200);
		light_Intensity_control(LIGHT_R_PIN,0);
		hal_sleep(200);
	}

	if(light_ctrls.blue_pin.pin_enabled)
	{

		light_Intensity_control(LIGHT_B_PIN,100);
		hal_sleep(200);
		light_Intensity_control(LIGHT_B_PIN,0);
		hal_sleep(200);
	}


	if(light_ctrls.green_pin.pin_enabled)
	{
		light_Intensity_control(LIGHT_G_PIN,100);
		hal_sleep(200);
		light_Intensity_control(LIGHT_G_PIN,0);
		hal_sleep(200);
	}


	if(light_ctrls.warm_white_pin.pin_enabled)  //no warm white light
	{
		light_Intensity_control(LIGHT_WW_PIN,100);
		hal_sleep(200);
		light_Intensity_control(LIGHT_WW_PIN,0);
		hal_sleep(200);
	}



	if(light_ctrls.cold_white_pin.pin_enabled)
	{
		light_Intensity_control(LIGHT_CW_PIN,100);
		hal_sleep(200);
		light_Intensity_control(LIGHT_CW_PIN,0);
		hal_sleep(200);
	}
}


void light_on_off(int on)
{

	if(on)
    {
		iot_printf("************Open ALL**********\n");
		if(light_ctrls.red_pin.pin_enabled
		  && light_ctrls.blue_pin.pin_enabled
		  && light_ctrls.green_pin.pin_enabled)
		{
			light_Intensity_control(LIGHT_R_PIN,255);
			light_Intensity_control(LIGHT_G_PIN,255);
			light_Intensity_control(LIGHT_B_PIN,255);
			light_Intensity_control(LIGHT_CW_PIN,0);
			light_Intensity_control(LIGHT_WW_PIN,0);
		}		
		else if(light_ctrls.warm_white_pin.pin_enabled)  //no warm white light
		{
			light_Intensity_control(LIGHT_WW_PIN,255);
			light_Intensity_control(LIGHT_CW_PIN,0);
		}
		else
		{   
			light_Intensity_control(LIGHT_CW_PIN,255);
			light_Intensity_control(LIGHT_WW_PIN,0);
		}
	}
	else
	{
        iot_printf("************Close ALL**********\n");
		if(light_ctrls.red_pin.pin_enabled
		  && light_ctrls.blue_pin.pin_enabled
		  && light_ctrls.green_pin.pin_enabled)
		{
			light_Intensity_control(LIGHT_R_PIN,0);
			light_Intensity_control(LIGHT_G_PIN,0);
			light_Intensity_control(LIGHT_B_PIN,0);
		}


		if(light_ctrls.warm_white_pin.pin_enabled)  //no warm white light
		{
			light_Intensity_control(LIGHT_WW_PIN,0);
		}	


		if(light_ctrls.cold_white_pin.pin_enabled)  
		{
			light_Intensity_control(LIGHT_CW_PIN,0);
		}
	}

}

void light_Intensity_control(u16 pin,u16 duty)
{
	if(light_ctrls.pin_polarity == light_pin_high_on)
	{
		pwm_start(pin,duty,255-duty);
	}
	else
	{
		//iot_printf("pin %d,%d\n",pin,255-duty);
		pwm_start(pin,255-duty,duty);
	}
}

FLASH_FUNC void Switch_on_off_Light(u8 status){  
	if(status == 1)   
	{    
		light_ctrls.power_state = light_power_on;  
    }
	else   	
	{       
	 	light_ctrls.power_state = light_power_off; 
	}  
	light_pin_control((STRUCT_LIGHTH_CONTROL *)&light_ctrls);
}



/*
1, light has no button for smartconfig and LED indicator.
2, light On/Off and PWM control Pins is compatible for single color and RGB light.
Light pin mapping to module */

void LightGPIO_Init()
{
	u32 sys_st = HW_READ_REG( SMU_SYS_ST);

	//u32 freq = 1000;
	iot_printf("PWM_freq %d\n",light_ctrls.PWM_freq);
	if(light_ctrls.PWM_freq< 1000 || light_ctrls.PWM_freq > 1000000)
	{
		iot_printf("pwm setting error,default frequency 1KHz\n");
		light_ctrls.PWM_freq = 1000;
	}
	pwm_set_prequency(light_ctrls.PWM_freq);//1K
	if((SMU_SYS_ST_RESET_FLAG & sys_st))
	{
		sys_st &= ~(SMU_SYS_ST_RESET_FLAG);
		HW_WRITE_REG(SMU_SYS_ST, sys_st);
	}else
	{
		if((iot_boot_volatile_sect.valid_iot_bootInitRegister != BOOT_VALID_FLAG)||
			(iot_boot_volatile_sect.iot_bootInitRegister_param.len == 0) ||
			(HW_READ_REG(iot_boot_volatile_sect.iot_bootInitRegister_param.addr[0])
			!=iot_boot_volatile_sect.iot_bootInitRegister_param.value[0])) {
			iot_printf(" ***Init PWM ***\n");
			//Console_SetPolling(1);

			if(light_ctrls.cold_white_pin.pin_enabled == 1)
			{
				//iot_printf("	***Init Coid PWM **LIGHT_CW_PIN %x*\n",LIGHT_CW_PIN);
				gpio_set_pin_func(LIGHT_CW_PIN, PWM_FUNC);
				
				//iot_printf("	***Init Coid PWM clock source***\n");
				pwm_set_clock_source(LIGHT_CW_PIN, TRUE);
			}

			if(light_ctrls.warm_white_pin.pin_enabled == 1)
			{
				//iot_printf("	***Init Warm PWM ***\n");
				//iot_printf("	***LIGHT_CW_PIN %x*\n",LIGHT_CW_PIN);
				gpio_set_pin_func(LIGHT_WW_PIN, PWM_FUNC);
				//iot_printf("	***Init Warm PWM clock source***\n");
				pwm_set_clock_source(LIGHT_WW_PIN, TRUE);
			}

			if(light_ctrls.red_pin.pin_enabled == 1)
			{
				//iot_printf("	***Init Red PWM ***\n");
				light_Intensity_control(LIGHT_R_PIN,0);
				gpio_set_pin_func(LIGHT_R_PIN, PWM_FUNC);
				//iot_printf("	***Init Red PWM clock source***\n");
				pwm_set_clock_source(LIGHT_R_PIN, 1);
			}

			if(light_ctrls.green_pin.pin_enabled == 1)
			{
				//iot_printf("	***Init Green PWM ***\n");
				gpio_set_pin_func(LIGHT_G_PIN, PWM_FUNC);
				//iot_printf("	***Init Green PWM clock source***\n");
				pwm_set_clock_source(LIGHT_G_PIN, 1);
				light_Intensity_control(LIGHT_G_PIN,0);
			}

			if(light_ctrls.blue_pin.pin_enabled == 1)
			{
				//iot_printf("	***Init Blue PWM ***\n");

				gpio_set_pin_func(LIGHT_B_PIN, PWM_FUNC);
				//iot_printf("	***Init Blue PWM clock source***\n");
				pwm_set_clock_source(LIGHT_B_PIN, 1);
				light_Intensity_control(LIGHT_B_PIN,0);
			}
		}
	}
}




/***************************************************
End of smartconfig fifo mode
**************************************************/


FLASH_FUNC void  Alink_smart_monitor_thread(void *param)
{
	int timeout=0;
	unsigned int time_ms, timestamp_ms;
	enum HAL_SLEEP_MODE sleep_back=hal_get_sleep_mode();
	NOT_USED_POINTER(param);
	time_ms = hal_time_get();
	hal_set_sleep_mode(HAL_NO_SLEEP);
	
	while(1)  //atbm_wifi_wait_get_ipaddr_ok is 10s blocking function.
	{
		if((atbm_wifi_is_get_ipaddr_ok()))  //atbm_wifi_wait_get_ipaddr_ok is blocking function.
		{
			iot_printf("ew smartconfig_notify..sleep_back %d.\n",sleep_back);
			//smartconfig_stop();
			//light_Intensity_control(LIGHT_CW_PIN,100);
			light_Intensity_control(LIGHT_CW_PIN,0);
			light_ctrls.power_state = light_power_on;
			Light_Set();
			hal_set_sleep_mode(sleep_back);
			return;
		}
		light_smartconfig_led();
		timeout++;
		hal_sleep(10);
		
		timestamp_ms = hal_time_get();
		//iot_printf("smartconfig_timeout i:%d time:%d...\n", i, timestamp_ms);
		
		if(timestamp_ms > (time_ms + 180000))
		{
			break;
		}
	}

	awss_stop();
	awss_thread_delete();
	light_ctrls.power_state = light_power_on;	
	Light_Set();	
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
	
	//light_Intensity_control(LIGHT_CW_PIN,155);
}


#define CONFIG_ALI_SMART_CFG_STK_SIZE 1024

FLASH_FUNC void Alink_startSmartconfig()
{
	awss_test_main();
	sys_thread_new("ali_smt_monitor", Alink_smart_monitor_thread, NULL,CONFIG_ALI_SMART_CFG_STK_SIZE,CONFIG_LMAC_THREAD_PRIORITY);
}
/*
!!! NOTE:  ALI_TIME_ZONE_OFFSET may need change if not used in china
*/
FLASH_FUNC void Alink_network_init(void)
{
	int iter = 0;
	
	Console_SetPolling(1);
	iot_printf("Alink_network_init:[%d] ALI_TIME_ZONE_OFFSET may need change if not used in china\n",lmac_Time());
	os_memcpy(&flash_user_key_bak,&iot_boot_const_sect.device_param, sizeof(flash_user_key_bak));
	
	ALinkLightControlLoadKey(flash_user_key_bak.key_data);
    //Console_SetPolling(1);
	light_power_up_control();
	sntp_system_thread(); 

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
	
	//light_smartconfig_check need after keyAndLedInit && light_power_up_control
	if(light_smartconfig_check()) {
		goto  __start_smart;
	}
#if 0
	hal_sleep(1000);
    /*whether to go into test mode*/
	iot_printf("whether to go into test mode\n");
	if(atbm_wifi_scan() == 0)
	{
		while(atbm_wifi_scan_is_done()==0){
			iot_printf("wait scan done1\n");
			hal_sleep(500);
		}
		hal_sleep(1000);
		//iot_printf("+++++whether to go into test mode+++++\n");
	    atbm_wifi_process_scan_result(atbm_wifi_scan_name);
	}
#endif //0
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
			iot_printf("\n  Alink_startSmartconfig! \n");		
			//Alink_startSmartconfig();
			//set_ApControl_InitState(false);
			solo_example();
		}
		else{
			//if(colinkStrlen(pColinkInfoSetting->software_version) < 5){
			///	colinkStrcpy(pColinkInfoSetting->software_version,VERDION);
			//}
			//iot_printf("current software version : %s \n",pColinkInfoSetting->software_version);
			//set_ApControl_InitState(true);
			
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

#endif //0
