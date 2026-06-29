#ifndef __LIGHT_DEMO__
#define __LIGHT_DEMO__


/***********************************************
*
* Í¿Ñ»3s module Light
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


#define  LIGHT_TYPE_SINGLE_COLOR
#define  LIGHT_TYPE_CW_COLOR
#define  LIGHT_TYPE_RGB_COLOR



/*Light pin mapping to module */
#define LIGHT_CW_PIN  MODULE_IO5
#define LIGHT_WW_PIN  MODULE_IO13
#define LIGHT_R_PIN   MODULE_IO4
#define LIGHT_G_PIN   MODULE_IO12
#define LIGHT_B_PIN   MODULE_IO14

/*note: time zone ,you may need change it ,when country change*/
#define ALI_TIME_ZONE_OFFSET 8//+8 hour


typedef enum ALightPinType
{
	light_pin_on_off = 0,
	light_pin_pwm      = 1  
}ALIGHT_PIN_TYPE;

struct light_pin_ctrl
{
	unsigned char   pin_enabled;
	unsigned char   on_off;  
	unsigned char   pwm_value;   
	unsigned char /*ALIGHT_PIN_TYPE*/ pin_type;    /*default PIN type should use PWM value,  only switch like light using on off state*/

};

typedef enum ALightPowerStateType
{
	light_power_off    = 0,
	light_power_on      = 1   
}ALIGHT_POWER_STATE_TYPE;



typedef enum ALightPinPolarityType
{
	light_pin_low_on     = 0,
	light_pin_high_on      = 1  
}ALIGHT_Pin_Polarity_TYPE;

typedef enum ALightType
{
	LIGHT_TYPE_C     = 0,
	LIGHT_TYPE_CW,
	LIGHT_TYPE_RBG,
	LIGHT_TYPE_RBGC,
	LIGHT_TYPE_RBGCW,	
}ALightType;

typedef enum ALightWorkMode
{
	LIGHT_WORKMODE_SET     = 0,//ÊÖ¶¯ 
	LIGHT_WORKMODE_READ	  ,	
	LIGHT_WORKMODE_MOVIE   , 
	LIGHT_WORKMODE_NIGHT   , 
	LIGHT_WORKMODE_LIVE   , 
	LIGHT_WORKMODE_SOFT   , 
}ALightWorkMode;


typedef enum ALightMode
{
	LIGHT_MODE_MONO    = 0,
	LIGHT_MODE_RGB	  ,	
}ALightMode;

#define CONFIG_PIT_PWM 1
typedef struct light_ctrl_struct
{
	unsigned int  valid;
	
	unsigned char /*ALIGHT_POWER_STATE_TYPE */  power_state;  //for all pins
	unsigned char /*ALIGHT_Pin_Polarity_TYPE*/  pin_polarity;
	unsigned char /*ALightType*/ 			LightType;
	unsigned char /*ALightWorkMode*/ 		WorkMode;
	unsigned char /*ALightMode*/ 			LightMode;
	struct light_pin_ctrl cold_white_pin;
	struct light_pin_ctrl warm_white_pin;
	struct light_pin_ctrl red_pin;
	struct light_pin_ctrl green_pin;
	struct light_pin_ctrl blue_pin;
	unsigned char		Brightness;
	unsigned char 	   light_smartconfig_cnt;
	unsigned short      ColorTemperature;
	unsigned short      H;
	unsigned short      V;
	unsigned short      S;	
	u32 PWM_freq;
}STRUCT_LIGHTH_CONTROL;
#define LIGHT_PRODUCT_SECRET "zUfACZnUSWUFUQr6"
#define PRODUCT_PIN_MAP  (&(flash_user_key_bak.key_data[116]))  
#define ALI_PRODUCT_KEY ((flash_user_key_bak.key_data[28] = 0), &(flash_user_key_bak.key_data[16]))//"100003a26d"//"100003a0d1"
#define ALI_DEVICE_NAME ((flash_user_key_bak.key_data[52] = 0), &(flash_user_key_bak.key_data[13]))//"2ca02be8-b16e-4dfe-a2a1-1be5f096ddde"
#define MODEL 	 ((flash_user_key_bak.key_data[96] = 0), &(flash_user_key_bak.key_data[86]))//"C05-X01-GL"

#endif //__LIGHT_DEMO__

