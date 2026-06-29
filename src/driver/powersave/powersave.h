#ifndef POWER_SAVE_H
#define POWER_SAVE_H
enum {
	GPIO_LOW_WAKEUP=1,
	GPIO_HIGH_WAKEUP=0,
};


#define SLEEP_RTC1_WAKEUP_ENABLE 	 BIT(1)
#define SLEEP_RTC2_WAKEUP_ENABLE 	 BIT(2)
#define SLEEP_GPIO_WAKEUP_ENABLE 	 BIT(6)
#define SLEEP_GPIO_LOW_WAKEUP 		 BIT(10)
#define SLEEP_GPIO_23_WAKEUP  		 (0x7<<7)
#define SLEEP_PWRDOWN_USB			 BIT(14)
#define SLEEP_DEEP_SLEEP_MODE 		 BIT(30)
#define SLEEP_LIGHTSLEEP_MODE 		 BIT(31)

/**
 * @brief  Register hardware callback func of light_sleep or long_sleep.
 *
 * @par Description:
 *         Register hardware callback func of light_sleep or long_sleep.CNcomment:设置睡眠阶段硬件相关回调函数CNend
 *
 CNcomment:prepare函数在芯片实际休眠前执行，resume函数在睡醒时执行。CNend
 * @param  prepare     [IN] type #hal_void_callback_f Callback func of sleep.
 							CNcomment:在芯片实际休眠前执行回调函数,一般用于防止漏电CNend
 * @param  resume      [IN] type #hal_void_callback_f Callback func of wake up.
 							CNcomment:唤醒阶段回调函数,一般不用实现,用于io初始化,这时初始化io,io将不会出现跳变,CNend
 *
 * @see  None
 */
void hal_lpc_register_hw_handler(hal_void_callback_f prepare, hal_void_callback_f resume);

/**
 * @brief  Register software callback func of light_sleep or long_sleep.
 *
 * @par Description:
 *         Register software callback func of light_sleep or long_sleep.CNcomment:设置睡眠阶段软件相关回调函数CNend
 *
 CNcomment:prepare函数在系统休眠前执行，resume函数在睡醒时执行。CNend
 * @param  prepare     [IN] type #hal_void_callback_f Callback func of sleep.
 						CNcomment:睡眠准备阶段回调函数,一般用作外设状态保存CNend
 * @param  resume      [IN] type #hal_void_callback_f Callback func of wake up.
 						CNcomment:唤醒阶段回调函数,一般用作外设初始化CNendCNend
 * @example  hal_lpc_register_sw_handler(hal_ps_suspend,hal_ps_resume);
 * @see  None
 */
void hal_lpc_register_sw_handler(hal_void_callback_f prepare, hal_void_callback_f resume);

#endif  //POWER_SAVE_H
