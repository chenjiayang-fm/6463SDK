#include "hal.h"
#include "wifi_api.h"
#include "app_flash_param.h"
#include "atbm_joylink_app.h"
#include "atbm_wifi_driver_api_export.h"
#include "joylink_config.h"
#include "joylink_smnt.h"

#ifdef CONFIG_JOY_LINK	

FLASH_FUNC int get_result_cb(joylink_smnt_result_t result)
{
	int i;
	int key_mgmt;
	if(joylink_is_start())
		return;
	switch(result.smnt_result_status){
		case smnt_result_ok:
			iot_printf("ssid&password receive success ssid len:%d pwd len:%d\n", result.jd_ssid_len, result.jd_password_len);
			break;
		case smnt_result_decrypt_error:
			iot_printf("decrypt error\n");
			return -EINVAL;
		case smnt_result_ssidlen_error:
			iot_printf("ssid len error: %d\n", result.jd_ssid_len);
			return -EINVAL;
		case smnt_result_pwdlen_error:
			iot_printf("password len error: %d\n", result.jd_password_len);
			return -EINVAL;
		default:
			iot_printf("valid status value\n");
	}
	

	if(result.jd_password_len >= 8){
		key_mgmt = KEY_WPA2;
	}
	else if(result.jd_password_len==5){
		key_mgmt = KEY_WEP;
	}
	else if(result.jd_password_len==13){
		key_mgmt = KEY_WEP;
	}
	else if(result.jd_password_len==0){
		key_mgmt = KEY_NONE;
	}
	else {
		key_mgmt = KEY_NONE;
		iot_printf("<ERROR> smartconfig key len error %d\n",result.jd_password_len);
	}
	
	joylink_stop();
	atbm_wifi_disconnect_call_task();
	atbm_wifi_set_config(result.jd_ssid,result.jd_ssid_len,result.jd_password,result.jd_password_len,key_mgmt,0, NULL);
	atbmwifi_flash_param_wificonfig_change_force();
	atbm_wifi_connect_ap();
	return 0;
}

FLASH_FUNC int atbm_joylink_start()
{
	uint8 secretKey[17] = JOYLINK_SMARTCONFIG_SECRETKEY;
	joylink_smnt_param_t joy_init = {
			.get_result_callback = get_result_cb,
			.switch_channel_callback = joy_switch_channel_cb,
	};
	
	memcpy(joy_init.secretkey, secretKey, sizeof(secretKey));
	return joylink_start(&joy_init);


}
FLASH_FUNC int atbm_joylink_stop()
{
	return joylink_stop();
}

#else // CONFIG_JOY_LINK	

FLASH_FUNC int atbm_joylink_start()
{
	return -1;
}
FLASH_FUNC int atbm_joylink_stop()
{
	return -1;
}

#endif // CONFIG_JOY_LINK	
