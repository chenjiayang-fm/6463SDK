/*****************************************************************************
 *
 *            Copyright Altobeam Technology Corporation 2015
 *                         All Rights Reserved.
 *
 *  Revision History:
 *
 *    2015-6-8     Created.
 ****************************************************************************/

/*****************************************************************************
 *
 * FILE NAME                                         VERSION
 *
 *   dmad.h                     
 *
 * DESCRIPTION
 *
 *   DMA controller driver internal supplement library.
 *
 * DATA STRUCTURES
 *
 *   None
 *
 * DEPENDENCIES
 *
 *
 i2c			 14
 ssp2_rx 		13
 ssp2_tx 		12
 ssp1_rx 		11
 ssp1_tx 		10
 spi3_rx 		9
 spi3_tx 		8
 spi1_rx 		7
 spi1_tx		 6
 spi2_rx 		5
 spi2_tx 		4
 uart2_rx	 	3
 uart2_tx	 	2
 uart1_rx	 	1
 uart1_tx	 	0
 ****************************************************************************/
#ifndef __DMAD_H__
#define __DMAD_H__

#include <type.h>
#include "stddefs.h"
#include "hal.h"
//#include "andes_ae210p.h"
//#include "sysconfig.h"
//#include "andes_init.h"

/*****************************************************************************
 * Configuration section 
 ****************************************************************************/
/* Debug trace enable switch */
#define DMAD_DEBUG_TRACE			0/* non-zero to enable debug trace message */
#define IRQ_DMA_VECTOR				DEV_INT_NUM_DMA
#define DMAC_BASE					DMA_BASE_ADDRESS
#define ATCDMAC100_LOOP_MAX			0x8000
#define DMA_CHANNEL_BASE		   (DMA_BASE_ADDRESS+0x44)

/* Debug Trace Mechanism */
#if (DMAD_DEBUG_TRACE)
#define DMAD_TRACE(...)				\
	do{									\
		DBG_Printf("[%s]:", __func__);		\
		DBG_Printf(__VA_ARGS__);			\
	}while(0)

#else /* DMAD_DEBUG_TRACE */
#define DMAD_TRACE(...)
#endif /* DMAD_DEBUG_TRACE */

// ======================================================
// ATCDMAC100 register fields
// ======================================================
#define ATCDMAC100_CFG_CHNUM_MASK		(BIT_MASK(7, 0))
#define ATCDMAC100_CFG_CHNUM_OFFSET		(0)
#define ATCDMAC100_CFG_FIFODEP_MASK		(BIT_MASK(6, 4))
#define ATCDMAC100_CFG_FIFODEP_OFFSET		(4)
#define ATCDMAC100_CFG_CHAIN_MASK		(BIT_MASK(31, 31))
#define ATCDMAC100_CFG_CHAIN_OFFSET		(31)

#define ATCDMAC100_CHCTRL_PRI_MASK		(BIT_MASK(29,29))
#define ATCDMAC100_CHCTRL_PRI_OFFSET		(29)
#define ATCDMAC100_CHCTRL_SRCBRST_MASK		(BIT_MASK(24,22))
#define ATCDMAC100_CHCTRL_SRCBRST_OFFSET	(22)
#define ATCDMAC100_CHCTRL_SRCWDTH_MASK		(BIT_MASK(21,20))
#define ATCDMAC100_CHCTRL_SRCWDTH_OFFSET	(20)
#define ATCDMAC100_CHCTRL_DSTWDTH_MASK		(BIT_MASK(19,18))
#define ATCDMAC100_CHCTRL_DSTWDTH_OFFSET	(18)
#define ATCDMAC100_CHCTRL_SRCMODE_MASK		(BIT_MASK(17,17))
#define ATCDMAC100_CHCTRL_SRCMODE_OFFSET	(17)
#define ATCDMAC100_CHCTRL_DSTMODE_MASK		(BIT_MASK(16,16))
#define ATCDMAC100_CHCTRL_DSTMODE_OFFSET	(16)
#define ATCDMAC100_CHCTRL_SRCADDR_MASK		(BIT_MASK(15,14))
#define ATCDMAC100_CHCTRL_SRCADDR_OFFSET	(14)
#define ATCDMAC100_CHCTRL_DSTADDR_MASK		(BIT_MASK(13,12))
#define ATCDMAC100_CHCTRL_DSTADDR_OFFSET	(12)
#define ATCDMAC100_CHCTRL_SRCREQ_MASK		(BIT_MASK(11,8))
#define ATCDMAC100_CHCTRL_SRCREQ_OFFSET		(8)
#define ATCDMAC100_CHCTRL_DSTREQ_MASK		(BIT_MASK(7,4))
#define ATCDMAC100_CHCTRL_DSTREQ_OFFSET		(4)
#define ATCDMAC100_CHCTRL_INTABT_MASK		(BIT_MASK(3,3))
#define ATCDMAC100_CHCTRL_INTABT_OFFSET		(3)
#define ATCDMAC100_CHCTRL_INTERR_MASK		(BIT_MASK(2,2))
#define ATCDMAC100_CHCTRL_INTERR_OFFSET		(2)
#define ATCDMAC100_CHCTRL_INTTC_MASK		(BIT_MASK(1,1))
#define ATCDMAC100_CHCTRL_INTTC_OFFSET		(1)
#define ATCDMAC100_CHCTRL_CHEN_MASK		(BIT_MASK(0,0))
#define ATCDMAC100_CHCTRL_CHEN_OFFSET		(0)

#define ATCDMAC100_CHSTATUS_TC_MASK		(BIT_MASK(23,16))
#define ATCDMAC100_CHSTATUS_TC_OFFSET		(16)
#define ATCDMAC100_CHSTATUS_ABT_MASK		(BIT_MASK(15,8))
#define ATCDMAC100_CHSTATUS_ABT_OFFSET		(8)
#define ATCDMAC100_CHSTATUS_ERR_MASK		(BIT_MASK(7,0))
#define ATCDMAC100_CHSTATUS_ERR_OFFSET		(0)

#define ATCDMAC100_CHABORT_CHABORT_MASK		(BIT_MASK(7,0))
#define ATCDMAC100_CHABORT_CHABORT_OFFSET		(0)

#define ATCDMAC100_CHSTATUS_TEA_MASK   (BIT_MASK(23,0))
#define ATCDMAC100_CHSTATUS_TEA_OFFSET  0




// Number of DMA channels
#define DMA_NUMBER_OF_CHANNELS           ((uint8_t) 8)

// GPDMA Events
#define DMA_EVENT_TERMINAL_COUNT_REQUEST (1)
#define DMA_EVENT_ERROR                  (2)
#define DMA_EVENT_ABORT                  (3)

// Source burst size in Source and Destination definitions
#define DMA_BSIZE_1                      (0)    // Burst size = 1
#define DMA_BSIZE_2                      (1)    // Burst size = 2
#define DMA_BSIZE_4                      (2)    // Burst size = 4
#define DMA_BSIZE_8                      (3)    // Burst size = 8
#define DMA_BSIZE_16                     (4)    // Burst size = 16
#define DMA_BSIZE_32                     (5)    // Burst size = 32
#define DMA_BSIZE_64                     (6)    // Burst size = 64
#define DMA_BSIZE_128                    (7)    // Burst size = 128
#define DMA_BSIZE_256                    (8)    // Burst size = 256
#define DMA_BSIZE_512                    (9)    // Burst size = 512
#define DMA_BSIZE_1024                   (0xa)  // Burst size = 1024

// Width in Source transfer width and Destination transfer width definitions
#define DMA_WIDTH_BYTE                   (0)    // Width = 1 byte
#define DMA_WIDTH_HALFWORD               (1)    // Width = 2 bytes
#define DMA_WIDTH_WORD                   (2)    // Width = 4 bytes
#define DMA_WIDTH_DWORD                  (3)    // Width = 8 bytes
#define DMA_WIDTH_QWORD                  (4)    // Width = 16 bytes
#define DMA_WIDTH_EWORD                  (5)    // Width = 32 bytes

// Bus interface index
#define DMA_INF_IDX0                     (0)    // interface = 0
#define DMA_INF_IDX1                     (1)    // interface = 1

// DMA Channel Control register definition
#define DMA_CH_CTRL_SBSIZE_POS           (        22)
#define DMA_CH_CTRL_SBSIZE_MASK          (0x07 << DMA_CH_CTRL_SBSIZE_POS)
#define DMA_CH_CTRL_SBSIZE(n)            (((n) << DMA_CH_CTRL_SBSIZE_POS) & DMA_CH_CTRL_SBSIZE_MASK)
#define DMA_CH_CTRL_SWIDTH_POS           (        20)
#define DMA_CH_CTRL_SWIDTH_MASK          (0x03 << DMA_CH_CTRL_SWIDTH_POS)
#define DMA_CH_CTRL_SWIDTH(n)            (((n) << DMA_CH_CTRL_SWIDTH_POS) & DMA_CH_CTRL_SWIDTH_MASK)
#define DMA_CH_CTRL_DWIDTH_POS           (        18)
#define DMA_CH_CTRL_DWIDTH_MASK          (0x03 << DMA_CH_CTRL_DWIDTH_POS)
#define DMA_CH_CTRL_DWIDTH(n)            (((n) << DMA_CH_CTRL_DWIDTH_POS) & DMA_CH_CTRL_DWIDTH_MASK)
#define DMA_CH_CTRL_SMODE_HANDSHAKE      (   1 << 17)
#define DMA_CH_CTRL_DMODE_HANDSHAKE      (   1 << 16)
#define DMA_CH_CTRL_SRCADDRCTRL_POS      (        14)
#define DMA_CH_CTRL_SRCADDRCTRL_MASK     (0x03 << DMA_CH_CTRL_SRCADDRCTRL_POS)
#define DMA_CH_CTRL_SRCADDR_INC          (   0 << DMA_CH_CTRL_SRCADDRCTRL_POS)
#define DMA_CH_CTRL_SRCADDR_DEC          (   1 << DMA_CH_CTRL_SRCADDRCTRL_POS)
#define DMA_CH_CTRL_SRCADDR_FIX          (   2 << DMA_CH_CTRL_SRCADDRCTRL_POS)
#define DMA_CH_CTRL_DSTADDRCTRL_POS      (        12)
#define DMA_CH_CTRL_DSTADDRCTRL_MASK     (0x03 << DMA_CH_CTRL_DSTADDRCTRL_POS)
#define DMA_CH_CTRL_DSTADDR_INC          (   0 << DMA_CH_CTRL_DSTADDRCTRL_POS)
#define DMA_CH_CTRL_DSTADDR_DEC          (   1 << DMA_CH_CTRL_DSTADDRCTRL_POS)
#define DMA_CH_CTRL_DSTADDR_FIX          (   2 << DMA_CH_CTRL_DSTADDRCTRL_POS)
#define DMA_CH_CTRL_SRCREQ_POS           (        8)
#define DMA_CH_CTRL_SRCREQ_MASK          (0x0F << DMA_CH_CTRL_SRCREQ_POS)
#define DMA_CH_CTRL_SRCREQ(n)            (((n) << DMA_CH_CTRL_SRCREQ_POS) & DMA_CH_CTRL_SRCREQ_MASK)
#define DMA_CH_CTRL_DSTREQ_POS           (        4)
#define DMA_CH_CTRL_DSTREQ_MASK          (0x0F << DMA_CH_CTRL_DSTREQ_POS)
#define DMA_CH_CTRL_DSTREQ(n)            (((n) << DMA_CH_CTRL_DSTREQ_POS) & DMA_CH_CTRL_DSTREQ_MASK)
#define DMA_CH_CTRL_INTABT               (   0 << 3)
#define DMA_CH_CTRL_INTERR               (   0 << 2)
#define DMA_CH_CTRL_INTTC                (   0 << 1)
#define DMA_CH_CTRL_ENABLE               (   1 << 0)



// ======================================================
// ATCDMAC100 access macro 
// ======================================================
// Register bit operation macro

#define ATCDMAC100_GET_FIELD(var, reg, field)		GET_FIELD(var, ATCDMAC100_##reg##_##field##_##MASK, ATCDMAC100_##reg##_##field##_##OFFSET)
#define ATCDMAC100_SET_FIELD(var, reg, field, value)	SET_FIELD(var, ATCDMAC100_##reg##_##field##_##MASK, ATCDMAC100_##reg##_##field##_##OFFSET, value)
#define REG_INC(addr,inc)		(((u32)(&(addr)))+(inc))
//#define OUT32(reg, data)		( (*( (volatile UINT32 *) (reg) ) ) = (UINT32)(data) )

/*total 8 dmad_ch_no can be used for any DMA mapping.
  the following set is sample mapping cases.
*/
enum dmad_ch_no_t{  
	DMAD_CHANNEL_HMAC, //0     
	DMAD_CHANNEL_FLASH,//1can not change , flash is must used dma1
	DMAD_CHANNEL_OUTPUT_SPI3,//2MASTER
	DMAD_CHANNEL_INPUT_SPI,  //3spi slave 
	DMAD_CHANNEL_OUTPUT_SPI, //4spi slave 
	DMAD_CHANNEL_UART_TX,//5
	DMAD_CHANNEL_UART_RX,//6
	DMAD_CHANNEL_FLASH_RX,//7flash rx used
	DMAD_CHANNEL_MAX    //can be used for any DMA mapping.
};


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
  */  
enum dma_mux_ch_sel_index_t {
	AHB_REQN_SPI1_TX = 0x00,
    AHB_REQN_SPI1_RX = 0x01,
    AHB_REQN_SPI2_TX = 0x02,
    AHB_REQN_SPI2_RX = 0x03,
    AHB_REQN_SPI3_TX = 0x04,
    AHB_REQN_SPI3_RX = 0x05,
    AHB_REQN_SPI4_TX = 0x06,
    AHB_REQN_SPI4_RX = 0x07,
    AHB_REQN_SPI5_TX = 0x08,
    AHB_REQN_SPI5_RX = 0x09,   
	AHB_REQN_UART1_TX=0x0a,
	AHB_REQN_UART1_RX=0x0b,
	AHB_REQN_UART2_TX=0x0c,
	AHB_REQN_UART2_RX=0x0d,
    AHB_REQN_UART3_TX=0x0e,
    AHB_REQN_UART3_RX=0x0f,
    AHB_REQN_I2C1 = 0x10,
    AHB_REQN_I2C2 = 0x11,
    AHB_REQN_I2C3 = 0x12,
	AHB_REQN_GPIO_RX=0x13
};


#if 0
enum ahp_reqn_index_t {
	AHB_REQN_UART1_TX,
	AHB_REQN_UART1_RX,
	AHB_REQN_UART2_TX,
	AHB_REQN_UART2_RX,
	AHB_REQN_SPI2_TX,
	AHB_REQN_SPI2_RX,
	AHB_REQN_I2C,
	AHB_REQN_SPI1_TX,
	AHB_REQN_SPI1_RX,
	AHB_REQN_I2S1_DST=0xa,
	AHB_REQN_I2S1_SRC=0xb,
	AHB_REQN_I2S2_DST=0xc,
	AHB_REQN_I2S2_SRC=0xd,
	DMAC_REQN_NONE
};
#endif
/* (in)  DMAC_CSR_CHPRI_0 (lowest) ~ DMAC_CSR_CHPRI_1 (highest) */
enum ahb_req_priority_t{
	DMAC_CSR_CHPRI_0,
	DMAC_CSR_CHPRI_1	
};

/* (in)  DMAC_CSR_SIZE_1 ~ DMAC_CSR_SIZE_256 */
enum ahb_req_burstsize_t{
	DMAC_CSR_SIZE_1,
	DMAC_CSR_SIZE_2,
	DMAC_CSR_SIZE_4,
	DMAC_CSR_SIZE_8,
	DMAC_CSR_SIZE_16,
	DMAC_CSR_SIZE_32,
	DMAC_CSR_SIZE_64,
	DMAC_CSR_SIZE_128
};

/* (in)  DMAC_CSR_WIDTH_8, DMAC_CSR_WIDTH_16, or DMAC_CSR_WIDTH_32 */
enum ahb_req_src_width_t{
	DMAC_CSR_WIDTH_8,
	DMAC_CSR_WIDTH_16,
	DMAC_CSR_WIDTH_32
};

/* (in)  DMAC_CSR_AD_INC, DMAC_CSR_AD_DEC, or DMAC_CSR_AD_FIX */
enum ahb_req_src_addr_ctrl_t{
	DMAC_CSR_AD_INC,
	DMAC_CSR_AD_DEC,
	DMAC_CSR_AD_FIX
};

enum ahb_req_dst_addr_ctrl_t{
	DMAC_DST_AD_INC,
	DMAC_DST_AD_DEC,
	DMAC_DST_AD_FIX
};
enum ahb_handshake_mode_t{
	DMAC_NORMAL_MODE,
	DMAC_HANDSHAKE_MODE

};
#define USE_DMA_SIZE  288
typedef struct atcdmac100_ctrl_reg_t{
	/* channel property */
	uint8_t		priority;	/* (in) DMAC_CSR_CHPRI_0 (lowest) ~ DMAC_CSR_CHPRI_1 (highest) */
	uint8_t		src_mode;	/*DMAC_NORMAL_MODE or DMAC_HANDSHAKE_MODE*/
	uint8_t		dst_mode;	/*DMAC_NORMAL_MODE or DMAC_HANDSHAKE_MODE*/
	uint8_t		burst_size;	/* (in) DMAC_CSR_SIZE_1 ~ DMAC_CSR_SIZE_256 */
	/* source property */
	UINT32		src_width;	/* (in) DMAC_CSR_WIDTH_8, DMAC_CSR_WIDTH_16, or DMAC_CSR_WIDTH_32 */
	UINT32		src_addr_ctrl;	/* (in) DMAC_CSR_AD_INC, DMAC_CSR_AD_DEC, or DMAC_CSR_AD_FIX */
	UINT32		src_reqn;	/* (in) DMAC_REQN_xxx (also used to help determine channel number) */
	/* destination property */
	UINT32		dst_width;	/* (in) DMAC_CSR_WIDTH_8, DMAC_CSR_WIDTH_16, or DMAC_CSR_WIDTH_32 */
	UINT32		dst_addr_ctrl;	/* (in) DMAC_CSR_AD_INC, DMAC_CSR_AD_DEC, or DMAC_CSR_AD_FIX */
	UINT32		dst_reqn;	/* (in) DMAC_REQN_xxx (also used to help determine channel number) */
} atcdmac100_ctrl_reg_s,*atcdmac100_ctrl_reg_p;


typedef struct atcdmac100_reg_t {
	volatile UINT32 id_rev;			// ID and revision register
	volatile UINT32 Reserved_04_0c[3];	// (0x04~0x0c) reserved
	volatile UINT32 cfg;			// configuration register
	volatile UINT32 Reserved_14_1c[3];	// (0x14~0x1c) reserved
	volatile UINT32 ctrl;			// control register
	volatile UINT32 Reserved_24_2c[3];	// (0x24~0x30) reserved
	volatile UINT32 int_status;		// 0x30,channel int status register
	volatile UINT32 ch_en_status;		// channel enable status register
	volatile UINT32 Reserved_38;		//0x38 reserved
	volatile UINT32 reserved_0x3c;		// reserved register
	volatile UINT32 ch_abort;		// channel abort register
	volatile UINT32 ch_ctrl;		// channel 0 control register
	volatile UINT32 ch_src_addr;		// channel 0 source address register
	volatile UINT32 ch_dst_addr;		// channel 0 destination address register
	volatile UINT32 ch_size;		// channel 0 transfer size register
	volatile UINT32 ch_llp;		// channel  linked list pointer register
} atcdmac100_reg_s, *atcdmac100_reg_p;


typedef struct atcdmac100_chain_t {
	UINT32 ctrl;
	UINT32 src_addr;
	UINT32 dst_addr;
	UINT32 size;
	UINT32 llp;
} atcdmac100_chain_s, *atcdmac100_chain_p;

typedef struct atcdmac100_device_t{
	UINT8					channel;
	UINT8					enable;
	UINT8					reserved[2];
	UINT32					ChnAddr;
	atcdmac100_ctrl_reg_s	ctrl_reg;
	atcdmac100_chain_s		chain;
	//atcdmac100_reg_s        Dma;
	//EventGroupHandle_t     Dma_irq_event;
} atcdmac100_device_s, *atcdmac100_device_p;

#define DMA_CHANNEL_REG_ADDR(channel_no)     ((volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)(channel_no) * 0x14)))
extern hal_semaphore_t dma_sem[DMAD_CHANNEL_MAX];

typedef void (*dma_handler_p)(uint32 status_reg);
/*
initial spi sem or inital interrupt pCallback
note: if (pCallback == NULL) initial sem
	  else initial interrupt Callback
*/
extern int Atbm_Dma_init(int chan,void *pCallback);
//
//为外设分配dma,6461外设使用dma额外需要这一步,6441不需要
void dma_dev_map(enum dma_mux_ch_sel_index_t devid,u8 chan);
//
//只适用于一边是(spi/uart/i2c,)另一边是memory的dma 传输,不适用两边都是memory
//固定dma 为byte 传输
u32 dma_dev_ctrl_reg(bool bTx,u8 dma_chan);
//
///
//
extern	void Atbm_WaitIntr_End(UINT32 channel,int dir);

#ifdef CONFIG_MP3
extern atcdmac100_device_s DmaHmac[DMAD_CHANNEL_MAX];
extern hal_semaphore_t dma_sem[DMAD_CHANNEL_MAX];
#endif
#endif /* __DMAD_H__ */
