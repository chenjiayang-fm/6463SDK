/* -*-C-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup PLATFORM
*
* \brief Console control functions.
*/
/*
***************************************************************************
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

#include "hal.h"
#include "uart.h"
#include "uart_sdk.h"
#include "../driver/uart/uart.h"
#include "console.h"
#include "wifi_api.h"
//#include "wsm_api.h"

/***********************************************************************/
/***                Internally Visible Functions                     ***/
/***********************************************************************/

#if (USE_HI_SDIO)
#include "wsm_api.h"
#include "hi_sdio.h"
#define EMBED_LINK_ID_IN_MSG(MsgId,LnkId)   ((LnkId<<6)|MsgId )

typedef struct DBG_PRINT_TO_SDIO{
	int8 print_flag;
	uint8 buff_use;
	WSM_HI_SDIO_EVENT_IND *eventId;
	struct system_timer *timer;
}DBG_PRINT_TO_SDIO;

PRIVATE DBG_PRINT_TO_SDIO print_Info;
#endif //#if (USE_HI_SDIO)

CONSOLE_LOCAL NORELOC DTCM_ZI Console;

#if defined(CONFIG_OS_FREERTOS)
	extern unsigned long OSIntNesting;
#endif

extern int Console_SendDataInIrq(void);

#if (USE_HI_SDIO)
extern int HiMsg_IndBufRemainCount(void);
extern HI_MSG_HDR *HiMsg_RequestIndBuf(unsigned Size);
PUBLIC int DbgPrint2Host(uint8 character, void *pvConsole)
{
	uint32 TxPut;
	uint8 add_ch_flag = 0;
	CONSOLE_LOCAL *pConsole = (CONSOLE_LOCAL *)pvConsole;

	if (!print_Info.print_flag || !HOST_SDIO_INIT_DONE()){
		return 0;
	}

	if (pConsole == NULL){
		return 0;
	}

	if (!print_Info.eventId){
		if (HiMsg_IndBufRemainCount() > 1){
			print_Info.eventId = (WSM_HI_SDIO_EVENT_IND *) HiMsg_RequestIndBuf(sizeof(WSM_HI_SDIO_EVENT_IND));
			if (print_Info.eventId){
				print_Info.eventId->MsgId  = EMBED_LINK_ID_IN_MSG(WSM_HI_EVENT_IND_ID, 0);
				print_Info.eventId->MsgLen = sizeof(WSM_HI_SDIO_EVENT_IND);
				print_Info.eventId->EventId = HOST_UART_MSG_EVENT_ID;
				System_timer_start(print_Info.timer,3000);
			}
		}
		goto add_ch;
	}
	else {
		TxPut = pConsole->TxPut;	
		if ((TxPut -  pConsole->TxGet) < CONSOLE_TX_BUF_SIZE){
			while( pConsole->TxGet < TxPut){
				if (print_Info.buff_use >= MAX_SDIO_EVENT_BUFFER_LEN-1){
					break;
				}
				print_Info.eventId->buffer[print_Info.buff_use++]= 
				 pConsole->TxBuffer[ pConsole->TxGet & (CONSOLE_TX_BUF_SIZE -1)];
				 pConsole->TxGet++;
			}			
		}

		if ( pConsole->TxGet ==  pConsole->TxPut && print_Info.buff_use < MAX_SDIO_EVENT_BUFFER_LEN-1){
			print_Info.eventId->buffer[print_Info.buff_use++] = character;
			add_ch_flag = 1;
		}

		if (print_Info.buff_use == MAX_SDIO_EVENT_BUFFER_LEN-1){
			print_Info.eventId->buffer[print_Info.buff_use]='\0';
			HiSdio_ProgOutput((HI_MSG_HDR *)(print_Info.eventId));
			print_Info.eventId=NULL;
			print_Info.buff_use=0;
		}

		if (!add_ch_flag){
			goto add_ch;
		}
	}

	return 1;

add_ch:
	TxPut =  pConsole->TxPut;
	if ((TxPut -  pConsole->TxGet) < CONSOLE_TX_BUF_SIZE){
		 pConsole->TxBuffer[TxPut & (CONSOLE_TX_BUF_SIZE -1)] = character;
		TxPut++;
		 pConsole->TxPut = TxPut;
	}
	return 1;
}

void Dbg_Push_Print(void *data)
{
	if (print_Info.eventId){
		if (HOST_SDIO_INIT_DONE()){
			if (print_Info.buff_use > 0){
				print_Info.eventId->buffer[print_Info.buff_use]='\0';
				HiSdio_ProgOutput((HI_MSG_HDR *)(print_Info.eventId));
				print_Info.eventId=NULL;
				print_Info.buff_use=0;
			}
		}
		else {
			print_Info.eventId=NULL;
			print_Info.buff_use=0;
		}
	}
}

NORELOC PUBLIC  FLASH_FUNC void Set_Dbg_Print_Enable(bool enable)
{
	print_Info.print_flag = enable?1:0;
}
#endif //#if (USE_HI_SDIO)

/**************************************************************************
**
** NAME     UART_Recv
**
** PARAMETERS:
**
** RETURNS:     The data read.
**
** DESCRIPTION  Read a byte from the UART port.
**
** NOTES:       None.
**************************************************************************/
NORELOC PUBLIC  FLASH_FUNC void Console_Init(void)
{
	memset(&Console,0,sizeof(Console));
//#if (!CFG_DBG_UART_BUFFERED_PRINT)
    Console.Polling = 0;
    Console.locking = 0;

//#endif
#if (FPGA == 1)
	UART1_Init(0);
#endif
#if (USE_CONSOLE_UART)
    CONSOLE_UART_Init();
#endif
#if (USE_HI_SDIO)
	memset(&print_Info, 0, sizeof(print_Info));
	print_Info.timer = System_timer_malloc(Dbg_Push_Print,NULL);
#endif //#if (USE_HI_SDIO)
}

//extern int LMACtoUMAC_DbgPrint2HostInd(uint8 character, void *pConsole);

/**************************************************************************
**
** NAME     Console_Putc
**
** PARAMETERS:  Data
**
** RETURNS:
**
** DESCRIPTION  Send a byte to the UART port.
**
** NOTES:       None.
**************************************************************************/

NORELOC RAM_PATCH FLASH_FUNC PUBLIC void Console_Putc(uint8 Data)
{
#if (USE_HI_SDIO)
	if (DbgPrint2Host(Data, &Console))
		return;
#endif //#if (USE_HI_SDIO)
#if (MOD_PHY_ETF_SUPPORT == 0)	
#if LMAC_DBG_UPLOAD_HMAC
	if(LMACtoUMAC_DbgPrint2HostInd(Data, (void *)&Console))
		return ;
#endif //#if LMAC_DBG_UPLOAD_HMAC
#endif// (MOD_PHY_ETF_SUPPORT == 1)	
#ifdef CFG_B2B_SIMU

    putchar(Data); 

#elif (USE_CONSOLE_UART)
    if (Console.Polling )
    {
		while(!UART_Send(Data))
        {
        }
    }
    else
    {
        uint32  TxPut;
		uint32 IState;
		
        //hal_global_int_dis(CONSOLE_UART_INTR_NUM);
		IState = OS_DisableFiqIrq();
        TxPut = Console.TxPut;
        if ((TxPut - Console.TxGet) < CONSOLE_TX_BUF_SIZE) 
        {
            Console.TxBuffer[TxPut & (CONSOLE_TX_BUF_SIZE -1)] = Data;
            TxPut++;
            Console.TxPut = TxPut;
			OS_RestoreFiqIrq(IState);
            if (Data == '\n')
            {
                Console_SendDataInIrq();
            }
        }
		else {
        	OS_RestoreFiqIrq(IState);
        }
        //hal_global_int_en(CONSOLE_UART_INTR_NUM);
        /* In buffering mode, the sender should check the buffer space before printing the line.
           If this rule is ignored or the line is really too long, we just loose the characters.
         */
    }
#endif
}


/**************************************************************************
**
** NAME         Console_SendDataInIrq
**
** PARAMETERS:  void
**
** RETURNS:     void
**
** DESCRIPTION  Write to the tx fifo, if data is avaiable.
**
**************************************************************************/
NO_FLASH_IRQ_FUNC PUBLIC int Console_SendDataInIrq(void)
{
	int ret = 1;
	int loop  =0;
#ifndef CFG_B2B_SIMU
    uint32  TxGet;
	uint32  IState ;
	//inorder to let other os task/fiq/irq not call Console_SendDataInIrq again, 
	// this will cause Console.TxGet error for (;;) will run for ever
	//uint32  IState = OS_DisableFiqIrq();

	IState = OS_DisableFiqIrq();
    if(Console.locking){
		OS_RestoreFiqIrq(IState);
		return -1;
	}
    Console.locking++;
	OS_RestoreFiqIrq(IState);


    TxGet = Console.TxGet;
    for (;;)
    {
        if (TxGet == Console.TxPut)
        {
            break;
        }
		/*
		if(TxGet >= Console.TxPut){
			while(1){
				UART_Send('E');
				wdt_pit_feed(0);
				wdt_pit_feed(1);
				atcwdt200_restart_wdt();
			}
			//break;
		}*/
#if (USE_CONSOLE_UART)
        if (!UART_Send(Console.TxBuffer[TxGet & (CONSOLE_TX_BUF_SIZE -1)]))
        {
        	ret = 0;
            break;
        }
#endif
        TxGet++;
		if(loop++ > 32){
			break;
		}

    }

	IState = OS_DisableFiqIrq();
    Console.TxGet = TxGet;
    Console.locking--;
	/*
	while(Console.locking){
		UART_Send('F');
		wdt_pit_feed(0);
		wdt_pit_feed(1);
		atcwdt200_restart_wdt();
	}*/
	OS_RestoreFiqIrq(IState);
#endif //CFG_B2B_SIMU
	return ret;
}


/**************************************************************************
**
** NAME         Console_SetPolling
**
** PARAMETERS:  Polling: TRUE/FALSE
**
** RETURNS:     void
**
** DESCRIPTION  Turn on/off polling mode.
**
**************************************************************************/
PUBLIC FLASH_FUNC void Console_SetPollingfunc(int Polling,bool force)
{
#ifndef CFG_B2B_SIMU
	int ret =0;
	//add this for polling func called by [recursive function]
	if(Console.Polling == Polling)
		return;
	
	
    if (Polling)
    {
		uint32 start = HAL_TIME_US();
		uint32 end;
		int loop =0;
		
	   
        while(Console.TxGet != Console.TxPut)
        {
        	
	   	   if(!force && hal_os_softIrq_check())
		     break;
            //uint32 IState;
            hal_global_int_dis(CONSOLE_UART_INTR_NUM);
			loop++;
           // IState = lmac_DisableIrq();
            ret = Console_SendDataInIrq();
            if (ret <= 0)
            {
            	//if have been lock 
            	if(ret<0){
					loop+= 100;
					
					if(!ulCriticalNesting){
						hal_sleep(1);
					}
            	}
            	end = HAL_TIME_US();
				if ((u32)((int)end - (int)start) > 10000)
				{ 
					Polling = 0;
					//UART_TSPT_SendStr("\n");
           			//hal_global_int_en(CONSOLE_UART_INTR_NUM);
					//break;
					loop = 0xfffffff0;//let it break if(loop> 10000)
				}
			}
          //  lmac_RestoreIrq(IState);
           	hal_global_int_en(CONSOLE_UART_INTR_NUM);
			
			if(loop> 10000)
				break;
			//in interrupt can't poll 
			if(hal_in_irq()){
				break;
			}
        }
    }

    Console.Polling = Polling;
#endif //CFG_B2B_SIMU
}
void Console_SetPolling(int Polling)
{
	Console_SetPollingfunc(Polling,0);
}
int Console_GetPolling()
{
	return Console.Polling;
}

/**************************************************************************
**
** NAME         Console_TxBufferSpace
**
** PARAMETERS:
**
** RETURNS:     TX buffer space
**
** DESCRIPTION  Get TX buffer space.
**              In non-polling mode, sending more characters than this
**              number may cause the character lost.
**
**************************************************************************/
NORELOC FLASH_FUNC PUBLIC unsigned Console_TxBufferSpace(void)
{
    unsigned TxPending;

    TxPending = Console.TxPut - Console.TxGet;

    return CONSOLE_TX_BUF_SIZE - TxPending;
}


#if (USE_CMD_LINE_0)
PUBLIC FLASH_FUNC int Console_ClearRxFifo()
{
    unsigned RxGet;

    Console.RxGet=0;
    Console.RxPut=0;
	//CmdLine.InpCount=0;

    return TRUE;
}
/**************************************************************************
**
** NAME     Console_ReadDataInIrq
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  Receive data in the UART IRQ context.
**
** NOTES:       None.
**************************************************************************/
PUBLIC FLASH_FUNC void Console_ReadDataInIrq(void)
{
	int i, k = 0;
    unsigned RxPut;
	static unsigned pre_RxPut;
	static unsigned back_flag = 0;
	static unsigned is_null_flag = 0;

    RxPut = Console.RxPut;
    while((s32)(RxPut - Console.RxGet) < CONSOLE_RX_BUF_SIZE)
    {
        uint8 Data;

#if (USE_CONSOLE_UART)
        if (!UART_Recv(&Data)) 
#endif
        {
            break;
        }
        if (Data == '\n')
        {
            if (Console.LastChar == '\r')
            {
                /* Skip it, as we have have to accept both single '\r' and single '\n' as a new line.
                   Versatile UART can only interrupt on every 2-byte received.
                   Configure the host terminal to send \r\n. Do not consider \n\r as this is rare.
                */
                continue;
            }
        }
        else if ((Data == ' ') || (Data == '\t'))
        {
            /* In a script file, there may be lots of spaces. */
            if (Console.LastChar == ' ' || Console.LastChar == '\t')
            {
                /* skip it  */
                continue;
            }
        }
        else if (Data == '#')
        {
            /* Let we filter out the comments first, since these can overflow the RX FIFO,
               when the CMD line event handler is handling a command
            */
            Console.LastChar = Data;
            continue;
        }

        if (Console.LastChar == '#')
        {
            if ((Data == '\r') || (Data == '\n'))
            {
                /* End the comment mode. Keep \r \n because # may be in the middle  */
            }
            else
            {
                continue;
            }
        }

        if((Data == 0x08) && (pre_RxPut >= 0)){
			for(i=0;i<Console.RxPut;i++){
				if((Console.RxBuffer[i & (CONSOLE_RX_BUF_SIZE -1)] == 0xD)
					|| (Console.RxBuffer[i & (CONSOLE_RX_BUF_SIZE -1)] == 0)){
					is_null_flag = 0;
					continue;
				}
				else{
					k = i;
					is_null_flag = 1;
				}
			}
			if(is_null_flag == 0){
				continue;
			}
			
			Console.LastChar = Data;
	        Console.RxBuffer[pre_RxPut & (CONSOLE_RX_BUF_SIZE -1)] = (uint8)0;
			if((pre_RxPut > 0) && (back_flag == 1))
				pre_RxPut--;
			Console.RxPut = pre_RxPut;
			back_flag = 1;
			
			DBG_Printf("                                                 \r");
			for(i=0;i<Console.RxPut;i++){
				DBG_Printf("%c", Console.RxBuffer[i & (CONSOLE_RX_BUF_SIZE -1)]);
			}
			
		}
		else{
			if(back_flag == 1)
				back_flag = 0;
			Console.LastChar = Data;
	        Console.RxBuffer[RxPut & (CONSOLE_RX_BUF_SIZE -1)] = (uint8)Data;
			pre_RxPut = RxPut;
	        RxPut++;
	        Console.RxPut = RxPut;
		}
		
        if((Data == '\r') || (Data == '\n'))
        {
        	//iot_printf(" CmdLine_SetEvent---\n");
            //CmdLine_SetEvent();
        }
    }
}




/**************************************************************************
**
** NAME            Console_ReadRxFifo
**
** PARAMETERS:    None
**
** RETURNS:        TRUE if a char is available.
**
** DESCRIPTION    Read RX FIFO
**
**************************************************************************/
NORELOC FLASH_FUNC PUBLIC int Console_ReadRxFifo(char *pChar)
{
    unsigned RxGet;

    RxGet = Console.RxGet;
    if (RxGet == Console.RxPut)
    {
        return FALSE;
    }
    *pChar = (char)Console.RxBuffer[RxGet & (CONSOLE_RX_BUF_SIZE -1)];
	Console.RxBuffer[RxGet & (CONSOLE_RX_BUF_SIZE -1)] = (uint8)0;
    RxGet++;
    Console.RxGet = RxGet;

    return TRUE;
}
NORELOC FLASH_FUNC PUBLIC int Console_PeekRxFifo(char *pChar)
{

    unsigned RxGet;

    RxGet = Console.RxGet;
    if (RxGet == Console.RxPut)
    {
        return FALSE;
    }
    *pChar = (char)Console.RxBuffer[RxGet & (CONSOLE_RX_BUF_SIZE -1)];
    return TRUE;
}

NORELOC FLASH_FUNC PUBLIC int Console_RxFifoEmpte()
{
	if (Console.RxGet == Console.RxPut)
		return 1;
	else
		return 0;
}

FLASH_FUNC int Console_RxFifoFull()
{
	 if(((Console.RxPut - Console.RxGet)&(CONSOLE_RX_BUF_SIZE -1)) < CONSOLE_RX_BUF_SIZE){
		return 0;
	 }
	 else {
		return 1;
	 }
	
}

FLASH_FUNC void Console_WriteRxFifo(char Data)
{
   if(Console_RxFifoFull()==0){
	  	Console.RxBuffer[Console.RxPut & (CONSOLE_RX_BUF_SIZE -1)] = (uint8)Data;
	    Console.RxPut++;
    }
}
#endif //USE_CMD_LINE


