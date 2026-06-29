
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
extern uint8 zconfig_finished;
/**
 * @brief   閼惧嘲褰囬柊宥囩秹閺堝秴濮�`AWSS`)閻ㄥ嫯绉撮弮鑸垫闂傛挳鏆辨惔锟�閸楁洑缍呴弰顖涱嚑缁夛拷 *
 * @return  鐡掑懏妞傞弮鍫曟毐, 閸楁洑缍呴弰顖涱嚑缁夛拷 * @note    閹恒劏宕橀弮鍫曟毐閺勶拷0,0000濮ｎ偆顫� */
FLASH_FUNC int HAL_Awss_Get_Timeout_Interval_Ms(void)
{
    return 30 * 60 * 1000;
}

/**
 * @brief   閼惧嘲褰囬崷銊︾槨娑擃亙淇婇柆锟絗channel`)娑撳﹥澹傞幓蹇曟畱閺冨爼妫块梹鍨, 閸楁洑缍呴弰顖涱嚑缁夛拷 *
 * @return  閺冨爼妫块梹鍨, 閸楁洑缍呴弰顖涱嚑缁夛拷 * @note    閹恒劏宕橀弮鍫曟毐閺勶拷00濮ｎ偆顫楅崚锟�0濮ｎ偆顫� */
FLASH_FUNC int HAL_Awss_Get_Channelscan_Interval_Ms(void)
{
    return 250;
}
static awss_recv_80211_frame_cb_t aliyun_st_cb=NULL;

/**
 * @brief   鐠佸墽鐤哤i-Fi缂冩垵宕卞銉ょ稊閸︺劎娲冮崥锟組onitor)濡�绱� 楠炶泛婀弨璺哄煂802.11鐢呮畱閺冭泛锟界拫鍐暏鐞氼偂绱堕崗銉ф畱閸ョ偠鐨熼崙鑺ユ殶
 *
 * @param[in] cb @n A function pointer, called back when wifi receive a frame.
 */
FLASH_FUNC void HAL_Awss_Open_Monitor(_IN_ awss_recv_80211_frame_cb_t cb)
{
	aliyun_st_cb = cb; 

	//Console_SetPolling(0);
	atbm_wifi_smart_config_start(ALIYUN_CONFIGURE);
	atbmwifi_monitor_enable();
	atbmwifi_monitor_filtermgmt();
	atbmwifi_monitor_filterdata();
}

/**
 * @brief   鐠佸墽鐤哤i-Fi缂冩垵宕辩粋璇茬磻閻╂垵鎯�Monitor)濡�绱� 楠炶泛绱戞慨瀣╀簰缁旀瑧鍋�Station)濡�绱″銉ょ稊
 */
FLASH_FUNC void HAL_Awss_Close_Monitor(void)
{
	aliyun_st_cb= NULL;
	ht40_smartconfig_set_rx_cb(NULL);
	atbmwifi_monitor_disable();
}


//int  smartconfig_start_rx_fifo_cb(unsigned short length,int channel,int8 rssi,u32 rx_type );

extern int ht40_hint_frame_done;

void HAL_Awss_Rx_handerHT40(short len,  int channel,char rssi, u32 rx_type,u8 * machdr)
{	
  //	iot_printf("aliyun rx len:%d rssi:%d ch:%d\n",len,  rssi, channel);
  /*
  if(ew_state  == (int)(EW_CONFIG_ST_GET_MAGIC)){
	  ew_rssi = rssi;
	  ew_type = rx_type;
	  ew_smartconfig_step_1_fifo(length,channel);
  }
  else if(ew_state == (int)(EW_CONFIG_ST_GET_PAYLOAD)){
	  if(ew_type == rx_type){
		  ew_smartconfig_step_2_fifo(length, channel);
	  }
  }
  else	  {
  }
*/
if(len < 316)   //ali smartconfig data >256  + 40 base length. 36 + 24
{
    return;
}



	if(zconfig_finished)
	{
		iot_printf("zconfig_finished :%d\n", zconfig_finished);
		return;
	}
  
	if(aliyun_st_cb)
	aliyun_st_cb(machdr, len, AWSS_LINK_TYPE_HT40_CTRL,1,rssi, channel,rx_type);
}
FLASH_FUNC void HAL_Awss_Rx_hander(struct sk_buff *skb,int channel)
{
	if(aliyun_st_cb)
		{
		//return;  //debug , ,delete

      // if(OS_SKB_LEN(skb) < 316)    //256 + 24 + 36 ,, aha mode use beacon frame from this handler, should not filter here.
       //	{
      // 	  return;
       //	}	  
	  // iot_printf("OS_SKB_LEN(skb) :%d\n", OS_SKB_LEN(skb));
	aliyun_st_cb(OS_SKB_DATA(skb), OS_SKB_LEN(skb),AWS_LINK_TYPE_NONE,0,atbm_wifi_get_skb_rssi(skb),channel,0);
		}
}
/**
 * @brief   鐠佸墽鐤哤i-Fi缂冩垵宕遍崚鍥ㄥ床閸掔増瀵氱�姘辨畱娣囷繝浜�channel)娑擄拷 *
 * @param[in] primary_channel @n Primary channel.
 * @param[in] secondary_channel @n Auxiliary channel if 40Mhz channel is supported, currently
 *              this param is always 0.
 * @param[in] bssid @n A pointer to wifi BSSID on which awss lock the channel, most HAL
 *              may ignore it.
 */
FLASH_FUNC void HAL_Awss_Switch_Channel(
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
	//primary_channel = 11;
	atbmwifi_monitor_channel(primary_channel);
}

/**
 * @brief   鐟曚焦鐪癢i-Fi缂冩垵宕辨潻鐐村复閹稿洤鐣鹃悜顓犲仯(Access Point)閻ㄥ嫬鍤遍弫锟�*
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
FLASH_FUNC int HAL_Awss_Connect_Ap(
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
		key_mgmt=KEY_WPA2;
	}
	iot_printf("ssid %s passwd %s pwdlen %d,key_mgmt %d\n",ssid,passwd,strlen(passwd),key_mgmt);
	atbm_wifi_set_config(ssid,strlen(ssid), passwd, strlen(passwd), key_mgmt, 0, NULL);
	atbm_wifi_connect_ap();
	atbm_wifi_wait_get_ipaddr_ok();
	atbmwifi_flash_param_wificonfig_change_force();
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
FLASH_FUNC int HAL_Sys_Net_Is_Ready()
{
    return 	atbm_wifi_is_get_ipaddr_ok();    
}

/**
 * @brief   閸︺劌缍嬮崜宥勪繆闁拷channel)娑撳﹣浜掗崺鐑樻拱閺佺増宓侀柅鐔哄芳(1Mbps)閸欐垿锟界憗鍝ユ畱802.11鐢拷raw 802.11 frame)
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
FLASH_FUNC int HAL_Wifi_Send_80211_Raw_Frame(_IN_ enum HAL_Awss_Frame_Type type,
                                  _IN_ uint8_t *buffer, _IN_ int len)
{
    return 0;
}


/**
 * @brief   閸︺劎鐝悙锟絊tation)濡�绱℃稉瀣╁▏閼宠姤鍨ㄧ粋浣烘暏鐎靛湱顓搁悶鍡楁姎閻ㄥ嫯绻冨锟�*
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
FLASH_FUNC int HAL_Wifi_Enable_Mgmt_Frame_Filter(
            _IN_ uint32_t filter_mask,
            _IN_OPT_ uint8_t vendor_oui[3],
            _IN_ awss_wifi_mgmt_frame_cb_t callback)
{
	iot_printf("%s ++\n",__func__);
    return 0;
}

/**
 * @brief   閸氼垰濮╂稉锟筋偧Wi-Fi閻ㄥ嫮鈹栨稉顓熷閹伙拷Scan)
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
static awss_wifi_scan_result_cb_t g_scan_cb;
FLASH_FUNC int HAL_Wifi_Scan_Complete()
{
	struct atbmwifi_scan_result * ret;
	enum AWSS_AUTH_TYPE auth;
	enum AWSS_ENC_TYPE encry;
	int i=0;
	if(g_scan_cb==NULL)
		return;
	//while(atbm_wifi_scan_is_done()==0){
	//	hal_sleep(100);
	//}
	ret = atbm_wifi_scan_get_result();
	if(ret ){
		for(i=0;i<ret->len;i++){
			if(ret->info[i].rsn && ret->info[i].wpa){
				auth = AWSS_AUTH_TYPE_WPAPSKWPA2PSK;
				encry = AWSS_ENC_TYPE_TKIPAES;
			}
			else if(ret->info[i].rsn){
				auth = AWSS_AUTH_TYPE_WPA2PSK;
				encry = AWSS_ENC_TYPE_AES;
			}
			else if(ret->info[i].wpa){
				auth = AWSS_AUTH_TYPE_WPAPSK;
				encry = AWSS_ENC_TYPE_TKIP;
			}
			else if(ret->info[i].encrypt){
				auth = AWSS_AUTH_TYPE_OPEN;
				encry = AWSS_ENC_TYPE_WEP;
			}
			else {
				auth = AWSS_AUTH_TYPE_OPEN;
				encry = AWSS_ENC_TYPE_NONE;
			}
			g_scan_cb(ret->info[i].ssid,ret->info[i].bssid,auth,encry,ret->info[i].channel,ret->info[i].rssi,(i+1)==ret->len);
		}
		iot_printf("%s --\n",__func__);
	}
	g_scan_cb = NULL;
}
int atbmwifi_scan_call_task();

FLASH_FUNC int HAL_Wifi_Scan(awss_wifi_scan_result_cb_t cb)
{
	//Console_SetPolling(1);
	//iot_printf("%s ++\n",__func__);
	if(atbmwifi_scan_call_task() ==0){
		g_scan_cb = cb;
		atbmwifi_RegisterEventHandler(WIFI_SCAN_COMPLETE_EVENT,HAL_Wifi_Scan_Complete);
		//iot_printf("%s --\n",__func__);
		return 0;
	}
	//iot_printf("%s --\n",__func__);
    return -1;
}

/**
 * @brief   閼惧嘲褰囬幍锟界箾閹恒儳娈戦悜顓犲仯(Access Point)閻ㄥ嫪淇婇幁锟�*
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
FLASH_FUNC int HAL_Wifi_Get_Ap_Info(
            _OU_ char ssid[HAL_MAX_SSID_LEN],
            _OU_ char passwd[HAL_MAX_PASSWD_LEN],
            _OU_ uint8_t bssid[ETH_ALEN])
{
	struct atbmwifi_configure config;


	atbm_wifi_get_config(&config);
	if(ssid){
		memcpy(ssid,config.ssid,HAL_MAX_SSID_LEN);
	}
	if(passwd){
		memcpy(passwd,config.password,config.password_len);
		passwd[config.password_len]=0;
	}
	if(bssid){
		memcpy(bssid,config.bssid,6);
	}
    return 0;
}

/* @brief   閹垫挸绱戣ぐ鎾冲鐠佹儳顦悜顓犲仯閿涘苯鑻熼幎濠咁啎婢跺洨鏁盨oftAP濡�绱￠崚鍥ㄥ床閸掔檰P濡�绱� */
FLASH_FUNC int HAL_Awss_Open_Ap(const char *ssid, const char *passwd, int beacon_interval, int hide)
{

	Console_SetPolling(1);
	iot_printf("%s ++\n",__func__);
	Console_SetPolling(0);

	atbm_wifi_set_config(ssid,strlen(ssid), passwd, strlen(passwd), KEY_WPA2, 0, NULL);
	//ssid,strlen(ssid),password,beacon_interval,KEY_WPA2
	atbm_wifi_change_mode(1);
	hal_sleep(100);
    return 0;
}

/* @brief   閸忔娊妫磋ぐ鎾冲鐠佹儳顦悜顓犲仯閿涘苯鑻熼幎濠咁啎婢跺洨鏁盨oftAP濡�绱￠崚鍥ㄥ床閸掔櫇tation濡�绱�*/
FLASH_FUNC int HAL_Awss_Close_Ap()
{
	Console_SetPolling(1);
	iot_printf("%s ++\n",__func__);
	Console_SetPolling(0);
	atbm_wifi_stopap();
    return 0;
}

#endif  /* #if defined(HAL_AWSS) */

//#ifdef DEV_BIND_ENABLED

/**
 * @brief   闁兼儳鍢茶ぐ鍢﹊-Fi缂傚啯鍨佃ぐ娑㈡儍閸戠嫕C闁革附婢樺锟�闁哄秶鍘х槐鈩冩償閺傝法绉奸柡鍕舵嫹XX:XX:XX:XX:XX:XX"
 *
 * @param   mac_str : 闁烩偓鍔嬬花顒傦拷濡粯鏉筂AC闁革附婢樺鍐拷濡ゅ喚鍎婂☉鎾瑰皺濞堟垹绱撻幘鍐叉毐闁告牜鍎ら弳鐔虹磼閿燂拷* @return  闁圭娲ら幃婊呯磽閹惧啿鏆遍柛鏍劋閺嗙喓绱掗崟顔藉闯濠殿喖顑勭紞鍛磾椤旂偓鐣遍悗娑欘殘椤戜線骞愰崶顒佸珱
*/
FLASH_FUNC char *HAL_Wifi_Get_Mac( char mac_str[HAL_MAC_LEN])
{
	uint8 mac_addr[6];
	atbm_wifi_get_mac_addr(mac_addr);
    //snprintf(mac_str,HAL_MAC_LEN,"%02x:%02x:%02x:%02x:%02x:%02x",mac_addr[0],mac_addr[1],mac_addr[2],
	//	mac_addr[3],mac_addr[4],mac_addr[5]);
	sprintf(mac_str,MACSTR,MAC2STR(mac_addr));

    return mac_str;
}
//#endif
