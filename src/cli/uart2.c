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
* \brief Routines for UART handling.
*/
/*
****************************************************************************
* Copyright (c) 2004 STMicroelectroincs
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

#include "stddefs.h"
#include "reloc_defs.h"
#include "uart.h"
#include "uart_sdk.h"
#include "gpio.h"
#include "console.h"
#include "command.h"
#include "hal.h"

#if(CHIP_TYPE >= CHIP_ARES_B)

/* Device base address */
#undef STUARTC_BASE
#define STUARTC_BASE                    APB_UART_REGS_2
#define UART2_BAUD_RATE    				115200 // 230400


/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/



//#define UART_CLOCK_DIV      (SYS_PAS_CLOCKS_PER_US*1000000)/(16*UART_BAUD_RATE) /* Clock in Hz */
#define UART_TX_FIFO_SIZE   16      



/***********************************************************************/
/***               Internally Visible Static Data                    ***/
/***********************************************************************/

NO_FLASH_IRQ_FUNC NORELOC  void atbm_uart_general_hander(unsigned Priority);
#if (USE_CMD_LINE)
NORELOC  void UART2_RxTriggerIrqHandler(unsigned Priority);
#endif
NORELOC PRIVATE void UART2_IrqHandler(unsigned Priority);

#define IN8(reg) 		(uint8)( (*(volatile unsigned long *)(reg)) & 0x000000FF )
#ifndef OUT8
#define OUT8(reg, data)			( (*( (volatile uint8 *) (reg) ) ) = (uint8)(data) )
#endif//OUT8
#define READ_CLR(reg) 	(*(volatile unsigned long *)(reg))

#define UART2_DIV_VALUE 26 

extern int Console_SendDataInIrq(void);


NORELOC FLASH_FUNC int UART2_set_baudrate(unsigned long baudrate)
{
	unsigned long baud_div_tmp=0, baud_div_tmp2=0;	/* baud rate divisor */
	unsigned long temp_word;
	unsigned long tmp =0,tmp2 =0;
	unsigned long tmp_ret=UARTC_CLOCK;
	unsigned long baud_div=0,baud_div_ret=0;	/* baud rate divisor */
	//tmp_point = baud_div/baud_div_tmp;
	

#if 0
	/* Set the baud rate */  	
	OUT8(STUARTC_BASE + UARTC_DIV_OFFSET, (unsigned char)UART2_DIV_VALUE);
	baud_div = 		(UARTC_CLOCK*10 / (UART2_DIV_VALUE * baudrate));
	baud_div_tmp =  (UARTC_CLOCK / (UART2_DIV_VALUE * baudrate))*10;
	 
	if((baud_div - baud_div_tmp) > 5)
		baud_div = baud_div_tmp/10 +1 ;  
	else
		baud_div = baud_div_tmp/10;
	//baud_div = 7;
#else
	/////////////////////////////////////////////////////////////
	for(tmp=8;tmp<=32;tmp+=2){
		baud_div_tmp2 =		(UARTC_CLOCK*10 / (tmp * baudrate));
		baud_div_tmp =	(UARTC_CLOCK / (tmp * baudrate))*10;
		 
		if((baud_div_tmp2 - baud_div_tmp) > 5)
			baud_div_tmp2 = baud_div_tmp/10 +1 ;  
		else   
			baud_div_tmp2 = baud_div_tmp/10; 
		
		baud_div_tmp = (tmp* baud_div_tmp2* baudrate);
		
		if(UARTC_CLOCK>baud_div_tmp)
			tmp2 = UARTC_CLOCK  - baud_div_tmp;
		else 
			tmp2 =  baud_div_tmp - UARTC_CLOCK;
		
		if(tmp_ret>tmp2){
			baud_div_ret = tmp; 
			baud_div = baud_div_tmp2;
			tmp_ret = tmp2;
		}			
	}
	//baud_div = (UARTC_CLOCK / (baud_div_ret * baudrate));
	OUT8(STUARTC_BASE + UARTC_DIV_OFFSET, (unsigned char)baud_div_ret);
#endif
	/////////////////////////////////////////////////////////////

	/* Save LCR temporary */
	temp_word = IN8(STUARTC_BASE + UARTC_LCR_OFFSET);

	/* Setup dlab bit for baud rate setting */
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, (temp_word | UARTC_LCR_DLAB));

	/* Apply baud rate */
	OUT8(STUARTC_BASE + UARTC_DLM_OFFSET, (unsigned char)(baud_div >> 8));
	OUT8(STUARTC_BASE + UARTC_DLL_OFFSET, (unsigned char)baud_div);
	OUT8(STUARTC_BASE + UARTC_PSR_OFFSET, (unsigned char)1);

	/* Restore LCR */
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, temp_word);
	
	return 0;
} 

NORELOC  ITCM_PRI2_FLASH_FUNC void UART2_disable_rx_irq(void)
{
    	//enable rx  interrupt
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	regdata &= ~UARTC_IER_RDR;
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata);
}

NORELOC  ITCM_PRI2_FLASH_FUNC void UART2_enable_rx_irq(void)
{
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata|UARTC_IER_RDR);
}

NORELOC  inline int UART2_is_have_rx(void)
{
	return IN8(STUARTC_BASE + UARTC_LSR_OFFSET) & UARTC_LSR_RDR;
}

NORELOC  inline int UART2_is_can_tx(void)
{
	return (IN8(STUARTC_BASE + UARTC_LSR_OFFSET) & UARTC_LSR_THRE);
}


NORELOC  inline int UART2_is_tx_empty(void)
{
	return (IN8(STUARTC_BASE + UARTC_LSR_OFFSET) & UARTC_LSR_TE);
}

NORELOC   int UART2_get_char(void)
{
	//while (!UART2_is_have_rx())
	//	;

	return IN8(STUARTC_BASE + UARTC_RBR_OFFSET);
}

NORELOC  void UART2_put_char(int ch)
{
	//while (!UART2_is_can_tx())
	//	;

	OUT8(STUARTC_BASE + UARTC_THR_OFFSET, ch);
}
//0£º²»²»Ê¹ÄÜÁ÷¿Ø
//. 1£ºÊ¹ÄÜ RTS
//. 2£ºÊ¹ÄÜ CTS
//. 3£ºÍ¬Ê±Ê¹ÄÜ RTS ºÍ CTS
FLASH_FUNC PUBLIC void UART2_RtsCts_Set(unsigned char flowCtl)
{
	unsigned char tmp;
}

FLASH_FUNC PUBLIC void UART2_Rts_Set_Sw(bool val)
{

}

FLASH_FUNC void UART2_fifo_restart(uint8 iirData)
{
	uint8 regdata;

	regdata = (UARTC_FCR_FIFO_EN | UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56);
	
	regdata &= ~(UARTC_FCR_FIFO_EN);
	OUT8(STUARTC_BASE + UARTC_FCR_OFFSET, regdata);
	
	regdata |= (UARTC_FCR_FIFO_EN);
	OUT8(STUARTC_BASE + UARTC_FCR_OFFSET, regdata);
	
}

FLASH_FUNC  uint8 UART2_read_IIR(void)
{
	uint8 regdata = (IN8(STUARTC_BASE + UARTC_IIR_OFFSET) & 0x0F);
	return regdata;
}

FLASH_FUNC  int UART2_is_real_have_rx(uint8 regdata)
{	
	return ((0x4 == regdata ) || (0xC == regdata));
}

FLASH_FUNC int UART2_is_real_can_tx(uint8 regdata)
{	
	return (0x2 == regdata);
}

/*********************************************************************/
/* UART0 Support Functions                                        */
/*********************************************************************/

FLASH_FUNC void UART2_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity)
{
	unsigned char u8mask = 0;
	//DBG_Printf("rate:%d  data_len:%d,stopbits:%d, parity:%d\n",rate, data_len, stopbits, stopbits);

	/* Clear everything */
	//OUT8(STUARTC_BASE + UARTC_IER_OFFSET, 0x0);
	//OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, 0x0);
	if((rate < 1000)||(rate  > 5000000))	 //Invalide rate parameters <9600  or >1M, set default UART2_BAUD_RATE :115200                    
	{
		rate = UART2_BAUD_RATE;
	}
	
	/* Setup baud rate */ 
	UART2_set_baudrate(rate);

	if(parity == 2)
	{	
		u8mask |= UARTC_LCR_PARITY_EVEN;
	}
	else if(parity == 1){	
		u8mask |= UARTC_LCR_PARITY_ODD;
	}
	else{
		u8mask |= UARTC_LCR_PARITY_NONE;
	}
	
	if(data_len == 5)
	{	
		u8mask |= UARTC_LCR_BITS5;
	}
	else if(data_len == 6){
		u8mask |= UARTC_LCR_BITS6;
	}
	else if(data_len == 7){
		u8mask |= UARTC_LCR_BITS7;
	}
	else{
		u8mask |= UARTC_LCR_BITS8;
	}
	
	if((stopbits == 2) && (data_len == 5))
	{
		u8mask |= UARTC_LCR_STOP2;
	}else if((stopbits == 3) && (data_len != 5))
	{
		u8mask |= UARTC_LCR_STOP2;
	}else{
		u8mask |= UARTC_LCR_STOP1;
	}
		
	/* Setup parity, data bits, and stop bits */
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, u8mask);

	/* enable rts/cts*/
	//tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
	//tmp |= UARTC_MCR_RTS;
	//OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);

	/* Read registers to clear all pending bits */
	/*
	IN8(STUARTC_BASE + UARTC_LSR_OFFSET);
	IN8(STUARTC_BASE + UARTC_RBR_OFFSET);
	IN8(STUARTC_BASE + UARTC_IIR_OFFSET);
	IN8(STUARTC_BASE + UARTC_MSR_OFFSET);
	*/
	READ_CLR(STUARTC_BASE + UARTC_LSR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_RBR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_IIR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_MSR_OFFSET);
	/* Enable UART and receive interrupts */
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, (UARTC_IER_RDR)|UARTC_IER_THRE|UARTC_IER_TMO_INT_EN);

	/* Read registers to clear all pending bits again for lucky */
	/*
	IN8(STUARTC_BASE + UARTC_LSR_OFFSET); 
	IN8(STUARTC_BASE + UARTC_RBR_OFFSET);
	IN8(STUARTC_BASE + UARTC_IIR_OFFSET);
	IN8(STUARTC_BASE + UARTC_MSR_OFFSET);
	*/
	READ_CLR(STUARTC_BASE + UARTC_LSR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_RBR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_IIR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_MSR_OFFSET);

}



 PUBLIC void UART2_Init(u32 use_io1_0)
{
	u32 regdata=0;
	unsigned char tmp;


	//enable clock
	regdata = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, regdata|PWR_SMU_CLK_UART2_EN);


#ifndef CFG_B2B_SIMU 
	
 	/*所有用到模拟IO的，必须先让SW把下面寄存器配成1。*/
	HW_WRITE_REG_BIT(0x161010A4, 0, 0, 1);

	
if (1)//(USE_32K_RTC==0) 
{
/*
	//io mux to uart2 4/5
	HW_WRITE_REG_BIT(0x17400008,3,0,6);
	HW_WRITE_REG_BIT(0x17400008,12,11,1);
	HW_WRITE_REG_BIT(0x17400008,19,16,6);
	HW_WRITE_REG_BIT(0x17400008,28,27,2);
	//uart2 location equal 1
	HW_WRITE_REG_BIT(0x17400050,11,8,1);
*/
	//io mux to uart2 0/1
	HW_WRITE_REG_BIT(0x17400004,3,0,6);
	HW_WRITE_REG_BIT(0x17400004,12,11,1);
	HW_WRITE_REG_BIT(0x17400004,19,16,6);
	//HW_WRITE_REG_BIT(0x17400004,28,27,2);	
	HW_WRITE_REG_BIT(0x17400004,28,27,1);
	HW_WRITE_REG_BIT(0x17400008, 31, 0, 0x26092609);	

	//uart2 location equal 1
	HW_WRITE_REG_BIT(0x17400050,11,8,0);	
	HW_WRITE_REG_BIT(0x17400050,7,4,5); 


}
else //#if (USE_32K_RTC==0) 
{
	//io mux to uart2
#if defined(CONFIG_MP3) || defined(CONFIG_SPI_SLAVE_FUNC)
	HW_WRITE_REG_BIT(0x1740000c,3,0,6);
	HW_WRITE_REG_BIT(0x1740000c,12,11,1);
	HW_WRITE_REG_BIT(0x1740000c,19,16,6);
	HW_WRITE_REG_BIT(0x1740000c,28,27,1);
	//uart2 location equal 5
	//use gpio D2 D3
	//D2  <-----> txd
	//D3  <-----> rxd
	//change uart2
	HW_WRITE_REG_BIT(0x17400050,11,8,2);
#else
	HW_WRITE_REG_BIT(0x17400024,3,0,6);
	HW_WRITE_REG_BIT(0x17400024,12,11,1);
	HW_WRITE_REG_BIT(0x17400024,19,16,6);
	//HW_WRITE_REG_BIT(0x17400024,28,27,2);
	HW_WRITE_REG_BIT(0x17400024,28,27,1);
	//uart2 location equal 5
	//change uart1
	//gpio4 <----> txd
	//gpio5 <----> rxd
	HW_WRITE_REG_BIT(0x17400050,7,4,0);
	//change uart2
	HW_WRITE_REG_BIT(0x17400050,11,8,5);
#endif

}//#if (USE_32K_RTC==0)
	
	
	/* Clear everything */
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, 0x0);
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, 0x0);

	/* Setup baud rate */ 
	UART2_set_baudrate(UART2_BAUD_RATE);

	/* Setup parity, data bits, and stop bits */
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, (UARTC_LCR_PARITY_NONE |
				UARTC_LCR_BITS8 | UARTC_LCR_STOP1));

	/* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
	OUT8(STUARTC_BASE + UARTC_FCR_OFFSET,
			(UARTC_FCR_FIFO_EN |
			 UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET |
			 UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));

	/* Read registers to clear all pending bits */
	/*
	IN8(STUARTC_BASE + UARTC_LSR_OFFSET);
	IN8(STUARTC_BASE + UARTC_RBR_OFFSET);
	IN8(STUARTC_BASE + UARTC_IIR_OFFSET);
	IN8(STUARTC_BASE + UARTC_MSR_OFFSET);
	*/
	READ_CLR(STUARTC_BASE + UARTC_LSR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_RBR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_IIR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_MSR_OFFSET);
	/* Enable UART and receive interrupts */
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, (UARTC_IER_RDR)|UARTC_IER_THRE|UARTC_IER_TMO_INT_EN);

	/* Read registers to clear all pending bits again for lucky */
	/*
	IN8(STUARTC_BASE + UARTC_LSR_OFFSET); 
	IN8(STUARTC_BASE + UARTC_RBR_OFFSET);
	IN8(STUARTC_BASE + UARTC_IIR_OFFSET);
	IN8(STUARTC_BASE + UARTC_MSR_OFFSET);
	*/
	READ_CLR(STUARTC_BASE + UARTC_LSR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_RBR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_IIR_OFFSET);
	READ_CLR(STUARTC_BASE + UARTC_MSR_OFFSET);

    hal_register_isr(DEV_INT_NUM_UART, atbm_uart_general_hander,NULL);
	hal_global_int_en(DEV_INT_NUM_UART);
#endif /*CFG_B2B_SIMU*/
	return;
}


uint32 uart2_tx_fifo_count = 0;


/**************************************************************************
**
** NAME     UART2_Send
**
** PARAMETERS:  Data
**
** RETURNS:
**
** DESCRIPTION  Send a byte to the UART port.
**
** NOTES:       None.
**************************************************************************/
FLASH_FUNC PUBLIC int UART2_Send(uint8 Data)
{
#ifndef CFG_B2B_SIMU
	if (uart2_tx_fifo_count > 8)
	{
	    if (UART2_is_can_tx() == 0)
	    {  
	    	
	    	//enable tx empty interrupt
	    	uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
			OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata|UARTC_IER_THRE);
	         /* The caller has to try again */
	        return FALSE;
	    }
		uart2_tx_fifo_count = 0;
	}
    UART2_put_char(Data);    
	uart2_tx_fifo_count++;

	if (UART2_is_can_tx() == 0)
	{
		uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
		OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata|UARTC_IER_THRE);
	}
#else
     putchar(Data);
#endif /*CFG_B2B_SIMU*/
    return TRUE;
}

extern 	void CmdLine_SetTime(int timeout);
void UART2_PowerSave_Later();

/**************************************************************************
**
** NAME     UART2_Recv
**
** PARAMETERS:  pData
**
** RETURNS:
**
** DESCRIPTION  Read a byte from the UART port.
**
** NOTES:       None.
**************************************************************************/
PUBLIC FLASH_FUNC int UART2_Recv(uint8 * pData)
{
#ifndef CFG_B2B_SIMU
    if (UART2_is_have_rx())
    {
        *pData = UART2_get_char();
#ifndef CONFIG_8266_AT_CMD		
		if(Uart_TSPT_Echo_flag == 1){
			if(Uart_TSPT_Echo_Input_flag == 1){
				if ( UART2_is_can_tx()){
					UART2_put_char(*pData); 
				}
			}
    	}
#endif
		
		UART2_PowerSave_Later();
        return TRUE;
    }
#endif /*CFG_B2B_SIMU*/
    return FALSE;
}



/**************************************************************************
**
** NAME     UART2_TxEmptyIrqHandler
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  TX Empty IRQ handler
**
** NOTES:       None.
**************************************************************************/
NORELOC void UART2_TxEmptyIrqHandler(unsigned Priority) 
{
    
    //clear tx empty interrupt
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata& (~UARTC_IER_THRE));
	Console_SendDataInIrq();
}

NORELOC void UART2_TxCmdEmptyIrqHandler(unsigned Priority)
{

    //clear tx empty interrupt
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata& (~UARTC_IER_THRE));
	Command_SendDataInIrq();
}

/**************************************************************************
**
** NAME     UART2_RxTriggerIrqHandler
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  RX Trigger IRQ handler
**
** NOTES:       None.
**************************************************************************/
SEC_TEXT_L1_FUNC NORELOC void UART2_RxTriggerIrqHandler(unsigned Priority)
{
	u8 Data;
	while (!UART2_Recv(&Data))
	{
	}
   //iot_printf("Console_ReadDataInIrq()\n");
	//Console_ReadDataInIrq();

}
  
NORELOC PRIVATE SEC_TEXT_L1_FUNC void UART2_IrqHandler(unsigned Priority)
{
#ifndef CFG_B2B_SIMU
#if (USE_CMD_LINE)
	uint8 regdata;
	regdata = UART2_read_IIR();
	if (UART2_is_real_have_rx(regdata))
	{
		if(UART2_is_have_rx())
		{
			UART2_RxTriggerIrqHandler(Priority);
		}else
		{
			UART2_fifo_restart(regdata);
		}
	}
#endif //(USE_CMD_LINE)
	if(UART2_is_can_tx()){
		UART2_TxEmptyIrqHandler(Priority);
	}
#endif /*CFG_B2B_SIMU*/
}

void UART2_PowerSave_Later(){
#ifndef MF_WAKEUP_LIGHTSLEEP

#if (USE_POWER_SAVING1)
	if ((sPlatformGlobal.PowerBusyEvents & SYS_PWR_EVENT_HOST_WUP) == 0)
	{
		/* The system may go to sleep any time.
		   The wakeup time is likely to be short and we have no time to get a full command.
		   But this may also be noise, we can't suspend power-save mode indefinately
		*/
		if ((sPlatformGlobal.PowerBusyEvents & SYS_PWR_EVENT_CMD_LINE_BUSY) == 0)
		{
			//if(iot_boot_volatile_sect.wifi_param.system_sleep_mode){
			//	DBG_Printf("wakeup 10s beacuse uart\n");
			//}
			CmdLine_SetTime(5*1000000);
			lmac_SetPowerBusyEvent(SYS_PWR_EVENT_CMD_LINE_BUSY);
		}
	}
#endif
#endif//MF_WAKEUP_LIGHTSLEEP

}


#endif //#if (CHIP_TYPE == CHIP_ARES)
