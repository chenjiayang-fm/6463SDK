
#ifdef DEV_BIND_ENABLED
#include "infra_config.h"
#include <string.h>
#include "infra_defs.h"
#include "dev_bind_wrapper.h"
#endif

#if defined(WIFI_PROVISION_ENABLED)
/*
 * Copyright (C) 2015-2018 Alibaba Group Holding Limited
 */

#include "iot_import_awss.h"
#include "hal.h"
#include "wifi_api.h"
#include "aws_lib.h"

/**
 * @brief   获取配网服务(`AWSS`)的超时时间长度, 单位是毫秒
 *
 * @return  超时时长, 单位是毫秒
 * @note    推荐时长是60,0000毫秒
 */
int HAL_Awss_Get_Timeout_Interval_Ms(void)
{
    return 30 * 60 * 1000;
}

/**
 * @brief   获取在每个信道(`channel`)上扫描的时间长度, 单位是毫秒
 *
 * @return  时间长度, 单位是毫秒
 * @note    推荐时长是200毫秒到400毫秒
 */
int HAL_Awss_Get_Channelscan_Interval_Ms(void)
{
    return 550;
}
static awss_recv_80211_frame_cb_t aliyun_st_cb=NULL;

/**
 * @brief   设置Wi-Fi网卡工作在监听(Monitor)模式, 并在收到802.11帧的时候调用被传入的回调函数
 *
 * @param[in] cb @n A function pointer, called back when wifi receive a frame.
 */
void HAL_Awss_Open_Monitor(_IN_ awss_recv_80211_frame_cb_t cb)
{
	aliyun_st_cb = cb; 
	iot_printf("%s ++\n",__func__);
	atbm_wifi_smart_config_start(ALIYUN_CONFIGURE);
	atbmwifi_monitor_enable();
}

/**
 * @brief   设置Wi-Fi网卡离开监听(Monitor)模式, 并开始以站点(Station)模式工作
 */
void HAL_Awss_Close_Monitor(void)
{
	aliyun_st_cb= NULL;
	iot_printf("%s ++\n",__func__);
	atbmwifi_monitor_disable();
}


void HAL_Awss_Rx_hander(struct sk_buff *skb,int channel)
{
	if(aliyun_st_cb)
	aliyun_st_cb(OS_SKB_DATA(skb), OS_SKB_LEN(skb),AWS_LINK_TYPE_NONE,0,atbm_wifi_get_skb_rssi(skb),channel);
}
/**
 * @brief   设置Wi-Fi网卡切换到指定的信道(channel)上
 *
 * @param[in] primary_channel @n Primary channel.
 * @param[in] secondary_channel @n Auxiliary channel if 40Mhz channel is supported, currently
 *              this param is always 0.
 * @param[in] bssid @n A pointer to wifi BSSID on which awss lock the channel, most HAL
 *              may ignore it.
 */
void HAL_Awss_Switch_Channel(
            _IN_ char primary_channel,
            _IN_OPT_ char secondary_channel,
            _IN_OPT_ uint8_t bssid[ETH_ALEN])
{
	if(bssid){
		iot_printf("Awss chana %d"MACSTR" \n",__func__,primary_channel,MAC2STR(bssid));
	}
	else {
		iot_printf("Awsschan %d\n",primary_channel);
	}
		primary_channel = 11;
	atbmwifi_monitor_channel(primary_channel);
}

/**
 * @brief   要求Wi-Fi网卡连接指定热点(Access Point)的函数
 *
 * @param[in] connection_timeout_ms @n AP connection timeout in ms or HAL_WAIT_INFINITE
 * @param[in] ssid @n AP ssid
 * @param[in] passwd @n AP passwd
 * @param[in] auth @n optional(AWSS_AUTH_TYPE_INVALID), AP auth info
 * @param[in] encry @n optional(AWSS_ENC_TYPE_INVALID), AP encry info
 * @param[in] bssid @n optional(NULL or zero mac address), AP bssid info
 * @param[in] channel @n optional, AP channel info
 * @return
   @verbatim
     = 0: connect AP & DHCP success
     = -1: connect AP or DHCP fail/timeout
   @endverbatim
 * @see None.
 * @note
 *      If the STA connects the old AP, HAL should disconnect from the old AP firstly.
 *      If bssid specifies the dest AP, HAL should use bssid to connect dest AP.
 */
int HAL_Awss_Connect_Ap(
            _IN_ uint32_t connection_timeout_ms,
            _IN_ char ssid[HAL_MAX_SSID_LEN],
            _IN_ char passwd[HAL_MAX_PASSWD_LEN],
            _IN_OPT_ enum AWSS_AUTH_TYPE auth,
            _IN_OPT_ enum AWSS_ENC_TYPE encry,
            _IN_OPT_ uint8_t bssid[ETH_ALEN],
            _IN_OPT_ uint8_t channel)
{
	int key_mgmt=KEY_NONE;
	if(encry==AWSS_ENC_TYPE_WEP){
		key_mgmt=KEY_WEP;
	}
	else if(encry == AWSS_ENC_TYPE_NONE){
		key_mgmt=KEY_NONE;
	}
	else if(auth == AWSS_AUTH_TYPE_WPAPSK){
		key_mgmt=KEY_WPA;
	}
	else {
		if(strlen(passwd)==5){
			key_mgmt=KEY_WEP;
		}
		else if(strlen(passwd)==0){
			key_mgmt=KEY_NONE;
		}
		else {			
			key_mgmt=KEY_WPA2;
		}
	}
	iot_printf("%s ++\n",__func__);
	atbm_wifi_set_config(ssid,strlen(ssid), passwd, strlen(passwd), key_mgmt, 0, NULL);
	atbm_wifi_connect_ap();
	hal_sleep(100);
    return 0;
}

/**
 * @brief check system network is ready(get ip address) or not.
 *
 * @param None.
 * @return 0, net is not ready; 1, net is ready.
 * @see None.
 * @note None.
 */
int HAL_Sys_Net_Is_Ready()
{
	iot_printf("%s ++\n",__func__);
    return 	atbm_wifi_is_get_ipaddr_ok();    
}

/**
 * @brief   在当前信道(channel)上以基本数据速率(1Mbps)发送裸的802.11帧(raw 802.11 frame)
 *
 * @param[in] type @n see enum HAL_Awss_frame_type, currently only FRAME_BEACON
 *                      FRAME_PROBE_REQ is used
 * @param[in] buffer @n 80211 raw frame, include complete mac header & FCS field
 * @param[in] len @n 80211 raw frame length
 * @return
   @verbatim
   =  0, send success.
   = -1, send failure.
   = -2, unsupported.
   @endverbatim
 * @see None.
 * @note awss use this API send raw frame in wifi monitor mode & station mode
 */
int HAL_Wifi_Send_80211_Raw_Frame(_IN_ enum HAL_Awss_Frame_Type type,
                                  _IN_ uint8_t *buffer, _IN_ int len)
{
	iot_printf("%s ++\n",__func__);
    return 0;
}


/**
 * @brief   在站点(Station)模式下使能或禁用对管理帧的过滤
 *
 * @param[in] filter_mask @n see mask macro in enum HAL_Awss_frame_type,
 *                      currently only FRAME_PROBE_REQ_MASK & FRAME_BEACON_MASK is used
 * @param[in] vendor_oui @n oui can be used for precise frame match, optional
 * @param[in] callback @n see awss_wifi_mgmt_frame_cb_t, passing 80211
 *                      frame or ie to callback. when callback is NULL
 *                      disable sniffer feature, otherwise enable it.
 * @return
   @verbatim
   =  0, success
   = -1, fail
   = -2, unsupported.
   @endverbatim
 * @see None.
 * @note awss use this API to filter specific mgnt frame in wifi station mode
 */
int HAL_Wifi_Enable_Mgmt_Frame_Filter(
            _IN_ uint32_t filter_mask,
            _IN_OPT_ uint8_t vendor_oui[3],
            _IN_ awss_wifi_mgmt_frame_cb_t callback)
{
	iot_printf("%s ++\n",__func__);
    return 0;
}

/**
 * @brief   启动一次Wi-Fi的空中扫描(Scan)
 *
 * @param[in] cb @n pass ssid info(scan result) to this callback one by one
 * @return 0 for wifi scan is done, otherwise return -1
 * @see None.
 * @note
 *      This API should NOT exit before the invoking for cb is finished.
 *      This rule is something like the following :
 *      HAL_Wifi_Scan() is invoked...
 *      ...
 *      for (ap = first_ap; ap <= last_ap; ap = next_ap){
 *        cb(ap)
 *      }
 *      ...
 *      HAL_Wifi_Scan() exit...
 */
int HAL_Wifi_Scan(awss_wifi_scan_result_cb_t cb)
{
	iot_printf("%s ++\n",__func__);
    return 0;
}

/**
 * @brief   获取所连接的热点(Access Point)的信息
 *
 * @param[out] ssid: array to store ap ssid. It will be null if ssid is not required.
 * @param[out] passwd: array to store ap password. It will be null if ap password is not required.
 * @param[out] bssid: array to store ap bssid. It will be null if bssid is not required.
 * @return
   @verbatim
     = 0: succeeded
     = -1: failed
   @endverbatim
 * @see None.
 * @note
 *     If the STA dosen't connect AP successfully, HAL should return -1 and not touch the ssid/passwd/bssid buffer.
 */
int HAL_Wifi_Get_Ap_Info(
            _OU_ char ssid[HAL_MAX_SSID_LEN],
            _OU_ char passwd[HAL_MAX_PASSWD_LEN],
            _OU_ uint8_t bssid[ETH_ALEN])
{
	iot_printf("%s ++\n",__func__);
    return 0;
}

/* @brief   打开当前设备热点，并把设备由SoftAP模式切换到AP模式
 */
int HAL_Awss_Open_Ap(const char *ssid, const char *passwd, int beacon_interval, int hide)
{
	iot_printf("%s ++\n",__func__);

	atbm_wifi_set_config(ssid,strlen(ssid), passwd, strlen(passwd), KEY_WPA2, 0, NULL);
	//ssid,strlen(ssid),password,beacon_interval,KEY_WPA2
	atbm_wifi_change_mode(1);
	hal_sleep(100);
    return 0;
}

/* @brief   关闭当前设备热点，并把设备由SoftAP模式切换到Station模式
*/
int HAL_Awss_Close_Ap()
{
	iot_printf("%s ++\n",__func__);
	atbm_wifi_stopap();
    return 0;
}

#endif  /* #if defined(HAL_AWSS) */

//#ifdef DEV_BIND_ENABLED

/**
 * @brief   鑾峰彇Wi-Fi缃戝彛鐨凪AC鍦板潃, 鏍煎紡搴斿綋鏄�XX:XX:XX:XX:XX:XX"
 *
 * @param   mac_str : 鐢ㄤ簬瀛樻斁MAC鍦板潃瀛楃涓茬殑缂撳啿鍖烘暟缁� * @return  鎸囧悜缂撳啿鍖烘暟缁勮捣濮嬩綅缃殑瀛楃鎸囬拡
 */
char *HAL_Wifi_Get_Mac(_OU_ char mac_str[HAL_MAC_LEN])
{
	u8 mac_addr[6];
	atbm_wifi_get_mac_addr(mac_addr);
    sprintf(mac_str, "%02:%02:%02:%02:%02:%02",mac_addr[0],mac_addr[1],mac_addr[2],
		mac_addr[3],mac_addr[4],mac_addr[5]);
    return mac_str;
}
//#endif

