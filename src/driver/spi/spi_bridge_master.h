/*
 * spi.h
 *
 *  Created on: 2018-11-23
 *      Author: NANXIAOFENG
 */

#ifndef _HAL_SPI_H_
#define _HAL_SPI_H_

#include <stdio.h>
#include <string.h>
#include "stddefs.h"
#include "sysconfig.h"

#define SPI_DEFINE_TEST 0
#define PARNTER_SLAVE_FLAG_INIT 0xab

#define SPI3_WR_REG_CNT	50
#define SPI_ALIGN_4(x)	((x+3)&(~3))

/**********************************************************************************************************
*The SPI cmd format define at "SPI_HOST_verification_document.doc."
*Name			Commands		Description 							Usage
*read status		0x05			读取slave状态					0x05+dummy+[32bits status register]
*read data		0x0b			读取slave数据					0x0b+dummy+[data which length depends on DMA length configed by LMAC]
*write data 		0x51			给slave写数据/下载ICCM	0x51+dummy+data which length depends on HOST
*write DCCM 	0x56			下载DCCM						0x56+dummy+data which length depends on HOST
*ctrl signal		0xaa			HMAC发送控制				0xaa+dummy+0x0+checksum: reset CPU
																	0xaa+dummy+0x1+checksum: reset CHIP
																	0xaa+dummy+0x2+checksum: shutdown WLAN
*read Reg		0x5b			读取寄存器的值			0x5b+dummy+[32bits register addr]
*write Reg		0x5a			写寄存器						0x5a+dummy+[32bits register addr]
**********************************************************************************************************/
#define SPI_READ_STATUS         0x05
#define SPI_READ_DATA           0x0b
#define SPI_WRITE_DATA          0x51
#define SPI_WRITE_DCCM          0x56
#define SPI_CTRL_SIGNAL         0xaa
#define SPI_READ_REG            0x5b
#define SPI_WRITE_REG           0x5a



#define ATCSPI200_GET_FIELD(var, reg, field)		GET_FIELD(var, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET)
//#define ATCSPI200_DEFAULT(reg, field)				PREPARE_FIELD(ATCSPI200_##reg##_##field##_##DEFAULT, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET )
#define ATCSPI200_PREPARE(reg, field, value)		PREPARE_FIELD(value, ATCSPI200_##reg##_##field##_##MASK, ATCSPI200_##reg##_##field##_##OFFSET )



void HAL_SPI_Init_Master(void);
uint8 HAL_SPI_write_dma(uint8 dmamode, uint8 *outdata,uint32 outlen);

//void HAL_SPI_WriteBytes(uint8* pWriteData,uint16 Len);
void HAL_SPI_WriteReadBytes(uint8* pWriteData,uint16 WriteLen,uint8 * pReadData,uint16 ReadLen);
void HAL_SPI_WriteBytesEx(uint8 *pdata,int len);
void HAL_SPI_WriteBytesEx2(uint8* pWriteData,uint16 Len);

#endif /* _HAL_SPI_H_ */
