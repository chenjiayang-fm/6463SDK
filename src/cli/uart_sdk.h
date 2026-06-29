
#ifndef __UART_SDK_H__
#define __UART_SDK_H__

#define MHz         1000000
#define UARTC_CLOCK      (40 * MHz)		/* in WIFI, 40M Hz*/
#define UARTC_CLOCK_40   (40 * MHz)
#define UARTC_CLOCK_80   (80 * MHz)
#define UARTC_CLOCK_160  (160 * MHz)
#define APB_BRG_ADDRESS                	(0x16000000)

#define APB_UART_REGS                  	(APB_BRG_ADDRESS+0x200000)
#define APB_UART_REGS_2          		(APB_BRG_ADDRESS+0x300000)
#define APB_UART_REGS_3          		(0x17600000)

#define USE_CMD_LINE     				1
#define USE_CONSOLE_UART				1

#define SYS_PWR_EVENT_HOST_WUP          0x00000001
#define SYS_PWR_EVENT_CMD_LINE_BUSY     0x00000020
extern void ITCM Atomic_SetUint32(uint32 * pData, uint32 Bits);
//#define lmac_SetPowerBusyEvent(_e)  Atomic_SetUint32((uint32 *)&sPlatformGlobal.PowerBusyEvents, (_e))



extern  void CmdLine_SetEvent();
extern  uint32 ITCM lmac_DisableIrq();
extern  void ITCM lmac_RestoreIrq(uint32 IState);

#endif // __UART_SDK_H__
