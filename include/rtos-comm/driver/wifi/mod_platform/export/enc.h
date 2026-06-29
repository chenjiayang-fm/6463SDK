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
* \brief Interface to the encryption/decryption subsystem
*/
/*
***************************************************************************
* Copyright (c) 2004      STMicroelectroincs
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
* 16/04/2009 - WBF00003856 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003856
****************************************************************************/

#ifndef ENC_H
#define ENC_H

#include "d0_defs.h"

/***********************************************************************/
/***                        Data Types and Constants                 ***/
/***********************************************************************/
#define ENC_COPY                0
#define ENC_WEP_ENCRYPT         1
#define ENC_TKIP_ENCRYPT        2
#define ENC_WEP_DECRYPT         3
#define ENC_TKIP_DECRYPT        4
#define ENC_CHALLENGE           5
#define ENC_AES_ENCRYPT         6
#define ENC_AES_DECRYPT         7
#define ENC_WAPI_ENCRYPT        8
#define ENC_WAPI_DECRYPT        9
#define ENC_CMAC		        10

#define ENC_OK                  0
#define ENC_FAILED              1
#define ENC_MIC_VERI			2

#define ENC_WEP_MIC_ERROR		3
#define ENC_WEP_CRC_ERROR		4
#define ENC_HASH_ST_ERROR		5
#define ENC_BIP_MIC_ERROR		6
#define ENC_BIP_CCMP_ERROR		7
#define ENC_CHKSUM_ERROR		8
#define ENC_CHKSUM_NOCHECK		9//not do hw checksum need software check it
#define ENC_KEY_NOT_FOUND		10


#define CHKSUM_ENABLE_TX				(BIT(0)|BIT(1))
#define CHKSUM_ENABLE_RX				(BIT(0))
 

#if CIPHER_HIF_COMBINED
//#define REG_HW_ENC_START			0x00000000
#define CIPHER_DECRYPT_FIFO_DEPTH		8
#define CIPHER_ENCRYPT_FIFO_DEPTH		8

#define CIPHER_BASE_ADDR				0xAD00000
#define CIPHER_ENCRYPT_FIFO_BASE_ADDR 	CIPHER_BASE_ADDR
#define CIPHER_DECRYPT_FIFO_BASE_ADDR 	(CRYPT_BASE_ADDR+0x4)
#define CIPHER_ENCRYPT_FIFO_RD_ADDR 	(CRYPT_BASE_ADDR+0x8)
#define CIPHER_DECRYPT_FIFO_RD_ADDR 	(CRYPT_BASE_ADDR+0xc)
#define CIPHER_HTABLE					(CRYPT_BASE_ADDR+0x10)
#define CIPHER_KTALBE 					(CRYPT_BASE_ADDR+0x14)
#define SECOND_INFADDR_0_31				(CRYPT_BASE_ADDR+0x18)
#define SECOND_INFADDR_32_47			(CRYPT_BASE_ADDR+0x1c)
#define CIPHER_STATUS_CLEAR				(CRYPT_BASE_ADDR+0x20)

#define CIPHER_WEP_KEYID				(CRYPT_BASE_ADDR+0x24)
#define IF_GROUP_KEYID					(CRYPT_BASE_ADDR+0x28)
#define IF_PAIRISE_KEYID				(CRYPT_BASE_ADDR+0x2c)
#define CIPHER_STATUS					(CRYPT_BASE_ADDR+0x40)
#define WEP_INIT_IV						(CRYPT_BASE_ADDR+0x48)
#define ENCRYPT_FIFO_CLEAR				BIT(0)
#define DECRYPT_FIFO_CLEAR				BIT(1)
#define CIPHER_FIFO_CLEAR_ADDR			(CRYPT_BASE_ADDR+0x50)
#define WEP_FOURCE_IV					BIT(31)
#define	AES_UCODE_ADDR					(CRYPT_BASE_ADDR+0x5c)
#define	AES_UCODE_FIFO					(CRYPT_BASE_ADDR+0x60)

#define CIPHER_CMD_ENCRYPT				BIT(0)
#define CIPHER_CMD_DECRYPT				BIT(1)
#define CIPHER_PROCESS_OPEN_FRAME		BIT(2)
#define CIPHER_PROCESS_DUMMY_FRAME		BIT(3)


#else
#define ENC_CMD_ENCRYPT				BIT(1)
#define ENC_CMD_DECRYPT				BIT(2)


//#define REG_HW_ENC_START			0x00000000

#define CIPHER_CTRL_REG			0x0ad00000
#define CIPHER_FRAME_ADDR		0x0ad00004
#define CIPHER_FRAME_LEN		0x0ad00008
#define CIPHER_WEP_KEYID		0x0ad0000c
#define CIPHER_HTABLE			0x0ad00010
#define CIPHER_KTALBE 			0x0ad00014
#define CIPHER_FINDKEY_ADDR		0x0ad00018

#define CIPHER_STATUS			0x0ad0001c

#define	AES_UCODE_ADDR			0x0ad0005c
#define	AES_UCODE_FIFO			0x0ad00060
#define WEP_INIT_IV				0x0ad00064
#define SECOND_INFADDR_0_31		0x0ad0006c
#define SECOND_INFADDR_32_47	0x0ad00070
#define CHKSUM_CTRL_REG 		0x0ad000a4

/*
80	KEYID_REG	 mult_data_keyid1	[31:24] RW	if1: multicast data frame keyid 8'b0
mult_data_keyid0	[23:16] RW	if0: multicast data frame keyid 8'b0
mult_mgmt_keyid1	[15:8]	RW	if1: multicast mangement frame keyid	8'b0
mult_mgmt_keyid0	[7:0]	RW	if0: multicast mangement frame keyid	8'b0
*/

#define IF_GROUP_KEYID			0x0ad00080
#define IF_PAIRISE_KEYID		0x0ad00084
#define WEP_FOURCE_IV					BIT(24)
#endif


//#define CIPHER_IF_ID			0x00000000
//#define	REG_HW_SUPPORT_11W			0x00000000
//#define	REG_HW_AUTH_ENC				0x00000000



#define CIPHER_CTRL_REG_START_40M		BIT(0)
#define CIPHER_CTRL_REG_11W_EN			(BIT(4)|BIT(5))
#define CIPHER_CTRL_REG_PROTECT_AUTH	(BIT(6)|BIT(7))
#define CIPHER_CTRL_REG_IFID_OFFSET		16
#define CIPHER_CTRL_REG_IFID				(BIT(CIPHER_CTRL_REG_IFID_OFFSET))

#define CIPHER_STATUS_INTR				BIT(0)
#define CIPHER_STATUS_TKIP_MIC_FAIL		BIT(1)
#define CIPHER_STATUS_WEP_CRC_FAIL		BIT(2)
#define CIPHER_STATUS_KEY_HASH_ST		0x78 //bit 3~ 6
#define CIPHER_STATUS_BIP_MIC_FAIL		BIT(7)
#define CIPHER_STATUS_CCMP_FAIL			BIT(8)
#define CIPHER_STATUS_CHKSUM_STATUS		BIT(13)
#define CIPHER_STATUS_CHKSUM_NO_ACTION		BIT(27)
#define CIPHER_STATUS_CHKSUM_ERR_STATUS		((BIT(28)-1)-(BIT(14)-1))/*bit14~bit27*/
#define CIPHER_STATUS_UCODE_ST			0x0f00	//bit 8~11


typedef struct ENC_AES_AAD_S
{
    uint16  HLEN;
    uint16  FrameCtl;
    D0_ADDR A1;
    D0_ADDR A2;
    D0_ADDR A3;
    uint16  SeqCtl;
    union
    {
        struct
        {
            D0_ADDR A4;
            uint16  Qos_Ctl;
        } A4_Present;
        struct
        {
            uint16  QoS_Ctl;
            uint16  Pad1;
            uint32  Pad2;
        } A4_Absent;
        struct
        {
            uint32 Pad1;
            uint32 Pad2;
        } A4_QoS_Absent;
    } u;
} ENC_AES_AAD; /* 32 octets */

#define ENC_BIP_BODY_BYTES_IN_AAD       12
typedef struct ENC_BIP_AAD_S
{
    uint16  FrameCtl;
    D0_ADDR A1;
    D0_ADDR A2;
    D0_ADDR A3;
    uint16	StartOfPayload[ENC_BIP_BODY_BYTES_IN_AAD/2]; /* helion works on 128 bit blocks input
                                   so copy the 1st 12 bytes for a contiguous block of 32 bytes */
} ENC_BIP_AAD;


/* WAPI definitions */
typedef struct ENC_WAPI_AAD_S
{
    uint16  FrameCtl;
    D0_ADDR A1;
    D0_ADDR A2;
    uint16  SeqCtl;    /* bits 15 - 4 forced to zero, bit 3 - 0 value */
    D0_ADDR A3;
    D0_ADDR A4;
    union
    {
        struct
        {    /* QoS present */
            uint16  QoS_Ctl;
            uint8   KeyIdx;
            uint8   reserved;
        } QoS_Present;
        struct
        {
            uint8   KeyIdx;           /* USKID, MSKID or STAKeyID */
            uint8   reserved;         /* = 0 */
            uint16  PDU_data_length;  /* MSB first */
        } QoS_Absent;
    } u1;  /* 32 octets */
// the following extra 16-byte AAD block is now constructed on the fly in enc.c
// in the case where QoS is present, using Size field in enc_request
#if 0
    union
    {
        struct
        {                              /* QoS present, length AAD is 48 bytes */
            uint16  PDU_data_length;   /* MSB first */
            uint16  Pad[7];
        } AAD_48b;
        struct
        {                              /* QoS absent, length AAD is 32 bytes */
            uint32  notUsedForAAD[4];
        } AAD_32b;
    } u2;
#endif
} ENC_WAPI_AAD; /* 32 or 48 octets */

typedef struct ENC_AES_Nonce
{
    /* Bit 127 */
    uint8   Flag;
    uint8   QoS_TC;
    D0_ADDR A2;
    struct {
        uint16    hw_0_1;
        uint16    hw_2_3;
        uint16    hw_4_5;
    } PN;
    uint16  DLEN; /* user as both the counter and DLEN AES core fixes
                     CTR counter to 0x1 so can be left as DLEN */
    /* Bit 0 */
} ENC_AES_Nonce; /* 16 octets */


/* Nonce flags encodings */
#define NONCE_PRIORITY_MASK		0x0F
#define NONCE_MGMT_FLAG			0x10
#define NONCE_RESERVED			0xE0

#define ENC_INTERNAL_FLAG 0xAABBCCEF




/********TKIP**************/
#define TKIP_EXTRA_IV_OVERHEAD     4
#define TKIP_TSC_SIZE_WORDS        2
#define TKIP_TSC_SIZE_BYTES        (4*TKIP_TSC_SIZE_WORDS)
#define TKIP_MAX_TSC_B15_B00_VALUE 0xFFFF


// EncRequest is instanciated as part of each TX_DESCRIPTOR_L and each RX_DESCRIPTOR_LMAC_PRIV_S (in each RX_DEFRAG_BUFFER)

typedef struct ENC_REQUEST_S ENC_REQUEST;

typedef void (*ENC_COMPLETION_FN)(ENC_REQUEST *);

struct ENC_REQUEST_S
{
    ENC_REQUEST *     pNext;
    uint8             Command;
    uint8             Result;
	uint16			  Size;
    uint8             *pTo;
    uint8             *pFrom;
    ENC_COMPLETION_FN Completion;	
    uint8             EncrType; // enum EHI_Encryption
    uint8             reserve[1];
	uint8			  ifId;    
	uint8             CumCmd;
	uint8             CumResult;
	uint8             force;
	void 			* priv_point;//
};




/* TKIP sequence count has a lower and upper portion making a total of 48 bits */
/* All the TKIP_SEQ_COUNTER code should be changed to a generic ENC_SC for eg, as it is used for AES PN values as well */
#define TKIP_SC_GREATER(TSC1, TSC2) ((TSC1)->CTSeqCnt.Bits_47_16 > (TSC2)->CTSeqCnt.Bits_47_16 || (((TSC1)->CTSeqCnt.Bits_47_16 == (TSC2)->CTSeqCnt.Bits_47_16) && ((TSC1)->CTSeqCnt.Bits_15_00 > (TSC2)->CTSeqCnt.Bits_15_00)))
#define WAPI_SC_GREATER(SC1, SC2) (SC1.WapiSeqCnt.Bits_63_32 > SC2->WapiSeqCnt.Bits_63_32 || ((SC1.WapiSeqCnt.Bits_63_32 == SC2->WapiSeqCnt.Bits_63_32) && (SC1.WapiSeqCnt.Bits_31_00 > SC2->WapiSeqCnt.Bits_31_00)))

typedef struct PACKET_NUM_S {
    uint16  Bits_15_00;
    uint8   Reserved;
    uint8   KeyId;
    uint32  Bits_47_32;
}PACKET_NUM;

typedef struct PACKET_NUM_WAPI_S {
    uint8   KeyId;
    uint8   Reserved;
    uint16  hw_0_1;
    uint16  hw_2_3;
    uint16  hw_4_5;
    uint16  hw_6_7;
    uint16  hw_8_9;
    uint16  hw_10_11;
    uint16  hw_12_13;
    uint16  hw_14_15;
}PACKET_NUM_WAPI; // used just in copying PN from frame to descriptor in RX

/***********************************************************************/
/***                        Public Functions                         ***/
/***********************************************************************/

#if CIPHER_HIF_COMBINED
#define CRYPT_BASE_ADDR	0xAD00000
#define ENCRYPT_FIFO_BASE_ADDR CRYPT_BASE_ADDR
#define DECRYPT_FIFO_BASE_ADDR (CRYPT_BASE_ADDR+4)
#define ENCRYPT_FIFO_RD_ADDR (CRYPT_BASE_ADDR+4)
#define DECRYPT_FIFO_RD_ADDR (CRYPT_BASE_ADDR+8)


#define ENC_ADDR_18BIT_MASK (0x3ffff)

/*enc word0 flags*/
#define ENC_CMD_ENCRYPT				BIT(0)
#define ENC_CMD_DECRYPT				BIT(1)
#define CHKSUM_ENABLE				BIT(2)
#define CHKSUM_ENABLE_OPT			BIT(3)
#define CHKSUM_ENABLE_ICMP			BIT(4)
#define ENC_INTERFACE_OFFSET		9
#define ENC_INTERFACE_MASK			BIT_MASK(11,9)
#define MAC_HEADER_OFFSET_OFFSET	12
#define MAC_HEADER_OFFSET_MASK		BIT_MASK(17,12)
#define ENC_FORCE_PROTECT			BIT(20)
#define ENC_FORCE_PROTECT_MGMT		BIT(21)
#define ENC_PROTECT_AUTH			BIT(22)
#define ENC_ENABLE_11W				BIT(23)


/*enc writeback flags*/
#define WRITEBACK_PROCESS_DONE				BIT(0)
#define WRITEBACK_PROCESS_SUCCESS			BIT(1)
#define WRITEBACK_MIC_VERIFY_ERR			BIT(2)
#define WRITEBACK_WEP_CRC_ERR				BIT(3)
#define WRITEBACK_FIND_KEY_FAIL_ERR			BIT(4)
#define WRITEBACK_KEY_MISSING_ERR			BIT(5)
#define WRITEBACK_KEYTYPE_ERR				BIT(6)
#define WRITEBACK_KEYTABLE_ILLEAGEL_ERR		BIT(7)
#define	WRITEBACK_BIP_MIC_FAIL				BIT(8)
#define WRITEBACK_CCMP_FAIL					BIT(9)
#define WRITEBACK_CHECKSUM_SUCCESS			BIT(10)
#define WRITEBACK_KEYTYPE_OFFSET			28


#define START_CIPHER_ENQUIRED (ENC_CMD_ENCRYPT | ENC_CMD_DECRYPT | \
		CHKSUM_ENABLE | ENC_ENABLE_11W)

typedef struct TX_ENC_HEADER_S{
	uint32 SourceAddr;
	uint32 DestAddr;
	uint32 EncFlags;
	uint32 EncWriteBack;
	uint32 EncWriteBack1;
}ENC_MSG_HEADER;

typedef struct RX_DEC_HEADER_S{
	
	uint32 SourceAddr;
	uint32 DestAddr;
	uint32 EncFlags;
	uint32 EncWriteBack;
	uint32 EncWriteBack1;
}DEC_MSG_HEADER;

//#define USB_MSG_TO_ENC_MSG(x)	((ENC_MSG_HEADER *)((u8 *)(x) + 8))
#define HI_MSG_TO_ENC_MSG(x)	((ENC_MSG_HEADER *)((u8 *)(x) - sizeof(ENC_MSG_HEADER)))
#else
typedef struct TX_ENC_HEADER_S{
}ENC_MSG_HEADER;
typedef struct RX_DEC_HEADER_S{
}DEC_MSG_HEADER;
#define HI_MSG_TO_ENC_MSG(x) x

#endif

#endif
