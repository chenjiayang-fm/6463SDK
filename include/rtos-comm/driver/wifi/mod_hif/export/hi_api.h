/* -*-H-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup HIF
*
* \brief Host Interface API
* This module provides the definitions of common host/device message interface,
* it is shared by both the host driver and the firmware.
*/
/*
***************************************************************************
* Copyright (c) 2007 altobeam Ltd
* Copyright altobeam, 2009 All rights reserved.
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
* 25/06/2009 - WBF00003856 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003856
****************************************************************************/

#ifndef HI_API_H
#define HI_API_H

#include "stddefs.h"
#include "enc.h"

/*--------------------------------------------------------------------------*
 * Includes								 *
 *--------------------------------------------------------------------------*/

/*Use your own platform's stddefs.h or from mod_global*/
/*#include "stddefs.h"*/

/*--------------------------------------------------------------------------*
 * Define								   *
 *--------------------------------------------------------------------------*/

#define HI_API_VER		  0x0400	/* This should be ORed with FW API version */
#define HI_API_VER_MASK	     0xFF00	/* Mask for HI Api Ver */
typedef struct HI_MSG_HDR_S {
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	/* Payload is followed */
} HI_MSG_HDR;

extern bool HOST_SDIO_INIT_DONE();
#if FULLMASK_SDIO	
typedef struct HI_SDIO_MSG_HDR_S {
	/*
	一共8bit用于表示sdio 聚合的个数
	*/
	uint16 TotalLen;
	uint16 Mark;
	uint16 Flag;
	uint16 Checksum;
	ENC_MSG_HEADER EncHdr;
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	/* Payload is followed */
} HI_SDIO_MSG_HDR;
#else //FULLMASK_SDIO
#define HI_SDIO_MSG_HDR HI_MSG_HDR
#endif 

/*phy word0 flags*/
#define HW_INSERT_DUMMY			BIT(15)
#define USB_TO_HOST_AFTER_ENC	BIT(16)
#define SDIO_TO_HOST_AFTER_ENC	BIT(17)

#if USE_HI_USB
typedef struct HI_USB_TX_MSG_HDR_S {
	/*
	一共32bit， 其中bit0到bit5为将要写入的通道号， bit6为长短包标志。
	Bit7 到bit15 not use
	Bit31:bit16 : 16'hE569 用于检查通道号是否正确。
	*/
#define USB_HW_CH_NUM_MASK 0x1f
	union {
		struct {
			uint16 TotalLen;
			uint16 Mark;
			uint16 Flag;
			uint16 Checksum;
			ENC_MSG_HEADER EncHdr;
		}lmc;
		struct {	
			uint32 UsbHwFlag;
			uint16 MsgLen;
		    uint16 MsgId;
			uint16 TotalLen;
			uint16 Flag;
		}hmc;
	}u;
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	/* Payload is followed */
} HI_USB_TX_MSG_HDR;
	
typedef struct HI_USB_MSG_HDR_S {
	uint16 TotalLen;
	uint16 Mark;
	uint16 Flag;
	uint16 Checksum;
	ENC_MSG_HEADER EncHdr;
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	/* Payload is followed */
} HI_USB_MSG_HDR;
#endif //#if USE_HI_USB

typedef struct HI_MSG_INP_TAB_S {
	uint32 MsgAddr;		/* length in bytes from MsgLen to end of payload */
	uint32 MsgLen;
} HI_MSG_INP_TAB;


#define HI_STATUS_SUCCESS	   0
#define HI_STATUS_INVALID_DATA      1


#define HI_MAX_MSG_SIZE	     5000	/* (8192-4) */

/*default use wifi rate control*/
#define WIFI6_RATE_CONTROL_ON 1
#define SIMU_LMAC_CHECK_VER 0x55
typedef enum{
	RATE_B = 0,
	RATE_G,
	RATE_HT,
	RATE_HE,
	RATE_HE_ER,	
	RATE_VHT,
	RATE_UNKNOWN
}RATE_MODE_TYPE;
    
#define RATE_MODE_SET_FLAG 0x08  //bit3
#define RATE_MODE_MASK     0x07   //bit[2:0]

/* Message bases */
#define HI_REQ_BASE		 	0x0000
#define HI_ATCMD_BASE		0x1000
#define HI_CNF_BASE		 	0x0400
#define HI_IND_BASE		 	0x0800
#define HI_GET_MSG_ID(_id)	 		 ((_id) &HI_MSG_ID_MASK)
#define HI_GET_WSM_ID(_id)	 		 ((_id) &WSM_MSG_ID_MASK)

#define HI_GET_MSG_SEQ(_id)	 		 ((_id) >> 13)
#define HI_PUT_MSG_SEQ(_id, _seq)    ((_id) | (uint16)((_seq) << 13))
#define HI_MSG_ID_MASK	     0x1FFF
#define HI_MSG_SEQ_RANGE	 0x0007


#define HI_EXCEPTION_IND_ID	 (HI_IND_BASE+0x00)	/* HI exception id */
#define HI_STARTUP_IND_ID	   (HI_IND_BASE+0x01)	/* HI config (1st)id */
#define HI_TRACE_IND_ID	     (HI_IND_BASE+0x02)	/* HI trace id */
#define HI_GENERIC_IND_ID	   (HI_IND_BASE+0x03)	/* HI gereric indication id */

#define HI_APPL_IND_ID_MIN	  (HI_IND_BASE+0x04)



/* Message IDs */
#define HI_MEM_READ_REQ_ID	  (HI_REQ_BASE+0x00)
#define HI_MEM_READ_CNF_ID	  (HI_CNF_BASE | HI_MEM_READ_REQ_ID)
#define HI_MEM_WRITE_REQ_ID	 (HI_REQ_BASE+0x01)
#define HI_MEM_WRITE_CNF_ID	 (HI_CNF_BASE | HI_MEM_WRITE_REQ_ID)

/* Use projects are using different names for this*/
#define HI_READ_MEM_REQ_ID		    HI_MEM_READ_REQ_ID
#define HI_READ_MEM_CNF_ID		    HI_MEM_READ_CNF_ID
#define HI_WRITE_MEM_REQ_ID		    HI_MEM_WRITE_REQ_ID
#define HI_WRITE_MEM_CNF_ID		    HI_MEM_WRITE_CNF_ID

/* Application reset target*/
#define HI_RESET_REQ_ID			(HI_REQ_BASE+0x02)
#define HI_RESET_CNF_ID	    	(HI_CNF_BASE | HI_RESET_REQ_ID)

/* Application tx */
#define HI_START_TX_REQ_ID	  (HI_REQ_BASE+0x03)
#define HI_START_TX_CNF_ID	  (HI_CNF_BASE | HI_START_TX_REQ_ID)
#define HI_STOP_TX_REQ_ID	  (HI_REQ_BASE+0x04)
#define HI_STOP_TX_CNF_ID	  (HI_CNF_BASE | HI_STOP_TX_REQ_ID)
#define HI_CHECK_TX_REQ_ID	  (HI_REQ_BASE+0x08)
#define HI_CHECK_TX_CNF_ID	  (HI_CNF_BASE | HI_CHECK_TX_REQ_ID)


/* Application Rx */
#define HI_START_RX_REQ_ID	  (HI_REQ_BASE+0x05)
#define HI_START_RX_CNF_ID	  (HI_CNF_BASE | HI_START_RX_REQ_ID)
#define HI_STOP_RX_REQ_ID	  (HI_REQ_BASE+0x06)
#define HI_STOP_RX_CNF_ID	  (HI_CNF_BASE | HI_STOP_RX_REQ_ID)

#define HI_SET_CHANNEL_REQ_ID	  (HI_REQ_BASE+0x07)
#define HI_SET_CHANNEL_ID	  (HI_CNF_BASE | HI_SET_CHANNEL_REQ_ID)

/* Use projects are using different names for this*/
#define HI_READ_MEM_REQ_ID		    HI_MEM_READ_REQ_ID
#define HI_READ_MEM_CNF_ID		    HI_MEM_READ_CNF_ID
#define HI_WRITE_MEM_REQ_ID		    HI_MEM_WRITE_REQ_ID
#define HI_WRITE_MEM_CNF_ID		    HI_MEM_WRITE_CNF_ID

#define HI_CONFIG_REQ_ID	    (HI_REQ_BASE+0x02)
#define HI_CONFIG_CNF_ID	    (HI_CNF_BASE | HI_CONFIG_REQ_ID)
#define HI_GENERIC_REQ_ID	   (HI_REQ_BASE+0x03)
#define HI_GENERIC_CNF_ID	   (HI_CNF_BASE | HI_GENERIC_REQ_ID)




/* Temporary messsage ID */
#define HI_SOFT_BOOT_REQ_ID	 0x03FF


#define WSM_CNF_BASE                      0x0400
#define WSM_TX_REQ_ID                     0x0404
#define WSM_GIVE_BUFFER_REQ_ID            0x0422
#define WSM_LEGACY_MULTI_TX_CNF_ID        0x043e
#define WSM_RATE_MULTI_TX_CNF_ID          0x043F

#define WSM_IND_BASE 					   0x0800
#define WSM_STARTUP_IND_ID 					0x0801
#define WSM_RECEIVE_INDICATION_ID           0x0804
#define WSM_EVENT_INDICATION_ID             0x0805
#define WSM_SCAN_COMPLETE_IND_ID 			0x0806
#define WSM_SWITCH_CHANNLE_IND_ID           0x080A
#define WSM_SET_PM_MODE_CMPL_IND_ID          0x0809
#define WSM_FIND_CMPL_IND_ID                 0x080B
#define WSM_SUSP_RESUME_TX_IND_ID            0x080C
#define WSM_DEBUG_IND_ID 					0x080E
#define WSM_DEBUG_PRINT_IND_ID				0x0810
#define WSM_MULTI_RECEIVE_INDICATION_ID		 0x0811


/* Generic Message Request Ids */
#define HI_GEN_REQ_TRACE_CONTROL_REQ_ID    0
#define HI_GEN_REQ_HI_LOOPBACK_TEST_REQ_ID 1
#define HI_GEN_REQ_HI_CLI_REQ_ID	   2
#define HI_GEN_REQ_CONTROL_REQ_ID	  3

/* Generic Message Design Verification Test Request Ids */
#define HI_GEN_REQ_HI_DVT_LOOPBACK_ID	100
#define HI_GEN_REQ_HI_DVT_PARAMETERS_ID      101
#define HI_GEN_REQ_HI_DVT_AIRPCAP_REQ_ID     102

#define HI_GEN_IND_HI_DVT_DATA_IND_ID	103

#define HI_CONFIG_MASK_DPD	  0x0001

typedef struct HI_CONFIG_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint8  NumBufsToUse;	/* Number of buffers to use.
                               N * NumBufsToUse = NumInpChBufs in Start-up indication
                            */
	uint8  OperationFlags;	/* FW config options */
	uint16 ConfigMask;	/* what config struct contained */
	uint32 ConfigData[1];	/* 1st 4 bytes of the config struct */
} HI_CONFIG_REQ;

typedef struct HI_CONFIG_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;		/* 0 means success */
} HI_CONFIG_CNF;

/* This is used for generic request that every firmware shall support */
typedef struct HI_GENERIC_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 RequestId;
	uint32 RequestData[1];
} HI_GENERIC_REQ;

typedef struct HI_GENERIC_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 RequestId;
	uint32 Result;		/* 0 means success */
	uint32 ConfirmationData[1];
} HI_GENERIC_CNF;

typedef struct HI_GENERIC_LOOPBACK_TEST_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 RequestId;
	uint32 Pad;
	uint32 RequestData[1];
} HI_GENERIC_LOOPBACK_TEST_REQ;

typedef struct HI_GEN_REQ_CONTROL_REQ_S {
	HI_GENERIC_REQ sHiGenericReq;
	uint32 Iterations;
	uint32 DataLength;
} HI_GEN_REQ_CONTROL_REQ;

#define HI_EXCEP_FILENAME_SIZE      32

/* Exception Indication message */
typedef struct HI_EXCEPTION_IND_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Reason;
	uint32 R0;
	uint32 R1;
	uint32 R2;
	uint32 R3;
	uint32 R4;
	uint32 R5;
	uint32 R6;
	uint32 R7;
	uint32 R8;
	uint32 R9;
	uint32 R10;
	uint32 R11;
	uint32 R12;
	uint32 SP;
	uint32 LR;
	uint32 PC;
	uint32 CPSR;
	uint32 SPSR;
	uint8 FileName[HI_EXCEP_FILENAME_SIZE];
} HI_EXCEPTION_IND;

/* Exception indication reason */
#define DBG_ASSERT	  0

#define HI_MAX_CONFIG_TABLES	4
#define HI_SW_LABEL_MAX	     128

#define FW_TYPE_ETF		 0
#define FW_TYPE_WFM		 1
#define FW_TYPE_WSM		 2
#define FW_TYPE_HI_TEST	     3
#define FW_TYPE_PLATFORM_TEST       4

/* Trace Indication message */
#define HI_TRACE_ASCII	      0x00	/* trace types */
#define HI_TRACE_OVERFLOW	   0x01
#define HI_TRACE_PRINTF	     0x02
#define HI_TRACE_BYTES	      0x03
#define HI_TRACE_WORDS	      0x04
#define HI_TRACE_DWORDS	     0x05
#define HI_TRACE_MACADDR	    0x06
#define HI_TRACE_STRING	     0x07

typedef struct HI_TRACE_RECORD_S {
	uint16 Length;		/* of the trace struct, 32-bit alligned */
	uint8 Type;		/* one of the above trace types */
	uint8 OffTail;
	uint32 TimeStamp;
	uint32 TraceData[1];	/* 1st 4 bytes of the trace data */
	/* rest of the trace data */
} HI_TRACE_RECORD;

typedef struct HI_TRACE_IND_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Flags;
	HI_TRACE_RECORD TraceRecords[1];	/* 1st record */
	/* other trace records */
} HI_TRACE_IND;

/* Startup Indication message */
typedef struct HI_STARTUP_IND_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint16 NumInpChBufs;
	uint16 SizeInpChBuf;
	uint16 HardwareId;
	uint16 HardwareSubId;
	uint16 InitStatus;
	uint16 FirmwareCap;
	uint16 FirmwareType;
	uint16 FirmwareApiVer;
	uint16 FirmwareBuildNumber;
	uint16 FirmwareVersion;
	uint8  FirmwareLabel[HI_SW_LABEL_MAX];
	uint32 Configuration[HI_MAX_CONFIG_TABLES];
	uint16 FirmwareCap2;
	uint16 Resv;
	uint32 ExFirmwareCap;
} HI_STARTUP_IND;
typedef struct HI_PM_STATUS_S {
	uint16 MsgLen;
	uint16 MsgId;
	int status;
} HI_PM_STATUS;

/* This is used for generic indication that every firmware shall support */
typedef struct HI_GENERIC_IND_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 IndicationId;
	uint32 IndicationData[1];
} HI_GENERIC_IND;

#define HI_RW_F_FIQ_PROTECT	 0x40
#define HI_RW_F_IRQ_PROTECT	 0x80
#define HI_RW_F_PROTECT_MASK	(HI_RW_F_FIQ_PROTECT|HI_RW_F_IRQ_PROTECT)

#define HI_MEM_BLK_DWORDS	   (1024/4)

typedef struct HI_MEM_READ_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Address;
	uint16 Length;
	uint16 Flags;
} HI_MEM_READ_REQ;

typedef struct HI_MEM_READ_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;
	uint32 Data[HI_MEM_BLK_DWORDS];
} HI_MEM_READ_CNF;

typedef struct HI_MEM_WRITE_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Address;
	uint16 Length;
	uint16 Flags;
	uint32 Data[HI_MEM_BLK_DWORDS];
} HI_MEM_WRITE_REQ;

typedef struct HI_MEM_WRITE_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;
} HI_MEM_WRITE_CNF;

typedef struct HI_RESET_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
} HI_RESET_REQ;

typedef struct HI_RESET_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;
} HI_RESET_CNF;


//tx struct
typedef struct HI_START_TX_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint8  Rate;
	uint8  Preamble_type;
	uint8  mode_11n;
	uint8  Tx_num;
} HI_START_TX_REQ;

typedef struct HI_START_TX_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;
} HI_START_TX_CNF;


typedef struct HI_STOP_TX_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
} HI_STOP_TX_REQ;

typedef struct HI_STOP_TX_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 total_tx_num;
	uint32 success_tx_num;
} HI_STOP_TX_CNF;

//////////////////////rx
typedef struct HI_START_RX_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint8  bCount;
} HI_START_RX_REQ;

typedef struct HI_START_RX_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;
} HI_START_RX_CNF;

typedef struct HI_STOP_RX_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
} HI_STOP_RX_REQ;

typedef struct HI_STOP_RX_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Right_Rx_Num;
	uint32 Rssi;
} HI_STOP_RX_CNF;

///////////////////////end rx


typedef struct HI_SET_CH_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Channel_Num;
} HI_SET_CH_REQ;

typedef struct HI_SET_CH_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Result;

} HI_SET_CH_CNF;

typedef struct HI_CHECK_TX_REQ_S {
	uint16 MsgLen;
	uint16 MsgId;
} HI_CHECK_TX_REQ;

typedef struct HI_CHECK_TX_CNF_S {
	uint16 MsgLen;
	uint16 MsgId;
	uint32 total_tx_num;
	uint32 success_tx_num;
} HI_CHECK_TX_CNF;
#if (LMC_SUPPORT_AMPDU_INFO_UP)
#define LMC_BA_PARAMS_IND			(HI_IND_BASE+0x20)
#define HI_BA_FLAGS__RX_ADDBA_RE		BIT(4)
#define HI_BA_FLAGS__RX_DELBA_RE		BIT(5)
#define HI_BA_FLAGS__RX_BAR			BIT(6)

typedef struct HI_BA_PARAMS_S
{
	uint16 MsgLen;
	uint16 MsgId;
	uint8   Flags;
	uint8   PeerId;
	uint8   WindSize;
	uint8   Tid;
	uint16	Ssn;
	uint16	Timeout;
}HI_BA_PARAMS;
#endif

/* some projects use different names*/
typedef HI_MEM_READ_REQ HI_READ_MEM_REQ;
typedef HI_MEM_READ_CNF HI_READ_MEM_CNF;
typedef HI_MEM_WRITE_REQ HI_WRITE_MEM_REQ;
typedef HI_MEM_WRITE_CNF HI_WRITE_MEM_CNF;

/* DPD Flags definitions */
#define HI_DPD_PHY_F__FIRST_ELEMENT    (1 << 0)
#define HI_DPD_PHY_F__INTERIM_ELEMENT  (1 << 1)
#define HI_DPD_PHY_F__LAST_ELEMENT     (1 << 2)
#define HI_DPD_IMAGE_IS_PATH_ONLY      (1 << 3)

typedef struct HI_DPD_CONFIG_S {
	uint16 Length;		/* length in bytes of the DPD struct */
	uint16 Version;		/* version of the DPD record */
	uint8 MacAddress[6];	/* MAC address of the device */
	uint16 Flags;		/* record options */
	uint32 SddData[1];	/* 1st 4 bytes of the Static & Dynamic Data */
} HI_DPD_CONFIG;

/* This serves as a prototype of any application layer defined mult-request message */
typedef struct HI_DUMMY_REQ_S {
	uint16  MsgLen;
	uint16  MsgId;
	uint32 DummyData[1];
} HI_DUMMY_REQ;

typedef struct HI_MULTI_REQ_END_S {
	uint16 MsgLen;
	uint16 MsgId;
} HI_MULTI_REQ_END;

typedef struct HI_DUMMY_IND_S {
	uint16  MsgLen;
	uint16  MsgId;
	uint32 DummyData[1];
} HI_DUMMY_IND;

typedef struct HI_SEND_CHTYPE_ACTION_S {
	uint16  MsgLen;
	uint16  MsgId;
	uint32  Status;
}HI_SEND_CHTYPE_ACTION_IND;
#define HI_SEND_CHTYPE_ACTION_IND_ID	 (HI_IND_BASE+0x25)
#if CIPHER_HIF_COMBINED
#if (USE_HI_SDIO)
typedef HI_SDIO_MSG_HDR HI_BUS_MSG_HDR;
#elif (USE_HI_USB)
typedef HI_USB_MSG_HDR HI_BUS_MSG_HDR;
#else
typedef struct HI_BUS_MSG_HDR_S {
	uint16 TotalLen;
	uint16 Mark;
	uint16 Flag;
	uint16 Checksum;
	ENC_MSG_HEADER EncHdr;
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	/* Payload is followed */
}HI_BUS_MSG_HDR;
#endif
#define BUS_MSG_TO_HI_MSG(x)	((HI_MSG_HDR *)((u8 *)(x) + sizeof(ENC_MSG_HEADER) + 8))
#define HI_MSG_TO_BUS_MSG(x)	((HI_BUS_MSG_HDR *)((u8 *)(x) - sizeof(ENC_MSG_HEADER) - 8))
#define BUS_MSGLEN_TO_HI_MSGLEN(x) (x - sizeof(ENC_MSG_HEADER) - 8)
#define HI_MSGLEN_TO_BUS_MSGLEN(x) (x + sizeof(ENC_MSG_HEADER) + 8)
#endif
#endif				/* HI_API_H */
