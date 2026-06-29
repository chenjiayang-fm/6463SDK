/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#ifndef __APP_UART_H__
#define  __APP_UART_H__


#ifndef CONFIG_UART_USE_NEW

#include "uart_sdk.h"

#define UART2    1


NORELOC void Console_Putc(uint8 Data);
NORELOC unsigned Console_TxBufferSpace(void);
NORELOC int Console_ReadRxFifo(char *pChar);
PUBLIC int Console_ClearRxFifo();
PUBLIC  void Console_SetPolling(int Polling);
int Console_RxFifoFull();
void Console_WriteRxFifo(char Data);
void  UART_all_Reset();


void UART1_Init(u32 use_io1_0);
int UART1_Send(uint8 Data);
int UART1_Recv(uint8 * pData);
int UART1_set_baudrate(unsigned long baudrate);
void UART1_PowerSave_Later();
int UART1_is_have_rx(void);
int UART1_is_can_tx(void);
int UART1_is_tx_empty(void);
int UART1_get_char(void);
void UART1_put_char(int ch);
void UART1_RtsCts_Set(unsigned char flowCtl);
void UART1_Rts_Set_Sw(bool val);
void UART1_TxEmptyIrqHandler(unsigned Priority);
void UART1_TxCmdEmptyIrqHandler(unsigned Priority);
void UART1_RxTriggerIrqHandler(unsigned Priority);
void UART1_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity);
void UART1_fifo_restart(uint8 iirData);
uint8 UART1_read_IIR(void);
int UART1_is_real_have_rx(uint8 regdata);
int UART1_is_real_can_tx(uint8 regdata);


void UART2_Init(u32 use_io1_0);
int UART2_Send(uint8 Data);
int UART2_Recv(uint8 * pData);
int UART2_set_baudrate(unsigned long baudrate);
void UART2_PowerSave_Later();
int UART2_is_have_rx(void);
int UART2_is_can_tx(void);
int UART2_is_tx_empty(void);
int UART2_get_char(void);
void UART2_put_char(int ch);
void UART2_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity);
void UART2_TxEmptyIrqHandler(unsigned Priority);
void UART2_RxTriggerIrqHandler(unsigned Priority);
void UART2_TxCmdEmptyIrqHandler(unsigned Priority);
void UART2_RtsCts_Set(unsigned char flowCtl);
void UART2_Rts_Set_Sw(bool val);
void UART2_fifo_restart(uint8 iirData);
uint8 UART2_read_IIR(void);
int UART2_is_real_have_rx(uint8 regdata);
int UART2_is_real_can_tx(uint8 regdata);

void UART3_Init(u32 use_io1_0);
int UART3_Send(uint8 Data);
int UART3_Recv(uint8 * pData);
int UART3_set_baudrate(unsigned long baudrate);
void UART3_PowerSave_Later();
int UART3_is_have_rx(void);
int UART3_is_can_tx(void);
int UART3_is_tx_empty(void);
int UART3_get_char(void);
void UART3_put_char(int ch);
void UART3_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity);
void UART3_TxEmptyIrqHandler(unsigned Priority);
void UART3_RxTriggerIrqHandler(unsigned Priority);
void UART3_TxCmdEmptyIrqHandler(unsigned Priority);
void UART3_RtsCts_Set(unsigned char flowCtl);
void UART3_Rts_Set_Sw(bool val);
void UART3_fifo_restart(uint8 iirData);
uint8 UART3_read_IIR(void);
int UART3_is_real_have_rx(uint8 regdata);
int UART3_is_real_can_tx(uint8 regdata);


#ifndef CONFIG_UART_CMD_DEBUG //cmd debug used the same uart

#ifdef UART1
#pragma message("====console/cmd==UART1=====")
#define CONSOLE_UART(func) UART1_##func
#define CMD_UART(func)     UART1_##func
#define CONSOLE_UART_INT   UART1_2ND_INT
#define CMD_UART_INT       UART1_2ND_INT
#define CONSOLE_UART_NUM   (1)
#define CMD_UART_NUM       (1)
#elif UART3
#pragma message("====console/cmd==UART3=====")
#define CONSOLE_UART(func) UART3_##func
#define CMD_UART(func)     UART3_##func
#define CONSOLE_UART_INT   UART3_2ND_INT
#define CMD_UART_INT       UART3_2ND_INT
#define CONSOLE_UART_NUM   (3)
#define CMD_UART_NUM       (3)
#else

#pragma message("====console/cmd==UART2=====")
#define CONSOLE_UART(func) UART2_##func
#define CMD_UART(func)     UART2_##func
#define CONSOLE_UART_INT   UART2_2ND_INT
#define CMD_UART_INT       UART2_2ND_INT
#define CONSOLE_UART_NUM   (2)
#define CMD_UART_NUM       (2)
#endif//#define UART1

#else //CONFIG_UART_CMD_DEBUG ////cmd debug used the diff uart

#if defined(CONFIG_SHENGTENG) || defined(CONFIG_UART_NUM_SWAP)
#pragma message("====console UART1/cmd UART2=====")
#define CONSOLE_UART(func) UART1_##func
#define CONSOLE_UART_INT   UART1_2ND_INT
#define CONSOLE_UART_NUM   (1)
#define CMD_UART(func)     UART2_##func
#define CMD_UART_INT       UART2_2ND_INT
#define CMD_UART_NUM       (2)
#else
#pragma message("====console UART2/cmd UART1=====")
#define CONSOLE_UART(func) UART2_##func
#define CONSOLE_UART_INT   UART2_2ND_INT
#define CONSOLE_UART_NUM   (2)
#define CMD_UART(func)     UART1_##func
#define CMD_UART_INT       UART1_2ND_INT
#define CMD_UART_NUM       (1)
#endif
#endif//#define CONFIG_UART_CMD_DEBUG

#define CMD_UART_INTR_NUM  DEV_INT_NUM_UART
#define CONSOLE_UART_INTR_NUM  DEV_INT_NUM_UART

void CMD_UART_Init();
int  CMD_UART_Recv(uint8 * pData);
int  CMD_UART_Send(uint8 Data);
int  CMD_UART_set_baudrate(unsigned long baudrate);
void CMD_UART_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity);
void CMD_UART_INTR_En(uint8 en);


void CONSOLE_UART_Init();
int  CONSOLE_UART_Recv(uint8 * pData);
int  CONSOLE_UART_Send(uint8 Data);
void CONSOLE_UART_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity);
void UART_TSPT_SendStr(const char *str);
void UART_TSPT_Sendbuff(char *str,int num);
void UART_DIRECT_Sendbuff(char *buf, int num);
char * UART_TSPT_NetData_GetLine(void);
void UART_TSPT_SendData(char  *header, int headerLen, char *data, int dataLen, char *tailer, int tailerLen);

//define the default uart port
#define      UART_Init                     CONSOLE_UART_Init 
#define      UART_Send                     CONSOLE_UART_Send                 
#define      UART_Recv                     CONSOLE_UART_Recv    
#define      UART_change_params            CMD_UART_change_params

//#define UART_SW_RTS_CTRL  1
#ifdef UART_SW_RTS_CTRL
#define      UART_SW_RTS_Set              CMD_UART(Rts_Set_Sw)
#else
#define      UART_SW_RTS_Set(a)
#endif

enum dma_uart_port{
    UART_1=0,
    UART_2=1,
    UART_3=2
};

typedef struct ATBM_UART_REGS
{
    u32 RESERVED0[5];          	//0x00 ~ 0x10          
	u32 DIV;					//0x14  
	u32 RESERVED1[2];			//0x18 0x1C
	union {	
		u32 RBR;
		u32 THR;
		u32 DLL;
	} REG0;						//0x20
	union {	
		u32 IER;
		u32 DLM;
	} REG1;						//0x24	
	union {	
		u32 IIR;
		u32 FCR;
		u32 PSR;
	} REG2;						//0x28	
	u32 LCR;					//0x2C
	u32 MCR;					//0x30
	union {	
		u32 LSR;
		u32 TST;
	} REG3;						//0x34		
	u32 MSR;					//0x38
	u32 SPR;					//0x3C
	u32 MDR;					//0x40
	u32 ACR;					//0x44
} ATBM_UART_REGS_T;

#define HAL_DMA_UART_PORT UART_2
typedef struct hal_uart_port{
	struct ATBM_UART_REGS volatile *regs; 
	int (*rx_callback) (void *port);
}hal_uart_port_t;


#else //CONFIG_UART_USE_NEW

#include "command.h"
#include "console.h"

#define CMD_UART_INTR_En(a) {;}

#endif//CONFIG_UART_USE_NEW


#endif //__APP_UART_H__
