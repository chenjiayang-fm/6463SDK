/* -*-H-*-
*******************************************************************************
* ST-Ericsson
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by ST-Ericsson
******************************************************************************/
/**
* \file
* \ingroup WSM SYS
*
* \brief WSM Device Config
*/
/*
***************************************************************************
* Copyright (c) altobeam
*
* This information, source code and any compilation or derivative thereof are
* the proprietary information of ST-Ericsson and/or its licensors and are
* confidential in nature. Under no circumstances is this software to be exposed
* to or placed under an Open Source License of any type without the expressed
* written permission of ST-Ericsson.
*
* Although care has been taken to ensure the accuracy of the information and the
* software, ST-Ericsson assumes no responsibility therefore.
*
* THE INFORMATION AND SOFTWARE ARE PROVIDED "AS IS" AND "AS AVAILABLE".
*
* ST-Ericsson MAKES NO REPRESENTATIONS OR WARRANTIES OF ANY KIND, EITHER EXPRESS
* OR IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OR MERCHANTABILITY, FITNESS
* FOR A PARTICULAR PURPOSE OR NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS,
*
****************************************************************************/
#ifndef CFG_AB_APOLLO_MOD_FPGA_H
#define CFG_AB_APOLLO_MOD_FPGA_H

#include <config/app_config.h>

#define PRINT_MACRO_HELPER(x) #x
#define PRINT_MACRO(x)        #x"="PRINT_MACRO_HELPER(x)


#define SUPPORT_PTA						0 /*Don allow sw dislink*/

#define PTA_SINGLE_ANT_WIFI_GPIO		27//单天线控制gpio

/* System Clock */
#define MHz         1000000
#ifndef CFG_B2B_SIMU
#define APB_CLK		(40 * MHz)
#else //CFG_B2B_SIMU
#define APB_CLK		(40 * MHz)
#endif //CFG_B2B_SIMU

#define UARTC_CLOCK  (40 * MHz)		/* in WIFI, 40M Hz*/

//**********************add by wp********************************//
//rf type 
//CW12001A);
//CW12001B);
//CW12002A);
//
#define APOLLO_SIMU		0
#define APOLLO_1505		1
#define APOLLO_1601		2
#define APOLLO_1606		3
#define APOLLO_C        4
#define APOLLO_D        5
#define APOLLO_E        6
#define MAXIM_RF		7
#define ATHENA_B        8
#define ATHENA_BX       9
#define ATHENA_BY       10
#define LS				11 //28pin lite chip
#define LS_TC           12 //40pin lite chip
#define Ares_A          13
#define Ares_AX         14
#define Ares_AY         15
#define Ares_AXLC       16
#define Ares_AYLC       17
#define Ares_AZLC       18

#define NOTXCONFIRM 		0   //cvt
#define SIGMASTAR_NVR_IPC_SDIO 2
#define SIGMASTAR_NVR_IPC 	3
#define IPC_NOTXCONRIM 		4
#define RTOS_USB 			6
#define RTOS_SDIO 			7
#define NVR_IPC 			8
#define NVR_IPC_SDIO 		9
#define SDIO 				10
#define WINDOWS 			11


#define CHIP_FLASH_8M  0
#define CHIP_FLASH_4M  1
#define CHIP_FLASH_2M  2
#define CHIP_FLASH_16M 3


#ifndef CFG_B2B_SIMU
#define PAS_CHECK_EN	1
#else
#define PAS_CHECK_EN	0
#endif

#define FORCE_READ_TEMP 1
//this may define in makefile
#ifndef RF_SUBTYPE_DEFINE
#define RF_SUBTYPE_DEFINE 			    Ares_AX  
#endif

#ifndef CUSTOMER_PLATFORM
#define CUSTOMER_PLATFORM 			    NOTXCONFIRM
#endif

#define NORMAL_TYPE 0
#define KXCOMTECH_OUTERPA_SW_TYPE 1

#ifndef CHIP_FEATURE_TYPE
#define CHIP_FEATURE_TYPE 			    NORMAL_TYPE  
#endif

#if (CUSTOMER_PLATFORM == NOTXCONFIRM)
//#pragma message("======PLATFORM_NOTXCONFIRM=====")
#elif (CUSTOMER_PLATFORM == IPC_NOTXCONRIM)
//#pragma message("======PLATFORM_IPC_NOTXCONRIM=====")
#elif (CUSTOMER_PLATFORM == SDIO)
//#pragma message("======PLATFORM_SDIO=====")
#else
#pragma message("======ERROR_PLATFORM=====")
#endif

//
///
///memory map
//
/* Base address of the BRC */
#define APB_BASE_ADDRESS                (0x0A000000)
#define PDMA_BASE_ADDRESS				(0x0a900000)

#if (USE_HI_USB)
#define HIF_BASE_ADDRESS                (0x0b000000)
#else
#define HIF_BASE_ADDRESS                (APB_BASE_ADDRESS + 0xB00000)
#endif

#define PHY_REG_BASE_ADDR               (APB_BASE_ADDRESS + 0xc00000)
#define WGT_BASE_ADDRESS                (APB_BASE_ADDRESS + 0xD00000)


#ifndef IN_ASM_FILE //in start.s not build extern 
extern char _ILM_SIZE;
extern char _DLM_SIZE;
extern char _DLM_BASE;
extern char _ILM_BASE;
extern char SRAM_HOST_SIZE;
extern char FLASH_CACHE_BASE;

#define DTCM_ADDRESS                	((u32)(&_DLM_BASE))
#define ITCM_ADDRESS                	((u32)(&_ILM_BASE))
#define CACHE_ADDRESS                	((unsigned int)(&FLASH_CACHE_BASE))
#define ITCM_LEN                    	((u32)(&_ILM_SIZE))
#define DTCM_LEN                		((u32)(&_DLM_SIZE))
#define SRAM_LEN   						((u32)(&SRAM_HOST_SIZE))

#if PSRAM_SUPPORT
extern char _PSRAM_SIZE;
extern char _PSRAM_BASE;
#define PSRAM_ADDRESS                   ((u32)(&_PSRAM_BASE))
#define PSRAM_LEN                        ((u32)(&_PSRAM_SIZE))
#define SUPPORT_PSRAM_CLK_80M           1
#define SUUPPORT_PSRAM_D_CACHE          0
#endif

#define DEFAULT_IVB_ADDRESS_LINK         ((unsigned int)(&_ILM_BASE))
#define DEFAULT_IVB_ADDRESS             ITCM_ADDRESS
#else

#define DEFAULT_IVB_ADDRESS             0x70000
#endif  //IN_ASM_FILE

#define ROM_ADDRESS                     (0x00010000)

#define APB_BRG_ADDRESS                	(0x16000000)
#define APB_BRG_ADDRESS_2              	(0x17000000)

#define APB_SMU_REGS        		   	(APB_BRG_ADDRESS+0x100000)
#define APB_UART_REGS                  	(APB_BRG_ADDRESS+0x200000)
#define APB_UART_REGS_2          		(APB_BRG_ADDRESS+0x300000)
#define PIT_BASE_ADDRESS             	(APB_BRG_ADDRESS+0x400000) //(APB_BASE_ADDRESS + 0xE00000)
#define PIT2_BASE_ADDRESS             	(APB_BRG_ADDRESS+0x500000)
#define PIT3_BASE_ADDRESS             	(APB_BRG_ADDRESS_2)
#define ADC_BASE_ADDRESS                (APB_BRG_ADDRESS+0x101400) //Auxadc_sensor_sel<1:0>设置为1，选择MEAS1；设置为2，选择MEAS2；设置为3，选择MEAS3。这个地址为16101400，第13到12位
#define CPE_WDT_BASE					(APB_BRG_ADDRESS+0x600000)
#define CPE_WDT_BASE2                   0x17500000
#define APB_PWR_RTC_BASE				(APB_BRG_ADDRESS+0x700000)
#define APB_PWR_RTC2_BASE				(APB_BRG_ADDRESS+0x710000)
#define APB_PWR_RTC3_BASE				(APB_BRG_ADDRESS+0x720000)
#define APB_PWR_RTC4_BASE				(APB_BRG_ADDRESS+0x730000)
#define GPIO_BASE_ADDRESS  				(APB_BRG_ADDRESS+0x800000)
#define I2C_BASE_ADDRESS        		(APB_BRG_ADDRESS+0x900000) //(APB_BASE_ADDRESS + 0x900000)
#define I2C_BASE_ADDRESS_1               0x17a00000
#define I2C_BASE_ADDRESS_2               0x17b00000
#define SPI_BASE_ADDRESS           		(APB_BRG_ADDRESS+0xa00000)
#define SPI_BASE_ADDRESS_2           	(APB_BRG_ADDRESS+0xc00000)
#define SPI_BASE_ADDRESS_3           	(APB_BRG_ADDRESS+0xd00000)
#define SPI_BASE_ADDRESS_4           	(APB_BRG_ADDRESS_2 +0x700000) //spi master4
#define SPI_BASE_ADDRESS_5           	(APB_BRG_ADDRESS_2 +0x900000) //spi master5

#define SSP_BASE_ADDRESS_1           	(APB_BRG_ADDRESS+0xe00000)
#define SSP_BASE_ADDRESS_2           	(APB_BRG_ADDRESS+0xf00000)
#define SSP_BASE_ADDRESS_3           	(APB_BRG_ADDRESS_2)
#define APB_PWR_RTC_BASE_2	           	(APB_BRG_ADDRESS_2+0x100000)


#define DMA_BASE_ADDRESS                (0x14000000)
#define EFUSE_BASE_ADDR                 (APB_BRG_ADDRESS+0xb00000)


/* Base address of the PAS */
#define PAC_BASE_ADDRESS           		(0x0A000000)
#define SUPPORT_SMC_DTCM                1
#if (SUPPORT_SMC_DTCM == 0)
#define PAC_BASE_VADDRESS           	(0x09400000)//(0x00a00000)//(0x09400000)
#define PAC_BASE_MEM_ADDRESS           	(0x09000000)//(0x00b00000)
#define SRAM_ADDRESS                	(0x09000000)
#else
#define PAC_BASE_VADDRESS           	(0x00B00000)//(0x09400000)
#define PAC_BASE_MEM_ADDRESS           	(0x00A00000)
#define SRAM_ADDRESS                	(0x00A00000)
#endif

#define SMC_TO_AHB(_Addr)               (((uint32)(_Addr)) | BIT(24))
#define AHB_TO_SMC(_Addr)               (((uint32)(_Addr)) & (~BIT(24)))

#define BLE_CPU_ADDR_MAK					(0x20000000)

/* Wired equivalent privacy registers */
#define PAC_REGS                        (PAC_BASE_ADDRESS + 0x500000)//0xa500000
#define RAB_REGS                        (PAC_BASE_ADDRESS + 0x520000)
#define MIC_REGS                        (PAC_BASE_ADDRESS + 0x540000)
#define PAC_SEQ_REGS                    (PAC_BASE_ADDRESS + 0x560000)
#define PTA_REGS                        (PAC_BASE_ADDRESS + 0x501000)
#define PAS_SHARED_MEMORY               (PAC_BASE_MEM_ADDRESS  + 0)

/*
	This is automatically generated register base addresses
*/
	
//
//
//PHY register memory map
//
// Nmodem Receive RDT (NR)
#define PHY_RDT_BASE_ADDR 			PHY_REG_BASE_ADDR
#define PHY_RDF_BASE_ADDR 			PHY_REG_BASE_ADDR
#define PHY_RDC_BASE_ADDR 			PHY_REG_BASE_ADDR
#define PHY_TMP_BASE_ADDR 			PHY_REG_BASE_ADDR //0x0ac00000
#define PHY_TSG_BASE_ADDR 			PHY_REG_BASE_ADDR //0x0ac00000 
#define PHY_BRX_BASE_ADDR   		PHY_REG_BASE_ADDR //0x0ac00000
#define PHY_BTX_BASE_ADDR   		PHY_REG_BASE_ADDR //0x0ac00000
#define PHY_BBDIG_BASE_ADDR 		PHY_REG_BASE_ADDR //0x0ac00000
#define PHY_PRM_BASE_ADDR   		PHY_REG_BASE_ADDR //0x0ac00000 
#define PHY_PHY_BASE_ADDR 			PHY_REG_BASE_ADDR //0x0ac00000
#define PHY_RRM_BASE_ADDR			PHY_REG_BASE_ADDR //0x0ac00000
#define PHY_RFIP_BASE_ADDR          PHY_REG_BASE_ADDR //0x0ac00000 

#define RDT_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0000000)
#define RDF_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0008000) //PHY_RDF_BASE_ADDR
#define RDC_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0010000) //PHY_RDC_BASE_ADDR
#define TMP_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0018000)
#define TSG_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0020000)
#define BRX_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0028000)
#define BTX_BASE_ADDR 				(PHY_REG_BASE_ADDR+0x0030000)
// BB Digital (RI)
#define BBDIG_BASE_ADDR             (PHY_REG_BASE_ADDR+0x0038000) //ac380000
// RFIP
#define RFIP_BASE_ADDR              (PHY_REG_BASE_ADDR+0x00c0000) //acc00000
// PHY General Purpose
#define PHY_BASE_ADDR               (PHY_REG_BASE_ADDR+0x0050000)//ac500000

//*************add by wzg***********************************************//
#define WIFI_2ND_INT_SOURCE_ADDR		(0x161001e0)
#define PIT1_2ND_INT					(1<<0)
#define PIT2_2ND_INT					(1<<1)
#define PIT3_2ND_INT					(1<<2)
#define PIT1_US_2ND_INT					(1<<3)
#define PIT2_US_2ND_INT					(1<<4)
#define PIT3_US_2ND_INT					(1<<5)
#define UART1_2ND_INT					(1<<6)
#define UART2_2ND_INT					(1<<7)
#define UART3_2ND_INT					(1<<8)
#define UART4_2ND_INT					(1<<9)
#define PDMA_WIFI_2ND_INT				(1<<10)
#define PDMA_BT_2ND_INT					(1<<11)
#define SDIO_WIFI_2ND_INT				(1<<12)
#define SDIO_BT_2ND_INT					(1<<13)
#define RTC1_PERIOD_2ND_INT				(1<<14)
#define RTC1_ALARM_2ND_INT				(1<<15)
#define RTC2_PERIOD_2ND_INT				(1<<16)
#define RTC2_ALARM_2ND_INT				(1<<17)
#define RTC3_PERIOD_2ND_INT				(1<<18)
#define RTC3_ALARM_2ND_INT				(1<<19)
#define RTC4_PERIOD_2ND_INT				(1<<20)
#define RTC4_ALARM_2ND_INT				(1<<21)
#define RTC5_PERIOD_2ND_INT				(1<<22)
#define RTC5_ALARM_2ND_INT				(1<<23)
#define RTC6_PERIOD_2ND_INT				(1<<24)
#define RTC6_ALARM_2ND_INT				(1<<25)
#define I2C1_2ND_INT					(1<<26)
#define I2C2_2ND_INT					(1<<27)
#define I2C3_2ND_INT					(1<<28)
#define SPI3_2ND_INT					(1<<29)
#define SPI4_2ND_INT					(1<<30)
#define SPI5_2ND_INT					(1<<31)

#define CPU1_MUTEX_BASE					0x161001A4
#define CPU2_MUTEX_BASE					0x161001A8
#define CPU_MUTEX_BLE_PHY_LOCK			(1<<0)
#define CPU_MUTEX_BLE_DTM_LOCK			(1<<1)
#define CPU_MUTEX_BLE_SLEEP_LOCK		(1<<2)

//************************************************************//
//ASIC selection
#define ASIC_1200_CUT_2                 1 // for EPTA/PHY, keep ASIC_1200_CUT_2=1 at the moment 
#define ASIC_1250_CUT_1                 1
#define ASIC_1260_CUT_1                 1

#define ENABLE_EFUSE					1
#define HAVE_EFUSE						1

//****************************************************************************************
// Specific Platform configurations for feature support
//****************************************************************************************
#define USE_PRIVACY_HARDWARE            1

#define IMMEDIATE_PRINT                 1
#define CFG_DBG_UART_IMMEDIATE_PRINT    1
#define USE_CMD_LINE                    1

#define RTC_STOP_PIT_START              0

#define ENABLE_WAPI                     0
#define ENABLE_40M                      0
#define ENABLE_10M_5M                   1

#define ENABLE_5GHZ                     1
#define ENABLE_5G_ACITVE_CHAN_RXCALI	1  //如果连接信道是5G，上次在5G 做的Rx 校准和当前信道频点不一样，会在该频点重新做一次Rx 校准
#define ENABLE_5G_ACITVE_CHAN_TXCALI	1  //如果连接信道是5G，上次在5G 做的Tx 校准和当前信道频点不一样，会在该频点重新做一次Tx 校准

#define ENABLE_VHT                      1
#if ENABLE_VHT && !ENABLE_5GHZ
#undef ENABLE_VHT
#define ENABLE_VHT                      0
#endif
#define USE_FIXED_TRACE_MEMORY          0
#define TRACE_RECORD_BUF_SIZE           0x200  /* must be power of 2 */

//****************************************************************************************
// Specific PHY configurations for feature support
//****************************************************************************************
#define CLOSED_LOOP_POWER_CTRL          1
#define PHY_ENABLE_POWER_CONTROL        1
#define PHY_ENABLE_TEMP_CONTROL         1
#ifndef CFG_B2B_SIMU
#define PHY_LITE_NO_CAL                 0
#define	PHY_TX_CAL                      1
#else //CFG_B2B_SIMU
#define PHY_LITE_NO_CAL                 1
#define	PHY_TX_CAL                      0
#endif  //CFG_B2B_SIMU
#define	PHY_RX_CAL						1
#define RXDC_DIFSTRACKING_MODE 
#define USE_WCDMA_NOTCH_FILTER          0   /* SoC Related */
#define RFIP_ENABLE						(1)

#if (CHIP_TYPE==CHIP_EROS)
#define NUM_BB_GAIN_STEPS            18
#else
#define NUM_BB_GAIN_STEPS            18
#endif

//****************************************************************************************
// Specific EPTA configurations for feature support
//****************************************************************************************
#define USE_EPTA                        0  /* Use PAC PTA Functions */
#define USE_CUT_EPTA					0
#define DISABLE_EPTA_PS_POLL_FALLBACK   1

#if 1//BLE_HOST_MODE
#define USE_BLE_PTA                     1
#else
#define USE_BLE_PTA                     0
#endif

//****************************************************************************************
// Specific PAS configurations for feature support
//****************************************************************************************
#define SUPPORT_MULTI_MAC_ADDR          1
#define USE_BAP_STATUS                  0  /* Append BAP Status in Rx FIFO */
#define USE_ERROR_STATUS				0
#define USE_PHY_STATUS4_START			0	

#define SUPPORT_BAB                     1
#define SUPPORT_BAB_HW_SETUP			0
#define SUPPORT_80211_TO_8023			1
#define LMAC_L1_L2_RECIPE_INIT          1

//****************************************************************************************
// Specific LMC configurations for feature support
//****************************************************************************************
#define ENABLE_DATA_FRAME_FILTER        0 /* INROM, CM00013965: Support of Data Frame Filters */
#define USE_MULTI_TX_CONF               0
#define ENABLE_MINIAP                   1
#ifndef ENABLE_11W
#define ENABLE_11W                      1
#endif
#define ENABLE_P2P                      0
#define ENABLE_11K_QUIET_INTERVAL       0
#define USE_CM00030124_SCAN_THRESHOLD   1

//****************************************************************************************
// Specific WSC System level configuations
//****************************************************************************************
#define ENABLE_LMAC_DEBUG               1

#define USE_CR429501_ROAMING_OFFLOAD    0
#define USE_CR429501_ROAMING_OFFLOAD_5G 0

//****************************************************************************************
//******add by wp,need to check late******************************************************
#define ENABLE_WEP_SHARE_KEY 		1
#define IBSS_SUPPORT 				0

#define ENABLE_WDT 					1  //watch dog switch
#define WDT_USE_PIT_TIMER			1  //0:use watch timer feed wdt;   1:use pit timer feed wdt;

#define ENABLE_BEACON_FILTER 		1 //add by wp
#define ENABLE_FILTER_RX_DUP        1 //filter rx dupplicate frame  //add by wp 
#define HOST_RX_DEFRAG              0

#define	PHY_TX_FIXED_PACKET_LENGTH	0

#define ENABLE_CSA					0
#define BA_TASK_FILTER_DUP			1 //add by wp
#define ENABLE_RECIVE_UNICAST_PROREQ 0

#define ENABEL_STA_REMAIN_ON_CHANNEL	1
#define FIX_TX_CTS_PENDING_BUG          0

#define Tx_CALI_5G_FREQ_NUM			1

#define RXC_NDP_APPEND				1

#define TEMP_P2P_FIND_FIX			1

//****************************************************************************************
// Common configuations in WSC system level
//****************************************************************************************
#define SEND_DEBUG_INFO_IND_TO_HOST     0

/***********************
*   CONFIG VALIDATION
************************/
#if CONFIG_APSTA_NAPT
/*because we support 2 vmac */
#define MAX_TEAMP_FRAME_SETS   			2
/*
*add by zhouzhanchao
*0 disable
*1 use timer to wait the channel ide
*2 use scan state mechine
*/
//#define FIX_MULTI_INTERFACE_WAIT_TXQUEUE_IDLE_BUG_WHILE_SCAN 2

#else
#define MAX_TEAMP_FRAME_SETS   			1
#endif

#define COUNT_RX_DESCRIPTORS    		((SYS_RX_BUFFER_SIZE_4K<<2))
#define WSM_MAX_NUM_LNK_AP          	(4) //number of peer stations

#define SYS_EBM_TX_LIMIT                15//12//16

#define SYS_LMAC_TX_LIMIT				16

#define AMAZON_PRJ						0

#define MBEDTLS_CPU2 0 //是否使用CPU2 加速MBEDTLS
#if MBEDTLS_CPU2
#define MBEDTLS_CPU2_MEM_ALLOC_SIZE (1024*6)
#endif

#if (USE_HI_SDIO==1)
//#pragma message("======IOT+SDIO=====")
#else
//#pragma message("======IOT=====")
#endif

#if USE_HI_SDIO //=====================SDIO==========================
#define USE_POWER_SAVING                1
#define RF_REDUCE_POWERSAVE             1//add hucheng register,用于减少modem sleep时的功耗

//#if (CHIP_TYPE==CHIP_CRONUS)
#define ENABLE_HIF_RECOVERY				0
//#endif
#define SDIO_INPUT_64					1
#define CFG_HI_NUM_REQS_BIG				SYS_HOST_TX_LIMIT
#define CFG_HI_MAX_RX_BUFF_LEN			(1024*8-100)
#define FULLMASK_SDIO 					1
#define SDIO_INPUT_MAX_BUFF_LEN			0

#if SDIO_INPUT_MAX_BUFF_LEN==1
#define WSM_TX_LEN_SIZE			(4)
#else
#define WSM_TX_LEN_SIZE			(0)
#endif

/*max lmac buffer used for HIF input*/
#define SYS_HOST_TX_LIMIT           	8 /*== HIF_INP_NUM_DESCS */

#define CFG_HI_NUM_INDS_SDIO 			4
#define CFG_HI_NUM_RX_INDS_SDIO 		4
#define SLEEP_REETENTION_SDIO 			0

#define CIPHER_HIF_COMBINED 			1

#elif USE_HI_SPI//================SPI==================================
#define USE_POWER_SAVING                1
#define RF_REDUCE_POWERSAVE             1//add hucheng register,用于减少modem sleep时的功耗

#define ENABLE_HIF_RECOVERY		0

#define SDIO_INPUT_64					1
#define CFG_HI_NUM_REQS_BIG				32
#define CFG_HI_MAX_RX_BUFF_LEN			(1024*4-100)
#define FULLMASK_SDIO 					1
#define SDIO_INPUT_MAX_BUFF_LEN			0

#define WSM_TX_LEN_SIZE					(0)

/*max lmac buffer used for HIF input*/
#define SYS_HOST_TX_LIMIT           	8 /*== HIF_INP_NUM_DESCS */

#define CFG_HI_NUM_INDS_SDIO 			4
#define CFG_HI_NUM_RX_INDS_SDIO 		4
#define SLEEP_REETENTION_SDIO 			0

#define CIPHER_HIF_COMBINED 			1

#else  //not USE_HI_SDIO =============================================
#define USE_POWER_SAVING                1
#define RF_REDUCE_POWERSAVE             1//add hucheng register,用于减少modem sleep时的功耗

#define ENABLE_HIF_RECOVERY				0
#define SDIO_INPUT_64					1
#define CFG_HI_NUM_REQS_BIG				32
#define CFG_HI_MAX_RX_BUFF_LEN			(1024*4-100)
#define FULLMASK_SDIO 					1
#define SDIO_INPUT_MAX_BUFF_LEN			0

#define WSM_TX_LEN_SIZE					(0)

#define SYS_HOST_TX_LIMIT_SDIO          0 
#define CFG_HI_NUM_INDS_SDIO 			0
#define CFG_HI_NUM_RX_INDS_SDIO 		0
#define SLEEP_REETENTION_SDIO 			0

#define CIPHER_HIF_COMBINED 			1

#if TEST_SMALL_TXRX_BUF
//#pragma message("======TEST_SMALL_TXRX_BUF=====")
#define SYS_RX_BUFFER_SIZE_4K       	2 // 8 - 32K
#define SYS_HOST_TX_LIMIT          		4 /*== HIF_INP_NUM_DESCS */
#elif TEST_MIDDLE_TXRX_BUF
//#pragma message("======TEST_MIDDLE_TXRX_BUF=====")
#define SYS_RX_BUFFER_SIZE_4K       	7 // 8 - 32K
#define SYS_HOST_TX_LIMIT          		20 /*== HIF_INP_NUM_DESCS */
#else
//#pragma message("======TEST_BIG_TXRX_BUF=====")
#if MBEDTLS_CPU2
#define SYS_RX_BUFFER_SIZE_4K       	8 // 8 - 32K
#define SYS_HOST_TX_LIMIT          		31 /*== HIF_INP_NUM_DESCS */
#else //not MBEDTLS_CPU2
#define SYS_RX_BUFFER_SIZE_4K       	8 // 8 - 32K
#define SYS_HOST_TX_LIMIT          		32 /*== HIF_INP_NUM_DESCS */
#endif //MBEDTLS_CPU2
#endif //TEST_SMALL_TXRX_BUF

#endif //USE_HI_SDIO

#if MBEDTLS_CPU2
//mbedtls 消耗的memory多需要减少txrxbuffer
#ifndef SYS_HOST_TX_LIMIT_SDIO
#define SYS_HOST_TX_LIMIT_SDIO          24
#endif //SYS_HOST_TX_LIMIT_SDIO
#ifndef SYS_RX_BUFFER_SIZE_4K
#define SYS_RX_BUFFER_SIZE_4K       	6 // 8 - 32K
#endif //SYS_RX_BUFFER_SIZE_4K
#else //not MBEDTLS_CPU2

#ifndef SYS_HOST_TX_LIMIT_SDIO
#if AMAZON_PRJ
#define SYS_HOST_TX_LIMIT_SDIO          32
#else
#define SYS_HOST_TX_LIMIT_SDIO          24
#endif
#endif //SYS_HOST_TX_LIMIT_SDIO
#ifndef SYS_RX_BUFFER_SIZE_4K
#if AMAZON_PRJ
#define SYS_RX_BUFFER_SIZE_4K       	16 // 8 - 32K
#else
#define SYS_RX_BUFFER_SIZE_4K       	6 // 8 - 32K
#endif
#endif //SYS_RX_BUFFER_SIZE_4K
#endif //MBEDTLS_CPU2

/* Number of Host originated transmit frames that may be queued for Tx.... */
#define TX_MAX_UMAC_ENTRIES      (SYS_HOST_TX_LIMIT+SYS_HOST_TX_LIMIT_SDIO)  /* 8 */

/*.. and internally generated Transmit Frames ..*/

#define TX_MAX_LMAC_ENTRIES     SYS_LMAC_TX_LIMIT   /* for internal null frames, ATIM etc */

#define LMC_TX_REQ_QUEUE_SIZE   128

#define LMC_TX_REQ_QUEUE_MASK   ( LMC_TX_REQ_QUEUE_SIZE - 1 )

/* Ensure LMAC Queues have sufficient space to hold all Tx frame information*/
#if ((TX_MAX_UMAC_ENTRIES + TX_MAX_LMAC_ENTRIES) > LMC_TX_REQ_QUEUE_SIZE)
#error LMC_TX_REQ_QUEUE_SIZE - too small adjust to next power of 2
#endif

/* Host interface Queue depth for handling HI requests */
/* must be >= SYS_HOST_TX_LIMIT + CFG_HI_NUM_INDS + CFG_HI_MAX_RX_INDS_IN_PROGRESS */
#define CFG_HI_MAX_OUT_ITEMS       		(128)  /* must be power of 2 */
#define CFG_HI_MAX_IN_ITEMS        		(64)  /* must be power of 2  ,must > SYS_HOST_TX_LIMIT*/

#define LMAC_RUN_WITH_160M  	1
#define USB_HDR_EXTERN          1
#define USB_MIB_CMD_USE_EP0 	0
#define USB_USE_EP0_WSMCMD		0

#define USE_CCA_DEBUG 			1
#define NO_PHYREG 				0
#define NO_RFREG 				0

#if FPGA
#undef PHY_TX_CAL
#undef PHY_RX_CAL
#undef PHY_LITE_NO_CAL
#undef NO_RFREG
#define FPGA_D2D 						0
#define	COMBUS							1
#define DC_CALIBRATION 					0
#define DC_CALIBRATION_HAVE_SCAN 		0
#define PHY_LITE_NO_CAL                 1
#define	PHY_TX_CAL                      0
#define	PHY_RX_CAL						0
#define NO_RFREG 						1
#endif

#define HE_BEAM_FORMING_ON      0  //eco chip not required.
#define WTD_DROP_ALL_TX_PKG		0

#define TX_CFO_PPM_CORRECTION  0
#define CFO_DCXO_CORRECTION    1

#define USE_TEMP_DCXO_TABLE	   0
#define TEMP_ELEMENT_MAX 14

#define USE_SET_CHANNEL_MAX_POWER	   0
#define ELEMENT_MAX 32

//in monitor mode,tx unicast frame need rx ack,if 0, tx will retry
#define  SUPPORT_MONITOR_RX_ACK	 		 0
//in monitor mode ， we filter A1 ，just rx A1 match || multicast frame
//主要是用在p2p_app_airplay
#define  SUPPORT_MONITOR_FRAME_FILTER	 0

#define MONITOR_MODE 			0
#if MONITOR_MODE
#define USE_CCA_DEBUG 			0
#endif //MONITOR_MODE

//#define ENABLE_CALI_CFO 		0
#define TEST_AGC_TYPE			1
#define AP_SUPPORT_AGC_START    1
#define AP_HIGH_TP_READJUST_AGC_INIT_GAIN 0 //做AP,如果吞吐率高，agc init gain 调得更小；解决复杂环境吞吐率差问题

#if CONFIG_APSTA_NAPT
#else // not CONFIG_APSTA_NAPT
#define CONFIG_APSTA_NAPT		0
#endif  //CONFIG_APSTA_NAPT

#define FORCE_PM_2_ACTIVE 		0

#define IOT_PLATFORM 			1
#define SMARTCONFIG_SUPPORT 	0
#define SMARTCONFIG_FIFO 		0
#define MODEM_TX_RX_ETF  		1

#define USE_TEMP_DCXO_TABLE		0
#define TEMP_ELEMENT_MAX 14
#define SUPPORT_SPECIAL_FREQ	1

#define CERTIFICATION_SRRC_CE_FCC		1

/*
	----------------------------iwpriv 文档：低功耗配置 命令----------------------------
TxLowEnergy：
该参数为0时：发送功率是从配置文件（如果没有就是固件默认的功率）读出来；
该参数为1时： 优化了2.4G 发送21dBm 以上的功耗。同时2.4G 最大发送功率不能超过 上面命令中tx_power_max_thr_2G（如果没设置，固件默认是20dBM）；5G 最大 发送功率不能超过tx_power_max_thr_5G（如果没设置，固件默认是18dBM）；
该参数为2时：除了参数为1所有配置外，还加一个5G rssi 限制，如果发送功率比rssi_decide_tx_power_thr_5G （如果没设置，固件默认是13dBm）大同时收包rssi 比较大，会进一步减小发送功率，但最小功率为rssi_decide_tx_power_thr_5G。
RxLowEnergy：
该参数为1时，配置rx 低功耗模式；
该参数为0时，配置rx 正常功耗模式；
该参数为2时： 
没连接站点或start rx 命令时，正常功耗模式；
连上站点后，收到包最小rssi小于rssi_thr_for_rx_low_energy （如果没配置，固件默认是-60）,配置rx 正常功耗模式；
连上站点后，收到包最小rssi大等于rssi_thr_for_rx_low_energy （如果没配置，固件默认是-60）,配置rx 低功耗模式；
*/
#define	TX_LOW_ENERGY	0	//0:normal; 1:;	2:;
#define	RX_LOW_ENERGY	0	//0:normal; 1:;	2:;

#define RX_QOSPKG_RESTART_BEACONLOST_TIMER		(1)
#if RX_QOSPKG_RESTART_BEACONLOST_TIMER
#define BEACON_LOST_MAX  						(5000000)	//5s
#endif
//#define MAC_IF1_NEW_FILTER
//#define IPC_USED_FW   0
#define SUPPORT_WOL 	0
//#if SUPPORT_WOL
#define LLC 8
#define IpHdr 20 
#define UdpHdr 8
#define MAGICLEN 6
//#endif

/*
*wsm reset cmd bug:
*when one interface sends to a reset cmd to lmac,if at this time 
*another interface send a pkg to lmac,because of the priority of
*reset task is lower than input tast ,so the HiReqInterfaceId is
*changed by the receiving pkg.
*FIX_WSM_CMD_RESET_IFID_BUG is used to fix this bug
*add by zhouzhanchao
*/
#define FIX_WSM_CMD_RESET_IFID_BUG
#ifdef FIX_WSM_CMD_RESET_IFID_BUG
//#pragma message("fix wsm reset cmd ifid bug")
#else
//#pragma message("wsm reset cmd bug:NOTICE AT HMAC")
#endif

/*
*if multi interfaces exit,there is a bug if multi interfaces 
*have different channel type,that when an interface release 
*his own channel,the another interface with different channel
*type can not grant the current channel.if this happened ,
*can make multi interfaces to go to ps mode.
*FIX_MULTI_INTERFACE_PS_BUG is used to fix this bug
*add by zhouzhanchao
*/
//#define FIX_MULTI_INTERFACE_PS_BUG

/*HW CHKSUM*/
#define USE_HW_CHCKSUM			0
#if USE_HW_CHCKSUM
#define USE_HW_CHCKSUM_ICMP		1
#else
#define USE_HW_CHCKSUM_ICMP		0
#endif
/*BA PROCESSOR*/
/*Beacon PROCESSOR*/
#define USE_MULTI_BSSID         1

#define ENABLE_MICRO_SLEEP 		0 //微睡眠
#define USE_HW_BAP_SLEEP        1 //
#define ENABLE_SPR_SUPPORT 		0 //spatial reuse
#define ENABLE_RXBEACON_ADAPTER 	1 //beacon帧接收时间自动调整功能
#define CONFIG_DEBUG_PS_DUMP		1
#define CONFIG_DEBUG_BCN_DUMP		1

#define PS_BEACON_RX_ADAPTER 	0
/*New Filter*/
#define NEW_FILTER_SUPPORT 		0
#define EBM_SEQ_SUPPORT_MULT_TX 1

/*
*if multi interfaces exit,there is a bug  if one sta and one 
*ap interface exit,that the process of scanning run ap mode
*state machine,but that machine can not revert the sta ps mode.
*so to fixed that bug ,must modify ap scan mode station machine
*FIX_MULTI_INTERFACE_SCAN_BUG is used to fix this bug
*add by zhouzhanchao
*/
#define FIX_MULTI_INTERFACE_SCAN_BUG

/*
*if one interface channel takes place of another interface's,when
*the channel owner realease it's own channel,there is a bug that
*another interface can not get the channel.
*FIX_MULTI_INTERFACE_CHANNEL_CHANGE_BUG is used to fix this bug
*add by zhouzhanchao
*/
//#define FIX_MULTI_INTERFACE_CHANNEL_CHANGE_BUG

/*
*when a station send a null data with ps bit set in frame to notice 
*ap that it is in ps mode.then the ap can not send frame to tha station,
*and must requeue the tx request to desctipter list at the right order.
*current only apply that at tx burst,ampdu will apply that later.
*FIX_AP_PS_MODE_TXREQUEST_REQUEUE_BUG is used to fix this bug.
*add by zhouzhanchao
*/

//#define FIX_AP_PS_MODE_TXREQUEST_REQUEUE_BUG

/*
*add by zhouzhanchao
*/
//#define FIX_MULTI_INTERFACE_WAIT_TXQUEUE_IDLE_BUG_WHILE_SCAN
//#undef FIX_MULTI_INTERFACE_WAIT_TXQUEUE_IDLE_BUG_WHILE_SCAN

//#define ATBM_BA_CANCLE_DISABLE_TID
/*
*add by zhouzhanchao
*for example: 
*vif1 mac 00:11:22:33:44:55
*vif2 mac 02:11:22:33:44:55
*/
#define ATBM_VIF1_ADDR_USE_LOCAL_BIT		1

/*
*add by zhouzhanchao
*ATBM_STA_SCAN_FAST:scan time is only one beacon intervel
*ATBM_STA_SCAN_FAST_SPLIT:scan time are beacon intervels but
* give some time for sta to recive ap pkg
*/
#define ATBM_STA_SCAN_FAST
//#define ATBM_STA_SCAN_FAST_SPLIT

/*
*add by zhouzhanchao
*if the rx fifo err , wait the rx descripter idle and then reinit
*the rx fifo. but sometimes , that way is not usefull.For example
*if the rx fifo has been overflow ,it maybe brings other problems 
*/
//#define	RX_FIFO_WRONG_FLUSH

/*
*add by zhouzhanchao
*report important warning message to hmac,used to debug
*/
//#define LMAC_WARN_ON
/*
*add by zhouzhanchao
*multi rx
*/
#define SINGLE_CHANNEL_MULTI_RX			(0)

#ifdef ATBM_STA_SCAN_FAST_SPLIT
#undef ATBM_STA_SCAN_FAST
#define ATBM_STA_SCAN_FAST
#endif

#define RTOS_FIRMWARE				1

#define RATE_DBG 					0
#define AP_SUPPROT_AMPDU 			1

#define DEBUG_INTR_FLAG  			0 

#ifndef SIGMASTAR_OID
#define SIGMASTAR_OID 0
#endif

#define SND_COMBINE_PACKET_USE_AC 	3
#define AC_OF_PACKET_NEED_SND_COMBINE 	0
#define RECEIVE_RESPONSE_MODIFI_SYNC 0

#define SUPPORT_TWO_ANTENNA  1

#define NOT_NEED_TXCONFIRM				1

#define ATBM_PRIVATE_IE 				0 //Only for Sigmastar
#define NO_BACKOFF 						0
#define NVR_IPC_TYPE 0 // 1: wo are ap  or nvr ipc;  0: tv or ipc
#define USE_IPC 0

#define RTS_LONG_DURATION 				0

#define ENABLE_AGGR_TX_BA_RESP_TIMEOUT	1

#define ENABEL_STA_REMAIN_ON_CHANNEL	1

#define GOLDEN_PRODUCT_TEST_USE_FEATURE_ID  1
#define DEBUG_RX_SNR 1

//****************** different customer defines different define start *****************//
#if (CUSTOMER_PLATFORM == NOTXCONFIRM)
//	#undef USB_NO_TXCONFIRM_AGG_THROUGHPUT

#elif (CUSTOMER_PLATFORM == SDIO)	

#elif (CUSTOMER_PLATFORM == NVR_IPC)
	#undef NVR_IPC_TYPE
	#define NVR_IPC_TYPE 0

#elif (CUSTOMER_PLATFORM == IPC_NOTXCONRIM)
	#undef NO_BACKOFF
	#define NO_BACKOFF 1

#endif //#if (CUSTOMER_PLATFORM == TXCONFIRM)

//**************** different customer defines different define  end ********************//

#define SCAN_WDT 1

/****************************************************************************************/
/*     						start to check modem									    */
/****************************************************************************************/

#if RTOS_FIRMWARE
//#undef USB_MIB_CMD_USE_EP0
#undef SUPPORT_BAB_HW_SETUP
#undef SUPPORT_80211_TO_8023
//#define USB_MIB_CMD_USE_EP0 	1
#define USB_USE_EP0_WSMCMD		0

#define SUPPORT_BAB_HW_SETUP	1
#define SUPPORT_80211_TO_8023	0

#endif //RTOS_FIRMWARE

#define ENABLE_USB_RECOVERY			0

/* Threshold of outstanding Rx Indications in progress at which the WSM adaptation layer */
/* shall start discarding frames */
#define CFG_HI_MAX_RX_INDS_IN_PROGRESS 	(CFG_HI_MAX_OUT_ITEMS - SYS_HOST_TX_LIMIT - SYS_HOST_TX_LIMIT_SDIO - CFG_HI_NUM_INDS)

#ifndef USE_IPC
#define USE_IPC 					0
#endif

#define PS_DEBUG 					0
#define CH_IDLE_PRINT				(0)
#define CFO_ALL_PRINT				(1)
#define TX_RATE_PRINT				(2)
#define RX_DATA_PRINT				(3)
#define CHL_SET_PRINT				(4)
#define CFO_TH1_PRINT				(5)
#define CFO_TH2_PRINT				(6)
#define CFO_TH3_PRINT				(7)
#define CFO_TH4_PRINT				(8)
#define CCA_DBG_PRINT				(9)
#define PS_DBG_PRINT				(10)
#define CALI_DBG_PRINT				(11)
#define TX_HW1_PRINT				(12)
#define TX_HW2_PRINT				(13)

//#define SLEEP_REETENTION_SDIO 		1
#define SLEEP_USE_TEST_MODE   		1
#define HW_FILTER_DUP_RX_EVENT 		1
#define ATE_MODE_ENTER	

#define CONFIG_ENABLE_TXFAIL_DISLINK  TX_REQ_F__TX_FAIL_DISLINK
#define CONFIG_ENABLE_TXSUCC_DISLINK  TX_REQ_F__TXED_LINKTODONEQUEUE

#define PS_ANKER_MEASUREBUFFEREDTIME 1
#define DEBUG_CHECK 			0
#define DEBUG_CHECK_IMM_STOP	0

#define USE_WTD_CNT_TO_CANCLE_WTD_TIMER 0//!DEBUG_CHECK

#define PAC_PROCESS_HWLINK_IN_IRQ		1

#define PAC_PROCESS_COMPTX_IN_IRQ		1

#if DEBUG_CHECK
#define DEBUG_EBM_DESCRIPTOR			0
#define DEBUG_EBM_IRQ					0
#define DEBUG_RX_IRQ					1
#define DEBUG_TX_QUEUESTAR				0
#define DEBUG_SW_LINK					0
#define DBG_RX_CRC_ERR					0 
#define DEBUG_RX_FIFO_ERR				0
#define DEBUG_TX_DISLINK				0
#define DEBUG_SMC_SHARE_MEM				0
#define DEBUG_RX_FIFO_IRQ				0
#define DEBUG_RX_MAPS					0
#define DEBUG_TX_MAPS					0
#define DEBUG_RX_INSERT_NDP				0
#define DEBUG_RTS_CTS					0
#define DEBUG_TX_ABORT					0
#define DEBUG_TX_COM_ERR				0
#define DEBUG_POOL_TX_ERR				0
#define DEBUG_RATE_TABLE                0
#define DEBUG_DESCR_LOOP                0
#define DEBUG_RX_OVERFLOW               1
#else
#define DEBUG_EBM_DESCRIPTOR			0
#define DEBUG_EBM_IRQ					0
#define DEBUG_RX_IRQ					0
#define DEBUG_TX_QUEUESTAR				0
#define DEBUG_SW_LINK					0
#define DBG_RX_CRC_ERR					0
#define DEBUG_RX_FIFO_ERR				0
#define DEBUG_TX_DISLINK				0
#define DEBUG_SMC_SHARE_MEM				0
#define DEBUG_RX_FIFO_IRQ				0
#define DEBUG_RX_MAPS					0
#define DEBUG_TX_MAPS					0
#define DEBUG_RX_INSERT_NDP				0
#define DEBUG_RTS_CTS					0
#define DEBUG_TX_ABORT					0
#define DEBUG_TX_COM_ERR				0
#define DEBUG_POOL_TX_ERR				0
#define DEBUG_MAC_RESET					0
#define DEBUG_RATE_TABLE                0
#define DEBUG_DESCR_LOOP                0
#define DEBUG_RX_OVERFLOW               0
#endif

#if(DEBUG_EBM_DESCRIPTOR)
#undef PAC_PROCESS_HWLINK_IN_IRQ
#define PAC_PROCESS_HWLINK_IN_IRQ		0
#undef PAC_PROCESS_COMPTX_IN_IRQ
#define PAC_PROCESS_COMPTX_IN_IRQ		0
#endif
#if DEBUG_TX_QUEUESTAR
#undef DEBUG_EBM_DESCRIPTOR
#define DEBUG_EBM_DESCRIPTOR			1
#undef DEBUG_SW_LINK					
#define DEBUG_SW_LINK					1
#endif

#if DEBUG_TX_MAPS
#undef PAC_PROCESS_COMPTX_IN_IRQ
#define PAC_PROCESS_COMPTX_IN_IRQ		1
#undef PAC_PROCESS_HWLINK_IN_IRQ
#define PAC_PROCESS_HWLINK_IN_IRQ		1
#endif
#define PAC_NEW_RATE_TABLE				1
#define PAC_NEW_RECIPE					1

#if ENABEL_STA_REMAIN_ON_CHANNEL
#define REMAIN_ON_CHANNEL_MAX_TIME		15000
#define REMAIN_ON_CHANNEL_MOVE_SPACE	8000
#undef  FIX_TX_CTS_PENDING_BUG
#define FIX_TX_CTS_PENDING_BUG          0
#undef CTS_TO_SELF_NO_BACKOFF
#define CTS_TO_SELF_NO_BACKOFF			1
#endif

//if close nav
#define HW_NAV_ENABLE 					0	//是否支持硬件nav 自动更新功能
#define RX_END_STATUS_4 				0	//接收包中的rx end status 字段是否支持4word
//long duration is txoplimit
#define HW_LONG_DURATION_ENABLE 		RTS_LONG_DURATION

//long duration need cfend,if not some ap throughput will lower
#define CONFIG_ENABLE_TX_CF_END			HW_LONG_DURATION_ENABLE

//#define MAC2MAC 						1

/*default use rate control from HMAC*/
#define IPC_DATA_RATE_LESS_1M_2M 	    0 // DA HUA IPC option, set 1 less 1M 2M rate, 0, normal rate.

#define WIFI6_RATE_CONTROL_HMAC  	    0//1//	CFG_B2B_SIMU
#define LMAC_DBG_UPLOAD_HMAC     		!CFG_B2B_SIMU

#define HW_RX_SSN_EVENT_BUG     		0//need remove later ,after xiaomin fix hw bug

#define EBM_TXC_MODE_POLLING_WITH_WB	1
#define TEST_DEBUG_IN_QUEUESIZE         0
//#define FORCE_IN_QUEUESIZE_QOS          1

#define WFA_CERTIFICATE_TEST			0
#define RF_PHY_DEBUG  1

/*default use rate control from HMAC*/
#define IPC_DATA_RATE_LESS_1M_2M 	    0 // DA HUA IPC option, set 1 less 1M 2M rate, 0, normal rate.

/*Cut firmware size, if WOL support need cut this*/

#define SUPPORT_SEQ_MONITOR             1
#define SUPPORT_RTS_AUTO_BW             0
#define SUPPORT_OPPO_PS                 0
#define SUPPORT_VHT_RESP_VHT            0
#define SUPPORT_CONTROL_BA_WIN          1
#define SUPPORT_EBM_RX_IRQ              1
#define SUPPORT_PDMA_INTR_MASK          1
#define SUPPORT_CSI                     0
#define SUPPORT_RADAR                   1
#define SUPPORT_DYNAMIC_PS              0
#define SUPPORT_HI_SHORT_LONG           0
#define SUPPORT_HI_TEST                 0
#define SUPPORT_UPDATE_PROB             0
#define SUPPORT_P2P_INFO                0
#define SUPPORT_BEACON_ABORT            0
#define SUPPORT_P2P_ADDR                0
#define SUPPORT_JOIN_CHANNEL            0
#define SUPPORT_JOIN_CONFIRM            0
#define SUPPORT_AMP                     0
#define SUPPORT_MEASURING               0
#define SUPPORT_ADDR4                   0
#define SUPPORT_REQUEUE                 0
#define SUPPORT_MIB_AUTO_CAL            0
#define SUPPORT_MIB_OVERRIDE_TXRATE     0
#define SUPPORT_MIB_STATIC_TABLE        0
#define SUPPORT_MIB_TSF                 0
#define SUPPORT_MSG_TYPE_FILTER         0
#define SUPPORT_TX_POWER_LEVEL          0
#define SUPPORT_UAPSD 					0////(!SUPPORT_WOL)
#define SUPPROT_PS_POLL 				0//0//(!SUPPORT_WOL)
#define SUPPORT_RSSI_THRESHOLD			0//(!SUPPORT_WOL)
#define SUPPORT_AUTO_INCREASE_LISTEN	0//(!SUPPORT_WOL)
#define SUPPORT_PS_MEASUR				0//(!SUPPORT_WOL)
#define SUPPORT_AUTO_SCAN				0//(!SUPPORT_WOL)
#define SUPPORT_TDLS					0//(!SUPPORT_WOL)
#define SUPPORT_P2P_NOA          		0//(!SUPPORT_WOL)
#define SUPPORT_TWT						0
#define SUPPORT_RELEASE_NOCONFIRM_BUFFER_QUICK 0

#define ENABLE_RX_READJUST_DCXO 1  // start rx 或 gui rx 启动 dcxo 随rx cfo调整功能

#define SFI_DET_ENABLE 					0  // Start SFI Detect feature, Only can detect 5760M SFI now.
#define RSSI_DECIDE_TXPOWER 			1  // 根据RSSI 调整发送功率，以减少功耗。

#if WFA_CERTIFICATE_TEST
#undef  HW_LONG_DURATION_ENABLE
#undef  CONFIG_ENABLE_TX_CF_END
#undef  HW_NAV_ENABLE
#undef  FORCE_PM_2_ACTIVE
#undef  TEST_AGC_TYPE
#define HW_LONG_DURATION_ENABLE		1
#define HW_NAV_ENABLE				1
#define CONFIG_ENABLE_TX_CF_END		1
#define FORCE_PM_2_ACTIVE			0
#define TEST_AGC_TYPE				1
#endif  //WFA_CERTIFICATE_TEST

#define SUPPORT_EAP_GROUP				0//iot must 0 ,
#define ATBM_HW_CHIPER					1

#define REDUCE_POWER_CONSUMPTION		1

#define FIRST_SLEEP_BEFORE_TIMEOUT		(800)  //used to control the first time goto sleep, unit:ms

#define CONFIG_ATBM_PRODUCT_TEST		(1) //need  be 1 always
#define CONFIG_ATBM_PRODUCT_TEST_GOLDEN (0) // golden board  only

/* keep it off under normal conditions */
#define CONFIG_ATBM_PRODUCT_TEST_NO_UART	(0)//not use uart

#define CONFIG_USE_ATBM_REG_YIELD		ANDES_N25
#define NO_PS_MODE 0
#define RX_EVENT_GEN_AGG				1

#define LMAC_PHY_IS_BLE()				0
#define SIMU_TEST 0

#define PKT_SYNC_HEADER_ADAPT			0

#define PMP_HARDWARE_SUPPORT			1
#define PMP_TEST_FLASH					0

#define MODEL_MATCH_ENABLE				0

#define ENABLE_CPU_MONITOR				1

#define OPTIMIZE_SLEEP_SEGMENT_TIME		1
#define DEBUG_SLEEP_SEGMENT_TIME		0

#define MAC_SET_DEFAULT_VALUE			0

#define DRIVER_NEW_FEATURE_TEST			0

#define OPTIMIZE_POWER_TIME_BUG			1

#define OPTIMIZE_RTC_SYNC_TIME			1

#if AMAZON_PRJ
#define LIMIT_POWER_CONTROL				1//Amazon
#else
#define LIMIT_POWER_CONTROL				0//Amazon
#endif

//CPU2 config
//CPU2_CUSTOM_MODE or BLE_HOST_MODE
// if BLE_HOST_MODE==1 CPU2 will run in ble , CPU1 ble host will run
// if BLE_HOST_MODE==0 CPU2_ENABLE=1,CPU2 will run free; CPU1 ble host not run
#define CPU2_ENABLE 	MBEDTLS_CPU2||BLE_HOST_MODE

#define BLE_WiFi_COEXIST_MODE				0 //BLE wifi 是否在同一个CPU 中控制
#define BLE_RF_CONTROL						0//是否需要在这个cpu中控制BLE rf
#define BLE_PTA_NEED_CTS					0//PTA 模式从wifi切换到蓝牙是否需要发生cts
#define BLE_CPU								0//当前CPU是否是BLE CPU

#define HW_RF_5G_20M_IMPROV_MODE		0//5G 模式下使用20_UL 代替20M,以获取更好的rf 性能
#define CHECK_DIVIDER_VALID				0
#define SET_CHANNEL_CHECK_DIVIDER_VALID 0// no tx claibration set channel divide valid

/****************************PDET macro start****************************/
#if ((0==ENABLE_5GHZ)||(0==ENABLE_EFUSE))
#define TX_DELTA_GAIN_CAL_BY_PDET (0) //Only used for 5G band. Disable PDET when without 5G.
#else
#define TX_DELTA_GAIN_CAL_BY_PDET (1) //1: calibrate tx power delta gain by PDET in fw;
#endif
#define ATE_TX_FRAME_LEN 2064*4 //Tx packet length will be used while caculating delta gain by PDET
#define ATE_TX_IFS_TIME 2286*4
#define PDET_DELTA_GAIN_CAL_ALL_CH (1) //1: 48 channels in 5G band; 0: 10 channels;
#if (TX_DELTA_GAIN_CAL_BY_PDET) && ((!ENABLE_5GHZ)||(!ENABLE_EFUSE))
#pragma message(PRINT_MACRO(ENABLE_5GHZ))
#pragma message(PRINT_MACRO(ENABLE_EFUSE))
#error "ENABLE_5GHZ and ENABLE_EFUSE must be 1 when TX_DELTA_GAIN_CAL_BY_PDET is 1!"
#endif

#define WIFI_CPU_CORE_ID	1//this is ro register in hardware
#define AP_CPU_CORE_ID		0//this is ro register in hardware

#if ENABLE_MINIAP == 0
// no support ap
#undef WSM_MAX_NUM_LNK_AP
#define WSM_MAX_NUM_LNK_AP	1
#endif

#define LMAC_RATE_CONTROL	(!WIFI6_RATE_CONTROL_HMAC)
#define DEBUG_LMAC_RATE		0
#define LMAC_BW_CONTROL		0

#if (CONFIG_DOUBLE_IP_MODE == 1)
#ifndef CONFIG_DOUBLE_IP
#define CONFIG_DOUBLE_IP	1 //two ip addr for anker
#endif
#endif

//是否支持cmw500 信令测试
#define TEST_ON_FIXED_RATE_CMW500	1

#define ULTRA_LOWPOWER_SUPPORT		0

#define NVR_IPC_SUPPORT				0

#define CHECK_STRUCT_SIZE_EQ(A,B) typedef char check_size_eq[(sizeof(A)==sizeof(B)?1:-1)]

#endif //CFG_CW1250_C12_FPGA_H
