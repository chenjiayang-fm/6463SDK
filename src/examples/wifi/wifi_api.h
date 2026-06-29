/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/


#ifndef WIFI_API_H
#define WIFI_API_H
#include "app_flash_param.h"
#include "atbm_wifi_driver_api_export.h"
#include "os_net_type.h"
#include "time.h"
#include "hi_api.h"

/*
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
	WIFI_EVENT_MAX,
};
*/

#define HOST_CONNECT_EVENT_ID 1
#define HOST_DISCONNECT_EVENT_ID 2
#define HOST_SDIO_INPUTCHAN_EVENT_ID 3

#define HOST_STA_ADD_EVENT_ID 4
#define HOST_STA_LOSS_EVENT_ID 5
#define HOST_SMT_SUCCESS_EVENT_ID 6
#define HOST_SMT_FAIL_EVENT_ID 7

#define HOST_ETF_RX_EVENT_ID 8

#define HOST_UART_MSG_EVENT_ID 9

#define HOST_RMMOD_EVENT_ID 10

#define HOST_INSMOD_EVENT_ID 11

#define HOST_WAKEUP_REASON_EVENT_ID 12

#define HOST_DISCONN_REASON_EVENT_ID 13

#define HOST_CONN_ERR_REASON_EVENT_ID 14

#define HOST_CUSTOMER_CMD_REQ_EVENT_ID 15

#define HOST_BA_PARAMS_NOTIFY_EVENT_ID 16
#define HOST_CUSTOMER_PRIVATE_EVENT_ID 0x4321

#define CONNECT_FLAG_WMM BIT(0)
#define CONNECT_FLAG_AP  BIT(1)

#define BGN_MODE_11B BIT(0)
#define BGN_MODE_11G BIT(1)
#define BGN_MODE_11N BIT(2)

#if 1
#define IEEE80211_HT_MCS_MASK_LEN 10
#define IEEE80211_HE_PPE_THRES_MAX_LEN		25

struct atbmwifi_ieee80211_mcs_info_t {
	u8 rx_mask[IEEE80211_HT_MCS_MASK_LEN];
	__le16 rx_highest;
	u8 tx_params;
	u8 reserved[3];
} __attribute__((packed));

struct atbmwifi_ieee80211_sta_ht_cap_t {
	u16 cap; /* use IEEE80211_HT_CAP_ */
	bool ht_supported;
	u8 ampdu_factor;
	u8 ampdu_density;
	struct atbmwifi_ieee80211_mcs_info_t mcs;
};

struct ieee80211_he_cap_elem_t {
	u8 mac_cap_info[6];
	u8 phy_cap_info[11];
} __attribute__ ((packed));

struct ieee80211_he_mcs_nss_supp_t {
	__le16 rx_mcs_80;
	__le16 tx_mcs_80;
	__le16 rx_mcs_160;
	__le16 tx_mcs_160;
	__le16 rx_mcs_80p80;
	__le16 tx_mcs_80p80;
} __attribute__ ((packed));

struct ieee80211_he_operation_t {
	__le32 he_oper_params;
	__le16 he_mcs_nss_set;
	/* Optional 0,1,3,4,5,7 or 8 bytes: depends on @he_oper_params */
	u8 optional[];
} __attribute__ ((packed));

struct atbmwifi_ieee80211_sta_he_cap_t {
	bool has_he;
	struct ieee80211_he_cap_elem_t he_cap_elem;
	struct ieee80211_he_mcs_nss_supp_t he_mcs_nss_supp;
	u8 ppe_thres[IEEE80211_HE_PPE_THRES_MAX_LEN];
	struct ieee80211_he_operation_t he_operation;
};

struct atbmwifi_ieee80211_sta_he_obss_pd_t {
	bool enable;
	u8 sr_ctrl;
	u8 non_srg_max_offset;
	u8 min_offset;
	u8 max_offset;
	u8 bss_color_bitmap[8];
	u8 partial_bssid_bitmap[8];
	u8 reserved[3];
};

struct ieee80211_vht_mcs_info_t {
	__le16 rx_mcs_map;
	__le16 rx_highest;
	__le16 tx_mcs_map;
	__le16 tx_highest;
} __packed;

struct atbmwifi_ieee80211_sta_vht_cap_t {
	bool vht_supported;		//same as atbmwifi.h
	__le32 vht_cap_info;
	struct ieee80211_vht_mcs_info_t vht_mcs;
} __packed;


#define IEEE80211_NUM_BANDS (2)

struct cfg80211_rate {
	u32 supp_rates[IEEE80211_NUM_BANDS];
	u32 basic_rates;
	u32 support_rates;/*note this is atbmwifi_rates index mask,not hw value Mask*/
	u32 hw_support_rates;
	struct atbmwifi_ieee80211_sta_ht_cap_t ht_cap;
	struct atbmwifi_ieee80211_sta_he_cap_t he_cap;
	struct atbmwifi_ieee80211_sta_he_obss_pd_t he_obss_pd;
	struct atbmwifi_ieee80211_sta_vht_cap_t vht_cap;
	u8 ht;//is ht mode ,is ht =1,noht =0
	u8 he;//is he mode ,is he =1,nohe =0
	u8 vht;
	u8 is_sta;//is sta or ap mode ,is sta =1,ap=0
	u8 channel_type; /*enum nl80211_channel_type*/
	s8 rssi;
	s8 reserved[2];
    uint8 n_rates;       //add for tx status
	uint16 *txs_retrys;
};

struct he_bss_color {
	u8 color;
	bool enabled;
	bool partial;
};

struct cfg80211_bss {
	//u64 tsf;
	u16 channel_num;
	
	u8 channel_type;
	u8 bssid[ETH_ALEN];
	u8 dtim_period;
	
	u16 aid;
	u8 parameter_set_count; //The QoS Info field contains the Parameter Set Count, 3 which is initially arbitrary and is incremented each time any of the AC parameters changes.

	/*
	 * Maximum number of buffered frames AP can deliver during a
	 * service period, IEEE80211_WMM_IE_STA_QOSINFO_SP_ALL or similar.
	 * Needs a new association to take effect.
	 */
	u8 uapsd_max_sp_len; //IEEE80211_DEFAULT_MAX_SP_LEN;
	s8 rssi;
	
	
	u16 capability;

	u32 wpa:1,
		wps:1,
	    p2p:1,
	    uapsd_supported:1,
	    wmm_used:1,
	    has_erp_value:1,
	    rate_11b:1,
	    ht:1,
	    short_preamble:1,
	    use_cts_prot:1,
		use_short_slot:1,
	    ps_enabled:1,
		ht_40M:1,	
		greenfield:1,
		short_gi:1,
		dtim_check:1,
		/*****************************/
		atbm_ap:1,/*sta mode used, indicate connect altobeam AP wifi*/
	    he:1,
		vht:1;
	
	u16 beacon_interval;
	
	u16 len_information_elements;
	u8 *information_elements;
	struct cfg80211_rate 	rate;

	void * rc_priv;/*ratecontrol priv for stamode*/
	
	/*****************************/
//#ifdef CONFIG_SAE 不能设置宏
	u8 rsnxe_capa;
	struct sae_pt *pt;
//#endif//CONFIG_SAE

	struct he_bss_color he_bss_color;
};

#endif

#define ATBM_PRIVATE_OUI	0x4154424D
#define ATBM_GET_BE32(a) ((((u32) (a)[0]) << 24) | (((u32) (a)[1]) << 16) | \
			 (((u32) (a)[2]) << 8) | ((u32) (a)[3]))

struct atbm_fast_cfg_ie{
	u8 ie_id;
	u8 ie_len;
	u8 OUI[4];
	//demo 时是明文,客户可以根据需要自己加密
	u8 ssid_len;
	u8 password_len;
	u8 ssid[32];
	u8 password[64];
};

struct HostConnectEvent{
	u8 ssid[32];
	u8 ssidlen;
	u8 bssid[6];
	u8 crypto_pairwise;
	
	u8 crypto_group;	
	u8 keymgmt;
	u8 bgnMode;//11b BIT0;11g BIT1;11n BIT2
	u8 connect_flag;
	
	u32 ipaddr;
	u32 ipmask;
	u32 gwaddr;	
	u32 dnsaddr[2];	
};

struct HostDisConnectEvent{
	u8 bssid[6];
	u8 reason;
};

struct HostHTMCSInfo {
	u8 rx_mask[10];
	u16 rx_highest;
	u8 tx_params;
	u8 reserved[3];
} __attribute__((packed));

struct HostStaHTCap {
	u16 cap; /* use IEEE80211_HT_CAP_ */
	u8 ht_supported;
	u8 ampdu_factor;
	u8 ampdu_density;
	struct HostHTMCSInfo mcs;
};

struct HostCfg80211Rate {
	u32 basic_rates;
	u32 support_rates;/*note this is atbmwifi_rates index mask,not hw value Mask*/
	struct HostStaHTCap ht_cap;
	u16 ht;//is ht mode ,is ht =1,noht =0
	u16 channel_type; /*enum nl80211_channel_type*/
};

struct HostBssInfo {
	//u64 tsf;
	u16 channel_num;
	
	u8 channel_type;
	u8 bssid[ETH_ALEN];
	u8 dtim_period;
	
	u8 aid;	
	u8 parameter_set_count; //The QoS Info field contains the Parameter Set Count, 3 which is initially arbitrary and is incremented each time any of the AC parameters changes.

	/*
	 * Maximum number of buffered frames AP can deliver during a
	 * service period, IEEE80211_WMM_IE_STA_QOSINFO_SP_ALL or similar.
	 * Needs a new association to take effect.
	 */
	u8 uapsd_max_sp_len; //IEEE80211_DEFAULT_MAX_SP_LEN;
	s8 rssi;

	u16 capability;

	u32 wpa:1,
		wps:1,
		p2p:1,
		uapsd_supported:1,
		wmm_used:1,
		has_erp_value:1,
		rate_11b:1,
		ht:1,
		short_preamble:1,
		use_cts_prot:1,
		use_short_slot:1,
		ps_enabled:1,
		ht_40M:1,	
		greenfield:1,
		short_gi:1,
		dtim_check:1,
		atbm_ap:1,/*sta mode used, indicate connect altobeam AP wifi*/
		he:1,
		vht:1;

	u16 beacon_interval;

	u16 len_information_elements;
	u8 *information_elements;
	struct HostCfg80211Rate rate;

	void * rc_priv;/*ratecontrol priv for stamode*/
}__attribute__((packed));

typedef struct HI_SDIO_GETCONFIG_CNF{
	uint16 MsgLen;
	uint16 MsgId;
	uint32 Msgflag;
	uint8  macaddr[6];
	uint8  bConnect;
	uint8  TxBAMap;
	
	uint8  RxBAMap;
	uint8  reserved[3];
	//startup indicate
	uint8  InputbufferNum;	
	uint8  WifiMode;
	uint8  reserved1[2];
	uint32  NumOfHwXmitedAddr;	
	uint32  firmwareVersion;	
	uint32  firmwareCap;	
	//connect event
	struct HostConnectEvent con_event;
	struct HostBssInfo bss;
} __attribute__((packed)) HI_SDIO_GETCONFIG_CNF;

#define  MSG_F0_EVENT_TXCFM_CANCEL			BIT(0) //关闭使用event 方式txconfirm通知
#define  MSG_F1_HOST_BA_PARAM_SYNC			BIT(0) //启用6441 BA Param同步HOST通知
#define  MSG_F1_HOST_BA_PARAM_SYNC_REVERSE	BIT(1) //HOST反向同步BA Param新Ssn至6441
#define  MSG_F1_HOST_AP_LINKID_SYNC			BIT(2) //同步已连接的link_id信息至HOST

typedef struct HI_SDIO_SETCONFIG_S{
	uint16 MsgLen;
	uint16 MsgId;
	uint32 MsgStatus;
	uint32 Msgflags[4];
	uint16 BASsn[8];
} HI_SDIO_SETCONFIG;

typedef struct HI_SDIO_JOIN_PARAMETERS_S
{
    uint8   Flags;
    uint8   BSSID[6];
    uint8   SSIDLength;	
    uint8   SSID[32];
	
	uint8   keyMgmt;
	uint8   keyLength;
	uint8   keyId;
	uint8   reserved[1];
	uint8   key[64];
	
}HI_SDIO_JOIN_PARAMETERS;

typedef struct HI_SDIO_AP_CFG_REQ{
    uint32 status;
	HI_SDIO_JOIN_PARAMETERS join_parameter;
}HI_SDIO_AP_CFG_REQ;

struct HostAPConfigure {
	u8 ssid[32];
	u8 ssid_len;
	u8 bssid[6/*ETH_ALEN*/];
	u8 password_len;
	u8 password[64];
	u8 key_mgmt;
	u8 key_id;
	u16 auth_alg;
};

typedef struct HI_SDIO_AP_CFG_GET_REQ{
    uint32 status;
	struct HostAPConfigure ap_cfg;
}HI_SDIO_AP_CFG_GET_REQ;

#define HI_SDIO_TCP_FILTER_PORT_MAX_CNT	4
#define HI_SDIO_UDP_POOL_MAX_CNT	20

#define HI_SDIO_FILTER_F_ARP	BIT(0)
#define HI_SDIO_FILTER_F_ICMP	BIT(1)
#define HI_SDIO_FILTER_F_DNS	BIT(2)
#define HI_SDIO_FILTER_F_IGMP	BIT(3)


typedef struct HI_SDIO_TCP_FILTER_REQ{	
	uint32	status;
	uint16	Flags;
	uint8   src_cnt;
	uint8   des_cnt;
	uint16  src_tcpport[HI_SDIO_TCP_FILTER_PORT_MAX_CNT];
	uint16  des_tcpport[HI_SDIO_TCP_FILTER_PORT_MAX_CNT];
}HI_SDIO_TCP_FILTER_REQ;

#define POWERSAVE_MAX_LEVEL 2
typedef struct HI_POWERSAVE_MODE_REQ{	
	uint32	status;
	uint32	Flags;
	uint8   powersave_mode;/*0:nosleep,1:modemsleep,2:lightsleep*/
	uint8   powersave_level;/*0~2, 2max sleep, 0 max throughtput*/
	uint16  fastsleep_time;
}HI_POWERSAVE_MODE_REQ;

#define HI_SDIO_SCAN_RESULT_MAX_CNT	30

typedef struct HI_SDIO_GENERIC_REQ{
	uint32	status;
}HI_SDIO_GENERIC_REQ;

typedef struct HI_SDIO_EXTEND_MSG{
	uint16 MsgLen;
	uint16 MsgId;
	int status;
	uint8 extendId;
	uint8 reserved[3];
}HI_SDIO_EXTEND_MSG;

typedef struct HI_SDIO_SCAN_REQ{
	uint32	status;
}HI_SDIO_SCAN_REQ;

struct HostScanResultInfo{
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
	u8  he:1,
		isNonTransBss:1;
	u8 reserved[3];
};

typedef struct HI_SDIO_SCAN_RESULT{
	uint16 MsgLen;
	uint16 MsgId;
	uint32	status;
	uint16	scan_cnt;
	uint8   remain;
	uint8   offset;
	struct HostScanResultInfo scan_info[HI_SDIO_SCAN_RESULT_MAX_CNT];
}HI_SDIO_SCAN_RESULT;

typedef struct HI_SDIO_WIFI_SET_REQ{	
	uint32	status;
	uint8   is_ap;
	uint8   channel;
	uint8   countryId;
	uint8   reserved[1];
}HI_SDIO_WIFI_SET_REQ;

typedef struct HI_SDIO_STA_LIST_REQ{	
	uint32	status;
	uint8   sta_cnt;
	uint8   reserved[3];
	struct atbmwifi_stainfo info[WSM_MAX_NUM_LNK_AP];
}HI_SDIO_STA_LIST_REQ;

typedef struct HI_SDIO_AP_TOUCH_REQ{
	uint32  status;
	uint8   no_notify;
	uint8   reserved[3];
}HI_SDIO_AP_TOUCH_REQ;

typedef struct HI_SDIO_ETF_REQ{	
	uint32 status;
	uint32 rate;
	uint32 dataLen;
	uint8  channel;
	uint8  is40M;
	uint8  greenfield;
	uint8  mode;
	uint8  ldpc;
	uint8  reserved[3];
}HI_SDIO_ETF_REQ;

typedef struct HI_SDIO_ADAPTIVE_REQ{	
	uint32	status;
	uint32  adaptive_flag;
}HI_SDIO_ADAPTIVE_REQ;

typedef struct HI_SDIO_VER_REQ{	
	uint32	status;
	uint8   hw_ver[64];
	uint8   sdk_ver[64];
}HI_SDIO_VER_REQ;

typedef struct HI_SDIO_UPDATE_REQ{	
	uint32	status;
	uint32  len;
	uint8   data[1024];
	uint8   start;
	uint8   end;
	uint8   restart;
	uint8   reserved[1];
}HI_SDIO_UPDATE_REQ;

typedef struct HI_SDIO_BEACON_INTVL_REQ{	
	uint32	status;
	uint8   interval;
	uint8   reserved[3];
}HI_SDIO_BEACON_INTVL_REQ;

typedef struct HI_SDIO_PARSE_CMD_REQ{	
	uint32	status;
	uint8   cmd[256];
}HI_SDIO_PARSE_CMD_REQ;

typedef struct HI_SDIO_DBG_PRINT_SET_REQ{	
	uint32	status;
	uint8   enable;
	uint8   reserved[3];
}HI_SDIO_DBG_PRINT_SET_REQ;

typedef struct HI_SDIO_TX_RATE_REQ{	
	uint32	status;
	uint8   rate;
	uint8   reserved[3];
}HI_SDIO_TX_RATE_REQ;

typedef struct HI_SDIO_IPC_DATA_REQ{	
	struct HI_SDIO_IPC_DATA_REQ *next;
	uint8   server[16];
	uint16  port;
	uint16  len;
	uint8   data[1000];
}HI_SDIO_IPC_DATA_REQ;

typedef struct HI_SDIO_SCAN_STATE_REQ{	
	uint32	status;
	uint8   scan_state;
	uint8   reserved[3];
}HI_SDIO_SCAN_STATE_REQ;

typedef struct HI_SDIO_RSSI_REQ{	
	uint32	status;
	int32   rssi;
}HI_SDIO_RSSI_REQ;

typedef struct HI_SDIO_TIME_REQ{	
	uint32	status;
	struct tm time;
}HI_SDIO_TIME_REQ;

typedef struct HI_DATA_HEAD
{
	HI_SDIO_IPC_DATA_REQ *tail;
	HI_SDIO_IPC_DATA_REQ *next;
}HI_DATA_HEAD;

typedef struct HI_SDIO_ETF_RX_INFO_REQ{	
	uint32	status;
	uint32	rx_success_cnt;
	uint32	fcs_err_cnt;
	int8	rssi;
	int8	reserved[3];
}HI_SDIO_ETF_RX_INFO_REQ;

#define MAX_NETPATTERN_NUM   (4)

typedef struct HI_SDIO_NETPATTERN_REQ{	
	uint32	status;
	uint32	index;
	uint8	data[64];
	uint32	data_len;
	uint32	ip_addr;
	uint16	ip_port;
	uint8	is_tcp;
	uint8	reserved[1];
}HI_SDIO_NETPATTERN_REQ;

#define MAX_KEEPALIVE_NUM   (4)

typedef struct HI_SDIO_CONN_PARAM_REQ{	
	uint32	status;
	uint32	index;
	char	data[64];
	uint32	ip_addr;
	uint16	ip_port;
	uint8	is_tcp;
	uint8	reserved[1];
	uint32	interval;
}HI_SDIO_CONN_PARAM_REQ;

typedef struct HI_SDIO_CONN_SWITCH_REQ{	
	uint32	status;
	uint32	index;
	uint32	start_enable;
}HI_SDIO_CONN_SWITCH_REQ;

typedef struct HI_SDIO_CONN_LOSE_REQ{	
	uint32	status;
	uint32	lose_map;
}HI_SDIO_CONN_LOSE_REQ;

#define MAX_WK_SSID_NUM   (4)

typedef struct HI_SDIO_WAKEUP_SSID_REQ{
	uint32	status;
	u8 ssid[32];
	u8 ssid_len;
	u8 reserved[3];
}HI_SDIO_WAKEUP_SSID_REQ;

typedef struct HI_SDIO_AUTORECONNECT_REQ{
	uint32	status;
	u8	auto_enable;
	u8 reserved[3];
}HI_SDIO_AUTORECONNECT_REQ;

typedef struct HI_SDIO_WAKEUP_EVENT_REQ{
	uint32	status;
	uint32	wakeup_event;
}HI_SDIO_WAKEUP_EVENT_REQ;

typedef struct HI_SDIO_CUSTOMER_CMD_REQ{
	uint32	status;
	uint32	cmd_id;
	uint8	cmd_buff[128];
}HI_SDIO_CUSTOMER_CMD_REQ;

typedef struct HI_SDIO_CUSTOMER_CERT_REQ{
	uint32	status;
	uint32	cert_type;
	uint8	data[1024];
	uint16	length;
	uint8	first;
	uint8	remain;
}HI_SDIO_CUSTOMER_CERT_REQ;

typedef struct HI_SDIO_CHECK_ALIVE_REQ{
	uint32	status;
	uint32	alive_notify;//1212--host->6441; 2121--6441->host
	uint32	period;//unit:s
	uint32	tmo_cnt;
}HI_SDIO_CHECK_ALIVE_REQ;

typedef struct HI_SDIO_DIRECT_BUFFER_REQ{
	uint32	status;
	char	trans[1600];
}HI_SDIO_DIRECT_BUFFER_REQ;

typedef struct HI_SDIO_CRYPTO_EXP_REQ{
	uint32 status;
	u8 base[256];
	u32 base_len;
	u8 power[256];
	u32 power_len;
	u8 modulus[256];
	u32 modulus_len;
	u8 result[256];
	u32 result_len;
	u32 result_step;
}HI_SDIO_CRYPTO_EXP_REQ;

typedef struct HI_SDIO_FAST_CFG_RECV_REQ{
	uint8 enable;
	uint8 reserved;
	uint16 time;
}HI_SDIO_FAST_CFG_RECV_REQ;

typedef struct HI_SDIO_FAST_CFG_SEND_REQ{
	uint8 enable;
	uint8 reserved;
	uint16 time;
	u8 ssid_len;
	u8 password_len;
	u8 ssid[32];
	u8 password[64];
}HI_SDIO_FAST_CFG_SEND_REQ;

typedef void (*ATBM_WIFI_EVENT_HANDLER)(void);
/*
change wifi mode
mode :0 stamode
mode : 1 APmode
*/
int atbm_wifi_change_mode(u8 mode);
int atbmwifi_event_indicate(int vid, enum WIFI_EVENT_ID event);
int atbmwifi_reason_event_indicate(enum WIFI_REASON reason_type, int reason);

/*
因为EventHandler ，是在hmac task中被调用的所以，不能在EventHandler 函数调用socket，wifi等含有等待的函数，
原因是wifi等待函数，或者socket 的函数，通常是等待hmac task 处理结束，但是因为EventHandler 本身就是在hmac task中
很容易变成自己等自己,正确的做法是在EventHandler 中创建task 
*/
void atbmwifi_RegisterEventHandler(enum WIFI_EVENT_ID event, ATBM_WIFI_EVENT_HANDLER EventHandler);
int atbmwifi_wait_connect(/*struct netif * netdev*/);
int atbm_wifi_wait_get_ipaddr_ok(/*struct netif * netdev*/);
u32_t atbm_wifi_get_ipaddr(unsigned char *ipdata);
int atbmwifi_init();
int hmac_main();
void flash_param_config_init();
void flash_cert_info_init(void);
void flash_init_check_user_key(void);
int get_host_by_name(char *hostname, uint32_t *addr);
void flash_param_config_reset();
/***** external-called function *****/
void atbm_wifi_ap_touch_Stop(bool sync);
int atbm_wifi_ap_touch_start(int type);
void AT_SmartStop_Proc(char *Args);
int AT_SmartStart_Proc(char *Args);
uint32 lmac_DisableIrq();
void lmac_RestoreIrq(uint32 IState);
void lmac_Wait(uint32 delay_in_us);
void lmac_SetEvent(uint32 Event);
void lmac_ClearPowerBusyEvent(uint32 Event);
void tcp_timer_update_itvl_250(void);
int LMACtoUMAC_EventIndicationSdio(u8 InterfaceId,u16 EventId,u8 *buffer,int len);
void sta_update_scan_period_1(void);
int CmdLine_Get_Etf_Rx_Info(u32 *rx_success_cnt, u32 *fcs_err_cnt, s8 *rssi);
int save_cert_flash_info(u8 cert_type, u8 *data, u16 length, bool first_set, bool remain);
int PS_Change_PsLevel(u8 level);
int atbm_wifi_cmd_call_task_noack(u32 user_data1,u32 user_data2,u32 user_data3);
void WSM_TransmitReq(HI_MSG_HDR *pMsg);
void SYS_HiIndMsgSent(HI_MSG_HDR * pMsg);
HI_MSG_HDR *HiMsg_RequestIndBuf(unsigned Size);
HI_MSG_HDR *HiMsg_RequestRxIndBuf(unsigned Size);
bool HiMsg_SDIOEventReserved();
void Set_Dbg_Print_Enable(bool enable);
void Set_adaptive(u32 set_adaptive_flag);
uint32 Get_WSM_Status(uint32 D11Status);
int cli_process_cmd(char * Line);
void SDIO_ForceRst();
/***** internal-called function *****/
int atbmwifi_get_status();
void atbmwifi_linux_host_rate(u8 fc,u8* da,void *wsm);
int atbmwifi_data_packet_rate(u8 fc,u8* da);
void atbmwifi_update_rtc_wakeup(int enable);
void atbmwifi_crypto_exp_sem_post(u32 step);
void atbmwifi_get_crypto_exp_config(u8 *base, size_t *base_len, u8 *power, size_t *power_len, u8 *modulus, size_t *modulus_len, size_t *result_len);
void atbmwifi_update_crypto_exp_result(u8 *result, u32 step);
void atbmwifi_ap_sta_conn_notify();
bool atbmwifi_chip_support_5g();
/***** sdio event *****/
void SdioBuildConnectEvent(struct HostConnectEvent *event);
void SdioIndicateConnectEvent();
void SdioIndicateDisConnectEvent();
void SdioIndicateSMTSuccessEvent();
void SdioIndicateSMTFailEvent();
/****** ota api ******/
int HAL_Firmware_Persistence_Start(void);
int HAL_Firmware_Persistence_Write(uint8 *buffer, uint32_t length);
int HAL_Firmware_Persistence_Stop(void);

#define HOSTEVENT_INDICATE_CONNECT 		SdioIndicateConnectEvent
#define HOSTEVENT_INDICATE_DISCONNECT   SdioIndicateDisConnectEvent
#define HOSTEVENT_INDICATE_SMTSUCC	    SdioIndicateSMTSuccessEvent
#define HOSTEVENT_INDICATE_SMTFAIL	    SdioIndicateSMTFailEvent

#endif //WIFI_API_H
