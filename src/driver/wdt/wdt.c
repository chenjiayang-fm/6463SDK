/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/
/*
 * wwdg.c
 *
 *  Created on: 2019-10-29
 *      Author: NANXIAOFENG
 */
#include "wdt.h"
#include "hal.h"

#define CONFIG_SYS_WDT 1

static bool hal_wdt_calibration_done =0;
static u32 hal_wdt_calibration_value =0;
bool hal_wdt_rtc_calibration_done =0;
static u32 hal_wdt_rtc_calibration_value =0;

extern void Console_SetPollingfunc(int Polling,bool force);
void hal_wdt_rtc_close();

SEC_TEXT_L2_FUNC void hal_wdt_timer_calibration()
{
	//calibration
	HW_WRITE_REG_BIT(0x16100080,0,0,0x1);
	while (1)
	{
		if (HW_READ_REG_BIT(0x16100098,0,0))
		{
			break;
		}
	}
	hal_wdt_calibration_value = HW_READ_REG(0x16100094);
	hal_wdt_calibration_done = 1;
	iot_printf("Clock Calibration OK %x\r\n",hal_wdt_calibration_value);
}

NOCACHE_NOFLASH_FUNC void hal_wdt_start(enum WDTx wdtx)
{
#if CONFIG_SYS_WDT	
	WDT_InitTpyeDef WDT_Init;
	u32 regdata = HW_READ_REG(PWR_SMU_BOOT_RST);
	if (hal_wdt_calibration_done==0)
	{
		hal_wdt_timer_calibration();
	}
	else
	{
		//hal_wdt_calibration_value = HW_READ_REG(16100090);
		//HW_WRITE_REG(0x16100090,hal_wdt_calibration_value);
		HW_WRITE_REG(0x16100090,hal_wdt_calibration_value);
		HW_WRITE_REG(0x16100080,2);
	}

	//PWR_SMU_BOOT_RST, need set ITCM_ADDRESS
	HW_WRITE_REG(PWR_SMU_BOOT_RST, (regdata & 0xffff) | ROM_ADDRESS | BIT(0));

	HW_WRITE_REG_BIT(0x16100224, 31, 16, DEFAULT_IVB_ADDRESS_LINK>>16);
	HW_WRITE_REG_BIT(0x16100224, 0, 0, 1);

	WDT_Init.Int_time    	= 	ATCWDT200_INTRSTTIME_1024;
	WDT_Init.cpuRst_time 	= 	ATCWDT200_CPURSTTIME_2048;
	WDT_Init.allRst_time 	= 	ATCWDT200_ALLRSTTIME_2048;
	WDT_Init.Int_Counter 	= 	0x40;
	WDT_Init.cpuRst_Counter = 	0x8;
	WDT_Init.allRst_Counter = 	0x20;
	WDT_Init.cpuRst_en 		= 	0;
	WDT_Init.AllRst_en		= 	0;
	WDT_Init.cpuRst_addr	= 	0;
	WDT_Init.cpuRst_addr_en	= 	0;
	WDT_Init.cpuRst_st_en	= 	0;
	WDT_Init.wdt_clk = EXT_CLK;

	hal_wdt_cfg_enable(wdtx,&WDT_Init);
#endif  //CONFIG_SYS_WDT
}
#if CONFIG_SYS_WDT	
NOCACHE_NOFLASH_FUNC void hal_wdt_restart_timer(enum WDTx wdtx)
{
	//iot_printf("hal_wdt_restart_timer \n");
	atcwdt200_reg_p wdt_dev_p;
	wdt_dev_p = (atcwdt200_reg_p)wdtx;
	wdt_dev_p->WEN = ATCWDT200_PREPARE(WEN, WEN, ATCWDT200_WP_NUM);
	wdt_dev_p->RESTART = ATCWDT200_PREPARE(RESTART, RESTART,ATCWDT200_RESTART_NUM);
}

SEC_TEXT_L2_FUNC void hal_wdt_cfg_enable(enum WDTx wdtx, WDT_InitTpyeDef *WDT_InitStruct)
{
	atcwdt200_reg_p wdt_dev_p;
	//iot_printf("\r\n wdtx = 0x%x\n",wdtx);
	wdt_dev_p = (atcwdt200_reg_p)wdtx;
	//iot_printf("\r\n wdt_dev_p = 0x%x\n",wdt_dev_p);
	u8 cpuRst_addr_ilm;

	if (((WDT_InitStruct->cpuRst_addr<<16) >= 0x10000) &&((WDT_InitStruct->cpuRst_addr<<16) <= 0x80000))
	{
		cpuRst_addr_ilm = 1;
	}
	else
	{
		cpuRst_addr_ilm = 0;
	}

	// step1: 0x24 disable the write protection 
	wdt_dev_p->WEN = ATCWDT200_PREPARE(WEN, WEN, ATCWDT200_WP_NUM);
	wdt_dev_p->RESTART_IVB_CFG =  ATCWDT200_PREPARE(IVBCFG, WDTRST_ADDR, WDT_InitStruct->cpuRst_addr)   |
								  ATCWDT200_PREPARE(IVBCFG, RSTCPU_DELAY_TIME, 0x20)                    |
								  ATCWDT200_PREPARE(IVBCFG, RSTCPU_HOLD_TIME, 0xf);

	//step2: 0x20
	wdt_dev_p->WEN = ATCWDT200_PREPARE(WEN, WEN, ATCWDT200_WP_NUM);
	wdt_dev_p->UNIT = ATCWDT200_PREPARE(UC, ILMBOOT, cpuRst_addr_ilm)                                     |
							   ATCWDT200_PREPARE(UC, ALLRST, WDT_InitStruct->allRst_Counter)              |
							   ATCWDT200_PREPARE(UC, CPURST, WDT_InitStruct->cpuRst_Counter)              |
							   ATCWDT200_PREPARE(UC, INTTIME,WDT_InitStruct->Int_Counter);

	//step3: 0x10
	wdt_dev_p->WEN = ATCWDT200_PREPARE(WEN, WEN, ATCWDT200_WP_NUM);

	wdt_dev_p->CTRL = ATCWDT200_PREPARE(CTRL, MACPHYRST, 3)        |         
							   ATCWDT200_PREPARE(CTRL, ALLRSTTIME, WDT_InitStruct->allRst_time)        |          //0x10 (17,15)
				               ATCWDT200_PREPARE(CTRL, CPURSTTIME, WDT_InitStruct->cpuRst_time)        |          //0x10 (13, 11)
			                   ATCWDT200_PREPARE(CTRL, INTRSTTIME, WDT_InitStruct->Int_time)           |          //0x10 (9, 7)
			                   ATCWDT200_PREPARE(CTRL, CPURSTEN, WDT_InitStruct->cpuRst_en)            |          //0x10 (6, 6)
			                   ATCWDT200_PREPARE(CTRL, DEFAULTIVBEN, 1)                                |          //0x10 (5, 5)
			                   ATCWDT200_PREPARE(CTRL, ALLRSTEN, WDT_InitStruct->AllRst_en)            |          //0x10 (4, 4)
			                   ATCWDT200_PREPARE(CTRL, CPURSTENSTEN, WDT_InitStruct->cpuRst_st_en)     |          //0x10 (3, 3)
			                   ATCWDT200_PREPARE(CTRL, INTSINGLEEN, 1)                                 |          //0x10 (2, 2)
			                   ATCWDT200_PREPARE(CTRL, CLK, WDT_InitStruct->wdt_clk)				   |          //0x10 (1, 1)
			                   ATCWDT200_PREPARE(CTRL, EN, 1);

//    iot_printf("\r\n WDT 0x10 = 0x%x\n",HW_READ_REG_BIT(0x16600010,31,0));
//    iot_printf("\r\n WDT 0x20 = 0x%x\n",HW_READ_REG_BIT(0x16600020,31,0));
//    iot_printf("\r\n WDT 0x24 = 0x%x\n",HW_READ_REG_BIT(0x16600024,31,0));
}
#endif  //#if CONFIG_SYS_WDT	
SEC_TEXT_L2_FUNC void hal_wdt_disable(enum WDTx wdtx)
{
	atcwdt200_reg_p wdt_dev_p;
	u32 regdata;
	wdt_dev_p = (atcwdt200_reg_p)wdtx;
	regdata= wdt_dev_p->CTRL;

	wdt_dev_p->WEN = ATCWDT200_PREPARE(WEN, WEN, ATCWDT200_WP_NUM);
	wdt_dev_p->CTRL = regdata & (~ATCWDT200_CTRL_EN_MASK);
}
#if CONFIG_SYS_WDT	
SEC_TEXT_L2_FUNC void hal_wdt_enable(enum WDTx wdtx)
{
	atcwdt200_reg_p wdt_dev_p;
	u32 regdata;
	wdt_dev_p = (atcwdt200_reg_p)wdtx;
	regdata= wdt_dev_p->CTRL;

	wdt_dev_p->WEN = ATCWDT200_PREPARE(WEN, WEN, ATCWDT200_WP_NUM);
	wdt_dev_p->CTRL = regdata | (ATCWDT200_CTRL_EN_MASK);
}

SEC_TEXT_L2_FUNC u32 hal_wdt_is_enable(enum WDTx wdtx)
{
	atcwdt200_reg_p wdt_dev_p;
	wdt_dev_p = (atcwdt200_reg_p)wdtx;

	return (wdt_dev_p->CTRL& ATCWDT200_CTRL_EN_MASK);
}

SEC_TEXT_L2_FUNC void hal_wdt_handler()
{
	atcwdt200_reg_p wdt_dev_p;

	if (HW_READ_REG_BIT(0x1660001c,0,0))
	{
		wdt_dev_p = (atcwdt200_reg_p)WDT1;
		hal_wdt_restart_timer(WDT1);
		wdt_dev_p->ST = ATCWDT200_PREPARE(ST,INTZERO, 1);
	}
	else if (HW_READ_REG_BIT(0x1750001c,0,0))
	{
		wdt_dev_p = (atcwdt200_reg_p)WDT2;
		hal_wdt_restart_timer(WDT2);
		wdt_dev_p->ST = ATCWDT200_PREPARE(ST,INTZERO, 1);
	}
	else
	{

	}
}
#endif  //#if CONFIG_SYS_WDT	

