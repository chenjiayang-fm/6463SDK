/*
 * command.h
 *
 *  Created on: 2019-1-9
 *      Author: NANXIAOFENG
 */

#ifndef __COMMAND_H_
#define __COMMAND_H_

#include "uart_config.h"

typedef struct CMD_LOCAL_S
{
    int                 Polling;

#ifdef CONFIG_SPI_SLAVE_FUNC
	volatile uint32 	SPI_TxGet;
	uint32				SPI_TxPut;
	uint32				SPI_Indication;
	uint8				SPI_TxBuffer[SPI_CMD_TX_BUF_SIZE];
#endif
}CMD_LOCAL;


#define CMD_UART(func)     CMD_UART_##func

/*****************************************************************************/
/* UART Function Declarations                                                */
/*****************************************************************************/

void Command_Putc(uint8 Data);
unsigned Command_TxBufferSpace(void);
int Command_ReadRxFifo(char *pChar);
int Command_ClearRxFifo();
void Command_SetPolling(int Polling);
int Command_RxFifoFull();
void Command_WriteRxFifo(char Data);
int Command_PeekRxFifo(char *pChar);
int Command_RxFifoEmpte();
void Command_ReadDataInIrq(void);
void Command_Init(void);
void Command_SendDataInIrq(void); 
int CMD_UART_RtsCts_Set(u8 flowCtl);
void CMD_UART_change_params(u32 rate, u8 data_len,  u8 stopbits, u8 parity);

#ifdef CONFIG_SPI_SLAVE_FUNC
int Command_GetSPITxFifo(u8 *buf, int max_len);
int Command_GetSPIIndication(void);
#endif
void Command_SetIndication(void);
#endif /* COMMAND_H_ */

#ifdef CONFIG_AT_CMD_SUPPORT
void UART_TSPT_Sendbuff(char *str,int num);
void UART_TSPT_SendStr(const char *str);
void UART_SendString(const char *fmt, ...);
void UART_DIRECT_Sendbuff(char *buf, int num);
void UART_TSPT_SendData(char *header, int headerLen, char *data, int dataLen, char *tailer, int tailerLen);
int UART_TSPT_NetData_GetLine_Ex(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout);
int UART_TSPT_NetData_GetLine_PassThough(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout);
char * UART_TSPT_NetData_GetLine(void);
char * UART_ETF_KeyData_GetLine(void);
int atbm_uart_cmd_callback(void *port);
void UART_all_Reset(void);
void UART_PowerResume(void);
void UART_PowerSuspend(void);

#endif



