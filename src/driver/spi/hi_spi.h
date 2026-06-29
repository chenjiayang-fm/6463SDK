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
* Copyright altobeam, 2009 �All rights reserved.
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

#ifndef _HIF_SPI_H
#define _HIF_SPI_H
/*
#define INPUT_CHANNEL_CTL			(0x14000044 + ((u32)DMAD_CHANNEL_INPUT_SPI * 0x14))
#define INPUT_CHANNEL_SRC_REG		(0x14000048 + ((u32)DMAD_CHANNEL_INPUT_SPI * 0x14))
#define INPUT_CHANNEL_DST_REG		(0x1400004c + ((u32)DMAD_CHANNEL_INPUT_SPI * 0x14))
#define INPUT_CHANNEL_DATA_LEN 		(0x14000050 + ((u32)DMAD_CHANNEL_INPUT_SPI * 0x14))
*/
typedef struct HI_SPI_MSG_HDR_S {
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	/* Payload is followed */
} HI_SPI_MSG_HDR;

typedef struct HI_SPI_TRANFER_HDR_S {
	uint16 MsgLen;		/* length in bytes from MsgLen to end of payload */
	uint16 MsgId;
	uint32 linkid;
	/* Payload is followed */
} HI_SPI_TRANFER_HDR;

#define MSG_SPI_PARSE_AT_CMD 		0x0001
#define MSG_SPI_GET_AT_CMD_RESULT 	0x0002
#define MSG_SPI_TRANFER_DATA 		0x0003

#define SPI_EVENT_HI_INP_READY 		(BIT(1))
#define	SPI_EVENT_HI_OUT_CMPL 		(BIT(2))
#define TEST_LEN 1600

#ifdef CONFIG_SPI_SLAVE_FUNC
#define ATBM_EXTERN_HDR_LEN			sizeof(HI_SPI_MSG_HDR)
#define ATBM_EXTERN_TRANS_HDR_LEN	sizeof(HI_SPI_TRANFER_HDR)
#define SPI_USE_LINKID 				4
#else
#define ATBM_EXTERN_HDR_LEN			0
#define ATBM_EXTERN_TRANS_HDR_LEN	0
#endif

/***********************************************************************/
/***                        Public Functions                         ***/
/***********************************************************************/
FLASH_FUNC void hal_spi_task(void *args);
FLASH_FUNC int  hal_spi_sendMsg(HI_SPI_MSG_HDR *pMsg, int msgIndex);
FLASH_FUNC  void HiSpi_IrqHandler(uint32 status_reg);
FLASH_FUNC  void HiSpi_SlaveOutIrqHandler(uint32 status_reg);  //SPI slave out INT handler
typedef void (*spi_handler_p)(uint32 status_reg);

FLASH_FUNC int hal_spi_check_complete();
FLASH_FUNC int hal_spi_wait_complete();
FLASH_FUNC  void  HiSpi_resetRxTxFifo(void);

enum SPI_OUTPUT_ITEM_TYPE
{
	SPI_AT_CMD_THREAD_OUTPUT,
	SPI_TCP_RECV_THREAD_OUTPUT,
	SPI_OUTPUT_ITEM_MAX
};


#endif /* Sentry */

