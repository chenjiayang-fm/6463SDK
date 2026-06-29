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
* \brief Internal header file for Host Interface
*/
/*
***************************************************************************
* Copyright (c) 2007 altobeam Ltd
* Copyright altobeam, 2009 锟�?All rights reserved.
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

#ifndef _HIF_SDIO_H
#define _HIF_SDIO_H

#include "hi_api.h"
#include "wifi_api.h"

/* Registers corresponding to RX(Input) HW queue------------------*/
#define HIF_INPUP_CHAN_POINTER_BASE     (HIF_BASE_ADDRESS+0x00)

#ifdef SDIO_INPUT_64
#define HIF_INP_NUM_DESCS       64 //this is define in hw HIF must == 64
#else //SDIO_INPUT_64
#define HIF_INP_NUM_DESCS       32 //this is define in hw HIF must == 32
#endif //SDIO_INPUT_64

#if SDIO_INPUT_64
#define HIF_SDIO_INPUT_OFFSET(_desc)     (4*(_desc))
#else
#define HIF_SDIO_INPUT_OFFSET(_desc)     (8*(_desc))
#endif

#define HIF_INP_NUM_DESCS_BIG         (CFG_HI_NUM_REQS_BIG)
#define HIF_INP_NUM_DESCS_SMALL       (HIF_INP_NUM_DESCS-CFG_HI_NUM_REQS_BIG)

/* Registers corresponding to TX(Output) HW queue------------------*/
#define HIF_OUTPUT_CHAN_POINTER_BASE    (HIF_BASE_ADDRESS+0x100) /* as defined in reg_map_2.doc */

#define HIF_OUTP_NUM_DESCS          4

/* Interrupt Control Registers ------------------------------------------*/
#define HIF_INTERNAL_INT_ENABLE          (HIF_BASE_ADDRESS+0x120)//ab00120
#define HIF_INTERNAL_INT_RAWSTATUS       (HIF_BASE_ADDRESS+0x124)
#define HIF_INTERNAL_INT_CLEAR           (HIF_BASE_ADDRESS+0x128)

/* Priority Output Reporting Registers ----------------------------*/
#define HIF_PRIORITY_OUTPUT_A           (HIF_BASE_ADDRESS+0x12C)
#define HIF_PRIORITY_OUTPUT_B           (HIF_BASE_ADDRESS+0x130)

/* Host-side config register, introduced from 8601 */
#define HIF_CONFIG_REG                  (HIF_BASE_ADDRESS+0x134)
/* NOTE: this register is visible to Host also--as a HIF register (Configuration Register) */

/* Host-side control register, introduced from 8601 */
#define HIF_CONTROL_REG                    (HIF_BASE_ADDRESS+0x138)

/* General Purpose Register---------------------------------------*/
#define HIF_GENERAL_PURPOSE_REG        (HIF_BASE_ADDRESS+0x13C)  /* (1 = cpu sleep enabled, 0 = cpu sleep disabled) */

/* HIF Operational Mode Register------------------------------------------*/
#define HIF_MODE                        (HIF_BASE_ADDRESS+0x140)

/* SDIO mode CCCR register */
#define HIF_CCCR                        (HIF_BASE_ADDRESS+0x144)

/* SDIO mode Function-1 block size */
#define HIF_FN1_BLOCK_SIZE              (HIF_BASE_ADDRESS+0x148)

/* Host IRQ register, introduced from 8601 */
#define HIF_HOST_IRQ                    (HIF_BASE_ADDRESS+0x14C)

#define HIF_LONG_CHANNEL_NUM                   	  (HIF_BASE_ADDRESS+0x150)
#define HIF_CHANNEL_LENGHT                		  (HIF_BASE_ADDRESS+0x154)
#define HIF_WRITE_CHANNEL_FLAG                    (HIF_BASE_ADDRESS+0x15C)

#if CIPHER_HIF_COMBINED
#define SDIO_MSG_TO_HI_MSG(x)	((HI_MSG_HDR *)((u8 *)(x) + sizeof(ENC_MSG_HEADER) + 8))
#define HI_MSG_TO_SDIO_MSG(x)	((HI_SDIO_MSG_HDR *)((u8 *)(x) - sizeof(ENC_MSG_HEADER) - 8))
#define SDIO_MSGLEN_TO_HI_MSGLEN(x) BUS_MSGLEN_TO_HI_MSGLEN(x)
#else
#if FULLMASK_SDIO
#define SDIO_MSG_TO_HI_MSG(x)	((HI_MSG_HDR *)((u8 *)(x) + 4+WSM_TX_LEN_SIZE))
#define HI_MSG_TO_SDIO_MSG(x)	((HI_SDIO_MSG_HDR *)((u8 *)(x) - 4-WSM_TX_LEN_SIZE))
#else

#define SDIO_MSG_TO_HI_MSG(x)	((HI_MSG_HDR *)((u8 *)(x)+WSM_TX_LEN_SIZE))
#define HI_MSG_TO_SDIO_MSG(x)	((HI_SDIO_MSG_HDR *)((u8 *)(x)-WSM_TX_LEN_SIZE))
#endif
#endif

typedef void (*HI_MSG_HANDLER)(HI_MSG_HDR *pMsg);

#define RATE_INDEX_N_65M          21
#define LMAC_TX_F_TWO_BYTE_OFFSET         (1<<7)

#define HOST_RMMOD_EVENT_ID 10
#define HOST_INSMOD_EVENT_ID 11

#define HOST_TYPE_SPIPLUS             1
#define HOST_TYPE_SDIO                2

#define HIF_CONFIG_REG                     (HIF_BASE_ADDRESS+0x134)
#define HIF_CONTROL_REG                    (HIF_BASE_ADDRESS+0x138)
#define HIF_CONTROL_WLAN_WUP               (1<<12) /* (1 = wlan wake up, 0 = wlan sleep) */

/* Interrupt Control Registers ------------------------------------------*/
#define HIF_INTERNAL_INT_ENABLE          (HIF_BASE_ADDRESS+0x120)//ab00120
#define HIF_INTERNAL_INT_RAWSTATUS       (HIF_BASE_ADDRESS+0x124)
#define HIF_INTERNAL_INT_CLEAR           (HIF_BASE_ADDRESS+0x128)

#define HIF_INT_WARN_READ_SMC   (1<<14)
#define HIF_INT_WARN_WRITE_SMC   (1<<13)

#define HIF_INT_ERR9_HOST_SEND_DATA_NO_SHORT_BUF   (1<<12)
#define HIF_INT_ERR8_HOST_SEND_DATA_NO_LONG_BUF   (1<<11)
#define HIF_INT_ERR7_HOST_MISSES_CRC_ERR_SDIO     (1<<10)
#define HIF_INT_ERR6_RX_NO_DESC      (1<<9)
#define HIF_INT_ERR5_RX_LARGER       (1<<8)
#define HIF_INT_ERR4_RX_OVERRUN      (1<<7)
#define HIF_INT_ERR3_TX_NO_DESC      (1<<6)
#define HIF_INT_ERR2_TX_SMALLER      (1<<5)
#define HIF_INT_ERR1_TX_UNDERRUN     (1<<4)
#define HIF_INT_ERR0__SPI_CSN_FRAMING__SDIO_BUFFER_NUM_MISMATCH     (1<<3)
#define HIF_INT_INP_MSG_CMPL        (1<<2)
#define HIF_INT_OUTP_MSG_CMPL       (1<<1)
#define HIF_INT_PRIO_OUTP_MSG_CMPL  (1<<0)

#ifdef HIF_INT_ERR_ALL
#undef HIF_INT_ERR_ALL
#endif
#define HIF_INT_ERR_ALL     (HIF_INT_ERR0__SPI_CSN_FRAMING__SDIO_BUFFER_NUM_MISMATCH |HIF_INT_ERR1_TX_UNDERRUN | HIF_INT_ERR2_TX_SMALLER | HIF_INT_ERR3_TX_NO_DESC | \
                            HIF_INT_ERR4_RX_OVERRUN | HIF_INT_ERR5_RX_LARGER | HIF_INT_ERR6_RX_NO_DESC | HIF_INT_ERR7_HOST_MISSES_CRC_ERR_SDIO )

#define HIF_INT_CAUSES  (HIF_INT_INP_MSG_CMPL | HIF_INT_OUTP_MSG_CMPL | \
                    HIF_INT_PRIO_OUTP_MSG_CMPL | HIF_INT_ERR_ALL |HIF_INT_WARN_READ_SMC |HIF_INT_WARN_READ_SMC)

#define HIF_OFFSET_A(_desc)     		(8*(_desc))
#define HIF_OFFSET_B(_desc)             (8*(_desc) + 4)

#define HIF_DESC_LEN_SHIFT       1
#define HIF_DESC_LEN_MASK        0x0000FFFE
#define HIF_DESC_BUSY_BIT        0x00000001

#define HIF_MAKE_DESC_B(_cnt)       ( ( ((uint32)(_cnt))<<HIF_DESC_LEN_SHIFT) & HIF_DESC_LEN_MASK  ) | HIF_DESC_BUSY_BIT 

#define HIF_CONFIG_DIRECT_MODE          (1<<10)   /* (1=direct access mode, 0 = queue mode) */

#define SYS_EVENT_UNUSED_002        0x00004000  /* 14 */ /* -Spare                      */
#define SYS_EVENT_UNUSED_001        0x00000800  /* 10 */ /* - Spare                                       */

#define SYS_EVENT_HI_OUT_CMPL_SDIO 		SYS_EVENT_UNUSED_002
#define SYS_EVENT_HI_INP_READY_SDIO 	SYS_EVENT_UNUSED_001

#define SYS_PWR_EVENT_HI_OUTSTANDING_SDIO    0x00000400

#define SDIO_SOFT_RESET_REG         0xab0016c

#define PLAT_ERROR_CODE_6          0x6

#define SYS_MAX_INP_MSG_SIZE        1632    /* Max Size of Input Buffers */

#define EMBED_LINK_ID_IN_MSG(MsgId,LnkId)   ((LnkId<<6)|MsgId )

#define SM_PTR_TO_PAS_ADDR(x)       ((uint32)(x)&(~PAS_SHARED_MEMORY))    /* SM always on a  boundary to allow this */
#define SM_PTR_TO_OFFSET(x)         ((uint32)(x) & (~PAS_SHARED_MEMORY))    /* SM always on a  boundary to allow this */

extern void lmac_Break_1(const char * Filename, unsigned e, uint32 R2);
#define LMAC_BREAK_1(__errcode, _d)        lmac_Break_1(__func__,__errcode, _d)

#if ANDES_N9
#define ASSERT(_b, __errcode)      { if (!(_b)){u32 reg =0;  __asm__ volatile ("mfsr %0, $IPC"	:"=r"(reg)); DBG_Printf("<ASSERT>:%s %d,IPC=%x\n",__func__,__LINE__,reg);LMAC_BREAK_1(__errcode,__LINE__); } }
#else//ANDES_N9
#define ASSERT(_b, __errcode)      { if (!(_b)){u32 reg =0;  __asm__ volatile ("mv %0, ra"	:"=r"(reg)); DBG_Printf("<ASSERT>:%s %d,IPC=%x\n",__func__,__LINE__,reg);LMAC_BREAK_1(__errcode,__LINE__); } }
#endif//ANDES_N9

extern void lmac_Break(const char * Filename, unsigned ErrCode);

/****Definition of a Channel********/
typedef struct HI_CHAN
{
    unsigned        Prog;
    unsigned        Cmpl;
    unsigned        DescMask;
    uint32          DescBase;
	//int32			CounterOfUnusedBuf; // counter of unused buffer
}HI_CHAN;

typedef struct HIF_LOCAL_S
{
    int             HostType;
    unsigned        Outstanding;
	HI_SDIO_MSG_HDR *	InpItems[HIF_INP_NUM_DESCS];   /* I/P  S/W queue that the driver provides. */
	uint32			InpItemGet; 		/* the initial index */
	uint16			InpBufSize;
	uint16			reserved;
	uint32			InpUploadTxCnfId;

	uint32			InpMsgIndex; // sign register Get index

    /*  The no. of elements in OutItems[] is MORE THAN the number of DESCs in the O/P channel.
          Hence,  the counters 'Put, Prog, Cmpl, Get' are needed for accessing the queue.
    */
    HI_MSG_HDR *    OutItems[CFG_HI_MAX_OUT_ITEMS];   /* O/P  S/W queue that the driver provides. */
	uint32    		OutItemsNum[CFG_HI_MAX_OUT_ITEMS]; 
	uint32          OutPutChanId;    /* the initial index */
	uint32          OutGetChanId;    /* the initial index */
    uint32          OutItemPut;    /* the next empty place in OutItems[] */
    uint32          OutItemGet;    /* the initial index */
	
    HI_CHAN         InpChan; /* Input Channel */
    HI_CHAN         OutChan; /* Output Channel */

    uint32          IntErrSources;	
	uint8           bNotNeedTxcnfEvent;
	uint8           bHostBAParamSync;
	uint8           reserved2[2];
}HIF_LOCAL;

struct HI_SDIO_NetPattern_Info
{
	HI_SDIO_NETPATTERN_REQ net_pattern;
	int is_used;
};

struct HI_SDIO_Keepalive_Info
{
	struct system_timer *timer;
	u32 period;
	s32 socket;
	char text[64];
	u32 addr;
	u16 port;
	u8 lose_conn;
	u8 is_used;
	u8 is_created;
	u8 is_tcp;
	u8 start_enable;
	u8 reserved[1];
};

/***********************************************************************/
/***                        Public Functions                         ***/
/***********************************************************************/


#define WAKEUP_WIFI_GPIO_ID 				29			//input,  for example anker GPIO19
#define WAKEUP_HOST_GPIO_ID 				30			//output 用于唤醒host, for example anker GPIO20
//#define SDIOINIT_INDICATE_GPIO_ID 			GPIO12			//output 用于表示host需要对lmac 进行初始化

#define SDIO_TIMEOUT_US						(50*1000)//100ms	

#define WAKEUP_LOW_LEVEL                    0				//config wakeup level

#define FORCE_STARTUP_INDICATION            1				//config startup after poweron, for example anker configure 1

#define CLEAR_WIFI_CFG_WITH_RTC             0				//config clear wifi config support with rtc close, for example anker configure 1

#define DUAL_UART_CMD_SUPPORT_WITH_TMO      0				//used for dual uart mode. when cmd uart timeout, 6441 go sleep 

struct HI_SDIO_LINUX_CFG{
	u8				sdioInitstatus;/*sdio initial func have been call*/
	bool			b_hostwakeup;
	bool			b_BTwakeup;
	bool			b_needInitSdio;
	u8				lastgpioVal;
	u8				lastgpioValCnt;
	u8				force;
	u32				wakeupCnt;
	struct HI_SDIO_TCP_FILTER_REQ tcp_filter;
};

enum{
	SDIO_INIT_WAIT,
	SDIO_INIT_START,
	SDIO_INIT_DONE,
	SDIO_INIT_RMMOD,
};

int Wakeup_Gpio_Data_Get(void);

bool HOST_SDIO_can_sleep();
bool HOST_SDIO_can_wakeup_host();

void HiSdio_Soft_Reset(void);
void HiSdio_ProgOutput(HI_MSG_HDR *pMsg);
void HiSdio_ProgramOutput(void);
void HiSdio_ProgInput(HI_MSG_HDR * pMsg);
void HiSdio_ProgramInput(HI_SDIO_MSG_HDR *pBuf);
void HiSdio_SetPowerBusyEvent(void);
void HiSdio_ClearPowerBusyEvent(void);
void HiSdio_Show();
void HiSdio_InpChan_Check();
void HiSdio_Rx2SdioCntDec();
void HiSdio_Rx2SdioInputCntInc();
void HiSdio_Rx2SdioOutputCntInc();
u32 *HiSdio_Get_HiInpBuffer(int id);
void HiSdioInputChanInc();
void HiSdioInputChanCntInit();
void HiSDIO_Set_Etf_RX_No_drop_Enable(bool enable);

void HIF_sdioInit(void);

void HiSDIOMsg_Init();
void HiSDIOMsg_Receive(HI_MSG_HDR *pMsg);
void HiSDIOMsg_Release(HI_MSG_HDR * pMsg);

void HI_SDIO_RESUME();
void HI_SDIO_SUSPEND();
void HI_SDIO_Notify_WakeUp(void);
bool HI_SDIO_Host_In_Rmmod(void);
void HI_SDIO_StartUp_Indication(void);

void HI_WakeupBT_Process(bool gpio_value, u8 excepted_status, bool go_sleep);

#endif /* Sentry */
