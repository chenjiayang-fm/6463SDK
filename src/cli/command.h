/*
 * command.h
 *
 *  Created on: 2019-1-9
 *      Author: NANXIAOFENG
 */

#ifndef COMMAND_H_
#define COMMAND_H_

//#include "lmac_os.h"
#if defined(CONFIG_ALI_OS) || defined(CONFIG_TUYA_YUN)


/*
 *  In buffering mode, the sender should check the buffer space before printing the line
 *  CMD_TX_BUF_SIZE must be power of 2
 */
#ifndef CMD_TX_BUF_SIZE
#define CMD_TX_BUF_SIZE            64 // good for printing 3 lines
#endif

/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/
/* If a script input file is used, a comment will be striped immediately.
 * Assuming a raw command has 25 bytes, 512 buffer size can handle 20 commands.
 * Yuo may define CONSOLE_RX_BUF_SIZE in sysconfig.h. It must be power of 2.
*/
#ifndef CMD_RX_BUF_SIZE
#define CMD_RX_BUF_SIZE            128
#endif
#else //free rtos CONFIG_ALI_OS
/*
 *  In buffering mode, the sender should check the buffer space before printing the line
 *  CMD_TX_BUF_SIZE must be power of 2
 */
#ifndef CMD_TX_BUF_SIZE
#define CMD_TX_BUF_SIZE            512 // good for printing 3 lines
#endif

#ifdef CONFIG_SPI_SLAVE_FUNC
#ifndef SPI_CMD_TX_BUF_SIZE
#define SPI_CMD_TX_BUF_SIZE            4096 // good for printing 3 lines
#endif
#endif

/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/
/* If a script input file is used, a comment will be striped immediately.
 * Assuming a raw command has 25 bytes, 512 buffer size can handle 20 commands.
 * Yuo may define CONSOLE_RX_BUF_SIZE in sysconfig.h. It must be power of 2.
*/
#if defined(CONFIG_8266_AT_CMD) || defined(CONFIG_SHENGTENG)
#ifndef CMD_RX_BUF_SIZE
#define CMD_RX_BUF_SIZE            4096
#endif
#else	//CONFIG_8266_AT_CMD
#ifndef CMD_RX_BUF_SIZE
#define CMD_RX_BUF_SIZE            2048
#endif
#endif	//CONFIG_8266_AT_CMD
#endif  //#ifdef CONFIG_ALI_OS

typedef struct CMD_LOCAL_S
{
    int                 Polling;
    volatile uint32     TxGet;
    volatile uint32     TxPut;
    uint8               TxBuffer[CMD_TX_BUF_SIZE];

    volatile uint32     RxPut;
    uint32              RxGet;
    uint8               LastChar;
    uint8               Padding[3];
    uint8               RxBuffer[CMD_RX_BUF_SIZE];
#ifdef CONFIG_SPI_SLAVE_FUNC
	volatile uint32 	SPI_TxGet;
	uint32				SPI_TxPut;
	uint32				SPI_Indication;
	uint8				SPI_TxBuffer[SPI_CMD_TX_BUF_SIZE];
#endif
}CMD_LOCAL;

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
#ifdef CONFIG_SPI_SLAVE_FUNC
int Command_GetSPITxFifo(u8 *buf, int max_len);
int Command_GetSPIIndication(void);
#endif
void Command_SetIndication(void);
#endif /* COMMAND_H_ */
