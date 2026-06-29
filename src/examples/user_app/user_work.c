#include "bsp.h"
#include "hal.h"

extern uint32  OS_DisableFiqIrq_Internal();
extern void  OS_RestoreFiqIrq_Internal(uint32 IState);
extern unsigned ITCM CountLeadingZeros(uint32 Event);
extern void ITCM Atomic_SetUint32(uint32 * pData, uint32 Bits);

PRIVATE uint32 g_workSchedulerEvents=0;
PRIVATE hal_bh_t work_bh;
PRIVATE uint32 s_AppWorkStackSize = CONFIG_MAIN_STACK_SIZE;

#define APP_WORK_EVENT_TABLE_SIZE 32
/*
event DispatchTable,回调函数
bit31 优先级最高;
	|
	|
	V
bit0 优先级最低;
*/
PRIVATE APPWORK_EVENT_HANDLER app_work_EventDispatchTable[APP_WORK_EVENT_TABLE_SIZE] =
{
	NULL,
};

void app_work_thread(void *data)
{
	uint32 Istate;

	while (1){
		Istate = OS_DisableFiqIrq_Internal();
		if ( g_workSchedulerEvents != 0 )
		{
			unsigned    Priority;
			APPWORK_EVENT_HANDLER event_handler;
			Priority = CountLeadingZeros(g_workSchedulerEvents);
			g_workSchedulerEvents &= ~((0x80000000>>Priority));
			OS_RestoreFiqIrq_Internal(Istate);
			/* Execute task work event*/
			event_handler = app_work_EventDispatchTable[Priority];
			if(event_handler == NULL)
			{
				iot_printf("ERROR!!! SDIO_shceduler Event[%d]= NULL \n",Priority);
			}
			else 
			{
				(*event_handler)();
			}
		}
		else
		{
			OS_RestoreFiqIrq_Internal(Istate);
			hal_pend_semaphore(&work_bh.sem, -1);
		}
	}
}

/*
注册event,回调函数
*/
void app_work_RegisterEventHandler(uint32 SysEvent, APPWORK_EVENT_HANDLER EventHandler)
{
	unsigned Priority;

	Priority = CountLeadingZeros(SysEvent);
	app_work_EventDispatchTable[Priority] = EventHandler;
}

/*
设置event,通知app_work_thread,开启回调函数
*/
SEC_TEXT_L0_FUNC void app_work_SetEvent(uint32 Event)
{
	Atomic_SetUint32((uint32 *)&g_workSchedulerEvents, (Event));
	hal_raise_bh(&work_bh);
}

/*
初始化work init
使用方式:
1. 先用app_work_RegisterEventHandler注册回调函数,
	每bit可以注册一个回调函数,bit31优先级最高,
	高优先级需要回调时一定先调用高优先级,
2. 使用app_work_SetEvent调用回调函数
*/
void app_work_init()
{
	work_bh.th.fn 			= app_work_thread;
	work_bh.th.name 		= "app_work";
	work_bh.th.stack_size	= s_AppWorkStackSize;
	work_bh.th.arg 			= &work_bh; 
	work_bh.th.prio 		= CONFIG_MAIN_TASK_PRIORITY;
	work_bh.th.task			= NULL;
	work_bh.th.ptos			= NULL;
	iot_printf("app_work_init\n");
	if(hal_create_bh(&work_bh) != HAL_SUCCESS){
		iot_printf("app_work hal_create_bh fail\n");
		return;
	}
}

int atbm_wifi_set_appwork_stack_size(unsigned int stack_size)
{
	if (stack_size < 32){
		iot_printf("set appwork stacksize too small %d\n", stack_size);
		return -1;
	}
	s_AppWorkStackSize = stack_size;
	return 0;
}

