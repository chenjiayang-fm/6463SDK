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

#ifndef H_BLE_HCI_RAM_
#define H_BLE_HCI_RAM_

#include "nimble/ble_hci_trans.h"

#ifdef __cplusplus
extern "C" {
#endif
#define HCI_CMD_SHARE_NUM	2
#define HCI_ACL_SHARE_NUM	4

#define HCI_CMD_SHARE_SIZE	256
#define HCI_ACL_SHARE_SIZE	512

struct HCI_CMD_SHARE_PARAM{
	volatile u32 host_cnt;
	volatile u32 ll_cnt;
	volatile u8 hci_cmd[HCI_CMD_SHARE_NUM][HCI_CMD_SHARE_SIZE];
};

struct HCI_ACL_SHARE_PARAM{
	volatile u32 host_cnt;
	volatile u32 ll_cnt;
	volatile u8 hci_acl[HCI_ACL_SHARE_NUM][HCI_ACL_SHARE_SIZE];	
};

struct BLE_TIME_SYNC_PARAM{
	volatile u32 ll_sleep_expiry;
	volatile u32 host_time_base;
	volatile u32 delta_time;
	volatile u32 g_VarChan1RegVal;
	volatile u32 pitSleep;
	volatile u32 rtcGet0;
	volatile u32 rtcGet1;
	volatile u32 rtcSet0;
	volatile u32 rtcSet1;
	volatile u32 rtcTime;
	volatile u16 Rx_cali_value_2G4[NUM_BB_GAIN_STEPS];
	volatile u16 Rx_cali_rf_value_2G[2];
	volatile u16 freq_MHz_value;
	volatile s16 s16temp_2G;
	volatile u8 current_rf_use_RxLowEnergy;
	//0:not use deltagain and tpc
	//1:use deltagain and use tpc
	//2:not use deltagain and use tpc
	//3:use deltagain and not use tpc
	volatile u8 use_efuse_and_tpc;//host contrl use deltagain and tpc
	volatile u8 usr_delta_gain_2g_valid;//use user 2.4G deltagain to replace data of efuse
	volatile u8 usr_delta_gain_2g[3];
	volatile u8 temp_is_5G;
};

void ble_hci_ram_share_init(void);
void ble_hci_ram_init(void);
void ble_hci_ram_reinit(void);

extern struct BLE_TIME_SYNC_PARAM *ble_time_sync_share;
#ifdef __cplusplus
}
#endif

#endif
