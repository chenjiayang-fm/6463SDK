#ifndef __DEBUG_H__
#define __DEBUG_H__

#include <stdio.h>

FLASH_FUNC2 void system_reboot(void);
FLASH_FUNC void OS_Exception(int entry_num) INDIRECT_CALL_FUNC;
void Console_SetPolling(int Polling);
SEC_TEXT_L0_FUNC NORELOC void os_wdt_disable();
NOCACHE_NOFLASH_FUNC NORELOC void os_wdt_enable();
NOCACHE_NOFLASH_FUNC NORELOC void os_wdt_handler(int irq);


#define DEBUG(enable, tagged, ...)						\
	do{									\
		if( enable){							\
			if( tagged)						\
				iot_printf("[ %8s() ] ", __func__);	\
			iot_printf(__VA_ARGS__);				\
		}							        \
	} while( 0)

#define ERROR(...)	iot_printf("ERROR:"__VA_ARGS__)
#define WARN(...)	iot_printf("WARNING:"__VA_ARGS__)
#define WARN_P(cond,...)	({ if (cond) DEBUG(1, 1, "WARNING:"__VA_ARGS__); \
	(cond); \
})


#define KASSERT(cond)								\
{										\
	if (!(cond)){								\
		ERROR("ASSERT in %s:\n"				\
				"line %d "					\
				"RA=%lx\n",					\
				__func__,					\
				__LINE__,					\
				(unsigned long)__builtin_return_address(0));	\
		OS_Exception(0xfe);					\
	}									\
}
/*
WARN_ON can't not used to warnning  func,this may cause "call function twice bug"
WARN_ON_FUNC used to warnning  func
*/
#define WARN_ON(cond)  						\
({	int tmpcond=(cond); 				\
	if ((tmpcond)){ 						\
		WARN(" in %s: line:%d\n",			\
				__func__,	\
				__LINE__);	\
	}				\
	(tmpcond); \
})


#define WARN_ON_ONCE  WARN_ON

#define WARN_ON_FUNC(cond)  						\
({											\
	if ((cond)){							\
		WARN(" in %s: line:%d\n",			\
				__func__,	\
				__LINE__);	\
	}				\
})


#define KPANIC(args, ...)		\
{					\
	ERROR(args, __VA_ARGS__);	\
	while (1) printf_task();	\
}



#define BUG_ON(cond)  	KASSERT(!(cond))//if(1) bug


#define BUILD_BUG_ON(cond)  						\
{											\
	if ((cond)){							\
		WARN("BUILD_BUG_ON in %s:<%d>\n",					\
				__func__,					\
				__LINE__);	\
	}				\
}


#define WARN_CODE001   0x001
#define WARN_CODE002   0x002
#define WARN_CODE003   0x003
#define WARN_CODE004   0x004
#define WARN_CODE005   0x005
#define WARN_CODE006   0x006
#define WARN_CODE007   0x007
#define WARN_CODE008   0x008
#define WARN_CODE009   0x009
#define WARN_CODE00A   0x00a
#define WARN_CODE00B   0x00b
#define WARN_CODE00C   0x00c





#define WIFI_TX 		BIT(0)
#define WIFI_RX 		BIT(1)
#define WIFI_WSM 		BIT(2)
#define WIFI_PS 		BIT(3)
#define WIFI_QUEUE 		BIT(4)
#define WIFI_IF 		BIT(5)
#define WIFI_DBG_MSG 	BIT(6)
#define WIFI_DBG_ANY 	BIT(7)
#define WIFI_DBG_INIT 	BIT(8)
#define WIFI_DBG_ERROR 	BIT(9)
#define WIFI_WARN_CODE 	BIT(10)
#define WIFI_OS 		BIT(11)
#define WIFI_CONNECT	BIT(12)
#define WIFI_SCAN		BIT(13)
#define WIFI_RATE		BIT(14)
#define WIFI_ATCMD 		BIT(15)
#define WIFI_WPA 		BIT(16)
#define WIFI_TIME 		BIT(17)
#define WIFI_KEY 		BIT(18)
#define WIFI_WPS		BIT(19)
#define WIFI_THROUGHPUT	BIT(20)  //fth adder this debug msg
#define WIFI_RF			BIT(21)  //fth adder this debug msg
#define WIFI_CSA		BIT(22)
#define WIFI_TWT		BIT(23)



#define WIFI_DEBUG_LEVEL  (WIFI_ATCMD|WIFI_DBG_INIT|WIFI_DBG_ERROR|WIFI_DBG_ANY|WIFI_WARN_CODE|WIFI_CONNECT|WIFI_SCAN) //WIFI_TX|WIFI_RX|WIFI_WSM|WIFI_PS|WIFI_IF


#define atbmwifi_dbg(level, ...)				\
	do {						\
		if ((level) & WIFI_DEBUG_LEVEL)		\
			printk(KERN_DEBUG __VA_ARGS__);	\
	} while (0)




extern unsigned int wifi_debug_mask;
extern char WARN_CODE_DEBUG[];

#define wifi_printk(_level,...) do { if((_level)&WIFI_DEBUG_LEVEL) iot_printf(__VA_ARGS__);} while (0)

#define wifi_printk_time(_level,...) do { if((_level)&wifi_debug_mask){  if(wifi_debug_mask&WIFI_TIME) iot_printf("[%d]",hal_time_get());   iot_printf(__VA_ARGS__);}} while (0)


#define MAC2STR(a) (((u8 *)(a))[0]), (((u8 *)(a))[1]), (((u8 *)(a))[2]), (((u8 *)(a))[3]), (((u8 *)(a))[4]), (((u8 *)(a))[5])
#define MACSTR_HAILIN "%02X%02X%02X%02X%02X%02X"
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"

#define WARN_CODE(wc)	wifi_printk(WIFI_WARN_CODE,"\n%s:%d\n",WARN_CODE_DEBUG,wc)

#define DEBUG_FLAG(c) Console_Putc(c)

void dump_mem(const void *mem, int count);
void dump_stack(void) INDIRECT_CALL_FUNC;


#define wifi_save_ande_printk_Stack() do{ int stack; \
hal_bh_t *pthis_bh = (hal_bh_t *)param;\
__asm__ __volatile__ ("\tori\t%0, $sp, #0\n" : "=r" (stack)); \
if(pthis_bh){pthis_bh->th.ptos	= stack;}\
DBG_Printf("now_sp:0x%x\n",(int )stack); \
}while(0)

#define wifi_printk_Stack()do{ int stack; \
__asm__ __volatile__ ("\tori\t%0, $sp, #0\n" : "=r" (stack)); \
DBG_Printf("now_sp:0x%x\n",(int )stack); \
}while(0)


#define OS_IRQ_CHECK 		BIT(0)
#define OS_SEMP_CHECK 		BIT(1)
#define OS_SLEEP_CHECK 		BIT(2)
#define OS_ERROR_CHECK 		BIT(3)
#define OS_TASKSWITCH_CHECK BIT(4)
extern  unsigned int os_debug_mask;
extern	volatile unsigned long ulCriticalNesting;//disable irq nesting

#define os_printk(_level,...) do { if((_level)&os_debug_mask){Console_SetPolling(1); iot_printf(__VA_ARGS__);Console_SetPolling(0);}} while (0)



//#define OS_TASK_DEBUG
#ifdef OS_TASK_DEBUG

#define MAX_TASK_DEBUG_CNT 4
struct task_debug {
	unsigned long task_top[MAX_TASK_DEBUG_CNT];
	unsigned long task_size[MAX_TASK_DEBUG_CNT];
	int cnt;
};
extern struct task_debug os_task_dbg; 

#define  TaskDebug_Put() do{ \
	if(os_task_dbg.cnt < MAX_TASK_DEBUG_CNT){ \
	   int stack=0;	   hal_bh_t *pthis_bh = (hal_bh_t *)param; \
	   __asm__ __volatile__ ("\tori\t%0, $sp, #0\n" : "=r" (stack));  \
	   if(pthis_bh){ \
		  pthis_bh->th.ptos	= stack; \
	   }  \
		if(pthis_bh){ \
		  os_task_dbg.task_size[os_task_dbg.cnt] = pthis_bh->th.stack_size;  \
	   } \
		else { \
			os_task_dbg.task_size[os_task_dbg.cnt] = 1024;  \
		} \
		os_task_dbg.task_top[os_task_dbg.cnt] = stack; \
		os_task_dbg.cnt++; \
	} \
}while(0)
#else
#define  TaskDebug_Put()
#endif //OS_TASK_DEBUG

#if CONFIG_DEBUG_PS_DUMP
#define DBG_SET_SLEEP_DATA(__param,__data) sleep_dump.__param[sleep_dbg.sleep_time_cnt&MAX_SLEEP_DUMP_MASK] = (__data);
#define DBG_SET_SLEEP_CLEAR()  memset(&sleep_dump,0,sizeof(sleep_dump));

extern struct Sleep_Wakeup_dump  sleep_dump;
#else //#if CONFIG_DEBUG_PS_DUMP==0

#define DBG_SET_SLEEP_DATA(__param,__data)
#define DBG_SET_SLEEP_CLEAR()
#endif //#if CONFIG_DEBUG_PS_DUMP

#if CONFIG_DEBUG_BCN_DUMP
#define DBG_SET_SLEEP_BCN_DATA(__param,__data) sleep_bcn_dump.__param[sleep_bcn_dump.BeaconRxRunCount&MAX_SLEEP_BCN_DUMP_MASK] = (__data);
#define DBG_SET_SLEEP_BCN_FLAGS(__param,__data) sleep_bcn_dump.Wkflag[sleep_bcn_dump.BeaconRxRunCount&MAX_SLEEP_BCN_DUMP_MASK].__param = (__data);
#define DBG_SET_SLEEP_BCN_INC(__param) sleep_bcn_dump.__param[sleep_bcn_dump.BeaconRxRunCount&MAX_SLEEP_BCN_DUMP_MASK]++;
#define DBG_SET_SLEEP_BCN_CLEAR()  memset(&sleep_bcn_dump,0,sizeof(sleep_bcn_dump));

extern struct Sleep_Beacon_dump  sleep_bcn_dump;
#else //#if CONFIG_DEBUG_BCN_DUMP==0

#define DBG_SET_SLEEP_BCN_DATA(__param,__data)
#define DBG_SET_SLEEP_BCN_FLAGS(__param,__data)
#define DBG_SET_SLEEP_BCN_INC(__param)
#define DBG_SET_SLEEP_BCN_CLEAR()
#endif //#if CONFIG_DEBUG_BCN_DUMP

extern struct Sleep_Wakeup_Debug sleep_dbg;
extern int wifi_chip_id;
#endif /* __DEBUG_H__ */
