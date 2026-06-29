/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#include <stdbool.h>
#include <stdint.h>
#include "transport/ram/ble_hci_ram.h"
#include "transport/uart/ble_hci_uart.h"
#include "nimble/ble_hci_trans.h"
#include "controller/ble_ll.h"


//PASRAM_SHARE  u8 sram_pool[1];
//DTCM_ALLOC u8 heap_pool[1];

extern void os_msys_init(void);
extern void ble_ll_task(void *arg);

static TaskHandle_t ll_task_h;

static void nimble_ll_port_init(void)
{
	iot_printf("nimble_port_init ll\n");
    os_msys_init();
    hal_timer_init(5, NULL);
    os_cputime_init(1000000);
    ble_ll_init();
    ble_hci_ram_init();
}

static void nimble_ll_port_freertos_init(void)
{
    xTaskCreate(ble_ll_task, "ll", configMINIMAL_STACK_SIZE/4,
                NULL, configMAX_PRIORITIES - 1, &ll_task_h);
}


int nimble_main(void)
{
	nimble_ll_port_init();
	nimble_ll_port_freertos_init();

	return 0;
}

void vApplicationIdleHook( void )
{

}

#if 0
void  OS_TaskApp(void *param)
{
	iot_printf("\n\n\n#######################################################\n");
	iot_printf("# 		                                     #\n");
	iot_printf("# 		  ALTOBEAM IOT  BLE                 #\n");
	iot_printf("# 		                                     #\n");
	iot_printf("#######################################################\n");

	nimble_main();
}


void APP_Init(void)
{
	extern char STACK_NZI_BEGIN;/*define in ld script file*/
	u32 heap_pool_len =(u32)DTCM_LEN- ((u32)&heap_pool[0]-DTCM_ADDRESS);
	u32 sram_pool_len =SRAM_ADDRESS +  SRAM_LEN -64/*just for debug*/  - (u32)&sram_pool[0]; 

	hal_init_os((char*)sram_pool,sram_pool_len,(char*)heap_pool,heap_pool_len);
	ble_bh.th.fn 		= OS_TaskApp;
	ble_bh.th.name 		= "main";
	ble_bh.th.stack_size = CONFIG_MAIN_STACK_SIZE;
	ble_bh.th.arg 		= &ble_bh; 
	ble_bh.th.prio 		= CONFIG_MAIN_TASK_PRIORITY;// CONFIG_MAIN_TASK_PRIORITY;  
	ble_bh.th.task		= NULL;
	ble_bh.th.ptos		= NULL;	

	if(hal_create_bh(&ble_bh) != HAL_SUCCESS){
		iot_printf("app_bh fail\n");
		return;
    } 
		
	//os tick  	
	Tmr_TickInit();		/* Initialize tick ISR */
	hal_start_os();
}
#endif

