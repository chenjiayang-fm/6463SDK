/* -*-H-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup PLATFORM
*
* \brief Power Control Prototypes
*/
/*
***************************************************************************
* Copyright (c) 2002-2004 Synad Technologies LTD
* Copyright (c) 2004      STMicroelectroincs
* Copyright altobeam, 2009 ?All rights reserved.
*
* This information, source code and any compilation or derivative thereof are
* the proprietary information of altobeam and/or its licensors and are
* confidential in nature. Under no circumstances is this software to be exposed
* to or placed under an Open Source License of any type without the expressed
* written permission of altobeam.
*
* Although care has been taken to ensure the accuracy of the information and the
* software, altobeam assumes no responsibility therefore.
*
* THE INFORMATION AND SOFTWARE ARE PROVIDED "AS IS" AND "AS AVAILABLE".
*
* altobeam MAKES NO REPRESENTATIONS OR WARRANTIES OF ANY KIND, EITHER EXPRESS
* OR IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OR MERCHANTABILITY, FITNESS
* FOR A PARTICULAR PURPOSE OR NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS,
*
****************************
* Updates
* 16/04/2009 - WBF00003856 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003856
****************************************************************************/

#ifndef _PWR_H
#define _PWR_H

/***********************************************************************/
/***                        Data Types and Constants                 ***/
/***********************************************************************/
/* 0xFFFFFFFF/160 gives 26.85 seconds - the time that uint32 arithmetics won't overflow */
//#define MAX_SLEEP_TIME      (20*1000000)
#define MAX_SLEEP_TIME_32K_EXTERNAL_OR_INSIDE     		10*1024*1000//(12 * 1000 * 1000)	//us   if sleep time > 12s, will has >1ms offset between set sleep and active sleep time
#define MAX_SLEEP_TIME_32K_WITHOUT     		1*1024*1000//(12 * 1000 * 1000)	//us   if sleep time > 12s, will has >1ms offset between set sleep and active sleep time

#define MAX_DEEPSLEEP_TIME     (3600 *1000)//(12 * 1000 * 1000)	//ms   if sleep time > 12s, will has >1ms offset between set sleep and active sleep time


/* The default (maximum) hardware time from end of sleep to CPU runs,
   Change to a global variable when HW wakeup time is programmed.
*/
#if (CHIP_TYPE >= CHIP_HERA_B)
#define HERA_DCXO_SWITCH 1
#endif //(CHIP_TYPE == CHIP_HERA_B)

#if FPGA
#define SW_BEFORE_RTCSYNC_TIME (30)//us
#define HW_RTCSYNC_TIME        (60)//us
#define HW_WAKEUP_TIME         (2900)//us
#define SW_WAKEUP_TIME         (550)//us
#define SW_ENABLERX_TIME       (1550)//us

#define HW__LIGHT_WAKEUP_TIME      (HW_WAKEUP_TIME+HW_RTCSYNC_TIME+SW_BEFORE_RTCSYNC_TIME+SW_WAKEUP_TIME)
#else
#if OPTIMIZE_SLEEP_SEGMENT_TIME
#define SW_BEFORE_RTC_TIME     (50)//us
#define HW_WAKEUP_TIME         (2640)//us
#define SW_WAKEUP_TIME         (250)//us
#define SW_ENABLERX_TIME       (260)//us
#define SW_RTC_TO_STDBY_TIME   (35)//us

#define HW__LIGHT_WAKEUP_TIME      (HW_WAKEUP_TIME+SW_BEFORE_RTC_TIME+SW_WAKEUP_TIME)
#else
#define HW_WAKEUP_TIME      (2000)
#define HW_RTCSYNC_TIME     (200)//us
#define SW_RTCSYNC_TIME     (500)//us
//rtc can't smaller than this time
#define HW_RTCSYNC_BUG_TIME    (3000)//us

#define HW__LIGHT_WAKEUP_TIME      (HW_WAKEUP_TIME + HW_RTCSYNC_TIME+SW_RTCSYNC_TIME+HW_RTCSYNC_BUG_TIME) //(1000)//us
#endif

#endif

/* The maximum time for the system going-to and out of sleep */
#define MIN_SLEEP_TIME      (HW_WAKEUP_TIME)

/* The minimum time for the system to stay awake for the PWR counter calibration */
#define MIN_ACTIVE_TIME     800


#define UNKNOW_ADDR			0xff
#define PWR_SMU_BASE		APB_SMU_REGS

#define SMU_INTR_MASK				(PWR_SMU_BASE + 0x08)
#define CPU_CLK_SEL					(PWR_SMU_BASE + 0x10)

//PWR_SMU_MODU_CLK_EN
enum PWR_SMU_MODU_CLK_EN_BIT{
	PWR_SMU_CLK_PHY_EN = BIT(0),
	PWR_SMU_CLK_PAS_EN = BIT(1),
	PWR_SMU_CLK_DMA_EN = BIT(2),
	PWR_SMU_CLK_HIF_EN = BIT(3),
	PWR_SMU_CLK_SRAM_EN = BIT(4),
	PWR_SMU_CLK_UART1_EN = BIT(5),
	PWR_SMU_CLK_UART2_EN = BIT(6),
	PWR_SMU_CLK_PIT1_EN = BIT(7),
	PWR_SMU_CLK_PIT2_EN = BIT(8),
	PWR_SMU_CLK_PIT3_EN = BIT(9),
	PWR_SMU_CLK_RTC1_EN = BIT(10),
	PWR_SMU_CLK_RTC2_EN = BIT(11),
	PWR_SMU_CLK_GPIO_EN = BIT(12),
	PWR_SMU_CLK_I2C_EN = BIT(13),
	PWR_SMU_CLK_SPI1_EN = BIT(14),//flash
	PWR_SMU_CLK_SPI2_EN = BIT(15),
	PWR_SMU_CLK_SPI3_EN = BIT(16),
	PWR_SMU_CLK_SSP1_EN = BIT(17),
	PWR_SMU_CLK_SSP2_EN = BIT(18),
	PWR_SMU_CLK_AES_EN = BIT(19),
	PWR_SMU_CLK_DES_EN = BIT(20),
	PWR_SMU_CLK_CIPHER_EN = BIT(21),
	PWR_SMU_CLK_HASH_CTRL_EN = BIT(22),
	PWR_SMU_CLK_HASH_EN = BIT(23),
	PWR_SMU_CLK_UART3_EN = BIT(24),
	PWR_SMU_CLK_ADC_EN = BIT(25),
	PWR_SMU_CLK_CIPHER_CTRL_EN = BIT(26),
	PWR_SMU_CLK_EFUSE_EN = BIT(27),
	PWR_SMU_CLK_USB_EN = BIT(28),
	PWR_SMU_CLK_WDT_EN = BIT(29),
	PWR_SMU_CLK_DEB_EN = BIT(30),
	PWR_SMU_CLK_DIG_IO_EN = BIT(31),
};

//PWR_SMU_MODU_CLK_EN_2
enum PWR_SMU_MODU_CLK_EN_BIT2{
	PWR_SMU_CLK_I2C2_EN = BIT(0),
	PWR_SMU_CLK_I2C3_EN = BIT(1),
	PWR_SMU_CLK_SPI4_EN = BIT(2),
	PWR_SMU_CLK_SPI5_EN = BIT(3),
	PWR_SMU_CLK_RTC3_EN = BIT(4),
	PWR_SMU_CLK_RTC4_EN = BIT(5),
	PWR_SMU_CLK_RTC5_EN = BIT(6),
	PWR_SMU_CLK_RTC6_EN = BIT(7),
};

#define PWR_SMU_MODU_CLK_EN 		(PWR_SMU_BASE + 0x14)
#define PWR_SMU_MODU_CLK_EN_2 		(PWR_SMU_BASE + 0x1c)

/*
*/
#define PWR_SMU_PAS_CLK_EN_ADDR 	(PWR_SMU_BASE + 0x20)
#define PWR_SMU_PAS_CLK_FORCE_ADDR	(PWR_SMU_BASE + 0x24)

#if ((CHIP_TYPE>=CHIP_ARES_B))
#define PWR_SMU_RTC_RST				(PWR_SMU_BASE + 0x74)
#endif
#define PWR_SMU_CALIB_CTRL			(PWR_SMU_BASE + 0x80)
#define PWR_SMU_CALIB_NUM			(PWR_SMU_BASE + 0x88)
#define PWR_SMU_CALIB_CNT			(PWR_SMU_BASE + 0x8c)
#define PWR_SMU_CALIB_SW			(PWR_SMU_BASE + 0x90)
#define PWR_SMU_CALIB_HW_CFG		(PWR_SMU_BASE + 0x94)
#define PWR_SMU_CALIB_ST			(PWR_SMU_BASE + 0x98)
#define PWR_SMU_INT_PATH			(PWR_SMU_BASE + 0x108)//peripheral1_int_path寄存器(0x16100108)
#define PWR_SMU_AP_BT_INT_PATH		(PWR_SMU_BASE + 0x11C)//ap_bt_int_path寄存器(0x1610011c)
#define PWR_SMU_HW_CTRL_ST			(PWR_SMU_BASE + 0x13c)
#define PWR_SMU_WLAN_WUP_CTRL		(PWR_SMU_BASE + 0x140)
#define PWR_SMU_HW_DMA_MAP2			(PWR_SMU_BASE + 0x1b0)
#define PWR_SMU_CFG_CTRL			(PWR_SMU_BASE + 0x1000)

#define PWR_SMU_BD_TIME				(PWR_SMU_BASE + 0x1004)
#define PWR_SMU_DCXO_TIME_ARES		(PWR_SMU_BASE + 0x1008)
#define PWR_SMU_DCXO_TIME_HERA		(PWR_SMU_BASE + 0x140c)
#define PWR_SMU_DPLL_TIME			(PWR_SMU_BASE + 0x1014)
#define PWR_SMU_BOOT_ITCM			(PWR_SMU_BASE + 0x101C)
#define SMU_DPLL_CTRL				(PWR_SMU_BASE + 0x1024)
#define PWR_SMU_BOOT_RST			(PWR_SMU_BASE + 0x102c)
#define PWR_SMU_AUXADC_REG0 		(PWR_SMU_BASE + 0x1400)
#define PWR_SMU_AUXADC_REG1 		(PWR_SMU_BASE + 0x1404)
#define PWR_SMU_AUXADC_REG2 		(PWR_SMU_BASE + 0x1408)
#if ((CHIP_TYPE>=CHIP_ARES_B))
#define PWR_SMU_SDIO_RST     		(PWR_SMU_BASE + 0X107c)
#endif
#define PWR_SMU_BD					(PWR_SMU_BASE + 0x10fc)
#define PWR_RTC_CFG					(PWR_SMU_BASE + 0x1070)


//////////////////////////////////////////////////////////////////////
#define PWR_RTC_BASE				APB_PWR_RTC_BASE
#define PWR_RTC_MS_CNT				(PWR_RTC_BASE + 0x04)
#define PWR_RTC_MS_CNT_B			(PWR_RTC_BASE + 0x08)
#define PWR_RTC_MS_NUM_INT			(PWR_RTC_BASE + 0x0c)
#define PWR_RTC_CNTR				(PWR_RTC_BASE + 0x10)
#define PWR_RTC_ALARM				(PWR_RTC_BASE + 0x14)
#define PWR_RTC_EN					(PWR_RTC_BASE + 0x18)
#define PWR_RTC_ST					(PWR_RTC_BASE + 0x1c)

#define PWR_RTC2_BASE				APB_PWR_RTC2_BASE
#define PWR_RTC2_MS_CNT				(PWR_RTC2_BASE + 0x04)
#define PWR_RTC2_MS_CNT_B			(PWR_RTC2_BASE + 0x08)
#define PWR_RTC2_MS_NUM_INT			(PWR_RTC2_BASE + 0x0c)
#define PWR_RTC2_CNTR				(PWR_RTC2_BASE + 0x10)
#define PWR_RTC2_ALARM				(PWR_RTC2_BASE + 0x14)
#define PWR_RTC2_EN					(PWR_RTC2_BASE + 0x18)
#define PWR_RTC2_ST					(PWR_RTC2_BASE + 0x1c)

#define PWR_RTC3_BASE				APB_PWR_RTC3_BASE
#define PWR_RTC3_MS_CNT				(PWR_RTC3_BASE + 0x04)
#define PWR_RTC3_MS_CNT_B			(PWR_RTC3_BASE + 0x08)
#define PWR_RTC3_MS_NUM_INT			(PWR_RTC3_BASE + 0x0c)
#define PWR_RTC3_CNTR				(PWR_RTC3_BASE + 0x10)
#define PWR_RTC3_ALARM				(PWR_RTC3_BASE + 0x14)
#define PWR_RTC3_EN					(PWR_RTC3_BASE + 0x18)
#define PWR_RTC3_ST					(PWR_RTC3_BASE + 0x1c)

#define PWR_RTC4_BASE				APB_PWR_RTC4_BASE
#define PWR_RTC4_MS_CNT				(PWR_RTC4_BASE + 0x04)
#define PWR_RTC4_MS_CNT_B			(PWR_RTC4_BASE + 0x08)
#define PWR_RTC4_MS_NUM_INT			(PWR_RTC4_BASE + 0x0c)
#define PWR_RTC4_CNTR				(PWR_RTC4_BASE + 0x10)
#define PWR_RTC4_ALARM				(PWR_RTC4_BASE + 0x14)
#define PWR_RTC4_EN					(PWR_RTC4_BASE + 0x18)
#define PWR_RTC4_ST					(PWR_RTC4_BASE + 0x1c)

#define APB_PWR_INT_WLAN_WUP		 BIT(1)
#define APB_PWR_INTR_CLEAR		 	 BIT(1)
//PWR_SMU_CFG_CTRL
#define PWR_SMU_CFG_CTRL_WAKEUP			BIT(1)
#define PWR_SMU_CFG_CTRL_SLEEP			BIT(0)

#define PWR_SMU_CFG_RELEASE_AFT_DPLL	BIT(3)
#define PWR_SMU_CFG_BDG_ON				BIT(4)
#define PWR_SMU_CFG_DIG_ON				BIT(5)
#define PWR_SMU_CFG_DCXO_ON				BIT(6)
#define PWR_SMU_CFG_DPLL_ON				BIT(7)
#define PWR_SMU_PARAMS_DPLL_FORCE_ON	BIT(18)
#define TOPREF_DCXO_LDO_FORCE_ON		BIT(9)
#define TOPREF_CTRL_BIAS_LDO_FORCE_ON	BIT(10)

#define PWR_SMU_CFG_PMU_INTR_CLEAR		BIT(26)
#define PWR_SMU_CFG_RF_ISO_EN			BIT(24)
#define PWR_DPLL_CG_EN					BIT(22)

#define PWR_SMU_CFG_RETENTION_EN		BIT(12)
#define PWR_SMU_CFG_USB_POWER			BIT(11)


#define PWR_SMU_BD_TIME_MPDLDP_ON		BIT(12)

#define PWR_SMU_INTR_MASK				SMU_INTR_MASK
#define PWR_SMU_RESV_AOPD_SEL		(PWR_SMU_BASE + 0x10FC)
#define PWR_SMU_STANDBY_REQ_EN			BIT(0)
#define PWR_SMU_BOOT_RST_EN				BIT(0)
#define PWR_SMU_BOOT_ILM_BOOT			BIT(1)
#define PWR_SMU_BOOT_DCXO_EN			BIT(2)
#define PWR_SMU_BOOT_DPLL_EN			BIT(3)
#define PWR_SMU_BOOT_DEFAULT_IVB		(BIT(16) |BIT(17))





#define DEEP_SLEEP_MEM_DEPTH		192
#define DEEP_SLEEP_MEM_WIDTH		32
#define DEEP_SLEEP_MEM_BASE_ADDR	(PWR_SMU_BASE+0x1800)
//#define PWR_PIT_BASE		0x16400000

//#define PWR_PIT_US_CNT				(PWR_PIT_BASE + 0x6c)


/***********************************************************************/
/***                        External Data                            ***/
/***********************************************************************/


/***********************************************************************/
/***                        Public Functions                         ***/
/***********************************************************************/

NOCACHE_NOFLASH_FUNC void PWR_Double_DCDC_Resume();
NOCACHE_NOFLASH_FUNC void PWR_Double_DCDC_suspend();
NORELOC void PWR_Init( void );
NO_FLASH_PS_FUNC void PAC_Spatial_Reuse_Suspend();

#if (USE_POWER_SAVING)
//void PWR_Wakeup(void);
//void PWR_GotoDeepSleep(uint32 SleepTime);
NORELOC uint32 PWR_GetSleepedTime(void);
void LightSleep_Wakeup_check();

#endif




#endif /* Sentry */

