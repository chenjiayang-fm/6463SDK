#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "host/ble_hs.h"
#include "host/ble_uuid.h"
#include "blemouse.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

extern int ble_gatts_cccd_access(uint16_t conn_handle, uint16 attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg);
extern struct gatt_svr_handles gatt_svr_handles;
/* MOUSE configuration */
#define HID_SVR_UUID                            0x1812
#define HID_INFO_UUID                           0x2A4A
#define HID_REPORT_MAP_UUID                     0x2A4B 
#define HID_CONTROL_POINT_UUID                  0x2A4C
#define HID_REPORT_UUID                         0x2A4D
#define BLE_UUID_PROTOCOL_MODE_CHAR             0x2A4E
#define UUID_CLIENT_CHAR_CFG_UUID               0x2902
#define BLE_UUID16_BOOT_MOUSE_INPUT_REPORT      0x2A33
#define BLE_UUID_REPORT_REF_DESCR               0x2908
#define BLE_APPEARANCE_HID_MOUSE                0x03C1
#define GATT_DEVICE_INFO_UUID                   0x180A
#define GATT_MANUFACTURER_NAME_UUID             0x2A29
#define GATT_MODEL_NUMBER_UUID                  0x2A24
#define BLE_UUID_DIS_SW_REVISION 		        0x2A28

uint16_t hid_report_cccd;
uint16_t hid_report_rrd;
uint16_t hid_boot_input_cccd;
uint16_t hid_boot_input_rrd;
uint8_t current_report[4] = {0,0,0,0};
static const char *manuf_name = "Apache Mynewt";
static const char *model_num = "Mynewt Mouse";
static const char *sw = "v1.0.0";
static const uint8_t hid_boot_rrd[2] = {
    0x01,
    0x01
};
static const uint8_t hid_custom_rrd[2] = {
    0x01,
    0x01
};


static const uint8_t mouse_report_map[]=
{
    0x05,0x01,
    0x09,0x02,
    0xa1,0x01,
    0x09,0x01,
    0xa1,0x00,
    0x05,0x09,
    0x19,0x01,
    0x29,0x03,
    0x15,0x00,
    0x25,0x01,
    0x95,0x03,
    0x75,0x01,
    0x81,0x02,
    0x95,0x01,
    0x75,0x05,
    0x81,0x03,
    0x05,0x01,
    0x09,0x30,
    0x09,0x31,
    0x15,0x81,
    0x25,0x7F,
    0x75,0x08,
    0x95,0x02,
    0x81,0x06,
    0xc0,
    0xc0
};

static int
gatt_svr_chr_access_device_info(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    uint16_t uuid;
    int rc;

    uuid = ble_uuid_u16(ctxt->chr->uuid);
    switch(uuid)
    {
        case GATT_MANUFACTURER_NAME_UUID:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                rc = os_mbuf_append(ctxt->om, manuf_name, strlen(manuf_name));
                return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
            }
            break;
        }
        case GATT_MODEL_NUMBER_UUID:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                rc = os_mbuf_append(ctxt->om, model_num, strlen(model_num));
                return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
            }
            break;
        }
        case BLE_UUID_DIS_SW_REVISION:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                rc = os_mbuf_append(ctxt->om, sw, strlen(sw));
                return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
            }
            break;
        }
            default:
            break;
    }
    return BLE_ATT_ERR_UNLIKELY;
}


static int
gatt_svr_chr_access_hid(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    uint16_t uuid = ble_uuid_u16(ctxt->chr->uuid);
    int rc;
    switch(uuid)
    {
        case HID_INFO_UUID:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                const uint8_t hid_info[] = {0x01,0x01,0x00,0x02};
                if (os_mbuf_append(ctxt->om,hid_info,sizeof(hid_info)) == 0)
                {
                    return 0;
                }
            }
            break;
        } 

        case HID_REPORT_MAP_UUID:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                if (os_mbuf_append(ctxt->om,mouse_report_map,sizeof(mouse_report_map)) == 0)
                {
                    return 0;
                }
            }
            break;
        }
            
        case HID_CONTROL_POINT_UUID:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR)
            {
                return 0;
            }
            break;
        } 
            
        case BLE_UUID_PROTOCOL_MODE_CHAR:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                uint8_t mode = 0x00;
                if (os_mbuf_append(ctxt->om,&mode,sizeof(mode)) == 0)
                {
                    return 0;
                }
            }
            else if(ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR)
            {
                return 0;
            }
            break;
        }
        case BLE_UUID16_BOOT_MOUSE_INPUT_REPORT:
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                if (os_mbuf_append(ctxt->om,current_report,sizeof(current_report)) == 0)
                {
                    return 0;
                }
            }
            else
            {
                return 0;
            }
            break;
        }
        case HID_REPORT_UUID: 
        {
            if(ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
            {
                if (os_mbuf_append(ctxt->om,current_report,sizeof(current_report)) == 0)
                {
                    return 0;
                }
            }
            else
            {
                return 0;
            }
            break;
        }
        default:
        return BLE_ATT_ERR_UNLIKELY;
    }
    return BLE_ATT_ERR_UNLIKELY;
}
/*****************************************************/
static const struct ble_gatt_svc_def gatt_svr_svcs_mouse[] = {
    {
        /*** Service: DEVICE INFORMATION. */
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(GATT_DEVICE_INFO_UUID),
        .characteristics = (struct ble_gatt_chr_def[]) { {
                .uuid = BLE_UUID16_DECLARE(GATT_MANUFACTURER_NAME_UUID),
                .access_cb = gatt_svr_chr_access_device_info,
                .flags = BLE_GATT_CHR_F_READ,
                .val_handle = &gatt_svr_handles.dvinfo_manuf_name_handle,
            }, {
                .uuid = BLE_UUID16_DECLARE(GATT_MODEL_NUMBER_UUID),
                .access_cb = gatt_svr_chr_access_device_info,
                .flags = BLE_GATT_CHR_F_READ,
                .val_handle = &gatt_svr_handles.dvinfo_model_num_handle,
            },
            {
                .uuid = BLE_UUID16_DECLARE(BLE_UUID_DIS_SW_REVISION),
                .access_cb = gatt_svr_chr_access_device_info,
                .flags = BLE_GATT_CHR_F_READ,
                .val_handle = &gatt_svr_handles.dvinfo_sw_rev_handle,
            }, {
                0, /* No more characteristics in this service. */
            } },
    },

    {
        /*** Service: HID. */
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(HID_SVR_UUID),
        .characteristics = (struct ble_gatt_chr_def[]) { {
                .uuid = BLE_UUID16_DECLARE(HID_REPORT_MAP_UUID),
                .access_cb = gatt_svr_chr_access_hid,
                .flags = BLE_GATT_CHR_F_READ,
                .val_handle = &gatt_svr_handles.hid_report_map_handle,
            }, {
                .uuid = BLE_UUID16_DECLARE(HID_REPORT_UUID),
                .access_cb = gatt_svr_chr_access_hid,
                .flags = BLE_GATT_CHR_F_READ|BLE_GATT_CHR_F_WRITE|BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &gatt_svr_handles.hid_report_handle,
                .descriptors = (struct ble_gatt_dsc_def[]){ {
                        .uuid = BLE_UUID16_DECLARE(UUID_CLIENT_CHAR_CFG_UUID),
                        .access_cb = gatt_svr_chr_access_hid,
                        .att_flags = BLE_ATT_F_READ|BLE_ATT_F_WRITE,
                        .arg = &hid_report_cccd,
                    }, {
                        .uuid = BLE_UUID16_DECLARE(BLE_UUID_REPORT_REF_DESCR),
                        .access_cb = gatt_svr_chr_access_hid,
                        .att_flags = BLE_ATT_F_READ,
                        .arg = &hid_report_rrd,
                    },  {
                        0, /* No more descriptors in this characteristic. */
                    } }
            }, {
                .uuid = BLE_UUID16_DECLARE(BLE_UUID16_BOOT_MOUSE_INPUT_REPORT),
                .access_cb = gatt_svr_chr_access_hid,
                .flags = BLE_GATT_CHR_F_READ|BLE_GATT_CHR_F_WRITE|BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &gatt_svr_handles.hid_boot_input_handle,
                .descriptors = (struct ble_gatt_dsc_def[]){ {
                        .uuid = BLE_UUID16_DECLARE(UUID_CLIENT_CHAR_CFG_UUID),
                        .access_cb = gatt_svr_chr_access_hid,
                        .att_flags = BLE_ATT_F_READ|BLE_ATT_F_WRITE,
                        .arg = &hid_boot_input_cccd,
                    }, {
                        .uuid = BLE_UUID16_DECLARE(BLE_UUID_REPORT_REF_DESCR),
                        .access_cb = gatt_svr_chr_access_hid,
                        .att_flags = BLE_ATT_F_READ,
                        .arg = &hid_boot_input_rrd,
                    },  {
                        0, /* No more descriptors in this characteristic. */
                    } }
            }, {
                .uuid = BLE_UUID16_DECLARE(BLE_UUID_PROTOCOL_MODE_CHAR),
                .access_cb = gatt_svr_chr_access_hid,
                .flags = BLE_GATT_CHR_F_READ|BLE_GATT_CHR_PROP_WRITE_NO_RSP,
                .val_handle = &gatt_svr_handles.protocol_mode_handle,
            }, {
                .uuid = BLE_UUID16_DECLARE(HID_INFO_UUID),
                .access_cb = gatt_svr_chr_access_hid,
                .flags = BLE_GATT_CHR_F_READ,
                .val_handle = &gatt_svr_handles.hid_info_handle,
            }, {
                .uuid = BLE_UUID16_DECLARE(HID_CONTROL_POINT_UUID),
                .access_cb = gatt_svr_chr_access_hid,
                .flags = BLE_GATT_CHR_PROP_WRITE_NO_RSP,
                .val_handle = &gatt_svr_handles.hid_control_point_handle,
            }, {
                0, /* No more characteristics in this service. */
            } },
    },
    {
        0, /* No more services. */
    },
};

void
gatt_mouse_svr_init(void)
{
    int rc;

    rc = ble_gatts_count_cfg(gatt_svr_svcs_mouse);
    assert(rc == 0);

    rc = ble_gatts_add_svcs(gatt_svr_svcs_mouse);
    assert(rc == 0);

}