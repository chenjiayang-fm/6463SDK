#ifndef H_BLEMOUSE_
#define H_BLEMOUSE_

#include <stdint.h>
#include "nimble/ble.h"
#include "modlog/modlog.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "host/ble_hs.h"
#include "host/ble_uuid.h"

#define ENANBLE_HID_MOUSE 0

struct gatt_svr_handles{
    uint16_t hid_info_handle;
    uint16_t hid_report_map_handle;
    uint16_t hid_report_handle;
    uint16_t protocol_mode_handle;
    uint16_t hid_control_point_handle;
    uint16_t hid_boot_input_handle;
    uint16_t dvinfo_manuf_name_handle;
    uint16_t dvinfo_sw_rev_handle;
    uint16_t dvinfo_model_num_handle;
};

#if ENANBLE_HID_MOUSE
void ble_mouse_init(void);
#endif

void gatt_mouse_svr_init(void);
#endif
void blemouse_advertise(void);