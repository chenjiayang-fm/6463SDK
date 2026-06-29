/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/
/*
 * spi.h
 *
 *  Created on: 2018-11-23
 *      Author: NANXIAOFENG
 */

#ifndef SPI_H_
#define SPI_H_

#include "type.h"


//5 spi, 
//2 slave/master, 
//3/4/5 only master
enum SPI_NO{
   spi2 = 2,   //master mode or slave mode
   spi3 = 3,   //only master mode
   spi4 = 4,   //only master mode
   spi5 = 5    //only master mode
};

//spi3/4/5  <---->   5 gpio group
enum SPI_PIN_GROUP{
   spi_pin_group0 = 0,
   spi_pin_group1 = 1,   
   spi_pin_group2 = 2,  
   spi_pin_group3 = 3,    
   spi_pin_group4 = 4,
   spi_pin_group5 = 5	  
};


enum SPI_MODE{
   SPI_Master = 0,
   SPI_Slave
};

enum SPI_CLOCK_SOURCE{
	CLOCK_10M = 0,
	CLOCK_20M = 1,
	CLOCK_40M = 4,//use this, spi3 input clock is 40M
	CLOCK_80M = 6
};
enum SPI_Dir{
   LINE_4 = 0,
   LINE_3
};

enum SPI_FirstBit{
   SPI_FirstBit_MSB = 0,
   SPI_FirstBit_LSB
};

enum SPI_CPOL{
	SPI_CPOL_Low = 0,
	SPI_CPOL_High
};

enum SPI_CPHA{
	SPI_CPHA_Edge = 0,
	SPI_CPHA_2Edge
};

enum SPI_Status{
    Tx_Status,
    Rx_Status,
    SPIActive
};

enum SPI_CS_Config{
   hardware,
   sofeware
};

enum TransMode{
	write_and_read_same_time,
	write_only,
	read_only,
	write_read,
	read_write,
	write_Dummy_Read,
	read_Dummy_write,
	none_data,
	Dummy_write,
	Dummy_Read,
};

/*SPI dma chain*/
typedef struct atcdmac100_chreg_t {
	UINT32 ctrl;
	UINT32 src_addr;
	UINT32 dst_addr;
	UINT32 size;
	struct atcdmac100_chreg_t *llp;
}atcdmac100_chreg_s, *atcdmac100_chreg_p;

typedef struct
{
   enum SPI_NO SPI_No;
   enum SPI_PIN_GROUP SPI_PIN_Group;
   enum SPI_MODE SPI_MODE;             //SPI mode slave/master
   enum SPI_Dir SPI_Dir;               //3/4 line
   enum SPI_CPOL SPI_CPOL;             //用于设置串行时钟的隐态
   enum SPI_CPHA SPI_CPHA;             //用于设置位捕捉的时钟沿；
   enum SPI_FirstBit SPI_FirstBit;     //用于指定数据传输从MSB位还是LSB
   uint32_t SPI_Prescaler;             //用于设置发送接收的分频系数
   enum SPI_CS_Config SPI_CS_Config;   //CS/NSS 用软件控制或用硬件控制
   bool  SPI_DMA;                      //是否使能DMA
   bool  SPI_ADDR_EN;                  //是否使能SPI ADDR
   u32  DMA_Width;
   u32 SPI_ADDR_LEN;                   //地址长度
   bool  SPI_CMD_EN;                   //是否使能SPI CMD
}SPI_InitTpyeDef;

#define ATCSPI200_GET_FIELD(var, reg, field)		GET_FIELD(var, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET)
#define ATCSPI200_DEFAULT(reg, field)				PREPARE_FIELD(ATCSPI200_##reg##_##field##_##DEFAULT, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET )
#define ATCSPI200_PREPARE(reg, field, value)		PREPARE_FIELD(value, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET )
#define ATCSPI200_SET_FIELD(var, reg, field, value)	SET_FIELD(var, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET, value)

void HAL_SPI_Init(enum SPI_NO spi_no,SPI_InitTpyeDef *SPI_InitStruct);
void HAL_SPI_Reset(enum SPI_NO spi_no);
int HAL_SPI_Addr_Enable(enum SPI_NO spi_no,u32 addr_len);
int HAL_SPI_Cmd_Enable(enum SPI_NO spi_no,bool able);
int HAL_SPI_Clock_Set(enum SPI_NO spi_no,UINT32 timing);
u32 HAL_SPI_Set_SCLK_Period(enum SPI_NO spi_no,enum SPI_CLOCK_SOURCE SCLK_TYPE);
int HAL_SPI_CS2SCLK_Set(enum SPI_NO spi_no,u8 cs_clk);
int HAL_SPI_CSHT_Set(enum SPI_NO spi_no,u8 csht);

void HAL_SPI_Write_Data(enum SPI_NO spi_no,uint32 data);
u32 HAL_SPI_Read_Data(enum SPI_NO spi_no);
void HAL_SPI_Write(enum SPI_NO spi_no,uint8 *pdata,int len);
void HAL_SPI_Read(enum SPI_NO spi_no,uint8 *pdata,int len);
u32 HAL_SPI_GET_Status(enum SPI_NO spi_no,enum SPI_Status);
uint8 HAL_SPI_read_write(uint8 data);
#endif /* SPI_H_ */
