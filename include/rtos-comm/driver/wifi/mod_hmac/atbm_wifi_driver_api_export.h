/**************************************************************************************************************
 * altobeam IOT API
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 *
 *  The source code contains proprietary information of AltoBeam, and shall not be distributed, 
 *  copied, reproduced, or disclosed in whole or in part without prior written permission of AltoBeam.
*****************************************************************************************************************/

#ifndef ATBM_WIFI_DRIVER_API_H
#define ATBM_WIFI_DRIVER_API_H
#ifdef __cplusplus
extern "C" {
#endif

struct cfg80211_bss;

/*
atbm_wifi_at_cmd_other_cb at cmd, custom is not used
*/
enum {
	AT_CMD_START_MODE,
	AT_CMD_STOP_MODE,
	AT_CMD_SET_MAC,
	AT_CMD_SET_PS_MODE,
	AT_CMD_TX_FORCE_DATA,
	AT_CMD_TX_ETF_START,
	AT_CMD_TX_ETF_STOP,
	AT_CMD_RX_ETF_START,
	AT_CMD_RX_ETF_STOP,
	AT_CMD_TX_ETF_SINGLE_TONE,
	AT_CMD_SMART_SCAN,
	AT_CMD_TX_RATE_RETRY_POLICY,
	AT_CMD_SET_WMM,
	AT_CMD_SET_AP_KEEPALIVE_ITVL,
	AT_CMD_SET_MAX_BEACON_LOST
};

//typedef int int32_t;
//typedef unsigned int uint32_t;

enum nl80211_iftype {
	NL80211_IFTYPE_STATION,
	NL80211_IFTYPE_AP,
	NL80211_IFTYPE_APSTA,
	NL80211_IFTYPE_ADHOC,
	NL80211_IFTYPE_MONITOR,
	NL80211_IFTYPE_P2P_CLIENT,
	NL80211_IFTYPE_P2P_GO,

	/* keep last */
	NUM_NL80211_IFTYPES,
	NL80211_IFTYPE_MAX = NUM_NL80211_IFTYPES - 1
};

typedef enum _SECURITY_TYPE
{
	KEY_NONE = 0,
	KEY_WEP,
	KEY_WEP_SHARE,
	KEY_WPA,
	KEY_WPA2,
	KEY_WPA3,
	KEY_MAX,
}SECURITY_TYPE;

/* Authentication algorithms */
#define WLAN_AUTH_OPEN 0
#define WLAN_AUTH_SHARED_KEY 1
#define WLAN_AUTH_FT 2
#define WLAN_AUTH_SAE 3
#define WLAN_AUTH_LEAP 128
/*
this is scan result ,AP list struct
NOTE: this struct can not change  
NOTE: 结构体丝能隝愝修改,因为覝和sdio host driver 保挝一致,修改之坎需覝坌步修改6463 与host driver
*/
struct atbmwifi_scan_result_info{
	u8 ssid[33];
	u8 bssid[6];
	u8 ssidlen;
	u16 channel;
	u8 ht:1,
	   wpa:1,
	   rsn:1,
	   wps:1,
	   p2p:1,
	   b40M:1,
	   encrypt:1,
	   wpa3Only:1;
	s8 rssi;
	short pairwise_cipher;
	short group_cipher;
	u8 parent_bssid[6];
	u8 max_bssid_indicator;
	u8 bssid_index;
	u8  he:1,
		isNonTransBss:1;
};

/*
	len: it is num of info list
*/
struct atbmwifi_scan_result{
	int len;
	struct atbmwifi_scan_result_info *info;
};
typedef void (*atbm_wifi_scanRet_cb_t)(struct atbmwifi_scan_result *scan_result);
typedef void (*SuspendChangeCallback)(uint32_t oldValue, uint32_t newValue);

typedef void (*ATBM_WIFI_EVENT_HANDLER)(void);
enum WIFI_EVENT_ID {
	WIFI_CONNECT_SUCCESS,
	WIFI_CONNECT_FAIL,
	WIFI_CONNECT_LOSS,
	WIFI_STA_ADD_EVENT,//just in ap mode
	WIFI_STA_LOSS_EVENT,//just in ap mode
	WIFI_SCAN_COMPLETE_EVENT,//just in sta mode
	WIFI_CHANGE_MODE_SUCCESS,
	WIFI_CREATE_AP_SUCCESS,
	WIFI_SMARTCONFIG_SUCCESS,
	WIFI_SMARTCONFIG_FAIL,
	WIFI_CONNECT_GOT_IP,	
	WIFI_P2P_FIND_COMPLETE_EVENT,//
	WIFI_EVENT_MAX
};
enum WIFI_DISCONN {
	WIFI_BSS_LOST,
	WIFI_HOST_DISCONNECT,
	WIFI_AP_DEAUTH,
	WIFI_REASON_MAX
};
enum WIFI_CONN_STATUS{
	WIFI_FINDING_SSID,
	WIFI_JOINING,
	WIFI_GETTING_IP,
	WIFI_CONNECTED
};

enum WIFI_CONN_ERR{
	WIFI_NO_ERROR,
	WIFI_NOT_FOUND,
	WIFI_ENC_POLICY_ERR,
	WIFI_PWD_ERR,
	WIFI_AUTH_ASSOC_TIMEOUT
};

enum WIFI_REASON{
	WIFI_WAKEUP_REASON,
	WIFI_CONN_ERR_REASON,
	WIFI_DISCONN_REASON
};

enum {
	MATTER_EVENT_SCAN_DONE,
	MATTER_EVENT_STA_START,
	MATTER_EVENT_STA_CONNECTED,
	MATTER_EVENT_STA_DISCONNECTED,
	MATTER_EVENT_STA_STOP,
	MATTER_EVENT_AP_START,
	MATTER_EVENT_AP_STOP,
	MATTER_EVENT_AP_STACONNECTED,
	MATTER_EVENT_STA_GOT_IP,
	MATTER_EVENT_STA_LOST_IP,
	MATTER_EVENT_GOT_IP6,
	MATTER_EVENT_MAX,
};


/*user get current wifi configure struct*/
struct atbmwifi_configure {
	u8 ssid[32];
	u8 ssid_len;
	u8 bssid[6/*ETH_ALEN*/];
	u8 password_len;
	u8 password[64];
	u8 key_mgmt;
	u8 key_id;
	u16 auth_alg;
};

enum wifi_country{
	country_chinese =0,
	country_usa = 1,
	country_europe =2,
	country_japan =3,
	country_canada = 4,
	country_australia = 5,
	country_Israel =6,//G channel 3-9
	country_Mexico =7,//G channel 10-.11
	country_France = 8,//12~13
	country_xx = 9,//1-11
	country_xx_extend = 10,//1-13
	country_kr = 11,//1-13
	country_tw = 12,//1-11
	country_MAX =13,//G channel 1-.13
};


enum smartconfig_type{
		ATBM_SMARTCONF_CONFIGURE,		//atbm smartconfig get ssid&&pwd
		AIRKISS_CONFIGURE ,
		JOYLINK_CONFIGURE,		//jingdong smartconfig get ssid&&pwd
		EWLINK_CONFIGURE,
		ALIYUN_CONFIGURE,		//aliyun smartconfig get ssid&&pwd
		TUYA_CONFIGURE,
};

enum deepsleep_wakeup_mode{
	DEEP_SLEEP0, //CONFIG DEEP_SLEEP0 supoort wakeup
	DEEP_SLEEP1, //CONFIG DEEP_SLEEP1 supoort wakeup
	DEEP_SLEEP2, //CONFIG DEEP_SLEEP2 supoort wakeup
};

enum ap_work_mode{
	WORK_MODE_B,
	WORK_MODE_BG,
	WORK_MODE_BGN,
	WORK_MODE_BGNX,
	WORK_MODE_MAX,
};

struct smartconfig_config {
	enum smartconfig_type type;
	/*cnt : 1 ~ 10*/
	int magic_cnt;
	/*ms : 20ms ~ 200ms*/
	int magic_time;
	/*ms : 500ms ~ 10000ms*/
	int payload_time;
};

struct atbmwifi_stainfo{
	u8 macAddr[6];
};

typedef struct GainTempDcxoDelta{
	int deltaGainValid;
	int deltaGain[3];
	int deltaGain5gValid;
	int deltaGai5g[10];
	int deltaDcxoValid;
	int delta_dcxo_value[15];
	int deltaTempValid;
	int delta_temp_value[15];
	int chksum;
}DeltaGainTempDcxo; 
/*
iwpriv [interface] start_tx chan,mode,rate,bw,chOff,ldpc,len
interface��wlan0 or p2p0 
channel: [1,14]
mode: 0:11b;1:11g:2:11n:3:11ax HE-SU;4:HE-ER_SU
rate:
	11b: [0,1,2,3] --> [1M, 2M, 5.5M, 11M]
	11g: [0,1,2,3,4,5,6,7] --> [6M, 9M, 12M, 18M, 24M, 36M, 48M, 54M]
	11n: [0,1,2,3,4,5,6,7] --> [mcs0, ..... mcs7]
	11ax: [0,11] --> [mcs0, mcs11]
	tips:HE-ER_SU only supported mcs0~mcs2
bw: 0:20M;1:40M;
chOff: 0:zero;
ldpc:0:BBC;1:LDPC
	tips:HE 20M mcs10/mcs11,40M mcs0-mcs11 ldpc must be 1
len      ��packet len
*/
struct atbmwifi_etf_tx_cfg{
	u32 channel;
	u32 mode;
	u32 rate;
	u32 is40M;
	u32 ldpc;
	u32 dataLen;
};

typedef void (*gpio_deal_handler_p)(u32 channel_no);

typedef struct gpio_deal_interrupt{
	u8 gpio_id;
	u8 is_internal;
	u8 low_level;
	u8 int_mode; //refer to enum gpio_int_mode
	gpio_deal_handler_p handler;
}gpio_deal_int;

struct wsm_set_tx_rate_retry_policy_header {
	u8 numTxRatePolicies; // max_value 8
	u8 reserved[3];
} __packed;

struct wsm_set_tx_rate_retry_policy_policy {
	u8 policyIndex;
	u8 shortRetryCount; // lmac auto config, no need to set
	u8 longRetryCount; // lmac auto config, no need to set
	u8 policyFlags; // lmac auto config, no need to set
	u8 rateRecoveryCount;
	u8 reserved[3];
	u32 rateCountIndices_B_1M:4,
		rateCountIndices_B_2M:4,
		rateCountIndices_B_5_5M:4,
		rateCountIndices_B_11M:4,
		rateCountIndices_PBCC_22M:4,
		rateCountIndices_PBCC_33M:4,
		rateCountIndices_A_6M:4,
		rateCountIndices_A_9M:4;
	u32 rateCountIndices_A_12M:4,
		rateCountIndices_A_18M:4,
		rateCountIndices_A_24M:4,
		rateCountIndices_A_36M:4,
		rateCountIndices_A_48M:4,
		rateCountIndices_A_54M:4,
		rateCountIndices_N_6_5M:4,
		rateCountIndices_N_13M:4;
	u32 rateCountIndices_N_19_5M:4,
		rateCountIndices_N_26M:4,
		rateCountIndices_N_39M:4,
		rateCountIndices_N_52M:4,
		rateCountIndices_N_58_5M:4,
		rateCountIndices_N_65M:4;
} __packed;

struct wsm_set_tx_rate_retry_policy {
	struct wsm_set_tx_rate_retry_policy_header hdr;
	struct wsm_set_tx_rate_retry_policy_policy tbl[8];
} __packed;

struct config_edca_params{
	u8 wmep_acm;	/* ACM parameter, UNUSED */
	u8 aifns;		/* AIFSN parameters */
	u8 cwMin;		/* cwmin in exponential form */
	u8 cwMax;		/* cwmax in exponential form */
	u16 txOpLimit;	/* txopLimit */
	u8 wmep_noackPolicy;	/* No-Ack Policy: 0=ack, 1=no-ack, UNUSED */
	u8 uapsdEnable;	/* UAPSD supoort, UNUSED */
};

struct atbmwifi_smart_scan_cfg{
	u32 min_scan_time_per_ch; //min stay time in per channel, unit ms
	u32 max_scan_time_per_ch; //max stay time in per channel, unit ms
	u8 *ch_set;               //channel_set
	u8 ch_num;                //channel num
	u8 scan_wait_itvl;        //send probe request interval, <50 unit ms; >=50 unit us
	u8 probe_req_num;         //max probe request num can send per channel
	bool positive_scan;       //positive or passive scan type. In passive mode, probe_req_num will be changed to 0
};

struct atbmwifi_txrx_stat{
	u32 RxCount;//Not include FcsErr and PlcpErr
	u32 RxFcsErrCount;
	u32 RxPlcpErrCount;
	u32 RxDecryptErrCount;
	u32 TxCount;
	u32 TxErrCount;
    u32 TxRtryCount;
    u32 TxBytesCount;
    u32 RxBytesCount;
};

#ifndef lmac_H
struct  eeprom_headr{
	u8	 specific;
	u8   version;
	u8   dcxo_trim;
	u8   delta_gain1; 
	u8   delta_gain2;
	u8   delta_gain3;
	u8   Tj_room;
	u8  topref_ctrl_bias_res_trim;
	u8  PowerSupplySel;
	u8  mac[6];
	u8  delta_gain_5g[10];
	s8  pdetK1;
	s8  pdetK2;
	s8  pdetK3;
	u8  delta_gain_bt[3];//BT
	u8  LDO1;
	u8	LDO2;
};
#endif

typedef struct IP_HEADER_S
{
    uint16 Hdr_length:4;  //B7:4
    uint16 Version:4;     // B3:0
    uint16 Dscp:8;        //B15:8
    uint16 Length;

    uint16 Id;
    uint16 FlagsandFrags;

    uint8  Ttl;
    uint8  Protocol;
    uint16 Header_cksum;

    uint8 Source_adr[4];

    uint8 Dest_adr[4];
}IP_HDR;

typedef struct TCP_HEADER_S {
    uint16 Source_port;
    uint16 Dest_port;
    uint32 seqno;
    uint32 ackno;
    uint16 _hdrlen_rsvd_flags;
    uint16 wnd;
    uint16 chksum;
    uint16 urgp;
}TCP_HDR;

typedef struct UDP_HEADER_S
{
    uint16 Source_port;
    uint16 Dest_port;
    uint16 Length;
    uint16 Chksum;
}UDP_HDR;

struct atbmwifi_tx_mac_statistics{
	u32 throughput;
	u32 tx_success;
	u32 tx_fail;
};

typedef struct {
    char mdata_en : 1;  /* get multi-cast data frame flag.*/
    char udata_en : 1;  /* get single-cast data frame flag.*/
    char mmngt_en : 1;  /* get multi-cast mgmt frame flag.*/
    char umngt_en : 1;  /* get single-cast mgmt frame flag.*/
    char custom_en : 1; /* get beacon/probe response flag. */
    char resvd    : 3;  /* reserved bits.*/
} atbm_wifi_promis_ptype_filter;

typedef  void (*atbm_wifi_promis_cb)(void *buf, s32 len, s8 rssi);

/****************************************************************************
* Function:   	atbm_wifi_startap
*
* Purpose:   	This function is used to start ap
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
void atbm_wifi_startap(void);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_startap_call_task(void);
/****************************************************************************
* Function:   	atbm_wifi_stopap
*
* Purpose:   	This function is used to stop ap
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
void atbm_wifi_stopap(void);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_stopap_call_task(void);
/****************************************************************************
* Function:   	atbm_wifi_change_wifimode
*
* Purpose:   	This function is used to change wifi mode 
*
* Parameters: ap 1,sta 0 apsta 2
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_change_wifimode(int mode);
/****************************************************************************
* Function:   	atbm_wifi_start_dhcp_server
*
* Purpose:   	This function is used to start dhcp server for ap mode
*
* Parameters: none
*
* Returns:	Returns 0 if succeed, otherwise a negative error code.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_start_dhcp_server(void);
/****************************************************************************
* Function:   	atbm_wifi_stop_dhcp_server
*
* Purpose:   	This function is used to stop dhcp server for ap mode
*
* Parameters: none
*
* Returns:	Returns 0 if succeed, otherwise a negative error code.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_stop_dhcp_server(void);
/****************************************************************************
* Function: 	atbm_wifi_get_sta_num
*
* Purpose:	This function is used to get connected station num of ap
*
* Parameters: none
*
* Returns:	station num
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_get_sta_num(void);
/****************************************************************************
* Function: 	atbm_wifi_get_config
*
* Purpose:	This function is used to get current configure
*
* Parameters: point to config buffer
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_config(struct atbmwifi_configure *config);
/****************************************************************************
* Function: 	atbm_wifi_get_crypto_type
*
* Purpose:	This function is used to get pairwise type
*
* Parameters: pairwise (no used)
*
* Returns:	crypto type (WLAN_CIPHER_SUITE_TKIP...)
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_crypto_type(int pairwise);
/****************************************************************************
* Function: 	atbm_wifi_get_bss
*
* Purpose:	This function is used to get current bss info
*
* Parameters: point to bss buffer
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_bss(struct cfg80211_bss *bss);
/****************************************************************************
* Function: 	atbm_wifi_set_config
*
* Purpose:	This function is used to set configure
*
* Parameters: essid, essid_len,key,key_len,key_mgmt,keyid
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_config(u8 *essid,int essid_len,u8 *key,int key_len,int key_mgmt,int keyid, u8 *bssid);
/****************************************************************************
* Function: 	atbm_wifi_clear_config
*
* Purpose:	This function is used to clear configure,
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
// NOTE: this func will call atbmwifi_update_rtc_wakeup(0), 
void atbm_wifi_clear_config(void);
/****************************************************************************
* Function: 	atbm_wifi_set_hidden_ssid
*
* Purpose:	This function is used to set if hidden ssid
*
* Parameters: hidden_ssid
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_hidden_ssid(u8 hidden_ssid);
/****************************************************************************
* Function: 	atbm_wifi_get_hidden_ssid
*
* Purpose:	This function is used to get if hidden ssid
*
* Parameters: none
*
* Returns:	return 1 if hidden ssid set, otherwise return 0
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_get_hidden_ssid(void);
/****************************************************************************
* Function: 	atbm_wifi_get_iftype
*
* Purpose:	This function is used to get iftype
*
* Parameters: none
*
* Returns:	iftype, 0 STA, 1 AP
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_get_iftype(void);
/****************************************************************************
* Function: 	atbm_wifi_is_iftype_ap
*
* Purpose:	This function is used to judge whether it is ap
*
* Parameters: none
*
* Returns:	return 1 if it is ap, return 0 if it is not ap.
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_is_iftype_ap(void);
/****************************************************************************
* Function: 	atbm_wifi_is_iftype_station
*
* Purpose:	This function is used to judge whether it is station
*
* Parameters: none
*
* Returns:	return 1 if it is station, return 0 if it is not station.
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_is_iftype_station(void);
/****************************************************************************
* Function: 	atbm_wifi_is_iftype_p2p_client
*
* Purpose:	This function is used to judge whether it is p2p_client
*
* Parameters: none
*
* Returns:	return 1 if it is p2p_client, return 0 if it is not p2p_client.
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_is_iftype_p2p_client(void);
/****************************************************************************
* Function: 	atbm_wifi_get_mac_addr
*
* Purpose:	This function is used to get mac address
*
* Parameters: array  of  mac address
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but must check wifi in enable
void atbm_wifi_get_mac_addr(u8 *mac_addr);
/****************************************************************************
* Function: 	atbm_wifi_is_enabled
*
* Purpose:	This function is used to judge whether atbm wifi is enabled
*
* Parameters: none
*
* Returns:	return 1 if it is enabled, return 0 if it is not enabled
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_is_enabled(void);
/****************************************************************************
* Function: 	atbm_wifi_connect_ap
*
* Purpose:	This function is used to start connect to ap using user's configure
*
* Parameters: none
*
* Returns:	return 0 if success, other if failed
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_connect_ap(void);
/****************************************************************************
* Function: 	atbm_wifi_connect_ap_fast
*
* Purpose:	This function is used to start fast connect to ap using user's configure
*
* Parameters: channel
*
* Returns:	return 0 if success, other if failed
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_connect_ap_fast(int channel);
/****************************************************************************
* Function: 	atbm_wifi_connect_ap_autoMgmt
*
* Purpose:	This function is used to start auto mgmt connect to ap using user's configure
*
* Parameters: none
*
* Returns:	return 0 if success, other if failed
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_connect_ap_autoMgmt(void);
/****************************************************************************
* Function: 	atbm_wifi_is_connect_ok
*
* Purpose:	This function is used to judge whether station is connect ok
*
* Parameters: none
*
* Returns:	return 1 if connect ok, return 0 if not connected
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_is_connect_ok(void);
/****************************************************************************
* Function: 	atbm_wifi_is_auto_connect
*
* Purpose:	This function is used to judge whether station is auto connect when link lost
*
* Parameters: none
*
* Returns:	return 1 if enable auto connect, return 0 if disable auto connect
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_is_auto_connect(void);
/****************************************************************************
* Function: 	atbm_wifi_get_connected_ssid
*
* Purpose:	This function is used to get station connected ssid of ap
*
* Parameters: point to ssid buffer, length >=32
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_connected_ssid(u8 *ssid, int *ssid_len);
/****************************************************************************
* Function: 	atbm_wifi_get_connected_destAddr
*
* Purpose:	This function is used to get station connected address of destination
*
* Parameters: point to destMacAddr buffer, length = 6
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_connected_destAddr(u8 *destMacAddr);
/****************************************************************************
* Function: 	atbm_wifi_get_channel
*
* Purpose:	This function is used to get station connected channel
*
* Parameters: none
*
* Returns:	return channel num
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_get_channel(void);
/****************************************************************************
* Function: 	atbm_wifi_get_country
*
* Purpose:	This function is used to get country id
*
* Parameters: none
*
* Returns:	country id
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_country();
/****************************************************************************
* Function: 	atbm_wifi_get_connected_bgnmode
*
* Purpose:	This function is used to get connected bgn mode
*
* Parameters: none
*
* Returns:	bgn mode
*           11b BIT(0)
*           11g BIT(1)
*           11N BIT(2)
****************************************************************************/
// NOTE: this func can be called by any task
u8 atbm_wifi_get_connected_bgnmode();
/****************************************************************************
* Function: 	atbm_change_country_str2id
*
* Purpose:	This function is used to trans country str to id
*
* Parameters: country str
*             "CN",
*             "US",
*             "EU",
*             "JP",
*             "CA",
*             "AU",
*             "IL",
*             "MX",
*             "FR",
*             "XX",
*
* Returns:	country id

****************************************************************************/
// NOTE: this func can be called by any task
int atbm_change_country_str2id(const char *str);
/****************************************************************************
* Function: 	atbm_wifi_disconnect
*
* Purpose:	This function is used to disconnect
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
void atbm_wifi_disconnect(void);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_disconnect_call_task(void);
/****************************************************************************
* Function: 	atbm_wifi_scan
*
* Purpose:	This function is used to start scan
*
* Parameters: none
*
* Returns:	Returns 0 if succeed, other if failed
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_scan(void);

/****************************************************************************
* Function: 	atbm_wifi_scan_fast_cfg_send
*
* Purpose:	This function is used to start scan for fast cfg send to other sta
*
* Parameters: ssid: probe req directed ssid
			  ie: probe req user element
*
* Returns:	Returns 0 if succeed, other if failed
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_scan_fast_cfg_send(u8 *ssid, u8 ssid_len, void *ie, int ie_len);
int atbm_wifi_scan_fast_cfg_free(void);

/****************************************************************************
* Function: 	atbm_wifi_scan
*
* Purpose:	This function is used to set scan configure
*
* Parameters: ssid,ssidlen,channel,minChannelTime,maxChannelTime
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_scan_config(u8 *ssid, u32 ssidlen, int channel, u32 minChannelTime, u32 maxChannelTime);
/****************************************************************************
* Function: 	atbm_wifi_scan_is_done
*
* Purpose:	This function is used to get  scan is done
*
* Parameters: none
*
* Returns:	if scan done return scan num, else -1
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_scan_is_done(void);
/****************************************************************************
* Function: 	atbmwifi_scan_printf
*
* Purpose:	This function is used to printf  "scan AP info" on uart
*
SSID: JI
        channel 1  rssi -43
        ht[1] wpa[0] rsn[0] enc[1]
SSID: NV
        channel 1  rssi -49
        ht[1] wpa[0] rsn[0] enc[1]
        .......
* Parameters: enable: 1 printf, 0 not printf
*
* Returns:	if success 0,else -1
****************************************************************************/
// NOTE: this func can be called by any task
int atbmwifi_scan_printf(bool enable);
/****************************************************************************
* Function: 	atbm_wifi_get_scan_result
*
* Purpose:	This function is used to get scan result
*
* Parameters: none
*
* Returns:	point to scan buffer
****************************************************************************/
// NOTE: this func can be called by any task
struct atbmwifi_scan_result * atbm_wifi_scan_get_result();
/****************************************************************************
* Function: 	atbm_wifi_process_scan_result
*
* Purpose:	This function is used to process scan result and free result buffer
*
* Parameters: callback function for processing scan result
*
* Returns:	return -1 if buffer null , otherwise return 0
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_process_scan_result(atbm_wifi_scanRet_cb_t proc_scanRet_cb);
/****************************************************************************
* Function: 	atbm_wifi_get_netdev
*
* Purpose:	This function is used to get net device struct
*
* Parameters: none
*
* Returns:	pointer to net_device
****************************************************************************/
// NOTE: this func can be called by any task
struct net_device *atbm_wifi_get_netdev(void);
/****************************************************************************
* Function:   	atbm_wifi_register_event_handler
*
* Purpose:   	This function is used to register event handler
*
* Parameters: Event_ID and Event_ID callback funtion
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_register_event_handler(enum WIFI_EVENT_ID event, ATBM_WIFI_EVENT_HANDLER EventHandler);
/****************************************************************************
* Function:   	atbm_wifi_wait_connect
*
* Purpose:   	This function is used to wait sta connect to ap
*
* Parameters: none
*
* Returns:	Returns TRUE if succeed, FALSE if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task or LMAC task
int atbm_wifi_wait_connect(void);
/****************************************************************************
* Function:   	atbm_wifi_wait_get_ipaddr_ok
*
* Purpose:   	This function is used to wait sta get dhcp ipaddr from ap
*
* Parameters: none
*
* Returns:	Returns TRUE if succeed, FALSE if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task or LMAC task
int atbm_wifi_wait_get_ipaddr_ok(void);
/****************************************************************************
* Function:   	atbm_wifi_set_mac_addr
*
* Purpose:   	This function is used to set mac addr
*
* Parameters: point to mac address
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_set_mac_addr(u8 *mac);
/****************************************************************************
* Function:   	atbm_wifi_start_station
*
* Purpose:   	This function is used to start station
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
void atbm_wifi_start_station(void);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_start_station_call_task(void);
/****************************************************************************
* Function:   	atbm_wifi_stop_station
*
* Purpose:   	This function is used to stop station
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
void atbm_wifi_stop_station(void);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_stop_station_call_task(void);
/****************************************************************************
* Function:   	atbm_wifi_set_country_code
*
* Purpose:   	This function is used to set country code
*
* Parameters: country code
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_country_code(int country);
/****************************************************************************
* Function:   	atbm_wifi_smart_config_start
*
* Purpose:   	This function is used to start smart configure
*
* Parameters: type
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_smart_config_start(enum smartconfig_type type);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_smartconfig_start_call_task(struct smartconfig_config * st_cfg);
/****************************************************************************
* Function:   	atbm_wifi_smart_config_stop
*
* Purpose:   	This function is used to stop smart configure
*
* Parameters: none
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_smart_config_stop(void);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_smartconfig_stop_call_task(void);
/****************************************************************************
* Function:   	atbm_wifi_is_smartconfig_enable
*
* Purpose:   	This function is used to judge whether smartconfig is enable
*
* Parameters: none
*
* Returns:	return 0 not enable ,else enable
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_is_smartconfig_enable();
/****************************************************************************
* Function:   	atbmwifi_monitor_filtermgmt
*
* Purpose:   	This function is used to set smartconfig filter mgmt
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbmwifi_monitor_filtermgmt();
/****************************************************************************
* Function:   	atbmwifi_monitor_filterdata
*
* Purpose:   	This function is used to set smartconfig filter data
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbmwifi_monitor_filterdata();
/****************************************************************************
* Function:   	atbm_rx_sniffer_register
*
* Purpose:   	This function is used to register atbm_wifi_smart_config_rx callback function
*               this is used in smartconfig
*
* Parameters: none
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/

typedef  void (*SNIFFER_CB)(u8 *buf, u16 len);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
// SNIFFER_CB cb is running in WIFI HMAC task
void atbm_rx_sniffer_register(SNIFFER_CB cb);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_rx_mgmt_register(SNIFFER_CB cb);

#if defined(CONFIG_ALI_OS) || defined(CONFIG_TUYA_YUN)
// NOTE: this func just can be called by WIFI LMAC task,user can not used this function
void atbm_wifi_mgmt_rx(u8 *buff, u16 len, char rssi);
#endif

/****************************************************************************
* Function: 	atbm_wifi_get_sta_info
*
* Purpose:	This function is used to get station info in ap mode
*
* Parameters: info, is a point to array for station infomation; count, array len
*
* Returns:	return real count of station infomation
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_sta_info(struct atbmwifi_stainfo *info, int count);
/****************************************************************************
* Function: 	atbm_wifi_get_sta_link_id
*
* Purpose:	This function is used to get station linkid in ap mode
*
* Parameters: sta_mac, is mac address of STA
*
* Returns:	return linkid of station, -1 if STA not connected
****************************************************************************/
FLASH_FUNC int atbm_wifi_get_sta_link_id(char* sta_mac);
/****************************************************************************
* Function: 	atbm_wifi_set_channel
*
* Purpose:	This function is used to set ap channel
*
* Parameters: channel number
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_set_channel(u8 channel);
/****************************************************************************
* Function: 	atbm_wifi_change_mode
*
* Purpose:	This function is used to change wifi mode to new set
*
* Parameters: mode (0 sta, 1 ap)
*
* Returns:	return 0 if success, return -1 mode no need change, return 2 mode err.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task,will wait cmd done
int atbm_wifi_change_mode(u8 mode);
/****************************************************************************
* Function:   	atbm_wifi_set_ps_mode
*
* Purpose:   	This function is used to enable or stop  wifi sta power save mode 
*
* Parameters: enable 
*
* Returns:	return 0 if success, others if failed.
****************************************************************************/
/****************************************************************************
int atbm_wifi_set_ps_mode(u8 enable)
{
	if(xTaskGetCurrentTaskHandle() == hmac_bh.th.task) {
		sta_set_ps_mode(g_vmac,enable,ATBM_FAST_SLEEP_TIME);
	}
	else if((xTaskGetCurrentTaskHandle() == lmac_bh.th.task)){
		atbm_wifi_cmd_call_task_noack(AT_CMD_SET_PS_MODE, (u32)enable, 0);	
	}
	else {
		atbm_wifi_cmd_call_task(AT_CMD_SET_PS_MODE, (u32)enable, 0);
	}
	return 0;
}
****************************************************************************/
// NOTE: this func can be called by any task ,in lmac task will not wait cmd done ,other task will wait cmd done 
int atbm_wifi_set_ps_mode(u8 enable);
// NOTE: this func can be called by any task ,but not WIFI HMAC task,will wait cmd done
int atbm_wifi_set_ps_mode_call_task(u8 enable);
// NOTE: this func can be called by any task ,will not wait cmd done
int atbm_wifi_set_ps_mode_call_async(u8 enable);

/****************************************************************************
* Function:   	atbm_wifi_clear_ps_host_WUP_event
*
* Purpose:   	This function is clear host wakeup event
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_clear_ps_host_WUP_event();
/****************************************************************************
* Function:   	atbm_wifi_set_ps_host_WUP_event
*
* Purpose:   	This function is set host wakeup event
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_ps_host_WUP_event();
/****************************************************************************
* Function:   	atbm_wifi_use_efuse_mac
*
* Purpose:   	This function is used to set mac addr from efuse
*
* Parameters: none
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_use_efuse_mac();
/****************************************************************************
* Function:   	atbmwifi_monitor_enable
*
* Purpose:   	This function is used to  enable monitor mode,
			this is just used for smartconfig,not all data will rxhandle, just  rxhandle A1/A3  multicase data frame
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbmwifi_monitor_enable();
/****************************************************************************
* Function:   	atbmwifi_monitor_disable
*
* Purpose:   	This function is used to  disable monitor mode,
			this is just used for smartconfig,not all data will rxhandle, just  rxhandle A1/A3  multicase data frame
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbmwifi_monitor_disable();
/****************************************************************************
* Function:   	atbmwifi_monitor_channel
*
* Purpose:   	This function is used to set monior channel
*
* Parameters: channel id
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbmwifi_monitor_channel(uint8 channel);
/****************************************************************************
* Function:   	atbmwifi_fast_cfg_channel
*
* Purpose:   	This function is used to set fast cfg channel
*
* Parameters: channel id
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbmwifi_fast_cfg_channel(uint8 channelnum);
int atbmwifi_fast_cfg_disable(void);

/****************************************************************************
* Function:   	atbm_wifi_tx_data_force
*
* Purpose:   	This function is used to send one user defined frame
*
* Parameters: data/len
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
void atbm_wifi_tx_data_force(u8 *data, u16 len);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_tx_data_force_call_task(u8 *data, u16 len);
/****************************************************************************
* Function:   	atbm_wifi_get_ip_info
*
* Purpose:   	This function is used to get ip addr info
*
* Parameters: ipaddr,netmask,gw
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_ip_info(u32* ipaddr,u32 * netmask,u32 * gw);
/****************************************************************************
* Function:   	atbm_wifi_set_ipaddr
*
* Purpose:   	This function is used to set ip addr info
*
* Parameters: ipaddr,netmask,gw
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
void atbm_wifi_set_ipaddr(u32 ipaddr,u32 netmask,u32 gw);
/****************************************************************************
* Function:   	atbm_wifi_get_rssi
*
* Purpose:   	This function is used to get rssi
*
* Parameters: none
*
* Returns:	rssi
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_rssi();
/****************************************************************************
* Function:   	atbm_wifi_not_connect_ap_auto
*
* Purpose:   	This function is used to set connect not auto mgmt in wifi param
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_not_connect_ap_auto();
/****************************************************************************
* Function:   	atbm_wifi_connect_ap_auto
*
* Purpose:   	This function is used to set connect auto mgmt in wifi param
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_connect_ap_auto();
/****************************************************************************
* Function:   	atbm_wifi_is_get_ipaddr_ok
*
* Purpose:   	This function is used to judge whether get ip is ok
*
* Parameters: none
*
* Returns:	return 1 if get ip, else return 0
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_is_get_ipaddr_ok();
/****************************************************************************
* Function:   	atbmwifi_start
*
* Purpose:   	This function is used to start wifi 
*
* Parameters: mode (0 sta, 1 ap)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
int atbmwifi_start(u8 mode);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbmwifi_start_call_task(u8 mode);
/****************************************************************************
* Function:   	atbmwifi_stop
*
* Purpose:   	This function is used to stop wifi 
*
* Parameters: none
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
int atbmwifi_stop();
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbmwifi_stop_call_task(void);
/****************************************************************************
* Function:   	atbmwifi_setup_mac_call_task
*
* Purpose:   	This function is used to set mac 
*
* Parameters: none
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbmwifi_setup_mac_call_task(void);
/****************************************************************************
* Function:   	 atbm_wifi_etf_xx_xx
*
* Purpose:   	This function is used to start wifi RF test function
*
* Parameters: 
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_etf_tx_start_call_task(struct atbmwifi_etf_tx_cfg *etf_tx_cfg);
int atbm_wifi_etf_tx_stop_call_task(void);
int atbm_wifi_etf_rx_start_call_task(int channel ,int is_40M);
int atbm_wifi_etf_rx_stop_call_task(void);
int atbm_wifi_etf_tx_single_tone_call_task(int channel);
/****************************************************************************
* Function:   	 atbm_wifi_is_etf_enable
*
* Purpose:   	This function is used to get whether in RF test
*
* Parameters: 
*
* Returns:	Returns 1 if starting RX or TX test, otherwise return 0
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_is_etf_enable();
/****************************************************************************
* Function:   	 atbm_wifi_set_BcnListenIntvl
*
* Purpose:   	This function is used to set beacon listen interval
*
* Parameters: beacon_listen_intvl (unit:100MS)
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_BcnListenIntvl(u8 beacon_listen_intvl);
/****************************************************************************
* Function:   	 atbm_wifi_get_skb_rssi
*
* Purpose:   	This function is used to get rssi from frame skb
*
* Parameters: skb
*
* Returns:	rssi
****************************************************************************/
// NOTE: this func can be called by any task
s8 atbm_wifi_get_skb_rssi(void *skb);
/****************************************************************************
* Function:   	 atbm_wifi_set_deauth
*
* Purpose:   	This function is used to set whether need deauth when link loss
*
* Parameters: need_deauth
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_deauth(u32 need_deauth);
/****************************************************************************
* Function:   	 atbmwifi_is_etf_testmode
*
* Purpose:   	This function is used to judge whether in etf test mode
*
* Parameters: none
*
* Returns:	return 1 if testmode, else return 0
****************************************************************************/
// NOTE: this func can be called by any task
extern int atbmwifi_is_etf_testmode();

#if 1//CONFIG_APSTA_NAPT
/****************************************************************************
* Function:   	 CONFIG_APSTA_NAPT 
*
* Purpose:   	This function is used in wifi STA+AP mode
*
* Parameters: 
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_ap_config(u8 *essid,int essid_len,u8 *key,int key_len,int key_mgmt,int keyid, u8 *bssid);
// NOTE: this func can be called by any task
void atbm_wifi_get_ap_config(struct atbmwifi_configure *config);
// NOTE: this func can be called by any task
void atbm_wifi_get_ap_mac_addr(u8 *mac_addr);
// NOTE: this func can be called by any task
u8 atbm_wifi_ap_is_enabled(void);
// NOTE: this func can be called by any task
struct net_device *atbm_wifi_get_ap_netdev(void);
// NOTE: this func can be called by any task
u8 atbm_wifi_is_connect_ok_vif(int if_id);
// NOTE: this func can be called by any task
u8 atbm_wifi_is_iftype_station_vif(int if_id);
#endif //CONFIG_APSTA_NAPT
u8 atbm_wifi_is_iftype_ap_and_sta(void);
u8 atbm_wifi_is_iftype_only_sta(void);
u8 atbm_wifi_is_iftype_only_ap(void);

/****************************************************************************
* Function: 	atbm_wifi_scan_for_user
*
* Purpose:	This function is used to start scan confiured by user
*
* Parameters: scan_cfg
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
int atbm_wifi_scan_for_user(struct atbmwifi_smart_scan_cfg *scan_cfg);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_scan_for_user_call_back(struct atbmwifi_smart_scan_cfg *scan_cfg);
/****************************************************************************
* Function:   	 atbm_wifi_start_tcp_heart_packet 
*
* Purpose:   	This function is used to start tcp heart keepalive
*
* Parameters: text,period,server,port
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_start_tcp_heart_packet(u8 *text, u32 period, char *server, u16 port);
/****************************************************************************
* Function:   	 atbm_wifi_stop_tcp_heart_packet 
*
* Purpose:   	This function is used to stop tcp heart keepalive
*
* Parameters:
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_stop_tcp_heart_packet();
/****************************************************************************
* Function:   	 atbm_wifi_wkup_io_set_register 
*
* Purpose:   	This function is used to register gpio wakeup and irq
*
* Parameters: gpio_int,set_cnt
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_wkup_io_set_register(gpio_deal_int *gpio_int, u8 set_cnt);
/****************************************************************************
* Function:   	 atbm_wifi_wkup_io_set_unregister 
*
* Purpose:   	This function is used to unregister gpio wakeup and irq
*
* Parameters: gpio_int,set_cnt
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_wkup_io_set_unregister(gpio_deal_int *gpio_int, u8 set_cnt);
/****************************************************************************
* Function:   	 atbm_wifi_wkup_io_set_unregister 
*
* Purpose:   	This function is used to set tx retry rate policy
*
* Parameters: policy
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
int atbm_wifi_set_tx_rate_retry_policy(struct wsm_set_tx_rate_retry_policy *policy);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_set_tx_rate_retry_policy_call_back(struct wsm_set_tx_rate_retry_policy *policy);
/****************************************************************************
* Function:   	 atbm_wifi_set_tx_life_time 
*
* Purpose:   	This function is used to set tx life time
*
* Parameters: life_time (unit:US)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_tx_life_time(unsigned int life_time);
/****************************************************************************
* Function:   	 atbm_wifi_set_wmm_param 
*
* Purpose:   	This function is used to set set wmm qos edca txop
*
* Parameters: edca_params
*             edca_params[0] --> BE  Best Effort
*             edca_params[1] --> BK  Background
*             edca_params[2] --> VI  Video
*             edca_params[3] --> VO  Voice
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func just can be called by WIFI HMAC task
int atbm_wifi_set_wmm_param(struct config_edca_params *edca_params);
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_set_wmm_param_call_back(struct config_edca_params *edca_params);
/****************************************************************************
* Function:   	 atbm_wifi_set_ap_keepalive_itvl 
*
* Purpose:   	This function is used to set ap keepalive interval
*
* Parameters: itvl (unit:S)
*             default 70S
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task before wifi is associated
// NOTE: this func can be called by any task ,but not WIFI LMAC task after wifi is associated
void atbm_wifi_set_ap_keepalive_itvl(unsigned int itvl);
/****************************************************************************
* Function: 	 atbm_wifi_set_ap_keepalive_itvl_call_back 
*
* Purpose:		This function is used to set ap keepalive interval
*
* Parameters: itvl (unit:S)
*             default 70S
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_set_ap_keepalive_itvl_call_back(unsigned int itvl);
/****************************************************************************
* Function:   	 atbm_wifi_set_null_data_retry 
*
* Purpose:   	This function is used to set null data retry control
*
* Parameters: max_tx_life_time (unit:US),max_tx_retry_count,force_depend_parameter
*             default: life_time:1000000us	retry_cnt:20
*             life_time should big than 30us
*             if force_depend_parameter isnot 0, nulldata retry will be stopped 
*             when life time is over or retry count is up to max set.
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_null_data_retry(u32 max_tx_life_time, u32 max_tx_retry_count, bool force_depend_parameter);
/****************************************************************************
* Function:   	 atbm_wifi_set_spec_rate_txpower_mode 
*
* Purpose:   	This function is used to set txpower delta for specified rate_set
*
* Parameters: rate_idx (rate_set index),rate_txpower_mode(rate txpower delta,unit:db)
*             0 --1/2M
*             1 --5.5/11M
*             2 --6/6.5M(MCS0)
*             3 --9M
*             4 --12/13M(MCS1)
*             5 --18/19.5M(MCS2)
*             6 --24/26M(MCS3)
*             7 --36/39M(MCS4)
*             8 --48/52M(MCS5)
*             9 --54/58.5M(MCS6)
*             10--65M(MCS7)
*             rate_txpower_mode set -16:16 ----> -8db:8db
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_spec_rate_txpower_mode(u32 rate_idx, s32 rate_txpower_mode);
/****************************************************************************
* Function:   	 atbm_wifi_change_beacon_recv_timeout 
*
* Purpose:   	This function is used to set dtim beacon receive timeout margin
*
* Parameters: tmo_us (unit:US)
*             default 20000US
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_change_beacon_recv_timeout(u32 tmo_us);
/****************************************************************************
* Function:   	 atbm_wifi_set_max_beacon_lost 
*
* Purpose:   	This function is used to set max beacon lost count and timeout when link loss
*
* Parameters: cnt,timeout (unit:US)
*             default cnt 80 timeout 0
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task before wifi is associated
// NOTE: this func can be called by any task ,but not WIFI LMAC task after wifi is associated
int atbm_wifi_set_max_beacon_lost(u8 cnt, u32 timeout);
/****************************************************************************
* Function:   	 atbm_wifi_set_nulldata_send_in_bcn_lost 
*
* Purpose:   	This function is used to set nulldata send for beacon lost when link isnot loss.
*
* Parameters: lost_cnt,nulldata_itvl (unit:US)
*             default not set
*             when beacon lost big than lost_cnt, start send null data
*             nulldata_itvl should be not smaller than 200000us
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_nulldata_send_in_bcn_lost(u32 lost_cnt, u32 nulldata_itvl);
/****************************************************************************
* Function:   	 atbm_wifi_set_customer_probe_request_ie 
*
* Purpose:   	This function is used to add customer ie info into probe request frame.
*
* Parameters: ie,ie_len
*             format: ie_id[1byte] + data_length[1byte] + data
*             clear with ie = NULL && ie_len = 0
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_customer_probe_request_ie(u8 *ie, u32 ie_len);
/****************************************************************************
* Function:   	 atbm_wifi_set_customer_assoc_request_ie 
*
* Purpose:   	This function is used to add customer ie info into assoc request frame.
*
* Parameters: ie,ie_len
*             format: ie_id[1byte] + data_length[1byte] + data
*             clear with ie = NULL && ie_len = 0
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_customer_assoc_request_ie(u8 *ie, u32 ie_len);
/****************************************************************************
* Function:   	 atbm_wifi_goto_long_sleep 
*
* Purpose:   	This function is used to start long sleep.
*
* Parameters: u32miniSleepTime (unit:MS)
*             no more than 46 hours
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task and LMAC task
void atbm_wifi_goto_long_sleep(uint32 u32miniSleepTime);
/****************************************************************************
* Function:   	 atbm_wifi_get_efuse 
*
* Purpose:   	This function is used to get efuse info.
*
* Parameters: header
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_efuse(struct eeprom_headr *header);
/****************************************************************************
* Function:   	 atbm_wifi_set_ap_keepalive_enable 
*
* Purpose:   	This function is used to enable or disable ap keepalive.
*
* Parameters: enable
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_ap_keepalive_enable(bool enable);
/****************************************************************************
* Function:   	 atbm_wifi_set_decfail_auto_deauth
*
* Purpose:   	This function is used to enable or disable auto deauth
*               when decrypt fail count reaches threshold(5).
*
* Parameters: enable
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_decfail_auto_deauth(bool enable);
/****************************************************************************
* Function:   	 atbm_wifi_get_decfail_auto_deauth
*
* Purpose:   	This function is used to get auto deauth switch status
*               when decrypt fail count reaches threshold(5).
*
* Parameters: none
*
* Returns:	true-enable false-disable
****************************************************************************/
// NOTE: this func can be called by any task
bool atbm_wifi_get_decfail_auto_deauth(void);
/****************************************************************************
* Function:   	 atbm_wifi_set_long_wait_beacon_lost_limit 
*
* Purpose:   	This function is used to change max beacon lost to start nosleep receiving beacon.
*
* Parameters: bcn_lost_cnt (limit 2~40)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_long_wait_beacon_lost_limit(u32 bcn_lost_cnt);
/****************************************************************************
* Function:   	 atbm_wifi_set_max_save_scanned_ap 
*
* Purpose:   	This function is used to change max save count for scanned ap.
*
* Parameters: max_count (default 40)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_max_save_scanned_ap(u32 max_count);
/****************************************************************************
* Function:   	 atbm_wifi_get_tx_rate 
*
* Purpose:   	This function is used to get current tx rate (not sdio transmit)
*
* Parameters: none
*
* Returns:	rate index
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_tx_rate();
/****************************************************************************
* Function: 	 atbm_wifi_set_rts_config 
*
* Purpose:		This function is used to set rts configure
*
* Parameters: duration,rts_threshold,user_set_enable
*			default:rts duration fixed 500 (duration >= 32), rts_threshold 3000
*			if (rts_threshold<2000) rts_duration valid, otherwise invalid
*			user_set_enable unused
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_rts_config(u32 duration, u32 rts_threshold, bool user_set_enable);
/****************************************************************************
* Function: 	 atbm_wifi_set_ampdu_config 
*
* Purpose:		This function is used to set 11n/he packet tx max ampdu data length(1538*packet_num)
*
* Parameters: ampdu_num, packet number
*			  default:8, range [1:8], recommend to use default value 8 or set ampdu_num >= 2.
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_ampdu_config(u32 ampdu_num);
/****************************************************************************
* Function: 	 atbm_wifi_set_txop_limit 
*
* Purpose:		This function is used to set txop_limit unit:us
*
* Parameters: limit_us, default iot 0, sdio 6000.
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_txop_limit(u32 limit_us);
/****************************************************************************
* Function: 	 atbm_wifi_rx_drop_config 
*
* Purpose:		This function is used to set rx drop packek
*                UDP RX running or MDNS packets too much will lead to memory reduced to serial exhaustion state
*                so set the threshold to drop rx packet from LMAC
*
*
*    parameters:  
*           u32 g_rx_multi_half_drop_th;  //half drop threshold unit byte 
*           u32 g_rx_multi_all_drop_th;   //all drop thresh, hmac set the thresh, unit byte       .
*           u32 rx_drop_en;               //enable or disable drop rx packet
* Returns:	none   	  
****************************************************************************/
void atbm_wifi_rx_drop_config(u32 drop_half_mem, u32 drop_all_mem, u32  drop_en);
/***********************************************************************
 *  Function:  atbm_wifi_tx_power_decrease(int rssi_level_thresh, u32 tx_power_decrease_fix_value, u32 tx_power_decrease_en) 
 *
 *  When signal be good and signal is strong based on RX RSSI checking. 
 *  will decrease TX power.  Parameters can be set by AT command.
 * 
 *   Parameters:    
 *          u32 rssi_level_thresh;       //when Rx RSSI power bigger than this level, start decrease TX power
 *                                       if tx_power_dec_mode_en == 1, rx rssi stronger than rx_rssi_level. each 5 db will decrease tx power 3db
 *                                       if tx_power_dec_mode_en == 2, decrease tx power as tx_decrease_fix_value set.
 *          u32 tx_decrease_fix_value;  //be valid only when tx_power_decrease_en == 2, all tx rates decrease fixed tx power unit in dB .
 *          u32 tx_power_dec_mode_en;   //enable or disable TX power decrease function;  0: disable;   1:enable;   2:use fixed value mode(tx_decrease_fix_value) 
 *    AT sample #1:  AT+TX_POWER_DEC -40   0  1     //when Rx RSSI power big than -40dbm, each 5 db more will decrease tx power 3db
 *    AT sample #2:  AT+TX_POWER_DEC -40   6  2     //decrease fixed 6db when Rx RSSI power big than -40dbm  
 ***********************************************************************/  
void atbm_wifi_tx_power_decrease(int rssi_level_thresh, u32 tx_power_decrease_fix_value, u32 tx_power_decrease_en);
/****************************************************************************
* Function: 	 atbm_wifi_bgn_mode 
*
* Purpose:		This function is used to disable wifi6 mode, take effect at next connecting
*
* Parameters: none
*
* Returns:	noe.
****************************************************************************/
void atbm_wifi_bgn_mode(void);


/****************************************************************************
* Function: 	 atbm_wifi_bgnax_mode 
*
* Purpose:		This function is used to enable wifi6 mode, take effect at next connecting
*
* Parameters: none
*
* Returns:	noe.
****************************************************************************/
void atbm_wifi_bgnax_mode(void);


/****************************************************************************
* Function: 	 atbm_wifi_get_cca_idle_ratio 
*
* Purpose:		This function is used to get cca idle ratio
*				��ɴ�������Ҫ�л�task
* Parameters: none
*
* Returns:	idle_ratio (0~1024, small->busy, big->idle)
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_cca_idle_ratio();
/****************************************************************************
* Function: 	 atbm_wifi_get_txrx_stat 
*
* Purpose:		This function is used to get txrx stat
*
* Parameters: stat
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_get_txrx_stat(struct atbmwifi_txrx_stat *stat);
/****************************************************************************
* Function: 	 atbm_wifi_enable_customer_wdt 
*
* Purpose:		This function is enable&disable customer soft wdt
*
* Parameters: enable
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_enable_customer_wdt(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_feed_customer_wdt 
*
* Purpose:		This function is used to feed customer soft wdt,
*				if enable customer wdt use atbm_wifi_enable_customer_wdt
*				must call atbm_wifi_feed_customer_wdt to feed wdt every[ < 60S time ]
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_feed_customer_wdt();
/****************************************************************************
* Function: 	 atbm_wifi_ignore_broadcast_tim_enable 
*
* Purpose:		This function is used to enable or disable ignore broadcast info in beacon tim
*
* Parameters: enable
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_ignore_broadcast_tim_enable(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_ignore_part_nodata_tim_enable 
*
* Purpose:		This function is used to enable or disable ignore part of no data unicast wake in beacon tim
*               if more than 5 dtim in 12s, and no unicast data from AP, ignore some of packet.
*				
* Parameters: default enabled, period recomand 12s, period = 12 [<= 100],  dtimNum set 5 [<=10]
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_ignore_part_nodata_tim_enable(bool enable, u8 period, u8 dtimNum);
/****************************************************************************
* Function: 	 atbm_wifi_update_reorder_timeout 
*
* Purpose:		This function is used to set ADDBA reorder timeout
*
* Parameters: timeout(default 100, unit ms)
*			set before ADDBA REQUEST
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_update_reorder_timeout(u16 timeout);
/****************************************************************************
* Function: 	 atbm_wifi_scan_probe_null_ssid_enable 
*
* Purpose:		This function is used to enable or disable null ssid probe
*
* Parameters: enable
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_scan_probe_null_ssid_enable(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_customer_private_event_to_sdio 
*
* Purpose:		This function is used to send customer private event info to host application layer
*
* Parameters: buffer, len(<=504)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_customer_private_event_to_sdio(u8 *buffer, u16 len);
/****************************************************************************
* Function: 	 atbm_wifi_use_lost_beacon_policy2 
*
* Purpose:		This function is used to enable or disable policy2 when beacon lost
*
* Parameters: enable
*				policy2: avoid receiving unicast packets slowly in sleep condition 
*				when beacon lost.
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_use_lost_beacon_policy2(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_use_lost_dtim_unicast_policy2 
*
* Purpose:		This function is used to enable or disable policy2(dtim with unicast)
                When dtim beacon have unicast info and the indicated unicast paket rx timeout,
                s_lost_bcn_switch_dtim_unicast = ture will reduce temporary DTIM interval , so reduce unicast packet RX time
* Parameters: enable
*				policy2: avoid receiving unicast packets slowly in sleep condition 
*				when beacon lost.
* Returns:	none
****************************************************************************/
void atbm_wifi_use_lost_dtim_unicast_policy2(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_get_disconn_reason_code 
*
* Purpose:		This function is used to get disconnect reason code
*
* Parameters: none
*				if disconnected by ap, reason code is deauth/disassoc mgmt reason code
*				if disconnected by internal process(such as bcn lost cnt up to max), reason code is 0xffff
* Returns:	disconn reason code
****************************************************************************/
// NOTE: this func can be called by any task
u16 atbm_wifi_get_disconn_reason_code(void);
/****************************************************************************
* Function:      atbm_wifi_get_disconn_timestamp_ms
*
* Purpose:       Return the HAL_TIME_MS() value captured at the last disconnect
*                event (AP deauth/disassoc frame received, or internal disconnect
*                such as beacon loss).  Returns 0 if no disconnect since boot.
*
* Parameters: none
*
* Returns:    u32 timestamp in milliseconds (HAL_TIME_MS units)
****************************************************************************/
// NOTE: this func can be called by any task
u32 atbm_wifi_get_disconn_timestamp_ms(void);
/****************************************************************************
* Function: 	 atbm_wifi_rate_control_max_rate_limit 
*
* Purpose:		This function is used to set max rate limit(ht & noht)
*
* Parameters: max_ht_rateidx(defalut:RATE_INDEX_N_52M) max_noht_rateidx(default:RATE_INDEX_A_48M)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_rate_control_max_rate_limit(u8 max_ht_rateidx, u8 max_noht_rateidx);
/****************************************************************************
* Function: 	 atbm_wifi_user_config_wait_unicast 
*
* Purpose:		This function is used to set unicast&moredata(TIM bitmap) recv timeout
*
* Parameters: enable
*			  first_data_tmo(TIM bitmap unicast buffered to receive)[5000,800000]us
*			  moredata0_tmo(recv unicast buffered and pkt moredata flag is 0, after tmo go sleep)[100,800000]us
*			  moredata1_tmo(recv unicast buffered and pkt moredata flag is 1, after tmo go sleep)[1000,800000]us
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_user_config_wait_unicast(bool enable, u32 first_data_tmo, u32 moredata0_tmo, u32 moredata1_tmo);
/****************************************************************************
* Function: 	 atbm_wifi_adapt_bcn_tsf_diff_offset 
*
* Purpose:		This function is used to set beacon tsf offset adapt policy
*
* Parameters: limit_bcn_cnt (after receiving [limit_bcn_cnt] beacons, adapt beacon tsf offset)[default:0x7f, 0xf~0x7f]
*			  limit_bcn_lost_cnt (when receiving beacon, 
*				if beacon lost count now isnt small than limit_bcn_lost_cnt, adapt beacon tsf offset)
*				[default:5, 3~long_wait_beacon_lost_cnt]
*				if long_wait_beacon_lost_cnt changed, limit_bcn_lost_cnt should be changed together.
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_adapt_bcn_tsf_diff_offset(u32 limit_bcn_cnt, u32 limit_bcn_lost_cnt);
/****************************************************************************
* Function: 	 atbm_wifi_encrypt_replaycnt_loop_backup_enable 
*
* Purpose:		This function is used to set replaycnt check policy
*
* Parameters: enable->true:  pn replaycnt check depend on: ampdu reorder timeout and replaycnt loopbackup
*			  enable->false: pn replaycnt check depend on: ampdu reorder timeout only
*
*				notes: called before connect ap
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_encrypt_replaycnt_loop_backup_enable(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_set_appwork_stack_size 
*
* Purpose:		This function is used to set appwork stack size
*
* Parameters: stack_size: app work task stack size, default(4*1024),(>=32)bytes
*
*				notes: called before app_work_init if need new set
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_appwork_stack_size(unsigned int stack_size);
/****************************************************************************
* Function: 	 atbm_wifi_probe_set_for_fast_config 
*
* Purpose:		This function is used to set probe params for fast config connection
*
* Parameters: fix_enable: if enable fixed channel
*			  ch_num: fixed channel num, 1~14
*			  req_num: max probe request count per channel
*			  stay_time: max holding time per channel, unit: ms
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_probe_set_for_fast_config(bool fix_enable, u8 ch_num, u32 req_num, u32 stay_time);
/****************************************************************************
* Function: 	 atbm_wifi_set_special_rate_for_customer 
*
* Purpose:		This function is used for customer setting special frame rate(nulldata&eapol)
*
* Parameters: null_data_rate: rate for nulldata
*			  eapol_rate: rate for eapol process
*
*				notes: reset normal rate by setting 0xFF.
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_special_rate_for_customer(int null_data_rate, int eapol_rate);
/****************************************************************************
* Function: 	 atbm_wifi_set_tx_rate_11n_only 
*
* Purpose:		This function is used to set 11n tx only (default close ampdu)
*
* Parameters: enable: if true, enable 11n tx rate only
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_tx_rate_11n_only(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_update_customer_wdt_timeout 
*
* Purpose:		This function is used to update customer wdt timeout
*
* Parameters: timeout: timeout value, >=2, unit:s
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_update_customer_wdt_timeout(int timeout);
/****************************************************************************
* Function: 	 atbm_wifi_enable_FEM 
*
* Purpose:		This function is used to enable FEM before lmac&hmac program start
*
* Parameters: none
*
*			notes:config lna&pa gpio refer to atbmwifi_fem_config function in user_main.c
* Returns:	none
****************************************************************************/
// NOTE: this func only can be called before creating lmac&hmac task, refer OS_TaskApp L113 --->WARNING
void atbm_wifi_enable_FEM(void);
/****************************************************************************
* Function: 	 atbm_wifi_set_ampdu_enable 
*
* Purpose:		This function is used to set 11n mode ampdu enable
*
* Parameters: enable: enable flag
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_ampdu_enable(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_reboot_callback_register 
*
* Purpose:		This function is used to register reboot-call hook
*
* Parameters: reboot_cb: reboot-call hook (call_addr: the function addr calling reboot)
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_reboot_callback_register(REBOOT_CALLBACK_HANDLER reboot_cb);
/****************************************************************************
* Function: 	 atbm_wifi_mac_statistics_enable 
*
* Purpose:		This function is used to enable or disable tx statistics
*
* Parameters: enable: enable flag
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_mac_statistics_enable(bool enable);
/****************************************************************************
* Function: 	 atbm_wifi_mac_statistics_clear 
*
* Purpose:		This function is used to clear tx statistics data
*
* Parameters: none
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_mac_statistics_clear(void);
/****************************************************************************
* Function: 	 atbm_wifi_mac_statistics_get 
*
* Purpose:		This function is used to get tx statistics data
*
* Parameters: statistics: pointer to tx statistics data, contain of throughput, tx suc cnt, tx fail cnt
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_mac_statistics_get(struct atbmwifi_tx_mac_statistics *statistics);
/****************************************************************************
* Function: 	 atbm_wifi_send_action_frame 
*
* Purpose:		This function is used to send action frame
*
* Parameters: action_details: action frame details info
*			  size: action_details size
*			  pPeerAddr: action destination mac addr
*			  category: action frame category
*			  rate_index: action frame send rate
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_send_action_frame(u8 *action_details, u32 size, u8 *pPeerAddr, u8 category, u8 rate_index);
/****************************************************************************
* Function: 	 atbm_wifi_set_ap_beacon_period 
*
* Purpose:		This function is used to set beacon period for ap mode
*
* Parameters: beacon_period: beacon period, unit:ms, default 100ms
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_ap_beacon_period(int beacon_period);
/****************************************************************************
* Function: 	 atbm_wifi_set_ap_awake_timeout_after_beacon 
*
* Purpose:		This function is used to set awake timeout after beacon send
*
* Parameters: awake_timeout: awake time after beacon send, unit:ms, default 10ms
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_ap_awake_timeout_after_beacon(u32 awake_timeout);
/****************************************************************************
* Function: 	 atbm_wifi_bandedge_power_control_enable 
*
* Purpose:		This function is used to set bandedge power control for test(ch1 & 14)
*
* Parameters: enable: enable flag
*			  fem_gain: fem power gain
*			  power_limit: max limited tx power
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_bandedge_power_control_enable(bool enable, u8 fem_gain, s8 power_limit);
/****************************************************************************
* Function: 	 atbm_wifi_set_ap_work_mode 
*
* Purpose:		This function is used to set ap work mode(set before start ap)
*
* Parameters: work_mode: ap work mode, b/bg/bgn/bgnax, refer to enum ap_work_mode
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_ap_work_mode(enum ap_work_mode work_mode);
/****************************************************************************
* Function: 	 atbm_wifi_set_auth_assoc_timeout 
*
* Purpose:		This function is used to set auth+assoc timeout
*
* Parameters: tmo (unit:s)
*
* Returns:	Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_auth_assoc_timeout(unsigned int tmo);
/****************************************************************************
* Function: 	atbm_wifi_get_connected_time
*
* Purpose:	This function is used to get time from connect ok
*
* Parameters: none
*
* Returns:	time(unit:s)
*           
****************************************************************************/
// NOTE: this func can be called by any task
u32 atbm_wifi_get_connected_time();
/****************************************************************************
* Function: 	atbm_wifi_get_connected_max_rate
*
* Purpose:	This function is used to get max rate and bw
*
* Parameters: none
*
* Returns:	max_rate :
B_1M           		0
B_2M           		1
B_5_5M         		2
B_11M          		3
PBCC_22M       		4     
PBCC_33M       		5     
A_6M           		6
A_9M           		7
A_12M          		8
A_18M          		9
A_24M          		10
A_36M          		11
A_48M          		12
A_54M          		13
N_6_5M         		14
N_13M          		15
N_19_5M        		16
N_26M          		17
N_39M          		18
N_52M          		19
N_58_5M        		20
N_65M          		21
N_MCS32_6M     		22
HE_MCSER0			23
HE_MCSER1			24
HE_MCSER2            25
HE_MCS0              26
HE_MCS1              27
HE_MCS2              28
HE_MCS3              29
HE_MCS4              30
HE_MCS5              31
HE_MCS6              32
HE_MCS7              33
HE_MCS8              34
HE_MCS9              35
HE_MCS10             36
HE_MCS11             37
* bw:	0:20M, 1:40M
*           
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_connected_max_rate(uint32 *max_rate, uint32 *bw);
/****************************************************************************
* Function: 	atbm_wifi_get_cur_rate
*
* Purpose:	This function is used to get current max success tx rate
*
* Parameters: point to cur_rate
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_cur_rate(uint32 *cur_rate);
/****************************************************************************
* Function:	 atbm_wifi_set_ap_keepalive_itvl 
*
* Purpose: 	This function is used to set ap keepalive interval
*
* Parameters: itvl (unit:S)
*			   default 20S
*
* Returns: none
****************************************************************************/
// NOTE: this func can be called by any task before wifi is associated
// NOTE: this func can be called by any task ,but not WIFI LMAC task after wifi is associated
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_set_ap_keepalive_itvl_call_back(unsigned int itvl);
/****************************************************************************
* Function:	 atbm_wifi_set_max_beacon_lost_call_back 
*
* Purpose: 	This function is used to set max beacon lost count and timeout when link loss
*
* Parameters: cnt,timeout (unit:US)
*			   default cnt 80 timeout 0
*
* Returns: Returns 0 if succeed, other if failed.
****************************************************************************/
// NOTE: this func can be called by any task ,but not WIFI HMAC task
int atbm_wifi_set_max_beacon_lost_call_back(u8 cnt, u32 timeout);
/****************************************************************************
* Function: 	atbm_wifi_get_noise_snr
*
* Purpose:	This function is used to get noise and snr
*
* Parameters: point to noise and snr
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_get_noise_snr(s8 *noise, s8*snr);
/****************************************************************************
* Function: 	atbm_wifi_recv_beacon_with_11b_only
*
* Purpose:	This function is used to set enable for recving beacon with 11b-only mode(extremly-power-comsumption-reduce mode)
*
* Parameters: enable (default:enabled)
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_recv_beacon_with_11b_only(bool enable);
/****************************************************************************
* Function: 	atbm_wifi_tx_retry_with_max_count_limit_enable
*
* Purpose:	This function is used to set max retry count for DATA
*
* Parameters: enable:unused
*			  max_retry_count: not smaller than 5
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_tx_retry_with_max_count_limit_enable(bool enable, uint16 max_retry_count);
/****************************************************************************
* Function: 	 atbm_wifi_get_tx_estimate_throughput 
*
* Purpose:		This function is used to get tx estimate throughput
*
* Parameters: none
*
* Returns:	TX Estimate Throughput. value range(0~65025) [(0-255)*RATE*2]
****************************************************************************/
// NOTE: this func can be called by any task
uint32 atbm_wifi_get_tx_estimate_throughput(void);

/****************************************************************************
* Function:      atbm_wifi_efuse_get_customer_data 
*
* Purpose:      This function is used to get customer-set efuse data
*
* Parameters: buff: save-data buffer pointer
*             len: efuse data length, [<=40]
*
* Returns:  -1 invalid parameter; -2 efuse not set before; 0 success
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_efuse_get_customer_data(u8 *buff, u8 len);
/****************************************************************************
* Function: 	 atbm_wifi_efuse_set_customer_data 
*
* Purpose:		This function is used to set customer-set efuse data
*
* Parameters: buff: efuse data buffer pointer
*			  len: efuse data length, [<=40]
*
* Returns:	-1 invalid parameter; -2 efuse has been set before; 0 success
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_efuse_set_customer_data(u8 *buff, u8 len);
/****************************************************************************
Function: atbm_wifi_RegisterSuspendCallback
Purpose: This function is used to register suspend state change callback
Parameters: cb - callback function pointer (type: SuspendChangeCallback)
Returns: none
****************************************************************************/
//	NOTE: In this callback function, DO NOT perform time-consuming operations, 
//		  locking, blocking sleep, etc. If time-consuming logic is required, 
//		  create a user thread inside the callback to handle it.
void atbm_wifi_RegisterSuspendCallback(SuspendChangeCallback cb);
/****************************************************************************
Function: atbm_wifi_UnregisterSuspendCallback
Purpose: This function is used to unregister suspend state change callback
Parameters: none
Returns: none
****************************************************************************/
void atbm_wifi_UnregisterSuspendCallback(void);
/****************************************************************************
* Function: 	 atbm_wifi_set_scan_config_for_connect 
*
* Purpose:		This function is used to set scan parameter for connection
*
* Parameters: probe_req_num: prbe_req count for per channel, >=1
*			  min_scan_time: min scan channel time for per channel, unit:ms, >=10
*			  max_scan_time: max scan channel time for per channel, unit:ms, >=min_scan_time
*			  fast_conn: if 1 config for fast_connect(one-channel),otherwise for normal connect(all channel)
*
* Returns:	-1 invalid probe_req_num; -2 invalid scan_time; 0 success
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_scan_config_for_connect(u32 probe_req_num, u32 min_scan_time, u32 max_scan_time, bool fast_conn);
/****************************************************************************
* Function: 	 atbm_wifi_set_priority_channel_5g_enable 
*
* Purpose:		This function is used to set scan 2.4g or 5g firstly
*
* Parameters: enable: if enable, scan 5g channel firstly, otherwise 2.4g channel firstly
*
* Returns:	none
****************************************************************************/
// NOTE: this func can be called by any task
void atbm_wifi_set_priority_channel_5g_enable(bool enable);

/****************************************************************************
* Function: 	 atbm_wifi_set_promis_channel 
*
* Purpose:		This function is used to set promis channel
*
* Parameters: channel: value is [1, 13] or [36, 165]
*
* Returns:	-1 invalid channel; 0 success
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_promis_channel(int channel);

/****************************************************************************
* Function: 	 atbm_wifi_set_promis_enable 
*
* Purpose:		This function is used to enable/disable promis, and set filter type
*
* Parameters: enable: enable flag
              filter: refer to atbm_wifi_promis_ptype_filter
*
* Returns:	-1 invalid parameters; 0 success
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_set_promis_enable(bool enable, const atbm_wifi_promis_ptype_filter *filter);

/****************************************************************************
* Function: 	 atbm_wifi_promis_set_rx_callback 
*
* Purpose:		This function is used to register user hook
*
* Parameters: cb: user hook function, defined by customer
              
*
* Returns:	-1 invalid parameters; 0 success
****************************************************************************/
// NOTE: this func can be called by any task
int atbm_wifi_promis_set_rx_callback(atbm_wifi_promis_cb cb);
/****************************************************************************
* Function: 	 atbm_wifi_config_dcdc_1_4v_gpio_value 
*
* Purpose:		This function is used to config DCDC voltage switch before lmac&hmac program start
*
* Parameters: gpio: dcdc control io
*			  output_en: dcdc 1.4v output value
*
* Returns:	none
****************************************************************************/
// NOTE: this func only can be called before creating lmac&hmac task, refer func called in OS_TaskApp
void atbm_wifi_config_dcdc_1_4v_gpio_value(u8 gpio, bool output_en);

#ifdef __cplusplus
	}
#endif

#endif	/* ATBM_WIFI_DRIVER_API_H */


