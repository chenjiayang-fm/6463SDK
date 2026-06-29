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

#include <stddef.h>
#include "FreeRTOS.h"
#include "task.h"
#include "nimble/nimble_port.h"
#include "modlog/modlog.h"


static hal_bh_t ble_task_h;

void nimble_port_freertos_init(TaskFunction_t host_task_fn)
{
    /*
     * Create task where NimBLE host will run. It is not strictly necessary to
     * have separate task for NimBLE host, but since something needs to handle
     * default queue it is just easier to make separate task which does this.
     */
#if 0
	if(host_task_fn != NULL){
		iot_printf("%s:%d\n",__FUNCTION__,__LINE__);
		xTaskCreate(host_task_fn, "ble", configMINIMAL_STACK_SIZE,
					NULL, tskIDLE_PRIORITY + 1, &host_task_h);
		iot_printf("%s:%d\n",__FUNCTION__,__LINE__);
	}
#endif

	ble_task_h.th.fn		= host_task_fn;
	ble_task_h.th.name 	= "ble";
	ble_task_h.th.stack_size = CONFIG_LMAC_STK_SIZE; 
	ble_task_h.th.arg	= &ble_task_h;
	ble_task_h.th.prio 	= CONFIG_TCPAPP_THREAD_PRIORITY;
	ble_task_h.th.task 	= NULL; 
	ble_task_h.th.ptos 	= NULL; 

	if(hal_create_bh(&ble_task_h) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"ble_task_h fail\n");  
		return;
	}
}


