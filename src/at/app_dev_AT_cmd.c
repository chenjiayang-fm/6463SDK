/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  redistribute it and/or modify
 *
*****************************************************************************************************************/


#include "app_AT_cmd.h"
#include "app_flash_param.h"
#include "gpio.h"
#include "uart/uart.h"
#include "pwm/pwm.h"
#include "pmp.h"

struct gpio_params{
		uint8 gpio_dir;
		uint8 gpio_pin;
		uint8 gpio_level;
		uint8 pad;
	};
struct gpio_params gpio_user_set;

	
typedef void (*TIMER_CALLBACK)(void * CallRef);
typedef struct lmac_TIMER_S lmac_TIMER;
struct lmac_TIMER_S
{
	lmac_TIMER *      pNext;     /* Must be the first field */
	lmac_TIMER *      pLast;
	uint32          TimeAtTimeout;
	TIMER_CALLBACK  Callback;
	void *          CallRef;
};

	
	
/*
struct iot_uart_param {
	u32 uart_Baudrate;
	u8	uart_DataBits;
	u8	uart_Parity;
	u8	uart_StopBits;
	u8	reserve;
};*/
extern struct iot_uart_param uart_user_params;
//extern int wifi_chip_id;

//extern bool System_Timer_Start_Ext(lmac_TIMER *timer);

int atbmwifi_efuse_flash_enc_key(const u8 *buff,u32 size);
extern void atbmwifi_fw_efuse_read(u8 *buff,u32 size,u32 offset, bool rf_efuse);
extern void atbmwifi_fw_efuse_write(const u8 *buff,u32 size,u32 offset, bool rf_efuse);
extern PUBLIC bool FLASH_FUNC2 System_Timer_Start_Ext(lmac_TIMER *timer);
//AT+UART_CFG_TMP RATE 115200 LEN 8 STOP 1 PARITY 0
FLASH_FUNC int parse_uart_cmd(char *pLine, uint8 saveflag)
{
	uint32 tmpdata = 0;
	char *str = NULL;
	if (!memcmp("RATE",pLine,strlen("RATE")))
	{	
		str = CmdLine_GetToken(&pLine);
		if(str !=NULL)
		{
			CmdLine_GetInteger(&pLine, &tmpdata);
		}
		if((tmpdata > 5000000)||(tmpdata < 1000))
		{
			return -1;
		}
		uart_user_params.uart_Baudrate	= tmpdata;		
	}else
	{
		return -1;
	}
	if (!memcmp("LEN",pLine,strlen("LEN")))
	{
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&pLine, &tmpdata);
		uart_user_params.uart_DataBits	= (uint8)tmpdata;
	
	}else
	{
		return -1;
	}
	if (!memcmp("STOP",pLine,strlen("STOP")))
	{
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&pLine, &tmpdata);
		uart_user_params.uart_StopBits = (uint8)tmpdata;		
	}else
	{
		return -1;
	}
	if (!memcmp("PARITY",pLine,strlen("PARITY")))
	{
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&pLine, &tmpdata);
		uart_user_params.uart_Parity = (uint8)tmpdata;
	}
	
	if (!memcmp("RTS_CTS",pLine,strlen("RTS_CTS")))  //no RTS CTS control line, here reserved.
	{
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&pLine, &tmpdata);		
		uart_user_params.flow_ctl = (uint8)tmpdata;
	}
	if(saveflag)
	{

			iot_boot_volatile_sect.uart_param.uart_Baudrate = uart_user_params.uart_Baudrate;
			iot_boot_volatile_sect.uart_param.uart_DataBits = uart_user_params.uart_DataBits;
			iot_boot_volatile_sect.uart_param.uart_StopBits = uart_user_params.uart_StopBits;
			iot_boot_volatile_sect.uart_param.uart_Parity   = uart_user_params.uart_Parity;
			iot_boot_volatile_sect.uart_param.flow_ctl 	    = uart_user_params.flow_ctl;
			atbmwifi_flash_param_uartconfig_change();
			wifi_printk(WIFI_ATCMD,"AT+UART_CFG\n");
	}else
		{
			wifi_printk(WIFI_ATCMD,"AT+UART_CFG_TMP\n");
		}	
	return 0;
}

FLASH_FUNC int parse_gpio_value_cmd(char *pLine)
{
	uint32 tmpdata = 0;
	char *str = NULL;
	if (!memcmp("PIN",pLine,strlen("PIN")))
	{	
		str = CmdLine_GetToken(&pLine);
		if(str !=NULL)
		{
			CmdLine_GetInteger(&pLine, &tmpdata);
		}
		gpio_user_set.gpio_pin	= (uint8)tmpdata;			
	}else
	{
		return -1;
	}
	if (!memcmp("VALUE",pLine,strlen("VALUE")))
	{
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&pLine, &tmpdata);
		gpio_user_set.gpio_level  = (uint8)tmpdata;

	}else
	{
		return -1;
	}	
	return 0;
}
FLASH_FUNC int parse_gpio_dir_cmd(char *pLine)
{
	uint32 tmpdata = 0;
	char *str = NULL;
	if (!memcmp("PIN",pLine,strlen("PIN")))
	{	
		str = CmdLine_GetToken(&pLine);
		if(str !=NULL)
		{
			CmdLine_GetInteger(&pLine, &tmpdata);
		}
		gpio_user_set.gpio_pin	= (uint8)tmpdata;			
	}else
	{
		return -1;
	}
	if (!memcmp("DIR",pLine,strlen("DIR")))
	{
		str = CmdLine_GetToken(&pLine);
		CmdLine_GetInteger(&pLine, &tmpdata);
		gpio_user_set.gpio_dir  = (uint8)tmpdata;

	}else
	{
		return -1;
	}

	return 0;
}

FLASH_FUNC int parse_gpio_pin_cmd(char *pLine)
{
	uint32 tmpdata = 0;
	 char *str = NULL;
	if (!memcmp("PIN",pLine,strlen("PIN")))
	{	
		str = CmdLine_GetToken(&pLine);
		if(str !=NULL)
		{
			CmdLine_GetInteger(&pLine, &tmpdata);
		}
		gpio_user_set.gpio_pin	= (uint8)tmpdata;			
	}else
	{
		return -1;
	}
	return 0;
}



//extern void UART_change_params(u32 rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity);
FLASH_FUNC void AT_UartConfig(char *pLine)
{	
	uint8 saveflag = 1;
	int ret = 0;
	ret = parse_uart_cmd(pLine, saveflag);	
	UART_change_params(uart_user_params.uart_Baudrate,uart_user_params.uart_DataBits, uart_user_params.uart_StopBits, uart_user_params.uart_Parity);
	CMD_UART(RtsCts_Set)(uart_user_params.flow_ctl);
	UART_Send_status(ret);			
}




FLASH_FUNC void AT_UartConfigTmp(char *pLine)
{
	uint8 saveflag = 0;
	int ret = 0;
	ret = parse_uart_cmd(pLine, saveflag);	
	UART_change_params(uart_user_params.uart_Baudrate,uart_user_params.uart_DataBits, uart_user_params.uart_StopBits, uart_user_params.uart_Parity);
	CMD_UART(RtsCts_Set)(uart_user_params.flow_ctl);
	UART_Send_status(ret);
}

FLASH_FUNC void AT_UartStatus(char *pLine)
{	
	
	UN_USED_PARAMS(*pLine);
	UART_SendString("Baudrate:%d, DataBits:%d, StopBits:%d, Parity:%d, RTS_CTS:%d\n", 
					uart_user_params.uart_Baudrate, uart_user_params.uart_DataBits, 
					uart_user_params.uart_StopBits, uart_user_params.uart_Parity,
					uart_user_params.flow_ctl);	
	UART_Send_status(0);
}

/*
AT+GPIO_WRITE PIN 22 VALUE 1
*/
FLASH_FUNC void AT_GPIOWrite(char *pLine)
{		
	unsigned char channel_no = 0;
	unsigned char u8level = 0;
	int ret = 0;
	ret = parse_gpio_value_cmd(pLine);
	if(!ret)
	{
		u8level = gpio_user_set.gpio_level;
		//Mapping Pin pad number to GPO channel number.
		channel_no = gpio_user_set.gpio_pin;
		if(channel_no  <= MAX_GPIO_PIN_NUM) 
		{
			if(u8level){
				gpio_output_value(channel_no,1);
			}
			else{
				gpio_output_value(channel_no,0);
			}
		}
		else{
			ret = -1;
		}
	}		
	UART_Send_status(ret);
}

FLASH_FUNC void AT_GPIORead(char *pLine)
{	
	unsigned char channel_no = 0;
	unsigned char u8level = 0, u8dir = 0;
	int ret = 0;		
	char strTmp[32] = {0};

	ret = parse_gpio_pin_cmd(pLine);
	channel_no = gpio_user_set.gpio_pin;

	if((!ret)&&(channel_no <= MAX_GPIO_PIN_NUM))
	{

	   u8dir = get_gpio_dir_value(channel_no);
	   if(u8dir){
			u8level = get_gpio_output_value(channel_no);  //output pin
	   }
	   else{
			u8level = gpio_input_value(channel_no); 	  //input pin
	   }			
		sprintf(strTmp, "pin:%d level:%d\r\n", gpio_user_set.gpio_pin, u8level);
	}
	else
	{
		sprintf(strTmp, "params error!\r\n");
		ret = -1;
	}	
	UART_SendString("%s", strTmp);
}

FLASH_FUNC void AT_GPIOToggle(char *pLine)
{
	unsigned char channel_no = 0;
	int ret = 0;
	char strTmp[32] = {0};
	ret = parse_gpio_pin_cmd(pLine);
	channel_no = gpio_user_set.gpio_pin;

	if((!ret)&&(channel_no <= MAX_GPIO_PIN_NUM))
	{

		gpio_toggle_value(channel_no);
	}
	else
	{
		sprintf(strTmp, "params error!\r\n");
		ret = -1;
	}

	UART_SendString("%s", strTmp);
}

/*
AT+GPIO_SET_DIR PIN 22 DIR 1
*/
FLASH_FUNC void AT_GPIOSetDir(char *pLine)
{	
	unsigned char channel_no = 0;
	unsigned char dir_output = 0;
	int ret = 0;
	ret =parse_gpio_dir_cmd(pLine);
	if(!ret)
	{
		dir_output = gpio_user_set.gpio_dir;

		//Mapping Pin pad number to GPO channel number. 		
		channel_no = gpio_user_set.gpio_pin;
		if(channel_no  <= MAX_GPIO_PIN_NUM) 
		{
			gpio_set_pin_func(channel_no,GPIO_FUNC);
			if(dir_output)
			{
				gpio_output_config(channel_no);
			}else
			{	
				gpio_input_config(channel_no);
			}
		}else
		{
			ret = -1;
		}
	}
	UART_Send_status(ret);
}


FLASH_FUNC void AT_GPIOGetDir(char *pLine)
{	
	unsigned char channel_no = 0;
	u32 u8dir = 0;
	int ret = 0;		
	char strTmp[32] = {0};

	ret = parse_gpio_pin_cmd(pLine);	
	channel_no = gpio_user_set.gpio_pin;

	//Mapping Pin pad number to GPO channel number. 	   
	channel_no = gpio_user_set.gpio_pin;
	if((!ret)&&(channel_no <= MAX_GPIO_PIN_NUM))
	{

        iot_printf("channel_no = %d\n",channel_no);
		u8dir = get_gpio_dir_value(channel_no);
		sprintf(strTmp, "pin:%d dir:%d\r\n", gpio_user_set.gpio_pin, u8dir);

	}
	else
	{
		sprintf(strTmp, "params error!\r\n");
	}
	UART_SendString("%s", strTmp);
}

void atbmwifi_input_io_handler(UINT32 channel_no)
{
	DBG_Printf("=> GPIO %d, value:%d.\n", channel_no, gpio_input_value(channel_no));
}

FLASH_FUNC void AT_GPIOIntTest(char *pLine)
{
	unsigned int pin = 0;
	unsigned int mode = 0;
	static bool init_gpio = false;

	CmdLine_GetInteger(&pLine, &pin);
	CmdLine_GetInteger(&pLine, &mode);
	DBG_Printf("PIN:%d, INT Mode:%d.\n", pin, mode);

	if (!init_gpio){
		gpio_init();
		init_gpio = true;
	}
#if 1
	gpio_set_pin_func(pin, GPIO_FUNC);
	gpio_input_config(pin);
	gpio_pull_value(pin, GPIO_PULL_UP);
	gpio_interrupt_config(pin, (enum gpio_int_mode)mode, atbmwifi_input_io_handler);
#else
#include "atbm_wifi_driver_api_export.h"
	gpio_deal_int int_info;
	memset(&int_info, 0, sizeof(gpio_deal_int));
	int_info.gpio_id = pin;
	int_info.is_internal = true;
	int_info.int_mode = mode;
	int_info.low_level = 0;
	int_info.handler = atbmwifi_input_io_handler;
	atbm_wifi_wkup_io_set_register(&int_info, 1);
#endif
}

FLASH_FUNC void AT_GPIOIntTestClose(char *pLine)
{
	unsigned int pin = 0;

	CmdLine_GetInteger(&pLine, &pin);

	gpio_set_pin_func(pin, GPIO_FUNC);
	gpio_interrupt_disable(pin);
}


//AT+SET_PMW 2 100 100
u8 pwm_pin_map[MAX_GPIO_PIN_NUM+1]={PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
									PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
									PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
									PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
									PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
									PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM};

FLASH_FUNC void AT_SetPWM(char *pLine)
{	
	unsigned int pin = 0;
	u16 channel = 0;
	unsigned int pwm_h = 0;
	unsigned int pwm_l = 0;
	unsigned int freq = 0;
	bool freq_set = true;
	int ret = -1;

    if (CmdLine_GetInteger(&pLine, &pin))
    {
		if (CmdLine_GetInteger(&pLine, &pwm_h))
		{
			if (CmdLine_GetInteger(&pLine, &pwm_l))
			{
				if(pin  <= MAX_GPIO_PIN_NUM)
				{
					iot_printf("PWM_FUNC pin %d,high %d,low %d\n",pin,pwm_h,pwm_l);
					if (!CmdLine_GetInteger(&pLine, &freq)){
						iot_printf("Not set new freq, use last set or default\n");
						freq_set = false;
					}
					else {
						iot_printf("freq set %d Hz\n", freq);
					}

					if(pwm_pin_map[pin] != PWM_NUM){
						iot_printf("pwm pin mask channel %d\n",pwm_pin_map[pin]);
						pwm_start(pin,pwm_h,pwm_l);
						ret =0;
					}else{
						channel=pwm_alloc(pin);
						if(channel >= PWM_NUM){
							iot_printf("All  PWM has used,please stop one,try again\n");
						}else{
							//gpio_set_pin_func(pin,PWM_FUNC);
							pwm_pin_map[pin] = channel;
							//pwm_location(pin,pwm_pin_map[pin]);
							if(channel <= 3){
									HAL_PWM1_INIT(channel);
							}
							else if((channel >= 4)&&(channel <= 7)){
								channel -= 4;
								HAL_PWM2_INIT(channel);
							}
							else if((channel >= 8)&&(channel <= 11)){
								channel -= 8;
								HAL_PWM3_INIT(channel);
							}
							if (freq_set){
								pwm_set_freq(pin, freq);
							}
							pwm_start(pin,pwm_h,pwm_l);
							ret =0;
							iot_printf("pwm pin %d mask channel %d\n",pin,pwm_pin_map[pin]);
						}
					}
				}
			}
		}
    }
	UART_Send_status(ret);
}

FLASH_FUNC void AT_StopPWM(char *pLine)
{
	unsigned int pin = 0;
	int ret = -1;
	if (CmdLine_GetInteger(&pLine, &pin))
	{
		pwm_pin_map[pin] = PWM_NUM;
		pwm_stop(pin);
		ret = 0;
	}

	UART_Send_status(ret);
}

/* Get ADC: 0~9V */
extern void AT_adc(u8 measure_pin);
FLASH_FUNC void AT_GetADCValue(char *pLine)
{
	u32 measure_pin;/* 1、2、3、4 */
	CmdLine_GetInteger(&pLine, &measure_pin);
	AT_adc((u8)measure_pin);
}

#if ((CHIP_TYPE>=CHIP_ARES_B))

FLASH_FUNC void AT_FlashEncKey(char *pLine)
{
	unsigned int flashEncKey[4] = {0};
	int ret = -1;

    if (CmdLine_GetHex(&pLine, &flashEncKey[0]) &&
		CmdLine_GetHex(&pLine, &flashEncKey[1]) &&
		CmdLine_GetHex(&pLine, &flashEncKey[2]) &&
		CmdLine_GetHex(&pLine, &flashEncKey[3]))
    {
		if ((ret = atbmwifi_efuse_flash_enc_key((const u8 *)&flashEncKey[0], sizeof(flashEncKey))) >= 0)
		{
			
			UART_SendString("+OK=%08x:%08x:%08x:%08x\n", flashEncKey[0], flashEncKey[1], flashEncKey[2], flashEncKey[3]);
			return;
		}
    }
	
	UART_Send_status(ret);	
}

#endif

extern uint32 SPI_TestCaseNum;
FLASH_FUNC void AT_SPI_Test(char *pLine)
{
	CmdLine_GetInteger(&pLine, &SPI_TestCaseNum);
	spi_trxx_init();
}
extern uint32  g_test_i2c;

FLASH_FUNC void AT_SPITxRx(char *pLine)
{	
	int ret = 0;
#if CONFIG_APSTA_NAPT && NAPT_SPI_BRIDGE
	DBG_Printf("spi status=%x\n",spi_read_status());
#endif
	UART_Send_status(ret);			
}

FLASH_FUNC void AT_I2CTest(char *pLine)
{	
	int ret = 0;
#if 0//CONFIG_APSTA_NAPT && NAPT_SPI_BRIDGE
	AndeShape_test();
#endif
	UART_Send_status(ret);			
}
FLASH_FUNC void AT_EfuseTest(char *pLine)
{
#define EFUSE_LEN 93

	u8 *pEfuseWrBuf;
	u8 *pEfuseRdBuf;
	uint32 BitIndex = 0;
	uint32 BitMaxIndex = EFUSE_LEN * 8;

	//check passwd
	{
		uint32 tmpdata;
		CmdLine_GetInteger(&pLine, &tmpdata);
		if (tmpdata != 33)
		{
			UART_Send_status(-1);
			return;
		}
	}


	Console_SetPolling(1);
	pEfuseWrBuf = malloc(EFUSE_LEN);
	if (pEfuseWrBuf == NULL)
	{
		UART_Send_status(-1);
		return;
	}
	pEfuseRdBuf = malloc(EFUSE_LEN);
	if (pEfuseRdBuf == NULL)
	{
		UART_Send_status(-1);
        free(pEfuseWrBuf);
		return;
	}
	memset(pEfuseWrBuf, 0, EFUSE_LEN);
	memset(pEfuseRdBuf, 0, EFUSE_LEN);

	atbmwifi_fw_efuse_read(pEfuseWrBuf, EFUSE_LEN, 0, true);
	iot_printf("Start Efuse Test,Read Buf\n");
	dump_mem(pEfuseWrBuf, EFUSE_LEN);
	
	while(BitIndex < BitMaxIndex)
	{
		//write 1 bit to efuse
		pEfuseWrBuf[BitIndex/8] |= BIT((BitIndex % 8));
		
		atbmwifi_fw_efuse_write(pEfuseWrBuf, EFUSE_LEN, 0, true);

		//read all data
		atbmwifi_fw_efuse_read(pEfuseRdBuf, EFUSE_LEN, 0, true);
		hal_sleep(1);
		//compare read data and write data
		if (memcmp(pEfuseWrBuf, pEfuseRdBuf, EFUSE_LEN) != 0)
		{
			iot_printf("Efuse[index=%d] W != R, ERROR\n", BitIndex);
			iot_printf("Write Buf\n");
			dump_mem(pEfuseWrBuf, EFUSE_LEN);
			iot_printf("Read Buf\n");
			dump_mem(pEfuseRdBuf, EFUSE_LEN);
			break;
		}
		BitIndex++;
		iot_printf(".");
	}
	free(pEfuseWrBuf);
	free(pEfuseRdBuf);
	
	atbmwifi_fw_efuse_read(pEfuseRdBuf, EFUSE_LEN, 0, true);
	iot_printf("End Efuse Test,Read Buf\n");
	dump_mem(pEfuseRdBuf, EFUSE_LEN);
	
	Console_SetPolling(0);
	UART_Send_status(0);
}

FLASH_FUNC void AT_Flash4MTest(char *pLine)
{	
	int ret = 0;
	uint32 offset;
	int index;
	uint32 MaxLen;
#define FLASH_TEST_BLOCK_SIZE (0x1000)
	u32 *pFlashWrBuf;

	CmdLine_GetHex(&pLine, &MaxLen);
	if (MaxLen < 0x100000)
	{
		UART_Send_status(-1);
		return;
	}
	
	Console_SetPolling(1);

	pFlashWrBuf = (uint32 *)malloc(FLASH_TEST_BLOCK_SIZE);
	if (pFlashWrBuf == NULL)
	{
		UART_Send_status(-1);
		return;
	}
	iot_printf("Flash 4M test start\n");

	for (offset = 0x100000; offset < MaxLen; offset+= FLASH_TEST_BLOCK_SIZE)
	{
		for (index = 0; index < (FLASH_TEST_BLOCK_SIZE/4); index++)
		{
			pFlashWrBuf[index] = offset + index;
		}
	
		flash_param_write(FLASH_BASE + offset, (u8 *)pFlashWrBuf, FLASH_TEST_BLOCK_SIZE);
		if (memcmp((const void *)FLASH_BASE + offset, pFlashWrBuf, FLASH_TEST_BLOCK_SIZE) != 0)
		{
			iot_printf("flash test ERR(addr=0x%x),Read != Write, Read:\n", FLASH_BASE + offset);
			dump_mem((const void *)FLASH_BASE + offset, FLASH_TEST_BLOCK_SIZE);
			iot_printf("\nWrite:\n");
			dump_mem(pFlashWrBuf, FLASH_TEST_BLOCK_SIZE);
		}
	}

	free(pFlashWrBuf);
	
	iot_printf("Flash 4M test end\n");
	Console_SetPolling(0);

	UART_Send_status(ret);			
}
#if TEST_PMP_FUNC
volatile unsigned int g_testmodify = 0;
unsigned char RO_Array[1*KB] __attribute__ ((aligned(1*KB)));
DTCM2_ZI char RO_Array_Sram[8] __attribute__ ((aligned(8)));

FLASH_FUNC void AT_PMPTest(char *pLine)
{	
	uint32 testcase;
	struct iot_uart_param uart_user_params1;
	Console_SetPolling(1);

	CmdLine_GetInteger(&pLine, &testcase);
	iot_printf("Andes V5 demo-pmp program runs in machine mode\n");	
	//u32 flag = OS_DisableFiqIrq();

	/* PMP hardware init */
	//init_pmp_config();
	//OS_RestoreFiqIrq(flag);

	iot_printf("testcase=%d\n", testcase);
	//test code  case 1
	if (testcase == 1)
	{
		iot_printf("You should see the [Store Pass] message ...\n");
		g_testmodify = 0x5555AAAA;

		if(0x5555AAAA == g_testmodify) {
			iot_printf("[Store Pass]\n");
		} else {
			iot_printf("[Store Fail]\n");
		}

		/* Try to store PA range RO_Array ~ (RO_Array + sizeof(RO_Array)) with pmp setting as
		 * no lock, NAPOT range, no excutable, no writable, readable */
		iot_printf("You should see the [Data Store Access Fault] message ...\n");
		(*((unsigned long*)((long)&RO_Array[0]))) = 0x5555AAAA;
		
		iot_printf("user_store_load_test...[0x%x][0x%x]\n", (*((unsigned long*)((long)&RO_Array[0]))), &RO_Array[0]);
	}else if (testcase == 2)
	{
		typedef void (*fun_ptr)(void);
		extern char _start;

		/* Try to fetch _start code with pmp setting as
		 * no lock, NAPOT range, no excutable, no writable, readable */
		fun_ptr start = (fun_ptr)(void*)(&_start);

		iot_printf("You should see the [Instruction Fetch Fault] message ...\n");
		start();
	} else if (testcase == 3)
	{
		extern char _start;

		/* Try to fetch _start code with pmp setting as
		 * no lock, NAPOT range, no excutable, no writable, readable */
		iot_printf("You should see the [Data Store Access Fault] message ...\n");
		(*((int*)&_start)) = 0x66778899;
	}else if (testcase == 4)
	{
		extern char _start;

		/* Try to fetch _start code with pmp setting as
		 * no lock, NAPOT range, no excutable, no writable, readable */
		iot_printf("You should see the [Store Pass] message ...\n");
		(*(((int*)&_start) + 2)) = 0x66778899;
		
		if(0x66778899 == (*(((int*)&_start) + 2))) {
			iot_printf("[Store Pass]\n");
		} else {
			iot_printf("[Store Fail]\n");
		}

		iot_printf("You should see the [Data Store Access Fault] message ...\n");
		(*((unsigned long*)((long)&RO_Array_Sram[0]))) = 0x5555AAAA;
		iot_printf("user_store_load_test...[0x%x][0x%x]\n", (*((unsigned long*)((long)&RO_Array_Sram[0]))), &RO_Array_Sram[0]);
	}else
	{
#if PMP_TEST_FLASH
		iot_printf("You should see the [Store Pass] message ...\n");
		flash_param_write(flash_info.flash_usr_data_section_addr, (uint8 *)&uart_user_params,sizeof(uart_user_params));
		flash_read(flash_info.flash_usr_data_section_addr, &uart_user_params1, sizeof(uart_user_params));
		if (memcmp(&uart_user_params1, &uart_user_params, sizeof(uart_user_params)) == 0)
		{
			iot_printf("[Store Pass]\n");
		} else {
			iot_printf("[Store Fail]\n");
		}
#else
		iot_printf("test pmp flash is not supported! ...\n");
#endif
	}
	Console_SetPolling(0);
	UART_Send_status(0);	
}
#endif//#if TEST_PMP_FUNC


FLASH_FUNC void TestTimerCallback (uint32 CallRef)
{
	iot_printf("timer test callback(%d)\n", CallRef);
}
//example: AT+TIMER_START 1000000
//start 1000000us timer
FLASH_FUNC void AT_TimerStart(char *pLine)
{	
	lmac_TIMER timer;
	uint32 testtime;

	CmdLine_GetInteger(&pLine, &testtime);
	memset(&timer, 0, sizeof(timer));
	timer.Callback = (TIMER_CALLBACK)TestTimerCallback;
	timer.CallRef = (void *)1;
	timer.TimeAtTimeout = testtime;//us

	if (System_Timer_Start_Ext(&timer) == FALSE)
	{
		iot_printf("start timer failed\n");
	}
}

#define IOT_DEV_FEATURE_AUTO_TEST	0

#if IOT_DEV_FEATURE_AUTO_TEST
#define IOT_DEV_FEATURE_FLASH			1
#define IOT_DEV_FEATURE_FLASH_ALWAYS	1
#define IOT_DEV_FEATURE_FLASH_PRINT		1
#define IOT_DEV_FEATURE_PSRAM			1
#define IOT_DEV_FEATURE_PSRAM_ALWAYS	1
#define IOT_DEV_FEATURE_PSRAM_PRINT		1

void AT_DevFeatureAutoTest(char* pLine)
{
	Console_SetPolling(1);
#if IOT_DEV_FEATURE_FLASH
	{
		extern const u16 FLASH_REAL_SIZE;
		u8 DataBuf[DEVICE_PAGE_SIZE] = {0};
		u8 DataGet[DEVICE_PAGE_SIZE];
		u32 TestFlashStartAddr = FLASH_BASE + FLASH_REAL_SIZE*0x100000/2;
		u32 TestFlashEndAddr = FLASH_BASE + FLASH_REAL_SIZE*0x100000;
		u32 TestFlashCurAddr = TestFlashStartAddr;
		u32 TestEraseAddr;
		u32 valid_length = 0;
		u32 cycle_flash_cnt = 0;
		u32 test_flash_err = 0;
		int i,ret;

		valid_length = TestFlashEndAddr - TestFlashStartAddr;
		DBG_Printf("==FLASH_TEST start [%X,%X]...\n", TestFlashStartAddr, valid_length);
		while (1)
		{
			for (i=0;i<DEVICE_PAGE_SIZE;i++)
			{
				DataBuf[i] = (HAL_TIME_US() + i) & 0xFF;
			}
			TestEraseAddr = TestFlashCurAddr & ~(DEVICE_SECTOR_SIZE-1);
			#if IOT_DEV_FEATURE_FLASH_PRINT
			DBG_Printf("==Test FLASH_ADDR=0x%x, ERASE[%x]...\n", TestFlashCurAddr, TestEraseAddr);
			#endif
			ret = flash_sector_erase(TestEraseAddr);
			if (ret)
			{
				DBG_Printf("flash_sector_erase ERR!\r\n");
				test_flash_err = 1;
				break;
			}
			ret = flash_page_program(TestFlashCurAddr, &DataBuf, DEVICE_PAGE_SIZE);
			if (ret)
			{
				DBG_Printf("flash_page_program ERR!\r\n");
				test_flash_err = 1;
				break;
			}
			ret = flash_read(TestFlashCurAddr, &DataGet, DEVICE_PAGE_SIZE);
			if (ret)
			{
				DBG_Printf("flash_read ERR!\r\n");
				test_flash_err = 1;
				break;
			}
			if (memcmp(&DataBuf, &DataGet, DEVICE_PAGE_SIZE))
			{
				DBG_Printf("==Test FLASH W&R ERR:\n");
				dump_mem(&DataBuf, DEVICE_PAGE_SIZE);
				dump_mem(&DataGet, DEVICE_PAGE_SIZE);
				test_flash_err = 1;
				break;
			}
			TestFlashCurAddr += DEVICE_PAGE_SIZE;
			if (TestFlashCurAddr >= TestFlashEndAddr)
			{
				TestFlashCurAddr = TestFlashStartAddr;
				#if !IOT_DEV_FEATURE_FLASH_ALWAYS
				if (++cycle_flash_cnt >= 10)
				{
					break;
				}
				#endif
			}
		}
		if (test_flash_err)
		{
			DBG_Printf("==FLASH_TEST blocked [FAIL] ADDR=%x,ERASE-ADDR=%x...\n",TestFlashCurAddr,TestEraseAddr);
		}
		else
		{
			DBG_Printf("==FLASH_TEST end [SUCCESS]...\n");
		}
	}
#endif//IOT_DEV_FEATURE_FLASH
#if IOT_DEV_FEATURE_PSRAM
#if PSRAM_SUPPORT
	{
		#define TEST_PSRAM_LENGTH (64)
		extern u8 psram_pool[1];
		extern char _PSRAM_BASE;
		extern char _PSRAM_SIZE;
		u32 TestPsramStartAddr = (u32)(&psram_pool[0]);
		u32 TestPsramEndAddr = ((u32)(&_PSRAM_BASE) + (u32)(&_PSRAM_SIZE));
		u32 TestPsramCurAddr = TestPsramStartAddr;
		u8 DataBuf[TEST_PSRAM_LENGTH] = {0};
		u32 valid_length = 0;
		u32 check_length = 0;
		u32 cycle_psram_cnt = 0;
		u32 test_psram_err = 0;
		int i = 0;

		valid_length = TestPsramEndAddr - TestPsramStartAddr;
		DBG_Printf("==PSRAM_TEST start [%X,%X]...\n", TestPsramStartAddr, valid_length);

		while (1)
		{
			check_length = min(valid_length, TEST_PSRAM_LENGTH);
			valid_length -= check_length;
			#if IOT_DEV_FEATURE_PSRAM_PRINT
			DBG_Printf("==Test Psram_addr=0x%x...\n", TestPsramCurAddr);
			#endif
			for (i=0;i<check_length;i++)
			{
				DataBuf[i] = (HAL_TIME_US() + i) & 0xFF;
			}
			memcpy((void *)TestPsramCurAddr, &DataBuf, check_length);
			if (memcmp(&DataBuf, (void *)TestPsramCurAddr, check_length))
			{
				DBG_Printf("==Test PSRAM W&R ERR:\n");
				dump_mem(&DataBuf, check_length);
				dump_mem((void *)TestPsramCurAddr, check_length);
				test_psram_err = 1
				break;
			}
			if (!valid_length)
			{
				TestPsramCurAddr = TestPsramStartAddr;
				valid_length = TestPsramEndAddr - TestPsramStartAddr;
				#if !IOT_DEV_FEATURE_PSRAM_ALWAYS
				if (++cycle_psram_cnt >= 10)
				{
					break;
				}
				#endif
			}
		}
		if (test_psram_err)
		{
			DBG_Printf("==PSRAM_TEST blocked [FAIL] ADDR=%x...\n",TestPsramCurAddr);
		}
		else
		{
			DBG_Printf("==PSRAM_TEST end [SUCCESS]...\n");
		}
	}
#endif
#endif//IOT_DEV_FEATURE_PSRAM
}
#endif

struct cli_cmd_struct ATCommands_dev[] =
{
	{.cmd ="AT+UART_CFG_TMP",	.fn = AT_UartConfigTmp,  .next = (void*)0},
	{.cmd ="AT+UART_CFG",		.fn = AT_UartConfig,	 .next = (void*)0},
	{.cmd ="AT+UART_GET_CFG",	.fn = AT_UartStatus,	 .next = (void*)0},

	{.cmd ="AT+GET_ADC",		.fn = AT_GetADCValue,	 .next = (void*)0},

	{.cmd ="AT+SET_PWM",		.fn = AT_SetPWM,	 .next = (void*)0},
	{.cmd ="AT+STOP_PWM",		.fn = AT_StopPWM,	 .next = (void*)0},

	{.cmd ="AT+GPIO_WRITE", 	.fn = AT_GPIOWrite, 	 .next = (void*)0},
	{.cmd ="AT+GPIO_READ",		.fn = AT_GPIORead,		 .next = (void*)0},
	{.cmd ="AT+GPIO_TOGGLE",	.fn = AT_GPIOToggle,	 .next = (void*)0},
	{.cmd ="AT+GPIO_SET_DIR",	.fn = AT_GPIOSetDir,	 .next = (void*)0},
	{.cmd ="AT+GPIO_GET_DIR",	.fn = AT_GPIOGetDir,	 .next = (void*)0},
	{.cmd ="AT+SPI_TEST",	    .fn = AT_SPI_Test,	 	  .next = (void*)0},
	{.cmd ="AT+I2C_TEST",		.fn = AT_I2CTest,		 .next = (void*)0},
	{.cmd ="AT+SPI_TXRX",		.fn = AT_SPITxRx,		 .next = (void*)0},
	{.cmd ="AT+EFUSE_TEST",		.fn = AT_EfuseTest,		 .next = (void*)0},
	{.cmd ="AT+FLASH_4M_TEST",	.fn = AT_Flash4MTest,		 .next = (void*)0},

	{.cmd ="AT+GPIO_INT",		.fn = AT_GPIOIntTest,	 .next = (void*)0},
	{.cmd ="AT+GPIO_INT_CLOSE",	.fn = AT_GPIOIntTestClose,	 .next = (void*)0},
#if TEST_PMP_FUNC
	{.cmd ="AT+PMP_TEST",		.fn = AT_PMPTest,		 .next = (void*)0},
#endif//#if TEST_PMP_FUNC
#if (CHIP_TYPE>=CHIP_ARES_B)
//	{.cmd ="AT+FLASH_DEEP_SLEEP",.fn = AT_FlashDeepSleep,   .next = (void*)0},
//	{.cmd ="AT+FLASH_ENC_KEY",	 .fn = AT_FlashEncKey,   	.next = (void*)0},
#endif
	{.cmd ="AT+TIMER_START",	.fn = AT_TimerStart,	 .next = (void*)0},
#if IOT_DEV_FEATURE_AUTO_TEST
	{.cmd ="AT+FEATURE_AUTO_TEST",	.fn = AT_DevFeatureAutoTest,	.next = (void*)0},
#endif
};

FLASH_FUNC void ATCmd_init_dev(void)
{
	 cli_add_cmds(ATCommands_dev,sizeof(ATCommands_dev)/sizeof(ATCommands_dev[0]));
 
}

