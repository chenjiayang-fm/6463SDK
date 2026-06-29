/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "gpio.h"
#include "powersave.h"
#include "app_flash_param.h"
#include "hw_defs.h"
#include "uart/uart.h"
#if (USE_HI_SDIO)
#include "hi_sdio.h"
extern u32 wakeup_wifi_gpio;
extern u32 wakeup_host_gpio;
#endif //#if (USE_HI_SDIO)

#define OS_TICKER_INTV				(1000/configTICK_RATE_HZ)//ms
#define OS_TICKER_INTERVEL			(OS_TICKER_INTV*1000)//us

int g_wk_id_map=0;//hw wakeup id, define in RTL,对应gpio的wakeid被设置为可以唤醒sleep时,这个变量的bit设置为1
static int g_wk_id_low_level_map=0;
static int g_wk_gpio_internal_id_low=0;
static int g_wk_gpio_internal_id_high=0;

extern bool g_os_init_done;
extern	struct flash_boot_volatile_section iot_boot_volatile_sect;
extern	struct flash_boot_const_section iot_boot_const_sect;
extern struct Sleep_Wakeup_Debug sleep_dbg;
extern u32 ps_dtim_wake_up_flag;
extern u32 g_16101084TmpREG;
extern u32 g_16101148TmpREG;

extern void __nds32__standby_no_wake_grant();

//func
extern  void atbm_uart0_init(void);
extern  void HAL_I2C_Config_RESUME();
extern  void AtbmGotoSleep(uint32 u32miniSleepTime,uint8 wakeuptask/*lmac=1,hmac=2*/);
extern uint32  TI_TimeToNextTimeout(void);
extern uint32  System_timer_TimeToNextTimeout(void);
extern void lmac_SetEvent(uint32 Event);;
extern void hal_iot_lightsleep(u32 xExpectedIdleTime);


/*this function is call after cpu wakeup,
resume after system resume
*/
extern	struct flash_boot_volatile_section iot_boot_volatile_sect;
extern	struct flash_boot_const_section iot_boot_const_sect;
extern  void atbm_uart0_init(void);
extern  void HAL_I2C_Config_RESUME();

hal_void_callback_f g_hw_prepare=NULL;
hal_void_callback_f g_hw_resume=NULL;
hal_void_callback_f g_sw_prepare=NULL;
hal_void_callback_f g_sw_resume=NULL;

volatile u32 pwm_reg1=0;
volatile u32 pwm_reg2=0;
volatile u32 pwm_reg3=0;
void pwm_reg_backup()
{
	pwm_reg1=HW_READ_REG(0x1740005c);
	pwm_reg2=HW_READ_REG(0x17400060);
	pwm_reg3=HW_READ_REG(0x1740008c);	
}
void pwm_reg_resume()
{
	HW_WRITE_REG(0x1740005c,pwm_reg1);
	HW_WRITE_REG(0x17400060,pwm_reg2);
	HW_WRITE_REG(0x1740008c,pwm_reg3);	
}

/**
 * @brief  Register hardware callback func of light_sleep or long_sleep.
 *
 * @par Description:
 *         Register hardware callback func of light_sleep or long_sleep.CNcomment:设置睡眠阶段硬件相关回调函数CNend
 CNcomment:prepare函数在芯片实际休眠前执行，resume函数在睡醒时执行。CNend
 * @param  prepare     [IN] type #hal_void_callback_f Callback func of sleep.CNcomment:睡眠准备阶段回调函数CNend
 * @param  resume      [IN] type #hal_void_callback_f Callback func of wake up.CNcomment:唤醒阶段回调函数CNend
 *
 * @see  None
 */
void hal_lpc_register_hw_handler(hal_void_callback_f prepare, hal_void_callback_f resume)
{
	g_hw_prepare=prepare;
	g_hw_resume=resume;
}

/**
 * @brief  Register software callback func of light_sleep or long_sleep.
 *
 * @par Description:
 *         Register software callback func of light_sleep or long_sleep.CNcomment:设置睡眠阶段软件相关回调函数CNend
 CNcomment:prepare函数在系统休眠前执行，resume函数在睡醒时执行。CNend
 * @param  prepare     [IN] type #hal_void_callback_f Callback func of sleep.CNcomment:睡眠准备阶段回调函数,一般用作外设状态保存CNend
 * @param  resume      [IN] type #hal_void_callback_f Callback func of wake up.CNcomment:唤醒阶段回调函数,一般用作外设初始化CNendCNend
 * @example  hal_lpc_register_sw_handler(hal_ps_suspend,hal_ps_resume);
 * @see  None
 */
void hal_lpc_register_sw_handler(hal_void_callback_f prepare, hal_void_callback_f resume)
{
	g_sw_prepare=prepare;
	g_sw_resume=resume;
}

/*
<Rhea_digital_top.docx>
Rhea light sleep gpio唤醒有31个唤醒io，相关寄存器如下。
使能：16101148[14:0]，16101084[15:0]
极性：16101148[30:16]，16101084[31:16]
指示：161001a0[30:0]或161001ac[30:0]
指示清除：
1）	清除161001a0：唤醒后软件读走该值，将使能寄存器对应比特配为0，两个rc cycle后即可清除该指示寄存器。
2）	清除161001ac：对指示寄存器直接写0。
*/
int hal_ps_gpio_wakeup_set(u8 internel_gpio,bool low_level)
{
	u32 PWR_Config_Reg_Data;
	int wk_io = 0;

	wk_io = gpio_internel2wkup_id(internel_gpio);
	if (wk_io == GPIO_WKID_INVALID){
		return -1;
	}

	if (wk_io < 16){
		if (low_level){
			g_16101084TmpREG &= ~BIT(wk_io);//remove enable
			g_16101084TmpREG |= BIT(wk_io+16);//set wk level
			g_16101084TmpREG |= BIT(wk_io);//set enable
		}
		else {
			g_16101084TmpREG &= ~BIT(wk_io);//remove enable
			g_16101084TmpREG &= ~BIT(wk_io+16);//set wk level
			g_16101084TmpREG |= BIT(wk_io);//set enable
		}
	}
	else {
		if (low_level){
			g_16101148TmpREG &= ~BIT(wk_io-16);//remove enable
			g_16101148TmpREG |= BIT(wk_io);//set wk level
			g_16101148TmpREG |= BIT(wk_io-16);//set enable
		}
		else {
			g_16101148TmpREG &= ~BIT(wk_io-16);//remove enable
			g_16101148TmpREG &= ~BIT(wk_io);//set wk level
			g_16101148TmpREG |= BIT(wk_io-16);//set enable
		}
	}

	if (internel_gpio < 32){
		g_wk_gpio_internal_id_low |= BIT(internel_gpio);
	}
	else {
		g_wk_gpio_internal_id_high |= BIT(internel_gpio-32);
	}

	g_wk_id_map |= BIT(wk_io);
	g_wk_id_low_level_map &= ~ BIT(wk_io);
	g_wk_id_low_level_map |= (low_level?BIT(wk_io):0);
	gpio_set_pin_func(internel_gpio,GPIO_FUNC);
	gpio_input_config(internel_gpio);
	return 0;
}

int hal_ps_gpio_wakeup_remove(u8 internel_gpio)
{
	int wk_io = 0;

	wk_io=gpio_internel2wkup_id(internel_gpio);
	if (wk_io == GPIO_WKID_INVALID){
		return -1;
	}

	if (wk_io < 16){
		g_16101084TmpREG &= ~BIT(wk_io);//remove enable
		g_16101084TmpREG &= ~BIT(wk_io+16);//remove wk level
	}
	else {
		g_16101148TmpREG &= ~BIT(wk_io-16);//remove enable
		g_16101148TmpREG &= ~BIT(wk_io);//remove wk level
	}

	if (internel_gpio < 32){
		g_wk_gpio_internal_id_low &= ~ BIT(internel_gpio);
	}
	else {
		g_wk_gpio_internal_id_high &= ~ BIT(internel_gpio-32);
	}

	g_wk_id_map &= ~ BIT(wk_io);
	g_wk_id_low_level_map &= ~ BIT(wk_io);
	return 0;
}

int hal_ps_gpio_wakeup_clear()
{
	g_16101084TmpREG = 0;//clear all
	g_16101148TmpREG = 0;//clear all
	g_wk_gpio_internal_id_low = 0;
	g_wk_gpio_internal_id_high = 0;
	g_wk_id_map = 0;
	g_wk_id_low_level_map = 0;
	return 0;
}
/*
no gpio wakeup return -1;
else return gpio num
*/
int hal_ps_gpio_wakeup_get()
{
	if (((g_16101084TmpREG&0xffff)==0) && ((g_16101148TmpREG&0x7fff)==0)){
		return -1;
	}
	return g_wk_id_map;
}
/*
this function is call in sleep function,
can used to save hardware register,
example spi2/spi3/dma,
after wakeup you need reinit this hardware register
*/

NO_FLASH_PS_FUNC void hal_ps_suspend()
{
#ifdef CONFIG_SPI_SLAVE_FUNC
	HiSpi_backupFormat();
#endif
#if (USE_HI_SDIO)
	HI_SDIO_SUSPEND();
#endif  //#if (USE_HI_SDIO)
	if(g_sw_prepare)
	{
		g_sw_prepare();
	}
}

/*can sleep return 1,else return 0*/
NO_FLASH_PS_FUNC bool hal_ps_suspend_early()
{
#if (USE_HI_SDIO)
	if(!HOST_SDIO_can_sleep()){
		sleep_dbg.lightsleep_prevent_condition5_event1++;
		return 0;
	}
#endif  //#if (USE_HI_SDIO)

	//check if have gpio wakeup busy
	bool gpio_value;
	int wk_gpio=0;
	long long i=0;
	if ((g_16101084TmpREG&0xffff) || (g_16101148TmpREG&0x7fff)){
		for (i=0;i<31;i++){
			if (g_wk_id_map & BIT(i)){
				wk_gpio = gpio_wkup_id2internal_id(i);
				if (get_gpio_dir_value(wk_gpio)){
					//iot_printf("suspend_early: gpio[%d] config may err\n",i);
				}
				else {
					gpio_value = gpio_input_value(wk_gpio);
					// 0 ---> high wakeup
					// 1----> low wakeup
					if (((i<16)&&(g_16101084TmpREG&BIT(i+16)))
						|| ((i>=16)&&(g_16101148TmpREG&BIT(i)))){//low wakeup
						if(gpio_value==0){
							sleep_dbg.lightsleep_prevent_condition5_event2++;
							return 0;//not sleep
						}
					}
					else {//high wakeup
						if(gpio_value==1){
							sleep_dbg.lightsleep_prevent_condition5_event2++;
							return 0;//not sleep
						}
					}
				}
			}
		}
	}
	return 1;
}

/*
this function is call after cpu wakeup,
resume before system resume(CPU/pinmux/WIFI)
so this function must run in ITCM/NOCACHE
*/
NOCACHE_NOFLASH_FUNC void hal_ps_resume_early()
{
	atbm_uart0_init();
	if(g_hw_resume)
	{
		g_hw_resume();
	}
}

NOCACHE_NOFLASH_FUNC void hal_ps_resume()
{
#if USE_HI_SDIO
	HI_SDIO_RESUME();
#endif//USE_HI_SDIO
	/*
	UART_change_params(iot_boot_volatile_sect.uart_param.uart_Baudrate,
						iot_boot_volatile_sect.uart_param.uart_DataBits, 
						iot_boot_volatile_sect.uart_param.uart_StopBits,
						iot_boot_volatile_sect.uart_param.uart_Parity);
	*/
	//wifi_printk(WIFI_ATCMD,"uart_Baudrate %d\n",iot_boot_volatile_sect.uart_param.uart_Baudrate);
#if (FPGA == 1)
	UART1_Init(0);
#endif

#ifdef CONFIG_SPI_SLAVE_FUNC
	HiSpi_resetRxTxFifo_Nolock();
#endif
	HAL_I2C_Config_RESUME();
	pwm_reg_resume();

	if(g_sw_resume)
	{
		g_sw_resume();
	}
}

/*
the io status in light sleep mode;
if you not used this io , you must set ths io to  high-z
具体请看:<ATBM6461 wifi  IOT spec.doc> 14.1	WiFi iot GPIO 使用

*/
NOCACHE_NOFLASH_FUNC void hal_light_sleep_gpio_cfg()
{
	u32 GPIO_NoInputOutput = 0;//gpio high-z->GPIO宏值不超过31,例GPIO6->BIT(GPIO6)
	u32 GPIO_NoInputOutput2 = 0;//gpio high-z->GPIO宏值超过31,例GPIO37->BIT(GPIO37-32)

	HW_WRITE_REG(0x17400004, 0x26092609);
	HW_WRITE_REG(0x17400008, 0x26092609);
	#if !SLEEP_REETENTION_SDIO
	HW_WRITE_REG(0x1740000c, 0x26092609);
	HW_WRITE_REG(0x17400010, 0x26092609);
	HW_WRITE_REG(0x17400014, 0x26092609);
	#endif
	HW_WRITE_REG(0x17400024, 0x26092609);
	HW_WRITE_REG(0x17400028, 0x26092609);
	HW_WRITE_REG(0x1740002c, 0x26092609);
	HW_WRITE_REG(0x17400030, 0x26092609);
	//HW_WRITE_REG(0x17400034, 0x26082608);//i2c_debugger
	HW_WRITE_REG(0x17400034, 0x26092609);//i2c_gpio
	HW_WRITE_REG(0x17400038, 0x26092609);
	HW_WRITE_REG(0x1740003c, 0x26092609);
	HW_WRITE_REG(0x17400040, 0x26092609);
	HW_WRITE_REG(0x17400044, 0x26092609);
	HW_WRITE_REG(0x17400048, 0x26092609);
	HW_WRITE_REG(0x1740004c, 0x26092609);
	HW_WRITE_REG(0x17400140, 0x26092609);
	HW_WRITE_REG(0x17400144, 0x26092609);

	//set GPIO to  no-input no-output
#if 0
	HW_WRITE_REG(0x16800024,HW_READ_REG(0x16800024)&~GPIO_NoInputOutput);
	HW_WRITE_REG(0x16800028,HW_READ_REG(0x16800028)&~GPIO_NoInputOutput);
	HW_WRITE_REG(0x16800034,HW_READ_REG(0x16800034)&~GPIO_NoInputOutput);
	HW_WRITE_REG(0x16800024+0x80,HW_READ_REG(0x16800024+0x80)&~GPIO_NoInputOutput2);
	HW_WRITE_REG(0x16800028+0x80,HW_READ_REG(0x16800028+0x80)&~GPIO_NoInputOutput2);
	HW_WRITE_REG(0x16800034+0x80,HW_READ_REG(0x16800034+0x80)&~GPIO_NoInputOutput2);
#else
	//All gpio set high-z, except flash_io
	HW_WRITE_REG(0x16800024,HW_READ_REG(0x16800024)&0xFC00);
	HW_WRITE_REG(0x16800028,HW_READ_REG(0x16800028)&0xFC00);
	HW_WRITE_REG(0x16800034,HW_READ_REG(0x16800034)&0xFC00);
	HW_WRITE_REG(0x16800024+0x80,0x0);
	HW_WRITE_REG(0x16800028+0x80,0x0);
	HW_WRITE_REG(0x16800034+0x80,0x0);
#endif

	if (1)
	{
		u32 regaddr,pull;
		int wk_gpio;
		int i;

		for (i=0; i<31; i++){
			if (g_wk_id_map & BIT(i)){
				wk_gpio = wkid_map_internal_gpio[i];
				regaddr = 0x17400000+(wk_gpio/2)*4+4;
				if(wk_gpio >= 38){
					regaddr = 0x17400140+((wk_gpio-38)/2)*4;
				}
				if (g_wk_id_low_level_map & BIT(i)){
					pull = PIN_PULL_UP;
				}
				else {
					pull = PIN_PULL_DOWN;
				}
				if (wk_gpio & 1){
					HW_WRITE_REG_BIT(regaddr, 28, 27, pull);
				}
				else {
					HW_WRITE_REG_BIT(regaddr, 12, 11, pull);
				}
			}
		}
	}

	if (g_hw_prepare)
	{
		g_hw_prepare();
	}
}

static bool hal_is_light_sleep_en()
{
	//判断系统是否已经初始化完成
	if((g_os_init_done==0) || (iot_boot_volatile_sect.wifi_param.system_sleep_mode != HAL_LIGHT_SLEEP)){
		//iot_printf("system_sleep_mode %d\n",iot_boot_volatile_sect.wifi_param.system_sleep_mode);
		sleep_dbg.lightsleep_prevent_condition1++;
		return 1;
	}
	//判断系统的RTC 是否已经有足够时间来启动
	if (hal_get_os_ms_time() < FIRST_SLEEP_BEFORE_TIMEOUT){
		sleep_dbg.lightsleep_prevent_condition2++;
		return 1;
	}
	return 0;
}

static bool hal_uart_is_busy()
{
//in order to get more timer to sleep 
//we not need to wait printf uart busy
#if 0
	Console_SetPolling(1);
	if((!CONSOLE_UART(is_tx_empty)())){			
		return true;
	}
#endif //0
	return false;
}

//用于判断外设，系统等是否可以休眠
static unsigned char hal_is_can_sleep(void)
{
	//uint32   IState;
	//unsigned char CanSleep = 0;
	
	
	//判断sdio/gpio唤醒等其他外设是否可以休眠
	if(hal_ps_suspend_early()==0)
	{
		sleep_dbg.lightsleep_prevent_condition5++;
		return 0;
	}

	
	//判断uart是否可以休眠
	if(hal_uart_is_busy())
	{
		sleep_dbg.lightsleep_prevent_condition6++;
		return 0;
	}
	
	
	//判断wifi，系统是否允许休眠
	//IState = OS_DisableFiqIrq();
	if (atbmwifi_is_taskbusy())
	{
		sleep_dbg.lightsleep_prevent_condition7++;
		return 0;
	}	
	if (atbmwifi_is_powerbusy())
	{
		sleep_dbg.lightsleep_prevent_condition8++;
		return 0;
	}	
	if (hal_system_get_powerbusy())
	{
		sleep_dbg.lightsleep_prevent_condition9++;
		return 0;
	}
	//CanSleep = !(atbmwifi_is_taskbusy()||
	//	       atbmwifi_is_powerbusy()||
	//	       hal_system_get_powerbusy());
	//OS_RestoreFiqIrq(IState);
	pwm_reg_backup();

	return 1;
}
//extern u32 s_gpioWakeupStatusFlagMask_bak;
#if FPGA
bool g_cpustandby = 0;
#else
bool g_cpustandby = 1;
#endif
#define STANDBY_WHEN_IDLE()		if(g_cpustandby) {__nds32__standby_no_wake_grant();}
//this func (portSUPPRESS_TICKS_AND_SLEEP )is call idle task to check is can sleep
NO_FLASH_OS_FUNC void vApplicationLightSleep(TickType_t xExpectedIdleTime)
{
	eSleepModeStatus eSleepStatus;

	//判断是否是lightsleep 模式
	if (hal_is_light_sleep_en()){
		STANDBY_WHEN_IDLE();
		return;
	}

	//判断OS 状态
	eSleepStatus = eTaskConfirmSleepModeStatus();
	if(eSleepStatus == eAbortSleep)	{
		//DBG_Printf("eAbortSleep\n");
		sleep_dbg.lightsleep_prevent_condition3++;
		STANDBY_WHEN_IDLE();
	}
	else if(eSleepStatus == eNoTasksWaitingTimeout)	{
		//DBG_Printf("eNoTasksWaitingTimeout\n");
		sleep_dbg.lightsleep_prevent_condition4++;
		STANDBY_WHEN_IDLE();
	}
	else {
		//hal_is_can_sleep function will check PowerBusyEvents && SchedulerEvents
		if (hal_is_can_sleep())
		{
			//goto sleep
			hal_iot_lightsleep(xExpectedIdleTime);
		}
		else {
			STANDBY_WHEN_IDLE();
		}
	}
}

void handler_sw_suspend()
{
	//#if (USE_HI_SDIO)
	///HI_SDIO_SUSPEND();
	//#endif  //#if (USE_HI_SDIO)
}

void handler_hw_suspend()
{
	//gpio high-z
	//HW_WRITE_REG(0x17400004, 0x26092609);
}

void handler_sw_resume()
{
	/*UART_change_params(iot_boot_volatile_sect.uart_param.uart_Baudrate,
							iot_boot_volatile_sect.uart_param.uart_DataBits, 
							iot_boot_volatile_sect.uart_param.uart_StopBits,
							iot_boot_volatile_sect.uart_param.uart_Parity);*/
}

void handler_hw_resume()
{
}

//#define DEBUG_HEART 1
#if DEBUG_HEART

PRIVATE struct system_timer * heartTimer;
/*
这个函数正常时用不到,主要用在客户觉得唤醒按钮没有用,但是又不触发wdt的情况debug使用
这种情况下通常是由于客户修改导致哪个task阻塞住了,但是wifi task又能正常喂狗,所以可以利用wifi task来打印task状态
注意:如果打印不全需要将hal_uart_is_busy中的判断打开,将Console_Putc中的
	if (Console.Polling)
    修改为 if (1)
具体请看:<AN9404 ATBM6441 SDK移植注意事项.docx>的第10章
*/
static NORELOC void ITCM_PRI2_FLASH_FUNC powersave_heart_func(void * param)
{
	u32 flags= OS_DisableFiqIrq();
	
	iot_printf("0x17400004 :%x\n",HW_READ_REG(0x17400004));
	iot_printf("0x17400008 :%x\n",HW_READ_REG(0x17400008));
	iot_printf("0x17400050 :%x\n",HW_READ_REG(0x17400050));
	iot_printf("0x16101084 :%x\n",g_16101084TmpREG);
	iot_printf("0x16101148 :%x\n",g_16101148TmpREG);
	iot_printf("g_wk_id_map :%x\n",g_wk_id_map);
	iot_printf("g_wk_id_low_level_map :%x\n",g_wk_id_low_level_map);
	AT_Sleep_debug(NULL);
	s_gpioWakeupStatusFlagMask_bak=0;
	xTaskAllStackShow();

	OS_RestoreFiqIrq(flags);

	System_timer_start(heartTimer, 20000);//20s
}

static void powersave_debug_heart_init()
{
	
	heartTimer = System_timer_malloc(powersave_heart_func, NULL);
	System_timer_start(heartTimer, 20000);//20s

}

#endif //DEBUG_HEART


void powersave_init()
{
	hal_lpc_register_sw_handler(handler_sw_suspend,handler_sw_resume);
	hal_lpc_register_hw_handler(handler_hw_suspend,handler_hw_resume );
	
    //JUST FOR DEBUG
	//powersave_debug_heart_init();
}

