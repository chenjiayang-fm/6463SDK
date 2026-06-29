/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

// Copyright (C) 2015, altobeam Technology Corp. Confidential Proprietary
#include "hal.h"
#include "os_api.h"
#include "gpio.h"
#include "app_AT_cmd.h"
#include "pwm/pwm.h"

PRIVATE atcgpio100_reg_p dev = (atcgpio100_reg_p)CPE_GPIO_BASE;
PRIVATE volatile UINT32 gpio_isr_flag = 0;
PRIVATE volatile UINT32 gpio_isr_flag_g2 = 0;

void _gpio_udelay(int us);
void Gpio_Default_Handler(UINT32 channel_no);
extern void disable_interrupt(int intr_no);
extern void enable_interrupt(int intr_no);

gpio_handler_p gpio_handler_tab[GPIO_CHANNEL_MAX+1]=
{
	Gpio_Default_Handler,			// 0
	Gpio_Default_Handler,			// 1
	Gpio_Default_Handler,			// 2
	Gpio_Default_Handler,			// 3
	Gpio_Default_Handler,			// 4
	Gpio_Default_Handler,			// 5
	Gpio_Default_Handler,			// 6
	Gpio_Default_Handler,			// 7
//	Gpio_Default_Handler,			// 8
//	Gpio_Default_Handler,			// 9
//	Gpio_Default_Handler,			// 10
//	Gpio_Default_Handler,			// 11
//	Gpio_Default_Handler,			// 12
//	Gpio_Default_Handler,			// 13
//	Gpio_Default_Handler,			// 14
//	Gpio_Default_Handler,			// 15
//	Gpio_Default_Handler,			// 16
//	Gpio_Default_Handler,			// 17
//	Gpio_Default_Handler,			// 18
//	Gpio_Default_Handler,			// 19
//	Gpio_Default_Handler,			// 20
//	Gpio_Default_Handler,			// 21
//	Gpio_Default_Handler,			// 22
//	Gpio_Default_Handler,			// 23
//	Gpio_Default_Handler,			// 24
//	Gpio_Default_Handler,			// 25
//	Gpio_Default_Handler,			// 26
//	Gpio_Default_Handler,			// 27
//	Gpio_Default_Handler,			// 28
//	Gpio_Default_Handler,			// 29
//	Gpio_Default_Handler,			// 30
//	Gpio_Default_Handler,			// 31
};

void Gpio_Default_Handler(UINT32 channel_no)
{
	DBG_Printf("Gpio_Default_Handler channel_no is %d\n",channel_no);
}

NORELOC PRIVATE void gpio_isr(void)
{
	UINT32 loopg1 = 0;
	UINT32 channel = 0;
	UINT32 loopg2 = 0;

	/* Disable DMAC interupt */
	disable_interrupt(IRQ_GPIO_VECTOR);
	//dev->IntrEn = 0;

	gpio_isr_flag = dev->IntrSt;
	loopg1 = gpio_isr_flag;

	gpio_isr_flag_g2 = dev->G2IntrSt;
	loopg2 = gpio_isr_flag_g2;

	for (channel=0; channel<=GPIO_CHANNEL_MAX; channel++)
	{
		if (channel <= 31)
		{
			if (loopg1&0x01)
			{
				(*gpio_handler_tab[channel])(channel);
			}
			loopg1 = loopg1 >> 1;
		}
		else
		{
			if (loopg2&0x01)
			{
				(*gpio_handler_tab[channel])(channel);
			}
			loopg2 = loopg2 >> 1;
		}
	}

	dev->IntrSt = gpio_isr_flag;
	dev->G2IntrSt = gpio_isr_flag_g2;

	enable_interrupt(IRQ_GPIO_VECTOR);
}

/*
 * @ channel_no
 * @ DBPreScale 32us ~ 8ms
 * @ uint us
 */
FLASH_FUNC void gpio_debounce_config(UINT32 channel_no, UINT32 DBPreScale)
{
	if (channel_no < 32)
	{
		DBPreScale = (32*DBPreScale)/1000-1;
		dev->DBCtrl = ATCGPIO100_DB_EXTCLK | DBPreScale;
	dev->DBEn = 1U<<channel_no;
	}
	else
	{
		DBPreScale = (32*DBPreScale)/1000-1;
		dev->G2DBCtrl = ATCGPIO100_DB_EXTCLK | DBPreScale;
	dev->G2DBEn = 1U<<(channel_no-32);
	}
}

FLASH_FUNC void gpio_input_config(UINT32 channel_no)
{
	if (channel_no < 32)
	{
		dev->dir1 |= (GPIO_DIR_OUTPUT<<channel_no);
		dev->dir0 &= ~(GPIO_DIR_OUTPUT<<channel_no);
	}
	else
	{
		dev->G2dir0 &= ~(GPIO_DIR_OUTPUT<<(channel_no-32));
		dev->G2dir1 |= (GPIO_DIR_OUTPUT<<(channel_no-32));
	}
}

FLASH_FUNC void gpio_hight_z_config(UINT32 channel_no)
{
	gpio_set_pin_func(channel_no, GPIO_FUNC);

	//output value is 0
	if (channel_no < 32)
	{
		dev->dout &= ~(0x01 << channel_no);
	}
	else
	{
		dev->G2dout &= ~(0x01 << (channel_no-32));
	}

	//dir no-input no-output
	if (channel_no < 32)
	{
		dev->dir1 &= ~(0x01<<channel_no);
		dev->dir0 &= ~(0x01<<channel_no);
	}
	else
	{
		dev->G2dir0 &= ~(0x01<<(channel_no-32));
		dev->G2dir1 &= ~(0x01<<(channel_no-32));
	}
}

NOCACHE_NOFLASH_FUNC void gpio_output_config(UINT32 channel_no)
{
	if (channel_no < 32)
	{
		dev->dir1 &= ~(GPIO_DIR_OUTPUT<<channel_no);
		dev->dir0 |= (GPIO_DIR_OUTPUT<<channel_no);
	}
	else
	{
		dev->G2dir0 |= GPIO_DIR_OUTPUT<<(channel_no-32);
		dev->G2dir1 &= ~(GPIO_DIR_OUTPUT<<(channel_no-32));
	}
}

/*
value is in GPIO_PULL_UP ~ GPIO_PULL_DOWN
*/
FLASH_FUNC void gpio_pull_value(UINT32 channel_no,bool value)
{
	u32 regaddr;

	regaddr = 0x17400000+(channel_no/2)*4+4;
	if (channel_no >= 38)
	{
		regaddr = 0x17400140+((channel_no-38)/2)*4;
	}

	if (value&0x01)
	{
		if (channel_no&1)
		{
			HW_WRITE_REG_BIT(regaddr,27,27,1);
			HW_WRITE_REG_BIT(regaddr,28,28,0);
		}
		else
		{
			HW_WRITE_REG_BIT(regaddr,11,11,1);
			HW_WRITE_REG_BIT(regaddr,12,12,0);
		}
	}
	else
	{
		if (channel_no&1)
		{
			HW_WRITE_REG_BIT(regaddr,27,27,0);
			HW_WRITE_REG_BIT(regaddr,28,28,1);
		}
		else
		{
			HW_WRITE_REG_BIT(regaddr,11,11,0);
			HW_WRITE_REG_BIT(regaddr,12,12,1);
		}
	}
}

#if FPGA
extern u32 wakeup_wifi_gpio;
#endif
FLASH_FUNC bool gpio_input_value(UINT32 channel_no)
{
	UINT32 din;
#if FPGA
	if (wakeup_wifi_gpio == channel_no)
	{
		return Wakeup_Gpio_Data_Get();
	}
#endif
	if (channel_no < 32)
	{
		din = dev->din;
		return (din>>channel_no & 0x01);
	}
	else
	{
		din = dev->G2din;
		return (din>>(channel_no-32) & 0x01);
	}
}

NOCACHE_NOFLASH_FUNC void gpio_output_value(UINT32 channel_no,bool value)
{
	if (channel_no < 32)
	{
		if (value&0x01)
		{
			dev->dout |= 0x01 << channel_no;
		}
		else
		{
			dev->dout &= ~(0x01 << channel_no);
		}
	}
	else
	{
		if (value&0x01)
		{
			dev->G2dout |= 0x01 << (channel_no-32);
		}
		else
		{
			dev->G2dout &= ~(0x01 << (channel_no-32));
		}
	}
}

FLASH_FUNC void gpio_toggle_value(UINT32 channel_no)
{
	if (channel_no < 32)
	{
		dev->dout ^= (0x01 << channel_no);
	}
	else
	{
		dev->G2dout ^= (0x01 << (channel_no-32));
	}
}

NOCACHE_NOFLASH_FUNC unsigned char  get_gpio_output_value(unsigned char channel_no)
{
	unsigned int u32level = 0;

	if (channel_no < 32)
	{
		u32level = (dev->dout&(0x01 << channel_no));
	}
	else
	{
		u32level = (dev->G2dout&(0x01 << (channel_no-32)));
	}

	return !!u32level;
}

FLASH_FUNC unsigned char  get_gpio_dir_value(unsigned char channel_no)
{
	u32 u8dir = 0;

	if (channel_no < 32)
	{
		u8dir = (dev->dir0&(0x01 << channel_no));
	}
	else
	{
		u8dir = (dev->G2dir0&(0x01 << (channel_no-32)));
	}

	return !!u8dir;
}

FLASH_FUNC unsigned char  get_gpio_pull_value(unsigned char channel_no)
{
	u32 regaddr;
	u8 pull_value;

	if (channel_no > GPIO_CHANNEL_MAX)
	{
		return HAL_FALSE;
	}

	regaddr = 0x17400000+(channel_no/2)*4+4;
	if (channel_no >= 38)
	{
		regaddr = 0x17400140+((channel_no-38)/2)*4;
	}

	if (channel_no&1)
	{
		pull_value = HW_READ_REG_BIT(regaddr,28,27);
	}
	else
	{
		pull_value = HW_READ_REG_BIT(regaddr,12,11);
	}

	return pull_value;
}

/*
	int mode in enum gpio_int_mode
*/
FLASH_FUNC  void gpio_interrupt_config(UINT32 channel_no,enum gpio_int_mode int_mode,void *pCallback)
{
	volatile UINT32 *mode_ptr = &dev->IntrMode0;
	uint32 channel_no_cal = channel_no;
	uint32 startbit;

	if (channel_no_cal >= 32)
	{
		channel_no_cal = channel_no_cal -32;
		mode_ptr = &dev->IntrMode4;
	}

	/*find the interrupt register of current channel no*/
	mode_ptr += channel_no_cal / 8;
	startbit = ((channel_no_cal % 8) * 4);
	HW_WRITE_REG_BIT((uint32)mode_ptr, startbit + 3, startbit, int_mode);

	/*register callback func*/
	gpio_handler_tab[channel_no] = pCallback;
	_gpio_udelay(10);

	/*channel Interrupt enable*/
	if (channel_no < 32)
	{
		dev->IntrEn |= ((UINT32)0x1) << channel_no;
	}
	else
	{
		dev->G2IntrEn |= ((UINT32)0x1) << (channel_no-32);
	}
}

FLASH_FUNC  void gpio_interrupt_disable(UINT32 channel_no)
{
	/*channel Interrupt disable*/
	if (channel_no < 32)
	{
		dev->IntrEn &= ~(((UINT32)0x1) << channel_no);
	}
	else
	{
		dev->G2IntrEn &= ~(((UINT32)0x1) << (channel_no-32));
	}
}
FLASH_FUNC  void gpio_interrupt_enable(UINT32 channel_no)
{
	/*channel Interrupt enable*/
	if (channel_no < 32)
	{
		dev->IntrEn |= ((UINT32)0x1) << channel_no;
	}
	else
	{
		dev->G2IntrEn |= ((UINT32)0x1) << (channel_no-32);
	}
}

FLASH_FUNC void gpio_init(void)
{
	/* Register LISR */
	hal_register_isr(IRQ_GPIO_VECTOR, (void *)gpio_isr, NULL);
	hal_global_int_en(IRQ_GPIO_VECTOR);
}

NOCACHE_NOFLASH_FUNC int gpio_set_pin_func(int pin, enum io_func func)
{
	u32 regaddr;

	if (pin > GPIO_CHANNEL_MAX)
	{
		return HAL_FAILURE;
	}

	regaddr = 0x17400000+(pin/2)*4+4;
	if (pin >= 38)
	{
		regaddr = 0x17400140+((pin-38)/2)*4;
	}

	if (pin&1)
	{
		HW_WRITE_REG_BIT(regaddr,19,16,func);
	}
	else
	{
		HW_WRITE_REG_BIT(regaddr,3,0,func);
	}

	return HAL_SUCCESS;
}

FLASH_FUNC int gpio_set_pin_driver_capability(int pin, enum driver_capability capability)
{
	u32 regaddr;

	if (pin > GPIO_CHANNEL_MAX)
	{
		return HAL_FAILURE;
	}

	regaddr = 0x17400000+(pin/2)*4+4;
	if (pin >= 38)
	{
		regaddr = 0x17400140+((pin-38)/2)*4;
	}

	if (pin&1)
	{
		HW_WRITE_REG_BIT(regaddr,26,25,capability);
	}
	else
	{
		HW_WRITE_REG_BIT(regaddr,10,9,capability);
	}

	return HAL_SUCCESS;
}

FLASH_FUNC int gpio_set_pin_pull(int pin, enum pin_pull pull)
{
	u32 regaddr;

	if (pin > GPIO_CHANNEL_MAX)
	{
		return HAL_FAILURE;
	}

	regaddr = 0x17400000+(pin/2)*4+4;
	if (pin >= 38)
	{
		regaddr = 0x17400140+((pin-38)/2)*4;
	}

	if (pin&1)
	{
		HW_WRITE_REG_BIT(regaddr,28,27,pull);
	}
	else
	{
		HW_WRITE_REG_BIT(regaddr,12,11,pull);
	}

	return HAL_SUCCESS;
}

//internal gpio ---> wakeup id
const u8 internel_gpio_map_wkid[]={
	0,//0
	1,//1
	2,//2
	3,//3
	4,//4
	5,//5
	6,//6
	7,//7
	8,//8
	9,//9
	GPIO_WKID_INVALID,//10
	GPIO_WKID_INVALID,//11
	GPIO_WKID_INVALID,//12
	GPIO_WKID_INVALID,//13
	GPIO_WKID_INVALID,//14
	GPIO_WKID_INVALID,//15
	10,//16
	11,//17
	12,//18
	13,//19
	14,//20
	15,//21
	16,//22
	17,//23
	18,//24
	19,//25
	GPIO_WKID_INVALID,//26
	20,//27
	21,//28
	22,//29
	23,//30
	24,//31
	25,//32
	26,//33
	27,//34
	GPIO_WKID_INVALID,//35
	GPIO_WKID_INVALID,//36
	28,//37
	29,//38
	30,//39
	GPIO_WKID_INVALID,//40
	GPIO_WKID_INVALID,//41
};

//wakeup id ---> internal gpio
const u8 wkid_map_internal_gpio[]={
	WK_GPIO_0,
	WK_GPIO_1,
	WK_GPIO_2,
	WK_GPIO_3,
	WK_GPIO_4,
	WK_GPIO_5,
	WK_GPIO_6,
	WK_GPIO_7,
	WK_GPIO_8,
	WK_GPIO_9,
	WK_GPIO_10,
	WK_GPIO_11,
	WK_GPIO_12,
	WK_GPIO_13,
	WK_GPIO_14,
	WK_GPIO_15,
	WK_GPIO_16,
	WK_GPIO_17,
	WK_GPIO_18,
	WK_GPIO_19,
	WK_GPIO_20,
	WK_GPIO_21,
	WK_GPIO_22,
	WK_GPIO_23,
	WK_GPIO_24,
	WK_GPIO_25,
	WK_GPIO_26,
	WK_GPIO_27,
	WK_GPIO_28,
	WK_GPIO_29,
	WK_GPIO_30,
};

/*********************************************************************
*below is test code. if no need , remove it.
*********************************************************************/
SEC_TEXT_L0_FUNC void _gpio_udelay(int us)
{
	volatile UINT32 loop = 100*us;

	while (loop--)
	{
		;
	}
}

void wifi_ant_switch_init(u8 Is2G4)
{
#if ANT_SWITCH_CTRL //Three-input ANT switch on board existing, using GPIO control ANT switch
	//1. IO mux
	HW_WRITE_REG_BIT(0x17400028, 3, 0, 0x0B); //GPIO18 configed to "pa con" function, pa12
	HW_WRITE_REG_BIT(0x17400028, 19, 16, 0x0B); //GPIO19 configed to "pa con" function, pa13

	//2. pa_sel
	HW_WRITE_REG_BIT(0x17400054, 25, 24, 0x01); //pa 12 vrx
	HW_WRITE_REG_BIT(0x17400054, 27, 26, 0x00); //pa 13 vtx
#endif
}

void wifi_ant_switch_set(u8 Is2G4)
{
#if ANT_SWITCH_CTRL //Three-input ANT switch on board existing, using GPIO control ANT switch
	//3. Vtx/vrx output
	if (1 == Is2G4)
	{//2.4G
		HW_WRITE_REG_BIT(0x1610110C, 14, 11, 0x0F); //vtx
		HW_WRITE_REG_BIT(0x1610110C, 18, 15, 0x00); //vrx
	}
	else
	{//5G
		HW_WRITE_REG_BIT(0x1610110C, 14, 11, 0x0B); //vtx
		HW_WRITE_REG_BIT(0x1610110C, 18, 15, 0x0B); //vrx
	}
#endif
}

/****************************************************************
* 60pin EVB1.0 DCDC control:
* AVDD                    1.4V             1.2V        disable
* DCDC_EN (Pin11)          H                H            L
* GPIO33 (Pin52)           L                H                         
*  AvddVolt: 14--1.4V; 12--1.2V;
*              
****************************************************************/
void gpio_ctl_avdd_dcdc_volt(u8 AvddVolt)
{
	gpio_set_pin_func(33,GPIO_FUNC); 
	HW_WRITE_REG_BIT(0x168000A8, 1, 1, 0x1);
	HW_WRITE_REG_BIT(0x168000B4, 1, 1, 0x0);
	HW_WRITE_REG_BIT(0x168000A4, 1, 1, (14==AvddVolt)?(0x00):(0x01));
}

