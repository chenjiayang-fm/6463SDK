/**************************************************************************************************************
 * altobeam iot uart driver file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "uart.h"
#include "app_AT_cmd.h"
#include "command.h"
#include "console.h"
#include "dmad.h"

#include "cli/uart.h"
extern  hal_semaphore_t dma_sem[DMAD_CHANNEL_MAX];

//if enable uart echo back 
#ifdef CONFIG_UART_ECHO
u32_t Uart_TSPT_Echo_flag = 1;
#else //CONFIG_UART_ECHO
u32_t Uart_TSPT_Echo_flag = 0;
#endif //CONFIG_UART_ECHO
#define WRITE_REG8(REG, value)		SET_FIELD(REG, BIT_MASK(7, 0), 0, (u8)value)

u32_t Uart_TSPT_Echo_Input_flag = 1;
hal_mutex_t 		g_UART_TSPT_mutex;

extern 	struct iot_uart_param uart_user_params;
#ifdef CONFIG_AT_CMD_SUPPORT

u32_t Uart_TSPT_Enable_flag = 0;
char  UART_TSPT_RxStr[TSPT_RX_BUF_SIZE];
u32_t Uart_TSPT_buffer_len = 0;

extern BOOL IPMODE;

extern void AT_socketmode_end();
struct hal_uart_port *hal_uart_get_port(u8 uart_no);
int hal_uart_receive_dma(u8 uart_no, u8 *data, u16 length);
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

	if(CMD_UART_NUM == CONSOLE_UART_NUM){
		Console_SendDataInIrq();
	}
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

	if(CMD_UART_NUM == CONSOLE_UART_NUM){
		Console_SendDataInIrq();
	}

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

	if(CMD_UART_NUM == CONSOLE_UART_NUM){
		Console_SendDataInIrq();
	}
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

	if(CMD_UART_NUM == CONSOLE_UART_NUM){
		Console_SendDataInIrq();
	}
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
}

FLASH_FUNC void hal_uart_dma_close(u8 uart_no)
{	
	volatile UINT32 *reg_addr;
	
	struct hal_uart_port *port = NULL;


	reg_addr = DMA_CHANNEL_REG_ADDR(DMAD_CHANNEL_UART_RX);
	OUT32(reg_addr, 0);
	
	port = hal_uart_get_port(uart_no);
	WRITE_REG8(port->regs->REG2.FCR,
					 ( UARTC_FCR_FIFO_EN	 |
					  UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));
}

FLASH_FUNC void hal_uart_dma_clear_fifo(u8 uart_no)
{	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);
	/* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
	//OUT8((u32)port->regs  + UARTC_FCR_OFFSET,
	
	WRITE_REG8(port->regs->REG2.FCR,
			(UARTC_FCR_FIFO_EN |
			 UARTC_FCR_RFIFO_RESET | 
			 UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));
}
/*
FLASH_FUNC void UART_TSPT_EnableDma(void)
{
	atcuart100_reg_p uart_p = (atcuart100_reg_p) ;
	uart_p->iir_fcr =( 0<<TX_SLIP_LEN|//set slip tx length
					   0<<TX_SLIP_START|
					   0<<SLIP_MODE    |
					   0<<RX_FIFO_TH   |
					   3<<TX_FIFO_TH   |
					   1<<DMA_ENA	   |	
					   1<<FIFO_ENA	  );
    uart_p->ier_dlm  = 1<<4 ;
}*/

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
	iot_printf("uart dma wait end,ret=%d rxdata[%x %x %x %x ]%d\n",ret,Uart_TSPT_RxStr[0],Uart_TSPT_RxStr[1],
				Uart_TSPT_RxStr[2],Uart_TSPT_RxStr[3],TSPT_RxSize);
	hal_uart_dma_close(CMD_UART_NUM);
	UART_SendString("%d, %d, %.*s\n",ret, TSPT_RxSize, TSPT_RxSize, Uart_TSPT_RxStr);

	return TSPT_RxSize;
}

FLASH_FUNC2 int UART_TSPT_NetData_GetLine_Ex(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout)
{
	int index = 0;
	int timeoutTrue =(timeout * 1000) + ((10 * 1000000 / uart_user_params.uart_Baudrate) * TSPT_RxSize);
	char Ch;
	uint32 start = HAL_TIME_US();
	uint32 end;
	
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

FLASH_FUNC2 int UART_TSPT_NetData_GetLine_PassThough(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout)
{
	int index = 0;
	char Ch;
	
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
PRIVATE NO_FLASH_IRQ_FUNC int atbm_uart_read(uint8 * pData)
{
	if(CMD_UART(is_have_rx)()) 
	{
		*pData = CMD_UART(get_char)();
		if((Uart_TSPT_Echo_flag == 1) && CMD_UART(is_can_tx)())
		{
			CMD_UART(put_char)(*pData);
		}
		//let os not goto sleep  immediately 
		//wakeup 10 second
		CMD_UART(PowerSave_Later)();
		return TRUE;
	}
	return FALSE;
}


PRIVATE NO_FLASH_IRQ_FUNC void atbm_uart_tspt_rx(void)
{
	static uint32 Uart_TSPT_exit = 0;;

	while (Command_RxFifoFull() == 0) {
		uint8 Data;

		if (!atbm_uart_read(&Data)) {
			break;
		}
		Command_WriteRxFifo(Data);
		//at cmd "+++"  is used to exit uart transparent mode
		if (Data == '+') {
			Uart_TSPT_exit++;
			if (Uart_TSPT_exit >= 3) {
				//exit uart transparent mode
				UART_TSPT_SendStr("+++a\n");

				Command_ClearRxFifo();
				//memset(Console.RxBuffer, 0, sizeof(Console.RxBuffer));
				Uart_TSPT_Enable_flag = 0;
				AT_socketmode_end();
				Uart_TSPT_exit = 0;
			}
		}
		else {
			Uart_TSPT_exit = 0;
		}
		if ((Data == '\n') || (Data == '\r') || (Data == '\t')) {
			break;
		}
	}
}

NO_FLASH_IRQ_FUNC PRIVATE void atbm_uart_rxhander()
{
	if (Uart_TSPT_Enable_flag == 0) {
		Command_ReadDataInIrq();
	}
	else if (Uart_TSPT_Enable_flag == 1) {
		atbm_uart_tspt_rx();
	}
}


NO_FLASH_IRQ_FUNC PRIVATE void atbm_uart_txhander()
{    
    CMD_UART(TxCmdEmptyIrqHandler)(0);
}
#endif //#ifdef CONFIG_AT_CMD_SUPPORT

NO_FLASH_IRQ_FUNC NORELOC PRIVATE void atbm_uart_console_hander(unsigned Priority)
{

	if(CONSOLE_UART(is_have_rx)()) 
	{
		CONSOLE_UART(RxTriggerIrqHandler)(0);
	}

	if(CONSOLE_UART(is_can_tx)())
	{
		CONSOLE_UART(TxEmptyIrqHandler)(0);
	}

}

NO_FLASH_IRQ_FUNC NORELOC PRIVATE void atbm_uart_cmd_hander(unsigned Priority)
{
#ifdef CONFIG_AT_CMD_SUPPORT
	uint8 regdata;
	regdata = CMD_UART(read_IIR)();

#if DRIVER_NEW_FEATURE_TEST
	uart_rx_fifo_test_check_irq(regdata);
#endif

	if (CMD_UART(is_real_have_rx)(regdata))
	{
		if(CMD_UART(is_have_rx)())
		{
			atbm_uart_rxhander();
		}else
		{
			CMD_UART(fifo_restart)(regdata);
		}
	}

	//if (CMD_UART(is_real_can_tx)(regdata))
	//{
		if(CMD_UART(is_can_tx)())
		{
			atbm_uart_txhander();
		}
	//}

	if(CMD_UART_NUM == CONSOLE_UART_NUM)
#endif //#ifdef CONFIG_AT_CMD_SUPPORT
	{
		if(CONSOLE_UART(is_can_tx)())
		{
			CONSOLE_UART(TxEmptyIrqHandler)(0);
		}
	}
}

NO_FLASH_IRQ_FUNC NORELOC  void atbm_uart_general_hander(unsigned Priority)
{
	uint32 irqSource;

	irqSource = HW_READ_REG(WIFI_2ND_INT_SOURCE_ADDR);
	#if (FPGA == 1)
	if (irqSource & UART1_2ND_INT)
	{
		extern void UART1_IrqHandler(unsigned Priority);
		UART1_IrqHandler(Priority);
	}
	#endif
	if (CMD_UART_NUM != CONSOLE_UART_NUM)
	{
	#ifdef CONFIG_AT_CMD_SUPPORT
		if (irqSource & CMD_UART_INT)
		{
			atbm_uart_cmd_hander(Priority);
		}
	#endif
		if (irqSource & CONSOLE_UART_INT)
		{
			atbm_uart_console_hander(Priority);
		}
	}
	else if (irqSource & CMD_UART_INT)
	{
		atbm_uart_cmd_hander(Priority);
	}
}


FLASH_FUNC2 PUBLIC void CMD_UART_INTR_En(uint8 en)
{
	UART_SW_RTS_Set(!en);

	if(en)
		hal_global_int_en(CMD_UART_INTR_NUM);
	else 
		hal_global_int_dis(CMD_UART_INTR_NUM);
}

FLASH_FUNC2 PUBLIC void CMD_UART_Init()
{
	CMD_UART(Init)(USE_IO1_0_UART);
}
FLASH_FUNC2 PUBLIC int CMD_UART_Send(uint8 Data)
{
	return CMD_UART(Send)(Data);
}
PUBLIC FLASH_FUNC2 int CMD_UART_Recv(uint8 * pData)
{
	return CMD_UART(Recv)(pData);
}
FLASH_FUNC2 void CMD_UART_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity)
{
	CMD_UART(change_params)(rate, data_len, stopbits, parity);
}
NORELOC FLASH_FUNC2  int CMD_UART_set_baudrate(unsigned long baudrate)
{
	return CMD_UART(set_baudrate)(baudrate);
}
NOCACHE_NOFLASH_FUNC int CMD_UART_GET_INTR_NUM()
{
	return CMD_UART_INTR_NUM;
}

FLASH_FUNC2 PUBLIC void CONSOLE_UART_Init()
{
	CONSOLE_UART(Init)(USE_IO1_0_UART);
}
FLASH_FUNC2 PUBLIC int CONSOLE_UART_Send(uint8 Data)
{
	return CONSOLE_UART(Send)(Data);
}
PUBLIC FLASH_FUNC2 int CONSOLE_UART_Recv(uint8 * pData)
{
	return CONSOLE_UART(Recv)(pData);
}

PUBLIC FLASH_FUNC2 int CONSOLE_UART_is_tx_empty(void)
{
	return CONSOLE_UART(is_tx_empty)();
}


NOCACHE_NOFLASH_FUNC void CONSOLE_UART_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity)
{
	CONSOLE_UART(change_params)(rate, data_len, stopbits, parity);
}
NORELOC FLASH_FUNC2  int CONSOLE_UART_set_baudrate(unsigned long baudrate)
{
	return CONSOLE_UART(set_baudrate)(baudrate);
}

NOCACHE_NOFLASH_FUNC int CONSOLE_UART_GET_INTR_NUM()
{
	return CONSOLE_UART_INTR_NUM;
}
//disable all uart
//set this all uart will not running
void UART_all_Reset()
{
	//reset uart 1/2
	HW_WRITE_REG_BIT(SMU_BASE+0x74,20,19,3);
	HW_WRITE_REG_BIT(SMU_BASE+0x74,20,19,0);
    //if want to used uart 1/2 need set bitxx=1 ,this will set default in uartx_init()
    //uart1 bit19
    //uart2 bit20
}
#ifdef CONFIG_AT_CMD_SUPPORT
extern struct iot_uart_param uart_user_params;
#endif
NOCACHE_NOFLASH_FUNC PUBLIC void atbm_uart0_init(void)
{
	hal_global_int_dis(CONSOLE_UART_INTR_NUM);
	CONSOLE_UART_Init();
	if(CMD_UART_NUM != CONSOLE_UART_NUM){
#ifdef CONFIG_AT_CMD_SUPPORT
		Command_Init();
#endif
	}
	UART_change_params(uart_user_params.uart_Baudrate,
						uart_user_params.uart_DataBits, 
						uart_user_params.uart_StopBits,
						uart_user_params.uart_Parity);
	CMD_UART(RtsCts_Set)(uart_user_params.flow_ctl);
	hal_register_isr(CONSOLE_UART_INTR_NUM,atbm_uart_general_hander,NULL);
	hal_global_int_en(CONSOLE_UART_INTR_NUM);

	return;
}



int uart_write_hw_fifo_dma(struct hal_uart_port *port, u8 *data, u16 length)
{
	uint32 regVlaue;
	//uint32 			readyFlag = 0;
	volatile UINT32 *reg_addr;
    uint32 dma_control = 0;

#ifndef CFG_B2B_SIMU

    /* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
    WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
                    UARTC_FCR_RFIFO_RESET   | UARTC_FCR_TFIFO_RESET |
                    UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));

	WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET | UARTC_FCR_DMA_EN|
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));


    dma_control =  // DMA_CH_CTRL_SBINF(DMA_INF_IDX1)           |
                   // DMA_CH_CTRL_DBINF(DMA_INF_IDX1)         |
                    DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
                    DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_DMODE_HANDSHAKE         |
                    DMA_CH_CTRL_SRCADDR_INC             |
                    DMA_CH_CTRL_DSTADDR_FIX             |
                    DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_UART_TX)   |
                    DMA_CH_CTRL_INTABT              |
                    DMA_CH_CTRL_INTERR              |
                    DMA_CH_CTRL_INTTC               |
                    DMA_CH_CTRL_ENABLE,

        //dma set
        reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_UART_TX * 0x14));
        //if(((uint32)((u8 *)data)) < SRAM_ADDRESS)   {
        //    OUT32(reg_addr+1, (((uint32)((u8 *)data))|((uint32)0x10000000)));
        //}else{
            OUT32(reg_addr+1, data);
        //}    
        OUT32(reg_addr+2, (uint32)(&(port->regs->REG0.THR)));
        OUT32(reg_addr+3, length); //no need to dma transfer more than real length
        OUT32(reg_addr,  dma_control); 
        iot_printf("dma_base_addr:0x%x dma_control :0x%x data:0x%x\n", reg_addr, dma_control, data);

#if 0
	if (port->tx_fifo_cnt > 8)
	{
	    if (uart_is_can_tx(port) == 0){  
	    	//enable tx empty interrupt
			u8 regdata = READ_REG8(port->regs->REG1.IER);
			OUT8(port->regs->REG1.IER, regdata | UARTC_IER_THRE);
	         /* The caller has to try again */
	        return HAL_FAILURE;
	    }
		port->tx_fifo_cnt = 0;
	}
	
    uart_put_char(port, data);  
	port->tx_fifo_cnt ++;
	if (uart_is_can_tx(port) == 0)
	{  
    	//enable tx empty interrupt
		u8 regdata = READ_REG8(port->regs->REG1.IER);
		OUT8(port->regs->REG1.IER, regdata | UARTC_IER_THRE);
    }
    #endif
#else
     putchar(data);
#endif /*CFG_B2B_SIMU*/

    return HAL_SUCCESS;	
}

int uart_read_hw_fifo_dma(struct hal_uart_port *port, u8 *data, u16 length)
{
	uint32 regVlaue;
	//uint32 			readyFlag = 0;
	volatile UINT32 *reg_addr;
    uint32 dma_control = 0;
    uint32 dma_timer_addr = 0;
 
	//iot_printf("port->regs->REG2.FCR %x\n",&port->regs->REG2.FCR);
    /* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
	WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET | 
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));

	WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET | UARTC_FCR_DMA_EN|
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL1));
    
	//iot_printf("addr %x,data %x\n",&port->regs->REG2.FCR,(UARTC_FCR_FIFO_EN |
		//	 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET | UARTC_FCR_DMA_EN|
		//	 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));

    dma_control =  // DMA_CH_CTRL_SBINF(DMA_INF_IDX1)           | 
                   // DMA_CH_CTRL_DBINF(DMA_INF_IDX1)         |
                    DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
                    DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_SMODE_HANDSHAKE         |
                    DMA_CH_CTRL_SRCADDR_FIX             |
                    DMA_CH_CTRL_DSTADDR_INC             |
                    DMA_CH_CTRL_SRCREQ(DMAD_CHANNEL_UART_RX)   |
                    DMA_CH_CTRL_INTABT              |
                    DMA_CH_CTRL_INTERR              |
                    DMA_CH_CTRL_INTTC               |
                    DMA_CH_CTRL_ENABLE;

	//dma set
	reg_addr = DMA_CHANNEL_REG_ADDR(DMAD_CHANNEL_UART_RX);
	//reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_UART_RX * 0x14));
	OUT32(reg_addr+1, (uint32)(&(port->regs->REG0.RBR)));
	
	//iot_printf("addr %x,data %x\n",reg_addr+1, (uint32)(&(port->regs->REG0.RBR)));

	//if(((uint32)((u8 *)data)) < SRAM_ADDRESS)   {
	//	OUT32(reg_addr+2, (((uint32)((u8 *)data))|((uint32)0x10000000)));
	//}else{
		OUT32(reg_addr+2, data);
		//iot_printf("addr %x,data %x\n",reg_addr+2, (uint32)data);
	//}             
	OUT32(reg_addr+3, length); //no need to dma transfer more than real length
	//iot_printf("addr %x,data %x\n",reg_addr+3, (uint32)length);
	OUT32(reg_addr,  dma_control); 
	//iot_printf("addr %x,data %x\n",reg_addr, (uint32)dma_control);
 
					//0x202A8551
					//0x20028301
	/* OUT32(reg_addr, (0<<ATCDMAC100_CHCTRL_SRCWDTH_OFFSET) |
					(0<<ATCDMAC100_CHCTRL_SRCBRST_OFFSET)|//ATCDMAC100_CHCTRL_SRCBRST_MASK  // 1<<RX_FIFO_TH   |
					(0<<ATCDMAC100_CHCTRL_DSTWDTH_OFFSET) |
					(1<<ATCDMAC100_CHCTRL_SRCMODE_OFFSET)|
					(2<<ATCDMAC100_CHCTRL_SRCADDR_OFFSET)|
					(DMAD_CHANNEL_INPUT_UART<<ATCDMAC100_CHCTRL_SRCREQ_OFFSET)|
					(1 << ATCDMAC100_CHCTRL_INTABT_OFFSET) |
					(1 << ATCDMAC100_CHCTRL_INTERR_OFFSET) |
					(0 << ATCDMAC100_CHCTRL_INTTC_OFFSET) |
					1);  */
	dma_timer_addr = DMAC_BASE + 0x10 + (DMAD_CHANNEL_UART_RX*4);
	/*
8.2.2.1	Time interval register（offset 0x38）
Name	Bit	Type	Description	Reset
Reserved	31:8	-	-	0
Time interval	7:0	W/R	计时粒度控制，单位DMA clk；
计时的时钟周期为Time interval+1	8’d79

8.2.2.2	Channel N timer config register（offset 0x10）
Name	Bit	Type	Description	Reset
Reserved	31:17	-	-	0
Timer_en	16	W/R	本channel的timer使能控制，1为使能	0
Timer config	15:0	W/R	本channel的timer参数，按照time interval计时。当计时器计数到该参数时timeout；
Timeout（DMAclk数）=（Timer config+1）*（Time interval+1）	16’h0
DMA channel1~ channel7的timer config寄存器功能定义域channel0一致，地址如下：
DMA channel1 timer config register（offset 0x14）
DMA channel2 timer config register（offset 0x18）
DMA channel3 timer config register（offset 0x1c）
DMA channel4 timer config register（offset 0x20）
DMA channel5 timer config register（offset 0x24）
DMA channel6 timer config register（offset 0x28）
DMA channel7 timer config register（offset 0x2c）
	*/
	OUT32((DMAC_BASE+0x38), 0xfff); 
    OUT32(dma_timer_addr,  0x1ffff); // BIT(16)|0xffff
//	OUT32(dma_timer_addr,   BIT(16)|100000);//10000=512ms
	
	iot_printf("dma_timer_addr:0x%x,time %d,length %d\n", dma_timer_addr,HAL_TIME_US(),length);
	iot_printf("dma_base_addr:0x%x dma_control :0x%x data:0x%x\n", reg_addr, dma_control, data);
	hal_global_int_dis(CONSOLE_UART_INTR_NUM);
    return HAL_SUCCESS;	
}

struct hal_uart_port uart_port[3];
struct hal_uart_port *hal_uart_get_port(u8 uart_no)
{
	return  &uart_port[uart_no];
}

int hal_uart_send_dma(u8 uart_no, u8 *data, u16 length)
{
	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_write_hw_fifo_dma(port, data, length);
	}
	else{
		return HAL_FAILURE;
	}
}
int hal_uart_receive_dma(u8 uart_no, u8 *data, u16 length)
{
	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_read_hw_fifo_dma(port, data, length);
	}
	else{
		return HAL_FAILURE;
	}
}
//
//这个函数只能调用一次,因为dma_sem 只能初始化一次,
//
void hal_uart_dma_init(u8 uart_no)
{
	uart_port[0].regs = APB_UART_REGS;
	uart_port[1].regs = APB_UART_REGS_2;
	uart_port[2].regs = APB_UART_REGS_3;

   /*rhea DMA mapping    
         0x1610013c
          dma_bit0_sel    13:9
          dma_bit1_sel    18:14
          dma_bit2_sel    23:19
          dma_bit3_sel    28:24
          0x161001B0
          dma_bit4_sel    4:0
          dma_bit5_sel    9:5
          dma_bit6_sel    14:10
          dma_bit7_sel    19:15
          5'd2 :  spi2_tx
          5'd3 :  spi2_rx
          
          5'd10:  uart1_tx
          5'd11:  uart1_rx
          5'd12:  uart2_tx
          5'd13:  uart2_rx
          5'd14:  uart3_tx
          5'd15:  uart3_rx
          */  
     // HW_WRITE_REG_BIT(0x1610013c, 28, 24, 3);//DMA req select   dma_bit3_sel-->set spi2_rx input     
     // HW_WRITE_REG_BIT(0x161001B0,   4, 0, 2);  //DMA req select  dma_bit4_sel-->set spi2_tx output
   //DMA channel select.
    if(uart_no == UART_1){ 
		dma_dev_map(AHB_REQN_UART1_RX,DMAD_CHANNEL_UART_RX);
		dma_dev_map(AHB_REQN_UART1_TX,DMAD_CHANNEL_UART_TX);
       //HW_WRITE_REG_BIT(0x161001B0, 9, 5,   0x0a);     //DMA req select  dma_bit5_sel-->set uart1_tx output
       // HW_WRITE_REG_BIT(0x161001B0, 14,10, 0x0b);       //DMA req select  dma_bit6_sel-->set uart1_rx output
    }
    else if(uart_no == UART_2){		
		dma_dev_map(AHB_REQN_UART2_RX,DMAD_CHANNEL_UART_RX);
		dma_dev_map(AHB_REQN_UART2_TX,DMAD_CHANNEL_UART_TX);
       // HW_WRITE_REG_BIT(0x161001B0, 9, 5,   0x0c);     //DMA req select  dma_bit5_sel-->set uart2_tx output
       // HW_WRITE_REG_BIT(0x161001B0, 14,10, 0x0d);       //DMA req select  dma_bit6_sel-->set uart2_rx output
		iot_printf("DMA select UART2-->DMA chan 5-6");
    }
	else if(uart_no == UART_3){		
		dma_dev_map(AHB_REQN_UART3_RX,DMAD_CHANNEL_UART_RX);
		dma_dev_map(AHB_REQN_UART3_TX,DMAD_CHANNEL_UART_TX);
       // HW_WRITE_REG_BIT(0x161001B0, 9, 5,   0x0e);     //DMA req select  dma_bit5_sel-->set uart3_tx output
       // HW_WRITE_REG_BIT(0x161001B0, 14,10, 0x0f);       //DMA req select  dma_bit6_sel-->set uart3_rx output
	}

	// //initial uart dma	
    Atbm_Dma_init(DMAD_CHANNEL_UART_RX, NULL);    
    Atbm_Dma_init(DMAD_CHANNEL_UART_TX, NULL);
	
	
	// if(hal_create_semaphore(&dma_sem[DMAD_CHANNEL_UART_RX], 0, 1) == HAL_FAILURE){
	// 	iot_printf("dma creat_semaphore fail\n");
	// 	return;
	// }
}

FLASH_FUNC PUBLIC void atbm_uart0_init_once(void)
{
	HW_WRITE_REG_BIT(PWR_SMU_INT_PATH, 18, 16, 3);	//connect irq to wifi cpu
	hal_global_int_dis(CONSOLE_UART_INTR_NUM);
	if(CMD_UART_NUM != CONSOLE_UART_NUM){
#ifdef CONFIG_AT_CMD_SUPPORT
		Command_Init();
#endif
	}
	UART_change_params(iot_boot_volatile_sect.uart_param.uart_Baudrate,
				iot_boot_volatile_sect.uart_param.uart_DataBits, 
				iot_boot_volatile_sect.uart_param.uart_StopBits,
				iot_boot_volatile_sect.uart_param.uart_Parity);
	CMD_UART(RtsCts_Set)(iot_boot_volatile_sect.uart_param.flow_ctl);
	hal_register_isr(CONSOLE_UART_INTR_NUM,atbm_uart_general_hander,NULL);
	hal_global_int_en(CONSOLE_UART_INTR_NUM);

	return;
}
