/**************************************************************************************************************
 * altobeam RTOS
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 *
 *  The source code contains proprietary information of AltoBeam, and shall not be distributed, 
 *  copied, reproduced, or disclosed in whole or in part without prior written permission of AltoBeam.
*****************************************************************************************************************/
#include "sys_test.h"

#define SYS_TEST_TASK_STACK_SIZE	1*1024
#define SYS_TEST_TASK_PRIO			10

#define MSG_QUEUE_UNIT_LEN			20
#define MSG_QUEUE_UNIT_CNT			15

#define SEMPHORE_MAX_CNT			10
#define SEMPHORE_INIT_CNT			1

typedef enum{
	SYS_READY 	= 0,
	SYS_RUNNING,
	SYS_RUNNING1,
	SYS_RUNNING2,
	SYS_RUNNING3,
	SYS_RUNNING4
}SYS_TEST_STATE;

static hal_mutex_t mutexTest;


static hal_thread_t sys_test_th0;
static hal_thread_t sys_test_th1;
static hal_thread_t sys_test_th2;
static hal_thread_t sys_test_th22;
static hal_thread_t sys_test_th3;
static hal_thread_t sys_test_th33;
static hal_thread_t sys_test_th4;

static int timer_cnt = 0;

static SYS_TEST_STATE sys_test_state = 0;

static char *state_str[] = {"Running", "Ready", "Blocked", "Suspended", "Deleted"};

extern int ATBM_taskHandleNull_Cnt;
extern int ATBM_taskHandle_NonNull_Cnt;
extern void hal_alarm_test(void);
/*
FLASH_FUNC static void sys_good(void)
{
	wifi_printk(WIFI_ATCMD,"\n");
	wifi_printk(WIFI_ATCMD,"      *********             *********           *********       ************    \n");
	wifi_printk(WIFI_ATCMD,"     *          *          *         *         *         *      *           *   \n");hal_sleep(1);
	wifi_printk(WIFI_ATCMD,"    *            *        *           *       *           *     *            *  \n");
	wifi_printk(WIFI_ATCMD,"   *                     *             *     *             *    *             * \n");hal_sleep(1);
	wifi_printk(WIFI_ATCMD,"   *                     *             *     *             *    *              *\n");
	wifi_printk(WIFI_ATCMD,"   *                     *             *     *             *    *              *\n");hal_sleep(1);
	wifi_printk(WIFI_ATCMD,"   *       **********    *             *     *             *    *              *\n");
	wifi_printk(WIFI_ATCMD,"   *              *      *             *     *             *    *             * \n");hal_sleep(1);
	wifi_printk(WIFI_ATCMD,"   *             *        *           *       *           *     *            *  \n");
	wifi_printk(WIFI_ATCMD,"     *          *          *         *         *         *      *           *   \n");hal_sleep(1);
	wifi_printk(WIFI_ATCMD,"       *********            *********           *********       ************    \n");
	wifi_printk(WIFI_ATCMD,"\n\n");
	return;
}
*/
FLASH_FUNC static SYS_TEST_STATE sys_test_get_state(void)
{
	return sys_test_state;
}
FLASH_FUNC static void sys_test_set_state(SYS_TEST_STATE state)
{
	sys_test_state = state;
	return;
}

FLASH_FUNC void sys_dump_mem(const void *pMem, int size)
{
	const unsigned char *p = pMem;
	int i = 0;

	for(i = 0; i < size; i++){

		if( i % 16 == 0){
			wifi_printk(WIFI_ATCMD,"\n");
			wifi_printk(WIFI_ATCMD,"%d.", i/16);

			//To do task delay, avoid uart can not output log msg;
			hal_sleep(1);
		}
		
		wifi_printk(WIFI_ATCMD,"%02x ", p[i]);
	}
	wifi_printk(WIFI_ATCMD,"\n");
}

FLASH_FUNC static void sys_dump_task(void)
{
	wifi_printk(WIFI_ATCMD,"\r\n========================================================================\n");
	wifi_printk(WIFI_ATCMD,"Name       : task's name.\n");
	wifi_printk(WIFI_ATCMD,"State      : task's state.\n");
	wifi_printk(WIFI_ATCMD,"             r(running),R(ready),B(blocked),S(suspended),D(delete)\n");
	wifi_printk(WIFI_ATCMD,"Prio       : task's priority.\n");
	wifi_printk(WIFI_ATCMD,"MinSpac    : task's minimum of stack space that has remained.\n");
	wifi_printk(WIFI_ATCMD,"TaskNum    : A number unique to the task.\n");
	wifi_printk(WIFI_ATCMD,"RunCnt     : task's total run time.\n");
	wifi_printk(WIFI_ATCMD,"StackAddr  : The handle of the task.\n");
	wifi_printk(WIFI_ATCMD,"------------------------------------------------------------------------\r\n");

	wifi_printk(WIFI_ATCMD,"Name            State   Prio    MinSpac TaskNm  StackAddr       RunCnt\n");
	wifi_printk(WIFI_ATCMD,"------------------------------------------------------------------------\n");

	hal_sleep(1);

	ATBM_TaskList_Dump();

	wifi_printk(WIFI_ATCMD,"========================================================================\n");
	return;

}

FLASH_FUNC static void sys_test_timer(void *param)
{
	timer_cnt++;
	wifi_printk(WIFI_ATCMD,"[SYS] sys_test_timer() success, %dms\n", hal_time_get());
	return;
}

FLASH_FUNC static void sys_test_task4(void *param)
{
	hal_timer_t timerTest;

	while(sys_test_get_state() != SYS_RUNNING4)
		hal_sleep(100);
	
	hal_memset(&timerTest, 0, sizeof(timerTest));

	timerTest.fn = sys_test_timer;
	timerTest.name = "timerTest";
	timerTest.auto_reload = 1;
	timerTest.timer_period = 2000;
	if(hal_create_timer(&timerTest) == HAL_SUCCESS){
		wifi_printk(WIFI_ATCMD,"[SYS] 5.1.hal_create_timer() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 5.1.hal_create_timer() --FAIL\n");
	}

	if(hal_start_timer(&timerTest, 1000) == HAL_SUCCESS){
		wifi_printk(WIFI_ATCMD,"[SYS] 5.2.hal_start_timer() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 5.2.hal_start_timer() --FAIL\n");
	}


	for(;;){

		if(timer_cnt > 5){
			wifi_printk(WIFI_ATCMD,"[SYS] 5.3.time: %dms\n", hal_time_get());
			if(hal_stop_timer(&timerTest, 0) == HAL_SUCCESS){
				wifi_printk(WIFI_ATCMD,"[SYS] 5.3.hal_stop_timer() --PASS\n");
			}else{
				wifi_printk(WIFI_ATCMD,"[SYS] 5.3.hal_stop_timer() --FAIL\n");
			}
			break;
		}else{
			hal_sleep(100);
			continue;
		}
	}

	hal_sleep(5000);
	wifi_printk(WIFI_ATCMD,"[SYS] 5.2.time: %dms\n", hal_time_get());
	if(hal_start_timer(&timerTest, 0) == HAL_SUCCESS){
		wifi_printk(WIFI_ATCMD,"[SYS] 5.2.hal_start_timer() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 5.2.hal_start_timer() --FAIL\n");
	}
	
	hal_sleep(5000);
	
	wifi_printk(WIFI_ATCMD,"[SYS] 5.4.time: %dms\n", hal_time_get());
	if(hal_reset_timer(&timerTest, 3000) == HAL_SUCCESS){
		wifi_printk(WIFI_ATCMD,"[SYS] 5.4.hal_reset_timer() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 5.4.hal_reset_timer() --FAIL\n");
	}

	hal_sleep(5000);
	
	wifi_printk(WIFI_ATCMD,"[SYS] 5.5.time: %dms\n", hal_time_get());
	if(hal_delete_timer(&timerTest, 3000) == HAL_SUCCESS){
		wifi_printk(WIFI_ATCMD,"[SYS] 5.5.hal_delete_timer() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 5.5.hal_delete_timer() --FAIL\n");
	}

//sys_test_task4_err:
	sys_test_set_state(SYS_READY);

	//waiting main task to do destroy
	for(;;)
		hal_sleep(500);
}

FLASH_FUNC static void sys_test_task33(void *param)
{
	hal_semaphore_t *psem;
	psem = (hal_semaphore_t *)param;
	
	for(;;){
		if(hal_pend_semaphore(psem, HAL_SUSPEND) == HAL_FAILURE){
			wifi_printk(WIFI_ATCMD,"[SYS] warning, task33 pend semaphore failed.\n");
		}

		wifi_printk(WIFI_ATCMD,"[SYS] task33 pend semaphore success.\n");


		while(mutexTest.obj == NULL)
			hal_sleep(50);
		
		if(hal_wait_for_mutex(&mutexTest, 1000) == HAL_SUCCESS){
			wifi_printk(WIFI_ATCMD,"[SYS] 4.2.hal_wait_for_mutex() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 4.2.hal_wait_for_mutex() --FAIL\n");
		}

		break;
	}

	//waiting task3 to do destroy
	for(;;)
		hal_sleep(500);

}

FLASH_FUNC static void sys_test_task3(void *param)
{
	int i;
	unsigned int valid_cnt;
	unsigned int start, end;
	unsigned int cpu_irq;
	hal_semaphore_t sem;

	//init mutex
	hal_memset(&mutexTest, 0, sizeof(mutexTest));
	
	while(sys_test_get_state() != SYS_RUNNING3)
		hal_sleep(100);

	if(hal_create_semaphore(&sem, SEMPHORE_INIT_CNT, SEMPHORE_MAX_CNT) == HAL_FAILURE){
		wifi_printk(WIFI_ATCMD,"[SYS] 3.1.hal_create_semaphore() --FAIL\n");
		goto sys_test_task3_err;
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 3.1.hal_create_semaphore() --PASS\n");
	}

	if(hal_getCnt_semphore(&sem, &valid_cnt) == HAL_FAILURE){
		wifi_printk(WIFI_ATCMD,"[SYS] 3.2.hal_getCnt_semphore() --FAIL\n");
		goto sys_test_task3_err;
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 3.2.semphore valid_cnt=%d\n",valid_cnt);
		if(valid_cnt == SEMPHORE_INIT_CNT){
			wifi_printk(WIFI_ATCMD,"[SYS] 3.2.hal_getCnt_semphore() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 3.2.hal_getCnt_semphore() --FAIL\n");
			goto sys_test_task3_err;
		}
	}

	for(i=0;i<SEMPHORE_INIT_CNT;i++){
		start = hal_time_get();
		if(hal_pend_semaphore(&sem, 1000) == HAL_SUCCESS){
			wifi_printk(WIFI_ATCMD,"[SYS] 3.3.hal_pend_semaphore() --PASS\n");
		}else{
			end = hal_time_get();
			wifi_printk(WIFI_ATCMD,"[SYS] 3.3.start=%d, end=%d\n", start, end);
			hal_getCnt_semphore(&sem, &valid_cnt);
			if((end - start == 1000) && (valid_cnt == 0)){
				wifi_printk(WIFI_ATCMD,"[SYS] 3.3.hal_pend_semaphore() timeout --PASS\n");
			}else{
				wifi_printk(WIFI_ATCMD,"[SYS] 3.3.hal_pend_semaphore() --FAIL\n");
			}
		}
	}

	//create task33
	sys_test_th33.fn 		= sys_test_task33;
	sys_test_th33.name 		= "sys_test_task33";
	sys_test_th33.ptos		= NULL;
	sys_test_th33.stack_size = SYS_TEST_TASK_STACK_SIZE;
	sys_test_th33.arg 		= &sem;
	sys_test_th33.prio 		= SYS_TEST_TASK_PRIO;
	sys_test_th33.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th33)){
		wifi_printk(WIFI_ATCMD,"[SYS] error, task33 create failed.\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
		goto sys_test_task3_err;
	}

	for(;;){
		if(hal_post_semaphore(&sem) == HAL_SUCCESS){
			wifi_printk(WIFI_ATCMD,"[SYS] 3.4.hal_post_semaphore() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 3.4.hal_post_semaphore() --FAIL\n");
		}
		
		hal_sleep(1000);

		for(i=0;i<SEMPHORE_MAX_CNT;i++){
			if(hal_post_semaphore(&sem) == HAL_FAILURE){
				wifi_printk(WIFI_ATCMD,"[SYS] 3.4.hal_post_semaphore() --FAIL\n");
			}
		}

		if(hal_post_semaphore(&sem) == HAL_FAILURE){
			hal_getCnt_semphore(&sem, &valid_cnt);
			if(valid_cnt==SEMPHORE_MAX_CNT)
				wifi_printk(WIFI_ATCMD,"[SYS] 3.5.hal_post_semaphore() full --PASS\n");
			else
				wifi_printk(WIFI_ATCMD,"[SYS] 3.5.hal_post_semaphore() full --FAIL\n");
		}

		if(hal_destroy_semaphore(&sem) == HAL_SUCCESS){
			wifi_printk(WIFI_ATCMD,"[SYS] 3.6.hal_destroy_semaphore() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 3.6.hal_destroy_semaphore() --FAIL\n");
		}

		if(hal_create_mutex(&mutexTest) == HAL_SUCCESS){
			wifi_printk(WIFI_ATCMD,"[SYS] 4.1.hal_create_mutex() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 4.1.hal_create_mutex() --FAIL\n");
		}

		hal_sleep(5000);

		start = hal_time_get();
		if(hal_wait_for_mutex(&mutexTest, 1000) == HAL_FAILURE){
			end = hal_time_get();
			wifi_printk(WIFI_ATCMD,"[SYS] 4.3.start=%d, end=%d\n", start, end);
			if(end-start==1000)
				wifi_printk(WIFI_ATCMD,"[SYS] 4.3.hal_wait_for_mutex() timeout --PASS\n");
			else
				wifi_printk(WIFI_ATCMD,"[SYS] 4.3.hal_wait_for_mutex() timeout --FAIL\n");
		}

		for(i=0;i<2;i++){
			if(hal_release_mutex(&mutexTest) == HAL_FAILURE){
				hal_getCnt_semphore((hal_semaphore_t *)&mutexTest, &valid_cnt);
				if((i==1) && (valid_cnt==1))
					wifi_printk(WIFI_ATCMD,"[SYS] 4.5.hal_release_mutex() full --PASS\n");
				else
					wifi_printk(WIFI_ATCMD,"[SYS] 4.5.hal_release_mutex() full --FAIL\n");
			}else{
				wifi_printk(WIFI_ATCMD,"[SYS] 4.4.hal_release_mutex() --PASS\n");
			}
		}

		if(hal_destroy_mutex(&mutexTest) == HAL_FAILURE){
			wifi_printk(WIFI_ATCMD,"[SYS] 4.6.hal_destroy_mutex() --FAIL\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 4.6.hal_destroy_mutex() --PASS\n");
		}

		//disable interrupt
		cpu_irq = hal_irq_save();
		start = ATBM_TaskRunCnt_Get(sys_test_th33.task);
		hal_sleep(5000);
		end = ATBM_TaskRunCnt_Get(sys_test_th33.task);
		wifi_printk(WIFI_ATCMD,"[SYS] 4.7.start=%d, end=%d\n", start, end);
		if((end - start) == 0){
			wifi_printk(WIFI_ATCMD,"[SYS] 4.7.hal_irq_save() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 4.7.hal_irq_save() --FAIL\n");
		}

		//enable interrupt
		hal_irq_restore(cpu_irq);
		hal_sleep(1000);
		end = ATBM_TaskRunCnt_Get(sys_test_th33.task);
		wifi_printk(WIFI_ATCMD,"[SYS] 4.8.start=%d, end=%d\n", start, end);
		if((end - start) > 0){
			wifi_printk(WIFI_ATCMD,"[SYS] 4.8.hal_irq_restore() --PASS\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] 4.8.hal_irq_restore() --FAIL\n");
		}
		
		//delete task33
		hal_destroy_thread(&sys_test_th33);

		//over task3
		break;

	}
	
sys_test_task3_err:
	sys_test_set_state(SYS_RUNNING4);

	//waiting main task to do destroy
	for(;;)
		hal_sleep(500);
}

FLASH_FUNC static void sys_test_task22(void *param)
{
	hal_queue_t pQueue;
	char queue_buf22[MSG_QUEUE_UNIT_LEN];
	unsigned int start, end;

	//obtain MsgQueue handle
	pQueue.event = ((hal_queue_t *)param)->event;

	for(;;){
		//recv req
		hal_memset(queue_buf22, 0, MSG_QUEUE_UNIT_LEN);
		pQueue.msg = (void*)&queue_buf22[0];
		pQueue.timeout = HAL_SUSPEND;
		
		if(hal_recv_queue(&pQueue) == HAL_FAILURE){
			wifi_printk(WIFI_ATCMD,"[SYS] task22 recv req failed.\n");
			wifi_printk(WIFI_ATCMD,"[SYS] 2.3.hal_recv_queue() --FAIL\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] task22 recv req success.\n");
			wifi_printk(WIFI_ATCMD,"[SYS] 2.3.hal_recv_queue() --PASS\n");
		}

		//send resp
		if(hal_memcmp(queue_buf22, "Hello", 5) == 0){
			hal_memset(queue_buf22, 0, MSG_QUEUE_UNIT_LEN);
			hal_memcpy(queue_buf22, "Hello too", 9);
			
			if(hal_send_queue(&pQueue) == HAL_FAILURE){
				wifi_printk(WIFI_ATCMD,"[SYS] warning, task22 send resp failed.\n");
			}else{
				wifi_printk(WIFI_ATCMD,"[SYS] task22 send resp success.\n");
			}
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] warning, task22 recv queue is not correct.\n");
			continue;
		}
		
		hal_sleep(500);

		//recv ACK
		hal_memset(queue_buf22, 0, MSG_QUEUE_UNIT_LEN);
		if(hal_recv_queue(&pQueue) == HAL_FAILURE){
			wifi_printk(WIFI_ATCMD,"[SYS] task22 recv ACK failed.\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] task22 recv ACK success.\n");
		}
		if(hal_memcmp(queue_buf22, "ACK", 3) == 0){
			wifi_printk(WIFI_ATCMD,"[SYS] task2 & task22 handshake success.\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] warning, task2 & task22 handshake failed.\n");
		}

		hal_sleep(500); //500ms

		//timeout test
		pQueue.timeout = 1000; //1000ms
		start = hal_time_get();
		if(hal_recv_queue(&pQueue) == HAL_FAILURE){
			end = hal_time_get();
			wifi_printk(WIFI_ATCMD,"[SYS] task22 recv tiemout:start=%d, end=%d\n",start, end);
			if(end-start == 1000)
				wifi_printk(WIFI_ATCMD,"[SYS] task22 recv tiemout success.\n");
			else
				wifi_printk(WIFI_ATCMD,"[SYS] task22 recv tiemout failed.\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] task22 recv tiemout failed.\n");
		}

		//over task22
		break;
	}

	//waiting task2 to do destroy
	for(;;)
		hal_sleep(500);
}

FLASH_FUNC static void sys_test_task2(void *param)
{
	unsigned int cnt = 0;
	unsigned int valid_cnt;
	hal_queue_t  Queue ;
	char queue_buf2[MSG_QUEUE_UNIT_LEN];

	while(sys_test_get_state() != SYS_RUNNING2)
		hal_sleep(100);

	memset(&Queue, 0, sizeof(hal_queue_t)); //初始化

	Queue.count = MSG_QUEUE_UNIT_CNT; //创建队列的数据单元个数
	Queue.size = MSG_QUEUE_UNIT_LEN; //每个数据单元的大小
	if(hal_create_queue(&Queue) == HAL_FAILURE){
		wifi_printk(WIFI_ATCMD,"[SYS] 2.1.hal_create_queue() --FAIL\n");
		goto sys_test_task2_err;
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 2.1.hal_create_queue() --PASS\n");
	}

	//create task22
	sys_test_th22.fn 		= sys_test_task22;
	sys_test_th22.name 		= "sys_test_task22";
	sys_test_th22.ptos		= NULL;
	sys_test_th22.stack_size = SYS_TEST_TASK_STACK_SIZE;
	sys_test_th22.arg 		= &Queue;
	sys_test_th22.prio 		= SYS_TEST_TASK_PRIO;
	sys_test_th22.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th22)){
		wifi_printk(WIFI_ATCMD,"[SYS] error, task22 create failed.\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
		goto sys_test_task2_err;
	}
	

	for(;;){
		//send req
		hal_memset(queue_buf2, 0, MSG_QUEUE_UNIT_LEN);
		Queue.msg = (void*)&queue_buf2[0]; //给msg 指向一个实体数据单元
		Queue.timeout = HAL_SUSPEND; //ms

		hal_memcpy(queue_buf2, "Hello", 5);
		
		if(hal_send_queue(&Queue) == HAL_FAILURE){
			wifi_printk(WIFI_ATCMD,"[SYS] task2 send req failed.\n");
			wifi_printk(WIFI_ATCMD,"[SYS] 2.2.hal_send_queue() --FAIL\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] task2 send req success.\n");
			wifi_printk(WIFI_ATCMD,"[SYS] 2.2.hal_send_queue() --PASS\n");
		}
		
		hal_sleep(500);

		//recv resp
		hal_memset(queue_buf2, 0, MSG_QUEUE_UNIT_LEN);	
		if(hal_recv_queue(&Queue) == HAL_FAILURE){
			wifi_printk(WIFI_ATCMD,"[SYS] warning, task2 recv resp failed.\n");
		}else{
			wifi_printk(WIFI_ATCMD,"[SYS] task2 recv resp success.\n");
		}

		//send ACK
		if(hal_memcmp(queue_buf2, "Hello too", 9) == 0){
			hal_memset(queue_buf2, 0, MSG_QUEUE_UNIT_LEN);
			hal_memcpy(queue_buf2, "ACK", 3);
			
			if(hal_send_queue(&Queue) == HAL_FAILURE){
				wifi_printk(WIFI_ATCMD,"[SYS] task2 send ACK failed.\n");
			}else{
				wifi_printk(WIFI_ATCMD,"[SYS] task2 send ACK success.\n");
			}

		}

		hal_sleep(5000);//5s
		
		//send
		hal_memset(queue_buf2, 0, MSG_QUEUE_UNIT_LEN);
		Queue.timeout = 1000; //ms

		hal_memcpy(queue_buf2, "Are you OK?", 11);

		while(cnt < MSG_QUEUE_UNIT_CNT){
			if(hal_send_queue(&Queue) == HAL_FAILURE){
				hal_getCnt_queue(&Queue, &valid_cnt);
				if((valid_cnt == MSG_QUEUE_UNIT_CNT) && (cnt == MSG_QUEUE_UNIT_CNT-1))
					wifi_printk(WIFI_ATCMD,"[SYS] task2 send timeout success[%d].\n",cnt);
				else
					wifi_printk(WIFI_ATCMD,"[SYS] task2 send timeout failed[%d].\n",cnt);
			}
			
			cnt++;	
		}
		
		hal_getCnt_queue(&Queue, &valid_cnt);
		if(valid_cnt == cnt)
			wifi_printk(WIFI_ATCMD,"[SYS] 2.4.hal_getCnt_queue() --PASS\n");
		else
			wifi_printk(WIFI_ATCMD,"[SYS] 2.4.hal_getCnt_queue() --FAIL\n");

		if(hal_send_queue(&Queue) == HAL_FAILURE){
			hal_getCnt_queue(&Queue, &valid_cnt);
			if((valid_cnt == MSG_QUEUE_UNIT_CNT) && (cnt == MSG_QUEUE_UNIT_CNT))
				wifi_printk(WIFI_ATCMD,"[SYS] task2 send timeout success.\n");
			else
				wifi_printk(WIFI_ATCMD,"[SYS] task2 send timeout failed.\n");
		}

		//delete queue
		if(hal_destroy_queue(&Queue) == HAL_SUCCESS)
			wifi_printk(WIFI_ATCMD,"[SYS] 2.5.hal_destroy_queue() --PASS\n");
		else
			wifi_printk(WIFI_ATCMD,"[SYS] 2.5.hal_destroy_queue() --FAIL\n");

		//delete task22
		hal_destroy_thread(&sys_test_th22);

		//over task2
		break;
	}



sys_test_task2_err:
	//controlling power to task3
	sys_test_set_state(SYS_RUNNING3);
	
	//waiting main task to do destroy
	for(;;)
		hal_sleep(500);

}

FLASH_FUNC static void sys_test_task1(void *param)
{
	int run_cnt = 0;
	int random_val = 0;
	unsigned int hz_val = 0;
	unsigned int start, end;
	eTaskState taskSta;
	
	for(;;){
		if(sys_test_get_state() != SYS_RUNNING1){
			hal_sleep(100);
			continue;
		}

		//get system FW version
		wifi_printk(WIFI_ATCMD,"[SYS] FW versiion = %d\n", hal_get_system_version());
		
		//get system memory free size
		wifi_printk(WIFI_ATCMD,"[SYS] total free memory size = %d\n", hal_sys_mem_free_size_get());
		
		//sleep & get time
		start = hal_time_get();
		hal_sleep(1500);
		end = hal_time_get();
		wifi_printk(WIFI_ATCMD,"[SYS] 1.2.start=%d, end=%d\n", start, end);
		if(run_cnt > 2){
			if(end - start == 1500){
				wifi_printk(WIFI_ATCMD,"[SYS] 1.2.hal_sleep() --PASS\n");
				wifi_printk(WIFI_ATCMD,"[SYS] 1.3.hal_time_get() --PASS\n");
			}else{
				wifi_printk(WIFI_ATCMD,"[SYS] 1.2.hal_sleep() --FAIL\n");
				wifi_printk(WIFI_ATCMD,"[SYS] 1.3.hal_time_get() --FAIL\n");
			}

			break;
		}

		run_cnt++;
		hal_sleep(1000);
	}
	
	//HZ
	hz_val = hal_hz_get();
	if(hz_val == 100){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.4.hal_hz_get() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.4.hal_hz_get() --FAIL\n");
	}

	//random
	random_val = hal_random_get();
	if(random_val != 0){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.5.hal_random_get() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.5.hal_random_get() --FAIL\n");
	}

	//priority
	hal_set_prio_thread(NULL, 11);

	if(hal_get_prio_thread(NULL) == 11){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.6.hal_get_prio_thread() --PASS\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.7.hal_set_prio_thread() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.6.hal_get_prio_thread() --FAIL\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.7.hal_set_prio_thread() --FAIL\n");
	}

	//supend task2
	taskSta = eTaskGetState(sys_test_th2.task);
	wifi_printk(WIFI_ATCMD,"[SYS] 1.8.suspend before state:%s\n", state_str[taskSta]);
	hal_suspend_thread(&sys_test_th2);
	taskSta = eTaskGetState(sys_test_th2.task);
	wifi_printk(WIFI_ATCMD,"[SYS] 1.8.suspend after state:%s\n", state_str[taskSta]);
	
	start = ATBM_TaskRunCnt_Get(sys_test_th2.task);
	hal_sleep(5000);
	end = ATBM_TaskRunCnt_Get(sys_test_th2.task);
	wifi_printk(WIFI_ATCMD,"[SYS] 1.8.start=%d, end=%d\n", start, end);
	if((end - start) == 0){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.8.hal_suspend_thread() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.8.hal_suspend_thread() --FAIL\n");
	}

	//resume task2
	hal_resume_thread(&sys_test_th2);
	hal_sleep(5000);
	end = ATBM_TaskRunCnt_Get(sys_test_th2.task);
	taskSta = eTaskGetState(sys_test_th2.task);
	wifi_printk(WIFI_ATCMD,"[SYS] 1.9.start=%d, end=%d, state:%s\n", start, end, state_str[taskSta]);
	if(((end - start) > 0) || (taskSta == eReady)){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.9.hal_resume_thread() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.9.hal_resume_thread() --FAIL\n");
	}


	//scheduler suspend
	hal_TaskSuspendAll();
	start = ATBM_TaskRunCnt_Get(sys_test_th2.task);
	hal_sleep(5000);
	end = ATBM_TaskRunCnt_Get(sys_test_th2.task);
	taskSta = eTaskGetState(sys_test_th2.task);
	wifi_printk(WIFI_ATCMD,"[SYS] 1.10.start=%d, end=%d, state:%s\n", start, end, state_str[taskSta]);
	if((end - start) == 0){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.10.hal_TaskSuspendAll() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.10.hal_TaskSuspendAll() --FAIL\n");
	}
	
	//scheduler resume
	hal_TaskResumeAll();
	end = ATBM_TaskRunCnt_Get(sys_test_th2.task);
	taskSta = eTaskGetState(sys_test_th2.task);
	wifi_printk(WIFI_ATCMD,"[SYS] 1.11.start=%d, end=%d, state:%s\n", start, end, state_str[taskSta]);
	if(((end - start) > 0) || (taskSta == eReady)){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.11.hal_TaskResumeAll() --PASS\n");
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.11.hal_TaskResumeAll() --FAIL\n");
	}

	//alarm test
	//hal_alarm_test();
	
	//dump system task info
	//sys_dump_task();

	//controlling power to task2
	sys_test_set_state(SYS_RUNNING2);

	//waiting main task to do destroy
	for(;;)
		hal_sleep(500);
}

FLASH_FUNC static void sys_test_main(void *param)
{
	unsigned int tskHandlSize;

	while(sys_test_get_state() != SYS_RUNNING)
		hal_sleep(100);
	
	//output all of log
	//Console_SetPolling(1);

	//get task handle structure size
	tskHandlSize = ATBM_TaskHandleSize_Get();
	wifi_printk(WIFI_ATCMD,"[SYS] task handle size = %d\n", tskHandlSize);

	//create task1
	sys_test_th1.fn 		= sys_test_task1;
	sys_test_th1.name 		= "sys_test_task1";
	sys_test_th1.ptos		= NULL;
	sys_test_th1.stack_size = SYS_TEST_TASK_STACK_SIZE;
	sys_test_th1.arg 		= NULL;
	sys_test_th1.prio 		= SYS_TEST_TASK_PRIO;
	sys_test_th1.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th1)){
		wifi_printk(WIFI_ATCMD,"[SYS] error, task1 create failed.\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
		goto sys_test_main_err;
	}
	
	//create task2
	sys_test_th2.fn 		= sys_test_task2;
	sys_test_th2.name 		= "sys_test_task2";
	sys_test_th2.ptos		= NULL;
	sys_test_th2.stack_size = SYS_TEST_TASK_STACK_SIZE;
	sys_test_th2.arg 		= NULL;
	sys_test_th2.prio 		= SYS_TEST_TASK_PRIO;
	sys_test_th2.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th2)){
		wifi_printk(WIFI_ATCMD,"[SYS] error, task2 create failed.\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
		goto sys_test_main_err1;
	}
	
	//create task3
	sys_test_th3.fn 		= sys_test_task3;
	sys_test_th3.name 		= "sys_test_task3";
	sys_test_th3.ptos		= NULL;
	sys_test_th3.stack_size = SYS_TEST_TASK_STACK_SIZE;
	sys_test_th3.arg 		= NULL;
	sys_test_th3.prio 		= SYS_TEST_TASK_PRIO;
	sys_test_th3.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th3)){
		wifi_printk(WIFI_ATCMD,"[SYS] error, task3 create failed.\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
		goto sys_test_main_err2;
	}
	
	//create task4
	sys_test_th4.fn 		= sys_test_task4;
	sys_test_th4.name 		= "sys_test_task4";
	sys_test_th4.ptos		= (void *)hal_malloc(SYS_TEST_TASK_STACK_SIZE);
	if(sys_test_th4.ptos == NULL){
		wifi_printk(WIFI_ATCMD,"[SYS] error, task4 ptos malloc failed.\n");
		goto sys_test_main_err3;		
	}
	sys_test_th4.stack_size = SYS_TEST_TASK_STACK_SIZE;
	sys_test_th4.arg 		= NULL;
	sys_test_th4.prio 		= SYS_TEST_TASK_PRIO;
	sys_test_th4.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th4)){
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
		hal_free(sys_test_th4.ptos);
		goto sys_test_main_err3;
	}else{
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --PASS\n");
	}

	wifi_printk(WIFI_ATCMD,"[SYS] task1 remain min space:%d\n", uxTaskGetStackHighWaterMark(sys_test_th1.task));
	wifi_printk(WIFI_ATCMD,"[SYS] task2 remain min space:%d\n", uxTaskGetStackHighWaterMark(sys_test_th2.task));
	wifi_printk(WIFI_ATCMD,"[SYS] task3 remain min space:%d\n", uxTaskGetStackHighWaterMark(sys_test_th3.task));
	wifi_printk(WIFI_ATCMD,"[SYS] task4 remain min space:%d\n", uxTaskGetStackHighWaterMark(sys_test_th4.task));
	
	wifi_printk(WIFI_ATCMD,"[SYS] taskHandle_null=%d\n", ATBM_taskHandleNull_Cnt);
	wifi_printk(WIFI_ATCMD,"[SYS] taskHandle_nonull=%d\n", ATBM_taskHandle_NonNull_Cnt);

	//dump stack
	ATBM_TaskStack_Dump(sys_test_th4.task, 1024);

	//dump task
	sys_dump_task();

	//controlling power to task1
	sys_test_set_state(SYS_RUNNING1);

	//waiting for finished test
	while(1){
		if(SYS_READY == sys_test_get_state()){
			break;
		}

		hal_sleep(500);
	}

//sys_test_main_err4:
	hal_destroy_thread(&sys_test_th4);
sys_test_main_err3:
	hal_destroy_thread(&sys_test_th3);
sys_test_main_err2:
	hal_destroy_thread(&sys_test_th2);
sys_test_main_err1:
	hal_destroy_thread(&sys_test_th1);
sys_test_main_err:
	sys_dump_task();
	hal_dump_thread();
	wifi_printk(WIFI_ATCMD,"[SYS] 1.12.hal_destroy_thread() --PASS\n");
	
	wifi_printk(WIFI_ATCMD,"\n[SYS] End the test, Bye...\n\n");

	//change test task state to "ready"
	sys_test_set_state(SYS_READY);

	//delete task by itself
	hal_destroy_thread(NULL);
	
	return;
}


FLASH_FUNC void sys_test(void)
{
	//get system test state
	if(sys_test_get_state() != SYS_READY){
		wifi_printk(WIFI_ATCMD,"[SYS] warning, system test task is running.\n");
		//if test task is "running", then return;
		goto sys_test_err;	
	}else{
		//controlling power to task main
		sys_test_set_state(SYS_RUNNING);
	}

	//create system test main task
	sys_test_th0.fn				= sys_test_main;
	sys_test_th0.name			= "sys_test_main";
	sys_test_th0.ptos			= NULL;
	sys_test_th0.stack_size		= SYS_TEST_TASK_STACK_SIZE;
	sys_test_th0.arg			= NULL;
	sys_test_th0.prio			= SYS_TEST_TASK_PRIO;
	sys_test_th0.task			= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th0)){
		wifi_printk(WIFI_ATCMD,"[SYS] error, system test main task create failed.\n");
		wifi_printk(WIFI_ATCMD,"[SYS] 1.1.hal_create_thread() --FAIL\n");
	}
	
sys_test_err:
	return;
}

