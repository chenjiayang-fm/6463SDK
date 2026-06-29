
#ifndef __CONSOLE_H_
#define __CONSOLE_H_


#include "uart_config.h"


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


#define CONSOLE_UART(func) CONSOLE_UART_##func


//define the default uart port
#define  	UART_Init                  	CONSOLE_UART_Init 
#define    	UART_Send                  	CONSOLE_UART_Send                  
#define    	UART_change_params         	CMD_UART_change_params


void Console_Init(void);
void Console_Putc(uint8 Data);
void Console_SetPollingfunc(int Polling,bool force);
void Console_SetPolling(int Polling);
int Console_GetPolling();
int CONSOLE_UART_is_tx_empty(void);
int Console_SendDataInIrq(void);
void atbm_uart0_init(void);
void atbm_uart0_init_once(void);

#endif

