#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <errno.h>
#include <hal.h>
/* BLE */
#include "nimble/ble.h"
#include "host/ble_hs.h"
#include "host/ble_store.h"
#include "host/util/util.h"
#include "transport/ram/ble_hci_ram.h"
#include "nimble/nimble_port.h"
#include "syscfg/syscfg.h"
/* HCI transport. */
#include "nimble/ble_hci_trans.h"
#include "nimble/hci_common.h"
#include "host/ble_hs_hci.h"
/* Mandatory services. */
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "host/ble_sm.h"
#include "store/config/ble_store_config.h"
#include "store/ram/ble_store_ram.h"
#include "host/ble_gatt.h"
#include "ble_gatt_priv.h"
#include "blemouse.h"

#define RT_TICK_PER_SECOND      1000
#define SCREEN_W                960
#define SCREEN_H                1920

extern uint8_t current_report[4];
extern uint16_t hid_boot_input_cccd;
static uint8_t blemouse_addr_type = BLE_OWN_ADDR_PUBLIC;
struct gatt_svr_handles gatt_svr_handles;
static uint16_t conn_handle = BLE_HS_CONN_HANDLE_NONE;
static struct ble_npl_callout blemouse_tx_timer;
static uint16_t notify_conn_handle;
static int virt_x = SCREEN_W/2;
static int virt_y = SCREEN_H/2;
uint8_t notify_state = 0;
hal_thread_t ble_mouse_demo_t;


static void
blemouse_tx_reset(void)
{
    int rc;

    rc = ble_npl_callout_reset(&blemouse_tx_timer, RT_TICK_PER_SECOND);
    assert(rc == 0);
    
}

static void
blemouse_tx_stop(void)
{
    ble_npl_callout_stop(&blemouse_tx_timer);
}


static int
blemouse_gap_event(struct ble_gap_event *event, void *arg)
{   
    struct ble_gap_conn_desc desc;
    int rc;
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if(event->connect.status == 0)
        {  
            rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
            /* A new connection was established or a connection attempt failed */
            MODLOG_DFLT(INFO, "connection %s; status=%d; conn_handle=%d\n",
                    event->connect.status == 0 ? "established" : "failed",
                    event->connect.status, conn_handle);
        }
        else
        {
            /* Connection failed; resume advertising */
            MODLOG_DFLT(INFO,  "connection failed\n");
            blemouse_advertise();
        }
       break;

    case BLE_GAP_EVENT_CONN_UPDATE_REQ:
        iot_printf("connection update request\n");
        *event->conn_update_req.self_params =
            *event->conn_update_req.peer_params;
        break;

    case BLE_GAP_EVENT_MTU:
        MODLOG_DFLT(INFO, "mtu update event; conn_handle=%d mtu=%d\n",
                    event->mtu.conn_handle,
                    event->mtu.value);
        break;

    case BLE_GAP_EVENT_DISCONNECT:
    {
        blemouse_tx_stop();
        MODLOG_DFLT(INFO, "disconnect; reason=%d\n", event->disconnect.reason);
        conn_handle = BLE_HS_CONN_HANDLE_NONE;
        notify_state = event->subscribe.cur_notify;
        notify_conn_handle = 0;
        blemouse_advertise();
        break;
    }
        
    case BLE_GAP_EVENT_SUBSCRIBE:
        {
            MODLOG_DFLT(INFO, "Subscribe event: conn=%d, val_handle=%d, cur_notify=%d, cur_indicate=%d\n",
                        event->subscribe.conn_handle, event->subscribe.attr_handle, 
                        event->subscribe.cur_notify, event->subscribe.cur_indicate);
            if (event->subscribe.attr_handle == gatt_svr_handles.hid_report_handle||
                event->subscribe.attr_handle == gatt_svr_handles.hid_boot_input_handle) {
                if(event->subscribe.cur_notify)
                {
                    notify_state = event->subscribe.cur_notify;
                    notify_conn_handle = event->subscribe.conn_handle;
                    blemouse_tx_reset();
                }
            }

            break;
        }
        

    case BLE_GAP_EVENT_ADV_COMPLETE:
        MODLOG_DFLT(INFO, "adv complete\n");
        blemouse_tx_stop();
        notify_state = event->subscribe.cur_notify;
        notify_conn_handle = 0;
        blemouse_advertise();
        break;

    case BLE_GAP_EVENT_ENC_CHANGE:
        iot_printf("encryption change event;status=%d\n",event->enc_change.status);
        break;

    case BLE_GAP_EVENT_REPEAT_PAIRING:
        /* We already have a bond with the peer, but it is attempting to
         * establish a new secure link.  This app sacrifices security for
         * convenience: just throw away the old bond and accept the new link.
         */

        /* Delete the old bond. */
        rc = ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc);
        assert(rc == 0);
        ble_store_util_delete_peer(&desc.peer_id_addr);
        /* Return BLE_GAP_REPEAT_PAIRING_RETRY to indicate that the host should
         * continue with the pairing operation.
         */
         return BLE_GAP_REPEAT_PAIRING_RETRY;
    default:
        break;
    }

    return 0;
}

void
blemouse_advertise(void)
{
    struct ble_gap_adv_params adv_params;
    struct ble_hs_adv_fields fields;
    int rc;
    ble_uuid16_t uuids16[2];

    ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT,
    ble_hs_cfg.sm_bonding = 1,
    ble_hs_cfg.sm_mitm = 0,
    ble_hs_cfg.sm_sc = 0;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
	ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    /*
     *  Set the advertisement data included in our advertisements:
     *     o Flags (indicates advertisement type and other general info)
     *     o Advertising tx power
     *     o Device name
     */
    memset(&fields, 0, sizeof(fields));

    /*
     * Advertise two flags:
     *      o Discoverability in forthcoming advertisement (general)
     *      o BLE-only (BR/EDR unsupported)
     */
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;

    //Hid service uuid
    uuids16[0].u.type = BLE_UUID_TYPE_16;
	uuids16[0].value = 0x1812;
	uuids16[1].u.type = BLE_UUID_TYPE_16;
	uuids16[1].value = 0x180A;
    fields.uuids16 = &uuids16[0];
    fields.num_uuids16 = 2;
	fields.uuids16_is_complete = 1;
    const char *name = "HID Mouse";
    fields.name = (uint8_t *)name;
    fields.name_len = strlen(name);
    fields.name_is_complete = 1;
    fields.appearance = 0x03C1;
    /*
     * Indicate that the TX power level field should be included; have the
     * stack fill this value automatically.  This is done by assigning the
     * special value BLE_HS_ADV_TX_PWR_LVL_AUTO.
     */

    rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        iot_printf( "error setting advertisement data; rc=%d\n", rc);
        return;
    }
    /* Begin advertising */
    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode        = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode        = BLE_GAP_DISC_MODE_GEN;
    rc = ble_gap_adv_start(blemouse_addr_type, NULL, BLE_HS_FOREVER,
                           &adv_params, blemouse_gap_event, &adv_params);
    if (rc != 0) {
        iot_printf("Error enabling advertisement; rc=%d\n", rc);
        return;
    }
    
    iot_printf("advertisement start\n");

}

static void
ble_tx_mouse(struct ble_npl_event *ev)
{

    if(!notify_state)
    {
        blemouse_tx_stop();
        return ;
    }
    int dx = 0;
    int dy = 0;
    uint8_t mouse_x = 0;
    uint8_t mouse_y = 0;
    //Simulation of mouse moves
    mouse_x = 10;
    mouse_y = 10;
    int nx = virt_x + mouse_x;
    int ny = virt_y + mouse_y;

    if(nx < 0)nx = 0;
    if(nx > SCREEN_W)nx = SCREEN_W;
    if(ny < 0)ny = 0;
    if(ny > SCREEN_H)ny = SCREEN_H;

    dx = nx - virt_x;
    dy = ny - virt_y;

    current_report[0] = 0;
    current_report[1] = (uint8_t)dx;
    current_report[2] = (uint8_t)dy;
    current_report[3] = 0x00;

    virt_x = nx;
    virt_y = ny;

    struct os_mbuf *om = ble_hs_mbuf_from_flat(&current_report, sizeof(current_report));
    int rc = ble_gattc_notify_custom(notify_conn_handle, gatt_svr_handles.hid_report_handle, om);
    if(rc!=0)
    {
        MODLOG_DFLT(ERROR, "send mouse data failed; rc=%d\n", rc);
    }
    blemouse_tx_reset();
}

#if ENANBLE_HID_MOUSE
void ble_mouse_init(void)
{
    ble_svc_gap_init();
    ble_svc_gatt_init();
    gatt_mouse_svr_init();
}
#endif
void ble_mouse_adv_init(void* argc)
{
    /* Use privacy */
    ble_npl_callout_init(&blemouse_tx_timer, nimble_port_get_dflt_eventq(),
                ble_tx_mouse, NULL);

    /* Begin advertising */
    blemouse_advertise();
}

void ble_mouse_startup(void)
{
    iot_printf("BLE_Mouse_Start!\n");
    ble_mouse_demo_t.fn		    = ble_mouse_adv_init;
	ble_mouse_demo_t.name 	    = "mouse";
	ble_mouse_demo_t.stack_size = CONFIG_LMAC_STK_SIZE; 
	ble_mouse_demo_t.arg		= NULL;
	ble_mouse_demo_t.prio 	    = CONFIG_TCPAPP_THREAD_PRIORITY;
	ble_mouse_demo_t.task 	    = NULL;
	ble_mouse_demo_t.ptos 	    = NULL; 

	if(hal_create_thread(&ble_mouse_demo_t) != HAL_SUCCESS){
		wifi_printk(WIFI_OS,"lmac_bh fail\n"); 
        return;
	}
}