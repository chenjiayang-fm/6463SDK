/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/



#include "hal.h"
#include "uart/uart.h"
#include "command.h"

extern	hal_bh_t lmac_bh;
extern	hal_bh_t hmac_bh;
extern void *tcpip_thread_handle;
/***********************************************************************/
/***                Internally Visible Functions                     ***/
/***********************************************************************/

CMD_LOCAL NORELOC DTCM_ZI Command;

extern uint32 ITCM OS_DisableFiqIrq(void);
extern void ITCM OS_RestoreFiqIrq(uint32 IState);
extern uint32 ITCM lmac_DisableIrq(void);
extern void ITCM lmac_RestoreIrq(uint32 IState);
extern void CmdLine_SetEvent(void);

#if (USE_HI_SDIO)
extern int DbgPrint2Host(uint8 character, void *pvConsole);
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
void Command_Init(void)
{   
    //iot_printf("Command_Init \n");
	//memset(&Command,0,sizeof(Command));
	Command.Polling = 1;
    CMD_UART_Init();
}

NO_FLASH_IRQ_FUNC int Command_ClearRxFifo()
{
    Command.RxGet=0;
    Command.RxPut=0;
    return TRUE;
}

/**************************************************************************
**
** NAME     Command_Putc
**
** PARAMETERS:  Data
**
** RETURNS:
**
** DESCRIPTION  Send a byte to the UART port.
**
** NOTES:       None.
**************************************************************************/
FLASH_FUNC void Command_Putc(uint8 Data)
{
#if (USE_HI_SDIO)
	if (DbgPrint2Host(Data, (void *)&Command))
		return;
#endif //#if (USE_HI_SDIO)
#ifdef CONFIG_8266_AT_CMD
	Command.Polling = 1;
#endif

    /*if (Command.Polling)
    {
		while(!CMD_UART_Send(Data))
        {
        }
    }
    else*/
    {
        uint32  TxPut;
		uint32 IState;
		IState = OS_DisableFiqIrq();
        TxPut = Command.TxPut;
        if ((TxPut - Command.TxGet) < CMD_TX_BUF_SIZE)
        {
            Command.TxBuffer[TxPut & (CMD_TX_BUF_SIZE -1)] = Data;
            TxPut++;
            Command.TxPut = TxPut;
            if (Data == '\n' || Data == 0x1b)
            {
                Command_SendDataInIrq();
            }
        }
#ifdef CONFIG_SPI_SLAVE_FUNC
        TxPut = Command.SPI_TxPut;
        if ((TxPut - Command.SPI_TxGet) < SPI_CMD_TX_BUF_SIZE)
        {
            Command.SPI_TxBuffer[TxPut & (SPI_CMD_TX_BUF_SIZE -1)] = Data;
            TxPut++;
            Command.SPI_TxPut = TxPut; 
        }
#endif
		OS_RestoreFiqIrq(IState);
    }
	Command_SetPolling(Command.Polling);
}

/**************************************************************************
**
** NAME         Command_SendDataInIrq
**
** PARAMETERS:  void
**
** RETURNS:     void
**
** DESCRIPTION  Write to the tx fifo, if data is avaiable.
**
**************************************************************************/
NO_FLASH_IRQ_FUNC void Command_SendDataInIrq(void)
{

    uint32  TxGet;
	uint32  IState;

	IState = OS_DisableFiqIrq();
    TxGet = Command.TxGet;
    for (;;)
    {
        if (TxGet == Command.TxPut)
        {
            break;
        }

        if (!CMD_UART_Send(Command.TxBuffer[TxGet & (CMD_TX_BUF_SIZE -1)]))
        {
            break;
        }

        TxGet++;
    }
    Command.TxGet = TxGet;
	OS_RestoreFiqIrq(IState);
}


/**************************************************************************
**
** NAME         Command_SetPolling
**
** PARAMETERS:  Polling: TRUE/FALSE
**
** RETURNS:     void
**
** DESCRIPTION  Turn on/off polling mode.
**
**************************************************************************/

enum CMD_POLL_TYPE{
	COMMAND_NO_POLL 		= 0,
	COMMAND_MAY_NOT_POLL 	= 1,
	COMMAND_MAY_POLL 		= 2,
	COMMAND_MUST_POLL	 	= 3,
};
FLASH_FUNC void Command_SetPolling(int Polling)
{
	
	uint32 start = HAL_TIME_US();
	uint32 end;
	uint32 pool_cnt=0;
#ifdef CONFIG_8266_AT_CMD
	Polling = COMMAND_MUST_POLL;
#endif
	if(hal_os_softIrq_check())
		Polling =COMMAND_MAY_NOT_POLL;
    Command.Polling = Polling;

	//if cmd buffer is no space ,must wait
	if(Command_TxBufferSpace()<2){
		Polling =COMMAND_MUST_POLL;
	}
	else {	
		if ((hal_get_pid_current() == hmac_bh.th.task) 
			|| ((hal_get_pid_current() == lmac_bh.th.task)) 
			|| (hal_get_pid_current() == tcpip_thread_handle))
		{
			Polling =COMMAND_MAY_NOT_POLL;
		}
		else {
			Polling =COMMAND_MAY_POLL;
		}
	}
	// disable tx irq
    //CMD_UART(disable_tx_irq)();
    while(Command.TxGet != Command.TxPut)
    {
        uint32 IState;

		hal_TaskSuspendAll();
        IState = lmac_DisableIrq();
        Command_SendDataInIrq();
        lmac_RestoreIrq(IState);
		hal_TaskResumeAll();
		
		end = HAL_TIME_US();
		//
		if (Polling<=COMMAND_MAY_NOT_POLL){
			break;
		}
		else if(Polling==COMMAND_MAY_POLL){  
		    //wait 50ms to timeout      
			if (pool_cnt > 5) { 
				break;
			}
		}
		else {//COMMAND_MUST_POLL
		}
		//wait timeout function
		if (((int)end - (int)start) > 10000)
		{ 
			end = start;
			pool_cnt++;
			//sleep every 10ms
			if(!ulCriticalNesting){
				hal_sleep(1);
			}
			//printf log 2S
			if((pool_cnt%200)==0){
				iot_printf("Cmd_Poll wait\n");
			}
			//feed wdt 4S
			if((pool_cnt%400)==0){
				wdt_pit_feed(1);
				wdt_pit_feed(0);
				iot_printf(" Cmd_Poll wdt_feed\n");
			}
			//wait too long break 400S
			if((pool_cnt%40000)==0){
				iot_printf("Cmd_Poll wait too long break\n");
				break;
			}
		}
    }	
	// enable tx irq
    //CMD_UART(enable_tx_irq)();
    
}

/**************************************************************************
**
** NAME         Cmmand_TxBufferSpace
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
unsigned Command_TxBufferSpace(void)
{
    unsigned TxPending;

    TxPending = Command.TxPut - Command.TxGet;

    return CMD_TX_BUF_SIZE - TxPending;
}

/**************************************************************************
**
** NAME     Command_ReadDataInIrq
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  Receive data in the UART IRQ context.
**
** NOTES:       None.
**************************************************************************/
NO_FLASH_IRQ_FUNC void Command_ReadDataInIrq(void)
{
	//iot_printf("Command_ReadDataInIrq\n");
	unsigned RxPut;
#ifndef CONFIG_8266_AT_CMD
	int i, k = 0;
	static unsigned pre_RxPut;
	static unsigned back_flag = 0;
	static unsigned is_null_flag = 0;
#endif
	RxPut = Command.RxPut;
	while((s32)(RxPut - Command.RxGet) < CMD_RX_BUF_SIZE)
	{
		uint8 Data;

		if (!CMD_UART_Recv(&Data))
		{
			break;
		}

#if defined(CONFIG_SHENGTENG) || defined(CONFIG_8266_AT_CMD)
		Command.LastChar = Data;
		Command.RxBuffer[RxPut & (CMD_RX_BUF_SIZE -1)] = (uint8)Data;
		RxPut++;
		Command.RxPut = RxPut; 
		if((Data == '\n'))
		{
			//iot_printf(" CmdLine_SetEvent---\n");
			CmdLine_SetEvent();
		}
#else//CONFIG_8266_AT_CMD
		Command.LastChar = Data;
		Command.RxBuffer[RxPut & (CMD_RX_BUF_SIZE -1)] = (uint8)Data;
		RxPut++;
		Command.RxPut = RxPut; 
		if((Data == '\n') || (Data == '\r'))
		{
			//iot_printf(" CmdLine_SetEvent---\n");
			CmdLine_SetEvent();
		}
#if 0
#ifndef CONFIG_ALI_OS 
		if(Data == '\n')
		{
			if (Command.LastChar == '\r')
			{
				/* Skip it, as we have have to accept both single '\r' and single '\n' as a new line.
						 Versatile UART can only interrupt on every 2-byte received.
						Configure the host terminal to send \r\n. Do not consider \n\r as this is rare.
							*/
				continue;
			}
		}
#if 0
		else if ((Data == ' ') || (Data == '\t'))
		{
			/* In a script file, there may be lots of spaces. */
			if (Command.LastChar == ' ' || Command.LastChar == '\t')
			{
				/* skip it	*/
				continue;
			}
		}
#endif
#if 0
		else if (Data == '#')
		{
			/* Let we filter out the comments first, since these can overflow the RX FIFO,
			   when the CMD line event handler is handling a command
			*/
			Command.LastChar = Data;
			continue;
		}

		if (Command.LastChar == '#')
		{
			if ((Data == '\r') || (Data == '\n'))
			{
				/* End the comment mode. Keep \r \n because # may be in the middle	*/
			}
			else
			{
				continue;
			}
		}
#endif
		
#endif  //CONFIG_ALI_OS
		if((Data == 0x08) && (pre_RxPut >= 0)){
			for(i=0;i<Command.RxPut;i++){
				if((Command.RxBuffer[i & (CMD_RX_BUF_SIZE -1)] == 0xD)
					|| (Command.RxBuffer[i & (CMD_RX_BUF_SIZE -1)] == 0)){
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

			Command.LastChar = Data;
			Command.RxBuffer[pre_RxPut & (CMD_RX_BUF_SIZE -1)] = (uint8)0;
			if((pre_RxPut > 0) && (back_flag == 1))
				pre_RxPut--;
			Command.RxPut = pre_RxPut;
			back_flag = 1;

			DBG_Printf("                                                 \r");
			for(i=0;i<Command.RxPut;i++){
				DBG_Printf("%c", Command.RxBuffer[i & (CMD_RX_BUF_SIZE -1)]);
			}
		}
		else{
			if(back_flag == 1)
				back_flag = 0;
			Command.LastChar = Data;
			Command.RxBuffer[RxPut & (CMD_RX_BUF_SIZE -1)] = (uint8)Data;
			pre_RxPut = RxPut;
			RxPut++;
			Command.RxPut = RxPut;
		}
		if((Data == '\r') || (Data == '\n') || (Data == 0x1B))
		{
			//iot_printf(" CmdLine_SetEvent---\n");
			CmdLine_SetEvent();
		}
#endif
#endif//CONFIG_8266_AT_CMD   
	}
	 
	//fix when at cmd too fast bug,
	if((s32)(Command.RxPut - Command.RxGet)>=(CMD_RX_BUF_SIZE-4)){	
#ifndef CONFIG_ALI_OS 
		CmdLine_SetEvent();
		CMD_UART_INTR_En(0);
#endif  //CONFIG_ALI_OS
	}
}


/**************************************************************************
**
** NAME            Command_ReadRxFifo
**
** PARAMETERS:    None
**
** RETURNS:        TRUE if a char is available.
**
** DESCRIPTION    Read RX FIFO
**
**************************************************************************/
int Command_ReadRxFifo(char *pChar)
{
    unsigned RxGet;
	
	hal_TaskSuspendAll();
    RxGet = Command.RxGet;
    if (RxGet == Command.RxPut)
    {
		hal_TaskResumeAll();
        return FALSE;
    }
    *pChar = (char)Command.RxBuffer[RxGet & (CMD_RX_BUF_SIZE -1)];
	Command.RxBuffer[RxGet & (CMD_RX_BUF_SIZE -1)] = (uint8)0;
    RxGet++;
    Command.RxGet = RxGet;
	hal_TaskResumeAll();

    return TRUE;
}
int Command_PeekRxFifo(char *pChar)
{

    unsigned RxGet;

    RxGet = Command.RxGet;
    if (RxGet == Command.RxPut)
    {
        return FALSE;
    }
    *pChar = (char)Command.RxBuffer[RxGet & (CMD_RX_BUF_SIZE -1)];
    return TRUE;
}

int Command_RxFifoEmpte()
{
	if (Command.RxGet == Command.RxPut)
		return 1;
	else
		return 0;
}

NO_FLASH_IRQ_FUNC int Command_RxFifoFull()
{
	 if((int)(Command.RxPut - Command.RxGet) < CMD_RX_BUF_SIZE){
		return 0;
	 }
	 else {
		return 1;
	 }

}

NO_FLASH_IRQ_FUNC void Command_WriteRxFifo(char Data)
{
   if(Command_RxFifoFull()==0){
	  	Command.RxBuffer[Command.RxPut & (CMD_RX_BUF_SIZE -1)] = (uint8)Data;
	    Command.RxPut++;
    }
}
#ifdef CONFIG_SPI_SLAVE_FUNC
FLASH_FUNC int Command_GetSPITxFifo(u8 *buf, int max_len)
{
	u32 TxGet;
	int index = 0;
    TxGet = Command.SPI_TxGet;
	while(TxGet != Command.SPI_TxPut)
	{
		if (index == max_len)
		{
			break;
		}
		buf[index++] = Command.SPI_TxBuffer[TxGet & (SPI_CMD_TX_BUF_SIZE -1)];
		TxGet++;
	}
    Command.SPI_TxGet = TxGet;
	Command.SPI_Indication = 0;
	return index;
}
FLASH_FUNC int Command_GetSPIIndication(void)
{
	return Command.SPI_Indication;
}
extern 	FLASH_FUNC void hal_spi_notify_ATcmd_result();
#endif//CONFIG_SPI_SLAVE_FUNC
FLASH_FUNC void Command_SetIndication(void)
{
#ifdef CONFIG_SPI_SLAVE_FUNC
	Command.SPI_Indication = 1;
	hal_spi_notify_ATcmd_result();
#endif  //#ifdef CONFIG_SPI_SLAVE_FUNC
}
