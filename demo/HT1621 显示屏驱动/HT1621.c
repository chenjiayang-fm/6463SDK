#define HT1621 1
#if(HT1621)

//the dot postion of lcd
#define HT1621_DOT_COLON		0
#define HT1621_DOT_LEFT			2
#define HT1621_DOT_MID			4
#define HT1621_DOT_RIGHT		6

//the address of the num postion
#define HT1621_BYTE_ADDR1		0
#define HT1621_BYTE_ADDR2		2
#define HT1621_BYTE_ADDR3		4
#define HT1621_BYTE_ADDR4		6

#define HT_CMD_ID_READ			0x06		//0b110
#define HT_CMD_ID_WRITE			0x05		//0b101
#define HT_CMD_ID_RD_MODIFY_WR	0x05		//0b101
#define HT_CMD_ID_CMD			0x04		//0b100

#define BIAS 	0x50  //0b1000 0101 0010  1/2duty 4com
#define SYSDIS 	0x00  //0b1000 0000 0000  关振系统荡器和LCD偏压发生�?
#define LCDOFF	0x04  //0b1000 0000 0100  关LCD偏压
#define LCDON 	0x06  //0b1000 0000 0110  打开LCD偏压
#define SYSEN 	0x02  //0b1000 0000 0010  打开系统振荡�?
#define XTAL 	0x28  //0b1000 0010 1000  外部接时�?
#define RC256 	0x30  //0b1000 0011 0000  内部时钟
#define TONEON 	0x12  //0b1000 0001 0010  打开声音输出
#define TONEOFF 0x10  //0b1000 0001 0000  关闭声音输出
#define TONE4K	0x80  //0b1000 1000 0000  声音频率4kHZ
#define TONE2K	0xc0  //0b1000 1100 0000  声音频率2KHZ
#define WDTDIS 	0x0A  //0b1000 0000 1010  禁止看门�?

const unsigned char num[10]={0xbe,0xa0,0xda,0xf8,0xe4,0x7c,0x7e,0xa8,0xfe,0xfc};

void HT1621_spi_init(void)
{

	  //step1 IO mask
	   spi_dev = (atcspi200_reg_p) SPI_BASE_ADDRESS_3;
	    //SPI3 channel 1
	    HW_WRITE_REG_BIT(0x17400000,0,0,1);  //ѡ��ͬ���ŵ�                      //�ŵ�ѡ��
		HW_WRITE_REG_BIT(0x17400004,3,0,6);
		HW_WRITE_REG_BIT(0x17400008,19,16,6);
		HW_WRITE_REG_BIT(0x17400008,3,0,6);

		//SPI3 channel 2
		/*
		HW_WRITE_REG_BIT(0x17400030,3,0,6);     //MOSI
		HW_WRITE_REG_BIT(0x17400030,19,16,6);   //CS
		HW_WRITE_REG_BIT(0x1740002c,3,0,6);     //CLK
		*/

	    /*
		HW_WRITE_REG_BIT(0x1740002c,3,0,2);        //CLK
		HW_WRITE_REG_BIT(0x17400030,3,0,2);        //
		HW_WRITE_REG_BIT(0x17400030,19,16,2);      //channel 3  gpio18
        */

//SPI Transfer Format Register (0x10)
	 spi_dev->IfSet =
		 ATCSPI200_PREPARE(IFSET, DATA_MERGE,0) |		 //If DataLen is 0x7 each unit is a byte
		 ATCSPI200_PREPARE(IFSET, 3LINE,	 0) |
		 ATCSPI200_PREPARE(IFSET, LSB,		 0) |
		 ATCSPI200_PREPARE(IFSET, MSSL, 	 0) |
		 ATCSPI200_PREPARE(IFSET, CPOL, 	 1) |
		 ATCSPI200_PREPARE(IFSET, CPHA, 	 1);

	 spi_dev->RegTiming =
		 ATCSPI200_PREPARE(REGTIMING, SCLK_DIV, 0x63);
		 //ATCSPI200_PREPARE(REGTIMING, SCLK_DIV, 0xff);

	 spi_dev->RegDCtrl  =
		 ATCSPI200_PREPARE(REGDCTRL, TRAMODE,   0x01);

		 //SPI Control Register (0x30)

	 spi_dev->Ctrl =
		 ATCSPI200_PREPARE(CTRL, TXFTH, 	 2) |		 //Transmit (TX) FIFO Threshold
		 ATCSPI200_PREPARE(CTRL, RXFTH, 	 1) |		 //Receive (RX) FIFO Threshold (must be 1!!!)
		 ATCSPI200_PREPARE(CTRL, RXFRST,	 1) |
		 ATCSPI200_PREPARE(CTRL, TXFRST,	 1) ;


	 DBG_Printf(" spi_init success!\n");
}

void HT1621_spi_write(uint32 data)
{
	uint32 TmpData = data;
	uint32 TxEmpty = 1;

	int i=0,n=0;

	//MSB need del high n bit 0
	for (i = 31; i >=0; i--)
	{
		if(TmpData & (0x1<<i)){
			n = i;
			break;
		}
	}

	spi_dev->IfSet = ATCSPI200_PREPARE(IFSET, DATA_LEN,	n);

	while(1)
	{
		TxEmpty = ATCSPI200_GET_FIELD(spi_dev->St, ST, TXFEM);
		if(!TxEmpty)
		{
			DBG_Printf("%s,%d. Tx fifo is not empty!\n",__func__,__LINE__);
			continue;
		}
		break;
	}

	DBG_Printf("spi_write:0x%x, %d bit\n",TmpData,n);
	spi_dev->RegDPort = TmpData;
	//spi_dev->RegDPort = 0x80600000;
	lmac_Wait(200*1000);
	spi_dev->RegCPort = 7;

}

void HT1621WrCmd(uint8 ucTmpCmd)
{
	uint8 cmdId = HT_CMD_ID_CMD;
	uint32 cmdstr = ucTmpCmd|(cmdId<<9);
    if(SPI == 1)
    {
    	HAL_SPI_Write(spi3,cmdstr);
    }
    else
    {
    	HT1621_spi_write(cmdstr);
    }

}

void HT1621WrByte(uint8 addr,uint8 ucTmpData)
{
	uint8 cmdId = HT_CMD_ID_WRITE;
	uint32 cmdstr;
	//uint32 cmdstr = ((ucTmpCmd|(cmdId<<8))<<8)|ucTmpData;
	DBG_Printf("HT1621WrByte, addr:0x%x,data:0x%x\n",addr,ucTmpData);
	cmdstr = (cmdId<<10)|((addr&0x3f)<<4)|(ucTmpData&0x0f);
    if(SPI == 1)
    {
    	HAL_SPI_Write(spi3,cmdstr);
    }
    else
    {
    	HT1621_spi_write(cmdstr);
    }

	cmdstr = (cmdId<<10)|(((addr+1)&0x3f)<<4)|((ucTmpData>>4)&0x0f);
    if(SPI == 1)
    {
    	HAL_SPI_Write(spi3,cmdstr);
    }
    else
    {
    	HT1621_spi_write(cmdstr);
    }
	DBG_Printf("HT1621WrByte end\n");

}

void HT1621Show(uint8 add,uint8 num )
{
	//HT1621WrCmd(add);
	//HT1621WrByte(num);
}

void HT1621_Inital(void)
{
	 HT1621_spi_init();

 	 HT1621WrCmd(BIAS);
	 HT1621WrCmd(RC256);
 	 HT1621WrCmd(SYSDIS);
 	 HT1621WrCmd(WDTDIS);
 	 HT1621WrCmd(SYSEN);
	 HT1621WrCmd(LCDON);

	 iot_printf("HT1621_Inital end\n");
}

void HT1621_Sound(uint8 hzCmd,uint8 time)
{

	HT1621WrCmd(TONEON);
	HT1621WrCmd(hzCmd);
	lmac_Wait(time);
	HT1621WrCmd(TONEOFF);

}

#define HT1621_DOT_COLON		0
#define HT1621_DOT_LEFT			2
#define HT1621_DOT_MID			4
#define HT1621_DOT_RIGHT		6

#define HT1621_BYTE_ADDR1		0
#define HT1621_BYTE_ADDR2		2
#define HT1621_BYTE_ADDR3		4
#define HT1621_BYTE_ADDR4		6

void HT1621WrDotDisplay(uint8 DotN, uint8 bEnable)
{
	HT1621WrByte(DotN, bEnable);
}

void HT1621WrByteDisplay(uint8 addr,uint8 disNum)
{
	uint8 cmdId = HT_CMD_ID_WRITE;
	uint32 cmdstr;

	uint8 ucTmpData = num[disNum%10];
	//uint32 cmdstr = ((ucTmpCmd|(cmdId<<8))<<8)|ucTmpData;
	DBG_Printf("HT1621WrByte, addr:0x%x, num:%d, data:0x%x\n",addr,disNum,ucTmpData);
	cmdstr = (cmdId<<10)|((addr&0x3f)<<4)|(ucTmpData&0x0f);
    if(SPI == 1)
    {
    	HAL_SPI_Write(spi3,cmdstr);
    }
    else
    {
    	HT1621_spi_write(cmdstr);
    }

	cmdstr = (cmdId<<10)|(((addr+1)&0x3f)<<4)|((ucTmpData>>4)&0x0f);
    if(SPI == 1)
    {
    	HAL_SPI_Write(spi3,cmdstr);
    }
    else
    {
    	HT1621_spi_write(cmdstr);
    }
	DBG_Printf("HT1621WrByte end\n");

}

void HT1621Wr4ByteDisplay(uint32 disNum)
{
	uint8 byte1 = (disNum%10);
	uint8 byte2 = ((disNum%100)/10);
	uint8 byte3 = ((disNum%1000)/100);
	uint8 byte4 = (disNum/1000);


	HT1621WrByteDisplay(0, byte4);
	HT1621WrByteDisplay(2, byte3);
	HT1621WrByteDisplay(4, byte2);
	HT1621WrByteDisplay(6, byte1);

}

void HT1621_Cmd(void)
{
	 HT1621WrCmd(BIAS);
	 HT1621WrCmd(RC256);
	 HT1621WrCmd(SYSDIS);
	 HT1621WrCmd(WDTDIS);
	 HT1621WrCmd(SYSEN);
	 HT1621WrCmd(LCDON);
}

void HT1621_Test(void)
{
	iot_printf("HT1621_Test~~~~\n");
    int i= 0;

	SPI_InitTpyeDef SPI_InitStruct;

	//SPI_InitStruct.SPI_DataSize = 0x07;
	SPI_InitStruct.SPI_CPHA = SPI_CPHA_2Edge;
	SPI_InitStruct.SPI_CPOL = SPI_CPOL_High;
	SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;
	iot_printf("SPI_CPHA = %d,SPI_CPOL = %d,SPI_FirstBit = %d",SPI_InitStruct.SPI_CPHA,SPI_InitStruct.SPI_CPOL,SPI_InitStruct.SPI_FirstBit);

	//��ʼ��SPI3 ��ʹ��DMA
	if(SPI == 1)
	{
		HAL_SPI_Init(spi3,&SPI_InitStruct,0);
	    HT1621_Cmd();
	}
	else
    {
    	HT1621_Inital();
    }

	for(i=1; i<=0x20; i++)
	{
		HT1621WrByteDisplay(HT1621_BYTE_ADDR1 ,i);
		HT1621WrByteDisplay(HT1621_BYTE_ADDR2 ,i);
		HT1621WrByteDisplay(HT1621_BYTE_ADDR3 ,i);
		HT1621WrByteDisplay(HT1621_BYTE_ADDR4 ,i);

		HT1621WrDotDisplay(HT1621_DOT_COLON,1);
		HT1621WrDotDisplay(HT1621_DOT_LEFT,1);
		HT1621WrDotDisplay(HT1621_DOT_MID,1);
		HT1621WrDotDisplay(HT1621_DOT_RIGHT,1);

		lmac_Wait(1000*1000);

		HT1621WrDotDisplay(HT1621_DOT_COLON,0);
		HT1621WrDotDisplay(HT1621_DOT_LEFT,0);
		HT1621WrDotDisplay(HT1621_DOT_MID,0);
		HT1621WrDotDisplay(HT1621_DOT_RIGHT,0);

	}


	for(i=1000; i<=2000; i+=4)
	{
		HT1621Wr4ByteDisplay(i);
		HT1621WrDotDisplay(HT1621_DOT_COLON,0);
		HT1621WrDotDisplay(HT1621_DOT_LEFT,0);
		HT1621WrDotDisplay(HT1621_DOT_MID,0);
		HT1621WrDotDisplay(HT1621_DOT_RIGHT,0);

		lmac_Wait(1000*1000);

		HT1621WrDotDisplay(HT1621_DOT_COLON,1);
		HT1621WrDotDisplay(HT1621_DOT_LEFT,1);
		HT1621WrDotDisplay(HT1621_DOT_MID,1);
		HT1621WrDotDisplay(HT1621_DOT_RIGHT,1);

	}
}
#endif

