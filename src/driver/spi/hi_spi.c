/* -*-C-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup HOST INTERFACE
*
* \brief Handle host message exchange via SPI interface.
*/
/****************************************************************************
* Copyright (c) 2007 altobeam Ltd
*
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

/***********************************************************************/
/***                        External functions                              ***/
/***********************************************************************/


/***********************************************************************/
/***                        Include Files                            ***/
/***********************************************************************/

#ifdef CONFIG_SPI_FUNC

#include "hal.h"
#include "gpio.h"
#include "dmad.h"
#include "spi.h"
#include "flash.h"
#include "hi_spi.h"




enum {
		RX_LC_38 = 0x38 ,
};


// WBF00003420: output buffer busy bit not set at output completion IRQ
//              STLC9000 silicon, STLC8601 FPGA_P_5_22

/***********************************************************************/
/***                        Debug Trace                              ***/
/***********************************************************************/
/* You may define DBG_I_HIF, DBG_HIF_IRQ and DBG_HIF_INFO in sys_dbg.h" */
#ifndef DBG_I_HIF
#define DBG_I_HIF         0
#endif

#ifndef DBG_HIF_IRQ
#define DBG_HIF_IRQ     0
#endif

#ifndef DBG_HIF_INFO
#define DBG_HIF_INFO     DBG_ALWAYS
#endif

#define HI_MSG_GET_HOST_BUF_TYPE(_MsgId)     ( _MsgId & 0x6000 )
#define HI_MSG_CLR_HOST_BUF_TYPE(_MsgId)     ( _MsgId & (~0x6000) )

#define MAX_INPUT_ITEM_LEN 1600

#define INPUT_BLOCK_WORD_NUM_SLAVE	(1600 >> 2)//word
#define OUTPUT_BLOCK_WORD_NUM	(2500 >> 2)//word

#define DMA_CHANNEL_BASE		0x14000044
//#define INPUT_CHANNEL_CTL	 	(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_INPUT_SPI*0x14))//0x14000044 
//#define INPUT_CHANNEL_SRC_REG	 (INPUT_CHANNEL_CTL + 4)
//#define INPUT_CHANNEL_DST_REG	 0x1400004c
//#define INPUT_CHANNEL_DATA_LEN 		0x14000050

//#define OUTPUT_CHANNEL_CTL	 	0x14000058
//#define OUTPUT_CHANNEL_SRC_REG	 0x1400005c
//#define OUTPUT_CHANNEL_DST_REG	 0x14000060
//#define OUTPUT_CHANNEL_DATA_LEN 		0x14000064

#define CHANNEL_STATUS_REG	0x14000030
#define CHANNEL_0_TC			(BIT((16 + DMAD_CHANNEL_INPUT_SPI))) // tx
#define CHANNEL_0_ABORT			(BIT((8 + DMAD_CHANNEL_INPUT_SPI)))
#define CHANNEL_0_ERROR			(BIT((0 + DMAD_CHANNEL_INPUT_SPI)))
#define CHANNEL_1_TC			(BIT((16 + DMAD_CHANNEL_OUTPUT_SPI))) //rx
#define CHANNEL_1_ABORT			(BIT((8 + DMAD_CHANNEL_OUTPUT_SPI)))
#define CHANNEL_1_ERROR			(BIT((0 + DMAD_CHANNEL_OUTPUT_SPI)))

#define SPI_STATUS_REG		0x16c00060
#define SPI_STATUS_CHANNELFLAG	(BIT(0))
//#define SPI_STATUS_READY	(BIT(16))
#define SPI_STATUS_READY	(BIT(15))
#define SPI_STATUS_OVERRUN	(BIT(17))
#define SPI_STATUS_UNDERRUN	(BIT(18))
#if (CHIP_TYPE==CHIP_ARES_B)
#define SPI_TRAN_CTL_REG		0x16c00020
#endif
#define SPI_CTL_REG		0x16c00030
#define SPI_RXFIFORST	(BIT(1))
#define SPI_TXFIFORST	(BIT(2))
#define SPI_RXDMAEN		(BIT(3))
#define SPI_TXDMAEN		(BIT(4))

#define SPI_INT_STATUS_REG		0x16c0003c
#define SPI_RXFIFOINT	(BIT(2))
#define SPI_TXFIFOINT	(BIT(3))
#define SPI_END_OF_TRANSFER_INT (BIT(4))//End of SPI Transfer interrupt

#define SPI_INT_ENABLE_REG		0x16c00038
#define SPI_RXFIFOINT_EN	(BIT(2))
#define SPI_TXFIFOINT_EN	(BIT(3))

//3.2.2. SPI Transfer Format Register (0x10)
//This register defines the SPI transfer format.
#define SPI_STATUS_10		0x16c00010
//GPIO changed.
#define SPI_CAN_READ_GPIO  (GPIO20)

#define SPI_CAN_WRITE_GPIO (GPIO21)

#define SPI_ST_REG			0x16c00034


/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/

extern  hal_semaphore_t dma_sem[DMAD_CHANNEL_MAX];

/****Definition of a Channel********/
typedef struct HI_CHAN
{
    unsigned        Prog;
    unsigned        Cmpl;
    unsigned        DescMask;
    uint32          DescBase;
	//int32			CounterOfUnusedBuf; // counter of unused buffer
}HI_CHAN;

/***********************************************************************/
/***               Internal Routines                                 ***/
/***********************************************************************/
NORELOC PRIVATE void HiSpi_ProgramChannel(HI_CHAN *, HI_SPI_MSG_HDR *, unsigned);
NORELOC PRIVATE void HiSpi_ProcessOutputComplete(void);
NORELOC PRIVATE void HiSpi_ProcessInputReady(void);

#define ENABLE_HIF_DEBUG 1

/**** OVERVIEW : Some definitions for understanding the code and it's comments ***************

ABBREVIATIONS:
    - DESC: descriptors
    - TX (or O/P or Output): sending "message" from device to host.
    - RX (or I/P or Input): device is receiving "message" from host.
    - S/W (or SW): Software  (NOT HOST side but device side software--also called Firmware)
    - F/W (or FW):  Firmware
    - H/W (or HW): Hardware.

DEFINITIONS:
    - Item: refers to an instance of 'HI_ITEM' type. An 'HI_ITEM' is used to store details
             (location, size, etc) about a message buffer.

    - S/W queue: a queue of 'HI_ITEM' items. Driver maintains 1 such queue for each of TX & RX
                paths.

    - DESC Queue (also called as H/W register Queue):
        - refers to the "message" I/P (and O/P) register interface offered by SPI HW.

        - programming a TX DESC means:
            - SW encodes into a DESCriptor the details of the message buffer which it wants
               to send out to HOST.

        - unprogramming a TX DESC:
            - SPI HW sends out the message corresp to a programmed TX DESC and indicates
               to SW.

        - programming a RX DESC means:
            - SW encodes details of an EMPTY message buffer in which the SPI HW should
               store a message coming from HOST.

        - unprogramming a RX DESC:
            - SPI HW stores a host message into the message buffer corresp to a RX DESC
               and indicates to SW.

    - Hence we can say that a TX "Channel" concept is implemented by providing:
        - a SW TX Queue (SPI Driver provides this)      AND
        - a DESC TX Queue (SPI HW provides this)

FOR MORE DETAILS: refer to the Design Document---TBD: 'STLC9000_Device_HIF_Driver_Design.doc'
**********************************************************************/


/***********************************************************************/
/***               Internally Visible Static Data                    ***/
/***********************************************************************/

#define INPUT_ITEM_NUM 2
#define OUTPUT_ITEM_NUM (SPI_OUTPUT_ITEM_MAX)
/****SPI Abstraction********************************/
typedef struct HIF_LOCAL_S
{
    int             HostType;
   // unsigned        Outstanding;


	HI_SPI_MSG_HDR *	InpItems[INPUT_ITEM_NUM];   /* I/P  S/W queue that the driver provides. */
	uint32			InpItemGet; 		/* the initial index */
	uint16			InpBufSize;

	uint32			InpMsgIndex; // sign register Get index

    /*  The no. of elements in OutItems[] is MORE THAN the number of DESCs in the O/P channel.
          Hence,  the counters 'Put, Prog, Cmpl, Get' are needed for accessing the queue.
    */
    HI_SPI_MSG_HDR *    OutItems[OUTPUT_ITEM_NUM];   /* O/P  S/W queue that the driver provides. */
    uint32          OutItemPut;    /* the next empty place in OutItems[] */
    uint32          OutItemGet;    /* the initial index */

    HI_CHAN         InpChan; /* Input Channel */
    HI_CHAN         OutChan; /* Output Channel */

	int 			OutChannelReady;

	uint32			RxTotalLength;
	uint32			TxTotalLength;

	uint32			RxNeedRegsiterChn;

	//uint32			status;
	
}HIF_LOCAL;

 

DTCM_ZI hal_mutex_t 		spi_txrx_mutex;
DTCM_ZI HI_SPI_MSG_HDR *	hal_spi_InpBufs[INPUT_ITEM_NUM];

DTCM_ZI PRIVATE HIF_LOCAL  Hif;
DTCM_ZI hal_semaphore_t spi_complete_sem[OUTPUT_ITEM_NUM];
DTCM_ZI int outputCompleteNotify[OUTPUT_ITEM_NUM];
struct spi_parseATCmdThread_Info{
	hal_semaphore_t spi_parseATCmd_sem;
	HI_SPI_MSG_HDR* spi_Send2MasterMsg;	
	HI_SPI_MSG_HDR* spi_parseATCmdMsg[INPUT_ITEM_NUM];
	u32 put;
	u32 get;
};
DTCM_ZI struct spi_parseATCmdThread_Info spi_parseATCmd_Info;

DTCM_ZI uint8	hif_input_status = 0;
DTCM_ZI uint8	hif_out_cmpl_status = 0;
PRIVATE uint32	SPI_transformat_bak = 0;
extern atcdmac100_device_s DmaHmac[DMAD_CHANNEL_MAX];

#if 0
DTCM_ZI HI_SPI_MSG_HDR	*hal_spi_InpBufsa;
DTCM_ZI HI_SPI_MSG_HDR	*hal_spi_InpBufsb;
DTCM_ZI unsigned char *pdata;
#endif



#ifdef CONFIG_SPI_SLAVE_FUNC


extern int Command_GetSPITxFifo(u8 *buf, int max_len);

FLASH_FUNC  void  HiSpi_backupFormat(void)
{
	SPI_transformat_bak = HW_READ_REG(SPI_STATUS_10);
}

FLASH_FUNC void  HiSpi_resetRxTxFifo_Nolock(void)
{
	volatile UINT32 *reg_addr;
	uint32 regVlaue;
	int i;

	gpio_output_value(SPI_CAN_WRITE_GPIO, 0);
	gpio_output_value(SPI_CAN_READ_GPIO, 0);

	//disable DMA
	reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_INPUT_SPI * 0x14));
	if (HW_READ_REG(reg_addr) != 0)
	{
		OUT32(reg_addr, 0x280000);
	}
	//reset rx fifo
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_RXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);

	//disable DMA
	reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_OUTPUT_SPI * 0x14));
	if (HW_READ_REG(reg_addr) != 0)
	{
		OUT32(reg_addr, 0x280000);
	}
	//reset tx fifo
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_TXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);

	//enable dma
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_TXDMAEN|SPI_RXDMAEN;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);
	
	//enable spi int
	regVlaue = HW_READ_REG(SPI_INT_ENABLE_REG);
	regVlaue |= 0x13;
	HW_WRITE_REG(SPI_INT_ENABLE_REG, regVlaue);

	//config spi format
	HW_WRITE_REG(SPI_STATUS_10, SPI_transformat_bak);

	regVlaue = HW_READ_REG(SPI_STATUS_REG);
	regVlaue &= ~(SPI_STATUS_READY);
	regVlaue &= ~(SPI_STATUS_CHANNELFLAG);
	HW_WRITE_REG(SPI_STATUS_REG, regVlaue );

	hal_spi_notify_complete(SPI_TCP_RECV_THREAD_OUTPUT);
	hal_spi_notify_complete(SPI_AT_CMD_THREAD_OUTPUT);

	hif_out_cmpl_status = 0;
	hif_input_status = 0;
	memset(&Hif, 0, sizeof(Hif));

	Hif.InpChan.DescMask = INPUT_ITEM_NUM ; 
	Hif.OutChan.DescMask = OUTPUT_ITEM_NUM; //can't change define by hw  HIF_INP_NUM_DESCS must == 4
	Hif.RxNeedRegsiterChn = 1;

	for (i=0; i< INPUT_ITEM_NUM; i++)
	{
		HiSpi_ProgramInput((HI_SPI_MSG_HDR *)hal_spi_InpBufs[i]);
	}
}

FLASH_FUNC  void  HiSpi_resetRxTxFifo(void)
{
	hal_wait_for_mutex(&spi_txrx_mutex, HAL_SUSPEND);
	HiSpi_resetRxTxFifo_Nolock();
	hal_release_mutex(&spi_txrx_mutex);
}

#if 0
void dump_spi_dma_regs();
FLASH_FUNC  void  HiSpi_dbug_read(void)
{
	iot_printf("##### INPUT_CHANNEL_DATA_LEN = 0x%x\n", HW_READ_REG(INPUT_CHANNEL_DATA_LEN));
    iot_printf("##### INPUT_CHANNEL_CTL = 0x%x\n", HW_READ_REG(INPUT_CHANNEL_CTL));
    iot_printf("##### INPUT_CHANNEL_SRC_REG = 0x%x\n", HW_READ_REG(INPUT_CHANNEL_SRC_REG));
    iot_printf("##### INPUT_CHANNEL_DST_REG = 0x%x\n", HW_READ_REG(INPUT_CHANNEL_DST_REG));
    iot_printf("##### 0x16c00064 = 0x%x 0x16c00010= 0x%x\n", HW_READ_REG(0x16c00064), HW_READ_REG(0x16c00010));
    iot_printf("##### 0x1610013c = 0x%x\n", HW_READ_REG(0x1610013c));
    dump_spi_dma_regs();
 }
#endif

FLASH_FUNC  PRIVATE void  HiSpi_ProgramInputDma(u8 *pBuf)
{
	uint32 regVlaue;
	uint32 			channelFlag = 0;
	volatile UINT32 *reg_addr;

	//iot_printf("HiSpi_ProgramInputDma\n");

	if ((HW_READ_REG(SPI_STATUS_REG)) & SPI_STATUS_CHANNELFLAG)
	{
		channelFlag = 0;
	}else
	{
		channelFlag = 1;
	}

	//spi init
	
	//dma init
	reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_INPUT_SPI * 0x14));
	OUT32(reg_addr+1, 0x16c0002c);	
    //if(((uint32_t)((u8 *)pBuf)) < SRAM_ADDRESS)   {
	//    OUT32(reg_addr+2, (((uint32_t)((u8 *)pBuf))|((uint32_t)0x10000000))); //DTCM address can not be accessed directly.
 //   }else{
        OUT32(reg_addr+2, pBuf);
//    }    
	OUT32(reg_addr+3, INPUT_BLOCK_WORD_NUM_SLAVE);
	OUT32(reg_addr, 0x202A8331);  //DMA ReqSel changed as SPI init set.
	
	//channel flag
	regVlaue = HW_READ_REG(SPI_STATUS_REG);
	if (channelFlag == 0)
		regVlaue &= ~(SPI_STATUS_CHANNELFLAG);
	else
		regVlaue |= SPI_STATUS_CHANNELFLAG;
	HW_WRITE_REG(SPI_STATUS_REG, regVlaue);

	//notify master can write data to slave
	gpio_output_value(SPI_CAN_WRITE_GPIO, channelFlag);
}

FLASH_FUNC  PRIVATE void  HiSpi_ProgramOutputDma(u8 *pBuf)
{
	uint32 regVlaue;
	uint32 			readyFlag = 0;
	volatile UINT32 *reg_addr;

	//iot_printf("HiSpi_ProgramOutputDma\n");
	if ((HW_READ_REG(SPI_STATUS_REG)) & SPI_STATUS_READY)
	{
		readyFlag = 0;
	}else
	{
		readyFlag = 1;
	}

	//dma init
	reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_OUTPUT_SPI * 0x14));
 //   if(((uint32_t)((u8 *)pBuf)) < SRAM_ADDRESS)   {
	   // OUT32(reg_addr+1, (((uint32_t)((u8 *)pBuf))|((uint32_t)0x10000000)));
    //}else{
        OUT32(reg_addr+1, pBuf);
  //  }    
	OUT32(reg_addr+2, 0x16c0002c);
	OUT32(reg_addr+3, OUTPUT_BLOCK_WORD_NUM); //no need to dma transfer more than real length
	OUT32(reg_addr, 0x20292441); 

	//ready
	regVlaue = HW_READ_REG(SPI_STATUS_REG);
	if (readyFlag == 0)
		regVlaue &= ~(SPI_STATUS_READY);
	else
		regVlaue |= SPI_STATUS_READY;

	HW_WRITE_REG(SPI_STATUS_REG, regVlaue);

	Hif.OutChannelReady = 1;

	//full
	while(HW_READ_REG(SPI_ST_REG) & BIT(23) == 0);
	
	//notify master can read data from slave
	gpio_output_value(SPI_CAN_READ_GPIO, readyFlag);

}


PRIVATE DTCM_ZI spi_handler_p spi_int_handler;

static NO_FLASH_IRQ_FUNC  void Atbm_Spi2_Isr()
{
    uint32 status_reg;
     status_reg = HW_READ_REG(SPI_INT_STATUS_REG);
    // SPI_INT_STATUS_REG
       HW_WRITE_REG(SPI_INT_STATUS_REG, status_reg);
     spi_int_handler(status_reg);
}


FLASH_FUNC int Atbm_spi_SlaveOutput_init(void *pCallback)
{	
		
    hal_register_isr(DEV_INT_NUM_SPI2, Atbm_Spi2_Isr,NULL);
	/* Enable interupt	  */
	hal_global_int_en(DEV_INT_NUM_SPI2);
	spi_int_handler = pCallback;	
	return HAL_SUCCESS;
}



/**************************************************************************
**
** NAME         HiSpi_Init
**
** PARAMETERS:
**
** RETURNS:     void
**
** DESCRIPTION  The HI module initialisation.
**              Specify the buffers..
**
**************************************************************************/
FLASH_FUNC  PUBLIC void  HiSpi_Init(HI_SPI_MSG_HDR **pInpBufs, unsigned NumBufs, unsigned BufSize)
{
    unsigned    i;
    uint32      HifIntCauses;
	uint32 regVlaue;

    //ASSERT(NumBufs <= INPUT_ITEM_NUM, 0x3);
	hal_create_mutex(&spi_txrx_mutex);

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
        */  
    HW_WRITE_REG_BIT(PWR_SMU_HW_CTRL_ST, 28, 24, 3);//DMA req select   dma_bit3_sel-->set spi2_rx input     
    HW_WRITE_REG_BIT(PWR_SMU_HW_DMA_MAP2,   4, 0, 2);  //DMA req select  dma_bit4_sel-->set spi2_tx output
      /*
     SPI2 Slave 收数据时RX，
     SPI中断先完成，DMA中断后完成， 需要使用DMA中断表示SPI结束
     SPI2 Slave 发数据时TX
     DMA中断先完成，SPI中断后完成， 需要使用SPI中断表示SPI结束
     2， 使能SPI2中断，中断号24
     配置传输结束中断使能0x16c00038
    bit7	write_end_en	RW	0	Enable the host Write End of SPI Transfer interrupt
    bit6	read_end_en	    RW	0	Enable the host Read End of SPI Transfer interrupt
    */
      
   //if set 1, even no SPI int, Read SPI Transfer 
   //SPI Interrupt Status Register 0x16c0003C
   //read_end_int(bit6): End of Read SPI Transfer interrupt will be set

   // HW_WRITE_REG_BIT(0x16c00038, 6, 6, 1);
    
   // iot_printf("spi2 dma enable\n");
    

	hif_out_cmpl_status = 0;
	hif_input_status = 0;
	memset(&Hif, 0, sizeof(Hif));

	Hif.InpChan.DescMask = INPUT_ITEM_NUM ; 
	Hif.OutChan.DescMask = OUTPUT_ITEM_NUM; //can't change define by hw  HIF_INP_NUM_DESCS must == 4
	Hif.RxNeedRegsiterChn = 1;

	for (i=0; i< NumBufs; i++)
	{
		HiSpi_ProgramInput(pInpBufs[i]);
	}

	//reset rx fifo
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_RXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);
	//reset tx fifo
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_TXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);
    
    
    HW_WRITE_REG_BIT(0x16100228, 5, 4, 1);//wifi_edlm_clk_force_on
  
	//enable spi int
	regVlaue = HW_READ_REG(SPI_INT_ENABLE_REG);
	regVlaue |= 0x13;
	HW_WRITE_REG(SPI_INT_ENABLE_REG, regVlaue);

    //input RX using DMA interrupt, because DMA completion is later than SPI transfer.
	Atbm_Dma_init(DMAD_CHANNEL_INPUT_SPI, HiSpi_IrqHandler);    
	Atbm_Dma_init(DMAD_CHANNEL_OUTPUT_SPI, HiSpi_IrqHandler);
  //  Atbm_spi_SlaveOutput_init(HiSpi_SlaveOutIrqHandler);

    

	if(hal_create_semaphore(&dma_sem[DMAD_CHANNEL_INPUT_SPI], 0, 1) == HAL_FAILURE){
		iot_printf("dma creat_semaphore fail\n");
		return;
	}
	//DBG_Printf("HiSpi_Init NumBufs=%d, INPUT_ITEM_NUM=%d\n", NumBufs, INPUT_ITEM_NUM);
}




/**************************************************************************
**
** NAME               HiSpi_ProgramOutput
** PARAMETERS:   None.
** RETURNS:         None.
** DESCRIPTION   This function is called when atleast one O/P HW Desc is free. It is called
**                         to queue the O/P SW Item onto the free Desc.
**************************************************************************/
FLASH_FUNC void  HiSpi_ProgramOutput(void)
{
    HI_CHAN *       pChannel;
    HI_SPI_MSG_HDR *    pMsg;
    //unsigned        DescNum;
    //uint32          Desc_A, Desc_B;
    //uint32          HostBufType;
    uint16          MsgId;
	//uint32 			Flag;

    if ( Hif.OutItemPut == Hif.OutItemGet)
        return;
	//DBG_Printf("HiSpi_ProgramOutput 1 \n");

	if(Hif.OutChannelReady != 0)
	{
		return;
	}
	//DBG_Printf("HiSpi_ProgramOutput 2 \n");

    pMsg = Hif.OutItems[Hif.OutItemGet & (OUTPUT_ITEM_NUM-1)];

	//dump_mem(pMsg, 28);
	HiSpi_ProgramOutputDma((u8 *)pMsg);
	//DBG_Printf("HiSpi_ProgramOutput 3 \n");

	//DBG_Printf(" +++Desc_B=0x%x\n",Desc_B);	

}

FLASH_FUNC PUBLIC void HiSpi_ProgramInput(HI_SPI_MSG_HDR *pBuf)
{
    HI_CHAN     *pChannel;
    unsigned DescIdex;


	pChannel = &Hif.InpChan;
	
	/* We can't program (add) beyond the no. of elements in Hif.InpItems[] */
	/* queue the item onto the RX SW queue InpItems[] */
	DescIdex = pChannel->Prog%pChannel->DescMask ;
	
	Hif.InpItems[DescIdex] = pBuf;	
	
    pChannel->Prog++;
    // DBG_Printf("Channel->Prog:%d NeedReg:%d!!!\n", pChannel->Prog, Hif.RxNeedRegsiterChn);
	if (Hif.RxNeedRegsiterChn == 1)
	{
		HiSpi_ProgramInputDma(Hif.InpItems[pChannel->Cmpl%pChannel->DescMask]);
		Hif.RxNeedRegsiterChn = 0;
	}
	
}

/**************************************************************************
**
** NAME              HiSpi_IrqHandler
** PARAMETERS:  priority - priority of HIF (SPI) Controller Interrupt
** RETURNS:        None.
** DESCRIPTION  This is the interrupt handler for HIF (SPI) Controller Interrupt
**
**************************************************************************/
NOCACHE_NOFLASH_FUNC  void HiSpi_IrqHandler(uint32 status_reg)
{        
    uint32 status;
	
	/*
    uint32 spi_status = HW_READ_REG(SPI_STATUS_REG);
    uint32  regVlaue = HW_READ_REG(SPI_CFG_REG);
	iot_printf("SPI_CFG_REG：0x%x\n", regVlaue);
    DBG_Printf("###sp irq status_reg:0x%x spi_status:0x%x cfg:0x%x!!!\n", status_reg, spi_status, regVlaue);
    HiSpi_dbug_read();
	*/
	if (CHANNEL_0_TC & status_reg)
	{
		//notify master can not write data to slave
		hif_input_status = SPI_EVENT_HI_INP_READY;
	}
   
	if (CHANNEL_1_TC & status_reg)
	{
		//notify master can not read data from slave
		hif_out_cmpl_status  = SPI_EVENT_HI_OUT_CMPL;
        status = HW_READ_REG(SPI_INT_STATUS_REG);
      if ((status & BIT(6)) == 0)
      {
    
       DBG_Printf("###spi not end!!!\n");
		//notify master can not read data from slave
		//hif_out_cmpl_status  = SPI_EVENT_HI_OUT_CMPL;
       // hal_post_semaphore_in_isr(&dma_sem[DMAD_CHANNEL_INPUT_SPI]);
	  }
	
        
	}

    
	hal_post_semaphore_in_isr(&dma_sem[DMAD_CHANNEL_INPUT_SPI]);
}

NOCACHE_NOFLASH_FUNC  void HiSpi_SlaveOutIrqHandler(uint32 status_reg)
{
	
    /* INT status
    0x16c0003C
    6   read_end_int    RW  0   End of Read SPI Transfer interrupt 
    */
    iot_printf("dma HiSpi_SlaveOutIrqHandler\n");
	if (status_reg & BIT(6))
    {
    
        DBG_Printf("###spi SlaveOutIrq !!!\n");
		//notify master can not read data from slave
		hif_out_cmpl_status  = SPI_EVENT_HI_OUT_CMPL;
        hal_post_semaphore_in_isr(&dma_sem[DMAD_CHANNEL_INPUT_SPI]);
	}
	
}


/**************************************************************************
**
** NAME         HiSpi_ProcessOutputComplete
** PARAMETERS:  void
** RETURNS:     void
** DESCRIPTION  This task is called when processing the event SPI_EVENT_HI_OUT_CMPL.
**              Here we process further the messages that have been completely
**              sent or recieved.
		   LMAC--->HMAC,hmac have get msg,Hmac get the msg and parse it
**************************************************************************/
FLASH_FUNC PUBLIC void  HiSpi_ProcessOutputComplete(void)
{
    HI_CHAN         *pChannel;
	HI_SPI_MSG_HDR	  *pMsg;

    pChannel = &Hif.OutChan;

    while(1)
    {
        /* Since we just freed a DESC -- fill it with the next ready output item
             (if any) of OutItems[]*/
		//DBG_Printf("HiSpi_ProcessOutputComplete 1 \n");
		hal_wait_for_mutex(&spi_txrx_mutex, HAL_SUSPEND);	

        pMsg = Hif.OutItems[Hif.OutItemGet & (OUTPUT_ITEM_NUM-1)];
		//Hif.TxTotalLength += OUTPUT_BLOCK_WORD_NUM << 2;
		Hif.OutChannelReady = 0;
		
		
		//if (Hif.TxTotalLength < pMsg->MsgLen)
		//{	
			//DBG_Printf("Hif.TxTotalLength < pMsg->MsgLen \n");
		//	HiSpi_ProgramOutputDma(((uint8 *)pMsg) + Hif.TxTotalLength);
		//	hal_release_mutex(&spi_txrx_mutex);
		//	break;
		//}else
		//{
		
			//DBG_Printf("Hif.TxTotalLength == pMsg->MsgLen \n");
		//	Hif.TxTotalLength = 0;
		//}
		Hif.OutItemGet++;
		HiSpi_ProgramOutput();      

		if (MSG_SPI_TRANFER_DATA == pMsg->MsgId)
		{
			//notify output  package complete
			hal_spi_notify_complete(SPI_TCP_RECV_THREAD_OUTPUT);
		}else
		{
			hal_spi_notify_complete(SPI_AT_CMD_THREAD_OUTPUT);
		}
		
		hal_release_mutex(&spi_txrx_mutex);

		break;
    }
}



#if 0
//static NORELOC unsigned char spi_dma_out_bufdd[532];   //SPI block size * 4 +  4bytes more

FLASH_FUNC PUBLIC void  HiSpi_ProcessOutputCompleteSpiStressTest(void)
{
    static int i = 0;
    int j = 0;
    
    if(i %2 ==0)
    {
	        HI_SPI_MSG_HDR	*pMsg = (HI_SPI_MSG_HDR	*)hal_spi_InpBufsa;  
            //memset(SRAM_ADDRESS+0x2004, 'a', 12);
            pMsg->MsgId = 0x0002;
            pMsg->MsgLen = 2500;      
            DBG_Printf("i:%d addr:0x%x\n",i, hal_spi_InpBufsa);
            pdata = (unsigned char*)hal_spi_InpBufsa;
            for(j = 4;  j <2500; j++)
            {
               pdata[j] = j%256;
            }
            HiSpi_ProgramOutputDma((u8 *)pMsg);
    }else
     {
        HI_SPI_MSG_HDR	*pMsg = (HI_SPI_MSG_HDR	*)hal_spi_InpBufsb;    
        //memset(SRAM_ADDRESS+0x29c8, 'b', 12);
        pMsg->MsgId = 0x0002;
        pMsg->MsgLen = 2500;
       // DBG_Printf("i:%d addr:0x%x\n",i, hal_spi_InpBufsb);
        pdata = (unsigned char*)hal_spi_InpBufsb;
        DBG_Printf("i:%d addr:0x%x\n",i, pdata);
        for(j = 4;  j <2500; j++)
        {
               pdata[j] = j%256;
              // DBG_Printf("j:%d addr:0x%x\n",j, pdata[j]);
        }
        HiSpi_ProgramOutputDma((u8 *)pMsg);
    }
    
    i++;
	
}

#endif

extern void AT_send_PassThough(uint32 linkid, u8 *rxData, int rxTrueLen);

FLASH_FUNC PUBLIC void  HiSpi_ProcessInputReady(void)
{
    HI_SPI_MSG_HDR      *pMsg;
    HI_CHAN         *pChannel;
	uint32			uiMsgFlag;
	uint32			Desc_A;
	unsigned		DescIdex;
	uint16			Length;
	uint16			MsgId;
    unsigned        ReadCount = 0;
	u32 			put;

	while(1){
		
		hal_wait_for_mutex(&spi_txrx_mutex, HAL_SUSPEND);	
		pChannel = &Hif.InpChan;
		
		//DBG_Printf("Cmpl,%d, Prog,%d\n", pChannel->Cmpl, pChannel->Prog);
		if(pChannel->Cmpl == pChannel->Prog)
	    {
			hal_release_mutex(&spi_txrx_mutex);
			return;
	    }
		DescIdex = pChannel->Cmpl%pChannel->DescMask;

		/*	Each DESC has 2 registers associated with it -	(a)sram_offset	  (b)length + enable_bit.
			We will extract contents of register (b) */
		pMsg = Hif.InpItems[DescIdex];
		//ASSERT(pMsg != NULL, 0x9001);
		//Hif.RxTotalLength += INPUT_BLOCK_WORD_NUM << 2;
		//DBG_Printf("recv data\n");
		if ((pMsg->MsgLen > MAX_INPUT_ITEM_LEN) || (pMsg->MsgLen == 0) || ((pMsg->MsgLen < 0)))
		{
			DBG_Printf("spi recv data len  !!! exception !!!\n");
			dump_mem(pMsg, 28);
			pMsg->MsgLen = sizeof(HI_SPI_MSG_HDR) + 4;
			pMsg->MsgId  = 0xff;
		}
         // dump_mem(pMsg, 32);
         // dump_mem((unsigned char *)pMsg+512, 32);
		//if (Hif.RxTotalLength < pMsg->MsgLen)
		//{
			//DBG_Printf("HiSpi_ProcessInputReady frag\n");
		//	HiSpi_ProgramInputDma(((uint8 *)pMsg) + Hif.RxTotalLength);
		//	hal_release_mutex(&spi_txrx_mutex);
	   //     break;
		//}else
		//{
		
			//DBG_Printf("HiSpi_ProcessInputReady end\n");
		//	Hif.RxTotalLength = 0;
		//}
		
		pChannel->Cmpl++;
		Hif.InpItemGet++;	
		Hif.InpMsgIndex++;
		DescIdex = pChannel->Cmpl%pChannel->DescMask;
       // DBG_Printf("Cmpl %d, Prog,%d DescIdex:%d\n", pChannel->Cmpl, pChannel->Prog, DescIdex);
		if(pChannel->Cmpl == pChannel->Prog)
	    {
			Hif.RxNeedRegsiterChn = 1;
            HiSpi_ProgramInput(Hif.InpItems[DescIdex]);
	    }else
	    {
			HiSpi_ProgramInputDma(Hif.InpItems[DescIdex]);
		}
		
		hal_release_mutex(&spi_txrx_mutex);
//#if 0 test code
		if (pMsg->MsgLen > sizeof(HI_SPI_MSG_HDR))
		{
			//process input data
			put = spi_parseATCmd_Info.put;
			if(put == (spi_parseATCmd_Info.get + INPUT_ITEM_NUM))
			{
				DBG_Printf("spi recv buffer full  !!! exception !!!\n");
			}
			spi_parseATCmd_Info.spi_parseATCmdMsg[put % INPUT_ITEM_NUM] = pMsg;
			put++;
			spi_parseATCmd_Info.put = put;
			hal_post_semaphore(&spi_parseATCmd_Info.spi_parseATCmd_sem);
		}
//#endif		
		break;
	}

}

//SPI2为4线master/slave模式，可以在IOT模式和SPI HOST模式使用。
FLASH_FUNC int HiSpi_HiMsg_Init(void)
{
	unsigned int	i;
	unsigned int	regdata;
	int ret = 0;

	//enable clock
	regdata = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, regdata|PWR_SMU_CLK_HIF_EN|PWR_SMU_CLK_SPI2_EN);

	memset(hal_spi_InpBufs, 0, sizeof(hal_spi_InpBufs));
	for (i = 0; i < INPUT_ITEM_NUM; i++)
	{
		hal_spi_InpBufs[i] = (HI_SPI_MSG_HDR *)(malloc(MAX_INPUT_ITEM_LEN));
		if (hal_spi_InpBufs[i] == NULL)
		{
			ret = -1;
			goto out;
		}
		//DBG_Printf("hal_spi_InpBufs[0] = 0x%x\n", hal_spi_InpBufs[i]);
	}

#if 0
    hal_spi_InpBufsa = (HI_SPI_MSG_HDR *)(malloc(2500));
    if (hal_spi_InpBufsa == NULL)
		{
		DBG_Printf("failed hal_spi_InpBufsa = 0x%x\n", hal_spi_InpBufsa);
			ret = -1;
			goto out;
		}
    hal_spi_InpBufsb = (HI_SPI_MSG_HDR *)(malloc(2500));
    if (hal_spi_InpBufsb == NULL)
           {
           DBG_Printf("failed hal_spi_InpBufsb = 0x%x\n", hal_spi_InpBufsb);
               ret = -1;
               goto out;
           }
    DBG_Printf("hal_spi_InpBufsa = 0x%x hal_spi_InpBufsb = 0x%x\n", hal_spi_InpBufsa,hal_spi_InpBufsb);
#endif
    

	HiSpi_Init(hal_spi_InpBufs, INPUT_ITEM_NUM, MAX_INPUT_ITEM_LEN);

out:
	if (ret == -1)
	{
		for (i = 0; i < INPUT_ITEM_NUM; i++)
		{
			if (hal_spi_InpBufs[i] != NULL)
			{
				free(hal_spi_InpBufs[i]);
			}
		}
	}
	return ret;
}

FLASH_FUNC void hal_spi_notify_ATcmd_result()
{
	hal_post_semaphore(&spi_parseATCmd_Info.spi_parseATCmd_sem);
}

FLASH_FUNC void hal_spi_init_complete()
{
	int index;
	for (index = 0; index < SPI_OUTPUT_ITEM_MAX; index++)
	{
		outputCompleteNotify[index] = 1; 
		if(hal_create_semaphore(&spi_complete_sem[index], 0, 1) == HAL_FAILURE){
			iot_printf("dma creat_semaphore fail\n");
			return;
		}
	}
}
FLASH_FUNC void hal_spi_deinit_complete()
{
	int index;
	for (index = 0; index < SPI_OUTPUT_ITEM_MAX; index++)
	{
		outputCompleteNotify[index] = 1; 
		if(hal_destroy_semaphore(&spi_complete_sem[index]) == HAL_FAILURE){
			iot_printf("dma hal_destroy_semaphore fail\n");
			return;
		}
	}
}

FLASH_FUNC void hal_spi_clear_complete(int msgIndex)
{
	uint32 validCnt = 0;
	hal_getCnt_semphore(&spi_complete_sem[msgIndex], &validCnt);
	//iot_printf("+++validCnt = %d\n", validCnt);
	while (validCnt != 0)
	{
		hal_pend_semaphore(&spi_complete_sem[msgIndex],HAL_SUSPEND);
		hal_getCnt_semphore(&spi_complete_sem[msgIndex], &validCnt);
	}

	outputCompleteNotify[msgIndex] = 0;
}

FLASH_FUNC void hal_spi_notify_complete(int msgIndex)
{
	outputCompleteNotify[msgIndex] = 1;
	hal_post_semaphore(&spi_complete_sem[msgIndex]);
}
FLASH_FUNC int hal_spi_check_complete(int msgIndex)
{
	return outputCompleteNotify[msgIndex];
}
FLASH_FUNC int hal_spi_wait_complete(int msgIndex)
{
	uint32 validCnt = 0;
	hal_getCnt_semphore(&spi_complete_sem[msgIndex], &validCnt);
	//iot_printf("+++validCnt = %d\n", validCnt);
	hal_pend_semaphore(&spi_complete_sem[msgIndex],HAL_SUSPEND);
	hal_getCnt_semphore(&spi_complete_sem[msgIndex], &validCnt);
	//iot_printf("---validCnt = %d\n", validCnt);
	if (outputCompleteNotify[msgIndex] == 1)
	{
		return 1;
	}
	return 0;
}

/**************************************************************************
**
** NAME              hal_spi_sendMsg
** PARAMETERS   pMsg - specifies the message to be sent over the host interface.
** RETURNS         void
** DESCRIPTION  Put items in the host interface output queue to send them out through
**                        the SPI interface.
**
**************************************************************************/
FLASH_FUNC PUBLIC int  hal_spi_sendMsg(HI_SPI_MSG_HDR *pMsg, int msgIndex)
{
    unsigned        Put;
	
	//DBG_Printf("hal_spi_sendMsg,len=%d\n", pMsg->MsgLen);

    //ASSERT(pMsg != NULL, 0x4);
	hal_wait_for_mutex(&spi_txrx_mutex, HAL_SUSPEND);	
	hal_spi_clear_complete(msgIndex);

    Put = Hif.OutItemPut;
	
    if ((unsigned)(Put - Hif.OutItemGet) >= OUTPUT_ITEM_NUM)
    {   /* there is no vacant space in Hif.OutItems[] */
		DBG_Printf("(Put - Hif.OutItemGet) >= OUTPUT_ITEM_NUM ERROR \n");
		hal_release_mutex( &spi_txrx_mutex);
        //LMAC_BREAK_1(0x30, Put);
        return -1;
    }

    /* queue the item onto the TX SW queue OutItems[] */
    Hif.OutItems[Put & (OUTPUT_ITEM_NUM-1)] = pMsg;
    Put++;
    Hif.OutItemPut = Put;


    HiSpi_ProgramOutput();
	
	hal_release_mutex(&spi_txrx_mutex);
	return 0;
}

FLASH_FUNC void hal_spi_parseATcmdThreadHandle(void *arg)
{
	u32 get;
	int len;
	HI_SPI_TRANFER_HDR *tranfer;
	while(1)
	{
		hal_pend_semaphore(&spi_parseATCmd_Info.spi_parseATCmd_sem,HAL_SUSPEND);
		//iot_printf("hal_spi_parseATcmdThreadHandle process\n");
		if (Command_GetSPIIndication())
		{
			len = Command_GetSPITxFifo(spi_parseATCmd_Info.spi_Send2MasterMsg + 1, MAX_INPUT_ITEM_LEN - sizeof(HI_SPI_MSG_HDR));
			if (len > 0)
			{
				spi_parseATCmd_Info.spi_Send2MasterMsg->MsgLen = len + sizeof(HI_SPI_MSG_HDR);
				spi_parseATCmd_Info.spi_Send2MasterMsg->MsgId  = MSG_SPI_GET_AT_CMD_RESULT;
			
				if (hal_spi_check_complete(SPI_AT_CMD_THREAD_OUTPUT))
				{
					if (hal_spi_sendMsg(spi_parseATCmd_Info.spi_Send2MasterMsg, SPI_AT_CMD_THREAD_OUTPUT) == 0)
					{
						if(hal_spi_wait_complete(SPI_AT_CMD_THREAD_OUTPUT) == 0)
						{
							DBG_Printf("!!! spi ATcmdThread send msg wait time out\n");
						}
					}else{
						DBG_Printf("!!! spi ATcmdThread send msg error\n");
					}
				}else
				{
					DBG_Printf("!!! ATcmdThread drop write to spi data\n");
				}
			}
		}

		get = spi_parseATCmd_Info.get;
		while(get != spi_parseATCmd_Info.put)
		{
			if (spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM] != NULL)
			{
				if (MSG_SPI_PARSE_AT_CMD == spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM]->MsgId)
				{
					//dump_mem(spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM] + 1, spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM]->MsgLen);
					//iot_printf("AT_CMD:%s\n", spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM] + 1);
					cli_process_cmd(spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM] + 1);
				}else if (MSG_SPI_GET_AT_CMD_RESULT == spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM]->MsgId)
				{
					//iot_printf("GET_AT_CMD_RESULT\n");
					len = Command_GetSPITxFifo(spi_parseATCmd_Info.spi_Send2MasterMsg + 1, MAX_INPUT_ITEM_LEN - sizeof(HI_SPI_MSG_HDR));
					if (len > 0)
					{
						spi_parseATCmd_Info.spi_Send2MasterMsg->MsgLen = len + sizeof(HI_SPI_MSG_HDR);
						spi_parseATCmd_Info.spi_Send2MasterMsg->MsgId  = MSG_SPI_GET_AT_CMD_RESULT;

						if (hal_spi_check_complete(SPI_AT_CMD_THREAD_OUTPUT))
						{
							if (hal_spi_sendMsg(spi_parseATCmd_Info.spi_Send2MasterMsg, SPI_AT_CMD_THREAD_OUTPUT) == 0)
							{
								if(hal_spi_wait_complete(SPI_AT_CMD_THREAD_OUTPUT) == 0)
								{
									DBG_Printf("!!! spi ATcmdThread send msg wait time out\n");
								}
							}else{
								DBG_Printf("!!! spi ATcmdThread send msg error\n");
							}
						}else
						{
							DBG_Printf("!!! ATcmdThread drop write to spi data\n");
						}
					}

				}else
				{
					tranfer = (HI_SPI_TRANFER_HDR *)spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM];
					
					//printf("tranfer data linkid=%d\n", tranfer->linkid);
					AT_send_PassThough(tranfer->linkid, tranfer + 1,  tranfer->MsgLen - sizeof(HI_SPI_TRANFER_HDR));
				}
			}
			spi_parseATCmd_Info.get++;
			
			//iot_printf("hal_spi_parseATcmdThreadHandle end\n");
			hal_wait_for_mutex(&spi_txrx_mutex, HAL_SUSPEND);	
			HiSpi_ProgramInput(spi_parseATCmd_Info.spi_parseATCmdMsg[get % INPUT_ITEM_NUM]);
			hal_release_mutex(&spi_txrx_mutex);
			
			get++;
			if (spi_parseATCmd_Info.put - get > INPUT_ITEM_NUM)
			{
				break;
			}
		}
	}
}

FLASH_FUNC void hal_spi_task(void *args)
{
	iot_printf("spi2\n");

	gpio_set_pin_func(GPIO16,SPI2_FUNC);  //---CLK
	gpio_set_pin_func(GPIO17,SPI2_FUNC);  //---MISO
	gpio_set_pin_func(GPIO18,SPI2_FUNC);  //---MOSI
	gpio_set_pin_func(GPIO19,SPI2_FUNC);  //---CS

	gpio_set_pin_func(SPI_CAN_READ_GPIO, GPIO_FUNC);
	gpio_output_config(SPI_CAN_READ_GPIO);
	gpio_output_value(SPI_CAN_READ_GPIO, 0);
	gpio_set_pin_func(SPI_CAN_WRITE_GPIO, GPIO_FUNC);
	gpio_output_config(SPI_CAN_WRITE_GPIO);
	gpio_output_value(SPI_CAN_WRITE_GPIO, 0);

	hal_spi_init_complete();

 	if (HiSpi_HiMsg_Init() != 0)
	{
		return;
	}

	memset(&spi_parseATCmd_Info, 0, sizeof(spi_parseATCmd_Info));
	if(hal_create_semaphore(&spi_parseATCmd_Info.spi_parseATCmd_sem, 0, 1) == HAL_FAILURE){
		iot_printf("dma creat_semaphore fail\n");
		return;
	}
	spi_parseATCmd_Info.spi_Send2MasterMsg = (HI_SPI_MSG_HDR *)malloc(MAX_INPUT_ITEM_LEN);
	if (spi_parseATCmd_Info.spi_Send2MasterMsg == NULL)
	{
		iot_printf("spi_Send2MasterMsg malloc fail\n");
		return;
	}
	sys_thread_new("spiParseATCmd",hal_spi_parseATcmdThreadHandle,(void *)NULL,CONFIG_TCPIP_APP_STK_SIZE * 2,CONFIG_TCPAPP_THREAD_PRIORITY);

	while(1)
	{
		hal_pend_semaphore(&dma_sem[DMAD_CHANNEL_INPUT_SPI],HAL_SUSPEND);
		if (SPI_EVENT_HI_INP_READY == hif_input_status)
	    {
	    	hif_input_status = 0;
	    	HiSpi_ProcessInputReady(); //rx data
	    	
	    }
	    if (SPI_EVENT_HI_OUT_CMPL == hif_out_cmpl_status)
	    {
			hif_out_cmpl_status = 0;	
            HiSpi_ProcessOutputComplete(); //tx complete


            #if 0
	    	HiSpi_ProcessOutputCompleteSpiStressTest();
			#endif
	    }
	}
}

static u8 buffer_tx[512];

void spi_write_value_buffer(u32 data, u32 count)
{
	volatile UINT32 *reg_addr;
	int i =0;

	iot_printf("write data %x, count %d\n", data, count);
	if (count > 512){
		iot_printf("ERR, count big than 512\n");
		return;
	}

	for (i=0; i<count; i++){
		buffer_tx[i] = data+i;
	}
	dump_mem(&buffer_tx, count);

	reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_OUTPUT_SPI * 0x14));
	OUT32(reg_addr+1, &buffer_tx[0]);
	OUT32(reg_addr+2, 0x16c0002c);
	OUT32(reg_addr+3, (count>>2)+1);
	OUT32(reg_addr, 0x20292441);
	iot_printf("write over\n");
}

void spi_read_value_buffer(u32 cnt)
{
	iot_printf("not support\n");
}

#else

#define SPI_READ_STATUS         0x05
#define SPI_READ_DATA           0x0b
#define SPI_WRITE_DATA          0x51
#define SPI_WRITE_DCCM          0x56
#define SPI_CTRL_SIGNAL         0xaa
#define SPI_READ_REG            0x5b
#define SPI_WRITE_REG           0x5a

#define SPI_ALIGN_4(x)	((x+3)&(~3))

PRIVATE atcspi200_reg_p	 spi_dev;

void SPI_Master_WriteBytes(uint8 *pWriteCmd,uint16 WriteCmdLen,uint8* pWriteData,uint16 Len)
{
	int32 i;
	uint32 tmpdata = 0;
	uint32 total_len = 0;
	uint32 txFifo_Num = 0;
	volatile UINT32 *reg_addr;

	spi_dev = (atcspi200_reg_p) SPI_BASE_ADDRESS_3;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	spi_dev->Ctrl |= ATCSPI200_PREPARE(CTRL, TXFRST, 1);
	while (ATCSPI200_GET_FIELD(spi_dev->Ctrl, CTRL, TXFRST) == 1);

	total_len = SPI_ALIGN_4(Len);

	reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_OUTPUT_SPI * 0x14));
	OUT32(reg_addr+1, pWriteData);
	OUT32(reg_addr+2, &spi_dev->RegDPort);
	OUT32(reg_addr+3, total_len>>2);
	OUT32(reg_addr, 0x2029208F);

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	spi_dev->IfSet |= ATCSPI200_PREPARE(IFSET, DATA_MERGE, 1);
	spi_dev->IfSet &= ~(0x1f << 8);
	spi_dev->IfSet |= (7 << 8);
	spi_dev->IfSet &= ~(BIT(3));

	spi_dev->RegDCtrl =
	ATCSPI200_PREPARE(REGDCTRL, CMDEN, 1) |
	/*ATCSPI200_PREPARE(REGDCTRL, ADDREN, 1) |*/
	ATCSPI200_PREPARE(REGDCTRL, TRAMODE, TRAMODE_DMY_WR) |
	ATCSPI200_PREPARE(REGDCTRL, WCNT, total_len-1);

	spi_dev->Ctrl = BIT(4)|(16 << 16);
	spi_dev->IntEn = 0;

	spi_dev->RegCPort =
		ATCSPI200_PREPARE(REGCPORT, CMD, pWriteCmd[0]);

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));
}

void SPI_Master_ReadBytes(uint8 *pWriteCmd,uint16 WriteCmdLen,uint8 * pReadData,uint16 ReadLen)
{
	int32 i;
	uint32 word_val;
	uint32 rxFIFO_Num = 0;
	uint32 rxData = 0;
	volatile UINT32 *reg_addr;
	
	spi_dev = (atcspi200_reg_p) SPI_BASE_ADDRESS_3;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	spi_dev->Ctrl |= ATCSPI200_PREPARE(CTRL, RXFRST, 1);
	while (ATCSPI200_GET_FIELD(spi_dev->Ctrl, CTRL, RXFRST) == 1);

	spi_dev->Ctrl |= ATCSPI200_PREPARE(CTRL, TXFRST, 1);
	while (ATCSPI200_GET_FIELD(spi_dev->Ctrl, CTRL, TXFRST) == 1);

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ReadLen = SPI_ALIGN_4(ReadLen);

	spi_dev->IfSet |= ATCSPI200_PREPARE(IFSET, DATA_MERGE, 1);
	spi_dev->IfSet &= ~(0x1f << 8);
	spi_dev->IfSet |= (7 << 8);
	spi_dev->IfSet |= BIT(3);

	spi_dev->RegDCtrl =
	ATCSPI200_PREPARE(REGDCTRL, CMDEN, 1) |
		ATCSPI200_PREPARE(REGDCTRL, TRAMODE, TRAMODE_DMY_RD) |
		ATCSPI200_PREPARE(REGDCTRL, RCNT, ReadLen-1);
	spi_dev->RegCPort =
		ATCSPI200_PREPARE(REGCPORT, CMD, pWriteCmd[0]);

	while(ReadLen > 0)
	{
		rxFIFO_Num = ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE);
		//DBG_Printf("[SPI] RXFVE: %d \n", rxFIFO_Num);

		for (i = 0; i < rxFIFO_Num; i++)
		{
			word_val = spi_dev->RegDPort ;
			//DBG_Printf("[SPI] read %d, 0x%x\n", i, word_val);
			*(pReadData) 		= word_val & 0xff;
			*(pReadData+1)		= (word_val >> 8) & 0xff;
			*(pReadData+2)		= (word_val >> 16) & 0xff;
			*(pReadData+3)		= (word_val >> 24) & 0xff;

			ReadLen -= 4;
			pReadData += 4;

			if(ReadLen <= 0)
				break;
		}
	}

	return;
}

u8	g_usb_spi_flashBuff[2500];
u8 *g_pSpiBuff = &g_usb_spi_flashBuff[3];
const u8 g_ResetChipCmd[]= {0x5a, 0x00, 0x74, 0x00, 0x10, 0x16, 0x01, 0x00, 0x00, 0x00};
const u8 g_SlaveConfigCmd[] ={0x00, 0x00, 0x5a, 0x00, 0x10, 0x00, 0xc0, 0x16, 0x8c, 0x07, 0x02, 0x00};

void Hal_SPI_Slave_config()
{
	memcpy(g_usb_spi_flashBuff,g_SlaveConfigCmd,sizeof(g_SlaveConfigCmd));	
	//HAL_SPI_WriteBytes(&g_usb_spi_flashBuff[2], 10);
	SPI_Master_WriteBytes(&g_usb_spi_flashBuff[2], 2, &g_usb_spi_flashBuff[4], 8);
	hal_sleep(10);
}

int32 HAL_SPI_Clock_Freq_Set(uint32 clk_freq/*Clock Frequency: i.e. 1*MHz*/)
{
	uint32 SCLK_DIV_Val;
	
	if(clk_freq == CPE_SPI_EXT_CLK)
		SCLK_DIV_Val = 0xff;
	else
		SCLK_DIV_Val = (CPE_SPI_EXT_CLK/clk_freq)/2 - 1;

	DBG_Printf("[SPI] Clock Val:%d\n", SCLK_DIV_Val);
	spi_dev->RegTiming =
		ATCSPI200_PREPARE(REGTIMING, CS_CLK,	0) |
		ATCSPI200_PREPARE(REGTIMING, CSHT, 	   0) |
		ATCSPI200_PREPARE(REGTIMING, SCLK_DIV, SCLK_DIV_Val);
	DBG_Printf("[SPI] Clock Reg:0x%x\n", spi_dev->RegTiming);
	
	//HAL_SPI_Set_SCLK_Period(CLOCK_40M);
	HW_WRITE_REG_BIT(0x16100010,21,18,CLOCK_40M);
	return 1;
}

static u8 buffer_rx[512];

void spi_write_value_buffer(u32 data, u32 count)
{
	iot_printf("not support\n");
}

void spi_read_value_buffer(u32 count)
{
	uint8 cmd[2] = {SPI_READ_DATA, 0};

	if (count > 512){
		iot_printf("ERR, count big than 512\n");
		return;
	}
	memset(&buffer_rx, 0, sizeof(buffer_rx));
	SPI_Master_ReadBytes(&cmd, 2, &buffer_rx, count);
	dump_mem(&buffer_rx[0], count);
}

FLASH_FUNC void hal_spi_task(void *args)
{
	unsigned int	regdata;

	iot_printf("spi3 init\n");
	gpio_set_pin_func(GPIO20,SPI3_FUNC);  //---CLK
	gpio_set_pin_func(GPIO21,SPI3_FUNC);  //---MISO
	gpio_set_pin_func(GPIO22,SPI3_FUNC);  //---MOSI
	gpio_set_pin_func(GPIO23,SPI3_FUNC);  //---CS

	spi_dev = (atcspi200_reg_p) SPI_BASE_ADDRESS_3;

	HW_WRITE_REG_BIT(0x161010A4, 0, 0, 1);
	//0x17400000[0] SPI3 location_sel
	HW_WRITE_REG_BIT(0x17400050,2,2,1);
	DBG_Printf("[SPI] spi3 init 0x%x\n", HW_READ_REG(0x17400050));
	
	//enable clock
	regdata = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, regdata|PWR_SMU_CLK_SPI3_EN);

	spi_dev->IfSet =
		/*****************************************************
		*Name:		  AddrLen(Bit17:Bit16)
		*Description: Address length in bytes.
						0x0: 1 bytes
						0x1: 2 bytes
						0x2: 3 bytes
						0x3: Reserved
		*Default: 	0x2
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, ADDR_LEN,	2) |
		/*****************************************************
		*Name:		  DataLen(Bit12:Bit8)
		*Description: The length of each data unit in bits
					  The actual bit number of a data unit is (DataLen + 1)
		*Default: 	0x07
		*******************************************************/		
		ATCSPI200_PREPARE(IFSET, DATA_LEN,	7) |

		/*****************************************************
		*Name:		  MOSIBiDir(4)
		*Description: Bi-directional MOSI in regular (single) mode
					 0x0: MOSI is uni-directional signal in regular mode.
					 0x1: MOSI is bi-directional signal in regular mode. 
					 This bi-directional signal replaces the two uni-directional data signals, MOSI and MISO.
		*Default: 	0x0
		******************************************************/
		ATCSPI200_PREPARE(IFSET, 3LINE, 	0) |
		/*****************************************************
		*Name:		  LSB(Bit3)
		*Description: Transfer data with least significant bit first.
					  0x0: Most significant bit first
					  0x1: Least significant bit first
		*Default: 	0x0
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, LSB,		0) |
		/*****************************************************
		*Name:		  SlvMode(Bit2)
		*Description: SPI Master/Slave mode selection.
					  0x0: Master mode
					  0x1: Slave mode
					  (Exist only when configuration ATCSPI200_SLAVE_SUPPORT is defined)
		*Default: 	Depends on the input pin spi_default_as_slave
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, MSSL,		0) |
		/*****************************************************
		*Name:		 CPOL (Bit1)
		*Description: SPI Clock Polarity.-->Idle state of SCLK, ÔÚIDLE×´Ì¬µÄÊ±ÖÓ¼«ÐÔ
					  0x0: SCLK is LOW in the idle states-->µÍµçÆ½
					  0x1: SCLK is HIGH in the idle states-->¸ßµçÆ½
		*Default: 	Depends on the input pin spi_default_mode3
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, CPOL,		0) |
		/*****************************************************
		*Name:		  CPHA(Bit0)
		*Description: SPI Clock Phase.-->Ê±ÖÓÏàÎ»
					  0x0: Sampling data at odd SCLK edges-->µÚÒ»¸ö±ßÑØ²ÉÑù
					  0x1: Sampling data at even SCLK edges-->µÚ¶þ¸ö±ßÑØ²ÉÑù
		*Default: 	Depends on the input pin spi_default_mod3
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, CPHA,		0);

	HAL_SPI_Clock_Freq_Set(40*MHz);

	Hal_SPI_Slave_config();//maybe only used for hera 6441 chip as spi slave

	while (1){
		hal_sleep(1000);
	}
}

#endif

#endif /*CONFIG_SPI_FUNC*/







