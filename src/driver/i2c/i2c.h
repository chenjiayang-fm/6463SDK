/*
 * i2c.h
 *
 *  Created on: 2019-9-24
 *      Author: NANXIAOFENG
 */

#ifndef I2C_H_
#define I2C_H_

enum I2C_IO_Mask{
	Mask_SDA_IO0_SCL_IO1 = 0,
	Mask_SDA_IO2_SCL_IO3 = 1,
	Mask_SDA_IO4_SCL_IO5 = 2,//used for sdio
	Mask_SDA_IO6_SCL_IO7 = 3,//used for sdio
	Mask_SDA_IO8_SCL_IO9 = 4,//used for sdio
	Mask_SDA_IO16_SCL_IO17 = 5,
	Mask_SDA_IO18_SCL_IO19 = 6,
	Mask_SDA_IO20_SCL_IO21 = 7,
	Mask_SDA_IO22_SCL_IO23 = 8,
	Mask_SDA_IO27_SCL_IO28 = 9,
	Mask_SDA_IO29_SCL_IO30 = 10,
	Mask_SDA_IO31_SCL_IO32 = 11,
	Mask_SDA_IO33_SCL_IO34 = 12,
	Mask_SDA_IO35_SCL_IO36 = 13,
	Mask_SDA_IO24_SCL_IO25 = 14,//used for i2c debugger
};

enum I2C_ADDR_MODE{
   _7_bit = 0,
   _10_bit = 1
};

enum I2C_Speed_MODE{
   Standard_mode = 100000,
   Fast_mode = 400000
};

/*Three I2C masters.*/
enum I2C_MASTER_NO{
   I2C0 = 0,   //master mode
   I2C1 = 1,   //master mode
   I2C2 = 2,   //master mode  
};

enum I2C_MODE{
   I2C_Slave = 0,
   I2C_Master
};

typedef struct
{
	enum I2C_IO_Mask Mask;
	enum I2C_Speed_MODE I2C_ClockSpeed;                 //Support Standard-mode (100 Kb/s), Fast-mode (400 Kb/s) and Fast-mode Plus (1 Mb/s)
	enum I2C_MODE I2C_Mode;          		            //Master/Slave mode
	enum I2C_MASTER_NO I2C_MasterNo;  
	enum I2C_ADDR_MODE I2C_Address_Mode;	            //1: 10-bit addressing mode 0: 7-bit addressing mode
	bool I2C_GENERALCALL_Addr;                          //Enable this bit to send the address after START condition(Master mode only)
	bool I2C_STRAT_MODE;                                //1: Enable this bit to send a START condition at the beginning of transaction(Master mode only)
	bool I2C_STOP_MODE;
    uint32_t I2C_Address;    	                        //As Master,it is the target slave address. As slave,it is the controllers address.
}I2C_InitTypeDef;

typedef struct atciic100_reg_t {
	volatile UINT32 idrev;			// (0x00) Id and Revision register
	volatile UINT32 reserved[3];	// (0x4~0x0c) reserved register
	volatile UINT32 cfg;			// (0x10) Configuration register
	volatile UINT32 inten;			// (0x14) Interrupt enable register
	volatile UINT32 ibst;			// (0x18) Interrupt and bus status register
	volatile UINT32 addr;			// (0x1c) Slave address register
	volatile UINT32 data;			// (0x20) Data register
	volatile UINT32 ctl;			// (0x24) Control register
	volatile UINT32 cmd;			// (0x28) Command register
	volatile UINT32 setup;			// (0x2c) Controller Setup register
} atciic100_reg_s, *atciic100_reg_p;

/*API functions provided to the customer*/
INT32 HAL_I2C_Master_Mem_Write(I2C_InitTypeDef *hi2c, u16 DevAddress, u32 MemAddress, u16 MemAddSize,
	u16 PerMemDataSize, u8 *pData, u16 Size, u32 Timeout);
INT32 HAL_I2C_Master_Mem_Read(I2C_InitTypeDef *hi2c, u16 DevAddress, u32 MemAddress, u16 MemAddSize,
	u16 PerMemDataSize, u8 *pData, u16 Size, u32 Timeout);

void I2CSlaveEnable(UINT32 ui32Base);



#endif /* I2C_H_ */
