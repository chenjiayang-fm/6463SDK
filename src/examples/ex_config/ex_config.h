/*
此文件内容严禁修改！！！
*/
#include "hal.h"
#include "hi_api.h"
#include "sysconfig.h"
#include "reloc_defs.h"

#ifndef __EX_CONFIG_H_
#define __EX_CONFIG_H_

#define LMC_INP_MSG_SIZE            512
#define LMC_INP_RX_MSG_SIZE         1632

#define CONVERT_BYTE_SIZE_TO_WORD_SIZE(x)   (((x)+3)/4)

typedef union EX_STRUCT1_S{
	volatile uint32 val;
}__packed EX_STRUCT1;

typedef union EX_STRUCT2_S{
	volatile uint32 val;
} EX_STRUCT2;

typedef union EX_STRUCT3_S{
	volatile uint32 val;
}__packed EX_STRUCT3;

typedef union EX_STRUCT4_S{
	volatile uint32 val[2];
}__packed EX_STRUCT4;

typedef union EX_STRUCT5_S{
	volatile uint32 val;
}__packed EX_STRUCT5;

typedef struct EX_STRUCT6_S{
	volatile uint32 val;
}EX_STRUCT6;

typedef union EX_STRUCT7_S{
	volatile uint32 val;
}__packed EX_STRUCT7;

typedef union EX_STRUCT8_S{
	volatile uint32 val[2];
}__packed EX_STRUCT8;

typedef void* EX_STRUCT9;

typedef union EX_STRUCT10_S{
	uint32 val[2];
}EX_STRUCT10;

typedef struct EX_STRUCT_TMP_S{
	volatile EX_STRUCT1		Val1;
	volatile EX_STRUCT2		Val2;
	volatile EX_STRUCT3		Val3;
	volatile EX_STRUCT4		Val4;
	volatile EX_STRUCT5		Val5;
	volatile EX_STRUCT6		Val6;
	volatile EX_STRUCT7		Val7;
	volatile EX_STRUCT8		Val8;
	volatile EX_STRUCT9		Val9;
#if DEBUG_DESCR_LOOP
	volatile EX_STRUCT10	Val10;
#endif
}EX_STRUCT_TMP;

struct STRUCT_TMP2_1_S
{
	uint32	*Val1;
	uint32	Val2;
	uint32	Val3;
	uint16	Val4;
	uint16	Val5;
	uint8	Val6;
	uint8	Val7;
	uint8	Val8;
	uint8	Val9;
	uint32	Val10;
	uint32	Val11;
	uint32	Val12;
	uint32	Val13;
	uint32	Val14;
	uint16	Val15;
	uint8	Val16;
	uint8	Val17;
	uint32	*Val18;
	uint16	Val19;
	uint16	Val20;
	uint16	Val21;
	uint8	Val22;
	uint8	Val23;
#if USE_EPTA || USE_CUT_EPTA
	uint16	Val24;
	uint32	Val25;
	uint32	Val26;
	uint32	Val27;
#endif
#if SUPPORT_BAB_HW_SETUP
	uint8	Val28;
	uint32	*Val29;
#endif
	uint32	*Val30;
	uint32	*Val31;
	uint32	*Val32;
	uint8	Val33;
	uint8	Val34;
	uint8	Val35;
	uint8	Val36;
#if DEBUG_CHECK
	uint32	Val37;
	uint32	Val38;
#endif
#if DEBUG_TX_QUEUESTAR
	uint32	Val39;
#endif
	uint16	Val40;
	uint8	Val41;
	uint8	Val42;
	uint8	Val43;
	uint8	Val44;
	uint8	Val45;
	uint8	Val46;
	uint8	Val47;
	uint8	Val48;
	uint8	Val49;
	uint8	Val50[1];
	uint32	*Val51;
};

struct STRUCT_TMP2_2_S
{
	uint32	*Val1;
	uint8	Val2;
	uint8	Val3;
	uint16	Val4;
	uint8	*Val5;
	uint8	*Val6;
	uint32	*Val7;
	uint8	Val8;
	uint8	Val9[1];
	uint8	Val10;
	uint8	Val11;
	uint8	Val12;
	uint8	Val13;
	void	*Val14;
};

struct STRUCT_TMP2_3_S
{
	uint32 *Val1;
	uint32 *Val2;
};

struct STRUCT_TMP2_4_S
{
	uint32	*Val1;
	uint32	*Val2;
	uint32	Val3;
	uint32	*Val4;
	void	*Val5;
};

typedef struct STRUCT_TMP2_S
{
	uint32	*Val1;
	uint32	*Val2;
	uint32	Val3;
#if 1//WIFI6_RATE_CONTROL_ON
	uint32	Val4;
	uint8	Val5;
#endif
	uint8	Val6;
	uint8	Val7;
	uint8	Val8;
	uint32	Val9;
	uint32	Val10;
	uint32	Val11;
#if IBSS_SUPPORT
	uint32	*Val12;
#endif //#if IBSS_SUPPORT
	uint8	Val13;
	uint8	Val14;
	uint8	Val15;
	uint8	Val16;
	struct STRUCT_TMP2_1_S	Val17;
#if USE_PRIVACY_HARDWARE
	struct STRUCT_TMP2_2_S	Val18;
#endif //#if USE_PRIVACY_HARDWARE
	struct STRUCT_TMP2_3_S	Val19;
	struct STRUCT_TMP2_3_S	Val20;
	uint16	Val21;
	uint16	Val22;
	uint32	Val23;
#if DEBUG_CHECK
	struct STRUCT_TMP2_4_S	Val24[1];
	struct STRUCT_TMP2_4_S	Val25[1];
#endif
}EX_STRUCT_TMP2;

/* SM_REGION_S */
extern uint32 g_RxFifo[SYS_RX_BUFFER_SIZE/4];

/* SM_VAR_S */
extern uint32 g_HiInpBufs[SYS_HOST_TX_LIMIT+SYS_HOST_TX_LIMIT_SDIO][CONVERT_BYTE_SIZE_TO_WORD_SIZE(SYS_MAX_INP_MSG_SIZE+8+28)];//8:sdio tx frame pointer last & next pointer;28:enc_header+8
extern uint32 g_HiIndBufs[CFG_HI_NUM_INDS][CONVERT_BYTE_SIZE_TO_WORD_SIZE(LMC_INP_MSG_SIZE)];// 4 * 384 = 1536 
extern uint32 g_HiIndRxBufs[CFG_HI_NUM_RX_INDS][CONVERT_BYTE_SIZE_TO_WORD_SIZE(LMC_INP_RX_MSG_SIZE)];

/* SM_REGION2_S */
extern EX_STRUCT_TMP g_SeqQueueTxDescriptor[TX_MAX_UMAC_ENTRIES+TX_MAX_LMAC_ENTRIES];

/* OTHERS */
extern EX_STRUCT_TMP2 g_TxDescriptorPool[TX_MAX_UMAC_ENTRIES];
extern HI_MSG_HDR *g_IndMsgs[CFG_HI_NUM_INDS];
extern HI_MSG_HDR *g_IndRxMsgs[CFG_HI_NUM_RX_INDS];
extern HI_MSG_HDR *g_HifInpItems[CFG_HI_NUM_REQS_BIG];

extern const uint8 g_host_tx_limit;
extern const uint8 g_host_tx_limit_sdio;
extern const uint8 g_msg_num_inds;
extern const uint8 g_msg_num_rx_inds;
extern const uint8 g_tx_max_umac_entries;
extern const uint8 g_tx_max_lmac_entries;
extern const uint8 g_rx_buff_size_4k;
extern const uint32 g_sm_rx_fifo_size;
extern const uint8 g_hif_input_num;
extern const uint32 g_max_rx_buf_len;

bool atbmwifi_use_sdio();

#endif //__EX_CONFIG_H_

