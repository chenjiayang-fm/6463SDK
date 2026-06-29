/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/



#include "hal.h"
#include "uart_new/uart.h"
#include "command.h"
#include "uart_config.h"
#include "app_AT_cmd.h"

extern	hal_bh_t lmac_bh;
extern	hal_bh_t hmac_bh;
extern void *tcpip_thread_handle;
/***********************************************************************/
/***                Internally Visible Functions                     ***/
/***********************************************************************/

CMD_LOCAL NORELOC DTCM_ZI Command;

DTCM_ZI uint8 cmd_tx_buf[CMD_TX_BUF_SIZE];
DTCM_ZI uint8 cmd_rx_buf[CMD_RX_BUF_SIZE];

extern uint32 ITCM OS_DisableFiqIrq(void);
extern void ITCM OS_RestoreFiqIrq(uint32 IState);
extern uint32 ITCM lmac_DisableIrq(void);
extern void ITCM lmac_RestoreIrq(uint32 IState);
extern void CmdLine_SetEvent(void);

#if (USE_HI_SDIO)
extern int DbgPrint2Host(uint8 character, void *pvConsole);
#endif //#if (USE_HI_SDIO)

#if ATCMD_SDIO_PRJ
extern bool HOST_SDIO_INIT_DONE();
extern int SDIO_AT_Cmd_Put_Txfifo(u8 data);
extern int SDIO_AT_Cmd_Send(void);
#endif

int Command_Recv_Callback(struct hal_uart_port *port)
{
	u32 rxGet;
	u8 data;

	if(port->rx_pending){
		//iot_printf("222\n");
		CmdLine_SetEvent();
		return 0;
	}
	
	rxGet = port->rx_get;

	while(rxGet < port->rx_put){
		data = port->rx_fifo[rxGet & (port->rx_fifo_size - 1)];
#ifdef CONFIG_8266_AT_CMD
		if((data == '\n')){
			CmdLine_SetEvent();
			break;
		}
#else
		if((data == '\n') || (data == '\r')){
			CmdLine_SetEvent();
			break;
		}		
#endif
		rxGet ++;
	}

	return 0;
}

void Command_Init(void)
{   
	hal_uart_config_t config;
	
	Command.Polling = 1;
	config.uart_mode = CMD_UART_MODE;
	config.gpio_local = CMD_UART_DUAL;
	config.tx_fifo_size = CMD_TX_BUF_SIZE;
	config.rx_fifo_size = CMD_RX_BUF_SIZE;
	config.tx_fifo = cmd_tx_buf;
	config.rx_fifo = cmd_rx_buf;
    hal_uart_init(CMD_UART_NUM, &config);
}

NO_FLASH_IRQ_FUNC int Command_ClearRxFifo(void)
{
    hal_uart_clear_rx_fifo(CMD_UART_NUM);
	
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
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		SDIO_AT_Cmd_Put_Txfifo(Data);
		return;
	}
#endif
#ifdef CONFIG_8266_AT_CMD
	Command.Polling = 1;
#endif

#if 0
    if(Command.Polling)
    {
		while(hal_uart_write_hw_fifo(CMD_UART_NUM, Data) != HAL_SUCCESS)
		{
		}

    }
    else	
#endif
    {
        uint32  TxPut;
		uint32 IState;
		uint8 trySend = 0;
			
#ifdef CONFIG_SPI_SLAVE_FUNC
		IState = OS_DisableFiqIrq();
        TxPut = Command.SPI_TxPut;
        if ((TxPut - Command.SPI_TxGet) < SPI_CMD_TX_BUF_SIZE)
        {
            Command.SPI_TxBuffer[TxPut & (SPI_CMD_TX_BUF_SIZE -1)] = Data;
            TxPut++;
            Command.SPI_TxPut = TxPut; 
        }

		OS_RestoreFiqIrq(IState);	
#endif	
		if (Data == '\n' || Data == 0x1b){
			trySend = 1;
		}
		hal_uart_write_sw_fifo(CMD_UART_NUM, Data, trySend);
    }
	
	Command_SetPolling(Command.Polling);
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
	struct hal_uart_port *port;
#ifdef CONFIG_8266_AT_CMD
	Polling = COMMAND_MUST_POLL;
#endif
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		return;
	}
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

	port = hal_uart_get_port(CMD_UART_NUM);

    while(port->tx_get != port->tx_put)
    {
        uint32 IState;

		hal_TaskSuspendAll();
        IState = lmac_DisableIrq();
        hal_uart_try_send(CMD_UART_NUM);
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
			//wait too long break 16S
			if((pool_cnt%1600)==0){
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
	return hal_uart_get_tx_fifo(CMD_UART_NUM);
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
	int ret;
	
	hal_TaskSuspendAll();
    ret = hal_uart_read_byte(CMD_UART_NUM, (u8 *)pChar);
	hal_TaskResumeAll();

	if(ret == HAL_SUCCESS){
		return TRUE;	
	}
	else{
		return FALSE;
	}
}

NO_FLASH_IRQ_FUNC int Command_RxFifoFull()
{
	 return hal_uart_rx_fifo_full(CMD_UART_NUM);
}

NO_FLASH_IRQ_FUNC void Command_WriteRxFifo(char Data)
{

}

FLASH_FUNC2 int CMD_UART_RtsCts_Set(u8 flowCtl)
{
	hal_uart_rts_cts_set(CMD_UART_NUM, flowCtl);
	return 0;
}

FLASH_FUNC2 void CMD_UART_change_params(u32 rate, u8 data_len,  u8 stopbits, u8 parity)
{
	hal_uart_change_params(CMD_UART_NUM, rate, data_len, stopbits, parity);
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

#if defined(CONFIG_UART_ECHO) && (!ATCMD_SDIO_PRJ)
u32_t Uart_TSPT_Echo_flag = 1;
#else //CONFIG_UART_ECHO
u32_t Uart_TSPT_Echo_flag = 0;
#endif //CONFIG_UART_ECHO

u32_t Uart_TSPT_Echo_Input_flag = 1;
hal_mutex_t 		g_UART_TSPT_mutex;

extern 	struct iot_uart_param uart_user_params;


#ifdef CONFIG_AT_CMD_SUPPORT
u32_t Uart_TSPT_Enable_flag = 0;
char  UART_TSPT_RxStr[TSPT_RX_BUF_SIZE];
u32_t Uart_TSPT_buffer_len = 0;

extern BOOL IPMODE;
extern struct iot_uart_param uart_user_params;

extern void AT_socketmode_end();

/*
uart transparent tx,
this function can't be close by hal_uart_dbg_close
*/
FLASH_FUNC2 void UART_TSPT_Sendbuff(char *str,int num)
{
	int i=0;
	
	hal_wait_for_mutex(&g_UART_TSPT_mutex, HAL_SUSPEND);	
	Command_SetPolling(1);
	for(i = 0; i<num;i++) 
	{
		 char ch;
		 ch = *str;
		 
		 if (ch == '\n')
		 {
			 Command_Putc('\r');
		 }
         //iot_printf("ch = %c \n",ch);

		 Command_Putc(ch);

		 str++;
		 if (ch == '\n')
		 {
			 break;
		 }
	}
	Command_SetPolling(0);
	hal_release_mutex(&g_UART_TSPT_mutex);
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		SDIO_AT_Cmd_Send();
	}
#endif
}
/*
uart transparent string,
this function can't be close by hal_uart_dbg_close
*/
FLASH_FUNC2 void UART_TSPT_SendStr(const char *str)
{
	hal_wait_for_mutex(&g_UART_TSPT_mutex, HAL_SUSPEND);
	Command_SetPolling(1);
	
	for (;;)
	{
		char ch;

		ch = *str;
		str++;
		
		if (ch == 0)
		{
			break;
		}

		if (ch == '\n')
		{
			Command_Putc('\r');

		}

	    Command_Putc(ch);

	}

	Command_SetPolling(0);
	hal_release_mutex(&g_UART_TSPT_mutex);
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		SDIO_AT_Cmd_Send();
	}
#endif
}

FLASH_FUNC2 void UART_SendString(const char *fmt, ...)
{
	va_list args;
	
	hal_wait_for_mutex(&g_UART_TSPT_mutex, HAL_SUSPEND);
	Command_SetPolling(1);
	va_start(args, fmt);
	command_vprintf(fmt, args);
	va_end(args);
	Command_SetPolling(0);
	hal_release_mutex(&g_UART_TSPT_mutex);
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		SDIO_AT_Cmd_Send();
	}
#endif
}

FLASH_FUNC2 void UART_DIRECT_Sendbuff(char *buf, int num)
{
	int i=0;

	hal_wait_for_mutex(&g_UART_TSPT_mutex, HAL_SUSPEND);
	Command_SetPolling(1);
	for(i = 0; i<num;i++) 
	{
		 char ch;
		 ch = *buf;
		 Command_Putc(ch);
		 buf++;
	}
	Command_SetPolling(0);
	hal_release_mutex(&g_UART_TSPT_mutex);
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		SDIO_AT_Cmd_Send();
	}
#endif
}

FLASH_FUNC2 void UART_TSPT_SendData(char *header, int headerLen, char *data, int dataLen, char *tailer, int tailerLen)
{
	int i=0;

	hal_wait_for_mutex(&g_UART_TSPT_mutex, HAL_SUSPEND);

	for(i = 0; i<headerLen;i++) 
	{
		 Command_Putc(header[i]);
	}	
	for(i = 0; i<dataLen;i++) 
	{
		 Command_Putc(data[i]);
	}	
	for(i = 0; i<tailerLen;i++) 
	{
		 Command_Putc(tailer[i]);
	}

	hal_release_mutex(&g_UART_TSPT_mutex);
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		SDIO_AT_Cmd_Send();
	}
#endif
}

FLASH_FUNC2 int UART_TSPT_NetData_GetLine_Ex(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout)
{
	int index = 0;
	int timeoutTrue =(timeout * 1000) + ((10 * 1000000 / uart_user_params.uart_Baudrate) * TSPT_RxSize);
	char Ch;
	uint32 start = HAL_TIME_US();
	uint32 end;
	
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		return SDIO_AT_CMD_Wait_Data(Uart_TSPT_RxStr, (u32)TSPT_RxSize, (u32)timeout);
	}
#endif	

	while(index < (TSPT_RxSize))
	{
		if (!Command_ReadRxFifo(&Ch))
		{
        	end = HAL_TIME_US();
			if (((int)end - (int)start) > (timeoutTrue))
			{ 					
				break;
			}
			continue;
		}

		Uart_TSPT_RxStr[index] = Ch;
		index++;
	}
	return index;
}

FLASH_FUNC int UART_TSPT_NetData_GetLine_Dma(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout)
{
	int ret;
	
	volatile UINT32 *reg_addr;
	
	reg_addr = DMA_CHANNEL_REG_ADDR(DMAD_CHANNEL_UART_RX);

	//hal_uart_dbg_close();
	hal_uart_receive_dma(CMD_UART_NUM,Uart_TSPT_RxStr, TSPT_RxSize);
	
	hal_system_set_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
	ret = hal_pend_semaphore(&dma_sem[DMAD_CHANNEL_UART_RX],timeout);
	if (ret != 0)
	{
		TSPT_RxSize = TSPT_RxSize - HW_READ_REG(reg_addr+3);
	}
	hal_system_clear_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
	hal_global_int_en(CMD_UART_INTR_NUM);
	//hal_uart_dbg_open();
	iot_printf("uart dma wait end,ret=%d rx data[%s]%d\n",ret,Uart_TSPT_RxStr,TSPT_RxSize);
	hal_uart_dma_close(CMD_UART_NUM);
	UART_SendString("%d, %d, %.*s\n",ret, TSPT_RxSize, TSPT_RxSize, Uart_TSPT_RxStr);

	return TSPT_RxSize;
}


FLASH_FUNC2 int UART_TSPT_NetData_GetLine_PassThough(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout)
{
	int index = 0;
	char Ch;
	
#if ATCMD_SDIO_PRJ
	if(HOST_SDIO_INIT_DONE()){
		return SDIO_AT_CMD_Wait_Data(Uart_TSPT_RxStr, (u32)TSPT_RxSize, (u32)timeout*10);
	}
#endif

	while(index < (TSPT_RxSize))
	{
		if (!Command_ReadRxFifo(&Ch))
		{
			timeout--;
			if (timeout <= 0)
				break;
			hal_sleep(10);
			continue;
		}

		Uart_TSPT_RxStr[index] = Ch;
		index++;
	}
	return index;
}

FLASH_FUNC2 char * UART_TSPT_NetData_GetLine(void)
{
	unsigned	Count;
	

	Count = Uart_TSPT_buffer_len;;

	while(Count < (TSPT_RX_BUF_SIZE-1))
	{
		char Ch;

		if (!Command_ReadRxFifo(&Ch))
		{
			break;
		}
		UART_TSPT_RxStr[Count] = Ch;
		if ( (Ch == '\r') || (Ch == '\n') || (Count >= (TSPT_RX_BUF_SIZE-2)) )
		{
			//UART_TSPT_RxStr[Count] = 0;
			Uart_TSPT_buffer_len = 0;
			//OS_RestoreFiqIrq( IState);
			return UART_TSPT_RxStr;
		}
		Count++;
	}
	Uart_TSPT_buffer_len = Count;
	/*
	if(Uart_TSPT_buffer_len > 0)
	{
		 iot_printf("UART_TSPT_RxStr %s\n",UART_TSPT_RxStr);
	}
	*/
	return NULL;
}

FLASH_FUNC2 char * UART_ETF_KeyData_GetLine(void)
{
	unsigned	Count;
	

	Count = Uart_TSPT_buffer_len;;

	while(Count < (TSPT_RX_BUF_SIZE-1))
	{
		char Ch;

		if (!Command_ReadRxFifo(&Ch))
		{
			break;
		}
		UART_TSPT_RxStr[Count] = Ch;
		if ((Ch == '}') || (Ch == '\r') || (Ch == '\n') || (Count >= (TSPT_RX_BUF_SIZE-2)))
		{
			//UART_TSPT_RxStr[Count] = 0;
			Uart_TSPT_buffer_len = 0;
			//OS_RestoreFiqIrq( IState);
			return UART_TSPT_RxStr;
		}
		Count++;
	}
	Uart_TSPT_buffer_len = Count;
	return NULL;
}

void UART_all_Reset(void)
{
	hal_uart_all_reset();
}

void UART_PowerResume(void)
{
	hal_uart_power_resume();
}

void UART_PowerSuspend(void)
{
	hal_uart_power_suspend();
}	



/**************************************************************************
**
** NAME     atbm_uart_read
**
** PARAMETERS:  pData
**
** RETURNS:
**
** DESCRIPTION  Read a byte from the UART port.
**
** NOTES:       None.
**************************************************************************/


PRIVATE NO_FLASH_IRQ_FUNC int atbm_uart_tspt_rx(struct hal_uart_port *port)
{
	static u32 Uart_TSPT_exit =0;
	u32 rxGet;
	u8 data;

	rxGet = port->rx_get;

	while(rxGet < port->rx_put){
		data = port->rx_fifo[rxGet & (port->rx_fifo_size - 1)];
		if(data == '+'){
			Uart_TSPT_exit ++;
			if(Uart_TSPT_exit >= 3){
				//exit uart transparent mode
				 UART_TSPT_SendStr("+++a\n");
				
				 Command_ClearRxFifo();
				 Uart_TSPT_Enable_flag = 0;
				 AT_socketmode_end();
				 Uart_TSPT_exit= 0;
			}
		}
		else{
			Uart_TSPT_exit= 0;
		}
		rxGet ++;
	}
	return 0;
}

int atbm_uart_cmd_callback(void *port)
{
	if(Uart_TSPT_Enable_flag == 0)
	{
		Command_Recv_Callback((struct hal_uart_port *)port);
	}
	else if(Uart_TSPT_Enable_flag == 1)
	{
		atbm_uart_tspt_rx((struct hal_uart_port *)port);
	}

	return 0;
}

#endif //#ifdef CONFIG_AT_CMD_SUPPORT


