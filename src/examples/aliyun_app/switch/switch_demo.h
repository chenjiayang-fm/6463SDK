#ifndef _SWITCH_DEMO_H_
#define _SWITCH_DEMO_H_
/***********************************************
*
* Ϳѻ3s module Light
*
**********************************************/
#define MODULE_IO15 ATBM_GPIO12
#define MODULE_IO16 ATBM_GPIO17
#define MODULE_IO14 ATBM_GPIO23
#define MODULE_IO12 ATBM_GPIO3
#define MODULE_IO13 ATBM_GPIO22
#define MODULE_TXD  ATBM_GPIO21
#define MODULE_RXD  ATBM_GPIO20
#define MODULE_IO5  ATBM_GPIO0
#define MODULE_IO4  ATBM_GPIO1
#define MODULE_IO0  ATBM_GPIO2
#define MODULE_IO2  ATBM_GPIO18


//#ifdef DEBUG_KEY
/*Predefined pin for debug */
#define OUTLET_1_PIN  	MODULE_IO5
#define OUTLET_2_PIN  	MODULE_IO13
#define OUTLET_3_PIN  	MODULE_IO4
#define OUTLET_4_PIN      MODULE_IO12


#define OUTLET1_BT_PIN    MODULE_IO0   
#define OUTLET2_BT_PIN    MODULE_IO2
#define OUTLET3_BT_PIN    MODULE_IO14   //smart config. or single short Press for single.
#define OUTLET4_BT_PIN    MODULE_IO16

//#define SWITCH_STATUS_PIN MODULE_IO15  //GPIO12
//#define SWITCH_LED_PIN  MODULE_IO14  //wifi status
#define SWITCH_LED_PIN  MODULE_IO15 //wifi status
/*end of prefined pins ************************/
//#endif



/*note: time zone ,you may need change it ,when country change*/
#define ALI_TIME_ZONE_OFFSET 8//+8 hour


#define POWER_PIN   		multi_switch.cur_switch_ctrls.outlet[0].outlet_gpio_idx//rx 
#define LED_PIN      		multi_switch.led_gpio_idx
#define BT_PIN0       		multi_switch.cur_switch_ctrls.outlet[0].button_gpio_idx//rx 
#define BT_PIN1       		multi_switch.cur_switch_ctrls.outlet[1].button_gpio_idx//rx 
#define BT_PIN2       		multi_switch.cur_switch_ctrls.outlet[2].button_gpio_idx//rx 
#define BT_PIN3       		multi_switch.cur_switch_ctrls.outlet[3].button_gpio_idx//rx 



#define MULTI_SWITH_PORT_NUM 4  //the minimum value is 4, should not less than it.

/**
* Small lamp status macro definition.
*/
#define SWITCH_ON       (0x0)
#define SWITCH_OFF      (0x1)
//power gpio set
#define POWER_PIN_ON       (0x1)
#define POWER_PIN_OFF      (0x0)

//power state
#define POWER_ON       (0x0)
#define POWER_OFF      (0x1)


typedef enum eSwitchPinPolarityType
{
	switch_pin_low_on     = 0,
	switch_pin_high_on      = 1  
}eSWITCH_Pin_Polarity_TYPE;



struct multi_switch_pin_ctrl
{
	unsigned char pin_enabled;
	unsigned char on_off;  
	unsigned char outlet_gpio_idx;
	unsigned char button_gpio_idx;
	unsigned char /*eSWITCH_Pin_Polarity_TYPE*/ pin_polarity;

	unsigned char reserved[3];
};

/*2,3,4 multi-switch control struct, used for current control command and flash save last state */
typedef struct multi_switch_ctrl_struct
{
	struct multi_switch_pin_ctrl outlet[MULTI_SWITH_PORT_NUM];
	/*
	* reserved.
	*/
}STRUCT_MULTI_SWITCH_CONTROL;

enum smartconfig_state{
	SMART_CONFIG_IDEL=0,
	SMART_CONFIG_RUNNING,
	SMART_CONFIG_STOPING	
};





typedef enum eSwithchPinPowerOnState
{
	E_STATE_OFF =  0,
	E_STATE_ON =   1,
	E_STATE_STAY = 2
}eSWITCH_POWER_UP_STATE;


struct multi_switch_power_on_state{
	unsigned char     pin_enabled;
	unsigned char /*eSWITCH_POWER_UP_STATE*/   power_up_state;
};


/*1,2,3,4 multi-switch power on state struct */
typedef struct multi_switch_power_on_struct
{  
	struct multi_switch_power_on_state outlet[MULTI_SWITH_PORT_NUM];
	/*
	* indicator etc.
	*/
}STRUCT_MULTI_SWITCH_POWER_ON_STATE;

typedef struct{
	char status;
	char buffer[16];
}status_string;


typedef enum{
	STATUS_A	= 0,//online
	STATUS_B	= 1,//connect fail
	STATUS_C	= 2,//offline
	STATUS_D	= 3,//un-reg
	STATUS_E	= 4,//ota
	STATUS_F	= 5,//smartconfig
	NULL_STATUS,
	
}DEV_STATUS; 

typedef struct multi_swith_struct
{
	/*cur_ctrl is power state from server,	
	same as last state, the data will save to flash and update from flash,
	after control update sate to server.*/	
	unsigned int 						valid;
	unsigned char							  led_gpio_idx;
	unsigned char /*eSWITCH_Pin_Polarity_TYPE*/ led_gpio_polarity;
	STRUCT_MULTI_SWITCH_CONTROL         cur_switch_ctrls;   
	STRUCT_MULTI_SWITCH_POWER_ON_STATE  startup_switch_ctrl;	
}STRUCT_MULTI_SIWTH;

#define SWITCH_PRODUCT_SECRET "SyZPy65ApgOLaZ4r"
#define PRODUCT_PIN_MAP  (&(flash_user_key_bak.key_data[116]))  
#define ALI_PRODUCT_KEY ((flash_user_key_bak.key_data[28] = 0), &(flash_user_key_bak.key_data[16]))//"100003a26d"//"100003a0d1"
#define ALI_DEVICE_NAME ((flash_user_key_bak.key_data[52] = 0), &(flash_user_key_bak.key_data[13]))//"2ca02be8-b16e-4dfe-a2a1-1be5f096ddde"

#endif  //_SWITCH_DEMO_H_
