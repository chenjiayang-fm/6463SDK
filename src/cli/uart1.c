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


/* Device base address */
#undef STUARTC_BASE
#define STUARTC_BASE                    APB_UART_REGS
#define UART1_BAUD_RATE    				1000000 // 230400

extern u32_t Uart_TSPT_Echo_flag;
extern u32_t Uart_TSPT_Echo_Input_flag;


/***********************************************************************/
/***                        Constants                                ***/
/***********************************************************************/



//#define UART1_CLOCK_DIV      (SYS_PAS_CLOCKS_PER_US*1000000)/(16*UART1_BAUD_RATE) /* Clock in Hz */
#define UART1_TX_FIFO_SIZE   16      



/***********************************************************************/
/***               Internally Visible Static Data                    ***/
/***********************************************************************/
NO_FLASH_IRQ_FUNC NORELOC  void atbm_uart_general_hander(unsigned Priority);
NORELOC  void UART1_TxEmptyIrqHandler(unsigned Priority);
#if (USE_CMD_LINE)
NORELOC  void UART1_RxTriggerIrqHandler(unsigned Priority);
#endif
NORELOC void UART1_IrqHandler(unsigned Priority);

#define IN8(reg) 		(uint8)( (*(volatile unsigned long *)(reg)) & 0x000000FF )
#ifndef OUT8
#define OUT8(reg, data)			( (*( (volatile uint8 *) (reg) ) ) = (uint8)(data) )
#endif  //OUT8
#define READ_CLR(reg) 	(*(volatile unsigned long *)(reg))

#define UART1_DIV_VALUE 26 

extern int Console_SendDataInIrq(void);


NORELOC FLASH_FUNC int UART1_set_baudrate(unsigned long baudrate)
{
	unsigned long baud_div_tmp=0, baud_div_tmp2=0;	/* baud rate divisor */
	unsigned long temp_word;
	unsigned long tmp =0,tmp2 =0;
	unsigned long tmp_ret=UARTC_CLOCK;
	unsigned long baud_div=0,baud_div_ret=0;	/* baud rate divisor */
	//tmp_point = baud_div/baud_div_tmp;
	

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

NORELOC  ITCM_PRI2_FLASH_FUNC void UART1_disable_rx_irq(void)
{
    	//enable rx  interrupt
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	regdata &= ~UARTC_IER_RDR;
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata);
}

NORELOC  ITCM_PRI2_FLASH_FUNC void UART1_enable_rx_irq(void)
{
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata|UARTC_IER_RDR);
}

NORELOC  inline int UART1_is_have_rx(void)
{
	return IN8(STUARTC_BASE + UARTC_LSR_OFFSET) & UARTC_LSR_RDR;
}

NORELOC  inline int UART1_is_can_tx(void)
{
	return (IN8(STUARTC_BASE + UARTC_LSR_OFFSET) & UARTC_LSR_THRE);
}


NORELOC  inline int UART1_is_tx_empty(void)
{
	return (IN8(STUARTC_BASE + UARTC_LSR_OFFSET) & UARTC_LSR_TE);
}

NORELOC   int UART1_get_char(void)
{
	//while (!UART1_is_have_rx())
	//	;

	return IN8(STUARTC_BASE + UARTC_RBR_OFFSET);
}

NORELOC  void UART1_put_char(int ch)
{
	//while (!UART1_is_can_tx())
	//	;

	OUT8(STUARTC_BASE + UARTC_THR_OFFSET, ch);
}
//. 0：不使能流控
//. 1：使能 RTS
//. 2：使能 CTS
//. 3：同时使能 RTS 和 CTS

FLASH_FUNC PUBLIC void UART1_RtsCts_Set(unsigned char flowCtl)
{
	unsigned char tmp;
#ifdef CONFIG_8266_AT_CMD
	if (flowCtl == 0)
	{
		//0X17400008[3:0]	CTS
		//0X17400008[18:16]   RTS
		HW_WRITE_REG_BIT(0x17400008, 3, 0, 3);//cts disable
		HW_WRITE_REG_BIT(0x17400008, 19, 16, 3);//rts disable
		/* enable rts/cts*/
		tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
		tmp &= ~((UARTC_MCR_RTS)|BIT(5));
		OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);
	}else if ((flowCtl == 3) || (flowCtl == 1))
	{
		HW_WRITE_REG_BIT(0x17400008, 3, 0, 1);//cts enable
		HW_WRITE_REG_BIT(0x17400008, 19, 16, 1);//rts enable
		/* enable rts/cts*/
		tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
		tmp |= UARTC_MCR_RTS | BIT(5);
		OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);
	}else
	{
		HW_WRITE_REG_BIT(0x17400008, 3, 0, 1);//cts enable
		HW_WRITE_REG_BIT(0x17400008, 19, 16, 3);//rts disable
		/* auto-cts only*/
		tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
		tmp &= ~(UARTC_MCR_RTS);
		tmp |= BIT(5);
		OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);
	}
#else
	if (flowCtl == 2)
	{
		HW_WRITE_REG_BIT(0x17400008, 3, 0, 1);//cts enable
		HW_WRITE_REG_BIT(0x17400008, 19, 16, 3);//rts disable
		/* auto-cts only*/
		tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
		tmp &= ~(UARTC_MCR_RTS);
		tmp |= BIT(5);
		OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);	
	}else if ((flowCtl == 3) || (flowCtl == 1))
	{
		HW_WRITE_REG_BIT(0x17400008, 3, 0, 1);//cts enable
		HW_WRITE_REG_BIT(0x17400008, 19, 16, 1);//rts enable
		/* enable rts/cts*/
		tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
		tmp |= UARTC_MCR_RTS | BIT(5);
		OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);
	}else
	{
		//0X17400008[3:0]	CTS
		//0X17400008[18:16]   RTS
		//HW_WRITE_REG_BIT(0x17400008, 3, 0, 3);//cts disable
		//HW_WRITE_REG_BIT(0x17400008, 19, 16, 3);//rts disable
		/* enable rts/cts*/
		tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
		tmp &= ~((UARTC_MCR_RTS)|BIT(5));
		OUT8(STUARTC_BASE + UARTC_MCR_OFFSET, (unsigned char)tmp);
	}
#endif
}

FLASH_FUNC PUBLIC void UART1_Rts_Set_Sw(bool val)
{
	
	unsigned char tmp;
	tmp = IN8(STUARTC_BASE + UARTC_MCR_OFFSET);
	if (UARTC_MCR_RTS & tmp)
	{
		if(val){
			gpio_set_pin_func(GPIO3,GPIO_FUNC);
			gpio_output_config(GPIO3);
			gpio_output_value(GPIO3,val);
		}
		else {
			gpio_set_pin_func(GPIO3,UART_FUNC);
		}
	}
}

FLASH_FUNC void UART1_fifo_restart(uint8 iirData)
{
	uint8 regdata;

	regdata = (UARTC_FCR_FIFO_EN | UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56);
	
	regdata &= ~(UARTC_FCR_FIFO_EN);
	OUT8(STUARTC_BASE + UARTC_FCR_OFFSET, regdata);
	
	regdata |= (UARTC_FCR_FIFO_EN);
	OUT8(STUARTC_BASE + UARTC_FCR_OFFSET, regdata);
	
}

FLASH_FUNC  uint8 UART1_read_IIR(void)
{
	uint8 regdata = (IN8(STUARTC_BASE + UARTC_IIR_OFFSET) & 0x0F);
	return regdata;
}

NO_FLASH_IRQ_FUNC int UART1_is_real_have_rx(uint8 regdata)
{	
	return ((0x4 == regdata ) || (0xC == regdata));
}

NO_FLASH_IRQ_FUNC int UART1_is_real_can_tx(uint8 regdata)
{	
	return (0x2 == regdata);
}

/*********************************************************************/
/* UART0 Support Functions                                        */
/*********************************************************************/

FLASH_FUNC void UART1_change_params(unsigned long rate, unsigned char data_len,  unsigned char stopbits, unsigned char parity)
{
	unsigned char u8mask = 0;
	//DBG_Printf("rate:%d  data_len:%d,stopbits:%d, parity:%d\n",rate, data_len, stopbits, stopbits);

	/* Clear everything */
	//OUT8(STUARTC_BASE + UARTC_IER_OFFSET, 0x0);
	//OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, 0x0);
	if((rate < 9600)||(rate  > 2000000))	 //Invalide rate parameters <9600  or >1M, set default UART1_BAUD_RATE :115200                    
	{
		rate = UART1_BAUD_RATE;
	}
	
	/* Setup baud rate */ 
	UART1_set_baudrate(rate);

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
	}else {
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

PUBLIC void UART1_Init(u32 use_io1_0)
{
	u32 regdata=0;
#ifdef CONFIG_UART_CMD_DEBUG
	gpio_set_pin_func(GPIO2,UART_FUNC);
	gpio_set_pin_func(GPIO3,UART_FUNC);

		//io mux to uart1 2/3
	//HW_WRITE_REG_BIT(0x17400008,3,0,6);
	//HW_WRITE_REG_BIT(0x17400008,12,11,1);
	//HW_WRITE_REG_BIT(0x17400008,19,16,6);
	//HW_WRITE_REG_BIT(0x17400008,28,27,1);	
	//uart1 location equal 1
	HW_WRITE_REG_BIT(0x17400050,7,4,1); 

	//uart reset
	//HW_WRITE_REG_BIT(0x16100074,19,19,1);
	//_flash_udelay(1000);
	//HW_WRITE_REG_BIT(0x16100074,19,19,0);

#endif

#ifndef CFG_B2B_SIMU 

	//enable clock
	regdata = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, regdata|PWR_SMU_CLK_UART1_EN);


	/* Clear everything */
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, 0x0);
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET, 0x0);

	/* Setup baud rate */ 
	UART1_set_baudrate(UART1_BAUD_RATE);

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



uint32 uart1_tx_fifo_count = 0;

/**************************************************************************
**
** NAME     UART1_Send
**
** PARAMETERS:  Data
**
** RETURNS:
**
** DESCRIPTION  Send a byte to the UART port.
**
** NOTES:       None.
**************************************************************************/
FLASH_FUNC PUBLIC int UART1_Send(uint8 Data)
{
#ifndef CFG_B2B_SIMU
	if (uart1_tx_fifo_count > 8)
	{
	    if ( UART1_is_can_tx() == 0)
	    {  
	    	//enable tx empty interrupt
	    	uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
			OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata|UARTC_IER_THRE);
	         /* The caller has to try again */
	        return FALSE;
	    }
		uart1_tx_fifo_count = 0;
	}
    UART1_put_char(Data);    
	uart1_tx_fifo_count++;
#else
     putchar(Data);
#endif /*CFG_B2B_SIMU*/
    return TRUE;
}

extern 	void CmdLine_SetTime(int timeout);
void UART1_PowerSave_Later();

/**************************************************************************
**
** NAME     UART1_Recv
**
** PARAMETERS:  pData
**
** RETURNS:
**
** DESCRIPTION  Read a byte from the UART port.
**
** NOTES:       None.
**************************************************************************/
PUBLIC FLASH_FUNC int UART1_Recv(uint8 * pData)
{
#ifndef CFG_B2B_SIMU
    if (UART1_is_have_rx())
    {
        *pData = UART1_get_char();
#ifndef CONFIG_8266_AT_CMD
		if(Uart_TSPT_Echo_flag == 1)
		{
			if(Uart_TSPT_Echo_Input_flag == 1){
				if ( UART1_is_can_tx()){
					UART1_put_char(*pData); 
				}	
			}
		}
#endif
		UART1_PowerSave_Later();
        return TRUE;
    }
#endif /*CFG_B2B_SIMU*/
    return FALSE;
}



/**************************************************************************
**
** NAME     UART1_TxEmptyIrqHandler
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  TX Empty IRQ handler
**
** NOTES:       None.
**************************************************************************/
NORELOC void UART1_TxEmptyIrqHandler(unsigned Priority) 
{
    
    //clear tx empty interrupt
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata& (~UARTC_IER_THRE));

    Console_SendDataInIrq();
}

NORELOC void UART1_TxCmdEmptyIrqHandler(unsigned Priority)
{
    
    //clear tx empty interrupt
    uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata& (~UARTC_IER_THRE));

    Command_SendDataInIrq();
}


#if (USE_CMD_LINE)
/**************************************************************************
**
** NAME     UART1_RxTriggerIrqHandler
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  RX Trigger IRQ handler
**
** NOTES:       None.
**************************************************************************/
NORELOC void UART1_RxTriggerIrqHandler(unsigned Priority)
{
	u8 Data;
   //iot_printf("Console_ReadDataInIrq()\n");
	//Console_ReadDataInIrq();
   while (!UART1_Recv(&Data))
   {
   }

}
#endif //(USE_CMD_LINE)

NORELOC SEC_TEXT_L1_FUNC void UART1_IrqHandler(unsigned Priority)
{
#ifndef CFG_B2B_SIMU
#if (USE_CMD_LINE)
	uint8 regdata;
	regdata = UART1_read_IIR();
	if (UART1_is_real_have_rx(regdata))
	{
		if(UART1_is_have_rx())
		{
			UART1_RxTriggerIrqHandler(Priority);
		}else
		{
			UART1_fifo_restart(regdata);
		}
	}
#endif //(USE_CMD_LINE)
	if(UART1_is_can_tx()){
		UART1_TxEmptyIrqHandler(Priority);
	}
#endif /*CFG_B2B_SIMU*/
}

void UART1_PowerSave_Later(){
#ifndef MF_WAKEUP_LIGHTSLEEP	
#ifdef CONFIG_AT_CMD_SUPPORT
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
#endif //#ifdef CONFIG_AT_CMD_SUPPORT
#endif//MF_WAKEUP_LIGHTSLEEP
}



static struct UartPowerSave * uart_ps[2];
extern struct powersave_resume * ps_resume;

/**************************************************************************
**
** NAME         UART1_PowerResume
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  Resume after sleep
**
**************************************************************************/
PUBLIC void UART_PowerResume(void)
{
#if (FPGA == 1)
	UART1_Init(0);
#endif
#if 0
    CONSOLE_UART_Init();
    CMD_UART_Init();
    //UART1_set_baudrate(UART1_BAUD_RATE);
    uart_ps[0] = (struct UartPowerSave *)&ps_resume->uart[0];
    uart_ps[1] = (struct UartPowerSave *)&ps_resume->uart[1];

	///////////////////////////////////////////////////
	OUT8(STUARTC_BASE + UARTC_DIV_OFFSET,uart_ps[0]->reg_UARTC_DIV_OFFSET);   
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET,uart_ps[0]->reg_UARTC_LCR_OFFSET|UARTC_LCR_DLAB);
	OUT8(STUARTC_BASE + UARTC_DLM_OFFSET,uart_ps[0]->reg_UARTC_DLM_OFFSET);
	OUT8(STUARTC_BASE + UARTC_DLL_OFFSET,uart_ps[0]->reg_UARTC_DLL_OFFSET);
	OUT8(STUARTC_BASE + UARTC_PSR_OFFSET,uart_ps[0]->reg_UARTC_PSR_OFFSET);
	OUT8(STUARTC_BASE + UARTC_LCR_OFFSET,uart_ps[0]->reg_UARTC_LCR_OFFSET);
	
	OUT8(APB_UART_REGS_2 + UARTC_DIV_OFFSET,uart_ps[1]->reg_UARTC_DIV_OFFSET);
	OUT8(APB_UART_REGS_2 + UARTC_LCR_OFFSET,uart_ps[1]->reg_UARTC_LCR_OFFSET|UARTC_LCR_DLAB);
	OUT8(APB_UART_REGS_2 + UARTC_DLM_OFFSET,uart_ps[1]->reg_UARTC_DLM_OFFSET);
	OUT8(APB_UART_REGS_2 + UARTC_DLL_OFFSET,uart_ps[1]->reg_UARTC_DLL_OFFSET);
	OUT8(APB_UART_REGS_2 + UARTC_PSR_OFFSET,uart_ps[1]->reg_UARTC_PSR_OFFSET);
	OUT8(APB_UART_REGS_2 + UARTC_LCR_OFFSET,uart_ps[1]->reg_UARTC_LCR_OFFSET);
#endif
	
}

PUBLIC void UART_PowerSuspend(void)
{
#if (CHIP_TYPE == CHIP_ATHENAB)
	u8 regdata = IN8(STUARTC_BASE + UARTC_FCR_OFFSET);
	regdata &= ~UARTC_FCR_RXFIFO_TRGL_MASK;
	OUT8(STUARTC_BASE + UARTC_FCR_OFFSET,regdata|UARTC_FCR_RFIFO64_TRGL1);
	/* Enable UART and receive interrupts */
	OUT8(STUARTC_BASE + UARTC_IER_OFFSET, (UARTC_IER_RDR));
#else //(CHIP_TYPE == CHIP_ARES)
/*
   uart_ps[0] = (struct UartPowerSave *)&ps_resume->uart[0];
   uart_ps[1] = (struct UartPowerSave *)&ps_resume->uart[1];



	uart_ps[0]->reg_UARTC_LCR_OFFSET = IN8(STUARTC_BASE + UARTC_LCR_OFFSET);
	uart_ps[0]->reg_UARTC_DLM_OFFSET = IN8(STUARTC_BASE + UARTC_DLM_OFFSET);
	uart_ps[0]->reg_UARTC_DLL_OFFSET = IN8(STUARTC_BASE + UARTC_DLL_OFFSET);
	uart_ps[0]->reg_UARTC_PSR_OFFSET = IN8(STUARTC_BASE + UARTC_PSR_OFFSET);
	uart_ps[0]->reg_UARTC_DIV_OFFSET = IN8(STUARTC_BASE + UARTC_DIV_OFFSET);
	
	uart_ps[1]->reg_UARTC_LCR_OFFSET = IN8(APB_UART_REGS_2 + UARTC_LCR_OFFSET);
	uart_ps[1]->reg_UARTC_DLM_OFFSET = IN8(APB_UART_REGS_2 + UARTC_DLM_OFFSET);
	uart_ps[1]->reg_UARTC_DLL_OFFSET = IN8(APB_UART_REGS_2 + UARTC_DLL_OFFSET);
	uart_ps[1]->reg_UARTC_PSR_OFFSET = IN8(APB_UART_REGS_2 + UARTC_PSR_OFFSET);
	uart_ps[1]->reg_UARTC_DIV_OFFSET = IN8(APB_UART_REGS_2 + UARTC_DIV_OFFSET);
	*/
	//disable tx irq
	/* Enable UART and receive interrupts */
	OUT8(APB_UART_REGS + UARTC_IER_OFFSET, (UARTC_IER_RDR));
	/* Enable UART and receive interrupts */
	OUT8(APB_UART_REGS_2 + UARTC_IER_OFFSET, (UARTC_IER_RDR));
	
#if PS_UART_DEBUG 
	//reset uart
	HW_WRITE_REG_BIT(0x16100074, 20, 20, 0x1);
#endif //#if PS_UART_DEBUG

#endif //(CHIP_TYPE == CHIP_ATHENAB)
}

#if (FPGA==1)
#include "lmac_os.h"
#define FPGA_UART_DEBUG 0

void uart_int_connect_wifi(void)
{
	HW_WRITE_REG_BIT(PWR_SMU_INT_PATH, 16, 16, 0x1);
	HW_WRITE_REG_BIT(PWR_SMU_INT_PATH, 24, 24, 0x0);
}

PUBLIC int UART_Send_RfBoard(uint8 Data)
{
    if ( UART1_is_can_tx() == 0)
    {  
    	//enable tx empty interrupt
		//uint8 regdata = IN8(STUARTC_BASE + UARTC_IER_OFFSET);
		//OUT8(STUARTC_BASE + UARTC_IER_OFFSET, regdata|UARTC_IER_THRE);
         /* The caller has to try again */
        return FALSE;
    }
    UART1_put_char(Data);    
    return TRUE;
}

u8 uartcmd[24][32]={	
	"cl 1 \n",
	"cl 2 \n",
	"cl 3 \n",
	"cl 4 \n",
	"cl 5 \n",
	"cl 6 \n",
	"cl 7 \n",
	"cl 8 \n",
	"cl 9 \n",
	"cl 10 \n",
	"cl 11 \n",
	"cl 12 \n",
	"cl 13 \n",
	"cl 14 \n",
	"wmem 0acc0184 c0000018 \n", // change to 40M  PHY_CHANNEL_TYPE_40M_CMD
	"wmem 0acc0184 c0000010 \n", // change to 20M  PHY_CHANNEL_TYPE_20M_CMD
	"wmem 0acb8804 00000005 \n", //change t0 rfmode  PHY_CHANNEL_TYPE_RF_ENABLE_CMD	
	"clT 0 \n",
	"clT 0 \n",
	"clT 2 \n",
	"clT 3 \n",//21
	"rfrmem ACB890C 4 \n", // PHY_DC_CALI_CMD1
	"rfrmem acb8914 4 \n", // PHY_DC_CALI_CMD1
    "rfrmem acc00b4 4 \n",
};

typedef struct RF_CONSOLE_LOCAL_S
{    volatile uint32     RxPut;
    uint32              RxGet;
    uint8               LastChar;
    uint8               test_step;
    uint8               resp_succ;
    uint8               Padding[1];
    uint32              resp_data;
    uint8               RxBuffer[CONSOLE_RX_BUF_SIZE];
}RF_CONSOLE_LOCAL;

DTCM_ZI RF_CONSOLE_LOCAL  uart_rf_console;

PUBLIC int UART_Read(uint8 * pData)
{
#ifndef CFG_B2B_SIMU
    if (UART1_is_have_rx())
    {
        *pData = UART1_get_char();
		//if ( drv_uart_is_can_tx()){
		//	drv_uart_put_char(*pData);	
		//}
        return TRUE;
    }
#endif /*CFG_B2B_SIMU*/
    return FALSE;
}

PUBLIC void uart_resp(void)
{
    unsigned RxPut;
	int loop = 10000;
	int cnt;
    char *arg;
	uint8 Data;
	//DBG_Printf("uart_resp++\n");

    RxPut = 0;
    while(RxPut < CONSOLE_RX_BUF_SIZE)
    {
        Data = 0;

        if (!UART_Read(&Data))
        {
        	if(loop<0) {
				DBG_Printf("uart_resp timeout\n");
            	break;
        	}
			lmac_Wait(1);
        }
		loop--;
		
		if(Data <= 0xa){
			continue;
		}
		
#if 0
		if (Data == '\n')
        {
            if ((uart_rf_console.LastChar == '\r')||(uart_rf_console.LastChar== 0))
            {
                /* Skip it, as we have have to accept both single '\r' and single '\n' as a new line.
                   Versatile UART can only interrupt on every 2-byte received.
                   Configure the host terminal to send \r\n. Do not consider \n\r as this is rare.
                */
                continue;
            }
        }
        else if ((Data == ' ') || (Data == '\t'))
        {
            /* In a script file, there may be lots of spaces. */
            if (uart_rf_console.LastChar == ' ' || uart_rf_console.LastChar == '\t')
            {
                /* skip it  */
                continue;
            }
        }
        else if (Data == '#')
        {
            /* Let we filter out the comments first, since these can overflow the RX FIFO,
               when the CMD line event handler is handling a command
            */
            uart_rf_console.LastChar = Data;
            continue;
        }
#endif
		if((Data <= 0x20) && (Data != '\r') && (Data != '\n')){
			continue;
		}
		
		//DBG_Printf("Data:%x\n",Data);

        uart_rf_console.LastChar = Data;
        uart_rf_console.RxBuffer[RxPut & (CONSOLE_RX_BUF_SIZE -1)] = (uint8)Data;
        RxPut ++;
        uart_rf_console.RxPut = RxPut;
		if(RxPut > 32){
			//DBG_Printf("uart_resp err%d %s\n",RxPut,uart_rf_console.RxBuffer);
			break;
		}
        if ((Data == '\r') || (Data == '\n'))
        {
        	if(RxPut != 12){
				//DBG_Printf("uart_resp err%d\n",RxPut);
			} 
			
			cnt = 0;
			while(cnt < RxPut){
				if(uart_rf_console.RxBuffer[cnt] == 'M'){
					break;
				}
				cnt ++;
			}
			
			arg = &uart_rf_console.RxBuffer[cnt];
			uart_rf_console.RxBuffer[RxPut]=0;
			//DBG_Printf("rf:%s\n",uart_rf_console.RxBuffer);
			if(memcmp("Mem",arg,3)){
				//DBG_Printf("uart_resp err1\n");
			}
			else {
				arg += 3;
				arg[8]=0;
				//DBG_Printf("[rf]:[arg] %s\n",arg);
				CmdLine_GetHex(&arg, &uart_rf_console.resp_data );
				//DBG_Printf("[rf]:[rsp] %x\n",uart_rf_console.resp_data);
				break;
			}
		//	memcpy(&uart_rf_console.RxBuffer[0],arg,(int)((&uart_rf_console.RxBuffer[uart_rf_console.RxPut])-arg));
        }
    }
	//DBG_Printf("uart_resp -- %d\n",RxPut);
}


u32 uart_cmd(int cmd)
{
#ifndef CFG_B2B_SIMU
	u8 data = uartcmd[cmd][0];
	int loop =0;
	int loop2 =0;
	u8 rxdata;

	uart_int_connect_wifi();
	
	Console_SetPolling(1);
	#if 0//FPGA_UART_DEBUG
	DBG_Printf("uartcmd[%d [%s]",cmd,uartcmd[cmd]);
	#endif
	while (UART_Read(&rxdata))
	{
	}

	u32 IState = lmac_DisableIrq();
	while(1){
		
		while(!UART_Send_RfBoard(data))
		{
			loop2++;
			if(loop2 > 1000000){
				ASSERT(0,0x91111);
				break;
			}
		}
		if(data == '\n')
			break;
		if(loop > 32){
			break;
		}
		loop++;
		data = uartcmd[cmd][loop];
	}
	if((cmd == PHY_DC_CALI_CMD1)||(cmd == PHY_DC_CALI_CMD2) || (cmd == PHY_CHANNEL_FREQ)){
		uart_rf_console.resp_data =0;
		uart_resp();
		//uart_resp();
	}
	lmac_RestoreIrq(IState);
	Console_SetPolling(0);
#endif
	return uart_rf_console.resp_data ;
}

void uart_cmd_str(char *cmd)
{
#ifndef CFG_B2B_SIMU
    u8 data = cmd[0];
    int loop =0;
	int loop2 =0;
    u32 IState = lmac_DisableIrq();

	Console_SetPolling(1);
    while(1){
		
		while(!UART_Send_RfBoard(data))
	    {
	    	loop2++;
			if(loop2 > 1000000){
				ASSERT(0,0x1112);
				break;
			}
	    }
		if(data == '\n')
			break;
		if(loop > 32){
			break;
		}
		loop++;
		data = cmd[loop];
	}
	Console_SetPolling(0);

	lmac_RestoreIrq(IState);
#endif
}

#endif

