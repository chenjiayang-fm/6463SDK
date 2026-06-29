
#include "hal.h"
#include "gpio.h"
#include "uart.h"
#include "dmad.h"
#include "irq.h"


#define WRITE_REG8(REG, value)		SET_FIELD(REG, BIT_MASK(7, 0), 0, (u8)value)
#define READ_REG8(REG)	GET_FIELD(REG, BIT_MASK(7, 0), 0)
#define CLR_REG(REG)	REG	

#define TMP_UART_BUF_SIZE (32)
DTCM_ZI uint8 uart_tmp_tx_buf[TMP_UART_BUF_SIZE];
DTCM_ZI uint8 uart_tmp_rx_buf[TMP_UART_BUF_SIZE];

static struct hal_uart_port uart_port[3];

extern u32 Uart_TSPT_Echo_flag;
extern u32 Uart_TSPT_Echo_Input_flag;
extern void lmac_Wait(uint32 delay_in_us);
extern int uart_write_hw_fifo_dma(struct hal_uart_port *port, u8 *data, u16 length);

void uart_enable(u8 uart_no, u8 uart_mode, u8 gpio_local)
{
	u32 reg_data=0;
	u8 start_bit=0, end_bit=0, start_bit1=0, end_bit1=0, start_bit2=0, end_bit2=0;

	if((gpio_local == UART_DUAL_DEFAULT) && (uart_mode == UART_DUAL_MODE)){
		return;
	}

	/**/
	HW_WRITE_REG_BIT(0x161010A4, 0, 0, 1);

	if (uart_no == UART_1){
		//enable clock
		reg_data = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
		HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, reg_data | PWR_SMU_CLK_UART1_EN);	

		//reset uart1
		HW_WRITE_REG_BIT(SMU_BASE+0x74, 19, 19, 1);
		lmac_Wait(1);
		HW_WRITE_REG_BIT(SMU_BASE+0x74, 19, 19, 0);

		if(uart_mode == UART_QUAD_MODE){
			start_bit = 12;
			end_bit = 14;
			start_bit1 = 15;
			end_bit1 = 17;
			start_bit2 = 18;
			end_bit2 = 20;
			reg_data = 0x17400088;
		}
		else{
			start_bit = 4;
			end_bit = 7;
			start_bit1 = 8;
			end_bit1 = 11;
			start_bit2 = 12;
			end_bit2 = 15;
			reg_data = 0x17400050;
		}
	}
	else if(uart_no == UART_2){
		//enable clock
		reg_data = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
		HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, reg_data | PWR_SMU_CLK_UART2_EN);
	
		//reset uart2
		HW_WRITE_REG_BIT(SMU_BASE+0x74,20,20,1);
		lmac_Wait(1);
		HW_WRITE_REG_BIT(SMU_BASE+0x74,20,20,0);
		
		if(uart_mode == UART_QUAD_MODE){
			start_bit1 = 12;
			end_bit1 = 14;
			start_bit = 15;
			end_bit = 17;
			start_bit2 = 18;
			end_bit2 = 20;
			reg_data = 0x17400088;
		}
		else{
			start_bit1 = 4;
			end_bit1 = 7;
			start_bit = 8;
			end_bit = 11;
			start_bit2 = 12;
			end_bit2 = 15;
			reg_data = 0x17400050;
		}
	}
	else if(uart_no == UART_3){
		//enable clock
		reg_data = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
		HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, reg_data | PWR_SMU_CLK_UART3_EN);
		//reset uart3 ???
		HW_WRITE_REG_BIT(SMU_BASE+0x74,21,21,1);
		lmac_Wait(1);
		HW_WRITE_REG_BIT(SMU_BASE+0x74,21,21,0);

		if(uart_mode == UART_QUAD_MODE){ 
			start_bit1 = 12;
			end_bit1 = 14;
			start_bit2 = 15;
			end_bit2 = 17;
			start_bit = 18;
			end_bit = 20;
			reg_data = 0x17400088;
		}
		else{
			start_bit1 = 4;
			end_bit1 = 7;
			start_bit2 = 8;
			end_bit2 = 11;
			start_bit = 12;
			end_bit = 15;
			reg_data = 0x17400050;
		}
	}
	//set UARTx local value
	
	HW_WRITE_REG_BIT(reg_data, end_bit, start_bit, gpio_local);
	//if other uart local value == UARTx, must change it
#if 0
	if(HW_READ_REG_BIT(reg_addr, end_bit1, start_bit1) == gpio_local){
		HW_WRITE_REG_BIT(reg_addr, end_bit1, start_bit1, (gpio_local+1)%UART_DUAL_MAX);
	}
	if(HW_READ_REG_BIT(reg_addr, end_bit2, start_bit2) == gpio_local){
		HW_WRITE_REG_BIT(reg_addr, end_bit2, start_bit2, (gpio_local+1)%UART_DUAL_MAX);
	}
#endif

	if(uart_mode == UART_DUAL_MODE){	
		switch(gpio_local){
			case UART_DUAL_LOCAL1:
			case UART_DUAL_LOCAL2:
			case UART_DUAL_LOCAL3:
			case UART_DUAL_LOCAL4:
			case UART_DUAL_LOCAL5:
				reg_data = gpio_local << 2;
				HW_WRITE_REG_BIT(0x17400004+reg_data, 3, 0, UART_FUNC);		//	GPIO uart_dual	UART_TXD
				HW_WRITE_REG_BIT(0x17400004+reg_data, 19, 16, UART_FUNC);	//	GPIO uart_dual	UART_RXD
				break;
			case UART_DUAL_LOCAL6:
			case UART_DUAL_LOCAL7:
			case UART_DUAL_LOCAL8:
			case UART_DUAL_LOCAL9:
				reg_data = (gpio_local-UART_DUAL_LOCAL6) << 2;
				HW_WRITE_REG_BIT(0x17400024+reg_data, 3, 0, UART_FUNC);
				HW_WRITE_REG_BIT(0x17400024+reg_data, 19, 16, UART_FUNC);
				break;
			case UART_DUAL_LOCAL10:
			case UART_DUAL_LOCAL11:
			case UART_DUAL_LOCAL12:
			case UART_DUAL_LOCAL13:
			case UART_DUAL_LOCAL14:
				reg_data = (gpio_local-UART_DUAL_LOCAL10) << 2;
				HW_WRITE_REG_BIT(0x17400038+reg_data, 19, 16, UART_FUNC);
				HW_WRITE_REG_BIT(0x1740003C+reg_data, 3, 0, UART_FUNC);
				break;
			case UART_DUAL_LOCAL15:
				HW_WRITE_REG_BIT(0x17400034, 3, 0, UART_FUNC);
				HW_WRITE_REG_BIT(0x17400034, 19, 16, UART_FUNC);
				break;
			default:
				KASSERT(0);
				break;
		}
	}
	else{
		switch(gpio_local){
			case UART_QUAD_LOCAL1:
			case UART_QUAD_LOCAL2:
				reg_data = gpio_local << 3;
				HW_WRITE_REG_BIT(0x17400004+reg_data, 3, 0, UART_QUAD_FUNC); 	//	GPIO quad_dual 	UART_RTS
				HW_WRITE_REG_BIT(0x17400004+reg_data, 19, 16, UART_QUAD_FUNC);	//	GPIO quad_dual 	UART_RXD
				HW_WRITE_REG_BIT(0x17400008+reg_data, 3, 0, UART_QUAD_FUNC); 	//	GPIO quad_dual 	UART_TXD
				HW_WRITE_REG_BIT(0x17400008+reg_data, 19, 16, UART_QUAD_FUNC);	//	GPIO quad_dual 	UART_CTS
				break;
			case UART_QUAD_LOCAL3:
			case UART_QUAD_LOCAL4:
				reg_data = (gpio_local-UART_QUAD_LOCAL3) << 3;
				HW_WRITE_REG_BIT(0x17400024+reg_data, 3, 0, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x17400024+reg_data, 19, 16, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x17400028+reg_data, 3, 0, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x17400028+reg_data, 19, 16, UART_QUAD_FUNC);
				break;
			case UART_QUAD_LOCAL5:
			case UART_QUAD_LOCAL6:
				reg_data = (gpio_local-UART_QUAD_LOCAL5) << 3;
				HW_WRITE_REG_BIT(0x17400038+reg_data, 19, 16, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x1740003C+reg_data, 3, 0, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x1740003C+reg_data, 19, 16, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x17400040+reg_data, 3, 0, UART_QUAD_FUNC);
				break;
			case UART_QUAD_LOCAL7:
				HW_WRITE_REG_BIT(0x17400034, 3, 0, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x17400034, 19, 16, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x17400048, 19, 16, UART_QUAD_FUNC);
				HW_WRITE_REG_BIT(0x1740004c, 3, 0, UART_QUAD_FUNC);
				break;
			default:
				KASSERT(0);
				break;
		}
	}
}

void uart_set_baudrate(struct hal_uart_port *port, u32 baudrate)
{
	u32 baud_div_tmp=0, baud_div_tmp2=0;	/* baud rate divisor */
	u32 temp_word;
	u32 tmp =0,tmp2 =0;
	u32 tmp_ret=UARTC_CLOCK;
	u32 baud_div=0,baud_div_ret=0;	/* baud rate divisor */
	u32 DLM,DLL;
	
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

	WRITE_REG8(port->regs->DIV, baud_div_ret);
	
	/* Save LCR temporary */
	temp_word = READ_REG8(port->regs->LCR);

	/* Setup dlab bit for baud rate setting */
	WRITE_REG8(port->regs->LCR, (temp_word | UARTC_LCR_DLAB));

	/* Apply baud rate */
	WRITE_REG8(port->regs->REG1.DLM, (baud_div >> 8));
	WRITE_REG8(port->regs->REG0.DLL, baud_div);
	WRITE_REG8(port->regs->REG2.PSR, 1);

	/* Restore LCR */
	WRITE_REG8(port->regs->LCR, temp_word);
	
}
NORELOC ITCM_PRI2_FLASH_FUNC void uart_disable_rx_irq(struct hal_uart_port *port)
{
    u8 regdata = READ_REG8(port->regs->REG1.IER);
	regdata &= ~UARTC_IER_RDR;
	WRITE_REG8(port->regs->REG1.IER, regdata);
}

NORELOC ITCM_PRI2_FLASH_FUNC void uart_enable_rx_irq(struct hal_uart_port *port)
{
	u8 regdata = READ_REG8(port->regs->REG1.IER);
	WRITE_REG8(port->regs->REG1.IER, regdata | UARTC_IER_RDR);
}

NORELOC inline int uart_is_have_rx(struct hal_uart_port *port)
{
	return READ_REG8(port->regs->REG3.LSR) & UARTC_LSR_RDR;
}

NORELOC inline int uart_is_can_tx(struct hal_uart_port *port)
{
	return READ_REG8(port->regs->REG3.LSR) & UARTC_LSR_THRE;
}


NORELOC inline int uart_is_tx_empty(struct hal_uart_port *port)
{
	return READ_REG8(port->regs->REG3.LSR) & UARTC_LSR_TE;
}

NORELOC int uart_get_char(struct hal_uart_port *port)
{
	return READ_REG8(port->regs->REG0.RBR);
}

NORELOC void uart_put_char(struct hal_uart_port *port, u8 data)
{
	port->regs->REG0.THR = data;	//only can write, can not read
}

NORELOC u8 uart_read_IIR(struct hal_uart_port *port)
{
	return READ_REG8(port->regs->REG2.IIR) & 0x0F;	
}

FLASH_FUNC  int uart_is_real_have_rx(u8 regdata)
{	
	return ((0x4 == regdata ) || (0xC == regdata));
}

FLASH_FUNC int uart_is_real_can_tx(u8 regdata)
{	
	return (0x2 == regdata);
}

FLASH_FUNC void uart_fifo_restart(struct hal_uart_port *port, u8 iir_data)
{
	u8 regdata;

	regdata = (UARTC_FCR_FIFO_EN | UARTC_FCR_RFIFO_RESET | UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56);
	regdata &= ~(UARTC_FCR_FIFO_EN);
	WRITE_REG8(port->regs->REG2.FCR, regdata);
	
	regdata |= (UARTC_FCR_FIFO_EN);
	WRITE_REG8(port->regs->REG2.FCR, regdata);
}

int uart_write_hw_fifo(struct hal_uart_port *port, u8 data)
{
#ifndef CFG_B2B_SIMU
	if (port->tx_fifo_cnt > 8){
	    if (uart_is_can_tx(port) == 0){  
	    	//enable tx empty interrupt
			u8 regdata = READ_REG8(port->regs->REG1.IER);
			WRITE_REG8(port->regs->REG1.IER, regdata | UARTC_IER_THRE);
	         /* The caller has to try again */
	        return HAL_FAILURE;
	    }
		port->tx_fifo_cnt = 0;
	}
	
    uart_put_char(port, data);  
	port->tx_fifo_cnt ++;
	if (uart_is_can_tx(port) == 0){  
    	//enable tx empty interrupt
		u8 regdata = READ_REG8(port->regs->REG1.IER);
		WRITE_REG8(port->regs->REG1.IER, regdata | UARTC_IER_THRE);
    }
#else
     putchar(data);
#endif /*CFG_B2B_SIMU*/

    return HAL_SUCCESS;	
}

void uart_power_save_later()
{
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

PUBLIC FLASH_FUNC int uart_recv(struct hal_uart_port *port, u8 *pData)
{
 
#ifndef CFG_B2B_SIMU
    if (uart_is_have_rx(port))
    {
        *pData = uart_get_char(port);
		uart_power_save_later();
        return HAL_SUCCESS;
    }
#endif /*CFG_B2B_SIMU*/
    return HAL_FAILURE;
}

FLASH_FUNC PUBLIC void uart_rts_set_sw(struct hal_uart_port *port, bool val)
{	
	u8 tmp = READ_REG8(port->regs->MCR);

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

NO_FLASH_IRQ_FUNC PUBLIC int uart_sw2hw_fifo_in_irq(struct hal_uart_port *port)
{
	int ret = 1;
	int loop  =0;
#ifndef CFG_B2B_SIMU
    u32  txget;
	u32  istate;
#if DEBUG_HARDWARE_WDT_IE
	istate = OS_DisableFiqIrq_uart();
#else
	istate = OS_DisableFiqIrq();
#endif
    if(port->locking){
		OS_RestoreFiqIrq(istate);
		return -1;
	}
    port->locking ++;
	//OS_RestoreFiqIrq(istate);

    txget = port->tx_get;
    for (;;)
    {
        if (txget == port->tx_put){
            break;
        }
		if(HAL_SUCCESS != uart_write_hw_fifo(port, port->tx_fifo[txget & (port->tx_fifo_size -1)])){
        	ret = 0;
            break;
        }
        txget ++;
		if(loop ++ > 32){
			break;
		}
    }

	//istate = OS_DisableFiqIrq();
    port->tx_get = txget;
    port->locking --;
	OS_RestoreFiqIrq(istate);
#endif //CFG_B2B_SIMU

	return ret;
}

NO_FLASH_IRQ_FUNC PRIVATE void uart_irq_handler(struct hal_uart_port *port)
{
	u8 regdata, data;
	u32 rxput;

	regdata = uart_read_IIR(port);
	if(uart_is_real_have_rx(regdata)){
		if(uart_is_have_rx(port)){
			rxput = port->rx_put;
			while((int)(rxput - port->rx_get) < port->rx_fifo_size){
				if(HAL_SUCCESS != uart_recv(port, &data)){
					break;
				}
				port->rx_fifo[rxput & (port->rx_fifo_size - 1)] = data;
				//iot_printf("%02X", data);
				rxput ++;
				port->rx_put = rxput;
			}

			if((int)(port->rx_put - port->rx_get) >= (port->rx_fifo_size - 4)){ 
				 //hal_uart_intr_en(port, 0);
				 uart_disable_rx_irq(port);
				 port->rx_pending = 1;
			}	

			if (port->rx_callback != NULL){
				port->rx_callback((void *)port);
			}
		}
		else{
			iot_printf("restart regdata:0x%x\n", regdata);
			uart_fifo_restart(port, regdata);
		}
	}

    //clear TX int, send all data.
	if(uart_is_can_tx(port)){
		//clear tx empty interrupt
		regdata = READ_REG8(port->regs->REG1.IER);
		WRITE_REG8(port->regs->REG1.IER, regdata & (~UARTC_IER_THRE));
		//sw fifo data fill to hw fifo
	    uart_sw2hw_fifo_in_irq(port);	
	}
}

NORELOC PRIVATE SEC_TEXT_L1_FUNC void UART1_IrqHandler(unsigned Priority)
{
	uart_irq_handler(&uart_port[0]);
}

NORELOC PRIVATE SEC_TEXT_L1_FUNC void UART2_IrqHandler(unsigned Priority)
{
	uart_irq_handler(&uart_port[1]);
}

NORELOC PRIVATE SEC_TEXT_L1_FUNC void UART3_IrqHandler(unsigned Priority)
{
	uart_irq_handler(&uart_port[2]);
}

void SEC_TEXT_L1_FUNC UART_General_IrqHandler(unsigned Priority)
{
	uint32 irqSource;
	
	irqSource = HW_READ_REG(WIFI_2ND_INT_SOURCE_ADDR);
	if(irqSource & UART1_2ND_INT) {
		UART1_IrqHandler(Priority);
	}
	if(irqSource & UART2_2ND_INT) {
		UART2_IrqHandler(Priority);
	}
	if(irqSource & UART3_2ND_INT) {
		
		UART3_IrqHandler(Priority);
	}

}


struct hal_uart_port * hal_uart_get_port(u8 uart_no)
{
	struct hal_uart_port *port = NULL;

    if(uart_no == UART_1){
		port = &uart_port[0];
	}    
    else if(uart_no == UART_2){
		port = &uart_port[1];
	}
	else if(uart_no == UART_3){
		port = &uart_port[2];
	}

	return port;
}


void hal_uart_intr_en(struct hal_uart_port *port, u8 en)
{
#if UART_SW_RTS_CTRL
	uart_rts_set_sw(!en);
#endif
	if(en){
		hal_global_int_en(port->uart_irq_no);
	}
	else{
		hal_global_int_dis(port->uart_irq_no);	
	}	
}

void hal_uart_rx_callback_register(u8 uart_no, int (*rx_callback) (void *port))
{
    if(uart_no == UART_1){
		uart_port[0].rx_callback = rx_callback;
	}    
    else if(uart_no == UART_2){
		uart_port[1].rx_callback = rx_callback;
	}
	else if(uart_no == UART_3){
		uart_port[2].rx_callback = rx_callback;
	}
}

int hal_uart_init(u8 uart_no, hal_uart_config_t *config)
{
	static bool first_param_init_done = false;
	struct hal_uart_port *port;
	int i;

	if (!first_param_init_done){
		//init used-UART2
		uart_port[UART_2].regs = (ATBM_UART_REGS_T *) APB_UART_REGS_2;
		uart_port[UART_2].uart_no = UART_2;
		uart_port[UART_2].uart_irq_no = DEV_INT_NUM_UART;
		uart_port[UART_2].uart_mode = UART_DUAL_MODE;
		uart_port[UART_2].tx_fifo_size = TMP_UART_BUF_SIZE;
		uart_port[UART_2].rx_fifo_size = TMP_UART_BUF_SIZE;
		uart_port[UART_2].tx_fifo = uart_tmp_tx_buf;
		uart_port[UART_2].rx_fifo = uart_tmp_rx_buf;
		first_param_init_done = true;
	}

	if(uart_no > UART_3){
		return HAL_FAILURE;
	}

	if((config->tx_fifo == NULL) || (config->rx_fifo == NULL) || (config->tx_fifo_size < 2) || (config->rx_fifo_size < 2)){
		return HAL_FAILURE;
	}

	//fifo size must set 2 ^ n
	if((config->tx_fifo_size & (config->tx_fifo_size-1)) || (config->rx_fifo_size & (config->rx_fifo_size-1))){
		return HAL_FAILURE;
	}

	if(config->uart_mode  > UART_QUAD_MODE){
		return HAL_FAILURE;
	}

	if((config->uart_mode  == UART_DUAL_MODE) && (config->gpio_local > UART_DUAL_LOCAL14)){
		return HAL_FAILURE;
	}
	
	if((config->uart_mode  == UART_QUAD_MODE) && (config->gpio_local > UART_QUAD_LOCAL6)){
		return HAL_FAILURE;
	}

	port = &uart_port[uart_no];
	memset(port, 0, sizeof(struct hal_uart_port));

    if(uart_no == UART_1){
        port->regs = (ATBM_UART_REGS_T *) APB_UART_REGS;
		port->uart_irq_no = DEV_INT_NUM_UART;
		HW_WRITE_REG_BIT(PWR_SMU_INT_PATH, 16, 16, 1);		//uart1  connect to wifi cpu
    }
    else if(uart_no == UART_2){
        port->regs = (ATBM_UART_REGS_T *) APB_UART_REGS_2;
		port->uart_irq_no = DEV_INT_NUM_UART;
		HW_WRITE_REG_BIT(PWR_SMU_INT_PATH, 16+1, 16+1, 1);		//uart1  connect to wifi cpu
    }
	else if(uart_no == UART_3){
        port->regs = (ATBM_UART_REGS_T *) APB_UART_REGS_3;
		port->uart_irq_no = DEV_INT_NUM_UART;
		HW_WRITE_REG_BIT(PWR_SMU_INT_PATH, 16+2, 16+2, 1);		//uart1  connect to wifi cpu
	}

	IRQ_RegisterHandler(DEV_INT_NUM_UART, UART_General_IrqHandler);

	port->uart_no = uart_no;
	port->uart_mode = config->uart_mode;
	port->tx_fifo_size = config->tx_fifo_size;
	port->rx_fifo_size = config->rx_fifo_size;
	port->tx_fifo = config->tx_fifo;
	port->rx_fifo = config->rx_fifo;

	uart_enable(uart_no, config->uart_mode, config->gpio_local);
	
	WRITE_REG8(port->regs->REG1.IER, 0x00);
	WRITE_REG8(port->regs->LCR, 0x00);

	uart_set_baudrate(port, UART_DEFAULT_BPS);

	/* Setup parity, data bits, and stop bits */
	WRITE_REG8(port->regs->LCR, (UARTC_LCR_PARITY_NONE | UARTC_LCR_BITS8 | UARTC_LCR_STOP1));

	/* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
	WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET |
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));

	/* Read registers to clear all pending bits */
	CLR_REG(port->regs->REG3.LSR);
	CLR_REG(port->regs->REG0.RBR);
	CLR_REG(port->regs->REG2.IIR);
	CLR_REG(port->regs->MSR);

	/* Enable UART and receive interrupts */
	WRITE_REG8(port->regs->REG1.IER, UARTC_IER_RDR | UARTC_IER_THRE | UARTC_IER_TMO_INT_EN);
	
	/* Read registers to clear all pending bits again for lucky */
	CLR_REG(port->regs->REG3.LSR);
	CLR_REG(port->regs->REG0.RBR);
	CLR_REG(port->regs->REG2.IIR);
	CLR_REG(port->regs->MSR);

	hal_global_int_en(port->uart_irq_no);

	return HAL_SUCCESS;
}

int hal_uart_write_hw_fifo(u16 uart_no, u8 data)
{
	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_write_hw_fifo(port, data);
	}
	else{
		return HAL_FAILURE;
	}
}

int hal_uart_write_sw_fifo(u16 uart_no, u8 data, u8 try_send)
{
	struct hal_uart_port *port = NULL;
	u32 istate;
	u32 txput;
	
    port = hal_uart_get_port(uart_no);
#if DEBUG_HARDWARE_WDT_IE
	istate = OS_DisableFiqIrq_uart();
#else
	istate = OS_DisableFiqIrq();
#endif
	txput = port->tx_put;
	if ((txput - port->tx_get) < port->tx_fifo_size) 
	{
		port->tx_fifo[txput & (port->tx_fifo_size -1 )] = data;
		txput ++;
		port->tx_put = txput;
		OS_RestoreFiqIrq(istate);
		if (try_send)
		{
			uart_sw2hw_fifo_in_irq(port);
		}
		return HAL_SUCCESS;
	}
	else {
		OS_RestoreFiqIrq(istate);
		uart_sw2hw_fifo_in_irq(port);
		return HAL_FAILURE;
	}	
}
/**
 * return 剩余长度
 * 
int hal_uart_write_sw_buf(u16 uart_no, u8 data,int len, u8 try_send)
{
	struct hal_uart_port *port = NULL;
	u32 istate;
	u32 txput;
	int ret = 0;
	int i;
	
    port = hal_uart_get_port(uart_no);
	
	istate = OS_DisableFiqIrq();
	
	txput = port->tx_put;
	for(i=len;i>0;i--)
	{

		if ((txput - port->tx_get) < port->tx_fifo_size) 
		{
			port->tx_fifo[txput & (port->tx_fifo_size -1 )] = data;
			txput ++;
			port->tx_put = txput;
			len--;
		}
		else {
			ret = len;
			break;
		}	
	}
	
	OS_RestoreFiqIrq(istate);
	if (try_send)
	{
		uart_sw2hw_fifo_in_irq(port);
	}
	return ret;
}
*/



int hal_uart_try_send(u8 uart_no)
{
	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_sw2hw_fifo_in_irq(port);
	}
	else{
		return HAL_FAILURE;
	}
}

int hal_uart_clear_rx_fifo(u8 uart_no)
{
	struct hal_uart_port *port;
	
	port = hal_uart_get_port(uart_no);

	if(port){
		port->rx_get = 0;
		port->rx_put = 0;
		if(port->rx_pending){
			if((int)(port->rx_put - port->rx_get) < (port->rx_fifo_size - 4)){ 
				 //hal_uart_intr_en(port, 1);
				 uart_enable_rx_irq(port);
				 port->rx_pending = 0;
			}	
		}
		return HAL_SUCCESS;
	}
	else{
		return HAL_FAILURE;
	}
}

int hal_uart_rx_fifo_full(u8 uart_no)
{
	struct hal_uart_port *port;
	u32 rx_pending;
	
	port = hal_uart_get_port(uart_no);

	if(port){
		if((int)(port->rx_put - port->rx_get) < port->rx_fifo_size){
			return 0;
		}
		else{
			return 1;
		}
	}else{
		return HAL_FAILURE;
	}
}

int hal_uart_get_tx_fifo(u8 uart_no)
{
	struct hal_uart_port *port;
	u32 tx_pending;
	
	port = hal_uart_get_port(uart_no);

	if(port){
		tx_pending = port->tx_put - port->tx_get;
		return (port->tx_fifo_size - tx_pending);
	}else{
		return HAL_FAILURE;
	}
}

int hal_uart_read_byte(u8 uart_no, u8 *data)
{
	struct hal_uart_port *port = NULL;
	u32 istate;
	u32 rxget;
	int ret;
	
    port = hal_uart_get_port(uart_no);

	if(port == NULL){
		return HAL_FAILURE;
	}

	istate = OS_DisableFiqIrq();
	rxget = port->rx_get;
	if (rxget < port->rx_put) 
	{
		*data = port->rx_fifo[rxget & (port->rx_fifo_size - 1)];
		port->rx_fifo[rxget & (port->rx_fifo_size - 1)] = 0;
		rxget ++;
		port->rx_get = rxget;	
		ret = HAL_SUCCESS;
	}
	else {
		ret =  HAL_FAILURE;
	}
	
	if(port->rx_pending){
		if((int)(port->rx_put - port->rx_get) < (port->rx_fifo_size - 4)){ 
			 //hal_uart_intr_en(port, 1);
			 uart_enable_rx_irq(port);
			 port->rx_pending = 0;
		}	
	}
	
	OS_RestoreFiqIrq(istate);

	return ret;
}

NOCACHE_NOFLASH_FUNC int hal_uart_change_params(u8 uart_no, u32 rate, u8 data_len,  u8 stopbits, u8 parity)
{
	struct hal_uart_port *port = NULL;
	u8 u8mask = 0;

    port = hal_uart_get_port(uart_no);

	if(port == NULL){
		return HAL_FAILURE;
	}

	if((rate < 9600)||(rate  > 2000000))	 //Invalide rate parameters <9600  or >1M, set default UART1_BAUD_RATE :115200                    
	{
		rate = UART_DEFAULT_BPS;
	}
	
	/* Setup baud rate */ 
	uart_set_baudrate(port, rate);

	if(parity == 2){	
		u8mask |= UARTC_LCR_PARITY_EVEN;
	}
	else if(parity == 1){	
		u8mask |= UARTC_LCR_PARITY_ODD;
	}
	else{
		u8mask |= UARTC_LCR_PARITY_NONE;
	}
	
	if(data_len == 5){	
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
	
	if((stopbits == 2) && (data_len == 5)){
		u8mask |= UARTC_LCR_STOP2;
	}
	else if((stopbits == 3) && (data_len != 5)){
		u8mask |= UARTC_LCR_STOP2;
	}
	else {
		u8mask |= UARTC_LCR_STOP1;
	}

	/* Setup parity, data bits, and stop bits */
	WRITE_REG8(port->regs->LCR, u8mask);

	CLR_REG(port->regs->REG3.LSR);
	CLR_REG(port->regs->REG0.RBR);
	CLR_REG(port->regs->REG2.IIR);
	CLR_REG(port->regs->MSR);

	/* Enable UART and receive interrupts */
	WRITE_REG8(port->regs->REG1.IER, UARTC_IER_RDR | UARTC_IER_THRE | UARTC_IER_TMO_INT_EN);

	/* Read registers to clear all pending bits again for lucky */
	CLR_REG(port->regs->REG3.LSR);
	CLR_REG(port->regs->REG0.RBR);
	CLR_REG(port->regs->REG2.IIR);
	CLR_REG(port->regs->MSR);

	return HAL_SUCCESS;
}

NOCACHE_NOFLASH_FUNC PUBLIC void hal_uart_rts_cts_set(u8 uart_no, u8 flow_ctrl)
{
	u8 tmp;
	u32 rts_mux_reg = 0;
	u32 cts_mux_reg = 0;
	struct hal_uart_port *port = NULL;

    port = hal_uart_get_port(uart_no);

	if(port == NULL){
		return;
	}

	if(port->uart_mode != UART_QUAD_MODE){
		//iot_printf("UART mode is not QUAD, do not support RTS/CTS\n");
		return;
	}
	
	if (flow_ctrl == 2)
	{
		/* auto-cts only*/
		tmp = READ_REG8(port->regs->MCR);
		tmp &= ~(UARTC_MCR_RTS);
		tmp |= BIT(5);
		WRITE_REG8(port->regs->MCR, tmp);
	}else if ((flow_ctrl == 3) || (flow_ctrl == 1))
	{
		/* enable rts/cts*/
		tmp = READ_REG8(port->regs->MCR);
		tmp |= UARTC_MCR_RTS | BIT(5);
		WRITE_REG8(port->regs->MCR, tmp);
	}else
	{
		/* disable rts/cts*/
		tmp = READ_REG8(port->regs->MCR);
		tmp &= ~((UARTC_MCR_RTS)|BIT(5));
		WRITE_REG8(port->regs->MCR, tmp);
	}
}

FLASH_FUNC PUBLIC int hal_uart_is_tx_empty(u8 uart_no)
{
	struct hal_uart_port *port = NULL;
	
	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_is_tx_empty(port);
	}
	else{
		return 0;
	}
}

void hal_uart_all_reset()
{
	//reset uart 1/2
	HW_WRITE_REG_BIT(SMU_BASE+0x74,20,19,0);
}

PUBLIC void hal_uart_power_resume(void)
{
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

PUBLIC void hal_uart_power_suspend(void)
{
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

}


int uart_read_hw_fifo_dma(struct hal_uart_port *port, u8 *data, u16 length)
{
	uint32 regVlaue;
	//uint32 			readyFlag = 0;
	volatile UINT32 *reg_addr;
    uint32 dma_control = 0;
    uint32 dma_timer_addr = 0;
   

	iot_printf("port->regs->REG2.FCR %p\n",&port->regs->REG2.FCR);
    /* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
	WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET|
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL1));

	WRITE_REG8(port->regs->REG2.FCR, (UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET | UARTC_FCR_DMA_EN|
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL1));
	iot_printf("addr %p,data %x\n",&port->regs->REG2.FCR,(UARTC_FCR_FIFO_EN |
			 	UARTC_FCR_RFIFO_RESET	| UARTC_FCR_TFIFO_RESET | UARTC_FCR_DMA_EN|
			 	UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL1));

    dma_control =  // DMA_CH_CTRL_SBINF(DMA_INF_IDX1)           | 
                   // DMA_CH_CTRL_DBINF(DMA_INF_IDX1)         |
                    DMA_CH_CTRL_SBSIZE(DMA_BSIZE_1)         |
                    DMA_CH_CTRL_SWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_DWIDTH(DMA_WIDTH_BYTE)      |
                    DMA_CH_CTRL_SMODE_HANDSHAKE         |
                    DMA_CH_CTRL_SRCADDR_FIX             |
                    DMA_CH_CTRL_DSTADDR_INC             |
                    DMA_CH_CTRL_SRCREQ(DMAD_CHANNEL_UART_RX)   |
                    DMA_CH_CTRL_INTABT              |
                    DMA_CH_CTRL_INTERR              |
                    DMA_CH_CTRL_INTTC               |
                    DMA_CH_CTRL_ENABLE;

	//dma set
	reg_addr = DMA_CHANNEL_REG_ADDR(DMAD_CHANNEL_UART_RX);
	//reg_addr = (volatile UINT32 *)(DMA_CHANNEL_BASE + ((u32)DMAD_CHANNEL_UART_RX * 0x14));
	OUT32(reg_addr+1, (uint32)(&(port->regs->REG0.RBR)));
	
	iot_printf("addr %p,data %x\n",reg_addr+1, (uint32)(&(port->regs->REG0.RBR)));

	//if(((uint32)((u8 *)data)) < SRAM_ADDRESS)   {
	//	OUT32(reg_addr+2, (((uint32)((u8 *)data))|((uint32)0x10000000)));
	//}else{
		OUT32(reg_addr+2, data);
		iot_printf("addr %p,data %x\n",reg_addr+2, (uint32)data);
	//}             
	OUT32(reg_addr+3, length); //no need to dma transfer more than real length
	iot_printf("addr %p,data %x\n",reg_addr+3, (uint32)length);
	OUT32(reg_addr,  dma_control); 
	iot_printf("addr %p,data %x\n",reg_addr, (uint32)dma_control);
 
					//0x202A8551
					//0x20028301
	/* OUT32(reg_addr, (0<<ATCDMAC100_CHCTRL_SRCWDTH_OFFSET) |
					(0<<ATCDMAC100_CHCTRL_SRCBRST_OFFSET)|//ATCDMAC100_CHCTRL_SRCBRST_MASK  // 1<<RX_FIFO_TH   |
					(0<<ATCDMAC100_CHCTRL_DSTWDTH_OFFSET) |
					(1<<ATCDMAC100_CHCTRL_SRCMODE_OFFSET)|
					(2<<ATCDMAC100_CHCTRL_SRCADDR_OFFSET)|
					(DMAD_CHANNEL_INPUT_UART<<ATCDMAC100_CHCTRL_SRCREQ_OFFSET)|
					(1 << ATCDMAC100_CHCTRL_INTABT_OFFSET) |
					(1 << ATCDMAC100_CHCTRL_INTERR_OFFSET) |
					(0 << ATCDMAC100_CHCTRL_INTTC_OFFSET) |
					1);  */
	dma_timer_addr = DMAC_BASE + 0x10 + (DMAD_CHANNEL_UART_RX*4);
	/*
8.2.2.1	Time interval register（offset 0x38）
Name	Bit	Type	Description	Reset
Reserved	31:8	-	-	0
Time interval	7:0	W/R	计时粒度控制，单位DMA clk；
计时的时钟周期为Time interval+1	8’d79

8.2.2.2	Channel N timer config register（offset 0x10）
Name	Bit	Type	Description	Reset
Reserved	31:17	-	-	0
Timer_en	16	W/R	本channel的timer使能控制，1为使能	0
Timer config	15:0	W/R	本channel的timer参数，按照time interval计时。当计时器计数到该参数时timeout；
Timeout（DMAclk数）=（Timer config+1）*（Time interval+1）	16’h0
DMA channel1~ channel7的timer config寄存器功能定义域channel0一致，地址如下：
DMA channel1 timer config register（offset 0x14）
DMA channel2 timer config register（offset 0x18）
DMA channel3 timer config register（offset 0x1c）
DMA channel4 timer config register（offset 0x20）
DMA channel5 timer config register（offset 0x24）
DMA channel6 timer config register（offset 0x28）
DMA channel7 timer config register（offset 0x2c）
	*/
	OUT32((DMAC_BASE+0x38), 0xfff);
	OUT32(dma_timer_addr,   BIT(16)|100000);//10000=512ms
	
	iot_printf("dma_timer_addr:0x%x,time %d,length %d\n", dma_timer_addr,HAL_TIME_US(),length);
	iot_printf("dma_base_addr:0x%p dma_control :0x%x data:0x%x\n", reg_addr, dma_control, data);
	//hal_global_int_dis(port->uart_no);
	
	/* Enable UART and receive interrupts */
	WRITE_REG8(port->regs->REG1.IER, /*UARTC_IER_RDR |*/ UARTC_IER_THRE);
    return HAL_SUCCESS;	
}

void hal_uart_dma_init(u8 uart_no)
{
	uart_port[0].regs =(volatile struct ATBM_UART_REGS *) APB_UART_REGS;
	uart_port[1].regs =(volatile struct ATBM_UART_REGS *) APB_UART_REGS_2;
	uart_port[2].regs =(volatile struct ATBM_UART_REGS *) APB_UART_REGS_3;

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
     // HW_WRITE_REG_BIT(0x1610013c, 28, 24, 3);//DMA req select   dma_bit3_sel-->set spi2_rx input     
     // HW_WRITE_REG_BIT(0x161001B0,   4, 0, 2);  //DMA req select  dma_bit4_sel-->set spi2_tx output
   //DMA channel select.
    if(uart_no == UART_1){ 
		dma_dev_map(AHB_REQN_UART1_RX,DMAD_CHANNEL_UART_RX);
		dma_dev_map(AHB_REQN_UART1_TX,DMAD_CHANNEL_UART_TX);
       //HW_WRITE_REG_BIT(0x161001B0, 9, 5,   0x0a);     //DMA req select  dma_bit5_sel-->set uart1_tx output
       // HW_WRITE_REG_BIT(0x161001B0, 14,10, 0x0b);       //DMA req select  dma_bit6_sel-->set uart1_rx output
    }
    else if(uart_no == UART_2){		
		dma_dev_map(AHB_REQN_UART2_RX,DMAD_CHANNEL_UART_RX);
		dma_dev_map(AHB_REQN_UART2_TX,DMAD_CHANNEL_UART_TX);
       // HW_WRITE_REG_BIT(0x161001B0, 9, 5,   0x0c);     //DMA req select  dma_bit5_sel-->set uart2_tx output
       // HW_WRITE_REG_BIT(0x161001B0, 14,10, 0x0d);       //DMA req select  dma_bit6_sel-->set uart2_rx output
		iot_printf("DMA select UART2-->DMA chan 5-6");
    }
	else if(uart_no == UART_3){		
		dma_dev_map(AHB_REQN_UART3_RX,DMAD_CHANNEL_UART_RX);
		dma_dev_map(AHB_REQN_UART3_TX,DMAD_CHANNEL_UART_TX);
       // HW_WRITE_REG_BIT(0x161001B0, 9, 5,   0x0e);     //DMA req select  dma_bit5_sel-->set uart3_tx output
       // HW_WRITE_REG_BIT(0x161001B0, 14,10, 0x0f);       //DMA req select  dma_bit6_sel-->set uart3_rx output
	}

	// //initial uart dma	
    Atbm_Dma_init(DMAD_CHANNEL_UART_RX, NULL);    
    Atbm_Dma_init(DMAD_CHANNEL_UART_TX, NULL);
	
	
	// if(hal_create_semaphore(&dma_sem[DMAD_CHANNEL_UART_RX], 0, 1) == HAL_FAILURE){
	// 	iot_printf("dma creat_semaphore fail\n");
	// 	return;
	// }
}

int hal_uart_send_dma(u8 uart_no, u8 *data, u16 length)
{
	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_write_hw_fifo_dma(port, data, length);
	}
	else{
		return HAL_FAILURE;
	}
}
int hal_uart_receive_dma(u8 uart_no, u8 *data, u16 length)
{
	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);

	if(port){
		return uart_read_hw_fifo_dma(port, data, length);
	}
	else{
		return HAL_FAILURE;
	}
}

void hal_uart_dma_close(u8 uart_no)
{	
	volatile UINT32 *reg_addr;
	
    uint32 dma_timer_addr = 0;
	struct hal_uart_port *port = NULL;


	reg_addr = DMA_CHANNEL_REG_ADDR(DMAD_CHANNEL_UART_RX);
	OUT32(reg_addr, BIT(1)|BIT(2)|BIT(3));
	
	dma_timer_addr = DMAC_BASE + 0x10 + (DMAD_CHANNEL_UART_RX*4);

    OUT32(dma_timer_addr,  0xffff); // BIT(16)|0xffff
	port = hal_uart_get_port(uart_no);
	WRITE_REG8(port->regs->REG2.FCR,
					 ( UARTC_FCR_FIFO_EN	 |
					  UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));
	/* Enable UART and receive interrupts */
	WRITE_REG8(port->regs->REG1.IER, UARTC_IER_RDR | UARTC_IER_THRE  | UARTC_IER_TMO_INT_EN);
}

void hal_uart_dma_clear_fifo(u8 uart_no)
{	struct hal_uart_port *port = NULL;

	port = hal_uart_get_port(uart_no);
	/* Enable and reset FIFO, setup FIFO INT trigger threshold TX=9, RX=8 */
	//OUT8((u32)port->regs  + UARTC_FCR_OFFSET,
	WRITE_REG8(port->regs->REG2.FCR,
			(UARTC_FCR_FIFO_EN |
			 UARTC_FCR_RFIFO_RESET | 
			 UARTC_FCR_TFIFO64_TRGL49 | UARTC_FCR_RFIFO64_TRGL56));
}


#if (FPGA==1)
#include "lmac_os.h"
#define FPGA_UART_DEBUG 0
#define FPGA_CMD_RX_BUF_SIZE	64
#define FPGA_CMD_UART_BPS		1000000

void uart_int_connect_wifi(void)
{
	HW_WRITE_REG_BIT(0x16100108, 16, 16, 0x1);
	HW_WRITE_REG_BIT(0x16100108, 24, 24, 0x0);
}

PUBLIC int UART_Send_RfBoard(uint8 Data)
{
    if(HAL_SUCCESS != uart_write_hw_fifo(hal_uart_get_port(UART_1), Data)){
		return 0;
	}
	else{
		return 1;
	}
}

u8 uartcmd[23][32]={	
	"cl 1 \n",						//#define PHY_CHANNEL_NUM_CMD 0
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
	"wmem 0acc0184 c0000018 \n", 	// change to 40M  PHY_CHANNEL_TYPE_40M_CMD
	"wmem 0acc0184 c0000010 \n", 	// change to 20M  PHY_CHANNEL_TYPE_20M_CMD
	"wmem 0acb8804 00000005 \n", 	// change t0 rfmode  PHY_CHANNEL_TYPE_RF_ENABLE_CMD	
	"clT 0 \n",						// #define PHY_CHANNELTYPE_CMD 17
	"clT 0 \n",
	"clT 2 \n",
	"clT 3 \n",
	"rfrmem acb890c 4 \n",	// #define PHY_DC_CALI_CMD1     21
	"rfrmem acb8914 4 \n" 	// #define PHY_DC_CALI_CMD2     22
};

typedef struct RF_CONSOLE_LOCAL_S
{    volatile uint32     RxPut;
    uint32              RxGet;
    uint8               LastChar;
    uint8               test_step;
    uint8               resp_succ;
    uint8               Padding[1];
    uint32              resp_data;
    uint8               RxBuffer[FPGA_CMD_RX_BUF_SIZE];
}RF_CONSOLE_LOCAL;

DTCM_ZI RF_CONSOLE_LOCAL  uart_rf_console;

PUBLIC void uart_resp(void)
{
    unsigned RxPut;
	int loop = 10000;
	int cnt;
    char *arg;
	uint8 Data;
	//DBG_Printf("uart_resp++\n");

    RxPut = 0;
    while(RxPut < FPGA_CMD_RX_BUF_SIZE)
    {
        Data = 0;
        if (HAL_SUCCESS != uart_recv(hal_uart_get_port(UART_1), &Data))
        {
        	if(loop<0) {
				iot_printf("uart_resp timeout\n");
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
		
		iot_printf("Data:%x\n",Data);

        uart_rf_console.LastChar = Data;
        uart_rf_console.RxBuffer[RxPut & (FPGA_CMD_RX_BUF_SIZE -1)] = (uint8)Data;
        RxPut ++;
        uart_rf_console.RxPut = RxPut;
		if(RxPut > 32){
			iot_printf("uart_resp err%d %s\n",RxPut,uart_rf_console.RxBuffer);
			break;
		}
        if ((Data == '\r') || (Data == '\n'))
        {
        	if(RxPut != 12){
				iot_printf("uart_resp err%d\n",RxPut);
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
			iot_printf("rf:%s\n",uart_rf_console.RxBuffer);
			if(memcmp("Mem",arg,3)){
				iot_printf("uart_resp err1\n");
			}
			else {
				arg += 3;
				arg[8]=0;
				//DBG_Printf("[rf]:[arg] %s\n",arg);
				CmdLine_GetHex(&arg, &uart_rf_console.resp_data );
				iot_printf("[rf]:[rsp] %x\n",uart_rf_console.resp_data);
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
	while (HAL_SUCCESS == uart_recv(hal_uart_get_port(UART_1), &rxdata)){
	}

	u32 IState = lmac_DisableIrq();
	while(1){
		
		while(!UART_Send_RfBoard(data))
		{
			loop2++;
			if(loop2 > 1000000){
				KASSERT(0);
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
	if((cmd == PHY_DC_CALI_CMD1)||(cmd == PHY_DC_CALI_CMD2)){
		uart_rf_console.resp_data =0;
		uart_resp();
		//uart_resp();
	}
	lmac_RestoreIrq(IState);
	Console_SetPolling(0);
#endif
	return uart_rf_console.resp_data ;
}

DTCM_ZI uint8 fpga_cmd_tx_buf[32];
DTCM_ZI uint8 fpga_cmd_tx_buf[32];

int atbm_uart_fpga_cmd_callback(void *port)
{
	u8 data;
	while(hal_uart_read_byte(UART_1, (u8 *)&data) == HAL_SUCCESS);
	return data;
}

void UART1_Init()
{
	hal_uart_config_t config;
	
	config.uart_mode = UART_DUAL_MODE;
	config.gpio_local = UART_DUAL_LOCAL6;
	config.tx_fifo_size = 32;
	config.rx_fifo_size = 32;
	config.tx_fifo = fpga_cmd_tx_buf;
	config.rx_fifo = fpga_cmd_tx_buf;
	hal_uart_init(UART_1, &config);
	hal_uart_change_params(UART_1, FPGA_CMD_UART_BPS, 8, 1, 0);
	hal_uart_rx_callback_register(UART_1, atbm_uart_fpga_cmd_callback);
}

#endif
/*

DTCM_ZI uint8 fpga_cmd_tx_buf[32];
DTCM_ZI uint8 fpga_cmd_tx_buf[32];

int atbm_uart_fpga_cmd_callback(void *port)
{
	u8 data;
	while(hal_uart_read_byte(UART_1, (u8 *)&data) == HAL_SUCCESS);
	return data;
}

void UART1_Init()
{
	hal_uart_config_t config;
	
	config.uart_mode = UART_DUAL_MODE;
	config.gpio_local = UART_DUAL_LOCAL2;
	config.tx_fifo_size = 32;
	config.rx_fifo_size = 32;
	config.tx_fifo = fpga_cmd_tx_buf;
	config.rx_fifo = fpga_cmd_tx_buf;
	hal_uart_init(UART_1, &config);
	hal_uart_change_params(UART_1, 115200, 8, 1, 0);
	//hal_uart_rx_callback_register(UART_1, atbm_uart_fpga_cmd_callback);
}
*//* 
#define DMA_MAX_RX_SIZE			1024
//注意！！！ dma buffer 必须用sram 
PASRAM_ZI static u8 rx_dma_buf[DMA_MAX_RX_SIZE];
static int uart_dma_task_ready = 0;
static 	hal_thread_t dma_th;
int task_suspend=0;
#define CUS_UART_NUM UART_1
#define CUS_TX_BUF_SIZE 1024
#define CUS_RX_BUF_SIZE 1024
uint8 cus_tx_buf[CUS_TX_BUF_SIZE];
uint8 cus_rx_buf[CUS_RX_BUF_SIZE];

u32 atbm_uart_dma_get_rxlen()
{
	volatile UINT32 *reg_addr;
	reg_addr = DMA_CHANNEL_REG_ADDR(DMAD_CHANNEL_UART_RX);
	return DMA_MAX_RX_SIZE - HW_READ_REG(reg_addr+3);
}
void uart_dma_rx_task(void *arg)
{
	int rx_len=0;
	u32 istate;
    //hal_global_int_dis(CUS_UART_NUM);
	hal_uart_receive_dma(CUS_UART_NUM, rx_dma_buf, DMA_MAX_RX_SIZE);
	hal_system_set_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
	uart_dma_task_ready=1;
	iot_printf("uart_dma_task_ready:%d\n",uart_dma_task_ready);
	while(1)
	{
		hal_sleep(10);
		istate = OS_DisableFiqIrq();
		rx_len = atbm_uart_dma_get_rxlen();
#if 0
		if(rx_len == DMA_MAX_RX_SIZE){
			//hal_global_int_dis(CUS_UART_NUM);
			totallen+=rx_len;
			hal_uart_receive_dma(CUS_UART_NUM, rx_dma_buf, DMA_MAX_RX_SIZE);
			iot_printf("restart dma rx...\n");
		}
#else
		totallen+=rx_len;
		hal_uart_receive_dma(CUS_UART_NUM, rx_dma_buf, DMA_MAX_RX_SIZE);
#endif
		OS_RestoreFiqIrq(istate);
		if(task_suspend){
			iot_printf("dma rx suspend...\n");
			hal_uart_dma_close(CUS_UART_NUM);
			hal_system_clear_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
			hal_suspend_thread(NULL);
			hal_uart_receive_dma(CUS_UART_NUM, rx_dma_buf, DMA_MAX_RX_SIZE);
			hal_system_set_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
			iot_printf("%s resume...\n",__func__);
		}
	}
	hal_uart_dma_close(CUS_UART_NUM);
    //hal_global_int_en(CUS_UART_NUM);
	hal_system_clear_powerbusy(SYS_SLEEP_BUSY_EVENT_UART);
}
int uart_dma_demo()
{
	hal_uart_config_t config;
	config.uart_mode = UART_DUAL_MODE;
	config.gpio_local = UART_DUAL_LOCAL2;
	config.tx_fifo_size = CUS_TX_BUF_SIZE;
	config.rx_fifo_size = CUS_RX_BUF_SIZE;
	config.tx_fifo = cus_tx_buf;
	config.rx_fifo = cus_rx_buf;

	if (hal_uart_init(CUS_UART_NUM, &config)){
		return -1;
	}
	hal_uart_dma_init(CUS_UART_NUM);
	if(uart_dma_task_ready!=1){
		dma_th.fn = uart_dma_rx_task;
		dma_th.name = "uart_dma";
		dma_th.ptos = NULL;
		dma_th.stack_size = 2048;
		dma_th.arg = NULL;
		dma_th.prio = 9;
		dma_th.task = NULL;
		if(hal_create_thread(&dma_th) != HAL_SUCCESS){
			iot_printf("dma thread init fail\n");
			return -1;
		}
	}
	hal_resume_thread(&dma_th);
}
 */