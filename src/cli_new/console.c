#include "hal.h"
#include "uart_new/uart.h"
#include "console.h"
#include "command.h"
#include "wifi_api.h"


#if (USE_HI_SDIO)
#include "wsm_api.h"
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

#if(CMD_UART_NUM != CONSOLE_UART_NUM)
DTCM_ZI uint8 console_tx_buf[CONSOLE_TX_BUF_SIZE];
DTCM_ZI uint8 console_rx_buf[CONSOLE_RX_BUF_SIZE];
#endif

extern uint8 cmd_tx_buf[CMD_TX_BUF_SIZE];
extern uint8 cmd_rx_buf[CMD_RX_BUF_SIZE];

#if (FPGA == 1)
DTCM_ZI uint8 fpga_tx_buf[32];
DTCM_ZI uint8 fpga_rx_buf[32]; 
#endif


#if defined(CONFIG_OS_FREERTOS)
	extern unsigned long OSIntNesting;
#endif

extern int Console_SendDataInIrq(void);


#if (USE_HI_SDIO)
extern void HiSdio_ProgOutput(HI_MSG_HDR *pMsg);
extern HI_MSG_HDR * HiMsg_RequestIndBuf(unsigned Size);
extern int HiMsg_IndBufRemainCount(void);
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


NORELOC PUBLIC  FLASH_FUNC void Console_Init(void)
{

	hal_uart_config_t config;
	
#if (USE_CONSOLE_UART)
#if(CMD_UART_NUM != CONSOLE_UART_NUM)
	config.uart_mode = CONSOLE_UART_MODE;
	config.gpio_local = CONSOLE_UART_DUAL;
	config.tx_fifo_size = CONSOLE_TX_BUF_SIZE;
	config.rx_fifo_size = CONSOLE_RX_BUF_SIZE;
	config.tx_fifo = console_tx_buf;
	config.rx_fifo = console_rx_buf;
#else
	config.uart_mode = CONSOLE_UART_MODE;
	config.gpio_local = CONSOLE_UART_DUAL;
	config.tx_fifo_size = CMD_TX_BUF_SIZE;
	config.rx_fifo_size = CMD_RX_BUF_SIZE;
	config.tx_fifo = cmd_tx_buf;
	config.rx_fifo = cmd_rx_buf;
#endif
	hal_uart_init(CONSOLE_UART_NUM, &config);
#endif

#if (USE_HI_SDIO)
	memset(&print_Info, 0, sizeof(print_Info));
	print_Info.timer = System_timer_malloc(Dbg_Push_Print,NULL);
#endif //#if (USE_HI_SDIO)
}

NORELOC RAM_PATCH FLASH_FUNC PUBLIC void Console_Putc(uint8 Data)
{
	u8 trySend = 0;

#if (USE_HI_SDIO)
	if (DbgPrint2Host(Data, &Console))
		return;
#endif //#if (USE_HI_SDIO)
#if (MOD_PHY_ETF_SUPPORT == 0)	
#if LMAC_DBG_UPLOAD_HMAC
extern int ITCM_PRI2_FLASH_FUNC LMACtoUMAC_DbgPrint2HostInd(uint8 character, void *pvConsole);
	if(LMACtoUMAC_DbgPrint2HostInd(Data, (void *)&Console))
		return ;
#endif //#if LMAC_DBG_UPLOAD_HMAC
#endif// (MOD_PHY_ETF_SUPPORT == 1)	
#ifdef CFG_B2B_SIMU

    putchar(Data); 

#elif (USE_CONSOLE_UART)

    if(Console.Polling)
    {
		while(hal_uart_write_hw_fifo(CONSOLE_UART_NUM, Data) != HAL_SUCCESS)
		{
		}
    }
    else
    {
 		if (Data == '\n')
 		{
			trySend = 1;
		}
		hal_uart_write_sw_fifo(CONSOLE_UART_NUM, Data, trySend);		
    }
#endif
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
	struct hal_uart_port *port;

	//add this for polling func called by [recursive function]
	if(Console.Polling == Polling)
		return;
	
	
    if (Polling)
    {
		uint32 start = HAL_TIME_US();
		uint32 end;
		int loop =0;

		port = hal_uart_get_port(CONSOLE_UART_NUM);
		
	    while(port->tx_get != port->tx_put)
        {
        	
	   	   if(!force && hal_os_softIrq_check())
		     break;
            //uint32 IState;
            hal_global_int_dis(port->uart_irq_no);
			loop++;
           // IState = lmac_DisableIrq();
		    ret = hal_uart_try_send(CONSOLE_UART_NUM);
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
           	hal_global_int_en(port->uart_irq_no);
			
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
	return hal_uart_get_tx_fifo(CONSOLE_UART_NUM);
}


NO_FLASH_IRQ_FUNC PUBLIC int CONSOLE_UART_is_tx_empty(void)
{
	return hal_uart_is_tx_empty(CONSOLE_UART_NUM);
}

NO_FLASH_IRQ_FUNC PUBLIC int Console_SendDataInIrq(void)
{
	return hal_uart_try_send(CONSOLE_UART_NUM);
}

FLASH_FUNC2 PUBLIC void CONSOLE_UART_Init()
{
	hal_uart_config_t config;

#if(CMD_UART_NUM != CONSOLE_UART_NUM)
	config.uart_mode = CONSOLE_UART_MODE;
	config.gpio_local = CONSOLE_UART_DUAL;
	config.tx_fifo_size = CONSOLE_TX_BUF_SIZE;
	config.rx_fifo_size = CONSOLE_RX_BUF_SIZE;
	config.tx_fifo = console_tx_buf;
	config.rx_fifo = console_rx_buf;
#else
	config.uart_mode = CONSOLE_UART_MODE;
	config.gpio_local = CONSOLE_UART_DUAL;
	config.tx_fifo_size = CMD_TX_BUF_SIZE;
	config.rx_fifo_size = CMD_RX_BUF_SIZE;
	config.tx_fifo = cmd_tx_buf;
	config.rx_fifo = cmd_rx_buf;
#endif
	hal_uart_init(CONSOLE_UART_NUM, &config);
}
FLASH_FUNC2 PUBLIC int CONSOLE_UART_Send(uint8 Data)
{
	return hal_uart_write_hw_fifo(CONSOLE_UART_NUM, Data);
}

#if (USE_CMD_LINE_0)
PUBLIC FLASH_FUNC int Console_ClearRxFifo()
{
    hal_uart_clear_rx_fifo(CONSOLE_UART_NUM);
	
    return TRUE;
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
	int ret;
	
    ret = hal_uart_read_byte(CONSOLE_UART_NUM, (u8 *)pChar);
	if(ret == HAL_SUCCESS){
		return TRUE;	
	}
	else{
		return FALSE;
	}

}

#endif //USE_CMD_LINE

#ifdef CONFIG_AT_CMD_SUPPORT
extern struct iot_uart_param uart_user_params;
#endif

int atbm_uart_console_callback(void *port)
{
	u8 data;
	while(hal_uart_read_byte(CONSOLE_UART_NUM, (u8 *)&data) == HAL_SUCCESS);
	return data;
}

NOCACHE_NOFLASH_FUNC PUBLIC void atbm_uart0_init(void)
{
#ifdef CONFIG_AT_CMD_SUPPORT
	hal_global_int_dis(DEV_INT_NUM_UART);
	Command_Init();
	hal_uart_rx_callback_register(CMD_UART_NUM, atbm_uart_cmd_callback);
	hal_uart_change_params(CMD_UART_NUM, uart_user_params.uart_Baudrate, uart_user_params.uart_DataBits, 
							uart_user_params.uart_StopBits, uart_user_params.uart_Parity);
	hal_uart_rts_cts_set(CMD_UART_NUM, uart_user_params.flow_ctl);
#endif
#ifdef CONFIG_AT_CMD_SUPPORT
	if(CMD_UART_NUM != CONSOLE_UART_NUM)
#endif
	{
		Console_Init();
		hal_uart_rx_callback_register(CONSOLE_UART_NUM, atbm_uart_console_callback);
	}
}

FLASH_FUNC PUBLIC void atbm_uart0_init_once(void)
{
	//iot_printf("deafult %d \n",CMD_UART_INTR_NUM);
	hal_global_int_dis(CONSOLE_UART_INTR_NUM);
	if(CMD_UART_NUM != CONSOLE_UART_NUM){	
#ifdef CONFIG_AT_CMD_SUPPORT
		hal_global_int_dis(CMD_UART_INTR_NUM);
		Command_Init();
		hal_uart_change_params(CMD_UART_NUM, iot_boot_volatile_sect.uart_param.uart_Baudrate,
						iot_boot_volatile_sect.uart_param.uart_DataBits, 
						iot_boot_volatile_sect.uart_param.uart_StopBits,
						iot_boot_volatile_sect.uart_param.uart_Parity);
		hal_uart_rts_cts_set(CMD_UART_NUM, iot_boot_volatile_sect.uart_param.flow_ctl);
		hal_uart_rx_callback_register(CMD_UART_NUM, atbm_uart_cmd_callback);
	    hal_global_int_en(CMD_UART_INTR_NUM);
#endif //#ifdef CONFIG_AT_CMD_SUPPORT
		hal_uart_rx_callback_register(CONSOLE_UART_NUM, atbm_uart_console_callback);
		//iot_printf("\n\n# define CONFIG_UART_CMD_DEBUG please used other uart for ATCMD #\n\n");
	}
	else {	
		hal_uart_change_params(CONSOLE_UART_NUM, iot_boot_volatile_sect.uart_param.uart_Baudrate,
						iot_boot_volatile_sect.uart_param.uart_DataBits, 
						iot_boot_volatile_sect.uart_param.uart_StopBits,
						iot_boot_volatile_sect.uart_param.uart_Parity);

		hal_uart_rts_cts_set(CONSOLE_UART_NUM, iot_boot_volatile_sect.uart_param.flow_ctl);
		hal_uart_rx_callback_register(CONSOLE_UART_NUM, atbm_uart_cmd_callback);
	}
	hal_global_int_en(CONSOLE_UART_INTR_NUM);

	//iot_printf("USE NEW UART MODE--------------------\n");

	return;
}


