
#ifndef __UART_H__
#define __UART_H__

#include "type.h"

/*****************************************************************************
 * UARTx - AE210P Core APB
 ****************************************************************************/

#define APB_UART_REGS                  	(APB_BRG_ADDRESS+0x200000)
#define APB_UART_REGS_2          		(APB_BRG_ADDRESS+0x300000)
#define APB_UART_REGS_3          		(0x17600000)

/* Macros for specifying which UART to use. */
#define UARTC_NUM_DEVICES               2

/*****************************************************************************
 * UARTx - AE210P
 ****************************************************************************/
//#define BTUARTC_BASE                    0x00F03000 /* blue tooth UART */
#define UARTC_DIV_OFFSET                0x14 /* receiver biffer register */


/* UART register offsets (4~8-bit width) */
/* SD_LCR_DLAB == 0 */
#define UARTC_RBR_OFFSET                0x20 /* receiver biffer register */
#define UARTC_THR_OFFSET                0x20 /* transmitter holding register */
#define UARTC_IER_OFFSET                0x24 /* interrupt enable register */
#define UARTC_IIR_OFFSET                0x28 /* interrupt identification register */
#define UARTC_FCR_OFFSET                0x28 /* FIFO control register */
#define UARTC_LCR_OFFSET                0x2c /* line control regitser */
#define UARTC_MCR_OFFSET                0x30 /* modem control register */
#define UARTC_LSR_OFFSET                0x34 /* line status register */
#define UARTC_TST_OFFSET                0x34 /* testing register */
#define UARTC_MSR_OFFSET                0x38 /* modem status register */
#define UARTC_SPR_OFFSET                0x3c /* scratch pad register */

/* SD_LCR_DLAB == 0 */
#define UARTC_DLL_OFFSET                0x20 /* baudrate divisor latch LSB */
#define UARTC_DLM_OFFSET                0x24 /* baudrate divisor latch MSB */
#define UARTC_PSR_OFFSET                0x28 /* prescaler register */

#define UARTC_MDR_OFFSET                0x40 /* mode definition register */
#define UARTC_ACR_OFFSET                0x44 /* auxiliary control register */


/* IER Register (+0x04) */
#define UARTC_IER_RDR                   0x01 /* Data Ready Enable */
#define UARTC_IER_THRE                  0x02 /* THR Empty Enable */
#define UARTC_IER_RLS                   0x04 /* Receive Line Status Enable */
#define UARTC_CIER_MS                   0x08 /* Modem Staus Enable */
#define UARTC_IER_TMO_INT_EN            0x010 /* Timeout Interrupt Enable */

/* IIR Register (+0x08) */
#define UARTC_IIR_NONE                  0x01 /* No interrupt pending */
#define UARTC_IIR_RLS                   0x06 /* Receive Line Status */
#define UARTC_IIR_RDR                   0x04 /* Receive Data Ready */
#define UARTC_IIR_RTO                   0x0c /* Receive Time Out */
#define UARTC_IIR_THRE                  0x02 /* THR Empty */
#define UARTC_IIR_MODEM                 0x00 /* Modem Status */
#define UARTC_IIR_INT_MASK              0x0f /* Initerrupt Status Bits Mask */

#define UARTC_IIR_TFIFO_FULL            0x10 /* TX FIFO full */
#define UARTC_IIR_FIFO_EN               0xc0 /* FIFO mode is enabled, set when FCR[0] is 1 */

/* FCR Register (+0x08) */
#define UARTC_FCR_FIFO_EN               0x01 /* FIFO Enable */
#define UARTC_FCR_RFIFO_RESET           0x02 /* Rx FIFO Reset */
#define UARTC_FCR_TFIFO_RESET           0x04 /* Tx FIFO Reset */
#define UARTC_FCR_DMA_EN                0x08 /* Select UART DMA mode */

#define UARTC_FCR_TFIFO64_TRGL1         0x00 /* TX 64-byte FIFO int trigger level - 1 char */
#define UARTC_FCR_TFIFO64_TRGL17        0x10 /* TX 64-byte FIFO int trigger level - 17 char */
#define UARTC_FCR_TFIFO64_TRGL33        0x20 /* TX 64-byte FIFO int trigger level - 33 char */
#define UARTC_FCR_TFIFO64_TRGL49        0x30 /* TX 64-byte FIFO int trigger level - 49 char */

#define UARTC_FCR_RFIFO64_TRGL1         0x00 /* RX 64-byte FIFO int trigger level - 1 char */
#define UARTC_FCR_RFIFO64_TRGL16        0x40 /* RX 64-byte FIFO int trigger level - 16 char */
#define UARTC_FCR_RFIFO64_TRGL32        0x80 /* RX 64-byte FIFO int trigger level - 32 char */
#define UARTC_FCR_RFIFO64_TRGL56        0xc0 /* RX 64-byte FIFO int trigger level - 56 char */

/* FCR Register (+0x08) */
#define UARTC_FCR_FIFO_EN_MASK          0x01 /* FIFO Enable */
#define UARTC_FCR_FIFO_EN_BIT           0
#define UARTC_FCR_RFIFO_RESET_MASK      0x02 /* Rx FIFO Reset */
#define UARTC_FCR_RFIFO_RESET_BIT       1
#define UARTC_FCR_TFIFO_RESET_MASK      0x04 /* Tx FIFO Reset */
#define UARTC_FCR_TFIFO_RESET_BIT       2
#define UARTC_FCR_DMA_EN_MASK           0x08 /* Select UART DMA mode */
#define UARTC_FCR_DMA_EN_BIT            3

#define UARTC_FCR_TXFIFO_TRGL_MASK      0x30 /* TX FIFO int trigger level */
#define UARTC_FCR_TXFIFO_TRGL_SHIFT     4
#define UARTC_FCR_RXFIFO_TRGL_MASK      0xc0 /* RX FIFO int trigger level */
#define UARTC_FCR_RXFIFO_TRGL_SHIFT     6

/* LCR Register (+0x0c) */
#define UARTC_LCR_BITS5                 0x00
#define UARTC_LCR_BITS6                 0x01
#define UARTC_LCR_BITS7                 0x02
#define UARTC_LCR_BITS8                 0x03
#define UARTC_LCR_STOP1                 0x00
#define UARTC_LCR_STOP2                 0x04

#define UARTC_LCR_PARITY_EN             0x08 /* Parity Enable */
#define UARTC_LCR_PARITY_NONE           0x00 /* No Parity Check */
#define UARTC_LCR_PARITY_EVEN           0x18 /* Even Parity */
#define UARTC_LCR_PARITY_ODD            0x08 /* Odd Parity */
#if 0
#define UARTC_LCR_PARITY_1              0x21 /* 1 Parity Bit */
#define UARTC_LCR_PARITY_0              0x31 /* 0 Parity Bit */
#endif
#define UARTC_LCR_SETBREAK              0x40 /* Set Break condition */
#define UARTC_LCR_DLAB                  0x80 /* Divisor Latch Access Bit */

/* MCR Register (+0x10) */
#define UARTC_MCR_DTR                   0x01 /* Data Terminal Ready */
#define UARTC_MCR_RTS                   0x02 /* Request to Send */
#define UARTC_MCR_OUT1                  0x04 /* output1 */
#define UARTC_MCR_OUT2                  0x08 /* output2 or global interrupt enable */
#define UARTC_MCR_LPBK                  0x10 /* loopback mode */
#define UARTC_MCR_DMAMODE2              0x20 /* DMA mode2 */
#define UARTC_MCR_OUT3                  0x40 /* output 3 */

/* LSR Register (+0x14) */
#define UARTC_LSR_RDR                   0x1 /* Data Ready */
#define UARTC_LSR_OE                    0x2 /* Overrun Error */
#define UARTC_LSR_PE                    0x4 /* Parity Error */
#define UARTC_LSR_FE                    0x8 /* Framing Error */
#define UARTC_LSR_BI                    0x10 /* Break Interrupt */
#define UARTC_LSR_THRE                  0x20 /* THR/FIFO Empty */
#define UARTC_LSR_TE                    0x40 /* THR/FIFO and TFR Empty */
#define UARTC_LSR_DE                    0x80 /* FIFO Data Error */
#define UARTC_LSR_ERROR 				(UARTC_LSR_PE|UARTC_LSR_FE|UARTC_LSR_DE)

/* MSR Register (+0x18) */
#define UARTC_MSR_DELTACTS              0x1 /* Delta CTS */
#define UARTC_MSR_DELTADSR              0x2 /* Delta DSR */
#define UARTC_MSR_TERI                  0x4 /* Trailing Edge RI */
#define UARTC_MSR_DELTACD               0x8 /* Delta CD */
#define UARTC_MSR_CTS                   0x10 /* Clear To Send */
#define UARTC_MSR_DSR                   0x20 /* Data Set Ready */
#define UARTC_MSR_RI                    0x40 /* Ring Indicator */
#define UARTC_MSR_DCD                   0x80 /* Data Carrier Detect */

/* MDR register (+0x20) */
#define UARTC_MDR_MODE_SEL_SHIFT        0
#define UARTC_MDR_SIP_BYCPU_BIT         2
#define UARTC_MDR_FMEND_MD_BIT          3
#define UARTC_MDR_DMA_EN_BIT            4
#define UARTC_MDR_FIR_INV_RX_BIT        5
#define UARTC_MDR_IR_INV_TX_BIT         6
#define UARTC_MDR_MODE_SEL_MASK         0x03
#define UARTC_MDR_SIP_BYCPU_MASK        0x04 /* 0: 1.6us end pulse; 1: depends on ACR[4] */
#define UARTC_MDR_FMEND_MD_MASK         0x08 /* 0: Frame length counter method; 1: Set end of transmission bit method */
#define UARTC_MDR_DMA_EN_MASK           0x10 /* Enable DMA mode. (PIO int should turn off) */
#define UARTC_MDR_FIR_INV_RX_MASK       0x20 /* (FIR only) Invert receiver input signal */
#define UARTC_MDR_IR_INV_TX_MASK        0x40 /* (FIR/SIR) Invert pulse during transmission */

#define UARTC_MDR_MODE_UART             0
#define UARTC_MDR_MODE_SIR              1
#define UARTC_MDR_MODE_FIR              2

/* ACR register (+0x24) */
#define UARTC_ACR_IR_TX_EN              0x01
#define UARTC_ACR_IR_RX_EN              0x02
#define UARTC_ACR_FIR_SETEOT            0x04


#define UART_DEFAULT_BPS				115200
#define UART_DEFAULT_FIFO_SIZE			512


enum uart_num{
	UART_1 = 0,
	UART_2 = 1,
	UART_3 = 2
};

enum uart_mode{
	UART_DUAL_MODE = 0,
	UART_QUAD_MODE = 1
};


//UART_QUAD_MODE GPIO is configurable
enum uart_quad_gpio{			//		RTS		RXD		TXD		CTS
	UART_QUAD_LOCAL1 = 0,		//GPIO	0 		1		2		3
	UART_QUAD_LOCAL2 = 1,		//GPIO 	4 		5		6		7 used for sdio
	UART_QUAD_LOCAL3 = 2,		//GPIO 	16 		17		18		19
	UART_QUAD_LOCAL4 = 3,		//GPIO 	20 		21		22		23
	UART_QUAD_LOCAL5 = 4,		//GPIO 	27 		28		29		30
	UART_QUAD_LOCAL6 = 5,		//GPIO 	31 		32		33		34
	UART_QUAD_LOCAL7 = 6,		//GPIO 	35 		36		24		25 GPIO24-25 used for i2c debugger
};


//UART_DUAL_MODE GPIO is configurable
enum uart_dual_gpio{			//		TXD		RXD
	UART_DUAL_LOCAL1 = 0,		//GPIO	0 		1
	UART_DUAL_LOCAL2 = 1,		//GPIO	2 		3
	UART_DUAL_LOCAL3 = 2,		//GPIO	4 		5 used for sdio
	UART_DUAL_LOCAL4 = 3,		//GPIO	6 		7 used for sdio
	UART_DUAL_LOCAL5 = 4,		//GPIO	8 		9 used for sdio
	UART_DUAL_LOCAL6 = 5,		//GPIO	16 		17
	UART_DUAL_LOCAL7 = 6,		//GPIO	18 		19
	UART_DUAL_LOCAL8 = 7,		//GPIO	20 		21
	UART_DUAL_LOCAL9 = 8,		//GPIO	22 		23
	UART_DUAL_LOCAL10 = 9,		//GPIO	27 		28
	UART_DUAL_LOCAL11 = 10,		//GPIO	29 		30
	UART_DUAL_LOCAL12 = 11,		//GPIO	31 		32
	UART_DUAL_LOCAL13 = 12,		//GPIO	33 		34
	UART_DUAL_LOCAL14 = 13,		//GPIO	35 		36
	UART_DUAL_LOCAL15 = 14,		//GPIO	24 		25 used for i2c debugger
	UART_DUAL_DEFAULT = 0xFF,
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

typedef struct hal_uart_port{
	u8 uart_no;
	u8 uart_irq_no;
	u8 uart_mode;			//dual or quad
	struct ATBM_UART_REGS volatile *regs; 
	u32				tx_fifo_cnt;
    volatile u32    tx_get;
    volatile u32    tx_put;
	u32				tx_fifo_size;
    u8             	*tx_fifo;
    volatile u32   	rx_get;
    volatile u32    rx_put;
	u32				rx_fifo_size;
	u8				*rx_fifo;
	volatile u8		locking;
	volatile u8		rx_pending;
	int (*rx_callback) (void *port);
}hal_uart_port_t;


typedef struct hal_uart_config{
	u8 	uart_mode;				//dual or quad
	u8 	gpio_local;				//use io mux
	u32	tx_fifo_size;
	u32 rx_fifo_size;
	u8 *tx_fifo;
	u8 *rx_fifo;
}hal_uart_config_t;


struct hal_uart_port * hal_uart_get_port(u8 uart_no);
void hal_uart_intr_en(struct hal_uart_port *port, u8 en);
void hal_uart_rx_callback_register(u8 uart_no, int (*rx_callback) (void *port));
int hal_uart_init(u8 uart_no, hal_uart_config_t *config);
int hal_uart_write_hw_fifo(u16 uart_no, u8 data);
int hal_uart_write_sw_fifo(u16 uart_no, u8 data, u8 try_send);
int hal_uart_try_send(u8 uart_no);
int hal_uart_clear_rx_fifo(u8 uart_no);
int hal_uart_rx_fifo_full(u8 uart_no);
int hal_uart_get_tx_fifo(u8 uart_no);
int hal_uart_read_byte(u8 uart_no, u8 *data);
int hal_uart_change_params(u8 uart_no, u32 rate, u8 data_len,  u8 stopbits, u8 parity);
void hal_uart_rts_cts_set(u8 uart_no, u8 flow_ctrl);
int hal_uart_is_tx_empty(u8 uart_no);
void hal_uart_all_reset();
void hal_uart_power_resume(void);
void hal_uart_power_suspend(void);


void hal_uart_dma_init(u8 uart_no);
int hal_uart_send_dma(u8 uart_no, u8 *data, u16 length);
int hal_uart_receive_dma(u8 uart_no, u8 *data, u16 length);
void hal_uart_dma_close(u8 uart_no);
void hal_uart_dma_clear_fifo(u8 uart_no);


#endif

