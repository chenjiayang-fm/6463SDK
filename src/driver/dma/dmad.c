/*****************************************************************************
 *
 *            Copyright Altobeam Technology Corporation 2015
 *                         All Rights Reserved.
 *
 *  Revision History:
 *
 *    2015-6-8     Created.
 ****************************************************************************/

/*****************************************************************************
 *
 * FILE NAME                                         VERSION
 *
 *   dmad.c
 *
 * DESCRIPTION
 *
 *   DMA controller driver internal supplement library.
 *
 * DATA STRUCTURES
 *
 *   None
 *
 * DEPENDENCIES
 *
 *   dmad.h
 *
 ****************************************************************************/
#include "hal.h"
#include "irq.h"
#include "dmad.h"
#include "hi_spi.h"

#define EVENT_DMA_READ_END (1<<0)
#define EVENT_DMA_WRITE_END (1<<1)
extern struct atbmwifi_common g_hw_prv;
extern bool in_irq;
DTCM_ZI atcdmac100_device_s DmaHmac[DMAD_CHANNEL_MAX];
PRIVATE atcdmac100_reg_p dev_p			= (atcdmac100_reg_p)DMAC_BASE;
DTCM_ZI hal_semaphore_t dma_sem[DMAD_CHANNEL_MAX];
//PRIVATE u32 DMA_ReqFlag=0;
#define TM_STATUS_BIT(channel) ((0x01<<channel)<<24)  //timeout
#define TC_STATUS_BIT(channel) ((0x01<<channel)<<16)
#define ABT_STATUS_BIT(channel)  ((0x01<<(channel))<<8)
#define ERR_STATUS_BIT(channel) (0x01<<(channel))

#define ISR_TASK 0
u32 dma_start_time;
u32 dma_irq_time;
u32 dma_end_time;
u32 dma_time_max=0;
PRIVATE struct hal_spin_lock_s wifi_dma_spin; 


PRIVATE DTCM_ZI dma_handler_p dmad_handler_tab[DMAD_CHANNEL_MAX];
static NO_FLASH_IRQ_FUNC  void Atbm_Dma_Isr()
{
	UINT32	ch_status = dev_p->int_status;	
	volatile UINT32 dmac_tae_flag	= 0;
	int channel;
	/* Disable DMAC interupt	  */
	dmac_tae_flag=(ch_status);
	dev_p->int_status = ch_status;
	//iot_printf("DMA ch_status %x\n",ch_status);
#if DMA_DEBUG
	dma_irq_time = HAL_TIMER_READ_US();
#endif //DMA_DEBUG
	/* Enable DMAC interupt	  */
	for(channel=0;channel<DMAD_CHANNEL_MAX;channel++){
		if(DmaHmac[channel].enable){
			if(dmac_tae_flag&(TC_STATUS_BIT(channel)|TM_STATUS_BIT(channel))){
				if(dmac_tae_flag & TM_STATUS_BIT(channel)){
					iot_printf("DMA[%d] timeout %d\n",channel,HAL_TIME_US());
				}
				dmac_tae_flag &=~(TC_STATUS_BIT(channel)|TM_STATUS_BIT(channel)); /* DMAC INT ABT status clear */

				in_irq=1;
				if(dmad_handler_tab[channel]){
					dmad_handler_tab[channel](ch_status);
				}
				else {
					if(dma_sem[channel].obj){
						//iot_printf("DMA semaphore_in_isr %d\n",channel);
						hal_post_semaphore_in_isr(&dma_sem[channel]);
					}
				}
				in_irq=0;
				if(dmac_tae_flag==0)
					break;
			}
			else if(dmac_tae_flag&(ABT_STATUS_BIT(channel)|ERR_STATUS_BIT(channel))){
				iot_printf("DMA Abort or Error\n");
				dmac_tae_flag &=~((ABT_STATUS_BIT(channel)|ERR_STATUS_BIT(channel))); /* DMAC INT ABT status clear */
				//ATCDMAC100_SET_FIELD(dev_p->int_status,CHSTATUS,TEA,(ERR_STATUS_BIT(channel)|ABT_STATUS_BIT(channel))); /* DMAC INT ABT status clear */
			}
		}
	}
}
NO_FLASH_OS_FUNC void Atbm_WaitIntr_End(UINT32 channel,int dir)
{
	hal_pend_semaphore(&dma_sem[channel],HAL_SUSPEND);
	//Atomic_ClearUint32(&DMA_ReqFlag,BIT(channel));
}
FLASH_FUNC PRIVATE void _dmad_ctrl_reg_build(atcdmac100_ctrl_reg_p	ctrl,atcdmac100_chain_p chain)
{
	chain->ctrl = \
		(ctrl->priority<<ATCDMAC100_CHCTRL_PRI_OFFSET& ATCDMAC100_CHCTRL_PRI_MASK)| \
		(ctrl->burst_size<<ATCDMAC100_CHCTRL_SRCBRST_OFFSET&ATCDMAC100_CHCTRL_SRCBRST_MASK)| \
		(ctrl->src_width<<ATCDMAC100_CHCTRL_SRCWDTH_OFFSET&ATCDMAC100_CHCTRL_SRCWDTH_MASK)| \
		(ctrl->src_addr_ctrl<<ATCDMAC100_CHCTRL_SRCADDR_OFFSET&ATCDMAC100_CHCTRL_SRCADDR_MASK)| \
		(ctrl->dst_width<<ATCDMAC100_CHCTRL_DSTWDTH_OFFSET&ATCDMAC100_CHCTRL_DSTWDTH_MASK)| \
		(ctrl->dst_addr_ctrl<<ATCDMAC100_CHCTRL_DSTADDR_OFFSET&ATCDMAC100_CHCTRL_DSTADDR_MASK)| \
		(ctrl->src_reqn<<ATCDMAC100_CHCTRL_SRCREQ_OFFSET&ATCDMAC100_CHCTRL_SRCREQ_MASK)| \
		(ctrl->dst_reqn<<ATCDMAC100_CHCTRL_DSTREQ_OFFSET&ATCDMAC100_CHCTRL_DSTREQ_MASK)| \
		(ctrl->src_mode<<ATCDMAC100_CHCTRL_SRCMODE_OFFSET&ATCDMAC100_CHCTRL_SRCMODE_MASK)| \
		(ctrl->dst_mode<<ATCDMAC100_CHCTRL_DSTMODE_OFFSET&ATCDMAC100_CHCTRL_DSTMODE_MASK);	
}
FLASH_FUNC  void i2s_dmad_ctrl_reg_build(atcdmac100_ctrl_reg_p	ctrl,atcdmac100_chain_p chain)
{
	chain->ctrl = 
		(ctrl->priority<<ATCDMAC100_CHCTRL_PRI_OFFSET& ATCDMAC100_CHCTRL_PRI_MASK)|
		(ctrl->src_width<<ATCDMAC100_CHCTRL_SRCWDTH_OFFSET&ATCDMAC100_CHCTRL_SRCWDTH_MASK)|
		(ctrl->src_addr_ctrl<<ATCDMAC100_CHCTRL_SRCADDR_OFFSET&ATCDMAC100_CHCTRL_SRCADDR_MASK)|
		(ctrl->dst_width<<ATCDMAC100_CHCTRL_DSTWDTH_OFFSET&ATCDMAC100_CHCTRL_DSTWDTH_MASK)|
		(ctrl->dst_addr_ctrl<<ATCDMAC100_CHCTRL_DSTADDR_OFFSET&ATCDMAC100_CHCTRL_DSTADDR_MASK)|
		(ctrl->src_reqn<<ATCDMAC100_CHCTRL_SRCREQ_OFFSET&ATCDMAC100_CHCTRL_SRCREQ_MASK)|
		(ctrl->dst_reqn<<ATCDMAC100_CHCTRL_DSTREQ_OFFSET&ATCDMAC100_CHCTRL_DSTREQ_MASK)|
		(ctrl->src_mode<<ATCDMAC100_CHCTRL_SRCMODE_OFFSET&ATCDMAC100_CHCTRL_SRCMODE_MASK)|
		(ctrl->dst_mode<<ATCDMAC100_CHCTRL_DSTMODE_OFFSET&ATCDMAC100_CHCTRL_DSTMODE_MASK)|
		(0x01<<ATCDMAC100_CHCTRL_CHEN_OFFSET&ATCDMAC100_CHCTRL_CHEN_MASK);
	
		DMAD_TRACE("src_addr=0x%x,dst_addr = 0x%x,size=0x%x,llp=0x%x,ctrl=0x%x\n",chain->src_addr,chain->dst_addr,chain->size,chain->llp,chain->ctrl);
}
//只适用于一边是(spi/uart/i2c,)另一边是memory的dma 传输,不适用两边都是memory
//固定dma 为byte 传输
u32 dma_dev_ctrl_reg(bool bTx,u8 dma_chan)
{
	u32 dma_control ;

	if(bTx==0){
		dma_control= DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
						DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
						DMA_CH_CTRL_DMODE_HANDSHAKE         |
						DMA_CH_CTRL_SRCADDR_INC             |
						DMA_CH_CTRL_DSTADDR_FIX             |
						DMA_CH_CTRL_DSTREQ(dma_chan)   |
						DMA_CH_CTRL_INTABT              |
						DMA_CH_CTRL_INTERR              |
						DMA_CH_CTRL_INTTC               |
						DMA_CH_CTRL_ENABLE;

	}
	else {
		    dma_control =  // DMA_CH_CTRL_SBINF(DMA_INF_IDX1)           |
                   // DMA_CH_CTRL_DBINF(DMA_INF_IDX1)         |
                    DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
                    DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_SMODE_HANDSHAKE         |
                    DMA_CH_CTRL_SRCADDR_FIX             |
                    DMA_CH_CTRL_DSTADDR_INC             |
                    DMA_CH_CTRL_SRCREQ(dma_chan)   |
                    DMA_CH_CTRL_INTABT              |
                    DMA_CH_CTRL_INTERR              |
                    DMA_CH_CTRL_INTTC               |
                    DMA_CH_CTRL_ENABLE;
	}
	return dma_control;
}
//map device to dma channel;which dev to used this dma channel
//dma have 8 channel but dev have 19
//
//
/*
5'd0 :  spi1_tx
5'd1 :  spi1_rx
5'd2 :  spi2_tx
5'd3 :  spi2_rx
5'd4 :  spi3_tx
5'd5 :  spi3_rx
5'd6 :  spi4_tx
5'd7 :  spi4_rx
5'd8 :  spi5_tx
5'd9 :  spi5_rx
5'd10:  uart1_tx
5'd11:  uart1_rx
5'd12:  uart2_tx
5'd13:  uart2_rx
5'd14:  uart3_tx
5'd15:  uart3_rx
5'd16:  i2c1
5'd17:  i2c2
5'd18:  i2c3
5'd19:  gpio_rx

*/

void dma_dev_map(enum dma_mux_ch_sel_index_t devid,u8 chan)
{

   /*rhea DMA mapping    
	0x1610013c
	dma_bit0_sel    13:9
	dma_bit1_sel    18:14
	dma_bit2_sel    23:19
	dma_bit3_sel    28:24
	0x161001B0
	dma_bit4_sel    4:0
	dma_bit5_sel    9:5
	dma_bit6_sel    14:10
	dma_bit7_sel    19:15
	5'd2 :  spi2_tx
	5'd3 :  spi2_rx
	
	5'd10:  uart1_tx
	5'd11:  uart1_rx
	5'd12:  uart2_tx
	5'd13:  uart2_rx
	5'd14:  uart3_tx
	5'd15:  uart3_rx
	*/  

	u8 startbit;
	if(chan<4){
		startbit = 9+chan*5;
        HW_WRITE_REG_BIT(0x1610013c, startbit+4, startbit,  devid);   		
	    iot_printf("dma_dev_map devid %d chan %d 0x1610013c %dbit\n",devid,chan,startbit);
	}
	else {
		startbit = (chan-4)*5;
        HW_WRITE_REG_BIT(0x161001B0, startbit+4, startbit,  devid);
	    iot_printf("dma_dev_map devid %d chan %d 0x161001B0 %dbit\n",devid,chan,startbit);
	}
}
/*
initial spi sem or inital interrupt pCallback
note: if (pCallback == NULL) initial sem
	  else initial interrupt Callback
*/
int Atbm_Dma_init(int chan,void *pCallback)
{	
	if(chan >= DMAD_CHANNEL_MAX)
		return HAL_FAILURE;
	
    hal_register_isr(IRQ_DMA_VECTOR, Atbm_Dma_Isr,NULL);
	/* Enable DMAC interupt	  */
	hal_global_int_en(IRQ_DMA_VECTOR);
	dmad_handler_tab[chan]=pCallback;
	
	//iot_printf("Atbm_Dma_init %x %x\n",chan,pCallback);
	if(pCallback == NULL){
		if(dma_sem[chan].obj==NULL){
			if(hal_create_semaphore(&dma_sem[chan], 0, 1) == HAL_FAILURE){
				return HAL_FAILURE;
			}
		}
		else {			
			iot_printf("Atbm_Dma_init_create_semaphore %x drop\n",chan);
		}
	}
	DmaHmac[chan].enable  = 1;
	//iot_printf("DMA enable channel %d\n",chan);
	return HAL_SUCCESS;
}
FLASH_FUNC int Atbm_Dma_Deinit_Intr(int chan)
{	
	
	if(chan >= DMAD_CHANNEL_MAX)
		return HAL_FAILURE;
	
	dmad_handler_tab[chan]=NULL;	
	return HAL_SUCCESS;
}

FLASH_FUNC int DmaHmac_init(atcdmac100_device_p HmacDev,int chan)
{	
	_dmad_ctrl_reg_build(&((HmacDev+chan)->ctrl_reg),&(HmacDev+chan)->chain);
	/*Config the Dma work state */
	OUT32((HmacDev+chan)->ChnAddr,(HmacDev+chan)->chain.ctrl);
	
	//iot_printf("DmaHmac_init %x\n",chan);
	Atbm_Dma_init(chan,NULL);
	
	return HAL_SUCCESS;
}


FLASH_FUNC int AtbmDma_Init(int chan)
{
	UINT32 *reg_addr;	
	//Console_SetPolling(1);
	memset(&DmaHmac[chan],0,sizeof(atcdmac100_device_s));
	/*Dma offsetAddr=0x44*/
	reg_addr = ( UINT32 *)REG_INC(dev_p->ch_ctrl , chan*0x14);
	DmaHmac[chan].channel = chan;
	DmaHmac[chan].enable  = 1;
	DmaHmac[chan].ctrl_reg.src_addr_ctrl = DMAC_CSR_AD_INC;
	DmaHmac[chan].ctrl_reg.dst_addr_ctrl = DMAC_CSR_AD_INC;
	/* (in)  DMAC_CSR_CHPRI_0 (lowest) ~ DMAC_CSR_CHPRI_1 (highest) */
	DmaHmac[chan].ctrl_reg.priority = DMAC_CSR_CHPRI_1;
	/* (in)  non-zero to enable hardware handshake mode */
	DmaHmac[chan].ctrl_reg.src_mode = DMAC_NORMAL_MODE;
	DmaHmac[chan].ctrl_reg.dst_mode = DMAC_NORMAL_MODE;
	/* (in)  DMAC_CSR_SIZE_1 ~ DMAC_CSR_SIZE_256 */
	DmaHmac[chan].ctrl_reg.burst_size = DMAC_CSR_SIZE_8;
	/* (in)  DMAC_CSR_WIDTH_8, DMAC_CSR_WIDTH_16, or DMAC_CSR_WIDTH_32 */
	DmaHmac[chan].ctrl_reg.src_width = DMAC_CSR_WIDTH_32; 
	/* (in)  DMAC_CSR_WIDTH_8, DMAC_CSR_WIDTH_16, or DMAC_CSR_WIDTH_32 */
	DmaHmac[chan].ctrl_reg.dst_width = DMAC_CSR_WIDTH_32;
	DmaHmac[chan].ctrl_reg.dst_reqn = 0;
	DmaHmac[chan].ctrl_reg.src_reqn = 0;
	/*DMA Chan BaseAddr*/
	DmaHmac[chan].ChnAddr = (u32)reg_addr;
	/*DMA Chan SrcAddr*/
	//DmaHmac[chan].Dma.ch_src_addr = reg_addr+0x1;
	/*DMA Chan DstAddr*/
	//DmaHmac[chan].Dma.ch_dst_addr = reg_addr+0x2;
	/*DMA Chan SizeAddr*/
	//DmaHmac[chan].Dma.ch_size = reg_addr+0x3;
	/*DMA Chan ListAddr*/
	//DmaHmac[chan].Dma.ch_llp = reg_addr+0x4;
	DmaHmac_init(&DmaHmac[0],chan); 
	hal_sys_spin_lock_init(&wifi_dma_spin);
	return 0;
}
void InitWifiDma()
{
	AtbmDma_Init(DMAD_CHANNEL_HMAC);
}

NO_FLASH_OS_FUNC int AtbmDma_Submit(int dir,int chan,u32 *Dest,u32 *src,int len)
{
	//iot_printf("AtbmDma_Submit \n");
	UINT32 * reg_addr = ( UINT32 *)REG_INC(dev_p->ch_ctrl , chan*0x14);
	
	hal_sys_spin_lock(&wifi_dma_spin); 
	hal_system_set_powerbusy(SYS_SLEEP_BUSY_EVENT_DMA);
	dma_start_time = HAL_TIME_US();
	/*Set Dma SrcAddr*/
	OUT32(reg_addr+0x1,(u32)src);
	/*Set Dma DstAddr*/
	OUT32(reg_addr+0x2,(u32)Dest);
	/*Set Dma Size*/
	OUT32(reg_addr+0x3,len >>DmaHmac[chan].ctrl_reg.src_width);
	OUT32(reg_addr+0x4,0);
	/*Dma En*/
	OUT32(reg_addr,DmaHmac[chan].chain.ctrl|0x1);
	
	//iot_printf("AtbmDma_Submit\n");
	Atbm_WaitIntr_End(chan,dir);
	dma_end_time = HAL_TIME_US();
	
	hal_system_clear_powerbusy(SYS_SLEEP_BUSY_EVENT_DMA);
	hal_sys_spin_unlock(&wifi_dma_spin); 
#if DMA_DEBUG
	if((s32)(dma_end_time-dma_start_time) > 100000){
		iot_printf("Dma_Submit %x :%x :%x\n",dma_end_time,dma_irq_time,dma_start_time);
	}
	if(dma_time_max < (s32)(dma_end_time-dma_start_time)){
		dma_time_max= (dma_end_time-dma_start_time);
	}
#endif  //DMA_DEBUG
	return 0;
}
