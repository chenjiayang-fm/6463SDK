/* -*-C-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup PLATFORM
*
* \brief Handle host interface requests and confirmations
**                  to and from the serial port.
*/
/*
***************************************************************************
* Copyright (c) 2004 STMicroelectroincs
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
#if 1//CONFIG_APSTA_NAPT && NAPT_SPI_BRIDGE

#define USE_HI_SPI 1
#if 1//USE_HI_SPI

#include "hal.h"
#include "gpio.h"
#include "dmad.h"
#include "spi.h"
#include "flash.h"
#include "hi_spi.h"

//#define HIF_INP_NUM_DESCS       4
//#define CFG_HI_MAX_OUT_ITEMS    8

/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/
#define HI_MSG_CLR_HOST_BUF_TYPE(_MsgId)     ( _MsgId & (~0x6000) )

#define HI_MSG_GET_HOST_BUF_TYPE(_MsgId)     ( _MsgId & 0x6000 )
#define HI_MSG_CLR_HOST_BUF_TYPE(_MsgId)     ( _MsgId & (~0x6000) )

#define INPUT_BLOCK_WORD_NUM	(TEST_LEN>>2)		//66 * 4 = 264
#define OUTPUT_BLOCK_WORD_NUM	32		//32 * 4 = 128
 

#define SPI2_INPUT_CHANNEL_CTL	 		(0x14000044+DMAD_CHANNEL_INPUT_SPI*0x14)
#define SPI2_INPUT_CHANNEL_SRC_REG	 	(0x14000048+DMAD_CHANNEL_INPUT_SPI*0x14)
#define SPI2_INPUT_CHANNEL_DST_REG	 	(0x1400004c+DMAD_CHANNEL_INPUT_SPI*0x14)
#define SPI2_INPUT_CHANNEL_DATA_LEN 	(0x14000050+DMAD_CHANNEL_INPUT_SPI*0x14)


#define OUTPUT_CHANNEL_CTL	 		0x14000058
#define OUTPUT_CHANNEL_SRC_REG	 	0x1400005c
#define OUTPUT_CHANNEL_DST_REG	 	0x14000060
#define OUTPUT_CHANNEL_DATA_LEN 	0x14000064

#define CHANNEL_STATUS_REG		0x14000030
#define CHANNEL_0_TC			(BIT(16)) // tx
#define CHANNEL_0_ABORT			(BIT(8))
#define CHANNEL_0_ERROR			(BIT(0))
#define CHANNEL_1_TC			(BIT(17)) //rx
#define CHANNEL_1_ABORT			(BIT(9))
#define CHANNEL_1_ERROR			(BIT(1))

#define SPI_STATUS_REG		0x16c00060
#define SPI_STATUS_CHANNELFLAG	(BIT(0))
#define SPI_STATUS_READY	(BIT(16))
#define SPI_STATUS_OVERRUN	(BIT(17))
#define SPI_STATUS_UNDERRUN	(BIT(18))

#define SPI_CTL_REG			0x16c00030
#define SPI_RXFIFORST		(BIT(1))
#define SPI_TXFIFORST		(BIT(2))


#define SPI_INT_ENABLE_REG		0x16c00038
#define SPI_RXFIFOINT_EN	(BIT(2))
#define SPI_TXFIFOINT_EN	(BIT(3))


/***********************************************************************/
/***               Externally Visible Static Data                    ***/
/***********************************************************************/
/***********************************************************************/
/***               Internally Visible Static Data                    ***/
/***********************************************************************/

int my_spi_slave_flag;
static u8 * pHiMsg=0;
extern bool need_callback;
void  HI_SPI_Slave_Check();
void ITCM HiSpi_DMA_IrqHandler(unsigned state);
NORELOC   void ITCM_PRI2_FLASH_FUNC HiSpi_ProgramInputDma(u8 *pBuf);
/**************************************************************************
**
** NAME              HI_Init
** PARAMETERS   None
** RETURNS         None
** DESCRIPTION  hi_spi module initialisation.
**
** NOTES           This function must be called after BRC_Init()       <==:TBD
**                      and before PAS shared RAM is initialised.
**
**                      BRC_Init() initialises the interrupt controller. This
**                      rountine will add extra control to the interrupt controller.
**
**                      Also this function needs to read the memory at
**                      PAS_SHARED_MEMORY+HI_CONFIG_OFFSET
**                      for the host configuration set up at the download.
**
**************************************************************************/
PUBLIC   void HAL_SPI_Init_Slave()
{
    uint32 regVlaue = 0;
	my_spi_slave_flag =0xaa;
	
	//enable clock
	regVlaue = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, regVlaue|PWR_SMU_CLK_HIF_EN|PWR_SMU_CLK_SPI2_EN);
	
	gpio_set_pin_func(GPIO16,SPI2_FUNC);  //---CLK
	gpio_set_pin_func(GPIO17,SPI2_FUNC);  //---MISO
	gpio_set_pin_func(GPIO18,SPI2_FUNC);  //---MOSI
	gpio_set_pin_func(GPIO19,SPI2_FUNC);  //---CS
	
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_TXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);
	
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_RXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);
	
	regVlaue = HW_READ_REG(SPI_INT_ENABLE_REG);
	regVlaue |= 0x13;
	HW_WRITE_REG(SPI_INT_ENABLE_REG, regVlaue);
	
	if(need_callback)
		Atbm_Dma_init(DMAD_CHANNEL_INPUT_SPI,HiSpi_DMA_IrqHandler);
	else
		Atbm_Dma_init(DMAD_CHANNEL_INPUT_SPI,NULL);
	dma_dev_map(AHB_REQN_SPI2_RX,DMAD_CHANNEL_INPUT_SPI);
	//IRQ_RegisterHandler(DEV_INT_NUM_DMA, HiSpi_IrqHandler);
}




void  HI_SPI_Slave_Check()
{	
	
	pHiMsg = malloc(INPUT_BLOCK_WORD_NUM<<2);
	if(pHiMsg){
		my_spi_slave_flag++;
		HiSpi_ProgramInputDma((u8 *)pHiMsg);
	}
			
}
u32 ITCM  HI_SPI_Slave_WaitEnd_GetRxBuffer(){
	//DBG_Printf("HI_SPI_Slave_WaitEnd_GetRxBuffer\n");
	Atbm_WaitIntr_End(DMAD_CHANNEL_INPUT_SPI,0);
	//DBG_Printf("HI_SPI_Slave_WaitEnd_GetRxBuffer--\n");
	return (u32)pHiMsg;
}

NORELOC   void ITCM_PRI2_FLASH_FUNC HiSpi_ProgramInput(u8 *pBuf)
{
	my_spi_slave_flag++;
	pHiMsg = pBuf;
	HiSpi_ProgramInputDma((u8 *)pBuf);
}



extern u32 partner_slave_need_flag;
NORELOC   void ITCM_PRI2_FLASH_FUNC HiSpi_ProgramInputDma(u8 *pBuf)
{
	uint32 regVlaue;
	uint32 			channelFlag = 0;
	
	//DBG_Printf("HiSpiInput %x %d\n",pBuf,my_spi_slave_flag);
	if ((HW_READ_REG(SPI_STATUS_REG)) & SPI_STATUS_CHANNELFLAG)
	{
		channelFlag = 0;
	}else
	{
		channelFlag = 1;
	}

	//spi init
	regVlaue = HW_READ_REG(SPI_CTL_REG);
	regVlaue |= SPI_RXFIFORST;
	HW_WRITE_REG(SPI_CTL_REG, regVlaue);

	//dma init
	//20AA8550
	HW_WRITE_REG(SPI2_INPUT_CHANNEL_SRC_REG,  0x16c0002c);
	HW_WRITE_REG(SPI2_INPUT_CHANNEL_DST_REG,  (u32)pBuf);
	HW_WRITE_REG(SPI2_INPUT_CHANNEL_DATA_LEN, INPUT_BLOCK_WORD_NUM);
	HW_WRITE_REG(SPI2_INPUT_CHANNEL_CTL, 	  0x202A8331);
	
	//channel flag
	//regVlaue = HW_READ_REG(SPI_STATUS_REG);
	//regVlaue &= ~(SPI_STATUS_CHANNELFLAG);
	//regVlaue |= SPI_STATUS_CHANNELFLAG & channelFlag;
	//HW_WRITE_REG(SPI_STATUS_REG, regVlaue);
	
	regVlaue = HW_READ_REG(SPI_STATUS_REG);
	regVlaue &= ~(SPI_STATUS_CHANNELFLAG);
	regVlaue &= ~(0xfff8);
	regVlaue |= SPI_STATUS_CHANNELFLAG & channelFlag;
	regVlaue |= ((my_spi_slave_flag<<4)
|((partner_slave_need_flag&1)<<3))&0xffff  ;
	HW_WRITE_REG(SPI_STATUS_REG, regVlaue);
	
}


#endif // USE_HI_UART


#endif
