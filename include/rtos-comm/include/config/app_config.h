#ifndef __APP_CONFIG_H__
#define __APP_CONFIG_H__
/*
 * App config
 */
#ifdef CFG_B2B_SIMU
#define CPU_CLK	(80 * MHz)
#define TICK_HZ	 1000
///#define UARTC_CLOCK  	(20 * MHz)	/* in XC7, 20M Hz*/
#else /*CFG_B2B_SIMU*/
#define CPU_CLK	(80 * MHz)
//#define UARTC_CLOCK  	(20 * MHz)	/* in XC7, 20M Hz define in cfg_cw1260_iot_fpga.h*/
#define TICK_HZ		100
#endif //CFG_B2B_SIMU


/*
*********************************************************************************************************
*                                            TASK STACK SIZES
*单位byte
*********************************************************************************************************
*/
#define TASK_TCPIP_THREAD_STACK_SIZE		(1024*4)
#define CONFIG_IRQ_STACK_SIZE				(1024*2)	/* Define the IRQ stack size */
#define CONFIG_HMAC_STK_SIZE 				(1024*5)
#define CONFIG_LMAC_STK_SIZE 				(1024*4)
#define CONFIG_MAIN_STACK_SIZE 				(1024*4)
#define CONFIG_TCPIP_APP_STK_SIZE 			(1024*2)
#define CONFIG_WORK_STACK_SIZE 				(1024*5)
#define OS_TASKLET_STACK_SIZE				1024*2
#define CONFIG_WEB_STK_SIZE					1024*2
#define CONFIG_NET_REC_STK_SIZE				(512+1024*2)
#define CONFIG_MBEDTLS_STACK_SIZE 			(1024*7*2)
#define CONFIG_TCPIP_APP_HAILIN_STK_SIZE 			(1024*3*2)

#define CONFIG_WORK_QUEUE_NUM				4
#define CONFIG_ELOOP_TIMER_NUM				4
#define PRINTF_BUFF_LEN 					1024

/*
 *  priority  LMAC is highest priority ,1 is lowest
 */
//#define CONFIG_DMAD_HISR_PRIORITY		11
#define CONFIG_LMAC_THREAD_PRIORITY		10
#define CONFIG_MAIN_TASK_PRIORITY		9
#define CONFIG_HMAC_THREAD_PRIORITY		10
#define CONFIG_TCPIP_THREAD_PRIORITY	8
#define CONFIG_HAL_THREAD_PRIORITY		5
#define CONFIG_WORK_QUEUE_PRIORITY		5
#define CONFIG_DMAD_HISR_PRIORITY		5
#define CONFIG_TCPAPP_THREAD_PRIORITY	3

#define configGPIO_TASK_PRIORITY		2
#define configTIMER_TASK_PRIORITY		2	/* Daemon task priority */

#define MINI_MEMORY_MODE               0
#define SUPPORT_AMPDU 					1
/***********************************************************/
#define PUBLIC
#ifndef PRIVATE
#define PRIVATE static
#endif//PRIVATE


#include "reloc_defs.h"

#if (CONFIG_DOUBLE_IP_MODE == 1)
#ifndef CONFIG_DOUBLE_IP
#define CONFIG_DOUBLE_IP 1 //two ip addr for anker
#endif
#endif


#if CONFIG_DOUBLE_IP && CONFIG_APSTA_NAPT
#error "not support this mode"
#endif //CONFIG_DOUBLE_IP && CONFIG_APSTA_NAPT

#if CONFIG_APSTA_NAPT
#define MAX_VMAC_NUM 				2
#define TEST_DTIM_INTV    			10
#define CONFIG_ATBM_MOREPS_APSTA	1//enable ,sta will have more sleep time
#define BUFFER_FULL_THREHOLD        (16*1024)//byte
#else
#undef MAX_VMAC_NUM
#define MAX_VMAC_NUM 				1
#define TEST_DTIM_INTV    			1
#define CONFIG_ATBM_MOREPS_APSTA	0//enable ,sta will have more sleep time,connect altobeam wifi AP may need enable this
#define BUFFER_FULL_THREHOLD        (4*1024)//byte
#endif 

#if CONFIG_DOUBLE_IP
#undef MAX_VMAC_NUM
#define MAX_VMAC_NUM 			   2
#endif  //CONFIG_DOUBLE_IP
#define MATTER_NETIF_IDEX          0
/*
1. AP only probersp altobeam sta
2. AP inactivity long time
...
*/
/***********************************************************/

#include "lwipopts.h"

#endif  //__APP_CONFIG_H__

