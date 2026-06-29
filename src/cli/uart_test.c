/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

/*
 * uart_test.c
 *
 *  Created on: 2020-6-22
 *      Author: NANXIAOFENG
 */
#include "stddefs.h"
#include "reloc_defs.h"
#include "uart.h"
#include "uart_sdk.h"
#include "gpio.h"
#include "console.h"
#include "command.h"
#include "hal.h"

static atcuart200_reg_p	 uart_dev;

u32 UART_CLOCK = UARTC_CLOCK_40;

u8 rbuf[2048];

//void UART_IrqHandler(unsigned Priority){
//	int j= 0;
//	memset(rbuf,0,2048);
//	disable_interrupt(Priority);
//	if(Priority == 19)
//	{
//		iot_printf("uart 0 recv :\n");
//		hal_uart_recv(uart0,rbuf);
//
//		for(j = 0; j < strlen(rbuf); j++)
//		{
//			iot_printf("%c ",rbuf[j]);
//		}
//		//iot_printf("\n");
//		//hal_uart_send(uart2,rbuf,strlen(rbuf));
//
//	}
//	else if(Priority == 20)
//	{
//		//iot_printf("uart 1 recv\n");
//		hal_uart_recv(uart1,rbuf);
//		//hal_uart_send(uart2,rbuf,strlen(rbuf));
//
//	}
//	else if(Priority == 31)
//	{
//		iot_printf("uart 2 recv :\n");
//		hal_uart_recv(uart2,rbuf);
//		for(j = 0; j < strlen(rbuf); j++)
//		{
//			iot_printf("%c ",rbuf[j]);
//		}
//		//iot_printf("\n");
//		//lmac_Wait(5000000);
//		//hal_uart_send(uart0,rbuf,strlen(rbuf));
//	}
//	else{
//		return;
//	}
//    //iot_printf("%s\n",rbuf);
//}

/*
 *   DUAD UART IO MASK Set
 *   | localtion |  UART 0 |  UART 1  |  UART 2  |
 *   | 0x1740050 |  [7:4 ] |  [11:8]  |  [15:12] |
 *
 *   | localtion |    0    |     1    |    2    |    3    |     4   |    5     |    6     |     7     |    8     |    9     |
 *   | TX        |  GPIO 0 |  GPIO 2  |  GPIO 4 |  GPIO 6 |  GPIO 8 |  GPIO 16 |  GPIO 18 |  GPIO 20  |  GPIO 22 |  GPIO 24 |
 *   | RX        |  GPIO 1 |  GPIO 3  |  GPIO 5 |  GPIO 7 |  GPIO 9 |  GPIO 17 |  GPIO 19 |  GPIO 21  |  GPIO 23 |  GPIO 25 |
 *
 *   QUAD UART IO MASK SET
 *   |	UART	|	TX		|	RX		|	RTS		|	CTS		|
 *   |	UART1	|	GPIO18	|	GPIO17	|	GPIO16	|	GPIO19	|
 *   |	UART2	|	GPIO6	|	GPIO5	|	GPIO4	|	GPIO7	|
 *   |	UART3	|	GPIO2	|	GPIO1	|	GPIO0	|	GPIO3	|
 */
void uart_io_mask_func(Uart_InitTpyeDef *uartx)
{
	 //iot_printf("%s %d,%d \n",__func__,__LINE__,uartx->uart_num);
	 if(uartx->Uartx > 2)
	 {
          return;
	 }
	 if(uartx->HwFlowCtl == 1)
	 {
		 iot_printf("%s %d\n",__func__,__LINE__);
		if(uartx->Uartx == 1)
		{
			gpio_set_pin_func(GPIO16,UART_FUNC);
			gpio_set_pin_func(GPIO17,UART_FUNC);
			gpio_set_pin_func(GPIO18,UART_FUNC);
			gpio_set_pin_func(GPIO19,UART_FUNC);

		}
		else if(uartx->Uartx == 2){
			gpio_set_pin_func(GPIO4,UART_FUNC);
			gpio_set_pin_func(GPIO5,UART_FUNC);
			gpio_set_pin_func(GPIO6,UART_FUNC);
			gpio_set_pin_func(GPIO7,UART_FUNC);
		}
		else if(uartx->Uartx == 3){
			gpio_set_pin_func(GPIO0,UART_FUNC);
			gpio_set_pin_func(GPIO1,UART_FUNC);
			gpio_set_pin_func(GPIO2,UART_FUNC);
			gpio_set_pin_func(GPIO3,UART_FUNC);
		}
		else{
		 return;
		}
	 }
	 else
	 {
		if(uartx->Uartx == 0)
		{
			HW_WRITE_REG_BIT(UART_LOCATION_REG,7,4,uartx->UART_IO_Mask);
		}
		else if(uartx->Uartx == 1){
			HW_WRITE_REG_BIT(UART_LOCATION_REG,11,8,uartx->UART_IO_Mask);
		}
		else if(uartx->Uartx == 2){
			HW_WRITE_REG_BIT(UART_LOCATION_REG,15,12,uartx->UART_IO_Mask);
		}
		else{
			return;
		}
		if(uartx->UART_IO_Mask == 0){
			iot_printf("%s %d\n",__func__,__LINE__);
			gpio_set_pin_func(GPIO0,UART_FUNC);
			gpio_set_pin_func(GPIO1,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 1){
			gpio_set_pin_func(GPIO2,UART_FUNC);
			gpio_set_pin_func(GPIO3,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 2){
			gpio_set_pin_func(GPIO4,UART_FUNC);
			gpio_set_pin_func(GPIO5,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 3){
			gpio_set_pin_func(GPIO6,UART_FUNC);
			gpio_set_pin_func(GPIO7,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 4){
			gpio_set_pin_func(GPIO8,UART_FUNC);
			gpio_set_pin_func(GPIO9,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 5){
			gpio_set_pin_func(GPIO16,UART_FUNC);
			gpio_set_pin_func(GPIO17,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 6){
			gpio_set_pin_func(GPIO18,UART_FUNC);
			gpio_set_pin_func(GPIO19,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 7){
			gpio_set_pin_func(GPIO20,UART_FUNC);
			gpio_set_pin_func(GPIO21,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 8){
			gpio_set_pin_func(GPIO22,UART_FUNC);
			gpio_set_pin_func(GPIO23,UART_FUNC);
		}
		else if(uartx->UART_IO_Mask == 9){
			gpio_set_pin_func(GPIO24,UART_FUNC);
			gpio_set_pin_func(GPIO25,UART_FUNC);
		}
		else{
			return;
		}
	 }
}

/*
 * 	MHz
 *  |	Clock Source	|	BaudRate MIN	|	BaudRate MAX	|
 *  |	UARTC_CLOCK_40	|					|	1.25 Mbps		|
 *  |	UARTC_CLOCK_80	|					|	2.5  Mbps		|
 *  |	UARTC_CLOCK_160	|					|	5    Mbps		|
 */
void hal_uart_clock_source_set(u32 clock)
{
	UART_CLOCK = clock;
}


int hal_uart_set_baudrate(enum uart_num uartx,unsigned long baudrate)
{
	if(uartx == uart0)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS;
	}
	else if(uartx== uart1)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_2;
	}
	else if(uartx == uart2)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_3;
	}
	else{
		return -1;
	}

	unsigned long baud_div_tmp=0, baud_div_tmp2=0;
	unsigned long tmp =0,tmp2 =0;
	unsigned long tmp_ret=UART_CLOCK;
	unsigned long baud_div=0,baud_div_ret=0;

	for(tmp=8;tmp<=32;tmp+=2){
		baud_div_tmp2 =		(UART_CLOCK*10 / (tmp * baudrate));
		baud_div_tmp =	(UART_CLOCK / (tmp * baudrate))*10;

		if((baud_div_tmp2 - baud_div_tmp) > 5)
			baud_div_tmp2 = baud_div_tmp/10 +1 ;
		else
			baud_div_tmp2 = baud_div_tmp/10;

		baud_div_tmp = (tmp* baud_div_tmp2* baudrate);

		if(UART_CLOCK>baud_div_tmp)
			tmp2 = UART_CLOCK  - baud_div_tmp;
		else
			tmp2 =  baud_div_tmp - UART_CLOCK;

		if(tmp_ret>tmp2){
			baud_div_ret = tmp;
			baud_div = baud_div_tmp2;
			tmp_ret = tmp2;
		}
	}

	ATCUART200_SET_FIELD(uart_dev->OSCR,OSCR,OSC,(unsigned char)baud_div_ret);

	ATCUART200_SET_FIELD(uart_dev->LCR,LCR,DLAB,0x1);

	ATCUART200_SET_FIELD(uart_dev->IER_DLM,DLM,DLM,(unsigned char)(baud_div >> 8));
	ATCUART200_SET_FIELD(uart_dev->RBR_THR_DLL,DLL,DLL,(unsigned char)baud_div);

	ATCUART200_SET_FIELD(uart_dev->LCR,LCR,DLAB,0x0);

	return 0;
}

int hal_uart_config(Uart_InitTpyeDef *uartx)
{
	if(uartx->Uartx == uart0)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS;
	}
	else if(uartx->Uartx == uart1)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_2;
	}
	else if(uartx->Uartx == uart2)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_3;
	}
	else{
		return -1;
	}

	/* Clear everything */
	uart_dev->IER_DLM = ATCUART200_IER_DEFAULT;
	uart_dev->LCR = ATCUART200_LCR_DEFAULT;

	hal_uart_set_baudrate(uartx->Uartx,uartx->BaudRate);

	/* Setup parity, data bits, and stop bits */
	if(uartx->Stopbit != 0){
		uartx->Stopbit = 1;
	}

    uart_dev->LCR =
    		ATCUART200_PREPARE(LCR, SPS, ((uartx->Partity&0x4)>>2))   |
     		ATCUART200_PREPARE(LCR, EPS, ((uartx->Partity&0x2)>>1))   |
     		ATCUART200_PREPARE(LCR, PEN, (uartx->Partity&0x1))        |
     		ATCUART200_PREPARE(LCR, STB,  uartx->Stopbit)             |
     		ATCUART200_PREPARE(LCR, WLS,  uartx->WordLength);


    if(uartx->HwFlowCtl == HwFlowCtl_En)
    {

    }

    /* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
    uart_dev->IIR_FCR =
    		ATCUART200_PREPARE(FCR,RFIFOT,   2)   |
     		ATCUART200_PREPARE(FCR,TFIFOT,   3)   |
     		ATCUART200_PREPARE(FCR,TFIFORST, 1)   |
     		ATCUART200_PREPARE(FCR,RFIFORST, 1)   |
     		ATCUART200_PREPARE(FCR,FIFOE,    1);

    /* Enable receive interrupts */
    ATCUART200_SET_FIELD(uart_dev->IER_DLM,IER,ELSI,1);
    ATCUART200_SET_FIELD(uart_dev->IER_DLM,IER,ERBI,UARTC_IER_RDR);

//	if(uartx->uart_num == 0)
//	{
//		IRQ_RegisterHandler(DEV_INT_NUM_UART, UART_IrqHandler);
//	}
//	else if(uartx->uart_num == 1)
//	{
//		IRQ_RegisterHandler(DEV_INT_NUM_UART, UART_IrqHandler);
//	}
//	else if(uartx->uart_num == 2)
//	{
//		IRQ_RegisterHandler(DEV_INT_NUM_UART, UART_IrqHandler);
//	}
}


int hal_uart_send(enum uart_num uartx,uint8* data, uint32 length){

    u32 size = length;
    u32 timeout_cnt=0;
    u32 i =16;
	if(uartx == 0)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS;
	}
	else if(uartx == 1)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_2;
	}
	else if(uartx == 2)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_3;
	}
	else{
		return -1;
	}

	/* THR Empty Enable */
	ATCUART200_SET_FIELD(uart_dev->IER_DLM,IER,ETHEI,UARTC_IER_THRE);

	while((size > 0) && (timeout_cnt<300000))
	{
		if(ATCUART200_GET_FIELD(uart_dev->LSR,LSR,THRE)){
			if(size/16){
               while(i--){
           		    ATCUART200_SET_FIELD(uart_dev->RBR_THR_DLL,THR,THR,*data);
           			data++;
           			size--;
               }
               i = 16;
			}
			else{
				while(size){
					ATCUART200_SET_FIELD(uart_dev->RBR_THR_DLL,THR,THR,*data);
					data++;
					size--;
				}
			}
		}
		else{
			timeout_cnt++;
		}
	}
	if(size == 0)
	{
		return 0;
	}else{
		return -1;
	}
}

int hal_uart_recv(enum uart_num uartx,uint8* data){

    u32 size = 0;


	if(uartx == 0)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS;
	}
	else if(uartx == 1)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_2;
	}
	else if(uartx == 2)
	{
		uart_dev = (atcuart200_reg_p) APB_UART_REGS_3;
	}
	else{
		return -1;
	}

	while((ATCUART200_GET_FIELD(uart_dev->LSR,LSR,DR)))
	{
	   *data = ATCUART200_GET_FIELD(uart_dev->RBR_THR_DLL,RBR,RBR);
		data++;
		size++;
	}
	return size;
}

//void test_main()
//{
//    u8 wbuf[26];
//    u16 j;
//	for(j = 0; j < 26; j++)
//	{
//		wbuf[j] = 'a' + j;
//		iot_printf("%c ",wbuf[j]);
//	}
//	iot_printf("\n");
//
//	Uart_InitTpyeDef UART0,UART1,UART2;
//
//	UART0.uart_num = uart0;
//	UART0.UART_IO_Mask = Mask_TX_IO0_RX_IO1;
//	UART0.BaudRate = 10000000;
//	UART0.WordLength = WordLength_8b;
//	UART0.Partity = Partity_NO;
//	UART0.Stopbit = Stopbit_1;
//	UART0.HwFlowCtl = HwFlowCtl_None;
//
////	UART1.uart_num = uart1;
////	UART1.UART_IO_Mask = Mask_TX_IO2_RX_IO3;
////	UART1.BaudRate = 10000000;
////	UART1.WordLength = WordLength_8b;
////	UART1.Partity = Partity_NO;
////	UART1.Stopbit = Stopbit_1;
////	UART1.HwFlowCtl = HwFlowCtl_None;
//
//	UART2.uart_num = uart2;
//	UART2.UART_IO_Mask = Mask_TX_IO4_RX_IO5;
//	UART2.BaudRate = 10000000;
//	UART2.WordLength = WordLength_8b;
//	UART2.Partity = Partity_NO;
//	UART2.Stopbit = Stopbit_1;
//	UART2.HwFlowCtl = HwFlowCtl_None;
//
//	HW_WRITE_REG_BIT(0x16100010 ,10,9,0x3);
//	HW_WRITE_REG_BIT(0x16100010 ,14,13,0x3);
//
//	hal_uart_init(&UART0);
//	//hal_uart_init(&UART1);
//	hal_uart_init(&UART2);
//
//	while(1){
//		if(hal_uart_send(uart0,wbuf,26) == 0)
//		{
//			iot_printf("OK\n");
//		}
//		lmac_Wait(1000000);
//	}
//
////	if(hal_uart_send(uart2,wbuf,26) == 0)
////	{
////		iot_printf("OK\n");
////	}
//}


