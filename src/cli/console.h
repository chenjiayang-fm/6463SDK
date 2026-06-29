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
* \brief Header file for Console definitions
*/
/*
***************************************************************************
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

#ifndef CONSOLE_H
#define CONSOLE_H

//#include "lmac_os.h"

/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/

/* In buffering mode, the sender should check the buffer space before printing the line
   CONSOLE_TX_BUF_SIZE must be power of 2
*/
#ifndef CONSOLE_TX_BUF_SIZE
#define CONSOLE_TX_BUF_SIZE            512 // good for printing 3 lines
#endif
/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/
/* If a script input file is used, a comment will be striped immediately.
   Assuming a raw command has 25 bytes, 512 buffer size can handle 20 commands.
   Yuo may define CONSOLE_RX_BUF_SIZE in sysconfig.h. It must be power of 2.
*/
#ifndef CONSOLE_RX_BUF_SIZE
#define CONSOLE_RX_BUF_SIZE            256
#endif

typedef struct CONSOLE_LOCAL_S
{
    bool                 Polling;
    uint8                locking;
    uint8               Padding[2];
    volatile uint32     TxGet;
    uint32              TxPut;
    uint8               TxBuffer[CONSOLE_TX_BUF_SIZE];
#if (USE_CMD_LINE_0)
    volatile uint32     RxPut;
    uint32              RxGet;
    uint8               LastChar;
    uint8               Padding[3];
    uint8               RxBuffer[CONSOLE_RX_BUF_SIZE];
#endif
}CONSOLE_LOCAL;

#if 1//(DBG_SUPPORT_PRINT)

/***********************************************************************/
/***                Externally Visible Functions                     ***/
/***********************************************************************/

/*****************************************************************************/
/* UART Function Declarations                                                */
/*****************************************************************************/
NORELOC void Console_Putc(uint8 Data);
NORELOC unsigned Console_TxBufferSpace(void);
NORELOC int Console_ReadRxFifo(char *pChar);
PUBLIC int Console_ClearRxFifo();
PUBLIC void Console_SetPolling(int Polling);
int Console_RxFifoFull();
void Console_WriteRxFifo(char Data);
int Console_SendDataInIrq(void);

/* Used either byUART or HI_GEN */
//void Console_SendDataInIrq(void);
//#if (USE_CMD_LINE)
//void Console_ReadDataInIrq(void);
//#endif

#endif

#if (USE_HI_SDIO)
PUBLIC int DbgPrint2Host(uint8 character, void *pvConsole);
PUBLIC void Set_Dbg_Print_Enable(bool enable);
#endif

#endif
