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
#include "os/os.h"
#include "sysinit/sysinit.h"
#include "host/ble_hs.h"
#if NIMBLE_CFG_CONTROLLER
#include "controller/ble_ll.h"
#endif

extern void os_msys_init(void);
extern void os_msys_reinit(void);

extern void ble_store_ram_init(void);
extern void ble_hci_ram_init(void);
extern void ble_hci_ram_reinit(void);

int nimble_th_exit=0;
static struct ble_npl_eventq g_eventq_dflt;

void nimble_port_init(void)
{
	iot_printf("nimble_port_init++ \n");

    os_mempool_module_init();
    nimble_th_exit=0;
    /* Initialize default event queue */

    os_msys_init();
    ble_npl_eventq_init(&g_eventq_dflt);
     
    ble_hs_init();

    /* XXX Need to have template for store */
    ble_store_ram_init();
	ble_hci_ram_init();
}

void nimble_port_release(void)
{
    iot_printf("%s \n",__func__);
	ble_npl_eventq_release(&g_eventq_dflt);
    os_msys_reinit();
    ble_hci_ram_reinit();
}

void
nimble_port_run(void)
{
    struct ble_npl_event *ev;

    while (1) {
        ev = ble_npl_eventq_get(&g_eventq_dflt, BLE_NPL_TIME_FOREVER);
        if(nimble_th_exit){
			break;
		}
        ble_npl_event_run(ev);
    }
}

struct ble_npl_eventq *
nimble_port_get_dflt_eventq(void)
{
    return &g_eventq_dflt;
}

#if NIMBLE_CFG_CONTROLLER
extern void ble_ll_task(void *);

void
nimble_port_ll_task_func(void *arg)
{

    ble_ll_task(arg);
}
#endif

void ble_controller_shutdown(void)
{
	int rc;
	rc = ble_hs_hci_cmd_tx_empty_ack(BLE_HCI_OP(BLE_HCI_OGF_VENDOR, 
									BLE_HCI_VS_CONTROLLER_OFF),
      								NULL, 0);
	if(rc){
		iot_printf("BLE_HCI_VS_CONTROLLER_OFF FAILED:%d\n",rc);
	}
	
	return rc;
}

extern uint8_t smart_cfg_start;
void nimble_port_atbmos_free(void)
{
	struct ble_npl_event ev = {0};
    if(smart_cfg_start == 1){
		ble_smart_cfg_stop();
		iot_printf("ble smart cfg stop\n");
	}
    ble_gap_disconnect();
    ble_controller_shutdown();
    iot_printf("%s \n",__func__);
    nimble_th_exit = 1;
    ble_npl_eventq_put(&g_eventq_dflt, &ev);
    
}

