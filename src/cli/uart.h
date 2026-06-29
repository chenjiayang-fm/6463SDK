/* -*-H-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup PLATFORM
*
* \brief Header file for UART functions.
*/
/*
***************************************************************************
*   Copyright (c) 2004 STMicroelectroincs         
* Copyright altobeam, 2009 �All rights reserved.
*
* This information, source code and any compilation or derivative thereof are 
* the proprietary information of altobeam and/or its licensors and are 
* confidential in nature. Under no circumstances is this software to be exposed 
* to or placed under an Open Source License of any type without the expressed 
* written permission of altobeam.
*
* Although care has been taken to ensure the accuracy of the information and the
* software, altobeam assumes no responsibility therefore.
*
* THE INFORMATION AND SOFTWARE ARE PROVIDED "AS IS" AND "AS AVAILABLE". 
*
* altobeam MAKES NO REPRESENTATIONS OR WARRANTIES OF ANY KIND, EITHER EXPRESS
* OR IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OR MERCHANTABILITY, FITNESS
* FOR A PARTICULAR PURPOSE OR NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS, 
*
****************************
* Updates
* 16/04/2009 - WBF00003856 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003856
****************************************************************************/

#ifndef _UART_H
#define _UART_H

//#include "lmac_os.h"
#include "type.h"

#ifndef PUBLIC
#define PUBLIC
#endif

#define UART_LOCATION_REG 0x17400050

enum uart_num{
   uart0 = 0,
   uart1 = 1,
   uart2 = 2
};

enum WordLength{
	WordLength_5b = 0,
	WordLength_6b = 1,
	WordLength_7b = 2,
	WordLength_8b = 3
};

enum Stopbit{
	Stopbit_1 = 0,
	Stopbit_1_5 = 1,
	Stopbit_2 = 2
};

enum Partity{
	Partity_NO = 0,
	Partity_Odd = 1,
	Partity_Even = 3,
	Partity_Mark = 5,
	Partity_Space = 7
};

enum HwFlowCtl{
	HwFlowCtl_None = 0,
	HwFlowCtl_En = 1
};

enum UART_IO_Mask{
	Mask_TX_IO0_RX_IO1 = 0,
	Mask_TX_IO2_RX_IO3 = 1,
	Mask_TX_IO4_RX_IO5 = 2,
	Mask_TX_IO6_RX_IO7 = 3,
	Mask_TX_IO8_RX_IO9 = 4,
	Mask_TX_IO16_RX_IO17 = 5,
	Mask_TX_IO18_RX_IO19 = 6,
	Mask_TX_IO20_RX_IO21 = 7,
	Mask_TX_IO22_RX_IO23 = 8,
	Mask_TX_IO24_RX_IO25 = 9,
};

typedef struct
{
	enum uart_num 		Uartx;
	u32_t         		BaudRate;
	enum WordLength		WordLength;
	enum Stopbit        Stopbit;
	enum Partity        Partity;
	enum HwFlowCtl      HwFlowCtl;
	enum UART_IO_Mask   UART_IO_Mask;
}Uart_InitTpyeDef;



// ======================================================
// ATCUART200 register definition
// ======================================================
// ATCUART200 registers
typedef struct atcuart200_reg_t {
	volatile UINT32 Ver;            // 0x00 ID and Revision Register
	volatile UINT32 Reserved_04;
	volatile UINT32 Reserved_08;
	volatile UINT32 Reserved_0C;
	volatile UINT32 Cfg;            // 0x10 Hardware Configure Register
	volatile UINT32 OSCR;           // 0x14 Over Sample Control Register
	volatile UINT32 Reserved_18;
	volatile UINT32 Reserved_1C;
	volatile UINT32 RBR_THR_DLL;    // 0x20
	volatile UINT32 IER_DLM;        // 0x24
	volatile UINT32 IIR_FCR;        // 0x28
	volatile UINT32 LCR;          	// 0x2C Line Control Register
	volatile UINT32 MCR;      		// 0x30 Modem Control Register
	volatile UINT32 LSR;            // 0x34 Line Status Register
	volatile UINT32 MSR;			// 0x38 Modem Status Register
	volatile UINT32 SCR;			// 0x3C Scratch Register
} atcuart200_reg_s, *atcuart200_reg_p;

#define ATCUART200_GET_FIELD(var, reg, field)			GET_FIELD(var, ATCUART200_##reg##_##field##_##MASK, ATCUART200_##reg##_##field##_##OFFSET)
#define ATCUART200_DEFAULT(reg, field)					PREPARE_FIELD(ATCUART200_##reg##_##field##_##DEFAULT, ATCUART200_##reg##_##field##_##MASK, ATCUART200_##reg##_##field##_##OFFSET )
#define ATCUART200_PREPARE(reg, field, value)			PREPARE_FIELD(value, ATCUART200_##reg##_##field##_##MASK, ATCUART200_##reg##_##field##_##OFFSET )
#define ATCUART200_SET_FIELD(var, reg, field, value)	SET_FIELD(var, ATCUART200_##reg##_##field##_##MASK, ATCUART200_##reg##_##field##_##OFFSET, value)


// Offset 0x00 ID and Revision Register
#define ATCUART200_VER_ID_MASK  (BIT_MASK(31, 16))
#define ATCUART200_VER_ID_OFFSET  (16)
#define ATCUART200_VER_ID_DEFAULT  (0x0201)
#define ATCUART200_VER_MAJOR_MASK  (BIT_MASK(15, 4))
#define ATCUART200_VER_MAJOR_OFFSET  (4)
#define ATCUART200_VER_MAJOR_DEFAULT  (0x201)
#define ATCUART200_VER_MINOR_MASK  (BIT_MASK(3, 0))
#define ATCUART200_VER_MINOR_OFFSET  (0)
#define ATCUART200_VER_MINOR_DEFAULT  (0x0)
#define ATCUART200_VER_DEFAULT  ( \
		ATCUART200_DEFAULT(VER, ID) |\
		ATCUART200_DEFAULT(VER, MAJOR) |\
		ATCUART200_DEFAULT(VER, MINOR)\
		)

// Offset 0x10 Hardware Configure Register
#define ATCUART200_CFG_FIFO_DEPTH_MASK  (BIT_MASK(1, 0))
#define ATCUART200_CFG_FIFO_DEPTH_OFFSET  (0)
#define ATCUART200_CFG_FIFO_DEPTH_DEFAULT  (0x0)
#define ATCUART200_CFG_DEFAULT  ( \
		ATCUART200_DEFAULT(CFG, FIFO_DEPTH) \
		)

// Offset 0x14 Over Sample Control Register
#define ATCUART200_OSCR_OSC_MASK  (BIT_MASK(4, 0))
#define ATCUART200_OSCR_OSC_OFFSET  (0)
#define ATCUART200_OSCR_OSC_DEFAULT  (0x10)
#define ATCUART200_OSCR_DEFAULT  ( \
		ATCUART200_OSCR_DEFAULT(OSCR, OSC) \
		)

// Offset 0x20 (when DLAB = 0) Receiver Buffer Register(Read Only) Transmitter Holding Register(Write Only) (when DLAB = 1) Divisor Latch LSB
#define ATCUART200_THR_THR_MASK  (BIT_MASK(7, 0))
#define ATCUART200_THR_THR_OFFSET  (0)
#define ATCUART200_THR_THR_DEFAULT  (0x0)
#define ATCUART200_THR_DEFAULT  ( \
		ATCUART200_THR_DEFAULT(THR, THR) \
		)

#define ATCUART200_RBR_RBR_MASK  (BIT_MASK(7, 0))
#define ATCUART200_RBR_RBR_OFFSET  (0)
#define ATCUART200_RBR_RBR_DEFAULT  (0x0)
#define ATCUART200_RBR_DEFAULT  ( \
		ATCUART200_RBR_DEFAULT(RBR, RBR) \
		)

#define ATCUART200_DLL_DLL_MASK  (BIT_MASK(7, 0))
#define ATCUART200_DLL_DLL_OFFSET  (0)
#define ATCUART200_DLL_DLL_DEFAULT  (0x0)
#define ATCUART200_DLL_DEFAULT  ( \
		ATCUART200_DLL_DEFAULT(DLL, DLL) \
		)

// Offset 0x24 (when DLAB = 0) Interrupt Enable Register
#define ATCUART200_IER_EMSI_MASK  (BIT_MASK(3, 3))
#define ATCUART200_IER_EMSI_OFFSET  (3)
#define ATCUART200_IER_EMSI_DEFAULT  (0x0)
#define ATCUART200_IER_ELSI_MASK  (BIT_MASK(2, 2))
#define ATCUART200_IER_ELSI_OFFSET  (2)
#define ATCUART200_IER_ELSI_DEFAULT  (0x0)
#define ATCUART200_IER_ETHEI_MASK  (BIT_MASK(1, 1))
#define ATCUART200_IER_ETHEI_OFFSET  (1)
#define ATCUART200_IER_ETHEI_DEFAULT  (0x0)
#define ATCUART200_IER_ERBI_MASK  (BIT_MASK(0, 0))
#define ATCUART200_IER_ERBI_OFFSET  (0)
#define ATCUART200_IER_ERBI_DEFAULT  (0x0)
#define ATCUART200_IER_DEFAULT  ( \
		ATCUART200_DEFAULT(IER,EMSI)  |\
		ATCUART200_DEFAULT(IER,ELSI)  |\
		ATCUART200_DEFAULT(IER,ETHEI) |\
		ATCUART200_DEFAULT(IER,ERBI) \
		)

// Offset 0x24 (when DLAB = 1) Divisor Latch MSB
#define ATCUART200_DLM_DLM_MASK  (BIT_MASK(7, 0))
#define ATCUART200_DLM_DLM_OFFSET  (0)
#define ATCUART200_DLM_DLM_DEFAULT  (0x0)
#define ATCUART200_DLM_DEFAULT  ( \
		ATCUART200_DEFAULT(DLM,DLM) \
		)


// Offset 0x28 Interrupt Identification Register (Read Only)
#define ATCUART200_IIR_FIFOED_MASK  (BIT_MASK(7, 6))
#define ATCUART200_IIR_FIFOED_OFFSET  (6)
#define ATCUART200_IIR_FIFOED_DEFAULT  (0x0)
#define ATCUART200_IIR_INTRID_MASK  (BIT_MASK(3, 0))
#define ATCUART200_IIR_INTRID_OFFSET  (0)
#define ATCUART200_IIR_INTRID_DEFAULT  (0x0)
#define ATCUART200_IIR_DEFAULT  ( \
		ATCUART200_DEFAULT(IIR,FIFOED) |\
		ATCUART200_DEFAULT(IIR,INTRID) |\
		)

// Offset 0x28 Interrupt Identification Register (Read write)
#define ATCUART200_FCR_RFIFOT_MASK  (BIT_MASK(7, 6))
#define ATCUART200_FCR_RFIFOT_OFFSET  (6)
#define ATCUART200_FCR_RFIFOT_DEFAULT  (0x0)
#define ATCUART200_FCR_TFIFOT_MASK  (BIT_MASK(5, 4))
#define ATCUART200_FCR_TFIFOT_OFFSET  (4)
#define ATCUART200_FCR_TFIFOT_DEFAULT  (0x0)
#define ATCUART200_FCR_DMAE_MASK  (BIT_MASK(3, 3))
#define ATCUART200_FCR_DMAE_OFFSET  (3)
#define ATCUART200_FCR_DMAE_DEFAULT  (0x0)
#define ATCUART200_FCR_TFIFORST_MASK  (BIT_MASK(2, 2))
#define ATCUART200_FCR_TFIFORST_OFFSET  (2)
#define ATCUART200_FCR_TFIFORST_DEFAULT  (0x0)
#define ATCUART200_FCR_RFIFORST_MASK  (BIT_MASK(1, 1))
#define ATCUART200_FCR_RFIFORST_OFFSET  (1)
#define ATCUART200_FCR_RFIFORST_DEFAULT  (0x0)
#define ATCUART200_FCR_FIFOE_MASK  (BIT_MASK(0, 0))
#define ATCUART200_FCR_FIFOE_OFFSET  (0)
#define ATCUART200_FCR_FIFOE_DEFAULT  (0x0)
#define ATCUART200_FCR_DEFAULT  ( \
		ATCUART200_DEFAULT(FCR,RFIFOT) |\
		ATCUART200_DEFAULT(FCR,TFIFOT) |\
		ATCUART200_DEFAULT(FCR,DMAE) |\
		ATCUART200_DEFAULT(FCR,TFIFORST) |\
		ATCUART200_DEFAULT(FCR,RFIFORST) |\
		ATCUART200_DEFAULT(FCR,FIFOE) \
		)

// Offset 0x2C Line Control Register Register
#define ATCUART200_LCR_DLAB_MASK  (BIT_MASK(7, 7))
#define ATCUART200_LCR_DLAB_OFFSET  (7)
#define ATCUART200_LCR_DLAB_DEFAULT  (0x0)
#define ATCUART200_LCR_BC_MASK  (BIT_MASK(6, 6))
#define ATCUART200_LCR_BC_OFFSET  (6)
#define ATCUART200_LCR_BC_DEFAULT  (0x0)
#define ATCUART200_LCR_SPS_MASK  (BIT_MASK(5, 5))
#define ATCUART200_LCR_SPS_OFFSET  (5)
#define ATCUART200_LCR_SPS_DEFAULT  (0x0)
#define ATCUART200_LCR_EPS_MASK  (BIT_MASK(4, 4))
#define ATCUART200_LCR_EPS_OFFSET  (4)
#define ATCUART200_LCR_EPS_DEFAULT  (0x0)
#define ATCUART200_LCR_PEN_MASK  (BIT_MASK(3, 3))
#define ATCUART200_LCR_PEN_OFFSET  (3)
#define ATCUART200_LCR_PEN_DEFAULT  (0x0)
#define ATCUART200_LCR_STB_MASK  (BIT_MASK(2, 2))
#define ATCUART200_LCR_STB_OFFSET  (2)
#define ATCUART200_LCR_STB_DEFAULT  (0x0)
#define ATCUART200_LCR_WLS_MASK  (BIT_MASK(1, 0))
#define ATCUART200_LCR_WLS_OFFSET  (0)
#define ATCUART200_LCR_WLS_DEFAULT  (0x0)
#define ATCUART200_LCR_DEFAULT  ( \
		ATCUART200_DEFAULT(LCR,DLAB) |\
		ATCUART200_DEFAULT(LCR,BC)   |\
		ATCUART200_DEFAULT(LCR,SPS)  |\
		ATCUART200_DEFAULT(LCR,EPS)  |\
		ATCUART200_DEFAULT(LCR,PEN)  |\
		ATCUART200_DEFAULT(LCR,STB)  |\
		ATCUART200_DEFAULT(LCR,WLS)  \
		)

// Offset 0x30 Modem Control Register
#define ATCUART200_MCR_AFE_MASK  (BIT_MASK(5, 5))
#define ATCUART200_MCR_AFE_OFFSET  (7)
#define ATCUART200_MCR_AFE_DEFAULT  (0x0)
#define ATCUART200_MCR_LOOP_MASK  (BIT_MASK(4, 4))
#define ATCUART200_MCR_LOOP_OFFSET  (6)
#define ATCUART200_MCR_LOOP_DEFAULT  (0x0)
#define ATCUART200_MCR_OUT2_MASK  (BIT_MASK(3, 3))
#define ATCUART200_MCR_OUT2_OFFSET  (3)
#define ATCUART200_MCR_OUT2_DEFAULT  (0x0)
#define ATCUART200_MCR_OUT1_MASK  (BIT_MASK(2, 2))
#define ATCUART200_MCR_OUT1_OFFSET  (2)
#define ATCUART200_MCR_OUT1_DEFAULT  (0x0)
#define ATCUART200_MCR_RTS_MASK  (BIT_MASK(1, 1))
#define ATCUART200_MCR_RTS_OFFSET  (1)
#define ATCUART200_MCR_RTS_DEFAULT  (0x0)
#define ATCUART200_MCR_DTS_MASK  (BIT_MASK(0, 0))
#define ATCUART200_MCR_DTS_OFFSET  (0)
#define ATCUART200_MCR_DTS_DEFAULT  (0x0)
#define ATCUART200_MCR_DEFAULT  ( \
		ATCUART200_DEFAULT(MCR,DLAB) |\
		ATCUART200_DEFAULT(MCR,BC)   |\
		ATCUART200_DEFAULT(MCR,AFE)  |\
		ATCUART200_DEFAULT(MCR,LOOP)  |\
		ATCUART200_DEFAULT(MCR,OUT2)  |\
		ATCUART200_DEFAULT(MCR,OUT1)  |\
		ATCUART200_DEFAULT(MCR,RTS)   |\
		ATCUART200_DEFAULT(MCR,DTS) \
		)

// Offset 0x34 Line Status Register
#define ATCUART200_LSR_ERRF_MASK  (BIT_MASK(7, 7))
#define ATCUART200_LSR_ERRF_OFFSET  (7)
#define ATCUART200_LSR_ERRF_DEFAULT  (0x0)
#define ATCUART200_LSR_TEMT_MASK  (BIT_MASK(6, 6))
#define ATCUART200_LSR_TEMT_OFFSET  (6)
#define ATCUART200_LSR_TEMT_DEFAULT  (0x0)
#define ATCUART200_LSR_THRE_MASK  (BIT_MASK(5, 5))
#define ATCUART200_LSR_THRE_OFFSET  (5)
#define ATCUART200_LSR_THRE_DEFAULT  (0x0)
#define ATCUART200_LSR_LBreak_MASK  (BIT_MASK(4, 4))
#define ATCUART200_LSR_LBreak_OFFSET  (4)
#define ATCUART200_LSR_LBreak_DEFAULT  (0x0)
#define ATCUART200_LSR_FE_MASK  (BIT_MASK(3, 3))
#define ATCUART200_LSR_FE_OFFSET  (3)
#define ATCUART200_LSR_FE_DEFAULT  (0x0)
#define ATCUART200_LSR_PE_MASK  (BIT_MASK(2, 2))
#define ATCUART200_LSR_PE_OFFSET  (2)
#define ATCUART200_LSR_PE_DEFAULT  (0x0)
#define ATCUART200_LSR_OE_MASK  (BIT_MASK(1, 1))
#define ATCUART200_LSR_OE_OFFSET  (1)
#define ATCUART200_LSR_OE_DEFAULT  (0x0)
#define ATCUART200_LSR_DR_MASK  (BIT_MASK(0, 0))
#define ATCUART200_LSR_DR_OFFSET  (0)
#define ATCUART200_LSR_DR_DEFAULT  (0x0)
#define ATCUART200_LSR_DEFAULT  ( \
		ATCUART200_DEFAULT(LSR,ERRF) |\
		ATCUART200_DEFAULT(LSR,TEMT)   |\
		ATCUART200_DEFAULT(LSR,THRE)  |\
		ATCUART200_DEFAULT(LSR,LBreak)  |\
		ATCUART200_DEFAULT(LSR,FE)  |\
		ATCUART200_DEFAULT(LSR,PE)  |\
		ATCUART200_DEFAULT(LSR,OE)   |\
		ATCUART200_DEFAULT(LSR,DR) \
		)


// Offset 0x38 Modem Status Register
#define ATCUART200_MSR_DCD_MASK  (BIT_MASK(7, 7))
#define ATCUART200_MSR_DCD_OFFSET  (7)
#define ATCUART200_MSR_DCD_DEFAULT  (0x0)
#define ATCUART200_MSR_RI_MASK  (BIT_MASK(6, 6))
#define ATCUART200_MSR_RI_OFFSET  (6)
#define ATCUART200_MSR_RI_DEFAULT  (0x0)
#define ATCUART200_MSR_DSR_MASK  (BIT_MASK(5, 5))
#define ATCUART200_MSR_DSR_OFFSET  (5)
#define ATCUART200_MSR_DSR_DEFAULT  (0x0)
#define ATCUART200_MSR_CTS_MASK  (BIT_MASK(4, 4))
#define ATCUART200_MSR_CTS_OFFSET  (4)
#define ATCUART200_MSR_CTS_DEFAULT  (0x0)
#define ATCUART200_MSR_DDCD_MASK  (BIT_MASK(3, 3))
#define ATCUART200_MSR_DDCD_OFFSET  (3)
#define ATCUART200_MSR_DDCD_DEFAULT  (0x0)
#define ATCUART200_MSR_TERI_MASK  (BIT_MASK(2, 2))
#define ATCUART200_MSR_TERI_OFFSET  (2)
#define ATCUART200_MSR_TERI_DEFAULT  (0x0)
#define ATCUART200_MSR_DDSR_MASK  (BIT_MASK(1, 1))
#define ATCUART200_MSR_DDSR_OFFSET  (1)
#define ATCUART200_MSR_DDSR_DEFAULT  (0x0)
#define ATCUART200_MSR_DCTS_MASK  (BIT_MASK(0, 0))
#define ATCUART200_MSR_DCTS_OFFSET  (0)
#define ATCUART200_MSR_DCTS_DEFAULT  (0x0)

#define ATCUART200_MSR_DEFAULT  ( \
		ATCUART200_DEFAULT(MSR,DCD) |\
		ATCUART200_DEFAULT(MSR,RI)   |\
		ATCUART200_DEFAULT(MSR,DSR)  |\
		ATCUART200_DEFAULT(MSR,CTS)  |\
		ATCUART200_DEFAULT(MSR,DDCD)  |\
		ATCUART200_DEFAULT(MSR,TERI)  |\
		ATCUART200_DEFAULT(MSR,DDSR)  |\
		ATCUART200_DEFAULT(MSR,DCTS)   \
		)

// Offset 0x3c Scratch Register
#define ATCUART200_SCR_SCR_MASK  (BIT_MASK(7, 0))
#define ATCUART200_SCR_SCR_OFFSET  (0)
#define ATCUART200_SCR_SCR_DEFAULT  (0x0)
#define ATCUART200_SCR_DEFAULT  ( \
		ATCUART200_DEFAULT(SCR,SCR) \
		)

/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/
//#define UART_BAUD_RATE      115200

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

/*****************************************************************************
 * UARTx - AE210P Core APB
 ****************************************************************************/
/* Macros for specifying which UART to use. */
#define UARTC_NUM_DEVICES               2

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



/***********************************************************************/
/***                Externally Visible Functions                     ***/
/***********************************************************************/

/*****************************************************************************/
/* UART Function Declarations                                                */
/*****************************************************************************/

void UART1_Init();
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
void UART1_fifo_restart(uint8 iirData);
uint8 UART1_read_IIR(void);
int UART1_is_real_have_rx(uint8 regdata);
int UART1_is_real_can_tx(uint8 regdata);

void UART2_Init();
int UART2_Send(uint8 Data);
int UART2_Recv(uint8 * pData);
int UART2_set_baudrate(unsigned long baudrate);
void UART2_PowerSave_Later();
int UART2_is_have_rx(void);
int UART2_is_can_tx(void);
int UART2_is_tx_empty(void);
int UART2_get_char(void);
void UART2_put_char(int ch);
void UART2_RtsCts_Set(unsigned char flowCtl);
void UART2_fifo_restart(uint8 iirData);
uint8 UART2_read_IIR(void);
int UART2_is_real_have_rx(uint8 regdata);
int UART2_is_real_can_tx(uint8 regdata);


void CMD_UART_Init();
int  CMD_UART_Recv(uint8 * pData);
int  CMD_UART_Send(uint8 Data);
void CONSOLE_UART_Init();
int  CONSOLE_UART_Recv(uint8 * pData);
int  CONSOLE_UART_Send(uint8 Data);
int CONSOLE_UART_is_tx_empty(void);


//define the default uart port
#define      UART_Init                     CONSOLE_UART_Init 
#define      UART_Send                     CONSOLE_UART_Send                 
#define      UART_Recv                     CONSOLE_UART_Recv   
#define      UART_change_params            CMD_UART_change_params


/*****************************************************************************/
/* Versatile UART1 Function Declarations                                                */
/*****************************************************************************/
#if (FPGA == 1)
u32 uart_cmd(int cmd);
void uart_cmd_str(char *cmd);

#define PHY_CHANNEL_NUM_CMD 0
#define PHY_CHANNEL_TYPE_40M_CMD 14 
#define PHY_CHANNEL_TYPE_20M_CMD 15 
#define PHY_CHANNEL_TYPE_RF_ENABLE_CMD 16
#define PHY_CHANNELTYPE_CMD 17
#define PHY_DC_CALI_CMD1     21
#define PHY_DC_CALI_CMD2     22
#define PHY_CHANNEL_FREQ     23
#endif
extern u32_t Uart_TSPT_Echo_flag;
extern u32_t Uart_TSPT_Echo_Input_flag;

#endif
