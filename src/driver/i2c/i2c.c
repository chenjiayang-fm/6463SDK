/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

/*
 * i2c.c
 *
 *  Created on: 2019-9-24
 *      Author: NANXIAOFENG
 */
#include "hal.h"
#include "os_api.h"
#include "i2c.h"
#include "gpio.h"
#include "dmad.h"


#define  I2C_DMA_DEMO  0   //SET 1  HAL_I2C_Master_Mem_Read    I2C use DMA write 4 bytes data(reg addr).

#define I2C_NEED_STOP_BEFORE_RECEIVE	1
#define APP_PRINT DBG_Printf

#define I2C_BASE		I2C_BASE_ADDRESS
//#define IRQ_I2C_VECTOR	IRQ_I2C

#define DEVICE_ADDR_7bit    0X0A
#define EEPROM_ADDR_7bit    0x51
#define READ_DEVICE			I2C_CMD(DEVICE_ADDR_7bit, I2C_RD)
#define WRITE_DEVICE		I2C_CMD(DEVICE_ADDR_7bit, I2C_WR)
#define DEVICE_ADDR_10bit	0x1a7

#define I2C_PAGE_SIZE   0x4
#define I2C_Test1_CNT   0x1
#define I2C_Test2_CNT   0x1
#define I2C_Test3_CNT   0x1

#define MAX_WAIT_CNT	100000

#define I2CCLK_FAST		400000
#define I2CCLK_LOW		100000
#if 0
#define I2CCLK			20000000//41600000
#else
#define I2CCLK			40000000//41600000
#endif

// ======================================================
// atciic100 register definition
// ======================================================
#define ATCIIC100_IDREV_ID_MASK	(BIT_MASK(31, 16))
#define ATCIIC100_IDREV_ID_OFFSET	(16)
#define ATCIIC100_IDREV_ID_DEFAULT	(0x0202)
#define ATCIIC100_IDREV_REVMAJOR_MASK	(BIT_MASK(15, 4))
#define ATCIIC100_IDREV_REVMAJOR_OFFSET	(4)
#define ATCIIC100_IDREV_REVMAJOR_DEFAULT	(0x100)
#define ATCIIC100_IDREV_REVMINOR_MASK	(BIT_MASK(3, 0))
#define ATCIIC100_IDREV_REVMINOR_OFFSET	(0)
#define ATCIIC100_IDREV_REVMINOR_DEFAULT	(0x0)
#define ATCIIC100_IDREV_DEFAULT ( \
		ATCIIC100_DEFAULT(IDREV, ID) |\
		ATCIIC100_DEFAULT(IDREV, REVMAJOR) |\
		ATCIIC100_DEFAULT(IDREV, REVMINOR))

#define ATCIIC100_CFG_FIFODEPTH_MASK	(BIT_MASK(1, 0))
#define ATCIIC100_CFG_FIFODEPTH_OFFSET	(0)
#define ATCIIC100_CFG_FIFODEPTH_DEFAULT	(0)
#define ATCIIC100_CFG_DEFAULT ( \
		ATCIIC100_DEFAULT(CFG, FIFODEPTH))

#define ATCIIC100_INTEN_INTENCMPL_MASK	(BIT_MASK(9, 9))
#define ATCIIC100_INTEN_INTENCMPL_OFFSET	(9)
#define ATCIIC100_INTEN_INTENCMPL_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENBYTERECV_MASK	(BIT_MASK(8, 8))
#define ATCIIC100_INTEN_INTENBYTERECV_OFFSET	(8)
#define ATCIIC100_INTEN_INTENBYTERECV_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENBYTETRANS_MASK	(BIT_MASK(7, 7))
#define ATCIIC100_INTEN_INTENBYTETRANS_OFFSET	(7)
#define ATCIIC100_INTEN_INTENBYTETRANS_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENSTART_MASK	(BIT_MASK(6, 6))
#define ATCIIC100_INTEN_INTENSTART_OFFSET	(6)
#define ATCIIC100_INTEN_INTENSTART_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENSTOP_MASK	(BIT_MASK(5, 5))
#define ATCIIC100_INTEN_INTENSTOP_OFFSET	(5)
#define ATCIIC100_INTEN_INTENSTOP_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENARBLOSE_MASK	(BIT_MASK(4, 4))
#define ATCIIC100_INTEN_INTENARBLOSE_OFFSET	(4)
#define ATCIIC100_INTEN_INTENARBLOSE_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENADDR_MASK	(BIT_MASK(3, 3))
#define ATCIIC100_INTEN_INTENADDR_OFFSET	(3)
#define ATCIIC100_INTEN_INTENADDR_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENHALF_MASK	(BIT_MASK(2, 2))
#define ATCIIC100_INTEN_INTENHALF_OFFSET	(2)
#define ATCIIC100_INTEN_INTENHALF_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENFULL_MASK	(BIT_MASK(1, 1))
#define ATCIIC100_INTEN_INTENFULL_OFFSET	(1)
#define ATCIIC100_INTEN_INTENFULL_DEFAULT	(0)
#define ATCIIC100_INTEN_INTENEMPTY_MASK	(BIT_MASK(0, 0))
#define ATCIIC100_INTEN_INTENEMPTY_OFFSET	(0)
#define ATCIIC100_INTEN_INTENEMPTY_DEFAULT	(0)
#define ATCIIC100_INTEN_DEFAULT ( \
		ATCIIC100_DEFAULT(INTEN, INTENCMPL) |\
		ATCIIC100_DEFAULT(INTEN, INTENBYTERECV) |\
		ATCIIC100_DEFAULT(INTEN, INTENSTART) |\
		ATCIIC100_DEFAULT(INTEN, INTENSTOP) |\
		ATCIIC100_DEFAULT(INTEN, INTENARBLOSE) |\
		ATCIIC100_DEFAULT(INTEN, INTENADDR) |\
		ATCIIC100_DEFAULT(INTEN, INTENHALF) |\
		ATCIIC100_DEFAULT(INTEN, INTENFULL) |\
		ATCIIC100_DEFAULT(INTEN, INTENEMPTY))

#define ATCIIC100_IBST_LINESDA_MASK	(BIT_MASK(14, 14))
#define ATCIIC100_IBST_LINESDA_OFFSET	(14)
#define ATCIIC100_IBST_LINESDA_DEFAULT	(1)
#define ATCIIC100_IBST_LINESCL_MASK	(BIT_MASK(13, 13))
#define ATCIIC100_IBST_LINESCL_OFFSET	(13)
#define ATCIIC100_IBST_LINESCL_DEFAULT	(1)
#define ATCIIC100_IBST_GENCALL_MASK	(BIT_MASK(12, 12))
#define ATCIIC100_IBST_GENCALL_OFFSET	(12)
#define ATCIIC100_IBST_GENCALL_DEFAULT	(0)
#define ATCIIC100_IBST_BUSBUSY_MASK	(BIT_MASK(11, 11))
#define ATCIIC100_IBST_BUSBUSY_OFFSET	(11)
#define ATCIIC100_IBST_BUSBUSY_DEFAULT	(0)
#define ATCIIC100_IBST_ACK_MASK	(BIT_MASK(10, 10))
#define ATCIIC100_IBST_ACK_OFFSET	(10)
#define ATCIIC100_IBST_ACK_DEFAULT	(0)
#define ATCIIC100_IBST_INTCMPL_MASK	(BIT_MASK(9, 9))
#define ATCIIC100_IBST_INTCMPL_OFFSET	(9)
#define ATCIIC100_IBST_INTCMPL_DEFAULT	(0)
#define ATCIIC100_IBST_INTBYTERECV_MASK	(BIT_MASK(8, 8))
#define ATCIIC100_IBST_INTBYTERECV_OFFSET	(8)
#define ATCIIC100_IBST_INTBYTERECV_DEFAULT	(0)
#define ATCIIC100_IBST_INTBYTETRANS_MASK	(BIT_MASK(7, 7))
#define ATCIIC100_IBST_INTBYTETRANS_OFFSET	(7)
#define ATCIIC100_IBST_INTBYTETRANS_DEFAULT	(0)
#define ATCIIC100_IBST_INTSTART_MASK	(BIT_MASK(6, 6))
#define ATCIIC100_IBST_INTSTART_OFFSET	(6)
#define ATCIIC100_IBST_INTSTART_DEFAULT	(0)
#define ATCIIC100_IBST_INTSTOP_MASK	(BIT_MASK(5, 5))
#define ATCIIC100_IBST_INTSTOP_OFFSET	(5)
#define ATCIIC100_IBST_INTSTOP_DEFAULT	(0)
#define ATCIIC100_IBST_INTARBLOSE_MASK	(BIT_MASK(4, 4))
#define ATCIIC100_IBST_INTARBLOSE_OFFSET	(4)
#define ATCIIC100_IBST_INTARBLOSE_DEFAULT	(0)
#define ATCIIC100_IBST_INTADDR_MASK	(BIT_MASK(3, 3))
#define ATCIIC100_IBST_INTADDR_OFFSET	(3)
#define ATCIIC100_IBST_INTADDR_DEFAULT	(0)
#define ATCIIC100_IBST_INTHALF_MASK	(BIT_MASK(2, 2))
#define ATCIIC100_IBST_INTHALF_OFFSET	(2)
#define ATCIIC100_IBST_INTHALF_DEFAULT	(0)
#define ATCIIC100_IBST_INTFULL_MASK	(BIT_MASK(1, 1))
#define ATCIIC100_IBST_INTFULL_OFFSET	(1)
#define ATCIIC100_IBST_INTFULL_DEFAULT	(0)
#define ATCIIC100_IBST_INTEMPTY_MASK	(BIT_MASK(0, 0))
#define ATCIIC100_IBST_INTEMPTY_OFFSET	(0)
#define ATCIIC100_IBST_INTEMPTY_DEFAULT	(1)
#define ATCIIC100_IBST_DEFAULT ( \
		ATCIIC100_DEFAULT(IBST, LINESDA) |\
		ATCIIC100_DEFAULT(IBST, LINESCL) |\
		ATCIIC100_DEFAULT(IBST, GENCALL) |\
		ATCIIC100_DEFAULT(IBST, BUSBUSY) |\
		ATCIIC100_DEFAULT(IBST, ACK) |\
		ATCIIC100_DEFAULT(IBST, INTCMPL) |\
		ATCIIC100_DEFAULT(IBST, INTBYTERECV) |\
		ATCIIC100_DEFAULT(IBST, INTSTART) |\
		ATCIIC100_DEFAULT(IBST, INTSTOP) |\
		ATCIIC100_DEFAULT(IBST, INTARBLOSE) |\
		ATCIIC100_DEFAULT(IBST, INTADDR) |\
		ATCIIC100_DEFAULT(IBST, INTHALF) |\
		ATCIIC100_DEFAULT(IBST, INTFULL) |\
		ATCIIC100_DEFAULT(IBST, INTEMPTY))


#define ATCIIC100_ADDR_SLVADDR_MASK	(BIT_MASK(9, 0))
#define ATCIIC100_ADDR_SLVADDR_OFFSET	(0)
#define ATCIIC100_ADDR_SLVADDR_DEFAULT	(0)
#define ATCIIC100_ADDR_DEFAULT ( \
		ATCIIC100_DEFAULT(ADDR, SLVADDR))

#define ATCIIC100_DATA_DATA_MASK	(BIT_MASK(7, 0))
#define ATCIIC100_DATA_DATA_OFFSET	(0)
#define ATCIIC100_DATA_DATA_DEFAULT	(0)
#define ATCIIC100_DATA_DEFAULT ( \
		ATCIIC100_DEFAULT(DATA, DATA))

#define ATCIIC100_CTL_PHASE_S_MASK	(BIT_MASK(12, 12))
#define ATCIIC100_CTL_PHASE_S_OFFSET	(12)
#define ATCIIC100_CTL_PHASE_S_DEFAULT	(1)
#define ATCIIC100_CTL_PHASE_ADDR_MASK	(BIT_MASK(11, 11))
#define ATCIIC100_CTL_PHASE_ADDR_OFFSET	(11)
#define ATCIIC100_CTL_PHASE_ADDR_DEFAULT	(1)
#define ATCIIC100_CTL_PHASE_DATA_MASK	(BIT_MASK(10, 10))
#define ATCIIC100_CTL_PHASE_DATA_OFFSET	(10)
#define ATCIIC100_CTL_PHASE_DATA_DEFAULT	(1)
#define ATCIIC100_CTL_PHASE_P_MASK	(BIT_MASK(9, 9))
#define ATCIIC100_CTL_PHASE_P_OFFSET	(9)
#define ATCIIC100_CTL_PHASE_P_DEFAULT	(1)
#define ATCIIC100_CTL_RDWT_MASK	(BIT_MASK(8, 8))
#define ATCIIC100_CTL_RDWT_OFFSET	(8)
#define ATCIIC100_CTL_RDWT_DEFAULT	(0)
#define ATCIIC100_CTL_DATACNT_MASK	(BIT_MASK(7, 0))
#define ATCIIC100_CTL_DATACNT_OFFSET	(0)
#define ATCIIC100_CTL_DATACNT_DEFAULT	(0)
#define ATCIIC100_CTL_DEFAULT ( \	ATCIIC100_DEFAULT(CTL, PHASE_S) |\
		ATCIIC100_DEFAULT(CTL, PHASE_ADDR) |\
		ATCIIC100_DEFAULT(CTL, PHASE_DATA) |\
		ATCIIC100_DEFAULT(CTL, PHASE_P) |\
		ATCIIC100_DEFAULT(CTL, RDWT) |\
		ATCIIC100_DEFAULT(CTL, DATACNT))

#define ATCIIC100_CMD_CMD_MASK	(BIT_MASK(2, 0))
#define ATCIIC100_CMD_CMD_OFFSET	(0)
#define ATCIIC100_CMD_CMD_DEFAULT	(0)
#define ATCIIC100_CMD_DEFAULT ( \
		ATCIIC100_DEFAULT(CMD, CMD))

#define ATCIIC100_SETUP_SUDAT_MASK	(BIT_MASK(28, 24))
#define ATCIIC100_SETUP_SUDAT_OFFSET	(24)
#define ATCIIC100_SETUP_SUDAT_DEFAULT	(5)
#define ATCIIC100_SETUP_TSP_MASK	(BIT_MASK(23, 21))
#define ATCIIC100_SETUP_TSP_OFFSET	(21)
#define ATCIIC100_SETUP_TSP_DEFAULT	(1)
#define ATCIIC100_SETUP_THDDAT_MASK	(BIT_MASK(20, 16))
#define ATCIIC100_SETUP_THDDAT_OFFSET	(16)
#define ATCIIC100_SETUP_THDDAT_DEFAULT	(5)
#define ATCIIC100_SETUP_TSCLRATIO_MASK	(BIT_MASK(13, 13))
#define ATCIIC100_SETUP_TSCLRATIO_OFFSET	(13)
#define ATCIIC100_SETUP_TSCLRATIO_DEFAULT	(1)
#define ATCIIC100_SETUP_TSCLHI_MASK	(BIT_MASK(12, 4))
#define ATCIIC100_SETUP_TSCLHI_OFFSET	(4)
#define ATCIIC100_SETUP_TSCLHI_DEFAULT	(10)
#define ATCIIC100_SETUP_DMAEN_MASK	(BIT_MASK(3, 3))
#define ATCIIC100_SETUP_DMAEN_OFFSET	(3)
#define ATCIIC100_SETUP_DMAEN_DEFAULT	(0)
#define ATCIIC100_SETUP_MASTER_MASK	(BIT_MASK(2, 2))
#define ATCIIC100_SETUP_MASTER_OFFSET	(2)
#define ATCIIC100_SETUP_MASTER_DEFAULT	(0)
#define ATCIIC100_SETUP_ADDRESSING_MASK	(BIT_MASK(1, 1))
#define ATCIIC100_SETUP_ADDRESSING_OFFSET	(1)
#define ATCIIC100_SETUP_ADDRESSING_DEFAULT	(0)
#define ATCIIC100_SETUP_IICEN_MASK	(BIT_MASK(0, 0))
#define ATCIIC100_SETUP_IICEN_OFFSET	(0)
#define ATCIIC100_SETUP_IICEN_DEFAULT	(0)
#define ATCIIC100_SETUP_DEFAULT ( \
		ATCIIC100_DEFAULT(SETUP, TSP) |\
		ATCIIC100_DEFAULT(SETUP, THDDAT) |\
		ATCIIC100_DEFAULT(SETUP, TSCLRATIO) |\
		ATCIIC100_DEFAULT(SETUP, TSCLHI) |\
		ATCIIC100_DEFAULT(SETUP, DMAEN) |\
		ATCIIC100_DEFAULT(SETUP, MASTER) |\
		ATCIIC100_DEFAULT(SETUP, ADDRESSING) |\
		ATCIIC100_DEFAULT(SETUP, IICEN))


// other macros
#define I2C_RD				(0x1)	// read
#define I2C_WR				(0x0)	// write
#define I2C_CMD(addr, rw)		( ((addr)<<0x1) | (rw) )
#define I2C_ACK				(0x0)	// ACK
#define I2C_NACK			(0x1)	// NACK
#define I2C_GC_ADDR			(0x0)	// general call address

#define	ATCIIC100_IIC_RST	0x5
#define	ATCIIC100_FIFO_CLR	0x4
#define	ATCIIC100_DO_NACK	0x3
#define	ATCIIC100_DO_ACK	0x2
#define	ATCIIC100_TRANS		0x1

#define I2C_BUS_BUSY		    0x1
#define I2C_BUS_NOT_BUSY		0x0

// ======================================================
// atciic100 access macro
// ======================================================
#define ATCIIC100_SET_FIELD(var, reg, field, value)	SET_FIELD(var, ATCIIC100_##reg##_##field##_##MASK, ATCIIC100_##reg##_##field##_##OFFSET, value)
#define ATCIIC100_GET_FIELD(var, reg, field)		GET_FIELD(var, ATCIIC100_##reg##_##field##_##MASK, ATCIIC100_##reg##_##field##_##OFFSET)

#define ATCIIC100_EXTRACT(reg, field, value)		EXTRACT_FIELD(value, ATCIIC100_##reg##_##field##_##MASK, ATCIIC100_##reg##_##field##_##OFFSET )
#define ATCIIC100_PREPARE(reg, field, value)		PREPARE_FIELD(value, ATCIIC100_##reg##_##field##_##MASK, ATCIIC100_##reg##_##field##_##OFFSET )

#define ATCIIC100_DEFAULT(reg, field)				PREPARE_FIELD(ATCIIC100_##reg##_##field##_##DEFAULT, ATCIIC100_##reg##_##field##_##MASK, ATCIIC100_##reg##_##field##_##OFFSET )

#define I2C_STRAT_MODE_EN  1
#define I2C_STRAT_MODE_DIS 0

#define I2C_STOP_MODE_EN  1
#define I2C_STOP_MODE_DIS 0

#define I2C_GENERALCALL_EN 1
#define I2C_GENERALCALL_DIS 0


PRIVATE atciic100_reg_p i2c_dev = (atciic100_reg_p)I2C_BASE;


typedef struct{
	I2C_InitTypeDef InitStruct_Tmp;
	hal_mutex_t mutex_wr;
	u32 timeout_value;//ms
}I2C_Bak_Info_S;

static bool i2c_init_done = false;
static I2C_Bak_Info_S I2C_Tmp_Info;


void i2c_isr()
{
	UINT32 int_status = 0;
	int_status = i2c_dev->ibst;
	i2c_dev->ibst = int_status;
	return;
}

extern void lmac_Wait(uint32 delay_in_us);
extern bool OS_Time_After(u32 tick/*ms*/);
//==========================================================================
// Initializes the I2C Master block.
//
// \param ui32Base is the base address of the I2C Master module.
// \param ui32I2CClk is the rate of the clock supplied to the I2C module.
// \param bFast set up for fast data transfers.
//
// This function initializes operation of the I2C Master block by configuring
// the bus speed for the master and enabling the I2C Master block.
//
// If the parameter \e bFast is \b true, then the master block is set up to
// transfer data at 400 Kbps; otherwise, it is set up to transfer data at
// 100 Kbps.  If Fast Mode Plus (1 Mbps) is desired, software should manually
// write the I2CMTPR after calling this function.
//
// The peripheral clock is the same as the AHB clock.
//
// \return None.
//==========================================================================
void I2CMasterInitExpClk(UINT32 ui32I2CClk,  bool bFast)
{
	UINT32 TSCLHI_val;

	if(bFast)
		TSCLHI_val = (ui32I2CClk/I2CCLK_FAST-12)/3;
	else
		TSCLHI_val = (ui32I2CClk/I2CCLK_LOW-12)/3;

	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, SUDAT, 5);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSP, 2);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, THDDAT, 5);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSCLRATIO, 1);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSCLHI, TSCLHI_val);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, MASTER, 1);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, ADDRESSING, 0);
	return;
}

//==========================================================================
// Initializes the I2C Slave block.
//
// \param ui32Base is the base address of the I2C Slave module.
// \param ui16SlaveAddr is slave address
// \param b7BitMode chooses 7-bit mode(ture) or 10-bit mode(false)
//
// This function initializes operation of the I2C Slave block by configuring
// the slave address and enabling the I2C Slave block.
//
// \return None.
//==========================================================================
void I2CSlaveInit(UINT32 ui32Base, UINT16 ui16SlaveAddr, bool b7BitMode)
{
	atciic100_reg_p i2c_dev = (atciic100_reg_p)ui32Base;
	I2CSlaveEnable(ui32Base);

	if(b7BitMode)
		ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, ADDRESSING, 0);
	else
		ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, ADDRESSING, 1);

	i2c_dev->addr = ui16SlaveAddr;
	return;
}

//==========================================================================
//! Sets the I2C slave address.
//!
//! \param ui32Base is the base address of the I2C Slave module.
// \param ui16SlaveAddr is slave address
// \param b7BitMode chooses 7-bit mode(ture) or 10-bit mode(false)
//
//! This function writes the specified slave address.
//!
//! \return None.
//==========================================================================
void I2CSlaveAddressSet(UINT16 ui16SlaveAddr,  bool b7BitMode)
{
	if(b7BitMode)
		ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, ADDRESSING, 0);
	else
		ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, ADDRESSING, 1);

	i2c_dev->addr = ui16SlaveAddr;
	return;
}

//==========================================================================
//! Enables the I2C Master block.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function enables operation of the I2C Master block.
//!
//! \return None.
//==========================================================================
void I2CMasterEnable()
{
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, MASTER, 1);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, IICEN, 1);
	return;
}
//==========================================================================
//! Enables the I2C Slave block.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! This fucntion enables operation of the I2C Slave block.
//!
//! \return None.
//==========================================================================
void I2CSlaveEnable(UINT32 ui32Base)
{
	atciic100_reg_p i2c_dev = (atciic100_reg_p)ui32Base;
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, MASTER, 0);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, IICEN, 1);
	return;
}
//==========================================================================
//! Disables the I2C master block.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function disables operation of the I2C master block.
//!
//! \return None.
//==========================================================================
void I2CMasterDisable(UINT32 ui32Base)
{
	atciic100_reg_p i2c_dev = (atciic100_reg_p)ui32Base;
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, IICEN, 0);
	return;
}
//==========================================================================
//! Disables the I2C slave block.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! This function disables operation of the I2C slave block.
//!
//! \return None.
//==========================================================================
void I2CSlaveDisable(UINT32 ui32Base)
{
	atciic100_reg_p i2c_dev = (atciic100_reg_p)ui32Base;
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, IICEN, 0);
	return;
}
//==========================================================================
//! Registers an interrupt handler for the I2C module.
//!
//! \param pfnHandler is a pointer to the function to be called when the
//! I2C interrupt occurs.
//!
//! This function sets the handler to be called when an I2C interrupt occurs.
//! This function enables the global interrupt in the interrupt controller;
//! specific I2C interrupts must be enabled via I2CMasterIntEnable() and
//! I2CSlaveIntEnable().  If necessary, it is the interrupt handler's
//! responsibility to clear the interrupt source via I2CMasterIntClear() and
//! I2CSlaveIntClear().
//!
//! \return None.
//==========================================================================
void I2CIntRegister(void(*pfnHandler)(void))
{
	//register_isr(IRQ_I2C_VECTOR, (isr_t)pfnHandler, (void*)0);
	//IRQ_RegisterHandler(IRQ_I2C_VECTOR, pfnHandler);
}
//==========================================================================
//! Unregisters an interrupt handler for the I2C module.
//!
//! This function clears the handler to be called when an I2C interrupt
//! occurs.  This function also masks off the interrupt in the interrupt r
//! controller so that the interrupt handler no longer is called.
//!
//! \return None.
//==========================================================================
void I2CIntUnregister(void)
{

}
//==========================================================================
//! Enables the I2C Master interrupt.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function enables the I2C Master interrupt source.
//!
//! \return None.
//==========================================================================
void I2CMasterIntEnable(void)
{

}
//==========================================================================
//! Enables individual I2C Master interrupt sources.
//!
//! \param ui32Base is the base address of the I2C Master module.
//! \param ui32IntFlags is the bit mask of the interrupt sources to be enabled.
//!
//! This function enables the indicated I2C Master interrupt sources.  Only the
//! sources that are enabled can be reflected to the processor interrupt;
//! disabled sources have no effect on the processor.
//!
//! The \e ui32IntFlags parameter is the logical OR of any of the following:
//!
//! - \b (1<<9) - Completion interrupt
//! - \b (1<<8) - Byte Receive interrupt
//! - \b (1<<7) - Byte Transmit interrupt
//! - \b (1<<6) - START Condition Interrupt
//! - \b (1<<5) - STOP Condition Interrupt
//! - \b (1<<4) - Arbitration Lose Interrupt
//! - \b (1<<3) - Address Hit Interrupt
//! - \b (1<<2) - FIFO Half Interrupt
//! - \b (1<<1) - FIFO Full Interrupt
//! - \b (1)    - FIFO Empty Interrupt
//!
//! \return None.
//==========================================================================
void I2CMasterIntEnableEx(UINT32 ui32IntFlags)
{
	i2c_dev->inten |= ui32IntFlags;
}
//==========================================================================
//! Enables the I2C Slave interrupt.
//!
//! This function enables the I2C Slave interrupt source.
//!
//! \return None.
//==========================================================================
void I2CSlaveIntEnable(void)
{

}
//==========================================================================
//! Enables individual I2C Slave interrupt sources.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//! \param ui32IntFlags is the bit mask of the interrupt sources to be enabled.
//!
//! This function enables the indicated I2C Slave interrupt sources.  Only the
//! sources that are enabled can be reflected to the processor interrupt;
//! disabled sources have no effect on the processor.
//!
//! The \e ui32IntFlags parameter is the logical OR of any of the following:
//!
//! - \b (1<<9) - Completion interrupt
//! - \b (1<<8) - Byte Receive interrupt
//! - \b (1<<7) - Byte Transmit interrupt
//! - \b (1<<6) - START Condition Interrupt
//! - \b (1<<5) - STOP Condition Interrupt
//! - \b (1<<4) - Arbitration Lose Interrupt
//! - \b (1<<3) - Address Hit Interrupt
//! - \b (1<<2) - FIFO Half Interrupt
//! - \b (1<<1) - FIFO Full Interrupt
//! - \b (1)    - FIFO Empty Interrupt
//!
//! \return None.
//==========================================================================
void I2CSlaveIntEnableEx(UINT32 ui32IntFlags)
{
	i2c_dev->inten |= ui32IntFlags;
}
//==========================================================================
//! Disables the I2C Master interrupt.
//!
//! This function disables the I2C Master interrupt source.
//!
//! \return None.
//==========================================================================
void I2CMasterIntDisable(void)
{

}
//==========================================================================
//! Disables individual I2C Master interrupt sources.
//!
//! \param ui32Base is the base address of the I2C Master module.
//! \param ui32IntFlags is the bit mask of the interrupt sources to be
//!        disabled.
//!
//! This function disables the indicated I2C Master interrupt sources.  Only
//! the sources that are enabled can be reflected to the processor interrupt;
//! disabled sources have no effect on the processor.
//!
//! The \e ui32IntFlags parameter has the same definition as the
//! \e ui32IntFlags parameter to I2CMasterIntEnableEx().
//!
//! \return None.
//==========================================================================
void I2CMasterIntDisableEx(UINT32 ui32IntFlags)
{
	i2c_dev->inten &= (~ui32IntFlags);
}
//==========================================================================
//! Disables the I2C Slave interrupt.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! This function disables the I2C Slave interrupt source.
//!
//! \return None.
//==========================================================================
void I2CSlaveIntDisable(void)
{

}
//==========================================================================
//! Disables individual I2C Slave interrupt sources.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//! \param ui32IntFlags is the bit mask of the interrupt sources to be
//!        disabled.
//!
//! This function disables the indicated I2C Slave interrupt sources.  Only
//! the sources that are enabled can be reflected to the processor interrupt;
//! disabled sources have no effect on the processor.
//!
//! The \e ui32IntFlags parameter has the same definition as the
//! \e ui32IntFlags parameter to I2CSlaveIntEnableEx().
//!
//! \return None.
//==========================================================================
void I2CSlaveIntDisableEx(UINT32 ui32IntFlags)
{
	i2c_dev->inten &= (~ui32IntFlags);
}

//==========================================================================
//! Gets the current I2C Master interrupt status.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function returns the interrupt status for the I2C Master module.
//! Either the raw interrupt status or the status of interrupts that are
//! allowed to reflect to the processor can be returned.
//!
//! \return Returns the current interrupt status, enumerated as a bit field of
//! values described in I2CMasterIntEnableEx().
//==========================================================================
UINT32 I2CMasterIntStatusEx()
{
	return i2c_dev->ibst & BIT_MASK(9,0);
}
//==========================================================================
//! Gets the current I2C Master interrupt status.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function returns the interrupt status for the I2C Master module.
//! Either the raw interrupt status or the status of interrupts that are
//! allowed to reflect to the processor can be returned.
//!
//! \return The current interrupt status, returned as \b true if active
//! or \b false if not active.
//==========================================================================
bool I2CMasterIntStatus()
{
	return (i2c_dev->ibst & BIT_MASK(9,0) ? 1 : 0);
}

//==========================================================================
//! Gets the current I2C Slave interrupt status.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! This function returns the interrupt status for the I2C Slave module.
//! Either the raw interrupt status or the status of interrupts that are
//! allowed to reflect to the processor can be returned.
//!
//! \return The current interrupt status, returned as \b true if active
//! or \b false if not active.
//==========================================================================
bool I2CSlaveIntStatus()
{
	return (i2c_dev->ibst & BIT_MASK(9,0) ? 1 : 0);
}
//==========================================================================
//! Gets the current I2C Slave interrupt status.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! This function returns the interrupt status for the I2C Slave module.
//! Either the raw interrupt status or the status of interrupts that are
//! allowed to reflect to the processor can be returned.
//!
//! \return Returns the current interrupt status, enumerated as a bit field of
//! values described in I2CSlaveIntEnableEx().
//==========================================================================
UINT32 I2CSlaveIntStatusEx()
{
	return i2c_dev->ibst & BIT_MASK(9,0);
}
//==========================================================================
//! Clears I2C Master interrupt sources.
//!
//! The I2C Master interrupt source is cleared, so that it no longer
//! asserts.  This function must be called in the interrupt handler to keep the
//! interrupt from being triggered again immediately upon exit.
//!
//! \note it is recommended that the interrupt source be cleared early in
//! the interrupt handler (as opposed to the very last action) to avoid
//! returning from the interrupt handler before the interrupt source is
//! actually cleared.
//!
//! \return None.
//==========================================================================
void I2CMasterIntClear(void)
{

}
//==========================================================================
//! Clears I2C Master interrupt sources
//!
//! \param ui32Base is the base address of the I2C Master module
//! \param ui32IntFlags is a bit mask of the interrupt sources to be cleared
//!
//! This function must be called in the interrupt handler to keep the
//! interrput from being triggered again immediately upon exit.
//==========================================================================
void I2CMasterIntClearEx(UINT32 ui32IntFlags)
{
	i2c_dev->ibst |= ui32IntFlags;
}
//==========================================================================
//! Clears I2C Slave interrupt sources.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! The I2C Slave interrupt source is cleared, so that it no longer
//! asserts.  This function must be called in the interrupt handler to keep the
//! interrupt from being triggered again immediately upon exit.
//!
//! \note it is recommended that the interrupt source be cleared early in
//! the interrupt handler (as opposed to the very last action) to avoid
//! returning from the interrupt handler before the interrupt source is
//! actually cleared.
//!
//! \return None.
//==========================================================================
void I2CSlaveIntClear(void)
{

}
//==========================================================================
//! Clears I2C Slave interrupt sources
//!
//! \param ui32Base is the base address of the I2C Master module
//! \param ui32IntFlags is a bit mask of the interrupt sources to be cleared
//!
//! This function must be called in the interrupt handler to keep the
//! interrput from being triggered again immediately upon exit.
//==========================================================================
void I2CSlaveIntClearEx(UINT32 ui32IntFlags)
{
	i2c_dev->ibst |= ui32IntFlags;
}
//==========================================================================
//! Reads the state of the SDA and SCL pins.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function returns the state of the I2C bus by providing the real time
//! values of the SDA and SCL pins.
//!
//!
//! \return Returns the state of the bus with SDA in bit position 1 and SCL in
//! bit position 0.
//==========================================================================
UINT32 I2CMasterLineStateGet()
{
	return (ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, LINESDA)<<1) |
			ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, LINESCL) ;
}
//==========================================================================
//! Indicates whether or not the I2C bus is busy.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function returns an indication of whether or not the I2C bus is busy.
//! This function can be used in a multi-master environment to determine if
//! another master is currently using the bus.
//!
//! \return Returns \b true if the I2C bus is busy; otherwise, returns
//! \b false.
//==========================================================================
bool I2CMasterBusBusy()
{
	return ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, BUSBUSY);
}

//==========================================================================
//	Command the action of the I2C Master module.
//! The \e ui8Cmd parameter can be one of the following
//! values:
//! 0x0:no action
//! 0x1:issue a data transaction
//! 0x2:respond with an ACK to the received byte
//! 0x3:respond with a NACK to the received byte
//! 0x4:clear the FIFO
//! 0x5:reset the I2C controller(abort current transaction;clear the
//!		Status Register and clear the FIFO)
//==========================================================================
void I2CMasterControl(UINT32 ui32Cmd)
{
	i2c_dev->cmd = ui32Cmd;
}

//==========================================================================
//! Gets the error status of the I2C Master module.
//! \return Returns the error status
//! 0:no error
//! 1:ArbLose
//==========================================================================
UINT32 I2CMasterErr()
{
	if(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTARBLOSE))
		return 0x1;
	return 0;
}
//==========================================================================
//! Transmits a byte from the I2C Master.
//!
//! \param ui32Base is the base address of the I2C Master module.
//! \param ui8Data data to be transmitted from the I2C Master.
//!
//! This function places the supplied data into I2C Master Data Register.
//!
//! \return None.
//==========================================================================
void I2CMasterDataPut(UINT8 ui8Data)
{
	i2c_dev->data = ui8Data;
}

//==========================================================================
//! Receives a byte that has been sent to the I2C Master.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function reads a byte of data from the I2C Master Data Register.
//!
//! \return Returns the byte received from by the I2C Master, cast as an
//! uint32_t.
//==========================================================================
UINT32 I2CMasterDataGet()
{
	return i2c_dev->data;
}
//==========================================================================
//! Sets the Master clock timeout value.
//!
//! \param ui32Base is the base address of the I2C Master module.
//! \param ui32Value is the number of I2C clocks before the timeout is
//!        asserted.
//!
//! This function enables and configures the clock low timeout feature in the
//! I2C peripheral.  This feature is implemented as a 12-bit counter, with the
//! upper 8-bits being programmable.  For example, to program a timeout of 20ms
//! with a 100kHz SCL frequency, \e ui32Value would be 0x7d.
//!
//!
//! \return None.
//==========================================================================
void I2CMasterTimeoutSet(UINT32 ui32Value)
{

}

//==========================================================================
//! Writes the ACK value.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//! \param bACK chooses whether to ACK (true) or NACK (false) the transfer.
//!
//! This function puts the desired ACK value on SDA during the ACK cycle.
//!
//! \return None.
//==========================================================================
void I2CSlaveACKValueSet(bool bACK)
{
	if(bACK)
		ATCIIC100_SET_FIELD(i2c_dev->cmd, CMD, CMD, 0x2);
	else
		ATCIIC100_SET_FIELD(i2c_dev->cmd, CMD, CMD, 0x3);
}
//==========================================================================
//! Gets the I2C Slave module status
//==========================================================================
UINT32 I2CSlaveStatus()
{
	return i2c_dev->ibst & BIT_MASK(14,0);
}
//==========================================================================
//! Transmits a byte from the I2C Slave.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//! \param ui8Data is the data to be transmitted from the I2C Slave
//!
//! This function places the supplied data into I2C Slave Data Register.
//!
//! \return None.
//==========================================================================
void I2CSlaveDataPut(UINT8 ui8Data)
{
	i2c_dev->data = ui8Data;
}
//==========================================================================
//! Receives a byte that has been sent to the I2C Slave.
//!
//! \param ui32Base is the base address of the I2C Slave module.
//!
//! This function reads a byte of data from the I2C Slave Data Register.
//!
//! \return Returns the byte received from by the I2C Slave, cast as an
//! UINT32.
//==========================================================================
UINT32 I2CSlaveDataGet()
{
	return i2c_dev->data;
}

//===========================================================================
// Gets the current FIFO status
//
// Returns the FIFO status:
// 0x1 indicates that the FIFO is empty; 0x2 indicates that the FIFO is full;
// 0x4 indicates that the FIFO is half-full(Transmitter) or
// half-empty(Receiver)
//===========================================================================
UINT32 I2CFIFOStatus()
{
	return i2c_dev->ibst & BIT_MASK(2,0);
}
//==========================================================================
//! Writes a data byte to the I2C transmit FIFO.
//!
//! \param ui32Base is the base address of the I2C Master or Slave module.
//! \param ui8Data is the data to be placed into the transmit FIFO.
//!
//! This function adds a byte of data to the I2C transmit FIFO.  If there is
//! no space available in the FIFO,  this function waits for space to become
//! available before returning.
//!
//! \return None.
//==========================================================================
void I2CFIFODataPut(UINT8 ui8Data)//
{
	while(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTFULL))
	{
		//APP_PRINT("INTEMPTY = %d \n",ATCIIC100_GET_FIELD(dev_p->ibst, IBST, INTFULL));
	}
	i2c_dev->data = ui8Data;
}
//==========================================================================
//! Writes a data byte to the I2C transmit FIFO.
//!
//! \param ui32Base is the base address of the I2C Master or Slave module.
//! \param ui8Data is the data to be placed into the transmit FIFO.
//!
//! This function adds a byte of data to the I2C transmit FIFO.  If there is
//! no space available in the FIFO, this function returns a zero.
//!
//! \return The number of elements added to the I2C transmit FIFO.
//==========================================================================
UINT32 I2CFIFODataPutNonBlocking(UINT8 ui8Data)
{
	if(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTFULL))
		return(0);
	else
	{
		i2c_dev->data = ui8Data;
		return(1);
	}
}
//==========================================================================
//! Reads a byte from the I2C receive FIFO.
//!
//! \param ui32Base is the base address of the I2C Master or Slave module.
//!
//! This function reads a byte of data from I2C receive FIFO and places it in
//! the location specified by the \e pui8Data parameter.  If there is no data
//! available, this function waits until data is received before returning.
//!
//! \return The data byte.
//==========================================================================
UINT32 I2CFIFODataGet()
{
	UINT32 timeout_cnt=0;

	while(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTEMPTY) && timeout_cnt < MAX_WAIT_CNT)
	{
		timeout_cnt++;
	}
	if(timeout_cnt==MAX_WAIT_CNT)
		APP_PRINT("[I2CFIFODataGet()]:time out\n");
	return i2c_dev->data;
}
//==========================================================================
//! Reads a byte from the I2C receive FIFO.
//!
//! \param ui32Base is the base address of the I2C Master or Slave module.
//! \param pui8Data is a pointer where the read data is stored.
//!
//! This function reads a byte of data from I2C receive FIFO and places it in
//! the location specified by the \e pui8Data parameter.  If there is no data
//! available, this functions returns 0.
//!
//! \return The number of elements read from the I2C receive FIFO.
//==========================================================================
UINT32 I2CFIFODataGetNonBlocking(UINT8 *pui8Data)
{
	if(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTEMPTY))
		return(0);
	else
	{
		*pui8Data = i2c_dev->data;
		return(1);
	}
}
//==========================================================================
//! Set the burst length for a I2C master FIFO operation.
//!
//! \param ui32Base is the base address of the I2C Master module.
//! \param ui8Length is the length of the burst transfer.
//!
//! This function configures the burst length for a I2C Master FIFO operation.
//! The burst field is limited to 8 bits or 256 bytes.
//!
//! \return None.
//==========================================================================
void I2CMasterBurstLengthSet(UINT8 ui8Length)
{
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, DATACNT, ui8Length);
}
//==========================================================================
//! Returns the current value of the burst transfer counter.
//!
//! \param ui32Base is the base address of the I2C Master module.
//!
//! This function returns the current value of the burst transfer counter that
//! is used by the FIFO mechanism.  Software can use this value to determine
//! how many bytes remain in a transfer, or where in the transfer the burst
//! operation was if an error has occurred.
//!
//! \return None.
//==========================================================================
UINT32 I2CMasterBurstCountGet()
{
	return ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT);
}
//==========================================================================
// Sets the pulse width of spikes that must be suppressed by the input
// filter
//
// Param ui8Config(0~7) defines the pulse width
// Pulse width = ui8Config * tpclk
//==========================================================================
void I2CMasterGlitchFilterConfigSet(UINT32 ui8Config)
{
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSP, ui8Config);
}

//==========================================================================
// Sets the size of FIFO
// \param ui8Size chooses the size of FIFO
// 0:2bytes; 1:4bytes; 2:8bytes; 3:16bytes
//==========================================================================
void I2CFIFOSizeSet(UINT8 ui8Size)
{
	i2c_dev->cfg = ui8Size;
}

//==========================================================================
// Invokes the transaction over I2C
// \param ulCmd is the command to be executed over I2C
// This function works in a polling mode,
//    1.Initiates the transfer of the command.
//    3.Check for any error in transaction
// return 0:Success, <0:Failure.
//==========================================================================
static INT32 I2CTransact(UINT32 ulCmd)
{
	//Initiate the transfer.
	I2CMasterControl(ulCmd);

	//Check for errors
	if(I2CMasterErr())
		return -1;
	return 0;
}

//==========================================================================
// Invokes I2C APIs to write to the specified address
// Param ucDevAddr is the device I2C slave address
// Param pucData is the pointer to the data to be written
// Param ucLen is the length of data to be written
// Param ucStop determines if the transaction is followed by stop bit
// This function works in a polling mode,
//    1.Writes the device register address to be written to.
//    2.In a loop, writes all the bytes over I2C
// return 0:Success, <0:Failure.
//==========================================================================
INT32 I2C_IF_Write(UINT16 ucDevAddr, bool b7BitMode, UINT8 *pucData, UINT8 ucLen, UINT8 ucStop)
{
	UINT32 timeout_cnt=0;

	//Set I2C device slave address
	if(b7BitMode)
		I2CSlaveAddressSet(ucDevAddr, 1);
	else
		I2CSlaveAddressSet(ucDevAddr, 0);

	//Setup the phase choises
	if(ucStop)
		i2c_dev->ctl =
			ATCIIC100_PREPARE(CTL, PHASE_S, 1)		|
			ATCIIC100_PREPARE(CTL, PHASE_ADDR, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_DATA, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_P, 1)		|
			ATCIIC100_PREPARE(CTL, RDWT, I2C_WR);
	else
		i2c_dev->ctl =
			ATCIIC100_PREPARE(CTL, PHASE_S, 1)		|
			ATCIIC100_PREPARE(CTL, PHASE_ADDR, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_DATA, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_P, 0)		|
			ATCIIC100_PREPARE(CTL, RDWT, I2C_WR);
	//Write the data length to the controller
	I2CMasterBurstLengthSet(ucLen);

	//Clear the FIFO
	I2CMasterControl(ATCIIC100_FIFO_CLR);

	//Clear all interrupts.
	I2CMasterIntClearEx(I2CMasterIntStatusEx());

	//Write the first byte to the FIFO
	I2CFIFODataPut(*pucData);
	ucLen--;
	pucData++;

	//Initiate the transfer.
	if(I2CTransact(0x1)<0)
		return -1;
	//APP_PRINT("Datacnt=%d\n",ATCIIC100_GET_FIELD(dev_p->ctl, CTL, DATACNT));
	//APP_PRINT("ucLen = %d \n",ucLen);
	while(ucLen)
	{
		//Write the next byte to the FIFO
		I2CFIFODataPut(*pucData);
		ucLen--;
		//APP_PRINT("Datacnt=%d\n",ATCIIC100_GET_FIELD(dev_p->ctl, CTL, DATACNT));
		//APP_PRINT("ucLen = %d \n",ucLen);
		pucData++;
	}

	//Wait until transaction compeleted or time out
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL) && timeout_cnt<MAX_WAIT_CNT)
	{
		timeout_cnt++;
		//APP_PRINT("INTCOMPL=1\n");
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
	//APP_PRINT("After write: INTCOMPL=%d\n",ATCIIC100_GET_FIELD(dev_p->ibst, IBST, INTCMPL));
	return 0;
}

//=========================================================================
// Invokes I2C APIs to read from the device.
// Param ucDevAddr is the device I2C slave address
// Param pucData is the pointer to the read data to be placed
// Param ucLen is the length of data to be read
// This function works in a polling mode,
//    1.Writes the device register address to be written to.
//    2.In a loop, reads all the bytes over I2C
// return 0:Success, <0:Failure.
//==========================================================================
INT32 I2C_IF_Read(UINT16 ucDevAddr, bool b7BitMode, UINT8 *pucData, UINT8 ucLen)
{
	UINT32 timeout_cnt=0;

	//Set I2C device slave address
	if(b7BitMode)
		I2CSlaveAddressSet(ucDevAddr, 1);
	else
		I2CSlaveAddressSet(ucDevAddr, 0);

	//Setup the phase choises
	i2c_dev->ctl =
			ATCIIC100_PREPARE(CTL, PHASE_S, 1)		|
			ATCIIC100_PREPARE(CTL, PHASE_ADDR, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_DATA, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_P, 1)		|
			ATCIIC100_PREPARE(CTL, RDWT, I2C_RD);

	//Write the data length to the controller
	I2CMasterBurstLengthSet(ucLen);

	//Clear the FIFO
	I2CMasterControl(ATCIIC100_FIFO_CLR);

	//Initiate the transfer.
	if(I2CTransact(0x1)<0)
		return -1;

	//Clear all interrupts.
	I2CMasterIntClearEx(I2CMasterIntStatusEx());

	while(ucLen)
	{
		//Read from FIFO
		*pucData = I2CFIFODataGet();
		ucLen--;
		pucData++;
	}

	//Wait until transaction compeleted or time out
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL))
	{
			timeout_cnt++;
			//APP_PRINT("INTCOMPL=1\n");
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
	//APP_PRINT("After read: INTCOMPL=%d\n",ATCIIC100_GET_FIELD(dev_p->ibst, IBST, INTCMPL));
	return 0;//Success
}


//==========================================================================
// Invokes the I2C APIs to read from a specified address of the device.
// This assumes the device local address to be of 16-bit. For other
// combinations  use I2CWrite followed by I2CRead
//
// Param ucDevAddr is the device I2C slave address
// Param pucWrDataBuf is the pointer to the data to be written(reg addr)
// Param ucWrLen is the length of data to be written
// Param pucRdDataBuf is the pointer to the read data to be placed
// Param ucRdLen is the length of data to be read
//
// This function works in a polling mode,
//    1.Writes the data over I2C(device register address to be read from).
//    2.In a loop, reads all the bytes over I2C
// return 0:Success, <0:Failure.
//==========================================================================
INT32 I2C_IF_ReadFrom(UINT16 ucDevAddr,
					bool b7BitMode,
					UINT8 *pucWrDataBuf,
					UINT8 ucWrLen,
					UINT8 *pucRdDataBuf,
					UINT8 ucRdLen)
{
	//Write the register address to be read from.
	//Stop bit implicitly assumed to be 0.
	if(I2C_IF_Write(ucDevAddr, b7BitMode, pucWrDataBuf, ucWrLen, 0)<0)
		return -1;

	//Read the specified length of data
	if(I2C_IF_Read(ucDevAddr, b7BitMode, pucRdDataBuf, ucRdLen)<0)
		return -1;

	return 0;
}

//==========================================================================
// Enables and configures the I2C peripheral
// Param ulMode is the mode configuration of I2C, witch is one of the
// following:
//    1:400Kbps; 2:100Kbps
// This function works in a polling mode,
//    1.Powers ON the I2C peripheral.
//    2.Configures the I2C peripheral.
// return 0:Success, <0:Failure.
//==========================================================================
void I2C_IF_Open(bool ulMode)
{
	if(ulMode)
		I2CMasterInitExpClk(I2CCLK, 1);//400kHz
	else
		I2CMasterInitExpClk(I2CCLK, 0);//100kHz

	I2CMasterEnable();
}

//==========================================================================
//! Disables the I2C peripheral
//!
//! \param None
//!
//! This function works in a polling mode,
//!    1. Powers OFF the I2C peripheral.
//!
//! \return 0: Success, < 0: Failure.
//==========================================================================
INT32 I2C_IF_Close()
{
    //
    // Power OFF the I2C peripheral
    //
    return 0;
}

//==========================================================================
//  Initializes the I2C gpio mask


//==========================================================================
void HAL_I2C_IO_Mask(enum I2C_IO_Mask Mask,  enum I2C_MASTER_NO  I2c_No)
{

	HW_WRITE_REG_BIT(0x17400088, 3, 0, 0); //set default value
	HW_WRITE_REG_BIT(0x17400088, 7, 4, 1); //set default value
	HW_WRITE_REG_BIT(0x17400088, 11, 8, 2); //set default value

	if (I2c_No == I2C0)
	{
		HW_WRITE_REG_BIT(0x17400088, 3, 0, Mask); //I2C select.
	}
	else if (I2c_No == I2C1)
	{
		HW_WRITE_REG_BIT(0x17400088, 7, 4, Mask); //I2C select.
		APP_PRINT("I2CNo:%d Mask:%d\n", I2c_No, Mask);
	}
	else if (I2c_No == I2C2)
	{
		HW_WRITE_REG_BIT(0x17400088, 11, 8, Mask); //I2C select.
	}
	else
	{
		APP_PRINT("I2CNo:%d Invalid!!!\n", I2c_No);
		return;
	}

	if (Mask == Mask_SDA_IO0_SCL_IO1)
	{
		gpio_set_pin_func(GPIO0, I2C_FUNC);
		gpio_set_pin_func(GPIO1, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO2_SCL_IO3)
	{
		gpio_set_pin_func(GPIO2, I2C_FUNC);
		gpio_set_pin_func(GPIO3, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO4_SCL_IO5)
	{
		gpio_set_pin_func(GPIO4, I2C_FUNC);
		gpio_set_pin_func(GPIO5, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO6_SCL_IO7)
	{
		gpio_set_pin_func(GPIO6, I2C_FUNC);
		gpio_set_pin_func(GPIO7, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO8_SCL_IO9)
	{
		gpio_set_pin_func(GPIO8, I2C_FUNC);
		gpio_set_pin_func(GPIO9, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO16_SCL_IO17)
	{
		gpio_set_pin_func(GPIO16, I2C_FUNC);
		gpio_set_pin_func(GPIO17, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO18_SCL_IO19)
	{
		gpio_set_pin_func(GPIO18, I2C_FUNC);
		gpio_set_pin_func(GPIO19, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO20_SCL_IO21)
	{
		gpio_set_pin_func(GPIO20, I2C_FUNC);
		gpio_set_pin_func(GPIO21, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO22_SCL_IO23)
	{
		gpio_set_pin_func(GPIO22, I2C_FUNC);
		gpio_set_pin_func(GPIO23, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO24_SCL_IO25)
	{
		gpio_set_pin_func(GPIO24, I2C_FUNC);
		gpio_set_pin_func(GPIO25, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO27_SCL_IO28)
	{
		gpio_set_pin_func(GPIO27, I2C_FUNC);
		gpio_set_pin_func(GPIO28, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO29_SCL_IO30)
	{
		gpio_set_pin_func(GPIO29, I2C_FUNC);
		gpio_set_pin_func(GPIO30, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO31_SCL_IO32)
	{
		gpio_set_pin_func(GPIO31, I2C_FUNC);
		gpio_set_pin_func(GPIO32, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO33_SCL_IO34)
	{
		gpio_set_pin_func(GPIO33, I2C_FUNC);
		gpio_set_pin_func(GPIO34, I2C_FUNC);
	}
	else if (Mask == Mask_SDA_IO35_SCL_IO36)
	{
		gpio_set_pin_func(GPIO35, I2C_FUNC);
		gpio_set_pin_func(GPIO36, I2C_FUNC);
	}
	else
	{
		APP_PRINT("I2C Mask:%d Invalid!!!\n", Mask);
		return;
	}
}

 void HAL_I2C_Speed(UINT32 speed)
{
	UINT32 TSCLHI_val;

	TSCLHI_val = (I2CCLK/speed-12)/3;

	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, SUDAT, 5);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSP, 2);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, THDDAT, 5);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSCLRATIO, 1);
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, TSCLHI, TSCLHI_val);

	return;
}

//==========================================================================
//	Command the action of the I2C Master module.
//! The \e ui8Cmd parameter can be one of the following
//! values:
//! 0x0:no action
//! 0x1:issue a data transaction
//! 0x2:respond with an ACK to the received byte
//! 0x3:respond with a NACK to the received byte
//! 0x4:clear the FIFO
//! 0x5:reset the I2C controller(abort current transaction;clear the
//!		Status Register and clear the FIFO)
//==========================================================================
void HAL_I2C_Control_CMD(UINT32 ui32Cmd)
{
	ATCIIC100_SET_FIELD(i2c_dev->cmd, CMD,CMD, ui32Cmd);
}


//==========================================================================
//  Initializes the I2C
//==========================================================================
 void HAL_I2C_Init(I2C_InitTypeDef* I2C_TypeDef)
{
	//setup IO mask
	HAL_I2C_IO_Mask(I2C_TypeDef->Mask, I2C_TypeDef->I2C_MasterNo);
     if(I2C_TypeDef->I2C_MasterNo == I2C0)
      {
           i2c_dev = (atciic100_reg_p)I2C_BASE; 
            HW_WRITE_REG_BIT(0x1610010c,2,2, 1);  //INT mask //bit[2,4] i2c int connect with WIFI cpu
      }
      else if (I2C_TypeDef->I2C_MasterNo == I2C1)
       {
          i2c_dev = (atciic100_reg_p)I2C_BASE_ADDRESS_1; 
            HW_WRITE_REG_BIT(0x1610010c,3,3, 1);  //INT mask //bit[2,4] i2c int connect with WIFI cpu
       }else if (I2C_TypeDef->I2C_MasterNo == I2C2)
       {
           i2c_dev = (atciic100_reg_p)I2C_BASE_ADDRESS_2; 
            HW_WRITE_REG_BIT(0x1610010c,4,4, 1);  //INT mask //bit[2,4] i2c int connect with WIFI cpu
       }
       else{}

    //reset the I2C controller (abort current transaction, clear the Status Register and clear the FIFO)
	HAL_I2C_Control_CMD(ATCIIC100_IIC_RST);
	//Configure this device as a master or a slave, I2C addressing mode(7-bit or 10-bit)
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP,MASTER, I2C_TypeDef->I2C_Mode);

	if(I2C_TypeDef->I2C_GENERALCALL_Addr)
	{
		ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, ADDRESSING, I2C_TypeDef->I2C_Address_Mode);
		ATCIIC100_SET_FIELD(i2c_dev->addr, ADDR, SLVADDR, I2C_TypeDef->I2C_Address);
	}

	//Configure I2C speed
	HAL_I2C_Speed(I2C_TypeDef->I2C_ClockSpeed);

	//only Master
	if(ATCIIC100_GET_FIELD(i2c_dev->setup, SETUP, MASTER) == 1)
	{
		i2c_dev->ctl =
			ATCIIC100_PREPARE(CTL, PHASE_S,    I2C_TypeDef->I2C_STRAT_MODE)		|
			ATCIIC100_PREPARE(CTL, PHASE_ADDR, I2C_TypeDef->I2C_GENERALCALL_Addr)	|
			ATCIIC100_PREPARE(CTL, PHASE_DATA, 1)	|
			ATCIIC100_PREPARE(CTL, PHASE_P,    I2C_TypeDef->I2C_STOP_MODE);
	}

	//only slave
	if(ATCIIC100_GET_FIELD(i2c_dev->setup, SETUP, MASTER) == 0)
	{
		ATCIIC100_SET_FIELD(i2c_dev->addr, ADDR, SLVADDR, I2C_TypeDef->I2C_Address);
		ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN,INTENADDR, 1);
	}

	//Enable the Completion Interrupt
	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENCMPL, 1);

	//Write 1 to clear INTCMPL
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
}

//==========================================================================
//  Enable the I2C
//==========================================================================
 void HAL_I2C_Enable(void)
{
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, IICEN, 1);
}
//==========================================================================
//  Disable the I2C
//==========================================================================
 void HAL_I2C_Disable(void)
{
	/*Disable the I2C*/
	ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, IICEN, 0);
}
//==========================================================================
int HAL_I2C_Bus_State(void)
{
    return ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST,BUSBUSY);
}

//  I2C Master Transmit
//==========================================================================
 INT32 HAL_I2C_Master_Transmit(uint8_t *pdata, uint16_t size ,bool need_stop)
{
	u32 start_time = 0;

	HAL_I2C_Control_CMD(ATCIIC100_IIC_RST);

	//Enable FIFO Empty Interrupt
	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,1);

	//Clear the FIFO
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);

	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, RDWT, I2C_WR);
	//Write the data length to the controller
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, DATACNT, size);
	if(!need_stop){
    	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, PHASE_P, 0);   //0: no stop, default 1 stop
	}


	//Initiate the transfer.
	HAL_I2C_Control_CMD(ATCIIC100_TRANS);

	start_time = hal_time_get();
    if(I2C_Tmp_Info.timeout_value == 0)
    {
      I2C_Tmp_Info.timeout_value = 2;
    }  
	while(!HAL_I2C_Bus_State())  //wait start untill busy.
	{
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("HAL_I2C_Bus_State timeout:%d\n", I2C_Tmp_Info.timeout_value);
			break;
		}
	}

	while(size)
	{
		//FIFO Empty Interrupt state
		if(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTEMPTY) == 1)
		{
			//write data
			ATCIIC100_SET_FIELD(i2c_dev->data, DATA,DATA,*pdata);
			size--;
			pdata++;
		}
		else
		{
			HAL_I2C_Control_CMD(ATCIIC100_TRANS);
		}
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("write data timeout  remain size:%d\n", size);
			return -1;
		}
	}

	//Disable FIFO Empty Interrupt
	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,0);

	//Wait until transaction compeleted or time out
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL))
	{
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("Wait until transaction compeleted timeout\n");
			return -1;
		}
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);

	//Clear all interrupts.
	I2CMasterIntClearEx(I2CMasterIntStatusEx());

	//check the DataCnt
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=0)
	{
		APP_PRINT("check DATACNT %d fail\n", ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT));
		return -1;
	}
	return 0;
}
//==========================================================================
//  I2C Master Transmit
//==========================================================================
INT32 HAL_I2C_Write_Byte(uint8_t pdata)
{
	UINT32 timeout_cnt=0;

	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,1);
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, RDWT, I2C_WR);
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, DATACNT, 1);
	HAL_I2C_Control_CMD(ATCIIC100_TRANS);
	while(!HAL_I2C_Bus_State()&& timeout_cnt<MAX_WAIT_CNT)
	{
		timeout_cnt++;
	}
	if(timeout_cnt >= MAX_WAIT_CNT )
	{
		APP_PRINT("I2C Master Transmit Timerout\n");
		return -1;
	}

	if(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTEMPTY) == 1)
	{
		ATCIIC100_SET_FIELD(i2c_dev->data, DATA,DATA,pdata);
	}
	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,0);
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL)&& timeout_cnt<MAX_WAIT_CNT)
	{
		timeout_cnt++;
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
	I2CMasterIntClearEx(I2CMasterIntStatusEx());
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=0)
	{
		return -1;
	}
	return 0;
}
//==========================================================================
//  I2C Master Receive
//==========================================================================
 INT32 HAL_I2C_Master_Receive(uint8_t *pdata, uint16_t size)
{
	int i = 4;
	u32 start_time = 0;

	//Enable FIFO Full Interrupt
	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENFULL,1);

	//Setup the phase choises
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, RDWT, I2C_RD);

	//Write the data length to the controller
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, DATACNT, size);

	//Clear the FIFO
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);

	//Initiate the transfer.
	HAL_I2C_Control_CMD(ATCIIC100_TRANS);

	start_time = hal_time_get();
    
    if(I2C_Tmp_Info.timeout_value == 0)
    {
       I2C_Tmp_Info.timeout_value = 2;
    }
	while(!HAL_I2C_Bus_State())
	{
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("HAL_I2C_Bus_State timeout\n");
		    break;
		}
	}

	while(size)
	{
		//FIFO Full Interrupt state
		if(((ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTFULL)) == 1 ))
		{
			while(i)
			{
				*pdata = ATCIIC100_GET_FIELD(i2c_dev->data, DATA,DATA);
				pdata++;
				size--;
				i--;
			}
			i = 4;
		}
		else if((ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL) == 1))
		{
			while(size)
			{
				*pdata = ATCIIC100_GET_FIELD(i2c_dev->data, DATA,DATA);
				pdata++;
				size--;
				i--;
			}
		}
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("get data timeout\n");
			return -1;
		}
	}

	//Wait until transaction compeleted or time out
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL))
	{
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("Wait until transaction compeleted timeout\n");
			return -1;
		}
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);

	//Clear all interrupts.
	I2CMasterIntClearEx(I2CMasterIntStatusEx());

	//check the DataCnt
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=0)
	{
		APP_PRINT("check DATACNT %d fail\n",ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT));
		return -1;
	}
	return 0;
}
//==========================================================================
//  I2C Master Receive
//==========================================================================
INT32 HAL_I2C_Receive_Byte(uint8_t *pdata)
{
	UINT32 timeout_cnt=0;
    lmac_Wait(1000);

	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, RDWT, I2C_RD);
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, DATACNT, 1);
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);
	HAL_I2C_Control_CMD(ATCIIC100_TRANS);
	while(!HAL_I2C_Bus_State()&& timeout_cnt<MAX_WAIT_CNT)
	{
		timeout_cnt++;
	}
	if(timeout_cnt >= MAX_WAIT_CNT )
	{
		APP_PRINT("I2C Master Receive Timerout\n");
		return -1;
	}

	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL)&& timeout_cnt<MAX_WAIT_CNT)
	{
		timeout_cnt++;
	}
	*pdata = ATCIIC100_GET_FIELD(i2c_dev->data, DATA,DATA);
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
	I2CMasterIntClearEx(I2CMasterIntStatusEx());
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=0)
	{
		APP_PRINT("DATACNT %d\n",ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT));
		return -1;
	}
	return 0;//Success
}


#if I2C_DMA_DEMO
//没有预分配I2C DMA channel, 这里借用预分配的SPI3 master DMA channel
#define SPI3_OUTPUT_CHANNEL_CTL_I2C	 		(0x14000044+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_SRC_REG_I2C	 	(0x14000048+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_DST_REG_I2C	 	(0x1400004c+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_DATA_LEN_I2C 	(0x14000050+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_LINK_I2C	 	(0x14000054+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
 
#define DMA_CHANNEL_TIMER_TMO_CONFIG	(0x14000010+0x4*DMAD_CHANNEL_OUTPUT_SPI3)
#define DMA_CHANNEL_TIMER_ITVL_CONFIG	(0x14000038)

#if I2C_DMA_DEMO
DTCM_ZI hal_semaphore_t i2c_sem;
static NO_FLASH_IRQ_FUNC  void Atbm_i2c_dma_Isr()
{
	u32 status_reg;
    u32 control_reg;

	status_reg = i2c_dev->ibst;  //Cmpl 9 R/W1C Transaction Completion
    control_reg = i2c_dev->ctl;
	//DBG_Printf("Atbm_i2c_dma_Isr status_reg = 0x%x control_reg:0x%x\n", status_reg, control_reg);
	i2c_dev->ibst= status_reg;
	if((control_reg&0xff) == 0)
	{
	  hal_post_semaphore_in_isr(&i2c_sem);
	}
	//spi_int_handler(status_reg);
}

FLASH_FUNC int Atbm_i2c_dma_Irq_init(void *pCallback)
{
	hal_register_isr(DEV_INT_NUM_I2C, Atbm_i2c_dma_Isr,NULL);
	/* Enable interupt */
	hal_global_int_en(DEV_INT_NUM_I2C);
	iot_printf("Atbm_i2c_dma_Irq_init\n");

	if(hal_create_semaphore(&i2c_sem, 0, 1) == HAL_FAILURE){
		iot_printf("i2c  creat_semaphore fail\n");
		return HAL_FAILURE;
	}
	//spi_int_handler = pCallback;
	return HAL_SUCCESS;
}
#endif

//changed from HAL_I2C_Master_Mem_Transmit.
 INT32 HAL_I2C_Master_TransmitDMA(uint8_t *pdata, uint16_t size ,bool need_stop)
{
	u32 start_time = 0;
    u32 dma_control;

   	HAL_I2C_Control_CMD(ATCIIC100_IIC_RST);   

	//Enable FIFO Empty Interrupt
#if I2C_DMA_DEMO
    ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENCMPL,1);   //I2C trans complete INT
    i2c_dev->inten |= 0x80000000;  //eros I2C INT Control(all I2C INT required)
#else
   	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,1);
#endif

    
	//Clear the FIFO
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);

	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, RDWT, I2C_WR);
	//Write the data length to the controller
	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, DATACNT, size);
	if(!need_stop){
    	ATCIIC100_SET_FIELD(i2c_dev->ctl, CTL, PHASE_P, 0);   //0: no stop, default 1 stop
	}


#if I2C_DMA_DEMO
    // DMA mode
        {
           // Configure DMA channel
          dma_dev_map(AHB_REQN_I2C1,DMAD_CHANNEL_OUTPUT_SPI3);  //预分配给SPI的DMA channel给I2C使用           
    
           ATCIIC100_SET_FIELD(i2c_dev->setup, SETUP, DMAEN, 1);
             
          dma_control =                                        
                                             DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)             |
                                             DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)          |
                                             DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)          |
                                             DMA_CH_CTRL_DMODE_HANDSHAKE                 |
                                             DMA_CH_CTRL_SRCADDR_INC                     |
                                             DMA_CH_CTRL_DSTADDR_FIX                     |
                                             DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_OUTPUT_SPI3)     |
                                             DMA_CH_CTRL_INTABT                          |
                                             DMA_CH_CTRL_INTERR                          |
                                             DMA_CH_CTRL_INTTC                           |
                                             DMA_CH_CTRL_ENABLE;
      
          dma_control = dma_control|0x02; //disable DMA INT   
          HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_SRC_REG_I2C, pdata);
          HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DST_REG_I2C, &i2c_dev->data);
          HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DATA_LEN_I2C, size);    
          HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_CTL_I2C, dma_control);
          HAL_I2C_Control_CMD(ATCIIC100_TRANS);
      }
#endif

	//Initiate the transfer.
	HAL_I2C_Control_CMD(ATCIIC100_TRANS);

	start_time = hal_time_get();
    if(I2C_Tmp_Info.timeout_value == 0)
    {
      I2C_Tmp_Info.timeout_value = 2;
    }  
	while(!HAL_I2C_Bus_State())  //wait start untill busy.
	{
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("HAL_I2C_Bus_State timeout:%d\n", I2C_Tmp_Info.timeout_value);
			break;
		}
	}

         
#if I2C_DMA_DEMO
    hal_pend_semaphore(&i2c_sem,HAL_SUSPEND);
#else
	while(size)
	{
		//FIFO Empty Interrupt state
		if(ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTEMPTY) == 1)
		{
			//write data
			ATCIIC100_SET_FIELD(i2c_dev->data, DATA,DATA,*pdata);
			size--;
			pdata++;
		}
		else
		{
			HAL_I2C_Control_CMD(ATCIIC100_TRANS);
		}
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("write data timeout  remain size:%d\n", size);
			return -1;
		}
	}
	//Disable FIFO Empty Interrupt
	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,0);

	//Wait until transaction compeleted or time out
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL))
	{
		if(!OS_Time_After(start_time+I2C_Tmp_Info.timeout_value)){
			APP_PRINT("Wait until transaction compeleted timeout\n");
			return -1;
		}
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
#endif

	//Clear all interrupts.
	I2CMasterIntClearEx(I2CMasterIntStatusEx());

	//check the DataCnt
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=0)
	{
		APP_PRINT("check DATACNT %d fail\n", ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT));
		return -1;
	}
	return 0;
}

#endif



INT32 HAL_I2C_Master_Mem_Transmit(u32 addr,u32 pdata)
{
	u8 data[8];
	memset(data,0,4);
	data[0] =  addr&0xff;
	data[1] = (addr>>8)&0xff;
	data[2] = (addr>>16)&0xff;
	data[3] = (addr>>24)&0xff;
	data[4] =  pdata&0xff;
	data[5] = (pdata>>8)&0xff;
	data[6] = (pdata>>16)&0xff;
	data[7] = (pdata>>24)&0xff;
	HAL_I2C_Master_Transmit(data,8,1);
	return 0;
}

INT32 HAL_I2C_Master_Mem_Receive(u32 addr,uint32_t *pdata)
{
	u8 data[4];
    u8 recv_data[4];
	memset(data,0,4);
	memset(recv_data,0,4);
	data[0] =  addr&0xff;
	data[1] = (addr>>8)&0xff;
	data[2] = (addr>>16)&0xff;
	data[3] = (addr>>24)&0xff;
	HAL_I2C_Master_Transmit(data,4,0);
	HAL_I2C_Master_Receive(recv_data,4);
	*pdata = ((recv_data[3]<<24) | (recv_data[2]<<16) |(recv_data[1]<<8) |(recv_data[0]));
	return 0;
}

//==========================================================================
//  I2C Slave Transmit
//==========================================================================
 INT32 HAL_I2C_Slave_Transmit(uint8_t *pdata, uint16_t size)
{
	//Wait for the Address Hit Interrupt
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTADDR))
	{
		//read the Dir field of the Control Register to identify the transaction direction.
        if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, RDWT) == 1)
        {
        	//Enable FIFO Full Interrupt
        	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENEMPTY,1);
        }
        else
        {
            return -1;
        }
	}

	//Wait until transaction compeleted
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL))
	{
		while((ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTEMPTY)))
		{
			I2CFIFODataPut(*pdata);
			pdata++;
		}
	}
	//Clear the FIFO
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);
	//check the DataCnt
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=size)
	{
		return -1;
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
	return 0;
}
//==========================================================================
//  I2C Slave Receive
//==========================================================================
 INT32 HAL_I2C_Slave_Receive(uint8_t *pdata, uint16_t size)
{
	//Wait for the Address Hit Interrupt
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTADDR))
	{
		//read the Dir field of the Control Register to identify the transaction direction.
        if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, RDWT) == 0)
        {
        	//Enable FIFO Full Interrupt
        	ATCIIC100_SET_FIELD(i2c_dev->inten, INTEN, INTENFULL,1);
        }
        else
        {
            return -1;
        }
	}

	//Wait until transaction compeleted
	while(!ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTCMPL))
	{
		while((ATCIIC100_GET_FIELD(i2c_dev->ibst, IBST, INTFULL)))
		{
			//Read from FIFO
			*pdata = I2CFIFODataGet();
			pdata++;
		}
	}
	//Clear the FIFO
	HAL_I2C_Control_CMD(ATCIIC100_FIFO_CLR);
    //check the DataCnt
	if(ATCIIC100_GET_FIELD(i2c_dev->ctl, CTL, DATACNT)!=size)
	{
		return -1;
	}
	ATCIIC100_SET_FIELD(i2c_dev->ibst, IBST, INTCMPL, 1);
    return 0;
}

static int HAL_I2C_Param_Check(I2C_InitTypeDef *hi2c, u16 DevAddress)
{
	int diff_param = 0;

	if (hi2c == NULL){
		iot_printf("hi2c is null\n");
		return -1;
	}
	if (hi2c->I2C_Mode != I2C_Master){
		iot_printf("only support Master init set\n");
		return -1;
	}

	hi2c->I2C_Address = DevAddress;

	if (!i2c_init_done){
		HAL_I2C_Init(hi2c);
		HAL_I2C_Enable();

		memset(&I2C_Tmp_Info, 0, sizeof(I2C_Bak_Info_S));
		memcpy(&I2C_Tmp_Info.InitStruct_Tmp, hi2c, sizeof(I2C_InitTypeDef));
		hal_create_mutex(&I2C_Tmp_Info.mutex_wr);
		i2c_init_done = true;
		hal_wait_for_mutex(&I2C_Tmp_Info.mutex_wr,-1);
	}
	else {
		if (I2C_Tmp_Info.InitStruct_Tmp.Mask != hi2c->Mask){
			diff_param++;
		}
		else if (I2C_Tmp_Info.InitStruct_Tmp.I2C_ClockSpeed != hi2c->I2C_ClockSpeed){
			diff_param++;
		}
		else if (I2C_Tmp_Info.InitStruct_Tmp.I2C_Address_Mode != hi2c->I2C_Address_Mode){
			diff_param++;
		}
		else if (I2C_Tmp_Info.InitStruct_Tmp.I2C_GENERALCALL_Addr != hi2c->I2C_GENERALCALL_Addr){
			diff_param++;
		}
		else if (I2C_Tmp_Info.InitStruct_Tmp.I2C_STRAT_MODE != hi2c->I2C_STRAT_MODE){
			diff_param++;
		}
		else if (I2C_Tmp_Info.InitStruct_Tmp.I2C_STOP_MODE != hi2c->I2C_STOP_MODE){
			diff_param++;
		}
		else if (I2C_Tmp_Info.InitStruct_Tmp.I2C_Address != hi2c->I2C_Address){
			diff_param++;
		}
		if (diff_param){
			memcpy(&I2C_Tmp_Info.InitStruct_Tmp, hi2c, sizeof(I2C_InitTypeDef));
			HAL_I2C_Init(hi2c);
			HAL_I2C_Enable();
		}
	}

	return 0;
}

INT32 HAL_I2C_Master_Mem_Write(I2C_InitTypeDef *hi2c, u16 DevAddress, u32 MemAddress, u16 MemAddSize, 
	u16 PerMemDataSize, u8 *pData, u16 Size, u32 Timeout)
{
	u8 AddrData[8];
	int ret = 0;

	if (hi2c == NULL || pData == NULL){
		iot_printf("hi2c or pData is null\n");
		return -1;
	}
	if (PerMemDataSize == 0 || Size < PerMemDataSize || Size%PerMemDataSize != 0){
		iot_printf("invalid param PerMemDataSize%d or Size%d\n", PerMemDataSize, Size);
		return -1;
	}

	if (i2c_init_done){
		hal_wait_for_mutex(&I2C_Tmp_Info.mutex_wr,-1);
	}

	ret = HAL_I2C_Param_Check(hi2c, DevAddress);
	if (ret < 0){
		hal_release_mutex(&I2C_Tmp_Info.mutex_wr);
		iot_printf("HAL_I2C_Param_Check fail\n");
		return -1;
	}

	if (Timeout == 0){
		Timeout = 1;
	}

	I2C_Tmp_Info.timeout_value = Timeout;//ms

	while (Size > 0){
		memcpy(&AddrData, &MemAddress, MemAddSize);
		memcpy(&AddrData[MemAddSize], pData, PerMemDataSize);
		ret = HAL_I2C_Master_Transmit((uint8_t *)&AddrData, MemAddSize+PerMemDataSize,1);
		if (ret < 0){
			iot_printf("HAL_I2C_Master_Transmit fail\n");
			break;
		}

		pData += PerMemDataSize;
		MemAddress += MemAddSize;
		Size -= PerMemDataSize;
	}

	hal_release_mutex(&I2C_Tmp_Info.mutex_wr);
	return ret;
}

INT32 HAL_I2C_Master_Mem_Read(I2C_InitTypeDef *hi2c, u16 DevAddress, u32 MemAddress, u16 MemAddSize,
	u16 PerMemDataSize, u8 *pData, u16 Size, u32 Timeout)
{
	int ReadSize = 0;
	int ret = 0;

	if (hi2c == NULL || pData == NULL){
		iot_printf("hi2c or pData is null\n");
		return -1;
	}
	if (PerMemDataSize == 0 || Size < PerMemDataSize || Size%PerMemDataSize != 0){
		iot_printf("invalid param PerMemDataSize%d or Size%d\n", PerMemDataSize, Size);
		return -1;
	}

	if (i2c_init_done){
		hal_wait_for_mutex(&I2C_Tmp_Info.mutex_wr,-1);        
	}

#if I2C_DMA_DEMO    
    if (!i2c_init_done){
     HW_WRITE_REG_BIT(0x1610010c,2,2, 1);    //I2C int mask
     Atbm_i2c_dma_Irq_init(NULL);
     //iot_printf("Atbm_i2c_dma_Irq_init\n");
   }
#endif
    
	ret = HAL_I2C_Param_Check(hi2c, DevAddress);
	if (ret < 0){
		hal_release_mutex(&I2C_Tmp_Info.mutex_wr);
		iot_printf("HAL_I2C_Param_Check fail\n");
		return -1;
	}

	if (Timeout == 0){
		Timeout = 1;
	}

	I2C_Tmp_Info.timeout_value = Timeout;//ms

	while (Size > 0){
	#if I2C_DMA_DEMO
		ret = HAL_I2C_Master_TransmitDMA((uint8_t *)&MemAddress, MemAddSize, 1);  //need stop.
	#else
		ret = HAL_I2C_Master_Transmit((uint8_t *)&MemAddress, MemAddSize, 1);  //need stop.
	#endif
		if (ret < 0){
			iot_printf("HAL_I2C_Master_Transmit write addr fail\n");
		}
		else {
			ret = HAL_I2C_Master_Receive(pData, PerMemDataSize);
			if (ret < 0){
				iot_printf("HAL_I2C_Master_Receive fail\n");
			}
		}
		if (ret < 0){
			iot_printf("MemAddress:0x%x Read fail\n", MemAddress);
			break;
		}

		pData += PerMemDataSize;
		MemAddress += MemAddSize;
		Size -= PerMemDataSize;
	}

	hal_release_mutex(&I2C_Tmp_Info.mutex_wr);
	return ret;
}

void HAL_I2C_Config_RESUME()
{
	if (i2c_init_done){
		HAL_I2C_Init(&I2C_Tmp_Info.InitStruct_Tmp);
		HAL_I2C_Enable();
	}
}

void mingwei_light()
{
	APP_PRINT("mingwei_light start\n");
	I2C_InitTypeDef I2C_InitStruct = {0};
	I2C_InitStruct.I2C_GENERALCALL_Addr = 0;
	I2C_InitStruct.I2C_Mode = I2C_Master;
    I2C_InitStruct.I2C_MasterNo = I2C0;
    I2C_InitStruct.Mask =Mask_SDA_IO0_SCL_IO1; //just set GPIO0,1
	I2C_InitStruct.I2C_STRAT_MODE = 1;
	I2C_InitStruct.I2C_STOP_MODE = 1;
	I2C_InitStruct.I2C_ClockSpeed = Standard_mode;

    u8 data_w[8] = {0xc0,0x64,0x00,0x02,0x32,0x80,0x00,0x00};

    HAL_I2C_Init(&I2C_InitStruct);
    HAL_I2C_Enable();
	if(HAL_I2C_Master_Transmit(data_w, 8,1) == -1)
	{
		APP_PRINT("I2C send fail\n");
	}
	APP_PRINT("mingwei_light end\n");
}


#define EEPROM_TEST 0
#if EEPROM_TEST
void E2PROM_test()
{
	APP_PRINT("E2PROM_test start\n");
	uint8 wbuf[16][17], rbuf[16][16];
	uint16 i,j;
    APP_PRINT("I2C write data \n");
    for(i = 0; i < 16; i++){
    	wbuf[i][0] = i*0x10;
    	APP_PRINT("EEPROM Page %d: ",wbuf[i][0]);
    	for(j = 1; j < 17; j++)
    	{
    		wbuf[i][j] = j;
    		APP_PRINT("0x%02x ",wbuf[i][j]);
    	}
    	APP_PRINT("\n");
    }
	I2C_InitTypeDef I2C_InitStruct;
	I2C_InitStruct.I2C_ClockSpeed = Standard_mode;
	I2C_InitStruct.I2C_Mode = I2C_Master;
    I2C_InitStruct.I2C_MasterNo = I2C0;
	I2C_InitStruct.I2C_Address_Mode = _7_bit;
	I2C_InitStruct.I2C_GENERALCALL_Addr = 1;
	I2C_InitStruct.I2C_STRAT_MODE = 1;
	I2C_InitStruct.I2C_STOP_MODE = 1;
	I2C_InitStruct.I2C_Address = 0x50;
	I2C_InitStruct.Mask = Mask_SDA_IO4_SCL_IO5;
    HAL_I2C_Init(&I2C_InitStruct);
    HAL_I2C_Enable();
    for(i = 0; i < 16; i++){
		APP_PRINT(" I2C Write EEPROM Page %d: \n",i);
		if(HAL_I2C_Master_Transmit(&(wbuf[i][0]), 16,1) == -1)
		{
			APP_PRINT("I2C send fail\n");
		}
		APP_PRINT("\n");
	}
    lmac_Wait(10000);
    u8 data[2] = {0x01,0xaa};
    if(HAL_I2C_Master_Transmit(data, 2,1) == -1)
	{
		APP_PRINT("I2C send fail\n");
	}
    for(i = 0; i < 16; i++){
		APP_PRINT("I2C Read EEPROM Page %d: ",i);
		HAL_I2C_Write_Byte(wbuf[i][0]);
		if(HAL_I2C_Master_Receive(&rbuf[i][0],15) == -1)
		{
			APP_PRINT("I2C read fail\n");
		}else{
			for(j = 0; j<15;j++){
				APP_PRINT("0x%02x ",rbuf[i][j]);
			}
		}
		APP_PRINT("\n");
	}
    u8 a = 0;
    HAL_I2C_Write_Byte(data[0]);
    HAL_I2C_Receive_Byte(&a);
    APP_PRINT("0x%02x \n",a);
	APP_PRINT("eeprom end\n");
}

#endif //EEPROM_TEST

DTCM2_ZI uint32  g_test_i2c;

#define AndeS_Test (1)
#ifdef AndeS_Test
void AndeShape_test(void)
{
	I2C_InitTypeDef I2C_InitStruct;
	I2C_InitStruct.I2C_ClockSpeed = Standard_mode;
	I2C_InitStruct.I2C_Mode = I2C_Master;
    I2C_InitStruct.I2C_MasterNo = I2C1;
	I2C_InitStruct.I2C_Address_Mode = _7_bit;
	I2C_InitStruct.I2C_GENERALCALL_Addr = 1;
	I2C_InitStruct.I2C_STRAT_MODE = 1;
	I2C_InitStruct.I2C_STOP_MODE = 1;
	I2C_InitStruct.I2C_Address = 0x40;
	I2C_InitStruct.Mask = Mask_SDA_IO20_SCL_IO21;

	 HAL_I2C_Init(&I2C_InitStruct);
	 HAL_I2C_Enable();
	 uint8 wbuf[16];
	 uint8 rbuf[16];
	 u32 addr =(u32) &g_test_i2c;
	 u32 wdata = 0x11223344;
	 u32 rdata = 0;
	 APP_PRINT("I2C write data \n");
	 HAL_I2C_Master_Mem_Transmit(addr,wdata);
	 HAL_I2C_Master_Mem_Receive(addr,&rdata);
	 APP_PRINT("I2C read data \n");
	 APP_PRINT("0x%02x \n",rdata);
}
#endif
void test_main(void)
{
	AndeShape_test();
}
