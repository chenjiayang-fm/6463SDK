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
#include "nimble/nimble_port.h"
#include "syscfg/syscfg.h"
#include "blemouse.h"
void nimble_host_task(void *param);
int btshell_entry();
void btshell_exit();


extern int nimble_ll_main(void);
extern int HCI_LE_Transmitter_Test();

void ble_gatt_svcs_init(void)
{
#if 1//USE_HOST_INTERFACE
	ble_smart_gatt_svcs_init();
#endif  

#if ENANBLE_HID_MOUSE
	ble_mouse_init();
#endif

#if MYNEWT_VAL_SHELL_CMD
	btshell_entry();
#endif
}

void nimble_release(void)
{
    btshell_exit();
    ble_gatts_reset();
	IRQ_UnRegisterHandler(DEV_INT_NUM_WIFI_AP_CPU);
	//nimble_port_atbmos_free();
	nimble_port_release();
	ble_gap_free();
	ble_hs_hci_free();
	ble_hs_free(); 
}


int nimble_main(void)
{
#if BLE_MESH_OPEN
	nimble_port_init();
	nimble_port_freertos_init(NULL);
#if MYNEWT_VAL_BLE_MESH_SHELL
	ble_mesh_shell_init();
#else
	btMesh_cmd_init();
	ble_mesh_demo();
#endif

#else	//BLE_MESH_OPEN

	nimble_port_init();
	ble_gatt_svcs_init();

	nimble_host_task(NULL);

     nimble_release();

#endif	//BLE_MESH_OPEN

	return 0;
}
