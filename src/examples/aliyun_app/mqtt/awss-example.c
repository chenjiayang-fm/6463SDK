#ifdef CONFIG_ALI_YUN
#include "hal.h"
#include "iot_export.h"
#include "wrappers_defs.h"

#ifdef WIFI_PROVISION_ENABLED

#define AWSS_SSID_MAXLEN   (32)
#define AWSS_PASSWD_MAXLEN (64)
#define AWSS_BSSID_MAXLEN  (6)

static u8 awss_suc_semphore = 0;
static u8 awss_suc_connect_aha = 0;
static void *awss_thread_handler = NULL;

void LITE_set_loglevel(int);

FLASH_FUNC static void awss_save_router_info()
{
}

#if !defined(DEVICE_MODEL_ENABLED) && defined(DEV_BIND_ENABLED)
static void *awss_bind_thread_handler = NULL;
FLASH_FUNC void *awss_bind_thread_task(void *param)
{
    void *handler = awss_bind_thread_handler;
    awss_report_cloud();

    awss_bind_thread_handler = NULL;

    HAL_ThreadDelete(handler);

    return NULL;
}

FLASH_FUNC static void awss_bind_start_task()
{
    hal_os_thread_param_t param = {0};

    if (awss_bind_thread_handler != NULL)
        return NULL;

    param.stack_size = 4096;
    HAL_ThreadCreate(&awss_bind_thread_handler, awss_bind_thread_task, NULL, &param, NULL);
}
#endif
/*
 * Note:
 * the linkkit_event_monitor must not block and should run to complete fast
 * if user wants to do complex operation with much time,
 * user should post one task to do this, not implement complex operation in
 * linkkit_event_monitor
 */

FLASH_FUNC static void linkkit_event_monitor(int event)
{
    switch (event) {
        case IOTX_AWSS_START: /* AWSS start without enbale, just supports device discover */
            /* operate led to indicate user */
            HAL_Printf("IOTX_AWSS_START");
            break;
        case IOTX_AWSS_ENABLE: /* AWSS enable, AWSS doesn't parse awss packet until AWSS is enabled. */
            HAL_Printf("IOTX_AWSS_ENABLE");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_LOCK_CHAN: /* AWSS lock channel(Got AWSS sync packet) */
            //HAL_Printf("IOTX_AWSS_LOCK_CHAN");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_PASSWD_ERR: /* AWSS decrypt passwd error */
            HAL_Printf("IOTX_AWSS_PASSWD_ERR");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_GOT_SSID_PASSWD:
            HAL_Printf("IOTX_AWSS_GOT_SSID_PASSWD");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_CONNECT_ADHA: /* AWSS try to connnect adha (device
                                      * discover, router solution) */
            HAL_Printf("IOTX_AWSS_CONNECT_ADHA");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_CONNECT_ADHA_FAIL: /* AWSS fails to connect adha */
            HAL_Printf("IOTX_AWSS_CONNECT_ADHA_FAIL");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_CONNECT_AHA: /* AWSS try to connect aha (AP solution) */
            HAL_Printf("IOTX_AWSS_CONNECT_AHA");
            /* operate led to indicate user */
			awss_suc_connect_aha = 1;
            break;
        case IOTX_AWSS_CONNECT_AHA_FAIL: /* AWSS fails to connect aha */
            HAL_Printf("IOTX_AWSS_CONNECT_AHA_FAIL");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_SETUP_NOTIFY: /* AWSS sends out device setup information
                                      * (AP and router solution) */
            HAL_Printf("IOTX_AWSS_SETUP_NOTIFY");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_CONNECT_ROUTER: /* AWSS try to connect destination router */
            HAL_Printf("IOTX_AWSS_CONNECT_ROUTER");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_CONNECT_ROUTER_FAIL: /* AWSS fails to connect destination router. */
            HAL_Printf("IOTX_AWSS_CONNECT_ROUTER_FAIL");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_GOT_IP: /* AWSS connects destination successfully and got
                                * ip address */
            HAL_Printf("IOTX_AWSS_GOT_IP");
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_SUC_NOTIFY: /* AWSS sends out success notify (AWSS sucess) */
            HAL_Printf("IOTX_AWSS_SUC_NOTIFY,reboot system");
            /* operate led to indicate user */
            awss_save_router_info();
			//reboot system add by wp
			hal_system_reboot();
            break;
		case IOTX_AWSS_SUC_DONE:
			awss_suc_connect_aha =0;
			awss_suc_semphore =1;
            HAL_Printf("IOTX_AWSS_SUC_DONE");
			break;
        case IOTX_AWSS_BIND_NOTIFY: /* AWSS sends out bind notify information to
                              * support bind between user and device */
            HAL_Printf("IOTX_AWSS_BIND_NOTIFY");
			awss_suc_connect_aha =0;
            /* operate led to indicate user */
            break;
        case IOTX_AWSS_ENABLE_TIMEOUT: /* AWSS enable timeout
                                        * user needs to enable awss again to support get ssid & passwd of router */
            HAL_Printf("IOTX_AWSS_ENALBE_TIMEOUT");
            /* operate led to indicate user */

            /* it's just demo, manufacture should care about issue of security */
            awss_config_press();
            break;
        case IOTX_CONN_CLOUD: /* Device try to connect cloud */
            HAL_Printf("IOTX_CONN_CLOUD");
            /* operate led to indicate user */
            break;
        case IOTX_CONN_CLOUD_FAIL: /* Device fails to connect cloud, refer to
                                    * net_sockets.h for error code */
            HAL_Printf("IOTX_CONN_CLOUD_FAIL");
            /* operate led to indicate user */
            break;
        case IOTX_CONN_CLOUD_SUC: /* Device connects cloud successfully */
            HAL_Printf("IOTX_CONN_CLOUD_SUC");
            /* operate led to indicate user */
#if !defined(DEVICE_MODEL_ENABLED) && defined(DEV_BIND_ENABLED)
            awss_bind_start_task();
#endif
            break;
        case IOTX_RESET: /* Linkkit reset success (just got reset response from
                          * cloud without any other operation) */
            HAL_Printf("IOTX_RESET");
            /* operate led to indicate user */
            break;
        default:
            break;
    }
}

FLASH_FUNC static int awss_valid_bssid(const char *bssid)
{
    char zero[AWSS_BSSID_MAXLEN] =  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    char bcast[AWSS_BSSID_MAXLEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    if (bssid == NULL)
        return 0;

    if (memcmp(bssid, zero, sizeof(zero)) == 0)
        return 0;

    if (memcmp(bssid, bcast, sizeof(bcast)) == 0)
        return 0;

    return 1;
}

FLASH_FUNC static int awss_valid_passwd(const char *passwd)
{
    if (passwd == NULL || strlen(passwd) > AWSS_PASSWD_MAXLEN)
        return 0;

    return 1;
}

FLASH_FUNC static int awss_valid_ssid(const char *ssid)
{
    if (ssid == NULL || strlen(ssid) > AWSS_SSID_MAXLEN || strlen(ssid) == 0)
        return 0;

    return 1;
}

FLASH_FUNC static int awss_demo()
{
 
    /*
     * invalid router information or connect router failed
     */
    iotx_event_regist_cb(linkkit_event_monitor);
    /* it's just demo, manufacture should care about issue of security */
    awss_config_press();
    awss_start();

    return 0;
}
static int awss_thead_quit = 0;
extern int switch_ap_done;

FLASH_FUNC void *awss_thread_task(void *param)
{
	int loop = 50;
	
    if(awss_demo()<0)
		return NULL;
	iot_printf("switch_ap_done=%d\n", switch_ap_done);
	while(!awss_thead_quit){
		if((!awss_suc_connect_aha &&(awss_suc_semphore || (loop--<0))) || (switch_ap_done)){
			solo_example();
			break;
		}
		CoAPServer_no_loop_yield();
		
		hal_sleep(100);
	}
	
	awss_thead_quit = 1;
    return NULL;
}
#endif



FLASH_FUNC int awss_test_main()
{
    /* set DEBUG LOG LEVEL */
   // LITE_set_loglevel(5);
	if(awss_thead_quit==0){		
		awss_thread_delete();
		hal_sleep(500);
	}

    do {
        hal_os_thread_param_t param = {0};
        /*
         * stack size for awss_thread_task should been larger than 4K
         */
        param.name = "awss_main";
        param.stack_size = 8*1024;
		awss_thead_quit = 0;
       // HAL_ThreadCreate(&awss_thread_handler, awss_thread_task, NULL, &param, NULL);
		sys_thread_new("awss_main", awss_thread_task, NULL,param.stack_size,CONFIG_LMAC_THREAD_PRIORITY);
    } while (0);

    return 0;
}

void awss_thread_delete()
{
	awss_thead_quit = 1;
}
#endif  //CONFIG_ALI_YUN
