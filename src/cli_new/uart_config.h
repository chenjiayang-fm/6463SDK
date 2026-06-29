
#ifndef __UART_CONFIG_H__
#define __UART_CONFIG_H__

#include "uart_new/uart.h"


#define USE_CMD_LINE     				1
#define USE_CONSOLE_UART				1
#define USE_POWER_SAVING				1
#define SYS_PWR_EVENT_HOST_WUP          0x00000001
#define SYS_PWR_EVENT_CMD_LINE_BUSY     0x00000020


#ifndef CONFIG_UART_CMD_DEBUG //cmd debug used the same uart

#ifdef UART1
#define CMD_UART_NUM		UART_1
#define CONSOLE_UART_NUM	UART_1

#define CMD_UART_INTR_NUM  DEV_INT_NUM_UART
#define CONSOLE_UART_INTR_NUM  DEV_INT_NUM_UART
#elif UART3
#define CMD_UART_NUM		UART_3
#define CONSOLE_UART_NUM	UART_3

#define CMD_UART_INTR_NUM  DEV_INT_NUM_UART
#define CONSOLE_UART_INTR_NUM  DEV_INT_NUM_UART
#else
#define CMD_UART_NUM		UART_2
#define CONSOLE_UART_NUM	UART_2
#define CMD_UART_INTR_NUM  		DEV_INT_NUM_UART
#define CONSOLE_UART_INTR_NUM  	DEV_INT_NUM_UART
#endif//#define UART1

#define CMD_UART_MODE		UART_DUAL_MODE
#define CONSOLE_UART_MODE	UART_DUAL_MODE


#define	CMD_UART_DUAL		UART_DUAL_LOCAL1	//GPIO	0 		1
#define	CONSOLE_UART_DUAL	UART_DUAL_LOCAL1


#else //CONFIG_UART_CMD_DEBUG ////cmd debug used the diff uart

#define CMD_UART_NUM		UART_1
#define CONSOLE_UART_NUM	UART_2

#define CMD_UART_INTR_NUM  		DEV_INT_NUM_UART
#define CONSOLE_UART_INTR_NUM  	DEV_INT_NUM_UART

#define CMD_UART_MODE		UART_QUAD_MODE
#define CONSOLE_UART_MODE	UART_DUAL_MODE
#define CMD_UART_DUAL		UART_DUAL_LOCAL2
#define CONSOLE_UART_DUAL	UART_DUAL_LOCAL1

#endif//#define CONFIG_UART_CMD_DEBUG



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
#ifdef CONFIG_8266_AT_CMD
#ifndef CMD_RX_BUF_SIZE
#define CMD_RX_BUF_SIZE            4096
#endif
#else	//CONFIG_8266_AT_CMD
#ifndef CMD_RX_BUF_SIZE
#define CMD_RX_BUF_SIZE            2048
#endif
#endif	//CONFIG_8266_AT_CMD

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




#endif

