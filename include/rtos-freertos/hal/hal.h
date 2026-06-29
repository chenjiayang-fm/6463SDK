/*****************************************************************************
 *
 *            Copyright Andes Technology Corporation 2007-2008
 *                         All Rights Reserved.
 *
 *  Revision History:
 *
 *    Aug.21.2007     Created.
 *    Nov.22.2009     Add queue HAL API
 ****************************************************************************/
 /*****************************************************************************
  *
  * 		   change by altobeam.inc.
  *
  *  Revision History:
  *
  *    2018/4/6	    HAL API
  ****************************************************************************/

#ifndef __HAL_H__
#define __HAL_H__
#include "type.h"

#include "stdlib.h"
#include "stdio.h"

#include "os_cpu.h"


#include "bsp.h"

#include "debug.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "timers.h"
#include <string.h>

#include "reloc_defs.h"
#include "pwr.h"

//#define SEMAPHORE_DEBUG
typedef struct hal_semaphore {

	void	*obj;
#ifdef SEMAPHORE_DEBUG	
	u8      name[4];
#endif  //SEMAPHORE_DEBUG
} hal_semaphore_t;

typedef struct hal_mutex {

	void	*obj;
#ifdef SEMAPHORE_DEBUG	
	u8		name[4];
#endif  //SEMAPHORE_DEBUG

} hal_mutex_t;

typedef struct hal_queue {
	void	*msg;
	unsigned int  size;
	unsigned int	count;
	unsigned int  timeout;
	void	*event;
} hal_queue_t;


typedef struct hal_thread {

	void		(*fn)(void *);
	void		*arg;
	unsigned char		prio;
	void		*ptos;		/* high_address should be assigned to NULL 
					   if you want kernel to allocate stack. */
	unsigned int		stack_size;	/* in bytes */
	char		*name;
	void		*task;

} hal_thread_t;

typedef struct hal_bh {

	hal_semaphore_t	sem;
	hal_thread_t	th;

} hal_bh_t;

struct hal_spin_lock_s{
	unsigned int spin_cnt;	
	unsigned int wait_spin_cnt;
	void	*  xSemaphore;
};


typedef struct hal_timer {

	/*If the timer is successfully created then "obj" pointer to the newly created timer.*/
	void	*obj;
	
	/*A text name that is assigned to the timer.This is done purely to assist debugging.
	 *The kernel itself only ever references a timer by its handle, and never by its name.*/
	char	*name;
	
	/*The function to call when the timer expires.*/
	void	(*fn)(void *);
	
	/*An identifier that is assigned to the timer being created.
	 *Typically this would be used in the timer callback function to identify which
	 *timer expired when the same callback function is assigned to more than one timer.*/
	unsigned int timer_id;
	
	/*If auto_reload is set to TRUE then the timer will expire repeatedly
	 *with a frequency set by the xTimerPeriodInTicks parameter.
	 *If auto_reload is set to FALSE then the timer will be a one-shot timer and
	 *enter the dormant state after it expires.*/
	unsigned int auto_reload;
	
	/*The timer period. The time is defined in tick periods.*/
	unsigned int timer_period;
} hal_timer_t;

typedef struct hal_64bit
{
	unsigned int ui32Low;
	unsigned int ui32High;
}HAL_64BIT;

#define hal_memset			os_memset
#define hal_memzero(a,b,l)	os_memzero(a,b,l)
#define hal_memcpy			os_memcpy
#define hal_memcpy32(a,b,l)	os_memcpy32(a,b,l)
#define hal_zalloc			os_zalloc
#define hal_malloc			os_malloc
#define hal_free(p)			do{os_free(p);p=NULL;}while(0)
#define hal_memcmp			os_memcmp

#define HAL_DISABLE_INTERRUPTS		0
#define HAL_ENABLE_INTERRUPTS		1

#define HAL_NULL			0
#define HAL_TRUE			1
#define HAL_FALSE			0

#define HAL_SUSPEND			-1 /* wait for object timeout */
#define HAL_DEL_NO_PEND              	0
#define HAL_DEL_ALWAYS               	1

#define HAL_SUCCESS			0
#define HAL_FAILURE			-1

#define HAL_ERR_UNHANDLED_INTERRUPT	-1
#define HAL_ERR_INVALID_POINTER		-2
#define HAL_ERR_NOT_PRESENT		-3
#define HAL_ERR_UNAVAILABLE		-4
#define HAL_ERR_TIMEOUT			-5
#define HAL_ERR_NO_MEMORY		-6
#define HAL_ERR_INVALID_ENTRY		-7
#define HAL_ERR_INVALID_OPERATION	-8
#define HAL_ERR_INVALID_DRIVER		-9
#define HAL_ERR_INVALID_START           -23


typedef isr_t 		hal_isr_t;

int 		hal_register_isr(int vector, hal_isr_t isr, hal_isr_t *old);
void 		hal_system_error(int err);
void 		hal_global_int_en(int intr_no);
void 		hal_global_int_dis(int intr_no);
//unsigned int	hal_global_int_ctl(int int_op);
unsigned int	hal_ms2ticks(unsigned int timeout);
/*delay ms*/
int				hal_sleep(int ms);
/*delay us*/
int 			hal_udelay(int us);
/*get os time uilt ms*/
unsigned int	hal_time_get(void);
unsigned int	hal_hz_get(void);
int				hal_random_get(void);
int         hal_hardware_random_get(unsigned char *random_buffer, unsigned char len);
void* 		hal_get_pid_current();

int 		hal_create_semaphore(hal_semaphore_t *sem, unsigned int initCnt, unsigned int maxCnt);
int 		hal_destroy_semaphore(hal_semaphore_t *sem);
int 		hal_pend_semaphore(hal_semaphore_t *sem,  unsigned int timeout);
int 		hal_post_semaphore(hal_semaphore_t *sem);
int			hal_getCnt_semphore(hal_semaphore_t *sem, unsigned int *validCnt);
int 		hal_post_semaphore_in_isr(hal_semaphore_t *sem);

int 		hal_create_mutex(hal_mutex_t *mutex);
int 		hal_destroy_mutex(hal_mutex_t *mutex);
/*timeout == HAL_SUSPEND.is not timeout*/
int 		hal_wait_for_mutex(hal_mutex_t *mutex, unsigned int timeout);
int 		hal_release_mutex(hal_mutex_t *mutex);

int			hal_create_queue(hal_queue_t *queue);
int			hal_destroy_queue(hal_queue_t *queue);
int			hal_recv_queue(hal_queue_t *queue);
int			hal_send_queue(hal_queue_t *queue);
int			hal_send_queue_from_lisr(hal_queue_t *p_queue);
int 		hal_getCnt_queue(hal_queue_t *queue, unsigned int *validCnt);

int				hal_create_thread(hal_thread_t *th);
void* 			hal_getTimeouts_thread(void);
void			hal_dump_thread(void);
int				hal_destroy_thread(hal_thread_t *th);
unsigned int	hal_get_prio_thread(hal_thread_t *th);
int				hal_set_prio_thread(hal_thread_t *th, unsigned int val);
int				hal_suspend_thread(hal_thread_t *th);
int				hal_resume_thread(hal_thread_t *th);
unsigned long 	hal_get_stack_freeSize_thread(hal_thread_t *th);

void			hal_TaskSuspendAll(void);
unsigned int	hal_TaskResumeAll(void);

int 		hal_create_bh(hal_bh_t *bh);
int 		hal_destroy_bh(hal_bh_t *bh);
int 		hal_register_bh(hal_bh_t *bh, void *param);
int 		hal_raise_bh(hal_bh_t *bh);
int 		hal_init_os(unsigned char * sram,unsigned int sramlen, unsigned char * heap,unsigned int heaplen, unsigned char * psram,unsigned int psramlen);
void 		hal_start_os();
void 		hal_end_os(void);

unsigned int 	hal_irq_save(void);
void 			hal_irq_restore(unsigned int cpu_sr);
#if configUSE_TIMERS
int 			hal_create_timer(hal_timer_t *ptimer);
int 			hal_start_timer(hal_timer_t *ptimer, unsigned int waitMs);
int 			hal_stop_timer(hal_timer_t *ptimer, unsigned int waitMs);
int 			hal_delete_timer(hal_timer_t *ptimer, unsigned int waitMs);
int 			hal_reset_timer(hal_timer_t *ptimer, unsigned int waitMs);
int 			hal_change_period_timer(hal_timer_t *ptimer, unsigned int newPeriod, unsigned int waitMs);
#endif //configUSE_TIMERS
/*if uart is used to iot_printf debug information*/
bool 			hal_uart_dbg_is_open(void);
/*open uart used to iot_printf debug information*/
void 			hal_uart_dbg_open(void);
/*
close uart used to iot_printf/printf debug information
this function not close UART_TSPT_xxxxx function
*/
void 			hal_uart_dbg_close(void);
/*get system sdk version */
unsigned int hal_get_system_version(void);

//system
void 			hal_system_reboot(void);
unsigned int	hal_sys_mem_free_size_get(void);
void		 hal_sys_flash_reset(void);
void 		 hal_64bit_mult(HAL_64BIT *pstRst,unsigned int m1, unsigned int m2);
unsigned int hal_64bit_div(HAL_64BIT stDivisor,HAL_64BIT stDividend);
void 		 hal_64bit_add(HAL_64BIT *pstRst, HAL_64BIT left, HAL_64BIT right);
void 		 hal_64bit_del(HAL_64BIT *pstRst, HAL_64BIT left, HAL_64BIT right);
unsigned int hal_get_os_second_time(void);/*RTC time, start when poweron */
unsigned int hal_get_os_ms_time(void);/*RTC time, start when poweron */
unsigned int hal_get_os_us_time(void);/*RTC time,      start when poweron, */
void hal_get_os_us_time64(HAL_64BIT *nowtime);/*unit:us,64it*/
unsigned int HAL_TIME_US();/*time    start when sleeptowakeup,not rtc time */

/*get current real time xx/xx/xx ,see AT_GetSysTime*/
unsigned int hal_get_current_real_time();
void pwm_start(u16 pin,u16 PWM16_Hi,u16 PWM16_Lo);
void pwm_stop(u16 pin);

bool hal_in_irq(void);

void atbm_hal_reset_cpu();


#define SYS_SLEEP_BUSY_EVENT_DMA BIT(0)
#define SYS_SLEEP_BUSY_EVENT_SPI BIT(1)
#define SYS_SLEEP_BUSY_EVENT_APP BIT(2)
#define SYS_SLEEP_BUSY_EVENT_SOCKET BIT(3)
#define SYS_SLEEP_BUSY_EVENT_SOCKET_ARDUINO_RX BIT(4)
#define SYS_SLEEP_BUSY_EVENT_SOCKET_ARDUINO_TX BIT(5)
#define SYS_SLEEP_BUSY_EVENT_HMAC_TX BIT(6)
#define SYS_SLEEP_BUSY_EVENT_UART BIT(7)


enum HAL_SLEEP_MODE{
	HAL_NO_SLEEP,
	HAL_MODEM_SLEEP,
	HAL_LIGHT_SLEEP,
	HAL_DEEP_SLEEP,
};

enum HAL_SLEEP_DBG_ACTION{
	WIFI_HMAC_WAKEUP=0,
	WIFI_LMAC_WAKEUP,
	WIFI_DTIM_WAKEUP,
	LWIP_WAKEUP,
	APP_TASK_WAKEUP,
	GPIO_WAKEUP,
	ATCMD_WAKEUP,
	BLE_WAKEUP,
	MAX_SLEEP_DBG_CNT

};

#define MAX_BEACON_SET_COUNT		(4)
#define MAX_BEACON_THRESHOLD_COUNT	(7)
#if CONFIG_DEBUG_PS_DUMP
#define MAX_SLEEP_DUMP_COUNT		(64)
#define MAX_SLEEP_DUMP_MASK		(MAX_SLEEP_DUMP_COUNT-1)
#else
#define MAX_SLEEP_DUMP_COUNT		(2)
#define MAX_SLEEP_DUMP_MASK		(MAX_SLEEP_DUMP_COUNT-1)
#endif //CONFIG_DEBUG_PS_DUMP
#if CONFIG_DEBUG_BCN_DUMP
#define MAX_SLEEP_BCN_DUMP_COUNT	(128)
#define MAX_SLEEP_BCN_DUMP_MASK		(MAX_SLEEP_BCN_DUMP_COUNT-1)
#else
#define MAX_SLEEP_BCN_DUMP_COUNT	(2)
#define MAX_SLEEP_BCN_DUMP_MASK		(MAX_SLEEP_BCN_DUMP_COUNT-1)
#endif //CONFIG_DEBUG_BCN_DUMP

#define LIGHTSLEEP_PREVENT_COND10_EVT_MAX (16)

struct Sleep_Wakeup_Debug {
	u32 sleep_wakeup_cnt[MAX_SLEEP_DBG_CNT];
	u32 sleep_wakeup_time[MAX_SLEEP_DBG_CNT];//unit(1us)
	u32 sleep_wakeup_func[MAX_SLEEP_DBG_CNT];
	u32 sleep_time_us;
	u32 sleep_time_tick;
	u32 sleep_time_cnt;
	u32 beacon_loss_cnt;
	u32 beacon_rx_cnt;
	u32 multicast_loss_cnt;
	u32 unicast_loss_cnt;
	u32 tim_unicast_cnt;
	u32 tim_multicase_cnt;	
	u8  last_wakeup_action;
	u8  pre_last_wakeup_action;
	u8  pre_last_wakeup_task_idx;
	u8* last_wakeup_task_name;
	u32 dbgNextTime_callfunc;
	u32 deauth_count;
	u32 deauth_first;
	u32 recv_beacon_threshold[MAX_BEACON_SET_COUNT][MAX_BEACON_THRESHOLD_COUNT];
	u32 recv_beacon_threshold_all[MAX_BEACON_THRESHOLD_COUNT];
	u32 lightsleep_prevent_condition1;
	u32 lightsleep_prevent_condition2;
	u32 lightsleep_prevent_condition3;
	u32 lightsleep_prevent_condition4;
	u32 lightsleep_prevent_condition5;
	u32 lightsleep_prevent_condition6;
	u32 lightsleep_prevent_condition7;
	u32 lightsleep_prevent_condition8;
	u32 lightsleep_prevent_condition9;
	u32 lightsleep_prevent_condition10;
	u32 lightsleep_prevent_condition11;
	u16 lightsleep_prevent_condition5_event1;
	u16 lightsleep_prevent_condition5_event2;
	u32 lightsleep_prevent_condition7_event;
	u32 lightsleep_prevent_condition8_event;
	u32 lightsleep_prevent_condition9_event;
	u16 lightsleep_prevent_condition10_event_idx[LIGHTSLEEP_PREVENT_COND10_EVT_MAX];
	u32 lightsleep_prevent_condition10_event[LIGHTSLEEP_PREVENT_COND10_EVT_MAX];
	u32 reserved;
};

struct Sleep_wakeup_flag{
	u8  isBcnHwclose:1,
		isBcnbufMul:1,
		isBcnbufUnicast:1;
};
/*记录数据的周期为: | sleep | wakeup |*/
struct Sleep_Wakeup_dump {
	u32 callfunc[MAX_SLEEP_DUMP_COUNT];
	u16 sleep_time_tick[MAX_SLEEP_DUMP_COUNT];//8us
	u16 wakeup_time_tick[MAX_SLEEP_DUMP_COUNT];//unit:8us
	u16 time[MAX_SLEEP_DUMP_COUNT];//unit:1ms
	u8  last_wakeup_action[MAX_SLEEP_DUMP_COUNT];
	u16 starttime;//ms
	u16 startsleep_cnt;//sleep_time_cnt
};
struct Sleep_Beacon_dump {
	u32 BcnRxExpectTime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:1us
	u32 BcnNextIdleTime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:1us
	u16 BcnSleepExpectTime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:1ms
	u16 BcnSleepRealTime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:1ms
	u32 BcnRxDtimTime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:1us
	u16 BcnSeqNum[MAX_SLEEP_BCN_DUMP_COUNT];
	s32 BcnStampOffset[MAX_SLEEP_BCN_DUMP_COUNT];//ps_debug_rx_bcn_hwdelay_time
	u16 BcnRxDelayNextTime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:1us
	u16 DsssFrameNum[MAX_SLEEP_BCN_DUMP_COUNT];
	u16 DsssSyncFailNum[MAX_SLEEP_BCN_DUMP_COUNT];
	u16 ClrDetectedNum[MAX_SLEEP_BCN_DUMP_COUNT];
	s16 SignalLevelDbm[MAX_SLEEP_BCN_DUMP_COUNT];
	s16 DataLevelDbm[MAX_SLEEP_BCN_DUMP_COUNT];
	s16 NoiseLevelDbm[MAX_SLEEP_BCN_DUMP_COUNT];
	u8 ps_debug_rx_bcn_swdelay_time[MAX_SLEEP_BCN_DUMP_COUNT];//unit:32us
	u8 ps_debug_rx_bcn_rxstartHwtime[MAX_SLEEP_BCN_DUMP_COUNT];//unit:32us
	u8 ps_debug_rx_bcn_swdelay_time3[MAX_SLEEP_BCN_DUMP_COUNT];//unit:32us
	u8 ps_debug_rx_bcn_sw_time[MAX_SLEEP_BCN_DUMP_COUNT];//unit:32us
	u8 rx_frame_cnt[MAX_SLEEP_BCN_DUMP_COUNT];
	u16 start_rx_time[MAX_SLEEP_BCN_DUMP_COUNT];//unit:16us
	u16 close_rx_time[MAX_SLEEP_BCN_DUMP_COUNT];//unit:16us
	u8 beaconlost[MAX_SLEEP_BCN_DUMP_COUNT];
	s8 delta[MAX_SLEEP_BCN_DUMP_COUNT];//unit:8us
	struct Sleep_wakeup_flag Wkflag[MAX_SLEEP_BCN_DUMP_COUNT];
	u32 BeaconRxRunCount;
};
/*used by system sleep, if have SysPowerBusyEvents set, system will not goto sleep*/
void hal_system_set_powerbusy(u32 busyevent);
void hal_system_clear_powerbusy(u32 busyevent);
//判断sys是否正在忙
//return (SysPowerBusyEvents);
u32 hal_system_get_powerbusy();
bool hal_ps_suspend_early();
int hal_ps_gpio_wakeup_set(u8 gpio,bool low_level_wakeup);
int hal_ps_gpio_wakeup_remove(u8 gpio);
int hal_ps_gpio_wakeup_clear();
enum HAL_SLEEP_MODE  hal_get_sleep_mode();
/*
设置休眠模式函数,同步处理函数,
如果在非lmac线程调用会等待cmd配置完成才返回;
在lmac线程调用会立即返回防止卡死;
需要完成休眠模式调用需要,wifi task,函数调用task,协调工作
*/
void hal_set_sleep_mode(enum HAL_SLEEP_MODE mode);

/*
no gpio wakeup return -1;
else return internal gpio num
*/
int hal_ps_gpio_wakeup_get();

int hal_sys_spin_lock_init(struct hal_spin_lock_s *spin);
void hal_sys_spin_lock_free(struct hal_spin_lock_s *spin);
void hal_sys_spin_lock(struct hal_spin_lock_s *spin);
void hal_sys_spin_unlock(struct hal_spin_lock_s *spin);

/*********************512 Bytes OTA header section in bin file*********
/magic/ver/---- ---                   4  bytes Magic number  and VER for OTA update sync check. 0x5a47 is used for ota data sync, xx xx is version informatiion.
---- ----  ---- ----  ---- ----/ 16 bytes reserved data for future 
/--LEN1--  --LEN2 -/                   8 bytes for OTA total length.
------------------ 
-----........ --------
------------------ (512 -28 = 484) bytes reserved
***************************************************************/

#define magic_header0 0x5a
#define magic_header1 0x47
#define OTA_FW_HEAD_LEN 0x200



struct ota_fw_header
{
    unsigned char magic_data0;
	unsigned char magic_data1;
	unsigned short version;
    unsigned char reserved[16];   //reserved for future.

	unsigned int fw1_length;
	unsigned int fw2_length;
};

//#include "os_api.h"
#ifndef CONFIG_UART_USE_NEW
#include "uart.h"
#endif
#include "hw_defs.h"
//#include "lmac_os.h"
//wdt
void wdt_pit_feed(u8 id);
void atcwdt200_restart_wdt();
u32 sys_mem_free_size_get(void);
u32 sys_mem_total_size_get(void);
extern uint32  OS_DisableFiqIrq(void);
extern void  OS_RestoreFiqIrq(uint32 IState);
extern uint32  OS_DisableFiqIrq_Internal(void);
extern void  OS_RestoreFiqIrq_Internal(uint32 IState);
extern void HW_WRITE_REG_BIT(u32 addr,u8 endBit,u8 startBit,u32 data );
extern void SET_LMAC_SLEEP_MODE(u8 sleep_mode);
void Hardware_Reboot(void);

enum{
	WAKEUP_TYPE_IO,			// hardware io
	WAKEUP_TYPE_NETWORK,	// keepalive netpattern
	WAKEUP_TYPE_CONNECT,	// connect fail timeout
	WAKEUP_TYPE_KEEPALIVE,	// keepalive err timeout
	WAKEUP_TYPE_TCP_NETPATTERN, // tcp netpattern set
	WAKEUP_TYPE_UDP_NETPATTERN, // udp netpattern set
	WAKEUP_TYPE_SSID_MATCH,	// wakeup ssid match
	WAKEUP_TYPE_MAGIC_PKT,	// magic packet wakeup
};
/*
弱定时器:
定时器超时时间可以是timeout_start~timeout_end之间的任意值;
主要是为了在lightsleep时尽量避免弱定时器主动唤醒cpu,
1.当超时时间规定的时间内有其他原因唤醒了cpu,那么就在该时刻产生中断
2.当超时时间规定的时间内没有其他原因唤醒cpu,那么就在timeout_end时刻产生中断
3.非周期性timeout,需要每次重新设置
4,如果重复设置前一次超时设置将被覆盖
timeout:[time_start~time_end]
time_start[500ms~100000ms]
time_end must >= time_start+10ms
*/
typedef void (*weak_callback)();
struct weak_timer_s{
 	u32 time_start;
	u32 time_end;
	weak_callback cb;
	bool enable;
};
void app_weak_timer_start(u32 timeout_start/*ms*/,u32 timeout_end/*ms*/,weak_callback cb);
void app_weak_timer_stop();
/*
if return true, can not call console_setpoll(1),/sleep/wait semph in this function
*/
bool hal_os_softIrq_check();

/*
判断wifi task 是否有事件正在运行
*/
u32 atbmwifi_is_taskbusy();
#if 0
/* Power-saving mode events*/
#define SYS_PWR_EVENT_HOST_WUP          0x00000001 //sdio 唤醒状态
#define SYS_PWR_EVENT_HI_OUTSTANDING    0x00000002 //iot hmac 有包没有收完
#define SYS_PWR_EVENT_MIC_OUTSTANDING   0x00000004 //正在做加密1
#define SYS_PWR_EVENT_ENC_OUTSTANDING   0x00000008 //正在做加密2
#define SYS_PWR_EVENT_SHORT_TIMER       0x00000010 //休眠时间太短,等待下次休眠
#define SYS_PWR_EVENT_CMD_LINE_BUSY     0x00000020 //用户正在使用AT cmd
#define SYS_PWR_EVENT_DEBUG_BUSY        0x00000040  //debug原因不休眠,一般用不到
#define SYS_PWR_EVENT_RX_BUSY           0x00000080  //wifi正在接收包,
#define SYS_PWR_EVENT_EPTA_BUSY         0x00000100  //蓝牙共存正在运行
#define SYS_PWR_EVENT_SMARTCONFIG_BUSY  0x00000200   //smartconfig正在运行
#define SYS_PWR_EVENT_HI_OUTSTANDING_SDIO  0x00000400  //sdio 有包没有收
#define SYS_PWR_EVENT_PHY_ACTIVE        0x00040000   //正在收发包
#define SYS_PWR_EVENT_HOST_REQ_ACTIVE   0x80000000   //host 请求不能休眠,一般是由于host正在连接或者断网
#define SYS_PWR_EVENT_HOST_CONNECT   	0x04000000   //host正在连接
#define SYS_PWR_EVENT_LINUX_WAKEUP   	0x00800000   //linux 主机正在工作请求不要休眠
#endif//0
/*
判断wifi 是否正在忙
*/
u32 atbmwifi_is_powerbusy();
/*
打开PMP 功能
*/
void init_pmp_config();
/*******************app_work start********************************************/
typedef void (*APPWORK_EVENT_HANDLER)(void);

enum APP_WORK_EVENT{
	GPIO_WAKEUP_TASK_EVENT=	BIT(31),//highest
	GPIO_MSG_TASK_EVENT=	BIT(30),//high
	SDIO_TIMER_TASK_EVENT=	BIT(29),//high
	SDIO_WKUP_TASK_EVENT=	BIT(28),//high
	SDIO_ATCMD_TASK_EVENT=	BIT(25),//high
	//SDIO_ATCMD_TASK_EVENT=	BIT(0)//low
};

enum DCDC_CONFIG{
	DCDC_CFG_DOUBLE_DCDC_ATBM_DCDC=0,
	DCDC_CFG_DOUBLE_DCDC_GPIO_CONTROL=1,
	DCDC_CFG_SINGLE_DCDC    =2,
	DCDC_CFG_TYPE_MAX,
};
	
enum CRYSTAL_32K_CONFIG{
	CRYSTAL_32K_CFG_EXTERNAL = 0,
	CRYSTAL_32K_CFG_INSIDE   = 1,
	CRYSTAL_32K_CFG_WITHOUT  = 2,
	CRYSTAL_32K_CFG_TYPE_MAX,
};
enum CRYSTAL_32K_CONFIG atbm_wifi_get_32k_config();
void atbm_wifi_set_32k_config(enum CRYSTAL_32K_CONFIG crystal_32k_config);

void app_work_RegisterEventHandler(uint32 SysEvent, APPWORK_EVENT_HANDLER EventHandler);
void app_work_SetEvent(uint32 Event);
void app_work_init();

/*******************app_work end********************************************/

typedef void (*REBOOT_CALLBACK_HANDLER)(unsigned long call_addr);
typedef void (*ANT_SWITCH_CALLBACK_HANDLER)(u8 ant_index);

#endif /* __HAL_H__ */
