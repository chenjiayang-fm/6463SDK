#if 1//CONFIG_APSTA_NAPT && NAPT_SPI_BRIDGE

#include "hal.h"
#include "gpio.h"
#include "dmad.h"
#include "spi.h"
#include "flash.h"
#include "hi_spi.h"
#include "spi_bridge_master.h"
#include "skbuf.h"


PRIVATE atcspi200_reg_p	 spi_dev;
/*
#define SPI3_OUTPUT_CHANNEL_CTL	 	0x14000044
#define SPI3_OUTPUT_CHANNEL_SRC_REG	 0x14000048
#define SPI3_OUTPUT_CHANNEL_DST_REG	 0x1400004c
#define SPI3_OUTPUT_CHANNEL_DATA_LEN 		0x14000050
*/
#define SPI3_OUTPUT_CHANNEL_CTL	 		(0x14000044+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_SRC_REG	 	(0x14000048+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_DST_REG	 	(0x1400004c+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_DATA_LEN 	(0x14000050+0x14*DMAD_CHANNEL_OUTPUT_SPI3)
#define SPI3_OUTPUT_CHANNEL_LINK	 	(0x14000054+0x14*DMAD_CHANNEL_OUTPUT_SPI3)

#define DMA_CHANNEL_TIMER_TMO_CONFIG	(0x14000010+0x4*DMAD_CHANNEL_OUTPUT_SPI3)
#define DMA_CHANNEL_TIMER_ITVL_CONFIG	(0x14000038)

PASRAM_ZI  static u32  RegCmdPort; //global variable 
PASRAM_ZI  static u32 RegDctrl;
PASRAM_ZI  static u32 RegIntSt;
PASRAM_ZI  static u32  u32FakeData;
#define MAX_DMA_CHIAN_NUM 80  //max transfer 20 chian blocks
#define dma_chain_block_size 500 
#define SPI3_TRANSFER_END_IRQ  1
//PRIVATE DTCM_ZI spi_handler_p spi_int_handler;
DTCM_ZI hal_semaphore_t spi3_sem;

static NO_FLASH_IRQ_FUNC  void Atbm_Spi3_Isr()
{
	u32 status_reg;

	status_reg = spi_dev->IntSt;
	//DBG_Printf("Atbm_Spi3_Isr status_reg = 0x%x\n", status_reg);
	spi_dev->IntSt= status_reg;
	if(status_reg&0x10)
	{
	hal_post_semaphore_in_isr(&spi3_sem);
	}
	//spi_int_handler(status_reg);
}

FLASH_FUNC int Atbm_spi3Output_Irq_init(void *pCallback)
{
	hal_register_isr(DEV_INT_NUM_SPI3, Atbm_Spi3_Isr,NULL);
	/* Enable interupt */
	hal_global_int_en(DEV_INT_NUM_SPI3);
	iot_printf("Atbm_spi3Output_Irq_init\n");

	if(hal_create_semaphore(&spi3_sem, 0, 1) == HAL_FAILURE){
		iot_printf("spi3 creat_semaphore fail\n");
		return HAL_FAILURE;
	}
	//spi_int_handler = pCallback;
	return HAL_SUCCESS;
}

NO_FLASH_OS_FUNC void Atbm_WaitIntr_SPI3End(UINT32 channel,int dir)
{
	hal_pend_semaphore(&spi3_sem,HAL_SUSPEND);
	//Atomic_ClearUint32(&DMA_ReqFlag,BIT(channel));
}
uint8 HAL_SPI_write_dma_chain(uint8 dmamode, uint8 *outdata,uint32 outlen,uint8 *indata, uint32 inlen);

#define NO_CPY 0

#define base_memcpy_in_sram 	memcpy
#define base_memcpy32_in_sram    memcpy

bool need_callback = 0;
u32 rx_time_stamp = 0;/*us*/
u32 tx_time_stamp = 0;
bool spi_task_stat_input_ready =0;
bool spi_task_stat_output_ready =0;
hal_bh_t test_bh;



PASRAM_SHARE	u8 SRAMcmdbuff[8];
int g_etf_flash_burning_SlaveConfig = 0;
//u32 g_usb_spi_DataLen = 0;
#if NO_CPY
PASRAM_SHARE u8	g_usb_spi_flashBuff[64];
u8 *g_pSpiBuff = &g_usb_spi_flashBuff[0];
#else
u8	g_usb_spi_flashBuff[2100];
u8 *g_pSpiBuff = &g_usb_spi_flashBuff[3];
#endif  
const u8 g_ResetChipCmd[]= {0x5a, 0x00, 0x74, 0x00, 0x10, 0x16, 0x01, 0x00, 0x00, 0x00};
const u8 g_SlaveConfigCmd[] ={0x00, 0x00, 0x5a, 0x00, 0x10, 0x00, 0xc0, 0x16, 0x8c, 0x07, 0x02, 0x00};

void ITCM HiSpi_DMA_IrqHandler(unsigned state);
void OS_TaskSpi();
u32 HiSpi_InputFlag();
uint8 HAL_SPI_write_read_dma(uint8 dmamode, uint8 *outdata,uint32 outlen,uint8 *indata, uint32 inlen);
extern void Console_SetPolling(int Polling);
extern void HAL_SPI_Init_Slave();
extern uint32 ITCM HAL_TIME_MS();
extern void  HI_SPI_Slave_Check();
extern u32 ITCM  HI_SPI_Slave_WaitEnd_GetRxBuffer();
extern void HiSpi_ProgramInput(HI_SPI_MSG_HDR *pBuf);
extern void lmac_Wait(uint32 delay_in_us);
extern int TargetSpi_read_reg32( u32 addr, u32 *value);
extern int TargetSpi_write_reg32( u32 addr, u32 value);

int32 HAL_SPI_Clock_Freq_Set(uint32 clk_freq/*Clock Frequency: i.e. 1*MHz*/)
{
	uint32 SCLK_DIV_Val;
	
	if(clk_freq == CPE_SPI_EXT_CLK)
		SCLK_DIV_Val = 0xff;
	else
		SCLK_DIV_Val = (CPE_SPI_EXT_CLK/clk_freq)/2 - 1;
	//div = (SCLK_DIV_Val + 1) * 2, if SCLK_DIV_Val = 0xff, don't divide clock
	DBG_Printf("[SPI] Clock Val:%d\n", SCLK_DIV_Val);
	spi_dev->RegTiming =
		ATCSPI200_PREPARE(REGTIMING, CS_CLK,	0) |
		ATCSPI200_PREPARE(REGTIMING, CSHT, 	   0) |
		ATCSPI200_PREPARE(REGTIMING, SCLK_DIV, SCLK_DIV_Val);
	DBG_Printf("[SPI] Clock Reg:0x%x\n", spi_dev->RegTiming);

	//master clock fix 40M
	HW_WRITE_REG_BIT(0x16100010,21,18,CLOCK_40M);
	return 1;
}

void HAL_SPI_Select_Master_Location(enum SPI_NO spi_no, uint32 spi_cs_config,uint32 spi_pin_group)
{
	//0x17400000[0] SPI3 location_sel
	//	HW_WRITE_REG_BIT(0x17400000,0,0,1);

	//uiRegValue=HW_READ_REG(0x17400000);	
	//DBG_Printf("spi3 init 0x%x\n", uiRegValue);

	/*	
	spi3_position   17400088  23  21
	spi4_position   17400088  26  24
	spi5_position   17400088  29  27
	*/

	//step1 IO mask    	  		  
	// 0x17400000[0] 	  SPI3 location_sel
	//HW_WRITE_REG_BIT(0x17400000,0,0,1);
	HW_WRITE_REG_BIT(0x1610010c,5,5, 1);    //SPI int mask
	
   // HW_WRITE_REG_BIT(0x17400088,23,21, 0); //spi select reset to default.  
   // HW_WRITE_REG_BIT(0x17400088,26,24, 1); //spi select reset to default. 
  //  HW_WRITE_REG_BIT(0x17400088,29,27, 2); //spi select reset to default.  

    DBG_Printf("spi spi_pin_group:%d, spi_no:%d cs:%d\n", spi_pin_group, spi_no, spi_cs_config);

	if(spi_pin_group0 == spi_pin_group){
    
		if(spi_no == spi3)
		{
			HW_WRITE_REG_BIT(0x17400088,23,21, 0); //spi select.   			
		}
		else  if(spi_no == spi4)
		{        
			HW_WRITE_REG_BIT(0x17400088,26,24, 0); //spi select.   		
			HW_WRITE_REG_BIT(0x17400088,23,21, 1); //spi select.  //spi3 priority high than spi4 on SPI master0
		}
		else if(spi_no == spi5)
		{
			HW_WRITE_REG_BIT(0x17400088,29,27, 0); //spi select.   
			HW_WRITE_REG_BIT(0x17400088,23,21, 2); //spi select.  //spi3 priority high than spi4 on SPI master0		
		}
		else{}; 
		gpio_set_pin_func(GPIO0,SPI3_FUNC);  //---CLK
		gpio_set_pin_func(GPIO1,SPI3_FUNC);  //---MISO
		gpio_set_pin_func(GPIO2,SPI3_FUNC);  //---MOSI
		if(spi_cs_config == hardware)
		{
			DBG_Printf("SPI_CS_Config == hardware\n");
			gpio_set_pin_func(GPIO3,SPI3_FUNC);  //---CS
		}else
		{
			DBG_Printf("SPI_CS_Config == software\n");
			gpio_set_pin_func(GPIO3, GPIO_FUNC);   //---CS
			gpio_output_config(GPIO3);
			gpio_output_value(GPIO3, 1);   //---CS
		}
	}else if(spi_pin_group1 == spi_pin_group){
		if(spi_no == spi3)
		{
			HW_WRITE_REG_BIT(0x17400088,23,21, 1); //spi select.   			
		}else  if(spi_no == spi4)
		{        
			HW_WRITE_REG_BIT(0x17400088,26,24, 1); //spi select.   			
		}else if(spi_no == spi5)
		{
			HW_WRITE_REG_BIT(0x17400088,29,27, 1); //spi select.   
			HW_WRITE_REG_BIT(0x17400088,26,24, 2); //spi select.  
		}else{};

		gpio_set_pin_func(GPIO18,SPI3_FUNC);  //---CLK
		gpio_set_pin_func(GPIO19,SPI3_FUNC);  //---MISO
		gpio_set_pin_func(GPIO16,SPI3_FUNC);  //---MOSI
		if(spi_cs_config == hardware)
		{
			DBG_Printf("SPI_CS_Config == hardware\n");
			gpio_set_pin_func(GPIO17,SPI3_FUNC);  //---CS
		}else
		{
			DBG_Printf("SPI_CS_Config == software\n");
			gpio_set_pin_func(GPIO17, GPIO_FUNC);   //---CS
			gpio_output_config(GPIO17);
			gpio_output_value(GPIO17, 1);   //---CS
		}
	}else if(spi_pin_group2 == spi_pin_group){
		if(spi_no == spi3)
		{
			HW_WRITE_REG_BIT(0x17400088,23,21, 2); //spi select.   			
		}
		else  if(spi_no == spi4)
		{        
			HW_WRITE_REG_BIT(0x17400088,26,24, 2); //spi select.   //swap
			HW_WRITE_REG_BIT(0x17400088,29,27, 1); //spi select.   
		}
		else if(spi_no == spi5)
		{
			HW_WRITE_REG_BIT(0x17400088,29,27, 2); //spi select.   			
		}
		else{};
		gpio_set_pin_func(GPIO20,SPI3_FUNC);  //---CLK
		gpio_set_pin_func(GPIO21,SPI3_FUNC);  //---MISO
		gpio_set_pin_func(GPIO22,SPI3_FUNC);  //---MOSI
		if(spi_cs_config == hardware)
		{
			DBG_Printf("SPI_CS_Config == hardware\n");
			gpio_set_pin_func(GPIO23, SPI3_FUNC);  //---CS
		}else
		{
			DBG_Printf("SPI_CS_Config == software\n");
			gpio_set_pin_func(GPIO23, GPIO_FUNC);  //---CS
			gpio_output_config(GPIO23);
			gpio_output_value(GPIO23, 1);  //---CS
		}
	}else if(spi_pin_group3 == spi_pin_group){
		if(spi_no == spi3)
		{
			HW_WRITE_REG_BIT(0x17400088,23,21, 3); //spi select.   			
		}else  if(spi_no == spi4)
		{        
			HW_WRITE_REG_BIT(0x17400088,26,24, 3); //spi select.   			
		}else if(spi_no == spi5)
		{
			HW_WRITE_REG_BIT(0x17400088,29,27, 3); //spi select.   			
		}else{};  
		gpio_set_pin_func(GPIO27,SPI3_FUNC);  //---CLK
		gpio_set_pin_func(GPIO28,SPI3_FUNC);  //---MISO
		gpio_set_pin_func(GPIO29,SPI3_FUNC);  //---MOSI

		if(spi_cs_config == hardware)
		{
			DBG_Printf("SPI_CS_Config == hardware\n");
			gpio_set_pin_func(GPIO30,SPI3_FUNC);  //---CS
		}else
		{
			DBG_Printf("SPI_CS_Config == software\n");
			gpio_set_pin_func(GPIO30, GPIO_FUNC);  //---CS
			gpio_output_config(GPIO30);
			gpio_output_value(GPIO30, 1);  //---CS
		}
	} else if(spi_pin_group4 == spi_pin_group){
		if(spi_no == spi3)
		{
			HW_WRITE_REG_BIT(0x17400088,23,21, 4); //spi select.   			
		}else  if(spi_no == spi4)
		{        
			HW_WRITE_REG_BIT(0x17400088,26,24, 4); //spi select.   			
		}else if(spi_no == spi5)
		{
			HW_WRITE_REG_BIT(0x17400088,29,27, 4); //spi select.   			
		}else{};    
		gpio_set_pin_func(GPIO31,SPI3_FUNC);  //---CLK
		gpio_set_pin_func(GPIO32,SPI3_FUNC);  //---MISO
		gpio_set_pin_func(GPIO33,SPI3_FUNC);  //---MOSI

		if(spi_cs_config == hardware)
		{
			DBG_Printf("SPI_CS_Config == hardware\n");
			gpio_set_pin_func(GPIO34,SPI3_FUNC);  //---CS
		}else
		{
			DBG_Printf("SPI_CS_Config == software\n");
			gpio_set_pin_func(GPIO34, GPIO_FUNC);  //---CS
			gpio_output_config(GPIO34);
			gpio_output_value(GPIO34, 1);  //---CS
		}
	}else if(spi_pin_group5 == spi_pin_group){
		if(spi_no == spi3)
		{
			HW_WRITE_REG_BIT(0x17400088,23,21, 5); //spi select.			
		}else  if(spi_no == spi4)
		{		 
			HW_WRITE_REG_BIT(0x17400088,26,24, 5); //spi select.			
		}else if(spi_no == spi5)
		{
			HW_WRITE_REG_BIT(0x17400088,29,27, 5); //spi select.			
		}else{};	
		gpio_set_pin_func(GPIO35,SPI3_FUNC);  //---CLK
		gpio_set_pin_func(GPIO36,SPI3_FUNC);  //---MISO
		gpio_set_pin_func(GPIO24,SPI3_FUNC);  //---MOSI

		if(spi_cs_config == hardware)
		{
			DBG_Printf("SPI_CS_Config == hardware\n");
			gpio_set_pin_func(GPIO25,SPI3_FUNC);  //---CS
		}else
		{
			DBG_Printf("SPI_CS_Config == software\n");
			gpio_set_pin_func(GPIO25, GPIO_FUNC);  //---CS
			gpio_output_config(GPIO25);
			gpio_output_value(GPIO25, 1);  //---CS
		}
	}

	DBG_Printf("spi master init, base addr 0x%p\n", spi_dev);
}
void HAL_SPI_Reset(enum SPI_NO spi_no)
{
	if (spi_no == spi2) {
		DBG_Printf("spi2\n");
		spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_2;


	}
	else if (spi_no == spi3) {
		DBG_Printf("spi3\n");
		spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;
	}
	else if (spi_no == spi4) {
		DBG_Printf("spi4\n");
		spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_4;

	}
	else if (spi_no == spi5) {
		DBG_Printf("spi5\n");
		spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_5;

	}
	else {
		return;
	}

	spi_dev->Ctrl = ATCSPI200_PREPARE(CTRL, SPIRST, 1);
}

void HAL_SPI_Init_Master(void)
{
	uint32	uiRegValue=0;
	uint32 spi_no = spi3;

	//SPI3 Base Address
	HAL_SPI_Reset(spi_no);
	//Set GPIO PIN
	HAL_SPI_Select_Master_Location(spi_no, hardware, spi_pin_group3);

	HW_WRITE_REG_BIT(0x161010A4, 0, 0, 1);

	//enable clock
	uiRegValue = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, uiRegValue|PWR_SMU_CLK_SPI3_EN);

	//DBG_Printf("[SPI] spi3 init, base addr 0x%x\n", spi_dev);
	if(need_callback)
		Atbm_Dma_init(DMAD_CHANNEL_OUTPUT_SPI3,HiSpi_DMA_IrqHandler);
	else 
		Atbm_Dma_init(DMAD_CHANNEL_OUTPUT_SPI3,NULL);

	dma_dev_map(AHB_REQN_SPI3_TX,DMAD_CHANNEL_OUTPUT_SPI3);
	
	//atbm_Dma_init(DMAD_CHANNEL_INPUT_SPI3,HiSpi_DMA_IrqHandler);
	//dma_dev_map(AHB_REQN_SPI3_RX,DMAD_CHANNEL_INPUT_SPI3);
	/*****************************************************
	*Reg:		 SPI Transfer Format Register (0x10)
	*Description: This register defines the SPI transfer format.
	*******************************************************/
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
		*Description: SPI Clock Polarity.-->Idle state of SCLK, 在IDLE状态的时钟极性
					  0x0: SCLK is LOW in the idle states-->低电平
					  0x1: SCLK is HIGH in the idle states-->高电平
		*Default: 	Depends on the input pin spi_default_mode3
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, CPOL,		0) |
		/*****************************************************
		*Name:		  CPHA(Bit0)
		*Description: SPI Clock Phase.-->时钟相位
					  0x0: Sampling data at odd SCLK edges-->第一个边沿采样
					  0x1: Sampling data at even SCLK edges-->第二个边沿采样
		*Default: 	Depends on the input pin spi_default_mod3
		*******************************************************/
		ATCSPI200_PREPARE(IFSET, CPHA,		0);


	//SPI Interrupt Enable Register (0x38)
	//spi_dev->IntEn |= ATCSPI200_PREPARE(INTST, SPIEI, 1);


	/*****************************************************
	*Register:     SPI Interface Timing Register (0x40)
	*Description: This register controls the SPI interface timing for satisfying the SPI Slave interface timing requirements. 
				Only the master needs program this register.
	*Default:	Configuration dependent
	*******************************************************/
	HAL_SPI_Clock_Freq_Set(10*MHz);

#if SPI3_TRANSFER_END_IRQ
	Atbm_spi3Output_Irq_init(NULL);
#endif

	DBG_Printf("[SPI] spi_init success!\n");
}



 /**************************************************************************
 **
 ** NAME			  HiSpi_IrqHandler
 ** PARAMETERS:  priority - priority of HIF (SPI) Controller Interrupt
 ** RETURNS:		None.
 ** DESCRIPTION  This is the interrupt handler for HIF (SPI) Controller Interrupt
 **
 **************************************************************************/
NORELOC  void ITCM HiSpi_DMA_IrqHandler(unsigned status_reg)
{
	if (BIT(DMAD_CHANNEL_INPUT_SPI+16) & status_reg)
	{
		spi_task_stat_input_ready = 1;
		//DBG_Printf("HIF_INT_INPUTP\n");
		hal_raise_bh(&test_bh);
	}
	if (BIT(DMAD_CHANNEL_OUTPUT_SPI3+16) & status_reg)
	{
		spi_task_stat_output_ready = 1;
		//DBG_Printf("HIF_INT_OUTP\n");
	}
}



extern int g_etf_flash_burning_SlaveConfig;



void Hal_SPI_Slave_config()
{
	if (g_etf_flash_burning_SlaveConfig == 0)
	{
		g_etf_flash_burning_SlaveConfig = 1;
		memcpy(g_usb_spi_flashBuff,g_SlaveConfigCmd,sizeof(g_SlaveConfigCmd));			
		HAL_SPI_write_read_dma(TRAMODE_WRonly,&g_usb_spi_flashBuff[2], 10,NULL,0);
		hal_sleep(10);
	}

}


 int TargetSpi_write_data(u8 *dwData, int len)
{


	//0x51+dummy+data which length depends on HOST
	u8 cmdbuff[2]={0x51, 0};
	u8 *Indata = NULL;
	int ret = 0;
	int status = 0;

	Indata =(u8 *) g_pSpiBuff;
	if (!Indata) {
		DBG_Printf("%s: can't allocate bootloader buffer.\n", __func__);
		ret = -1;
		goto error;
	}	
	base_memcpy_in_sram(Indata, cmdbuff, sizeof(cmdbuff));
	base_memcpy_in_sram(Indata + sizeof(cmdbuff), dwData, len);	

	HAL_SPI_write_read_dma(TRAMODE_WRonly,Indata, len +  sizeof(cmdbuff),NULL,0);

error:
	return ret;
}

 int spi_reset_cpu()
{
	//0x51+dummy+data which length depends on HOST
	u8 cmdbuff[6]={0xaa, 0, 0, 0xaa, 0, 0};
	int ret = 0;
	
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], cmdbuff, 6);
	HAL_SPI_WriteBytesEx2((uint8*)g_pSpiBuff, 6);

	return ret;
}
/*
tx format :
|TXDATA|inputflag(8bit)|outputflag(8bit)|

 */
 int SPI_channel_data_write(const u8 *dwData,	size_t buf_len)
{
	int ret;
	//int status = 0;
	
	while(1){
		
		//dwData[buf_len-2] = HiSpi_InputFlag()&0xff;
		
		//ret = TargetSpi_write_data_nocopy((dwData) , buf_len);
		ret = TargetSpi_write_data((u8*)(dwData) , buf_len);
		if (ret)
		{
			DBG_Printf("%s,error :[%d]\n",__func__, ret);
		}
		//status = spi_read_status();
		/*
		if (status & BIT(17))
		{	
			DBG_Printf("%s,spi overrun error :[%x]\n",__func__, status);
			DBG_Printf("%s,spi ret:%d\n",__func__, ret);
			lmac_Wait(1000);
			//goto retry;
		}
		else {
			break;
		}
		*/
		break;
	}
	return ret;
}

uint8 HAL_SPI_read_write_byte(uint8 data)
{
	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, 0);

	//spi_dev->RegDCtrl  = ATCSPI200_PREPARE(REGDCTRL, TRAMODE,   0x01) | ATCSPI200_PREPARE(REGDCTRL, WCNT, len-1);
	spi_dev->RegCPort = 7;

	//while((ATCSPI200_GET_FIELD(spi_dev->St, ST, TXFEM)) == 0);//tx empty
	spi_dev->RegDPort = data;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	while ((ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFEM)));
	
	//iot_printf("ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE) %d\n",ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE));
	if(ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE))
	data = spi_dev->RegDPort;
	else
	data = 0xff;
	return data;
}
/*
#define TRAMODE_WRnRD      0x0//write read at the same time 
#define TRAMODE_WRonly     0x1
#define TRAMODE_RDonly     0x2
#define TRAMODE_WR_RD      0x3//Write, Read
#define TRAMODE_RD_WR      0x4//Read, Write
*/
uint8 HAL_SPI_write_read_buffer(uint8 dmamode, uint8 *outdata,uint32 outlen,uint8 *indata, uint32 inlen)
{
	u32 tmp;
	int i;
	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;
	
	if(dmamode==TRAMODE_WRonly)
		inlen = 1;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, dmamode);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, outlen-1);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, inlen-1);
	//spi_dev->Ctrl = 1<<ATCSPI200_CTRL_RXDMAEN_OFFSET |
	//				(2 << ATCSPI200_CTRL_TXFTH_OFFSET);

	spi_dev->RegCPort = 7;

	//while((ATCSPI200_GET_FIELD(spi_dev->St, ST, TXFEM)) == 0);//tx empty
	//spi_dev->RegDPort = data;
	if(outdata != NULL)  //no SPI write, RD only
	{
		uint8 * t_ptr_start = (UINT8 *)outdata;	
		uint8 * t_ptr_end = ((UINT8 *)outdata) + outlen;
		spi_dev->RegDPort = *(t_ptr_start++);

		//DBG_Printf("HAL_SPI_write_read_buffer WR++ %x\n",outlen);
		while(t_ptr_end - t_ptr_start){
			tmp = CPE_SPI_TX_FIFO_SIZE- ATCSPI200_GET_FIELD(spi_dev->St, ST, TXFVE);
			for (i = 0; i < tmp; i++) { //CPE_SPI_TX_FIFO_SIZE - Number of valid entries in the Transmit FIFO

				if(t_ptr_start < t_ptr_end){
					//FLASH_TRACE("SPI_TX: [0x%x]\n",*t_ptr_start);
					spi_dev->RegDPort = *(t_ptr_start++);
				}
				else {
					break;
				}
			}
		}

		//DBG_Printf("HAL_SPI_write_read_buffer WR-- %x\n",indata);
		while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));
	}
	
	//DBG_Printf("HAL_SPI_write_read_buffer SPIBSY1-- %x\n",indata);
	if(dmamode==TRAMODE_WRonly)
		return 0;

	while ((ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFEM)));
	
	//iot_printf("ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE) %d\n",ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE));
	u32 spi_rx_len = inlen;
	while(spi_rx_len){
		if ((spi_dev->St & ATCSPI200_ST_RXFEM_MASK)==0){
			*(indata) = spi_dev->RegDPort;					
			//FLASH_TRACE("SPI_RX: [0x%x]\n",*(r_ptr));
			indata++;
			spi_rx_len--;
		}
	}
	return inlen;
}
//write dma , read sw
uint8 HAL_SPI_write_read_dma(uint8 dmamode, uint8 *outdata,uint32 outlen,uint8 *indata, uint32 inlen)
{
	u32 tmp;
	int i;
	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;

	if(dmamode==TRAMODE_WRonly)
		inlen = 1;


	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, dmamode);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, outlen-1);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, inlen-1);
	spi_dev->Ctrl = 1<<ATCSPI200_CTRL_TXDMAEN_OFFSET |
					(4 << ATCSPI200_CTRL_TXFTH_OFFSET);
	spi_dev->IntEn = 0;


	u32 dma_control = DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_INC             |
						DMA_CH_CTRL_DSTADDR_FIX             |
						DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_OUTPUT_SPI3)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;
	//0x229202d
	//DBG_Printf("[SPI] [DMA] DATA_LEN %d\n", outlen);
	//dump_mem(pWriteDataBody, 100);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_SRC_REG, outdata);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DST_REG, &spi_dev->RegDPort);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DATA_LEN, outlen);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_CTL, dma_control);


	spi_dev->RegCPort = 7;

	//while((ATCSPI200_GET_FIELD(spi_dev->St, ST, TXFEM)) == 0);//tx empty
	//spi_dev->RegDPort = data;
	/*uint8 * t_ptr_start = (UINT8 *)outdata;	
	uint8 * t_ptr_end = ((UINT8 *)outdata) + outlen;
	spi_dev->RegDPort = *(t_ptr_start++);

	//DBG_Printf("HAL_SPI_write_read_buffer WR++ %x\n",outlen);
	while(t_ptr_end - t_ptr_start){
		tmp = CPE_SPI_TX_FIFO_SIZE- ATCSPI200_GET_FIELD(spi_dev->St, ST, TXFVE);
		for (i = 0; i < tmp; i++) { //CPE_SPI_TX_FIFO_SIZE - Number of valid entries in the Transmit FIFO

			if(t_ptr_start < t_ptr_end){
				//FLASH_TRACE("SPI_TX: [0x%x]\n",*t_ptr_start);
				spi_dev->RegDPort = *(t_ptr_start++);
			}
			else {
				break;
			}
		}
	}*/
 	if(!need_callback){
		Atbm_WaitIntr_End(DMAD_CHANNEL_OUTPUT_SPI3,0);
	}
	/*else {
		if(outlen < 8){
			while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY))
			{
				//DBG_Printf("[SPI] warning, spi is not avtive 2\n"); 
			}
		}
	} */
	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	//DBG_Printf("HAL_SPI_write_read_buffer WR-- %x\n",indata);	
	if(dmamode==TRAMODE_WRonly)
		return 0;

	while ((ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFEM)));
	
	//iot_printf("ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE) %d\n",ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE));
	u32 spi_rx_len = inlen;
	while(spi_rx_len){
		if ((spi_dev->St & ATCSPI200_ST_RXFEM_MASK)==0){
			*(indata) = spi_dev->RegDPort;					
			//FLASH_TRACE("SPI_RX: [0x%x]\n",*(r_ptr));
			indata++;
			spi_rx_len--;
		}
	}

	return inlen;
}


u32 spi_read_status()
{
	//0x05+dummy+[32bits status register]
   // int ret;
	u8 cmdbuff[6] = { 0x05, 0, 0, 0, 0, 0 };
	int status = 0;
	int i;
	u8 outbuff[6];
	//HAL_SPI_WriteReadBytes(cmdbuff, sizeof(cmdbuff), &status, sizeof(status));

	//gpio_set_pin_func(GPIO23,GPIO_FUNC);
	gpio_output_value(GPIO23, 0); //cs
	for (i = 0; i < 6; i++) {
		outbuff[i] = HAL_SPI_read_write_byte(cmdbuff[i]);
	}
	gpio_output_value(GPIO23, 1);
	iot_printf("spi_read_status1\n");
	dump_mem(outbuff, 6);
	memcpy(&status, &outbuff[2], 4);



	gpio_output_value(GPIO23, 0); 
	HAL_SPI_write_read_buffer(TRAMODE_WR_RD,cmdbuff,2,outbuff,4);
	gpio_output_value(GPIO23, 1);
	iot_printf("spi_read_status2\n");
	dump_mem(outbuff, 4);

	gpio_output_value(GPIO23, 0); 
	HAL_SPI_write_read_dma(TRAMODE_WR_RD,cmdbuff,2,outbuff,4);
	gpio_output_value(GPIO23, 1);
	iot_printf("spi_read_status3\n");
	dump_mem(outbuff, 4);

	
	// base_memcpy_in_sram(&status, &outBuff[0], sizeof(int));
	 //UI_Printf(pTargetUsbSpi->Target, "Read data(Hex):0x%x\n", status);
	return status;
}




void spi_start_cpu()
{
	u32 value=0;
	//3.	配置CPU从EILM执行.配置default_ivb_reg_enable（0x1610102c[0]）为1， ilm_boot_reg（0x1610102c[1]）为1， default_ivb_reg（0x1610102c[31：16]）为1
	TargetSpi_read_reg32(0x1610102c, &value);
	value &= ~(0xffff0000);
	value |= BIT(16);
	value |= BIT(1) | BIT(0);
	TargetSpi_write_reg32(0x1610102c, 0x1000f);
	while(1)
	{
		TargetSpi_read_reg32( 0x1610102c, &value);
		if (value & BIT(16))
			break;
		lmac_Wait(5000);
	}
	spi_reset_cpu();
	//TargetSpi_write_reg32(0x16100074, 0x1);
	
	g_etf_flash_burning_SlaveConfig = 0;
	DBG_Printf("reset chip cmd here, g_etf_flash_burning_SlaveConfig=0\n");
}
 int TargetSpi_write_memory( u32 addr, u8 *buffer,int len)
{

	int ret;
	u8 memory_write_cmdbuff[2]={0x5a, 0};
	
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], memory_write_cmdbuff, 2);
	base_memcpy32_in_sram((void *)&g_pSpiBuff[2], &addr, sizeof(u32));
	base_memcpy32_in_sram((void *)&g_pSpiBuff[6], buffer, len);
	//dump_mem(wrcmdbuff,len+6);
	HAL_SPI_write_read_dma(TRAMODE_WRonly,(uint8 *)g_pSpiBuff, len+6,NULL,0);

	return 0;
}

int TargetSpi_read_reg32( u32 addr, u32 *value)
{
	int ret=0;
	u8 cmdbuff[2]={0x5a, 0};
	u8 outBuff[4] = {0};

	//step1	
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[2], &addr, sizeof(u32));
	
	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteBytesEx2(g_pSpiBuff, 6);
	
	HAL_SPI_write_read_buffer(TRAMODE_WRonly,(uint8 *)g_pSpiBuff,6,NULL,1);
	gpio_output_value(GPIO23, 1);

	//step2	
	memset(&cmdbuff[0], 0, sizeof(cmdbuff));
	cmdbuff[0] = 0x5b;
	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteReadBytes(cmdbuff, 2, outBuff, sizeof(outBuff));
	
	HAL_SPI_write_read_buffer(TRAMODE_WR_RD,cmdbuff,2,outBuff,4);
	gpio_output_value(GPIO23, 1);

	base_memcpy_in_sram(value, &outBuff[0], sizeof(int));
	//UI_Printf(pTargetUsbSpi->Target, "Read data(Hex):0x%x\n", status);
	return ret;

}

int TargetSpi_write_reg32( u32 addr, u32 value)
{
	int ret;
	u8 cmdbuff[2]={0x5a, 0};
	u8 outBuff[16] = {0};
	
	//gpio_set_pin_func(23,SPI3_FUNC);
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[2], &addr, sizeof(u32));
	base_memcpy_in_sram((void *)&g_pSpiBuff[6], &value, sizeof(u32));

	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteBytesEx2(g_pSpiBuff, 10);
	HAL_SPI_write_read_buffer(TRAMODE_WRonly,(uint8 *)g_pSpiBuff,10,NULL,1);
	gpio_output_value(GPIO23, 1);

	return 0;
}

int TargetSpi_read_reg32_dma( u32 addr, u32 *value)
{
	int ret=0;
	u8 cmdbuff[2]={0x5a, 0};
	u8 outBuff[4] = {0};

	//step1	
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[2], &addr, sizeof(u32));
	
	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteBytesEx2(g_pSpiBuff, 6);
	
	HAL_SPI_write_read_dma(TRAMODE_WRonly,(uint8 *)g_pSpiBuff,6,NULL,1);
	gpio_output_value(GPIO23, 1);

	//step2	
	memset(&cmdbuff[0], 0, sizeof(cmdbuff));
	cmdbuff[0] = 0x5b;
	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteReadBytes(cmdbuff, 2, outBuff, sizeof(outBuff));
	
	HAL_SPI_write_read_dma(TRAMODE_WR_RD,cmdbuff,2,outBuff,4);
	gpio_output_value(GPIO23, 1);

	base_memcpy_in_sram(value, &outBuff[0], sizeof(int));
	//UI_Printf(pTargetUsbSpi->Target, "Read data(Hex):0x%x\n", status);
	return ret;

}

int TargetSpi_write_reg32_dma( u32 addr, u32 value)
{
	int ret;
	int j,k;
	u8 cmdbuff[2]={0x5a, 0};
	u8 outBuff[16] = {0};
	int i = 0;
	u32 dbgclk;
	//gpio_set_pin_func(GPIO23,SPI3_FUNC);
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[2], &addr, sizeof(u32));
	base_memcpy_in_sram((void *)&g_pSpiBuff[6], &value, sizeof(u32));
	g_pSpiBuff[10] =0xff;
	g_pSpiBuff[11] =0x55;
	value = value+10;
	addr = addr + 4;
	base_memcpy_in_sram((void *)&g_pSpiBuff[12], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[14], &addr, sizeof(u32));
	base_memcpy_in_sram((void *)&g_pSpiBuff[18], &value, sizeof(u32));
	g_pSpiBuff[23] =0x55;
	g_pSpiBuff[22] =0xff;

	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteBytesEx2(g_pSpiBuff, 10);

	for(i = 0; i<24; i++)
	{
		DBG_Printf("%x ", g_pSpiBuff[i]);
	}
	DBG_Printf("\n");
	dbgclk=HW_READ_REG(0x16100010);
	DBG_Printf("0x16100010 = 0x%x\n", dbgclk);

	//dmac_test_unit((uint8 *)g_pSpiBuff,24);
	g_pSpiBuff[498]= 0xff;
	g_pSpiBuff[497]= 0xff;
	g_pSpiBuff[496]= 0xff;

	g_pSpiBuff[998]= 0xff;
	g_pSpiBuff[997]= 0xff;
	g_pSpiBuff[996]= 0xff;

	g_pSpiBuff[1498]= 0xff;
	g_pSpiBuff[1497]= 0xff;
	g_pSpiBuff[1496]= 0xff;

	g_pSpiBuff[1998]= 0xff;
	g_pSpiBuff[1997]= 0x55;
	g_pSpiBuff[1996]= 0xff;

	g_pSpiBuff[1995]= 0x0c;
	g_pSpiBuff[1994]= 0x1f;
	g_pSpiBuff[1993]= 0x47;
	g_pSpiBuff[1992]= 0x55;

	g_pSpiBuff[2099]= 0xff;
	g_pSpiBuff[2098]= 0xff;
	g_pSpiBuff[2097]= 0xff;
	g_pSpiBuff[2096]= 0xff;

	g_pSpiBuff[2095]= 0x0c;
	g_pSpiBuff[2094]= 0x1f;
	g_pSpiBuff[2093]= 0x47;
	g_pSpiBuff[2092]= 0x55;
	HAL_SPI_write_dma_chain(TRAMODE_WRonly,(uint8 *)g_pSpiBuff,2100,NULL,1);
	#if 0
	for(j = 0; j< 100; j++)
	{
		k = k +j;
	}
	#endif
	//gpio_output_value(GPIO23, 1);
	DBG_Printf("TargetSpi_write_reg32_dma ret \n");
	return 0;
}

uint8 HAL_SPI_write_read_dma_timeout(uint8 dmamode, uint8 *outdata,uint32 outlen,uint8 *indata, uint32 inlen)
{
	u32 tmp;
	int i;
	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;

	if(dmamode==TRAMODE_WRonly)
		inlen = 1;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, dmamode);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, outlen-1);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, inlen-1);
	spi_dev->Ctrl = 1<<ATCSPI200_CTRL_TXDMAEN_OFFSET |
					(4 << ATCSPI200_CTRL_TXFTH_OFFSET);
	spi_dev->IntEn = 0;

	u32 dma_control = DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_INC             |
						DMA_CH_CTRL_DSTADDR_FIX             |
						DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_OUTPUT_SPI3)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;

	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_SRC_REG, outdata);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DST_REG, &spi_dev->RegDPort);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DATA_LEN, outlen*2);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_CTL, dma_control);

	spi_dev->RegCPort = 7;

	if(!need_callback){
		Atbm_WaitIntr_End(DMAD_CHANNEL_OUTPUT_SPI3,0);
	}

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	//DBG_Printf("HAL_SPI_write_read_buffer WR-- %x\n",indata);	
	if(dmamode==TRAMODE_WRonly)
		return 0;

	while ((ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFEM)));
	
	//iot_printf("ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE) %d\n",ATCSPI200_GET_FIELD(spi_dev->St, ST, RXFVE));
	u32 spi_rx_len = inlen;
	while(spi_rx_len){
		if ((spi_dev->St & ATCSPI200_ST_RXFEM_MASK)==0){
			*(indata) = spi_dev->RegDPort;
			//FLASH_TRACE("SPI_RX: [0x%x]\n",*(r_ptr));
			indata++;
			spi_rx_len--;
		}
	}

	return inlen;
}

int TargetSpi_write_reg32_dma_timeout( u32 addr, u32 value)
{
	int ret;
	int j,k;
	u8 cmdbuff[2]={0x5a, 0};
	u8 outBuff[16] = {0};
	int i = 0;
	u32 dbgclk;
	//gpio_set_pin_func(GPIO23,SPI3_FUNC);
	base_memcpy_in_sram((void *)&g_pSpiBuff[0], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[2], &addr, sizeof(u32));
	base_memcpy_in_sram((void *)&g_pSpiBuff[6], &value, sizeof(u32));
	g_pSpiBuff[10] =0xff;
	g_pSpiBuff[11] =0x55;
	value = value+10;
	addr = addr + 4;
	base_memcpy_in_sram((void *)&g_pSpiBuff[12], cmdbuff, 2);
	base_memcpy_in_sram((void *)&g_pSpiBuff[14], &addr, sizeof(u32));
	base_memcpy_in_sram((void *)&g_pSpiBuff[18], &value, sizeof(u32));
	g_pSpiBuff[23] =0x55;
	g_pSpiBuff[22] =0xff;

	gpio_output_value(GPIO23, 0);
	//HAL_SPI_WriteBytesEx2(g_pSpiBuff, 10);

	for(i = 0; i<24; i++)
	{
		DBG_Printf("%x ", g_pSpiBuff[i]);
	}
	DBG_Printf("\n");
	dbgclk=HW_READ_REG(0x16100010);
	DBG_Printf("0x16100010 = 0x%x\n", dbgclk);

	HAL_SPI_write_read_dma_timeout(TRAMODE_WRonly,(uint8 *)g_pSpiBuff,24,NULL,1);

	DBG_Printf("TargetSpi_write_reg32_dma_timeout ret \n");
	return 0;
}
//#define TEST_LEN 400
/*
NOTE:
this is SPI test , SPI3/SPI3 in one EVB
SPI3(master) send, SPI2(slave) receive; 
Master gpio 			slave gpio
 Io20				 io16
 Io21				 io17
 Io22				 io18
 Io23				 io19
*/
static uint32 regdata_buffer[TEST_LEN/4+8];
u32 partner_slave_need_flag=PARNTER_SLAVE_FLAG_INIT;
u32 my_slave_havedone_flag=PARNTER_SLAVE_FLAG_INIT;
bool partner_slave_have_init = 0; 
struct sk_buff_head tx_spi_task_skb_list;
struct sk_buff_head rx_spi_task_skb_list;
struct sk_buff* tx_spi_task_skb_last;
struct sk_buff* rx_spi_task_skb_last;


int SPI3_SPI2_Test(int test_case)
{
	uint32 regdata;
	uint32 regdata_wr=0x1;
	uint32 starttime_ms =0;
	uint32 nowtime_ms =0;
	uint32 cnt =0;
	//int test_case = 1;
	uint32 *regdata_buf = &regdata_buffer[4];
	uint32 smc_addr = 0x0;
	uint32 smc_addr1 = 0x0;
	uint32 smc_addr2 = 0x0;
	/*
	-----------------------bootloader_Hera_spi_mater
	Master gpio             slave gpio
     Io20                io16
     Io21                io17
     Io22                io18
     Io23                io19
     */
	//
	//Hal_SPI_Slave_config();
	//hold cpu
	//spi_reset_cpu();

	DBG_Printf("test_case=%d\n", test_case);

	starttime_ms = HAL_TIME_MS();
	memset(regdata_buffer,0x55,sizeof(regdata_buffer));
	switch(test_case){
	case 1:
		smc_addr = SRAM_ADDRESS + 0x1fffc;
		while(1){
			TargetSpi_write_reg32(smc_addr,regdata_wr);
			regdata =0;
			TargetSpi_read_reg32(smc_addr,&regdata);
			if(regdata != regdata_wr){
				DBG_Printf("spi error!!! regdata %x:%x %x\n",regdata,regdata_wr,HW_READ_REG(smc_addr));
				break;
			}
			DBG_Printf("regdata %x:%x success\n",regdata,regdata_wr);
			regdata_wr++;
			if((regdata_wr & 0xf)==0){
				nowtime_ms = HAL_TIME_MS();
				if(nowtime_ms-starttime_ms > 2000){
					cnt = regdata_wr - cnt;
					DBG_Printf("spi reg read/write 32bit test %d ms:cnt=%d\n",nowtime_ms-starttime_ms,cnt);
					cnt =regdata_wr;
					starttime_ms = nowtime_ms;
					
				}
			}
			//DBG_Printf("regdata %x:%x success\n",regdata,regdata_wr);
			hal_sleep(1);
		}
		break;
	case 16:
		smc_addr = SRAM_ADDRESS + 0x1fffc;
		smc_addr1 = SRAM_ADDRESS + 0x1ff20;
		smc_addr2 = SRAM_ADDRESS + 0x1ff24;
		while(1){
			TargetSpi_write_reg32_dma(smc_addr,regdata_wr);
			regdata =0;
			DBG_Printf("TargetSpi_write_reg32_dma ret done\n");
			//TargetSpi_read_reg32(smc_addr,&regdata);
			TargetSpi_read_reg32_dma(smc_addr,&regdata);
			if(regdata != regdata_wr){
				DBG_Printf("spi error!!! regdata %x:%x\n",regdata,regdata_wr,HW_READ_REG(smc_addr));
				break;
			}
			regdata_wr++;
			if((regdata_wr & 0xf)==0){
				nowtime_ms = HAL_TIME_MS();
				if(nowtime_ms-starttime_ms > 2000){
					cnt = regdata_wr - cnt;
					DBG_Printf("spi reg read/write 32bit test %d ms:cnt=%d\n",nowtime_ms-starttime_ms,cnt);
					cnt =regdata_wr;
					starttime_ms = nowtime_ms;
					
				}
			}
			DBG_Printf("regdata %x:%x success\n",regdata,regdata_wr);
			TargetSpi_read_reg32(smc_addr1,&regdata);
			DBG_Printf("regdata_next %x:%x success\n",regdata,regdata_wr);
			TargetSpi_read_reg32(smc_addr2,&regdata);
			DBG_Printf("regdata_next2 %x:%x success\n",regdata,regdata_wr);
			hal_sleep(100);
		}
		break;
	case 11:
		while(1){
			TargetSpi_write_reg32((u32)regdata_buf,regdata_wr);
			regdata =0;
			TargetSpi_read_reg32((u32)regdata_buf,&regdata);
			if(regdata != regdata_wr){
				DBG_Printf("spi error!!! regdata %x:%x %x\n",regdata,regdata_wr,HW_READ_REG(0x901fffc));
				break;
			}
			regdata_wr++;
			if((regdata_wr & 0xf)==0){
				nowtime_ms = HAL_TIME_MS();
				if(nowtime_ms-starttime_ms > 1000){
					cnt = regdata_wr - cnt;
					DBG_Printf("spi reg read/write 32bit test %d ms:cnt=%d\n",nowtime_ms-starttime_ms,cnt);
					cnt =regdata_wr;
					starttime_ms = nowtime_ms;
					
				}
			}
			//DBG_Printf("regdata %x:%x success\n",regdata,regdata_wr);
			hal_sleep(1);
		}
		break;
	case 2:
		DBG_Printf("spi reg read/write _memory 1600 bytes test\n");
		u8 * testslave = malloc(TEST_LEN+16);
        if(testslave == NULL)
        {
            break;
        }
	    testslave +=8;
		while(1)
		{
			regdata_buf[regdata_wr%(TEST_LEN/4)]=regdata_wr;
			TargetSpi_write_memory((u32)testslave,(u8 *)regdata_buf,TEST_LEN);
			regdata =0;
			TargetSpi_read_reg32((u32)testslave+(regdata_wr%(TEST_LEN/4))*4,&regdata);
			if(regdata != regdata_buf[regdata_wr%(TEST_LEN/4)]){
				DBG_Printf("regdata %x:%x\n",regdata,regdata_wr);
				break;
			}
			regdata_wr++;
			if((regdata_wr & 0xf)==0){
				nowtime_ms = HAL_TIME_MS();
				if(nowtime_ms-starttime_ms > 1000){
					cnt = regdata_wr - cnt;
					DBG_Printf("spi write_memory test %d ms:cnt=%d throughput %d Kpbs\n",nowtime_ms-starttime_ms,cnt,cnt*1600*8/2/(nowtime_ms-starttime_ms));
					cnt =regdata_wr;
					starttime_ms = nowtime_ms;
					
				}
			}
			hal_sleep(1);
		}
		free(testslave);
		break;
	case 4:
		DBG_Printf("spi write data 1600 bytes test\n");
		HI_SPI_Slave_Check();
		while(1)
		{
			u32 * slavebuffer;
			u32 slave_rd_flag;
			regdata_buf[(regdata_wr%((TEST_LEN-5)/4))+1]=regdata_wr;
			regdata_buf[(TEST_LEN/4)-1]=regdata_wr-1;
			regdata_buf[0]=regdata_wr+1;
			regdata_buf[16] = 0x12345678;
			//
			///wait slave ready
			//
			
			slave_rd_flag = spi_read_status();
			//iot_printf("[%d]spi_read_status %x\n",regdata_wr,slave_rd_flag);
			while(((slave_rd_flag>>4)&0xfff)  != (partner_slave_need_flag&0xfff)){
				DBG_Printf("spi_read_status %x != %x\n",((slave_rd_flag>>4)&0xfff),(partner_slave_need_flag&0xfff));
				slave_rd_flag = spi_read_status();
				lmac_Wait(200);
			}
			partner_slave_need_flag++;
			
			//iot_printf("[%d]partner_slave_need_flag %x\n",regdata_wr,partner_slave_need_flag);
			SPI_channel_data_write((const u8 *)regdata_buf,TEST_LEN);
			regdata =0;
			slavebuffer =(u32 *) HI_SPI_Slave_WaitEnd_GetRxBuffer();
			
		   if(((regdata_wr+1) != slavebuffer[0])
		   	||((regdata_wr-1) != slavebuffer[(TEST_LEN/4)-1])
			||(regdata_buf[(regdata_wr%((TEST_LEN-5)/4))+1] != slavebuffer[(regdata_wr%((TEST_LEN-5)/4))+1])){
				Console_SetPolling(1);
				DBG_Printf("slavebuffer addr:%p\n",slavebuffer);
				dump_mem(slavebuffer,16);
				DBG_Printf("regdata_buf addr:%p\n",regdata_buf);
				dump_mem(regdata_buf,16);

				
				DBG_Printf("test1 addr:%x:%x\n",(regdata_wr-1),slavebuffer[(TEST_LEN/4)-1]);
				DBG_Printf("test2 addr:%x:%x\n",regdata_buf[(regdata_wr%((TEST_LEN-5)/4))+1] ,slavebuffer[(regdata_wr%((TEST_LEN-5)/4))+1]);
				
				dump_mem(regdata_buf,TEST_LEN);
				
				DBG_Printf("========================\n");
				dump_mem(slavebuffer,TEST_LEN);
				free(slavebuffer);

				break;
			}
			else {
				//DBG_Printf("success:%d:%x\n",regdata_wr,slavebuffer);
			}
			free(slavebuffer);
			HI_SPI_Slave_Check();
			regdata_wr++;
			if((regdata_wr & 0x1f)==0){
				nowtime_ms = HAL_TIME_MS();
				if(nowtime_ms-starttime_ms > 1000){
					cnt = regdata_wr - cnt;
					DBG_Printf("spi write_memory test %d ms:cnt=%d throughput %d Kpbs\n",nowtime_ms-starttime_ms,cnt,cnt*1600*8/(nowtime_ms-starttime_ms));
					cnt =regdata_wr;
					starttime_ms = nowtime_ms;
					
				}
			}
			hal_sleep(1);
		}
		break;
	case 123:
		DBG_Printf("spi write data 1600 bytes dma timeout test\n");
		HI_SPI_Slave_Check();

		break;
	case 5:
		DBG_Printf("spi write data callback test\n");
		test_bh.th.fn		= OS_TaskSpi;
		test_bh.th.name 	= "testspi";
		test_bh.th.stack_size = CONFIG_HMAC_STK_SIZE; 
		test_bh.th.arg		= &test_bh;
		test_bh.th.prio 	= CONFIG_HMAC_THREAD_PRIORITY;
		test_bh.th.task 	= NULL; 
		test_bh.th.ptos 	= NULL; 
		
		if(hal_create_bh(&test_bh) != HAL_SUCCESS){
			wifi_printk(WIFI_OS,"app_bh fail\n");  
			return -1;
		}

	
		
		break;
	//case 99:
	//	HAL_SPI_Init_Master();
	//	HAL_SPI_Init_Slave();	
	//	break;
	}
	DBG_Printf("==test end=\n");

	return 0;
}


static u32 slave_rd_flag_last;
static u32 slave_rd_flag_last_same_cnt;
void SPI_TX_Task()
{
	u32 slave_rd_flag;
	struct sk_buff *skb;

	//iot_printf("SPI_TX_Task++\n");
	do {
		
		if(tx_spi_task_skb_last){
			dev_kfree_skb(tx_spi_task_skb_last);
			tx_spi_task_skb_last= NULL;
		}
		
		skb = skb_peek(&tx_spi_task_skb_list);
		if(skb == NULL){			
			iot_printf("SPI_TX_Task skb_peek NULL\n");
			break;
		}

		slave_rd_flag = spi_read_status();
		//iot_printf("spi_read_f %x need_flag %x\n",slave_rd_flag,partner_slave_need_flag);
		if(((slave_rd_flag>>4)&0xfff)  != (partner_slave_need_flag&0xfff)){
			if(slave_rd_flag_last != slave_rd_flag){				
				//DBG_Printf("spi_read_status %x != %x\n",((slave_rd_flag>>4)&0xfff),(partner_slave_need_flag&0xfff));
				slave_rd_flag_last=slave_rd_flag;
			}
			else {				
				if((slave_rd_flag_last_same_cnt++>1000)&&((slave_rd_flag_last_same_cnt%1000)==0)){
					//DBG_Printf("spi_read_status %x != %x cnt %d\n",((slave_rd_flag>>4)&0xfff),(partner_slave_need_flag&0xfff),slave_rd_flag_last_same_cnt);
				}
			}
			//hal_sleep(1);
			spi_task_stat_output_ready=1;
			break;
		}

		slave_rd_flag_last_same_cnt =0;
		slave_rd_flag_last=slave_rd_flag;
		partner_slave_need_flag++;
		partner_slave_have_init = 1;
		tx_spi_task_skb_last = skb_dequeue(&tx_spi_task_skb_list);		
		SPI_channel_data_write(OS_SKB_DATA(tx_spi_task_skb_last),TEST_LEN);

		if (skb_peek(&tx_spi_task_skb_list) != NULL){
			spi_task_stat_output_ready=1;
		}
	}while(0);
	
}

u32 HiSpi_InputFlag()
{
	return my_slave_havedone_flag;
}

//extern void deal_with_spi_pkt(struct sk_buff *skb);

void SPI_RX_Task()
{
	u32 slave_rd_flag;

	//iot_printf("SPI_RX_Task++\n");
	do {
		if(rx_spi_task_skb_last){
			u8 *pdata = OS_SKB_DATA(rx_spi_task_skb_last);
			//deal_with_spi_pkt(rx_spi_task_skb_last);
			rx_spi_task_skb_last = NULL;
			my_slave_havedone_flag++;
		}
		
		//set next rx buffer
		rx_spi_task_skb_last = dev_alloc_skb(TEST_LEN);
		if(rx_spi_task_skb_last){			
			rx_time_stamp= HAL_TIME_US();
			HiSpi_ProgramInput((HI_SPI_MSG_HDR *)OS_SKB_DATA(rx_spi_task_skb_last));
		}
		else {
			//may need add time to start SPI rx
			//DBG_Printf("%s,HiSpi_ProgramInput\n",__func__);
		}
		
	}while(0);
}

void OS_TaskSpi()
{
	skb_queue_head_init(&tx_spi_task_skb_list);
	skb_queue_head_init(&rx_spi_task_skb_list);
	tx_spi_task_skb_last = NULL;
	rx_spi_task_skb_last = NULL;
	SPI_RX_Task();

	while(1){
		Console_SetPolling(1);
		if((spi_task_stat_input_ready || spi_task_stat_output_ready)==0){
			hal_pend_semaphore(&test_bh.sem, 10000);
		}

		if(spi_task_stat_input_ready){
			u32 state = OS_DisableFiqIrq();
			spi_task_stat_input_ready=0;
			OS_RestoreFiqIrq(state);
			SPI_RX_Task();
		}

		if(spi_task_stat_output_ready){
			u32 state = OS_DisableFiqIrq();
			spi_task_stat_output_ready=0;
			OS_RestoreFiqIrq(state);
			SPI_TX_Task();
		}

		if(!partner_slave_have_init){
			u32 slave_rd_flag = spi_read_status();
			if(((slave_rd_flag>>4)&0xfff)  == PARNTER_SLAVE_FLAG_INIT){					
				partner_slave_have_init = 1;
			}
		}
	}
}
uint32 SPI_TestCaseNum = 5;
void start_spi_init()
{	
	if(SPI_TestCaseNum==5)
		need_callback=1;
	else
		need_callback=0;
	DBG_Printf("start_spi_init\n");
	HAL_SPI_Init_Master();
	HAL_SPI_Init_Slave();

//	while (1)
     {
		SPI3_SPI2_Test(SPI_TestCaseNum);
	}
}
hal_bh_t spi_init_bh;

PASRAM_ZI atcdmac100_chreg_p g_spi_dma_chain_head = NULL;

atcdmac100_chreg_p Create_Chain(UINT8 chain_cnt)
{
	atcdmac100_chreg_p head,p;

	p = (atcdmac100_chreg_p)malloc(sizeof(atcdmac100_chreg_s));
	head = p;
	while(chain_cnt--)
	{
		p->llp = (atcdmac100_chreg_p)malloc(sizeof(atcdmac100_chreg_s));   
        if(p->llp != NULL){
		 p = p->llp;
       }else
       {
          DBG_Printf("error Create_Chain chain_cnt:%d\n", chain_cnt);
       	  return head;
       }
	}
    if(p!=NULL)
    {
	p->llp = 0;
    }
	return head;
}

void DMA_Chain_OutPut_Config(atcdmac100_chreg_p pChain, UINT32 *src_buf, UINT32 size, UINT32 ctrl)
{
	pChain->src_addr = (UINT32)src_buf;
	pChain->dst_addr = (UINT32)&spi_dev->RegDPort;
	pChain->size = size;
	pChain->ctrl = ctrl;
	//DBG_Printf("p:0x%x llp 0x%x dst 0x%x, ctrl:0x%x\n", pChain, pChain->llp, pChain->dst_addr, ctrl);
}

void DMA_Chain_OutPut_Reset(atcdmac100_chreg_p pChain, UINT32 *src_buf, UINT32 size, UINT32 ctrl)
{
	pChain->src_addr = (UINT32)src_buf;
	pChain->dst_addr = (UINT32)src_buf;
	pChain->size = size;
	pChain->ctrl = ctrl;
	//DBG_Printf("p:0x%x llp 0x%x dst 0x%x, ctrl:0x%x\n", pChain, pChain->llp, pChain->dst_addr, ctrl);
}

void DMA_Chain_OutPut_Cmd(atcdmac100_chreg_p pChain, UINT32 *src_buf, UINT32 size, UINT32 ctrl)
{
	pChain->src_addr = (UINT32)src_buf;
	pChain->dst_addr = (UINT32)&spi_dev->RegCPort;
	pChain->size = size;
	pChain->ctrl = ctrl;
	//DBG_Printf("p:0x%x llp 0x%x dst0x%x ctrl:0x%x\n", pChain, pChain->llp, pChain->dst_addr, ctrl);
}

void DMA_Chain_OutPut_Dctrl(atcdmac100_chreg_p pChain, UINT32 *src_buf, UINT32 size, UINT32 ctrl)
{
	pChain->src_addr = (UINT32)src_buf;
	pChain->dst_addr = (UINT32)&spi_dev->RegDCtrl;
	pChain->size = size;
	pChain->ctrl = ctrl;
	//DBG_Printf("p:0x%x llp 0x%x dst0x%x ctrl:0x%x\n", pChain, pChain->llp, pChain->dst_addr, ctrl);
}

void DMA_Chain_OutPut_Int_En(atcdmac100_chreg_p pChain, UINT32 *src_buf, UINT32 size, UINT32 ctrl)
{
	pChain->src_addr = (UINT32)src_buf;
	pChain->dst_addr = (UINT32)&spi_dev->IntEn;
	pChain->size = size;
	pChain->ctrl = ctrl;
}

static atcdmac100_chreg_p chain_b=NULL;
void spi_matser_busy_wait()
{
	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));
}

#define GET_NEXT_CHAIN_NODE(p)		\
    {                               \
    if (p->llp == NULL){			\
        p->llp = chain_b;           \
    } 								\
    p = p->llp; 					\
}
uint8 HAL_SPI_write_dma_chain(uint8 dmamode, uint8 *outdata,uint32 outlen,uint8 *indata, uint32 inlen)
{
	u32 tmp;
	int i;
	u32 transfer_size = 0;
	int chain_data_length;
	u32 dma_control_word;

	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;
   
	if(dmamode==TRAMODE_WRonly)
		inlen = 1;
    
   if(outlen > dma_chain_block_size)
    {
       transfer_size = dma_chain_block_size;  //bit[20:12]
    }else{
	   transfer_size = outlen;
		return HAL_SPI_write_dma(dmamode, outdata,outlen);
	}

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, dmamode);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, transfer_size-1);  //bit[20:12]
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, inlen-1);

	RegCmdPort = spi_dev->RegCPort;

	spi_dev->Ctrl = 1<<ATCSPI200_CTRL_TXDMAEN_OFFSET |
					(1 << ATCSPI200_CTRL_TXFTH_OFFSET);
	spi_dev->IntEn = 0;

	u32 dma_control =   BIT(29)|
						DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_INC             |
						DMA_CH_CTRL_DSTADDR_FIX             |
						DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_OUTPUT_SPI3)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;

	dma_control_word =  BIT(29)|
						DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_WORD)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_WORD)      |
						DMA_CH_CTRL_DMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_INC             |
						DMA_CH_CTRL_DSTADDR_FIX             |
						DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_OUTPUT_SPI3)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;

    if(g_spi_dma_chain_head == NULL)
    {
       g_spi_dma_chain_head =  Create_Chain(MAX_DMA_CHIAN_NUM); 
    }

    dma_control = dma_control|0x02;
    dma_control_word = dma_control_word|0x02;
	{
		u8 dma_chain_cnt = outlen/dma_chain_block_size + ((outlen%dma_chain_block_size)?1:0);
        
		// dma_chain_cnt--;//Data_cmd_data
		        
        dma_chain_cnt = (dma_chain_cnt -1)*3 + 1;  //12 packet sample  0  3  6  9 ...set SPI DATA    
        
	      //Console_SetPolling(1);
          //DBG_Printf("dma_chain_cnt:%d outlen:%d dma_control:0x%x\n", dma_chain_cnt, outlen, dma_control);
         // Console_SetPolling(0);
          
		if (dma_chain_cnt > 0)
		{
			chain_data_length = outlen; // - dma_chain_block_size;
			//atcdmac100_chreg_p head = Create_Chain(dma_chain_cnt);
			atcdmac100_chreg_p p = g_spi_dma_chain_head;    
            atcdmac100_chreg_p q = g_spi_dma_chain_head;  
            if(dma_chain_cnt > MAX_DMA_CHIAN_NUM)
		{
			dma_chain_cnt =  MAX_DMA_CHIAN_NUM;
		}

		for (i=0; i < dma_chain_cnt; i++)
		{
			if ((i % 3) == 2)
			{
				transfer_size = chain_data_length>dma_chain_block_size?dma_chain_block_size:chain_data_length;
				RegCmdPort = 7;
                   
                     //Console_SetPolling(1);
                    // DBG_Printf("i=%d reset\n", i);
                     //Console_SetPolling(0);
                    if((transfer_size >= dma_chain_block_size)&& (i < (dma_chain_cnt-2)) ){
                        DMA_Chain_OutPut_Cmd(p, &RegCmdPort, 1, dma_control&0xfffeffff); //clear bit16                   
                    }
                    else
                    {                   
                        ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, transfer_size-1);  //bit[20:12]   
                        RegDctrl = spi_dev->RegDCtrl;
                        ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, dma_chain_block_size-1);  //bit[20:12]   
                        DMA_Chain_OutPut_Dctrl(p, &RegDctrl, 1, dma_control_word&0xfffeffff); //clear bit16     
                        //p = p->llp;
						GET_NEXT_CHAIN_NODE(p);

                        //SPI Int en                        
                        RegIntSt = 0x80000010;                     
                        DMA_Chain_OutPut_Int_En(p, &RegIntSt, 1, dma_control_word&0xfffeffff); //enable SPI int     
                        //p = p->llp;
						GET_NEXT_CHAIN_NODE(p);
                        
						DMA_Chain_OutPut_Cmd(p, &RegCmdPort, 1, dma_control&0xfffeffff); //clear bit16     
                    }
                }
                 else if((i % 3) == 1)
                {
                     //Console_SetPolling(1);
                     //DBG_Printf("i=%d fake data\n", i);
                     //Console_SetPolling(0);
                     DMA_Chain_OutPut_Reset(p, (UINT32 *)(&u32FakeData),64, dma_control);
                }
                else
                {				
                  if(i == ((dma_chain_cnt-1)/3)*3)
                  {                      
                      // dma_control =  dma_control&0xfffffffd; //clear bit 1, the last packet enable INT, not mask off
                  }                   
				   DMA_Chain_OutPut_Config(p, (UINT32 *)((outdata) + (i/3)*dma_chain_block_size), chain_data_length>dma_chain_block_size?dma_chain_block_size:chain_data_length, dma_control);

	                //Console_SetPolling(1);
                    //DBG_Printf("i=%d dlen:%d\n", i, chain_data_length);
	                //Console_SetPolling(0);
                    chain_data_length -= dma_chain_block_size;
                     
                }
				//printf("===> p:0x%x\n",p);
			    q = p;
				GET_NEXT_CHAIN_NODE(p);

			}
			chain_b = q->llp;
            q->llp =NULL;  
			HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_LINK, (u32)g_spi_dma_chain_head);
            //DBG_Printf("g_spi_dma_chain_head:0x%x\n", g_spi_dma_chain_head );
         	outlen = dma_chain_block_size;
		}
		else
		{
			HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_LINK, (u32)0);
		}
	}
	HW_WRITE_REG_BIT(DMA_CHANNEL_TIMER_ITVL_CONFIG, 11, 0, 0x0);//config dma channel timer interval
	HW_WRITE_REG_BIT(DMA_CHANNEL_TIMER_TMO_CONFIG, 15, 0, 0x0);//config single channel timeout
#if 0	 //optional DMA delay before start next chain (SPI end after DMA end, wait SPI done). 
    //DMA Dealy 50us  1.25*40
    /*only valid in chain mode，delay of current dscr
    [31:24] counter cycle range:0~255
    [23:22] counter precision
    0x0: 0.125us
    0x1: 1.25us
    0x2: 12.5us
    0x3: 125us*/
    HW_WRITE_REG_BIT(SPI3_OUTPUT_CHANNEL_CTL, 23,22, 1);    
    HW_WRITE_REG_BIT(SPI3_OUTPUT_CHANNEL_CTL, 31,24, 40);
#endif	

	HW_WRITE_REG_BIT(DMA_CHANNEL_TIMER_TMO_CONFIG, 16, 6, 0x1);//enable channel timer control

	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_SRC_REG, &RegCmdPort);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DST_REG, &spi_dev->RegCPort);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DATA_LEN, 1);

	dma_control = dma_control|0x02; //disable INT
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_CTL, dma_control&0xfffeffff);

#if SPI3_TRANSFER_END_IRQ
	Atbm_WaitIntr_SPI3End(DMAD_CHANNEL_OUTPUT_SPI3,0);
#endif
	//while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));
	//DBG_Printf(" SPIBSY end 0 \n");
	return 0;
}

/*DMA write single block data. SPI transfer end interrupt to notify SPI transfer end*/
uint8 HAL_SPI_write_dma(uint8 dmamode, uint8 *outdata,uint32 outlen)
{
	u32 tmp;
	int i;
	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;

	//if(dmamode==TRAMODE_WRonly)
	//	inlen = 1;

	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, dmamode);	
	if(outlen <= 512){
	    ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, outlen-1);
    }else
    {
       ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, ((outlen-1)&0x1ff) );
       spi_dev->Reserved_1C = ((outlen-1)>>9);
    }

	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, 0);
	spi_dev->Ctrl = 1<<ATCSPI200_CTRL_TXDMAEN_OFFSET |
					(4 << ATCSPI200_CTRL_TXFTH_OFFSET);
      //SPI Int en   
	spi_dev->IntEn = 0x80000010;
                 
	u32 dma_control = DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_INC             |
						DMA_CH_CTRL_DSTADDR_FIX             |
						DMA_CH_CTRL_DSTREQ(DMAD_CHANNEL_OUTPUT_SPI3)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;
    
    dma_control = dma_control|0x02; //disable DMA INT
	//0x229202d
	//DBG_Printf("[SPI] [DMA] DATA_LEN %d\n", outlen);
	//dump_mem(pWriteDataBody, 100);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_SRC_REG, outdata);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DST_REG, &spi_dev->RegDPort);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DATA_LEN, outlen);    
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_CTL, dma_control);
    
	spi_dev->RegCPort = 7;
	
 	#if SPI3_TRANSFER_END_IRQ   
		Atbm_WaitIntr_SPI3End(DMAD_CHANNEL_OUTPUT_SPI3,0);
    #endif
	return 0;

}

/*DMA read single block data. SPI transfer end interrupt to notify SPI transfer end*/
uint8 HAL_SPI_read_dma(uint8 dmamode, uint8 *indata, uint32 inlen)
{
	u32 tmp;
	int i;
	spi_dev = (atcspi200_reg_p)SPI_BASE_ADDRESS_3;

	//if(dmamode==TRAMODE_WRonly)
	//	inlen = 1;
   //mapping SPI3 rx to dma channel
    dma_dev_map(AHB_REQN_SPI3_RX,DMAD_CHANNEL_OUTPUT_SPI3);
    
	while (ATCSPI200_GET_FIELD(spi_dev->St, ST, SPIBSY));

	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_LEN, 7);
	ATCSPI200_SET_FIELD(spi_dev->IfSet, IFSET, DATA_MERGE, 0);
	ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, TRAMODE, dmamode);
	//ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, WCNT, inlen-1);
	
	if(inlen <= 512){
	    ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, inlen-1);
    }else
    {
       ATCSPI200_SET_FIELD(spi_dev->RegDCtrl, REGDCTRL, RCNT, ((inlen-1)&0x1ff) );
       spi_dev->Reserved_1C = ((inlen-1)>>9)<<16;
    }

    /*
    0x1c    tranctrl2 
    RdTranCnt_exp   31:16   RW  {RdTranCnt_exp[15:0],RdTranCnt[20:12]}  0x0 
    WrTranCnt_exp   15:0    RW  {WrTranCnt_exp[15:0],WrTranCnt[20:12]}  0x0 
    */
    
    //  //TXDMAEN bit4 TX DMA enable,  RXDMAEN bit3 RX DMA enable
	spi_dev->Ctrl = 1<<ATCSPI200_CTRL_RXDMAEN_OFFSET |
					(1 << ATCSPI200_CTRL_RXFTH_OFFSET);
      //SPI Int en   
	spi_dev->IntEn = 0x80000010;   //bit4 Enable the End of SPI Transfer interrupt 
                 
	u32 dma_control = DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_SMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_FIX             |
						DMA_CH_CTRL_DSTADDR_INC            |
						DMA_CH_CTRL_SRCREQ(DMAD_CHANNEL_OUTPUT_SPI3)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;
    
    dma_control = dma_control|0x02; //disable DMA INT
	//0x229202d
	//DBG_Printf("[SPI] [DMA] DATA_LEN %d\n", outlen);
	//dump_mem(pWriteDataBody, 100);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_SRC_REG, &spi_dev->RegDPort);
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DST_REG, indata);

	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_DATA_LEN, inlen);    
	HW_WRITE_REG(SPI3_OUTPUT_CHANNEL_CTL, dma_control);

	//HW_WRITE_REG(SPI2_INPUT_CHANNEL_SRC_REG,  0x16c0002c);
	//HW_WRITE_REG(SPI2_INPUT_CHANNEL_DST_REG,  (u32)pBuf);
    
	spi_dev->RegCPort = 7;
	
 	#if SPI3_TRANSFER_END_IRQ   
		Atbm_WaitIntr_SPI3End(DMAD_CHANNEL_OUTPUT_SPI3,0);
    #endif
	return 0;

}



void spi_trxx_init(void)
{

	spi_init_bh.th.fn		= start_spi_init;
	spi_init_bh.th.name 	= "testspi";
	spi_init_bh.th.stack_size = CONFIG_TCPIP_APP_STK_SIZE; 
	spi_init_bh.th.arg		= &spi_init_bh;
	spi_init_bh.th.prio 	= CONFIG_TCPAPP_THREAD_PRIORITY;
	spi_init_bh.th.task 	= NULL; 
	spi_init_bh.th.ptos 	= NULL; 
	
	if(hal_create_bh(&spi_init_bh) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"spi_init_bh fail\n");  
		return;
	}
}

#endif
