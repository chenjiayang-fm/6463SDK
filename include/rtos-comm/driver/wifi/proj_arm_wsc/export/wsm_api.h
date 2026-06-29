
/* -*-H-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup WSM EXPORTS
*
* \brief WSM Host Interface Message Defintions
*/
/*
***************************************************************************
* Copyright altobeam, 2009 ?All rights reserved.
*
* This information, source code and any compilation or derivative thereof are
* the proprietary information of altobeam and/or its licensors and are
* confidential in nature. Under no circumstances is this software to be exposed
* to or placed under an Open Source License of any type without the expressed
* written permission of altobeam.
*
* Although care has been taken to ensure the accuracy of the information and the
* software, altobeam assumes no responsibility therefore.
*
* THE INFORMATION AND SOFTWARE ARE PROVIDED "AS IS" AND "AS AVAILABLE".
*
* altobeam MAKES NO REPRESENTATIONS OR WARRANTIES OF ANY KIND, EITHER EXPRESS
* OR IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OR MERCHANTABILITY, FITNESS
* FOR A PARTICULAR PURPOSE OR NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS,
*
****************************
* Updates
* 16/04/2009 - WBF00003856 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003856
*	    - WBF00002864 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00002864
*	    - WBF00003568 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003568
*	    - WBF00003660 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003660
*	    - WBF00004073 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00004073
* 25/08/2009 - WBF00004752 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00004752
****************************************************************************/

#ifndef WSM_API_H
#define WSM_API_H

/* The preceeding header files should define the basic types

    uint8,uint16,uint32,sint8,sint16,sint32

   The basic type defintion header file is stddefs.h on the device side,
   but could be named something else on the host side.
*/

/* The HI message format and basic HI messages are defined in hi_api.h, they are

    exception indication
    startup indication
    trace indication
    generic indication

    read-memory request/confirmation
    write-memory request/confirmation
    configuration request/confirmation
    generic request/confirmation
*/
#include "stddefs.h"
#include "hi_api.h"
/* Defintions of basic D0 and D11 types and constants used by modules of MAC firmware which do not include wsm_api.h */
#include "d11_basic_defs.h"

/* = == ================================================================= */
/* Constants							    */
/* = == ================================================================= */

/* The following are WSM-firmware specific messages
*/

/* This version is returned in HI_STARTUP_IND */
#define WSM_HI_API_VER		  (HI_API_VER|0x0024)	/* HI_API_VER takes b15-b8 */

#define WSM_HI_MAX_MSG_SIZE     (7592-4)    // allow the block size up to 600 bytes
                                            // total transfer size should < 8192

/* Message ID defintions
 * HI_REQ_BASE	      0x0000
 * HI_CNF_BASE	      0x0400
 * HI_IND_BASE	      0x0800
 */

/*
  Bit usage of Message ID Field
  b0  - b5  -> Message Id
  b6  - b7  -> Interface Id
  b8        -> BLE:1, wifi 0
  b9        -> Reserved
  b10 - b11 -> Message Type  [REQ,CNF,IND]
  b12       -> Multi-message Attribute
  b13 - b15 -> Reserved for Host Interface
 */

/* For compatibility to WSM API version < 2.0 */
#define WSM_LNK_ID_MASK             (0x0F << 6)

#define WSM_INTERFACE_ID_MASK       (0x03 << 6)
#define WSM_MSG_GET_IF_ID(_mid)     (((_mid)&(0x03<<6))>>6)
#define WSM_MSG_SET_IF_ID(_p_mid,_ifid)    *(_p_mid) |= (((_ifid)&0x03)<<6)

#define WSM_MSG_ID_MASK		        ((0x0C3F)|WSM_IS_BLE_CMD_MSG)

#define WSM_IS_BLE_CMD_MSG           BIT(8)
#define WSM_MAX_NUM_INTERFACE        3
#define WSM_RX_IND_IF_ID_FOR_SCAN    3
#define WSM_BLE_INTERFACE_ID         WSM_MAX_NUM_INTERFACE

/* The minimum application request ID is 0x0004 */
#define WSM_HI_TX_REQ_ID		0x0004
#define WSM_HI_TX_CNF_ID		(HI_CNF_BASE + WSM_HI_TX_REQ_ID)

#define WSM_HI_READ_MIB_REQ_ID	  0x0005
#define WSM_HI_READ_MIB_CNF_ID	  (HI_CNF_BASE + WSM_HI_READ_MIB_REQ_ID)

#define WSM_HI_WRITE_MIB_REQ_ID	 0x0006
#define WSM_HI_WRITE_MIB_CNF_ID	 (HI_CNF_BASE + WSM_HI_WRITE_MIB_REQ_ID)

#define WSM_HI_START_SCAN_REQ_ID	0x0007
#define WSM_HI_START_SCAN_CNF_ID	(HI_CNF_BASE + WSM_HI_START_SCAN_REQ_ID)

#define WSM_HI_STOP_SCAN_REQ_ID	 0x0008
#define WSM_HI_STOP_SCAN_CNF_ID	 (HI_CNF_BASE + WSM_HI_STOP_SCAN_REQ_ID)

#define WSM_HI_CONFIGURATION_REQ_ID     0x0009
#define WSM_HI_CONFIGURATION_CNF_ID     (HI_CNF_BASE + WSM_HI_CONFIGURATION_REQ_ID)

#define WSM_HI_RESET_REQ_ID	     0x000A
#define WSM_HI_RESET_CNF_ID	     (HI_CNF_BASE + WSM_HI_RESET_REQ_ID)

#define WSM_HI_JOIN_REQ_ID	      0x000B
#define WSM_HI_JOIN_CNF_ID	      (HI_CNF_BASE + WSM_HI_JOIN_REQ_ID)

#define WSM_HI_ADD_KEY_REQ_ID	   0x000C
#define WSM_HI_ADD_KEY_CNF_ID	   (HI_CNF_BASE + WSM_HI_ADD_KEY_REQ_ID)

#define WSM_HI_REMOVE_KEY_REQ_ID	0x000D
#define WSM_HI_REMOVE_KEY_CNF_ID	(HI_CNF_BASE + WSM_HI_REMOVE_KEY_REQ_ID)

#define WSM_HI_START_MEASUREMENT_REQ_ID 0x000E
#define WSM_HI_START_MEASUREMENT_CNF_ID (HI_CNF_BASE + WSM_HI_START_MEASUREMENT_REQ_ID)

#define WSM_HI_STOP_MEASUREMENT_REQ_ID  0x000F
#define WSM_HI_STOP_MEASUREMENT_CNF_ID  (HI_CNF_BASE + WSM_HI_STOP_MEASUREMENT_REQ_ID)

#define WSM_HI_SET_PM_MODE_REQ_ID       0x0010
#define WSM_HI_SET_PM_MODE_CNF_ID       (HI_CNF_BASE + WSM_HI_SET_PM_MODE_REQ_ID)

#define WSM_HI_SET_BSS_PARAMS_REQ_ID    0x0011
#define WSM_HI_SET_BSS_PARAMS_CNF_ID    (HI_CNF_BASE + WSM_HI_SET_BSS_PARAMS_REQ_ID)

#define WSM_HI_TX_QUEUE_PARAMS_REQ_ID   0x0012
#define WSM_HI_TX_QUEUE_PARAMS_CNF_ID   (HI_CNF_BASE + WSM_HI_TX_QUEUE_PARAMS_REQ_ID)

#define WSM_HI_EDCA_PARAMS_REQ_ID       0x0013
#define WSM_HI_EDCA_PARAMS_CNF_ID       (HI_CNF_BASE + WSM_HI_EDCA_PARAMS_REQ_ID)

#define WSM_HI_CONFIG_BLOCK_ACK_REQ_ID  0x0014
#define WSM_HI_CONFIG_BLOCK_ACK_CNF_ID  (HI_CNF_BASE + WSM_HI_CONFIG_BLOCK_ACK_REQ_ID)

#define WSM_HI_SET_SYSTEM_INFO_REQ_ID   0x0015
#define WSM_HI_SET_SYSTEM_INFO_CNF_ID   (HI_CNF_BASE + WSM_HI_SET_SYSTEM_INFO_REQ_ID)

#define WSM_HI_SWITCH_CHANNEL_REQ_ID    0x0016
#define WSM_HI_SWITCH_CHANNEL_CNF_ID    (HI_CNF_BASE + WSM_HI_SWITCH_CHANNEL_REQ_ID)

#define WSM_HI_START_REQ_ID	     0x0017
#define WSM_HI_START_CNF_ID	     (HI_CNF_BASE + WSM_HI_START_REQ_ID)

#define WSM_HI_BEACON_TRANSMIT_REQ_ID   0x0018
#define WSM_HI_BEACON_TRANSMIT_CNF_ID   (HI_CNF_BASE + WSM_HI_BEACON_TRANSMIT_REQ_ID)


//#define WSM_HI_START_FIND_REQ_ID	0x0019
//#define WSM_HI_START_FIND_CNF_ID	(HI_CNF_BASE + WSM_HI_START_FIND_REQ_ID)
#define WSM_HI_EFUSE_CHANGE_DATA_REQ_ID	0x0019
#define WSM_HI_EFUSE_CHANGE_DATA_CNF_ID	(HI_CNF_BASE + WSM_HI_EFUSE_CHANGE_DATA_REQ_ID)


#define WSM_HI_STOP_FIND_REQ_ID	 0x001A
#define WSM_HI_STOP_FIND_CNF_ID	 (HI_CNF_BASE + WSM_HI_STOP_FIND_REQ_ID)

#define WSM_HI_UPDATE_IE_REQ_ID	 0x001B
#define WSM_HI_UPDATE_IE_CNF_ID	 (HI_CNF_BASE + WSM_HI_UPDATE_IE_REQ_ID)

#define WSM_HI_MAP_LINK_REQ_ID	  0x001C
#define WSM_HI_MAP_LINK_CNF_ID	  (HI_CNF_BASE + WSM_HI_MAP_LINK_REQ_ID)

#define WSM_HI_PTA_STATISTICS_REQ_ID    0x001D
#define WSM_HI_PTA_STATISTICS_CNF_ID    (HI_CNF_BASE + WSM_HI_PTA_STATISTICS_REQ_ID)

//#define WSM_HI_MULTI_TX_CNF_ID	  (HI_CNF_BASE + 0x001E)
#define WSM_HI_LEGACY_MULTI_TX_CNF_ID   (HI_CNF_BASE + 0x001E)
#define WSM_HI_LEGACY_MULTI_TX_RATE_CNF_ID   (HI_CNF_BASE + 0x001F)

//#define WSM_HI_TRAFFIC_MAP_REQ_ID           0x001F
//#define WSM_HI_TRAFFIC_MAP_REQ_CNF_ID       (HI_CNF_BASE + WSM_HI_TRAFFIC_MAP_REQ_ID)
#define WSM_GET_CCA_REQ_ID             (0x001F)
#define WSM_GET_CCA_RESP_ID            (HI_CNF_BASE + WSM_GET_CCA_REQ_ID)

//ENABLE_NEW_DATA_FILTERING
#define WSM_HI_WRITE_PACKET_FILTER_REQ_ID      0x0020
#define WSM_HI_WRITE_PACKET_FILTER_CNF_ID      (HI_CNF_BASE + WSM_HI_WRITE_PACKET_FILTER_REQ_ID)
//ENABLE_COALESING_FILTERING
#define WSM_HI_WRITE_FILTER_CONDITION_REQ_ID   0x0021
#define WSM_HI_WRITE_FILTER_CONDITION_CNF_ID   (HI_CNF_BASE + WSM_HI_WRITE_FILTER_CONDITION_REQ_ID)

#define WSM_HI_GIVE_BUFFER_REQ_ID   0x0022
#define WSM_HI_GIVE_BUFFER_CNF_ID   (HI_CNF_BASE + WSM_HI_GIVE_BUFFER_REQ_ID)

#define WSM_HI_REQUEST_BUFFER_REQ_ID   0x0023
#define WSM_HI_REQUEST_BUFFER_CNF_ID   (HI_CNF_BASE + WSM_HI_REQUEST_BUFFER_REQ_ID)

#define WSM_SET_CHANTYPE_REQ_ID          (0x0024)
#define WSM_SET_CHANTYPE_RESP_ID         (HI_CNF_BASE + WSM_SET_CHANTYPE_REQ_ID)

#define WSM_REQ_CHW_ACTION_NOTIFY_ID        (0x0025)
#define WSM_REQ_CHW_ACTION_NOTIFY_RESP_ID         (HI_CNF_BASE + WSM_REQ_CHW_ACTION_NOTIFY_ID)

#define WSM_REQ_HE_CFG_ID        (0x0028)
#define WSM_REQ_HE_CFG_RESP_ID         (HI_CNF_BASE + WSM_REQ_HE_CFG_ID)

/* The minimum application request ID is (HI_IND_BASE + 0x0004) */
#define WSM_HI_RX_IND_ID		    (HI_IND_BASE + 0x0004)
#define WSM_HI_EVENT_IND_ID		 (HI_IND_BASE + 0x0005)
#define WSM_HI_SCAN_CMPL_IND_ID	     (HI_IND_BASE + 0x0006)
#define WSM_HI_MEASURE_CMPL_IND_ID	  (HI_IND_BASE + 0x0007)
#define WSM_HI_BA_TIMEOUT_IND_ID	    (HI_IND_BASE + 0x0008)
#define WSM_HI_SET_PM_MODE_CMPL_IND_ID      (HI_IND_BASE + 0x0009)
#define WSM_HI_SWITCH_CHANNEL_IND_ID	(HI_IND_BASE + 0x000A)
#define WSM_HI_FIND_CMPL_IND_ID	     (HI_IND_BASE + 0x000B)
#define WSM_HI_SUSP_RESUME_TX_IND_ID	(HI_IND_BASE + 0x000C)
#define WSM_HI_MEAS_RX_BEACON_FRAME_IND_ID  (HI_IND_BASE + 0x000D)
#define WSM_HI_DEBUG_IND_ID  (HI_IND_BASE + 0x000E)
#define WSM_HI_JOIN_COMPLETE_IND_ID  (HI_IND_BASE + 0x000F)
#define WSM_HI_DBG_PRINT_IND_ID  (HI_IND_BASE + 0x0010)
#define WSM_HI_MULTI_RX_IND_ID          (HI_IND_BASE+0x0011)   
#define WSM_HI_SMARTCONFIG_IND_ID       (HI_IND_BASE+0x0012)
#define WSM_HI_SINGLECHANNEL_MULTI_RX_IND_ID          (HI_IND_BASE+0x0013)   
#define WSM_HI_RX_EVENT_IND_ID		    	(HI_IND_BASE+0x00014)
#define WSM_HI_RX_SDIO_CHAN_IND_ID		    	(HI_IND_BASE+0x00015)
#define WSM_HI_SDIO_EVENT_IND_ID		 (HI_IND_BASE + 0x0016)

#define WSM_HI_AP_TRIGGER_PHY_UPDATE_ID		(HI_IND_BASE + 0x001e)

#if 0//(CFG_B2B_CASENUM==23)
#define WSM_HI_AP_SEND_PROBE_REP_IND_ID		(HI_IND_BASE + 0x001f)
#endif
/* MIB IDs */
#define WSM_MIB_ID_DOT11_STATION_ID		            0x0000	/* COM */ /* 4.1  dot11StationId */
#define WSM_MIB_ID_DOT11_MAX_TRANSMIT_LIFTIME       0x0001	/* PIF */ /* 4.2  dot11MaxtransmitMsduLifeTime */
#define WSM_MIB_ID_DOT11_MAX_RECEIVE_LIFETIME       0x0002	/* PIF */ /* 4.3  dot11MaxReceiveLifeTime */
#define WSM_MIB_ID_DOT11_SLOT_TIME		            0x0003	/* COM */ /* 4.4  dot11SlotTime */
#define WSM_MIB_ID_DOT11_GROUP_ADDRESSES_TABLE      0x0004	/* PIF */ /* 4.5  dot11GroupAddressesTable */
#define WSM_MIB_ID_DOT11_WEP_DEFAULT_KEY_ID	        0x0005	/* PIF */ /* 4.6  dot11WepDefaultKeyId */
#define WSM_MIB_ID_DOT11_CURRENT_TX_POWER_LEVEL     0x0006	/* COM */ /* 4.7  dot11CurrentTxPowerLevel */
#define WSM_MIB_ID_DOT11_RTS_THRESHOLD	            0x0007	/* PIF */ /* 4.8  dot11RTSThreshold */
#define WSM_MIB_ID_DOT11_TRANSMIT_RETRY_CNT		0x0008   /* COM *//* dot11TxRetryCnt */

#define WSM_MIB_ID_NON_ERP_PROTECTION	            0x1000	/* PIF */ /* 4.9  NonErpProtection */
#define WSM_MIB_ID_ARP_IP_ADDRESSES_TABLE	        0x1001	/* PIF */ /* 4.10 ArpIpAddressesTable */
#define WSM_MIB_ID_TEMPLATE_FRAME		            0x1002	/* PIF */ /* 4.11 TemplateFrame */
#define WSM_MIB_ID_RX_FILTER			            0x1003	/* PIF */ /* 4.12 RxFilter */
#define WSM_MIB_ID_BEACON_FILTER_TABLE	            0x1004	/* PIF */ /* 4.13 BeaconFilterTable */
#define WSM_MIB_ID_BEACON_FILTER_ENABLE	            0x1005	/* PIF */ /* 4.14 BeaconFilterEnable */
#define WSM_MIB_ID_OPERATIONAL_POWER_MODE	        0x1006	/* COM */ /* 4.15 OperationalPowerMode */
#define WSM_MIB_ID_BEACON_WAKEUP_PERIOD	            0x1007	/* PIF */ /* 4.16 BeaconWakeUpPeriod */
#define WSM_MIB_ID_RCPI_RSSI_THRESHOLD	            0x1009	/* PIF */ /* 4.17 RcpiRssiThreshold */
#define WSM_MIB_ID_STATISTICS_TABLE		            0x100A	/* PIF */ /* 4.18 StatisticsTable */
#define WSM_MIB_ID_IBSS_PS_CONFIG		            0x100B	/* COM */ /* 4.19 IbssPsConfig */
#define WSM_MIB_ID_COUNTERS_TABLE		            0x100C	/* PIF */ /* 4.20 CountersTable */
#define WSM_MIB_ID_BLOCK_ACK_INFO                   0x100D  /*      Test Purposes Only */
#define WSM_MIB_ID_BLOCK_ACK_POLICY		            0x100E	/* PIF */ /* 4.21 BlockAckPolicy */
#define WSM_MIB_ID_OVERRIDE_INTERNAL_TX_RATE	    0x100F	/* PIF */ /* 4.22 OverrideInternalTxRate */
#define WSM_MIB_ID_SET_ASSOCIATION_MODE	            0x1010	/* PIF */ /* 4.23 SetAssociationMode */
#define WSM_MIB_ID_UPDATE_EPTA_CONFIG_DATA	        0x1011	/* COM */ /* 4.24 UpdateEptaConfigData */
#define WSM_MIB_ID_SELECT_CCA_METHOD		        0x1012	/* COM */ /* 4.25 SelectCcaMethod */
#define WSM_MIB_ID_SET_UAPSD_INFORMATION	        0x1013	/* PIF */ /* 4.26 SetUpasdInformation */
#define WSM_MIB_ID_SET_AUTO_CALIBRATION_MODE	    0x1015	/* COM */ /* 4.27 SetAutoCalibrationMode  WBF00004073 */
#define WSM_MIB_ID_SET_TX_RATE_RETRY_POLICY	        0x1016	/* COM */ /* 4.28 SetTxRateRetryPolicy */
#define WSM_MIB_ID_SET_HOST_MSG_TYPE_FILTER	        0x1017	/* COM */ /* 4.29 SetHostMessageTypeFilter */

#define WSM_MIB_ID_P2P_FIND_INFO		            0x1018	/* 4.30 P2PFindInfo */
#define WSM_MIB_ID_P2P_PS_MODE_INFO		            0x1019	/* PIF */ /* 4.31 P2PPsModeInfo */

#define WSM_MIB_ID_SET_ETHERTYPE_DATAFRAME_FILTER   0x101A	/* PIF */ /* 4.32 SetEtherTypeDataFrameFilter */
#define WSM_MIB_ID_SET_UDPPORT_DATAFRAME_FILTER     0x101B	/* PIF */ /* 4.33 SetUDPPortDataFrameFilter */
#define WSM_MIB_ID_SET_MAGIC_DATAFRAME_FILTER       0x101C	/* PIF */ /* 4.34 SetMagicDataFrameFilter */

#define WSM_MIB_ID_P2P_DEVICE_INFO		            0x101D	/* COM */ /* 4.35 P2PDeviceInfo */

#define WSM_MIB_ID_SET_WCDMA_BAND		            0x101E	/* COM */ /* 4.36 SetWCDMABand */

#define WSM_MIB_ID_GRP_SEQ_COUNTER		            0x101F	/* PIF */ /* 4.37 GroupTxSequenceCounter */

#define WSM_MIB_ID_PROTECTED_MGMT_POLICY	        0x1020  /* PIF */ /* 4.38 Protected Management Frame policy */	/* 1021 4.39 SetHtProtection*/
#define WSM_MIB_ID_SET_HT_PROTECTION		        0x1021	/* PIF */ /* 4.39 SetHtProtection */

#define WSM_MIB_ID_GPIO_COMMAND		                0x1022	/* COM */ /* 4.40 GPIO Command */

#define WSM_MIB_ID_TSF_COUNTER		                0x1023	/* COM */ /* 4.41 TSF Counter Value */

//#define WSM_MIB_ID_USE_MULTI_TX_CONF_MSG	        0x1024	/* 4.42 UseMultiTxConfMessage */
#define WSM_MIB_ID_SET_MULTI_MSG                    0x1024  /* COM */ /* 4.42 UseMultiTxConfMessage */

#define WSM_MIB_ID_KEEP_ALIVE_PERIOD		        0x1025	/* PIF */ /* 4.43 Keep-alive period */

#define WSM_MIB_ID_DISABLE_BSSID_FILTER  	        0x1026	/* PIF */ /* 4.44 Ignore bss_id filtering in firmware */
#define WSM_MIB_ID_QUIET_INTERVAL_MARGIN	        0x1027	/* COM */ /* 4.45 margin in us (before the quiet interval) */
#define WSM_MIB_ID_ARP_KEEP_ALIVE_PERIOD		    0x1028	/* PIF */ /* 4.46 Keep-alive period */

#define WSM_MIB_ID_PSEUDO_RATE_CONFIG		        0x1029	/* COM */ /* 4.47 Pseudo Rate Info */

#define WSM_MIB_ID_MAC_ADDRESS_FILTERING            0x1030  /* PIF */ /* 4.48 Set Max Address Data Frame Filter */
#define WSM_MIB_ID_IPV4_ADDRESS_FILTERING           0x1031  /* PIF */ /* 4.49 Set IPv4 Address Data Frame Filter */
#define WSM_MIB_ID_IPV6_ADDRESS_FILTERING           0x1032  /* PIF */ /* 4.48 Set IPv6 Address Data Frame Filter */
#define WSM_MIB_ID_FORWARDING_OFFLOAD               0x1033  /* PIF */ /* 4.51 Frame forwarding offload enable */
#define WSM_MIB_ID_NS_IP_ADDRESSES_TABLE            0x1034  /* PIF */ /* 4.52 Set IPv6 Address for Neighbor solicitation reply */
#define WSM_MIB_ID_INACTIVITY_TIMER					0x1035  /* Mib to Enable Inactivity Timer WSM_MIB_ID_SET_INACTIVITY */

#define WSM_MIB_ID_ADDR_SMU                            0x1036

#define WSM_MIB_ID_ZERO_COUNTERS_TABLE              0x1037
#define WSM_MIB_ID_DBG_PRINT_TO_HOST                0x1038
#define WSM_MIB_ID_FW_CMD                			0x1039
#define WSM_MIB_ID_MAC_ADDRESS_FROM_EFUSE			0x103a
#define WSM_MIB_ID_SET_EFUSE_DATA					0x103b
#define WSM_MIB_ID_GET_DATA_FROM_EFUSE				0x103c
#define WSM_MIB_ID_SET_EFUSE_MAC					0x103d
#if SUPPORT_WOL
#define WSM_MIB_ID_SET_WOLEN						0x103e
#endif
#define WSM_MIB_ID_GET_ETF_RX_STATS					0x103f
#define WSM_MIB_ID_SET_EFUSE_DATA_ZHUANG			0x1040
#define WSM_MIB_ID_SMARTCONFIG_START				0x1041
#define WSM_MIB_ID_GET_EFUSE_CUR_STATUS				0x1042
#define WSM_MIB_ID_SET_DUTY_RATIO					0x1043
#define WSM_MIB_ID_GET_EFUSE_LAST_MAC				0x1044
#define WSM_MIB_ID_GET_EFUSE_FIRST_MAC				0x1045
#define WSM_MIB_ID_GET_TEMP_TX_REQ_ID				0x1046

#define WSM_MIB_ID_GET_RATE							0x1050

#define WSM_MIB_ID_GET_SIGMSTAR_256BITSEFUSE		0x1051
#define WSM_MIB_ID_SET_SIGMSTAR_256BITSEFUSE		0x1052

#define WSM_MIB_ID_GET_CHANNEL_IDLE					0x1053
#define WSM_MIB_ID_CHANNEL_TEST_START				0x1054
#define WSM_MIB_ID_GET_MONITOR_MAC_STATUS			0x1055
#define WSM_MIB_ID_GET_FIRST_BLOCK_FROM_EFUSE		0x1056
#define WSM_MIB_ID_GET_TX_POWER_STATUS				0x1057
#define WSM_MIB_ID_SET_RATE_TX_POWER				0x1058
#define WSM_MIB_ID_SET_BEACON_RATE					0x1059
#define WSM_MIB_ID_GET_CUR_MAX_RATE					0x105a
#define WSM_MIB_ID_GET_EFUSE_ALL_DATA				0x105b
#define WSM_MIB_ID_GET_CONFIG_TX_POWER				0x105c
#define WSM_MIB_ID_GET_CFO_PPM_CORRECTION_VALUE		0x105d
#define WSM_MIB_ID_GET_CCA_THRESHOLD				0x105e
#define WSM_MIB_ID_GET_RTS_DURATION					0x105f
#define WSM_MIB_ID_GET_RTS_THRESHOLD				0x1060
//#define WSM_MIB_ID_GET_NOISE_LEVEL					0x1061
#define WSM_MIB_ID_GET_SNR							0x1062
#define WSM_MIB_ID_SET_TIM							0x1063
#define WSM_MIB_ID_GET_TIM							0x1064
#define WSM_MIB_ID_SET_PRE_COMPENSATION				0x1066

#ifdef CFG_B2B_SIMU
#define WSM_MIB_ID_SET_CTSRTS_MODE					0x1053
#define WSM_MIB_ID_SET_PACKAGE_POLICY				0x1054
#define WSM_MIB_ID_SET_DESCR_POLICY					0x1055
#define WSM_MIB_ID_SET_RATE_TABLE_POLICY			0x1056
#define WSM_MIB_ID_SET_BA_WINDOWSIZE_POLICY			0x1057
#define WSM_MIB_ID_SET_BA_MAP_POLICY				0x1058
#define WSM_MIB_ID_SET_ABORT_TTCS_POLICY			0x1059
#define WSM_MIB_ID_SET_REGISTER_FUNCTION_POLICY		0x1060
#define WSM_MIB_ID_SET_DISABLE_PHY_RX				0x1061
#define WSM_MIB_ID_SET_HE_TRIGGER_POLICY			0x1062
#define WSM_MIB_ID_SET_HE_AP_INFO			    	0x1063
#define WSM_MIB_ID_SET_HE_STA_INFO			    	0x1064
#endif//CFG_B2B_SIMU
#define WSm_MIB_ID_GET_WIN_TXPOWER  				0x1065
#define WSM_MIB_ID_SET_TEMP_DCXO_TABLE				0x1068

#define WSM_MIB_ID_TX_LATENCY_L2                    0x106b /*Add for oceanus requirement, try to keep the same ID across chipsets*/

#define WSM_MIB_ID_TX_TXBW20_USE_20UL               0x106c //oceanus 20U/L replace 20M
#define WSM_MIB_ID_TX_TARGET_POWER_CONFIG           0x106d //oceanus 使用配置文件：set_rate_power.txt 调整发送功率
#define WSM_MIB_ID_TX_HOST_CTRL_DELTAGAIN_AND_TPC	0x106e
#define WSM_MIB_ID_TARGET_POWER_THRESHOLD			0x106f	//REDUCE_TX_POWER_CONSUMPTION max tx power =15dBm
#define WSM_MIB_ID_REDUCE_TX_RX_POWER_CONSUMPTION	0x1070 //tx rx power consumption
#define WSM_MIB_ID_USR_TX_DELTA_GAIN_CONFIG 	    0x1071 //set user tx delta gain into fw

#define WSM_MIB_ID_GET_L1_INFO              	    0x1078


#define WSM_MIB_ID_SET_CHANNEL_MAX_POWER	        0x1079
#define WSM_MIB_ID_GET_PDET_MEAS_POWER_AND_NUM	    0x107a //linux 整机校准获取 Measuer_power && Measure_num
#define WSM_MIB_ID_SET_EFUSE_TEMP				    0x107b //临时配置efuse数据
#define WSM_MIB_ID_SET_CALC_DELTAGAIN_BY_K_VALUE    0x107c //启动delta gain计算，根据k值计算5G delta gain
#define WSM_MIB_ID_SET_POWER_DELTA					0x107d //再默认发送功率基础上补一个delta


#define WSM_MIB_ID_SET_KEY_DATA						0x2000
/*used for HE Sta MIB*/
#define WSM_MIB_ID_HE_SET_MAC_TX_TIMEOUT			0x2001
#define WSM_MIB_ID_HE_SET_BSS_COLOR			        0x2002
#define WSM_MIB_ID_HE_SET_SR_OBSS_PD			    0x2003
#define WSM_MIB_ID_HE_TB_RESP_HTC_SET			    0x2004

/*used for test*/
#define WSM_MIB_ID_MAC_RESET						0x3000
#define WSM_MIB_ID_TWT_INFO							0x3001

/* Desired scan mode (relevant for beacon measurements only)*/
#define WSM_SCAN_MODE_PASSIVE		   0	/*passive */
#define WSM_SCAN_MODE_ACTIVE		    1	/* active */
#define WSM_SCAN_MODE_PSSV_PILOT		2	/*passive pilot */
#define WSM_SCAN_MODE_STA_SELECTED	      3	/* STA selected */

/* Supported bands */
#define WSM_BAND24			      0
#define WSM_BAND5			       1

#define WSM_BANDS			       2

/* Types of Scans supported */
#define WSM_SCAN_TYPE_FG			0
#define WSM_SCAN_TYPE_BG			1
#define WSM_SCAN_TYPE_AUTO		      2

/* Scan Flags Definitions */
#define WSM_SCAN_F_FORCED_BACKGROUND	(1 << 0)
#define WSM_SCAN_F_SPLIT_SCAN           (1 << 1)
#define WSM_SCAN_F_PREAMBLE_TYPE        (1 << 2)	/* 0:Long Preamble 1:Short Preamble*/
#define WSM_SCAN_F_11N_MODE             (1 << 3)	/* 0:Mixed Mode 1:Greenfield Mode*/
#define WSM_SCAN_F_USE_MAC_ADDR_1       (1 << 4)	/* 1:use MAC Address 1 */

/* Operation mode of the station */
#define WSM_MODE_IBSS			   0
#define WSM_MODE_BSS			    1

/* Preamble Type */
#define WSM_PREAMBLE_LONG		       0
#define WSM_PREAMBLE_SHORT		      1	/* Long for 1Mbps */
#define WSM_PREAMBLE_SHORT_LONG12	       2	/* Long for 1Mbps & 2Mbps */

/* Power Management Mode */
#define WSM_PM_MODE_ACTIVE		      0
#define WSM_PM_MODE_PS			  1
#define WSM_PM_MODE_UNDETERMINED		2
#define WSM_PM_F_FAST_PSM_ENABLE			0x80

/* MIC key type */
#define WSM_MIC_KEY_PAIRWISE		    0
#define WSM_MIC_KEY_GROUP		       1

#ifndef WSM_KEY_TYPE_WEP_DEFAULT
/* Encryption Key Type */
#define WSM_KEY_TYPE_WEP_DEFAULT		0
#define WSM_KEY_TYPE_WEP_PAIRWISE	       1
#define WSM_KEY_TYPE_TKIP_GROUP		 2
#define WSM_KEY_TYPE_TKIP_PAIRWISE	      3
#define WSM_KEY_TYPE_AES_GROUP		  4
#define WSM_KEY_TYPE_AES_PAIRWISE	       5
#define WSM_KEY_TYPE_WAPI_GROUP		 6
#define WSM_KEY_TYPE_WAPI_PAIRWISE	      7
#define WSM_KEY_TYPE_IGTK_GROUP		 8
#endif //WSM_KEY_TYPE_WEP_DEFAULT

/* Transmission Queue Types */
#define WSM_QUEUE_ID_BESTEFFORT		 0
#define WSM_QUEUE_ID_BACKGROUND		 1
#define WSM_QUEUE_ID_VIDEO		      2
#define WSM_QUEUE_ID_VOICE		      3

#define WSM_QUEUE_ID_2ND_CHAN_FLAG    0x80

/* Transmission HT Parameters */
#define WSM_TX_HT_FF_NON_HT		     0
#define WSM_TX_HT_FF_MIXED		      1
#define WSM_TX_HT_FF_GREENFIELD		 2
#define WSM_TX_HT_FF_MASK		       3
#define WSM_TX_HT_STBC_BIT		      7
#define WSM_TX_HT_STBC			  (1 <<  WSM_TX_HT_STBC_BIT)
#define WSM_TX_HT_AGGREGATION		   (1 << 16)
#define WSM_TX_HT_AGGR_FIRST		    (1 << 17)
#define WSM_TX_HT_AGGR_LAST		     (1 << 18)

/* Transmission Flags */
#define WSM_TX_F_FIRST_TX_EXPIRE		0
#define WSM_TX_F_TX_REQUEST_EXPIRE	      1
#define WSM_TX_F_TX_REQUEST_EXPIRE_MASK	 (1 << 0)
#define WSM_TX_F_PTA_PRIORITY_MASK	      (7 << 1)
#define WSM_TX_F_PTA_PRIORITY_OFFSET	    (1)

/* Transmission Confirmation Flags */
#define WSM_TXC_F_AGGREGATED		   (1 << 0)
#define WSM_TXC_F_AP_NORMAL		    (0 << 2)
#define WSM_TXC_F_AP_NOACK		     (1 << 2)
#define WSM_TXC_F_AP_NOEXPLICIT		(2 << 2)
#define WSM_TXC_F_AP_BLOCKACK		  (3 << 2)
#define WSM_TXC_F_AP_MASK		      (3 << 2)
#define WSM_TXC_F_TXOP_EXTENDED		(1 << 4)
#define WSM_TXC_F_MORE_TXC_FOR_MULTI	   (1 << 5)
#define WSM_TXC_F_TX_RESUME_PRESENT	  (1 << 6)
#define WSM_TXC_F_TX_NEED_CONFIRM  	(1 << 7)
#define WSM_TXC_F_TX_NEED_RATE_CONFIRM  	(1 << 8)

#define WSM_TX_QUEUE_ID_MASK                        0x03
#define WSM_TX_SET_PEER_ID_IN_QUEUEID(_p_qid,_pid)    ( *(p_qid) |= (((_pid)&0x3F)<<2) )
#define WSM_TX_GET_PEER_ID_FROM_QUEUEID(_qid)       ( ((_qid)&0xFC)>>2  )

/* ACK frame policy */
#define WSM_ACKPLCY_NORMAL		      0
#define WSM_ACKPLCY_TXNOACK		     1
#define WSM_ACKPLCY_BLCKACK		     2	/* Block ACK */

/* Privacy Key ID Values */
#define WSM_PRIVKEY_ID0			 0
#define WSM_PRIVKEY_ID1			 1
#define WSM_PRIVKEY_ID2			 2
#define WSM_PRIVKEY_ID3			 3

/* Frame Template Type */
#define WSM_TMPLT_PRBREQ			0	/* Probe request frame */
#define WSM_TMPLT_BCN			   1	/* Beacon frame */
#define WSM_TMPLT_NULL			  2	/* NULL data frame */
#define WSM_TMPLT_QOSNUL			3	/* QOS NULL data frame */
#define WSM_TMPLT_PSPOLL			4	/* PS-Poll frame */
#define WSM_TMPLT_PRBRES			5	/* Probe response frame */
#define WSM_TMPLT_ARP		     	6	/* ARP response frame */
#define WSM_TMPLT_NA				7   /* Neighbor acknowledgement frame */

/* 4.15 Operational Power Mode of the WLAN device */
#define WSM_OP_POWER_MODE_ACTIVE		0	/* active powered state */
#define WSM_OP_POWER_MODE_DOZE		  1	/* low power mode */
#define WSM_OP_POWER_MODE_QUIESCENT	     2	/* lowest power state */
#define WSM_OP_POWER_MODE_MASK		  0xF	/* Power mode mask */

/* Beacon Filter Enable */
#define WSM_BEACON_FILTER_DISABLE     0
#define WSM_BEACON_FILTER_ENABLE      1
#define WSM_BEACON_FILTER_AUTO_ERP    2

/* Block Ack Agreement Modes */
#define WSM_BA_MODE_REMOVE		      0
#define WSM_BA_MODE_HTI			 1
#define WSM_BA_MODE_COMPRESSED		  2

#ifndef WSM_STATUS_SUCCESS
/* Status of an Operation */
#define WSM_STATUS_SUCCESS		      0
#define WSM_STATUS_FAILURE		      1
#define WSM_INVALID_PARAMETER		   2
#define WSM_ACCESS_DENIED		       3
#define WSM_STATUS_DECRYPTFAILURE	       4
#define WSM_STATUS_MICFAILURE		   5
#define WSM_STATUS_RETRY_EXCEEDED	       6
#define WSM_STATUS_TX_LIFETIME_EXCEEDED	 7
#define WSM_STATUS_LINK_LOST		    8
#define WSM_STATUS_NO_KEY_FOUND		 9
#define WSM_STATUS_JAMMER_DETECTED	     10
#define WSM_REQUEUE			    11
#define WSM_STATUS_UNENCRYPTEDFAILURE	  12
#define WSM_STATUS_REFUSED	  			13
#define WSM_STATUS_NOEFFECT				14

#endif //WSM_STATUS_SUCCESS

/* Receive Indication (WSM_HI_RX_IND_S) Flags definitions */
#define WSM_RI_FLAGS_UNENCRYPTED		    0
#define WSM_RI_FLAGS_WEP_ENCRYPTED	        1
#define WSM_RI_FLAGS_TKIP_ENCRYPTED	        2
#define WSM_RI_FLAGS_AES_ENCRYPTED	        3
#define WSM_RI_FLAGS_WAPI_ENCRYPTED	        4
#define WSM_RI_FLAGS_IGTK_ENCRYPTED	        5
#define WSM_RI_FLAGS_ENCRYTION_MASK         0x7
#define WSM_RI_FLAGS_AGGR		        (1 << 3)
#define WSM_RI_FLAGS_AGGR_START		    (1 << 4)
#define WSM_RI_FLAGS_AGGR_END		    (1 << 5)
#define WSM_RI_FLAGS_DEFRAG		        (1 << 6)
#define WSM_RI_FLAGS_BEACON		        (1 << 7)
#define WSM_RI_FLAGS_STA_TIM_BIT_PRESENT    (1 << 8)
#define WSM_RI_FLAGS_MULTI_BIT_TIM	    (1 << 9)
#define WSM_RI_FLAGS_BCN_PR_SSID_MATCH	(1 << 10)
#define WSM_RI_FLAGS_BSSID_MATCH        (1 << 11)
#define WSM_RI_FLAGS_UNUSED	            (1 << 12)
#define WSM_RI_FLAGS_IN_MEASUREMENT	    (1 << 13)
#define WSM_RI_FLAGS_HT_FRAME		    (1 << 14)
#define WSM_RI_FLAGS_WITH_STBC		    (1 << 15)
#define WSM_RI_FLAGS_A1_STA_MATCH	    (1 << 16)
#define WSM_RI_FLAGS_A1_GROUP		    (1 << 17)
#define WSM_RI_FLAGS_A1_BROADCAST	    (1 << 18)
#define WSM_RI_FLAGS_ENC_GROUP_KEY	    (1 << 19)
#define WSM_RI_FLAGS_ENC_KEY_IBSS_KEY	 (1 << 20)
#define WSM_RI_FLAGS_CHKSUM_ERROR       (1<<21)
#define WSM_RI_FLAGS_BW_40M              (1 << 22)
#define WSM_RI_FLAGS_PROCESS_EAP		( 1 << 23)	
#define WSM_RI_FLAGS_SHORT_GI            (1 << 24)
#define WSM_RI_SET_PEER_ID_IN_FLAGS(_pf,_sta_id)    ( (*_pf) |= (((_sta_id)&0xF)<<25) )
#define WSM_RI_GET_PEER_ID_FROM_FLAGS(_f)           ( (((_f)&(0xF<<25))>>25) )
#define WSM_RI_FLAGS_8023_FRAME			  (1<<30)
#define WSM_RI_FLAGS_RX_FILTER_MSG        (1<<29)

/* Types for an Event Indication */
#define WSM_EVENT_IND_ERROR		            0
#define WSM_EVENT_IND_BSSLOST		        1
#define WSM_EVENT_IND_BSSREGAINED	        2
#define WSM_EVENT_IND_RADAR		            3
#define WSM_EVENT_IND_RCPI_RSSI             4
#define WSM_EVENT_IND_BT_INACTIVE           5
#define WSM_EVENT_IND_BT_ACTIVE             6
#define WSM_EVENT_IND_PS_MODE_ERROR         7
#define WSM_EVENT_IND_PAS_EVENT             8
#define WSM_EVENT_IND_INACTIVITY            9

/* Used in PsModeError Event indication */
#define WSM_PS_ERROR_NO_ERROR	                    0
#define WSM_PS_ERROR_AP_NOT_RESP_TO_POLL	        1
#define WSM_PS_ERROR_AP_NOT_RESP_TO_UAPSD_TRIGGER   2
#define WSM_PS_ERROR_AP_SENT_UNICAST_IN_DOZE        3


/* Measurement Types */
#define WSM_MEASURE_TYPE_CHANNEL_LOAD	    0
#define WSM_MEASURE_TYPE_NOISE_HISTOGRAM	1
#define WSM_MEASURE_TYPE_BEACON		        2
#define WSM_MEASURE_TYPE_STAT_STATISTICS	3
#define WSM_MEASURE_TYPE_LINK_MEASUREMENT   4

#define WSM_MAX_NUM_SSIDS_IN_SCAN	        2

/* Start Modes */
#define WSM_START_MODE_MINIAP		        0
#define WSM_START_MODE_P2P_GO		        1
#define WSM_START_MODE_P2P_DEVICE	        2   /* CW1200 */
#define WSM_START_MODE_GENERIC_CHANNEL	    2   /* CW1250 */
#define WSM_START_MODE_MASK	                0x03
#define WSM_START_MODE_F__USE_MAC_ADDR_1    (1 << 4) /* 1:use MAC Address 1 */
#define WSM_START_MODE_F__P2P_LISTEN        (1 << 6) /* 1:only accept P2P Probe request */

/* Enable /Disable Beaconing*/
#define WSM_START_BEACONING		        1
#define WSM_STOP_BEACONING		        0

/*Update-IE Flags*/
#define WSM_UPDATE_IE_BCN		        0x0001
#define WSM_UPDATE_IE_PROB_RSP		    0x0002
#define WSM_UPDATE_IE_PROB_REQ		    0x0004

/*protected management frame policy flags */
#define WSM_PROT_MGMT_ENABLE		        (1 << 0)
#define WSM_PROT_MGMT_UNPROT_ALLOWED	    (1 << 1)
#define WSM_PROT_MGMT_NO_ENCR_FOR_AUTH_FRAMES (1 << 2)

/* Join Flags */
#define WSM_JOIN_F_UNSYNCHRONIZED_LINK	    0x01    /* CW1200 */
#define WSM_JOIN_F_AMP_MODE	                0x01    /* CW1250 */
#define WSM_JOIN_F_P2PGO_BSS		        0x02
#define WSM_JOIN_F_FORCE_JOIN		        0x04
#define WSM_JOIN_F_EPTA_PRIORITY_FOR_PROBE  0x08
#define WSM_JOIN_F_USE_MAC_ADDR_1           (1 << 4) /* 1:use MAC Address 1 */
#define WSM_JOIN_F_WITH_COMPLETE_IND        0x20

/* Reset Flags */
#define WSM_RESET_F_SET_DEFAULT_MIB 	    0x01
#define WSM_RESET_F_STOP_ALL_INTERFACES     0x02    /* CW1250 */

/* Set BSS-Parameters Flags */
#define WSM_SET_BSS_F_BEACON_LOST_COUNT_ONLY    0x01

/* Types for an Debug indication Events (WSM_HI_DEBUG_IND_ID) */
#define WSM_DEBUG_IND_EPTA_RT_STATS     0
#define WSM_DEBUG_IND_EPTA_NRT_STATS    1
#define WSM_DEBUG_IND_EPTA_DBG_INFO     2
#define WSM_DEBUG_IND_PS_DBG_INFO       3
#define WSM_DEBUG_IND_PAS_DBG_INFO      4
#define WSM_DEBUG_IND_TEMP              5
#define WSM_DEBUG_IND_CPU_PROFILING     6

#define WSM_LEGACY_MULTI_TX_CNF_ENABLE      (1<<0)
#define WSM_MULTI_TX_CNF_ENABLE             (1<<1)
#define WSM_MULTI_RX_IND_ENABLE             (1<<2)

#define WSM_TX_RESUME_MULTICAST_ON_INTERFACE(_if_f,_if_id)    (((_if_f)&(0x01<<(_if_id)))!= 0)
#define WSM_TX_RESUME_UNMAPPED_ON_INTERFACE(_if_f,_if_id)     (((_if_f)&(0x02<<(_if_id)))!= 0)
#define WSM_TX_RESUME_MAPPED_PEER(_p_f,_p_id)                 (((_p_f)&(0x01<<(_p_id)))!= 0)

/* Map-Link Flags */
#define WSM_MAP_LINK_F_UNMAP            0x01

/* = == ================================================================= */
/* Structures							   */
/* = == ================================================================= */

/***********************************************************************
 * WSM MIB DEFINITIONS                                                 *
 ***********************************************************************/

/*
 * 4.5 dot11GroupAddressesTable
 */
#define WSM_MAX_GRP_ADDRTABLE_ENTRIES       8

typedef struct WSM_MIB_GRP_ADDR_TABLE_S
{
    uint32     Enable;
    uint32     NumOfAddresses;
    D0_ADDRESS AddressList[WSM_MAX_GRP_ADDRTABLE_ENTRIES];
}WSM_MIB_GRP_ADDR_TABLE;

/*
 * 4.6 dot11WepdefaultKeyId
 */
typedef struct WSM_MIB_WEP_DEFAULT_KEY_ID_S
{
    uint8     WepDefaultKeyId;
    uint8     Reserved[3];
}WSM_MIB_WEP_DEFAULT_KEY_ID;

/*
 * 4.10 ArpIpAddressesTable
 */
typedef struct WSM_MIB_ARP_IP_ADDR_TABLE_S
{
    uint32     Enable;
    uint8      Ipv4Address[4];
}WSM_MIB_ARP_IP_ADDR_TABLE;

/*
 * 4.11 TemplateFrame
 */
#define WSM_MAX_TEMPLATE_FRAME_SIZE     1024

typedef struct WSM_MIB_TEMPLATE_FRAME_S
{
    uint8   FrameType;
    uint8   Rate;
    uint16  FrameLength;
    uint32  Frame[WSM_MAX_TEMPLATE_FRAME_SIZE/4];
}WSM_MIB_TEMPLATE_FRAME;

/*
 * 4.13 BeaconFilterTable
 */
#define BEACON_IE_F_CHANGED             (1<<0)
#define BEACON_IE_F_NO_LONGER_PRESENT   (1<<1)
#define BEACON_IE_F_APPEARED            (1<<2)
#define BEACON_IE_MATCH_COUNT_SHIFT     (4)

typedef struct WSM_IE_TABLE_S
{
    uint8  IeId;
    uint8  ActionFlags;        /* Bits 7:4 = Match Data byte count */
    uint8  Oui[3];             /* Only applicable to IE 221        */
    uint8  MatchData[3];       /*  "       "       "  "  "         */
}WSM_IE_TABLE;

typedef struct WSM_MIB_BCN_FILTER_TABLE_S
{
    uint32        NumOfInfoElmts;
    WSM_IE_TABLE  IeTable[4];
}WSM_MIB_BCN_FILTER_TABLE;

/*
 *  4.14 BeaconFilterEnable
 */
#define WSM_BEACON_FILTERING_DISABLE  0
#define WSM_BEACON_FILTERING_ENABLE   1

typedef struct WSM_MIB_BCN_FILTER_ENABLE_S
{
    uint32  Enable;
    uint32  BcnCount;
}WSM_MIB_BCN_FILTER_ENABLE;

/*
 * 4.16 BeaconWakeUpPeriod
 */
typedef struct WSM_MIB_BEACON_WAKEUP_PERIOD_S
{
    uint8  NumBeaconPeriods;
    uint8  Reserved;
    uint16 ListenInterval;
}WSM_MIB_BEACON_WAKEUP_PERIOD;

/*
 * 4.17 RcpiRssiThreshold
 */
typedef struct WSM_MIB_RCPI_RSSI_THRESHOLD_S
{
    uint8   RssiRcpiMode;
    uint8   LowerThreshold;
    uint8   UpperThreshold;
    uint8   RollingAverageCount;
}WSM_MIB_RCPI_RSSI_THRESHOLD;

/*
 * 4.18 StatisticsTable
 */
typedef struct WSM_MIB_STATS_TABLE_S
{
    uint16  LatestSnr;
    uint8   LatestRcpi;
    sint8   LatestRssi;
}WSM_MIB_STATS_TABLE;

/*
 * 4.20 CountersTable
 */
/* Per-IF counters */
typedef struct WSM_MIB_COUNT_TABLE_S
{
    uint32  countRxDecryptionFailures;
    uint32  countRxMicFailures;
    uint32  countRxNoKeyFailures;
    uint32  countTxMulticastFrames;
    uint32  countTxFramesSuccess;
    uint32  countTxFrameFailures;
    uint32  countTxFramesRetried;
    uint32  countTxFramesMultiRetried;
    uint32  countRxFrameDuplicates;
    uint32  countAckFailures;
    uint32  countRxMulticastFrames;

    /* 11w counters */
    uint32  countRxCMACICVErrors;
    uint32  countRxCMACReplays;
    uint32  countRxMgmtCCMPReplays;
    uint32  countRxBIPMICErrors;

}WSM_MIB_COUNT_TABLE;

/* Common counters */
typedef struct WSM_COMMON_MIB_COUNT_TABLE_S
{
    uint32  countPlcpErrors;
    uint32  countFcsErrors;
    uint32  countTxPackets;
    uint32  countRxPackets;
    uint32  countRxPacketErrors;
    uint32  countRtsSuccess;
    uint32  countRtsFailures;
    uint32  countRxFramesSuccess;
}WSM_MIB_COMMON_COUNT_TABLE;

typedef struct WSM_MIB_HE_OBSS_PD_S {
	bool enable;
	u8 sr_ctrl;
	u8 non_srg_max_offset;
	u8 min_offset;
	u8 max_offset;
	u8 bss_color_bitmap[8];
	u8 partial_bssid_bitmap[8];
}WSM_MIB_HE_OBSS_PD;

/**
 * struct HE_BSS_COLOR_S - AP settings for BSS coloring
 *
 * @color: the current color.
 * @enabled: HE BSS color is used
 * @partial: define the AID equation.
 */
typedef struct WSM_MIB_HE_BSS_COLOR_S {
	u8 color;
	bool enabled;
	bool partial;
}WSM_MIB_HE_BSS_COLOR;


/*
 * 4.21 BlockAckPolicy
 */
typedef struct WSM_MIB_BLOCK_ACK_POLICY_S
{
    uint8   BlockAckTxTidPolicy;
    uint8   Reserved1;
    uint8   BlockAckRxTidPolicy;
    uint8   Reserved2;
}WSM_MIB_BLOCK_ACK_POLICY;

/*
 * 4.22 OverrideManagementRate
*/
typedef struct WSM_MIB_OVERRIDE_INT_RATE_S
{
    uint8 InternalTxRate;
    uint8 NonErpInternalTxRate;
    uint8 Reserved[2];
} WSM_MIB_OVERRIDE_INT_RATE;

/*
 * 4.23 SetAssociationMode
*/
#define WSM_SAM_F_PREAMBLE_ENABLE         (1<<0)
#define WSM_SAM_F_MIXED_GREEN_ENABLE      (1<<1)
#define WSM_SAM_F_BASICRATESET_ENABLE     (1<<2)
/* WBF00003660 */
#define WSM_SAM_F_MPDUSTARTSPACING_ENABLE (1<<3)
#define WSM_SAM_MIXED_MODE                 0
#define WSM_SAM_GREENFIELD_MODE            1

typedef struct WSM_MIB_SET_ASSOCIATION_MODE_S
{
    uint8    Flags;
    uint8    PreambleType;
    uint8    MixedOrGreenfieldType;
    uint8    MpduStartSpacing;  /* WBF00003660*/
    uint32   BasicRateSet;
}WSM_MIB_SET_ASSOCIATION_MODE;

/*
 * 4.24 UpdateEptaConfigData (updated for WBF00003406)
*/
typedef struct WSM_MIB_UPDATE_EPTA_CONFIG_DATA_S
{
    uint32 EnablePta;
    uint32 BluetoothQuality;
    uint32 SubscribeBtEvent;
    uint32 PtaDebugCommand;
    uint32 Reserved;
}WSM_MIB_UPDATE_EPTA_CONFIG_DATA;


/*
 * 4.25 SelectCcaMethod
*/
typedef struct WSM_MIB_SELECT_CCA_METHOD_S
{
    uint8 CcaMethod;
    uint8 Reserverd[3];
}WSM_MIB_SELECT_CCA_METHOD;


/*
 * 4.26 SetUapsdInformation
*/

#define WSM_SUI_F_TRIGGER_ACS_MASK        (0x000F)
#define WSM_SUI_F_DELIVERY_ACS_MASK       (0x0F00)
#define WSM_SUI_DELIVERY_ACS_SHIFT         8
#define WSM_SUI_F_PSEUDO_UAPSD_ENABLE     (0x0010)
#define WSM_SUI_F_DONT_APPEND_PSPOLL      (0x0020)

typedef struct WSM_MIB_SET_UAPSD_INFORMATION_S
{
    uint16 UapsdFlags;
    uint16 MinAutoTriggerInterval;
    uint16 MaxAutoTriggerInterval;
    uint16 AutoTriggerStep;
}WSM_MIB_SET_UAPSD_INFORMATION;


/*
 * 4.28 SetTxRateRetryPolicy
*/

/* Number of Tx Rate Retry policies */
#define WSM_MIB_NUM_TX_RATE_RETRY_POLICIES  32       // hs_attn: default is 8

typedef struct WSM_MIB_TX_RATE_RETRY_POLICY_S
{
    uint8  PolicyIndex;
    uint8  ShortRetryCount;
    uint8  LongRetryCount;
    uint8  PolicyFlags;
    uint8  RateRecoveryCount;
    uint8  Reserved[3];
    uint32 RateCountIndices_07_00;
    uint32 RateCountIndices_15_08;
    uint32 RateCountIndices_23_16;
}WSM_MIB_TX_RATE_RETRY_POLICY;

typedef struct WSM_MIB_SET_TX_RATE_RETRY_POLICY_S
{
    uint8                         NumTxRatePolicies;
    uint8                         Reserved[3];
    WSM_MIB_TX_RATE_RETRY_POLICY  TxRateRetryPolicy[1];
}WSM_MIB_SET_TX_RATE_RETRY_POLICY;

/*
 * 4.29 SetHostMessageTypeFilter
*/
typedef struct WSM_MIB_SET_HOST_MSG_TYPE_FILTER_S
{
    uint16  FrameCtrlFilterMask;
    uint16  FrameCtrlFilterValue;
}WSM_MIB_SET_HOST_MSG_TYPE_FILTER;


/*
 * 4.30 P2PFindInfo
*/
typedef struct WSM_MIB_P2P_FIND_INFO_S
{
    uint8   Band;
    uint8   Reserved;
    uint16  ListenChannel;
    uint8   P2pMinDiscoverableTime;
    uint8   P2pMaxDiscoverableTime;
    uint8   MaxTransmitRate;
    uint8   ProbeDelay;
    uint16  FindTimeOut;
    uint8   NumProbs;
    uint8   NumChannels;
    /* followed by

    CHANNEL SocialChannels[NumOfChannels];
    */
}WSM_MIB_P2P_FIND_INFO;

/*
 * 4.31 P2PPsModeInfo
*/
typedef struct WSM_MIB_P2P_PS_MODE_INFO_S {
    uint8 OppPsCTWindow;
    uint8 Count;
    uint8 Reserved;
    uint8  DtimCount;
    uint32 Duration;
    uint32 Interval;
    uint32 StartTime;
} WSM_MIB_P2P_PS_MODE_INFO;

#ifndef WSM_MAX_FILTER_ELEMENTS
// Data Frame Filter Support
#define WSM_MIB_DATA_FRAME_FILTERMODE_DISABLED      0
#define WSM_MIB_DATA_FRAME_FILTERMODE_FILTEROUT     1
#define WSM_MIB_DATA_FRAME_FILTERMODE_FILTERIN      2
#define WSM_MAX_FILTER_ELEMENTS                     4
#endif //WSM_MAX_FILTER_ELEMENTS
/*
 * 4.32 SetEtherTypeDataFrameFilter WO
*/

typedef struct WSM_MIB_ETHERTYPE_DATA_FRAME_FILTER_S
{
    uint8  FilterMode;
    uint8  Reserved;
    uint16 EtherType;
} WSM_MIB_ETHERTYPE_DATA_FRAME_FILTER;

typedef struct WSM_MIB_ETHERTYPE_DATA_FRAME_FILTER_SET_S
{
    uint8                               NrFilters;
    uint8                               Reserved[3];
    WSM_MIB_ETHERTYPE_DATA_FRAME_FILTER EtherTypeFilter[WSM_MAX_FILTER_ELEMENTS];
} WSM_MIB_ETHERTYPE_DATA_FRAME_FILTER_SET;

/*
 * 4.33 SetUDPPortDataFrameFilter - WO
*/

typedef struct WSM_MIB_UDPPORTS_DATA_FRAME_FILTER_S
{
    uint8  FilterMode;
    uint8  IsSrcPort;
    uint16 UDPPort;
}WSM_MIB_UDPPORTS_DATA_FRAME_FILTER;

typedef struct WSM_MIB_UDPPORTS_DATA_FRAME_FILTER_SET_S
{
    uint8                               NrFilters;
    uint8                               Reserved[3];
    WSM_MIB_UDPPORTS_DATA_FRAME_FILTER  UDPPortsFilter[WSM_MAX_FILTER_ELEMENTS];
}WSM_MIB_UDPPORTS_DATA_FRAME_FILTER_SET;

/*
 * 4.34 SetMagicDataFrameFilter - WO
*/

#define WSM_MAX_MAGIC_PATTERN_LENGTH                32
typedef struct WSM_MIB_MAGIC_DATA_FRAME_FILTER_S
{
    uint8 FilterMode;
    uint8 Offset;                       // offset from the end of 802.11 header
    uint8 MagicPatternLength;
    uint8 Reserved;
    uint8 MagicPattern[WSM_MAX_MAGIC_PATTERN_LENGTH];
}WSM_MIB_MAGIC_DATA_FRAME_FILTER;

/*
 * 4.35 P2PDeviceInfo
*/

typedef struct P2P_DEVICE_TYPE_S
{
    uint16  CategoryId;
    uint8   Oui1_2[2];
    uint8   Oui3_4[2];
    uint16  SubCategoryId;
}P2P_DEVICE_TYPE;

typedef struct WSM_MIB_P2P_DEVICE_INFO_S
{
    P2P_DEVICE_TYPE  PrimaryDevice;
    uint8            Reserved1[3];
    uint8            DevNameSize  ;
    uint8            LocalDevName[D11_MAX_SSID_LEN] ;
    uint8            Reserved2[3] ;
    uint8            NumSecDevSupported;
    P2P_DEVICE_TYPE  SecondaryDevices[1]  ;
   /*Further Secondary Device Information should follow*/
}WSM_MIB_P2P_DEVICE_INFO;


/*
 * 4.36 SetWCDMABand - WO
*/
typedef struct WSM_MIB_WCDMA_BAND_S
{
    uint8 WCDMA_Band;
    uint8 Reserved[3];
}WSM_MIB_WCDMA_BAND;


/*
 * 4.37 GroupTxSequenceCounter - RO
*/
typedef struct WSM_MIB_GROUP_SEQ_COUNTER_S
{
    uint32 Bits_47_16 ;
    uint16 Bits_15_00 ;
    uint16 Reserved   ;
}WSM_MIB_GROUP_SEQ_COUNTER;

#define WSM_GPIO_COMMAND_SETUP    0
#define WSM_GPIO_COMMAND_READ     1
#define WSM_GPIO_COMMAND_WRITE    2
#define WSM_GPIO_COMMAND_RESET    3
#define WSM_GPIO_ALL_PINS         0xFF

/*
 * 4.39 SetHtProtection - WO
*/
#define WSM_DUAL_CTS_PROT_ENB             (1 << 0)
#define WSM_NON_GREENFIELD_STA_PRESENT    (1 << 1)
#define WSM_HT_PROT_MODE__NO_PROT         (0 << 2)
#define WSM_HT_PROT_MODE__NON_MEMBER      (1 << 2)
#define WSM_HT_PROT_MODE__20_MHZ          (2 << 2)
#define WSM_HT_PROT_MODE__NON_HT_MIXED    (3 << 2)
#define WSM_LSIG_TXOP_PROT_FULL           (1 << 4)
#define WSM_LARGE_L_LENGTH_PROT           (1 << 5)

/*
 * 4.40 GPIO Command - R/W
*/
typedef struct WSM_MIB_GPIO_COMMAND_S
{
    uint8  GPIOCommand;
    uint8  Pin;
    uint16 Config;
}WSM_MIB_GPIO_COMMAND;

/*
 * 4.41 TSFCounter -  RO
*/
typedef struct WSM_MIB_TSF_COUNTER_S
{
    uint32 TSFCounterlo;
    uint32 TSFCounterhi;
} WSM_MIB_TSF_COUNTER;


/*
 * Block Ack Table - For Test Purposes Only
 */
typedef struct WSM_MIB_BLOCK_ACK_INFO_S
{
    uint8   BufferSize;
    uint8   MaxNumAgreements;
    uint8   Reserved[2];
}WSM_MIB_BLOCK_ACK_INFO;

/*
 * 4.43 Keep-alive period -  WO
*/
typedef struct WSM_MIB_KEEP_ALIVE_PERIOD_S {
    uint16 KeepAlivePeriod;    /* in seconds */
    uint8 Reserved[2];
} WSM_MIB_KEEP_ALIVE_PERIOD;


/*
 * 4.43 Keep-alive period -  WO
*/
typedef struct WSM_MIB_DISABLE_BSSID_FILTER_S {
    uint8 Filter    ;
    uint8 Reserved[3];
} WSM_MIB_DISABLE_BSSID_FILTER;

/*
* 4.46 ARP Keep-alive period -   MIB Id 0x1028  W
*/
typedef struct WSM_MIB_ARP_KEEP_ALIVE_PERIOD_S
{
    uint16  ArpKeepAlivePeriod; /* in seconds */
    uint8   EncrType; /* (ex. WSM_KEY_TYPE_WEP_DEFAULT) */
    uint8   Reserved;
    uint8   SenderIpv4Address[4]; // in uint32 big endian format
    uint8   TargetIpv4Address[4];
} WSM_MIB_ARP_KEEP_ALIVE_PERIOD;

/*
* 4.47 Pseudo Rates Config
*/
typedef struct WSM_MIB_PSEUDO_RATE_S
{
    sint16   PseudoRatePowerStep;
    uint8    PseudoRateReference;
    uint8    Reserved[1];
}WSM_MIB_PSEUDO_RATE;


/*
* 4.48 Mac Address Data Frame Filtering
*/
#define WSM_MAX_MAC_ADDRESS_FILTER_ELEMENTS   8       // total memory usage : 4+8*(2+6)   --> 68 bytes
typedef struct WSM_MIB_MAC_ADDRESS_DATA_FRAME_FILTER_S
{
    uint8   FilterMode;
    uint8   AddressType;
    uint8   Address[6];
} WSM_MIB_MAC_ADDRESS_DATA_FRAME_FILTER;

typedef struct WSM_MIB_MAC_ADDRESS_DATA_FRAME_FILTER_SET_S
{
    uint8                                 NrFilters;
    uint8                                 ActionMode;
    uint8                                 Reserved[2];
    WSM_MIB_MAC_ADDRESS_DATA_FRAME_FILTER MacAddressFilter[WSM_MAX_MAC_ADDRESS_FILTER_ELEMENTS];
} WSM_MIB_MAC_ADDRESS_DATA_FRAME_FILTER_SET;


/*
* 4.49 IPv4 Address Data Frame Filtering
*/
#define WSM_MAX_IPV4_ADDRESS_FILTER_ELEMENTS  8       // total memory usage : 4+8*(4+4)   --> 68 bytes
typedef struct WSM_MIB_IPV4_ADDRESS_DATA_FRAME_FILTER_S
{
    uint8   FilterMode;
    uint8   AddressMode;
    uint8   Reserved[2];
    uint8   Address[4];
} WSM_MIB_IPV4_ADDRESS_DATA_FRAME_FILTER;

typedef struct WSM_MIB_IPV4_ADDRESS_DATA_FRAME_FILTER_SET_S
{
    uint8                                   NrFilters;
    uint8                                   ActionMode;
    uint8                                   Reserved[2];
    WSM_MIB_IPV4_ADDRESS_DATA_FRAME_FILTER  IPv4AddressFilter[WSM_MAX_IPV4_ADDRESS_FILTER_ELEMENTS];
} WSM_MIB_IPV4_ADDRESS_DATA_FRAME_FILTER_SET;

/*
* 4.50 IPv6 Address Data Frame Filtering
*/
#define WSM_MAX_IPV6_ADDRESS_FILTER_ELEMENTS  4       // Total Memory usage   4+4*(4+16)  --> 84 bytes
typedef struct WSM_MIB_IPV6_ADDRESS_DATA_FRAME_FILTER_S
{
    uint8   FilterMode;
    uint8   AddressMode;
    uint8   Reserved[2];
    uint8   Address[16];
} WSM_MIB_IPV6_ADDRESS_DATA_FRAME_FILTER;

typedef struct WSM_MIB_IPV6_ADDRESS_DATA_FRAME_FILTER_SET_S
{
    uint8                                   NrFilters;
    uint8                                   ActionMode;
    uint8                                   Reserved[2];
    WSM_MIB_IPV6_ADDRESS_DATA_FRAME_FILTER  IPv6AddressFilter[WSM_MAX_IPV6_ADDRESS_FILTER_ELEMENTS];
} WSM_MIB_IPV6_ADDRESS_DATA_FRAME_FILTER_SET;


/* forwarding Flags Definitions */
#define WSM_MCFW_F_ENABLE_FW_MCBC            (1 << 0)   /* Enable Multicast and broadcast forward */
#define WSM_MCFW_F_ENABLE_FW_UNICAST         (1 << 1)   /* Enable Unicast forward */

#define WSM_MCFW_F_FLAGS_FW_HOST_OVERRIDE    (1 << 0)   /* Send to host if not able to forward overriding host filters. If not set, frames will be dropped */
#define WSM_MCFW_F_FLAGS_DROP_AP_BEACONS     (1 << 1)   /* Drop all neighbouring beacons in AP Mode */


typedef struct WSM_MIB_FORWARDING_OFFLOAD_SET_S
{
    uint8                               FwEnable;
    uint8                               Flags;
    uint8                               Reserved[2];
} WSM_MIB_FORWARDING_OFFLOAD_SET;

/*
 * 4.52 Neighbor solicitation IP address table
 */
typedef struct WSM_MIB_NS_IP_ADDR_TABLE_S
{
    uint32     Enable;
    uint8      Ipv6Address[16];
}WSM_MIB_NS_IP_ADDR_TABLE;

typedef union WSM_MIB_DATA_U {
    D0_ADDRESS                                  dot11StationId;               /* 4.1  dot11StationId */
    uint32                                      dot11MaxTransmitMsduLifeTime; /* 4.2  dot11MaxtransmitMsduLifeTime */
    uint32                                      dot11MaxReceiveLifeTime;      /* 4.3  dot11MaxReceiveLifeTime */
    uint32                                      dot11SlotTime;                /* 4.4  dot11SlotTime */
    WSM_MIB_GRP_ADDR_TABLE                      dot11GroupAddressesTable;     /* 4.5  dot11GroupAddressesTable */
    WSM_MIB_WEP_DEFAULT_KEY_ID                  dot11WepdefaultKeyId;         /* 4.6  dot11WepDefaultKeyId */
    sint32                                      dot11CurrentTxPowerLevel;     /* 4.7  dot11CurrentTxPowerLevel */
    uint32                                      dot11RtsThreshold;            /* 4.8  dot11RTSThreshold */
    uint32                                      useCtsToSelf;                 /* 4.9  NonErpProtection */
    WSM_MIB_ARP_IP_ADDR_TABLE                   ArpIpAddressesTable;          /* 4.10 ArpIpAddressesTable */
    WSM_MIB_TEMPLATE_FRAME                      TemplateFrame;                /* 4.11 TemplateFrame */
    uint32                                      RxFilter;                     /* 4.12 RxFilter */
    WSM_MIB_BCN_FILTER_TABLE                    BeaconFilterTable;            /* 4.13 BeaconFilterTable */
    WSM_MIB_BCN_FILTER_ENABLE                   BeaconFilterEnable;           /* 4.14 BeaconFilterEnable */
    uint32                                      OperationalPowerMode;         /* 4.15 OperationalPowerMode */
    WSM_MIB_BEACON_WAKEUP_PERIOD                BeaconWakeUpPeriod;           /* 4.16 BeaconWakeUpPeriod */
    WSM_MIB_RCPI_RSSI_THRESHOLD                 RcpiRssiThreshold;            /* 4.17 RcpiRssiThreshold */
    WSM_MIB_STATS_TABLE                         StatisticsTable;              /* 4.18 StatisticsTable */
    uint32                                      IbssPsConfig;                 /* 4.19 IbssPsConfig */
    WSM_MIB_COUNT_TABLE                         CountTable;                   /* 4.20 CountersTable */
    WSM_MIB_BLOCK_ACK_POLICY                    BlockAckPolicy;               /* 4.21 BlockAckPolicy */
    WSM_MIB_OVERRIDE_INT_RATE                   MibOverrideInternalTxRate;    /* 4.22 OverrideInternalTxRate */
    WSM_MIB_SET_ASSOCIATION_MODE                SetAssociationMode;           /* 4.23 SetAssociationMode */
    WSM_MIB_UPDATE_EPTA_CONFIG_DATA             UpdateEptaConfigData;         /* 4.24 UpdateEptaConfigData */
    uint32                                      SelectCcaMethod;              /* 4.25 SelectCcaMethod */
    WSM_MIB_SET_UAPSD_INFORMATION               SetUapsdInformation;          /* 4.26 SetUapsdInformation */
    uint32                                      SetAutoCalibrationMode;       /* 4.27 SetAutoCalibrationMode - WBF00004073*/
    WSM_MIB_SET_TX_RATE_RETRY_POLICY            SetTxRateRetryPolicy;         /* 4.28 SetTxRateRetryPolicy */
    WSM_MIB_SET_HOST_MSG_TYPE_FILTER            SetHostMessagetypeFilter;     /* 4.29 SetHostMessageTypeFilter */
    WSM_MIB_P2P_FIND_INFO                       P2PFindInfo;                  /* 4.30 P2PFindInfo */
    WSM_MIB_P2P_PS_MODE_INFO                    P2PPsModeInfo;                /* 4.31 P2PPsModeInfo */
    WSM_MIB_ETHERTYPE_DATA_FRAME_FILTER_SET     SetEtherTypeDataFrameFilter;  /* 4.32 SetEtherTypeDataFrameFilter */
    WSM_MIB_UDPPORTS_DATA_FRAME_FILTER_SET      SetUdpPortsDataFrameFilter;   /* 4.33 SetUDPPortDataFrameFilter */
    WSM_MIB_MAGIC_DATA_FRAME_FILTER             SetMagicDataFrameFilter;      /* 4.34 SetMagicDataFrameFilter */
    uint32                                      ProtectedMgmtFramesPolicy;    /* 4.38 Protected Management */
    WSM_MIB_P2P_DEVICE_INFO                     P2PDeviceInfo;                /* 4.35 P2P Device Information */
    WSM_MIB_WCDMA_BAND                          WCDMA_Band;                   /* 4.36 SetWCDMABand */
    WSM_MIB_GROUP_SEQ_COUNTER                   GroupSeqCounter;              /* 4.37 Group Tx Sequence Counter*/
    uint32                                      SetHtProtection;              /* 4.39 SetHtProtection */
    WSM_MIB_GPIO_COMMAND                        GPIOCommand;                  /* 4.40 GPIO Command */
    WSM_MIB_TSF_COUNTER                         TSFCounter;                   /* 4.41 TSF Counter*/
    uint32                                      UseMultiTxConfMsg;            /* 4.42 UseMultiTxConfMessage */
    WSM_MIB_BLOCK_ACK_INFO                      MibBlockAckInfo;              /* Test Purposes Only */
    WSM_MIB_KEEP_ALIVE_PERIOD                   KeepAlivePeriod;              /* 4.43 Keep-alive */
    WSM_MIB_DISABLE_BSSID_FILTER                bssid_filter    ;             /* 4.44 bssid filter */
    WSM_MIB_ARP_KEEP_ALIVE_PERIOD               ArpKeepAlivePeriod;           /* 4.46 ARP Keep-alive */
    WSM_MIB_PSEUDO_RATE                         PseudoRateInfo;               /* 4.47 Pseudo Rate Info */
    WSM_MIB_MAC_ADDRESS_DATA_FRAME_FILTER_SET   MacAddressFilterInfo;         /* 4.48 MAC Address Data Frame Filter */
    WSM_MIB_IPV4_ADDRESS_DATA_FRAME_FILTER_SET  IPv4AddressFilterInfo;        /* 4.49 IPv4 Address Data Frame Filter */
    WSM_MIB_IPV6_ADDRESS_DATA_FRAME_FILTER_SET  IPv6AddressFilterInfo;        /* 4.50 IPv6 Address Data Frame Filter */
    WSM_MIB_FORWARDING_OFFLOAD_SET              ForwardingOffload;            /* Multicast forwarding */
    WSM_MIB_NS_IP_ADDR_TABLE                    NsIpAddressesTable;
    WSM_MIB_COMMON_COUNT_TABLE                 CommonCountTable;
    WSM_MIB_HE_OBSS_PD                         HeObssPd;
    WSM_MIB_HE_BSS_COLOR                       HeBssColor;
} WSM_MIB_DATA;


/* Template used in "Command Response Event" related messages */

typedef struct WSM_HI_GENERIC_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
#ifdef WSM_WRITE_MIB_LEN_MAX
	uint8  RevdTmp[1588];
#endif
} WSM_HI_GENERIC_CNF;

/**********************************************************************
* 2.4.1 Startup Configuration Information				      *
***********************************************************************/
typedef struct WSM_HI_STARTUP_CONFIG_INFO_S
{
    uint16	 NumLinksAp		;
    uint16	 NumLinksSTA	;
} WSM_HI_STARTUP_CONFIG_INFO;



/***********************************************************************
 * 3.1 Configuration Request					   *
 ***********************************************************************/
typedef struct WSM_HI_CONFIGURATION_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 dot11MaxTransmitMsduLifeTime;
    uint32 dot11MaxReceiveLifeTime;
    uint32 dot11RtsThreshold;
    HI_DPD_CONFIG DpdData;
} WSM_HI_CONFIGURATION_REQ;

/***********************************************************************
 * 3.2 Configuration Confirmation				      *
 ***********************************************************************/
typedef struct WSM_TX_POWER_RANGE_S
{
    sint32 MinPowerLevel;
    sint32 MaxPowerLevel;
    uint32 Stepping;
} WSM_TX_POWER_RANGE;

typedef struct WSM_HI_CONFIGURATION_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    uint8 dot11StationId[6];
    uint8 dot11FrequencyBandsSupported;
    uint8 Reserved;
    uint32 SupportedRateMask;
    WSM_TX_POWER_RANGE TxPowerRange[2];
} WSM_HI_CONFIGURATION_CNF;

/***********************************************************************
 * 3.3 Reset Request						   *
 ***********************************************************************/
typedef struct WSM_HI_RESET_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Flags;
} WSM_HI_RESET_REQ;

/***********************************************************************
 * 3.4 Reset Confirmation					      *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_RESET_CNF;

/***********************************************************************
 * 3.5 Read-MIB Request                                                *
 ***********************************************************************/
typedef struct WSM_HI_READ_MIB_REQ_S
{
    uint16      MsgLen;
    uint16      MsgId;
    uint16      MibId;
    uint16      Reserved;
}WSM_HI_READ_MIB_REQ;

/***********************************************************************
 * 3.6 Read-MIB Confirmation                                           *
 ***********************************************************************/
typedef struct WSM_HI_READ_MIB_CNF_S
{
    uint16       MsgLen;
    uint16       MsgId;
    uint32       Status;
    uint16       MibId;
    uint16       Length;
    WSM_MIB_DATA MibData;
}WSM_HI_READ_MIB_CNF;

/***********************************************************************
 * 3.7 Write-MIB Request                                               *
 ***********************************************************************/
typedef struct WSM_HI_WRITE_MIB_REQ_S
{
    uint16       MsgLen;
    uint16       MsgId;
    uint16       MibId;
    uint16       Length;
    WSM_MIB_DATA MibData;
}WSM_HI_WRITE_MIB_REQ;

/***********************************************************************
 * 3.8 Write-MIB Confirmation                                          *
 ***********************************************************************/
typedef  WSM_HI_GENERIC_CNF  WSM_HI_WRITE_MIB_CNF;

/***********************************************************************
 * 3.9 Start-Scan Request					      *
 ***********************************************************************/
typedef struct WSM_SCAN_CHANNEL_DEF_S
{
    uint16 ChannelNumber;
    uint16 Reserved;
    uint32 MinChannelTime;
    uint32 MaxChannelTime;
    sint32 TxPowerLevel;
} WSM_SCAN_CHANNEL_DEF;

typedef struct WSM_SSID_DEF_S
{
    uint32 SSIDLength;
    uint8 SSID[D11_MAX_SSID_LEN];
} WSM_SSID_DEF;

typedef struct WSM_HI_START_SCAN_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Band;
    uint8 ScanType;
    uint8 ScanFlags;
    uint8 MaxTransmitRate;
    uint32 AutoScanInterval;    /* b24-31 is RSSI Threshold */
    uint8 NumOfProbeRequests;
    uint8 NumOfChannels;
    uint8 NumOfSSIDs;
    uint8 ProbeDelay;

    /* followed by
       WSM_SCAN_CHANNEL_DEF    Channels[NumOfChannels];
       WSM_SSID_DEF	    SSIDs[NumOfSSIDs];
     */
} WSM_HI_START_SCAN_REQ;

/***********************************************************************
 * 3.10 Start-Scan Confirmation					*
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_START_SCAN_CNF;

/***********************************************************************
 * 3.11 Stop-Scan request					      *
 ***********************************************************************/
typedef HI_MSG_HDR WSM_HI_STOP_SCAN_REQ;

/***********************************************************************
 * 3.12 Stop-Scan Confirmation					 *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_STOP_SCAN_CNF;

/***********************************************************************
 * 3.13 Scan Complete Indication				       *
 ***********************************************************************/
typedef struct WSM_HI_SCAN_CMPL_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    uint8 PmMode;
    uint8 NumChannelsCompleted;
   // uint16 Reserved;
    uint8 busy_ratio[14];
#if SUPPORT_RADAR
    uint8 radar_exist[14];
#endif
} WSM_HI_SCAN_CMPL_IND;
/***********************************************************************
 * 3.14 Transmit Request					       *
 ***********************************************************************/
#define WSM_TX_USE_DEFAULT_POWER_LEVEL 0x00008000

/*
Hmac set at most 4 rates for one TX packet. MaxTxRate save highest rate id and Trans number.
MaxTxRate:           bit[4:7]:rate id; bit[0:3] transmit number, transmit number must >0
RateAndTransNum[0]: bit[4:7]:rate id; bit[0:3] transmit number, valid if transmit number > 0
RateAndTransNum[1]: bit[4:7]:rate id; bit[0:3] transmit number, valid if transmit number > 0
RateAndTransNum[2]: bit[4:7]:rate id; bit[0:3] transmit number, valid if transmit number > 0
RateAndTransNum[3]: bit[4:7]:all rate id number and  bit[0:3] rate mode 
*/

typedef struct WSM_HI_TX_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 PacketId;  

    #if 1
    union rates{
    uint8 RateAndTransNum[4];  /*HE added*/
    uint32 rates;              
    }u;
    #endif
    uint8 MaxTxRate;           /*HE:Max rate id and trans number*/
    /*max rate try number was set in MaxTxRate low 4bits*/    
    uint8 QueueId;		/* WSM_QUEUE_ID_XXXX */
    uint8 More;
    uint8 Flags;
    uint32 HeTxParameters;
    uint32 ExpireTime;
    uint32 HtTxParameters;	/* to be defined, but 32-bit is enough */
    uint32 Frame;
} WSM_HI_TX_REQ;
/***********************************************************************
 * 3.15 Transmit RATE Confirmation					  *
 ***********************************************************************/
#define RATE_INDEX_MAX   36//NUM_RATE_INDICES     [0:35]

typedef struct LMC_RATE_STATIC_S{
	uint16 txfail[RATE_INDEX_MAX];
	uint16 txcnt[RATE_INDEX_MAX];
}LMC_RATE_STATIC;
/***********************************************************************
 * 3.15 Transmit Confirmation					  *
 ***********************************************************************/
typedef struct WSM_HI_TX_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 PacketId;
    uint32 Status;		/* WSM_STATUS_XXXXX */
    uint8 TxedRate;
    uint8 AckFailures;
    uint16 Flags;
    uint32 MediaDelay;
    uint32 TxQueueDelay;  
	uint32 NumOfRate;
	LMC_RATE_STATIC RateStatus;
    uint32 RxIdleCnt;  /*RX channel idle status*/
    uint32 Reserved;
} WSM_HI_TX_CNF;



/***********************************************************************
 * 3.16 Receive Indication					     *
 ***********************************************************************/
 #define WSM_HI_RX_IND_S_HDR_LEN ( sizeof(WSM_HI_RX_IND) - 4/*uint32 Frame*/)
typedef struct WSM_HI_RX_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    uint16 ChannelNumber;	/* see channel definiton in d11_basic_defs.h */
    uint8 RxedRate;		/* temp */
    uint8 RcpiRssi;
    uint32 Flags;
	uint32 Flags2;
    uint32 Frame;
} WSM_HI_RX_IND;
#if	SUPPORT_80211_TO_8023
/*sizeof(WSM_HI_RX_IND_8023_EXT) must <= 20*/
typedef struct WSM_HI_RX_IND_8023_EXT_S
{
	uint16 FrameCtrl;
	uint16 SeqCtl;
	uint16 QosCtl;
	uint16 Resv0;
	u8     IVLen;
	u8     ICVLen;
	u8     Resv1;
	u8     Offset;
	u8     iv[8];
}__packed WSM_HI_RX_IND_8023_EXT;
#endif
typedef struct WSM_HI_MULTI_RX_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8  RxFrameNum;
    uint8  reserved[3];	
} WSM_HI_MULTI_RX_IND;

/***********************************************************************
 * 3.17 Event Indication					       *
 ***********************************************************************/
typedef struct WSM_HI_EVENT_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 EventId;		/* WSM_EVENT_XXXX */
    union
    {
        uint32 ErrorStatus;
        uint8 RcpiRssi;
    } uEventData;
} WSM_HI_EVENT_IND;
#define MAX_SDIO_EVENT_BUFFER_LEN 504
typedef struct WSM_HI_SDIO_EVENT_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 EventId;		/* WSM_EVENT_XXXX */
	uint8  buffer[MAX_SDIO_EVENT_BUFFER_LEN];
} WSM_HI_SDIO_EVENT_IND;


/***********************************************************************
 * 3.18 Start-Measurement Request				      *
 ***********************************************************************/
typedef struct WSM_MEAS_CHANNEL_LOAD_PARAMS_S
{
    uint8   Reserved;
    uint8   ChannelLoadCCA;
    uint16  ChannelNum;
    uint16  RandomInterval;
    uint16  MeasurementDuration;
    uint64  MeasurementStartTime;
} WSM_MEAS_CHANNEL_LOAD_PARAMS;

typedef struct WSM_MEAS_NOISE_HISTOGRAM_PARAMS_S
{
    uint8   Reserved;
    uint8   IpiRpi;
    uint16  ChannelNum;
    uint16  RandomInterval;
    uint16  MeasurementDuration;
    uint64  MeasurementStartTime;
} WSM_MEAS_NOISE_HISTOGRAM_PARAMS;

typedef struct WSM_MEAS_BEACON_PARAMS_S
{
    uint16 RandomInterval;
    uint16 Reserved;
    uint8 Band;
    uint8 ScanType;
    uint8 ScanFlags;
    uint8 MaxTransmitRate;
    uint32 AutoScanInterval;
    uint8 NumOfProbeRequests;
    uint8 NumOfChannels;
    uint8 NumOfSSIDs;
    uint8 ProbeDelay;

    /* followed by
       WSM_SCAN_CHANNEL_DEF    Channels[NumOfChannels];
       WSM_SSID_DEF	    SSIDs[NumOfSSIDs];
     */
} WSM_MEAS_BEACON_PARAMS;

typedef struct WSM_MEAS_STA_STATS_PARAMS_S
{
    uint8 PeerMacAddress[6];
    uint16 RandomInterval;
    uint16 MeasurementDuration;
    uint8 GroupId;
    uint8 Reserved;
} WSM_MEAS_STA_STATS_PARAMS;

typedef struct WSM_MEAS_LINK_MEASUREMENT_PARAMS_S
{
    uint8 Reserved[4];
} WSM_MEAS_LINK_MEASUREMENT_PARAMS;

typedef union WSM_MEAS_REQUEST_U
{
    WSM_MEAS_CHANNEL_LOAD_PARAMS ChannelLoadParams;
    WSM_MEAS_NOISE_HISTOGRAM_PARAMS NoisHistogramParams;
    WSM_MEAS_BEACON_PARAMS BeaconParams;
    WSM_MEAS_STA_STATS_PARAMS StaStatsParams;
    WSM_MEAS_LINK_MEASUREMENT_PARAMS LinkMeasurementParams;
} WSM_MEAS_REQUEST;

typedef struct WSM_HI_START_MEASUREMENT_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    sint32 TxPowerLevel;
    uint8 DurationMandatory;
    uint8 MeasurementType;
    uint8 MeasurementRequestLength;
    uint8 Reserved[5];
    WSM_MEAS_REQUEST MeasurementRequest;
} WSM_HI_START_MEASUREMENT_REQ;

/***********************************************************************
 * 3.19 Start-Measurement Confirmation				 *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_START_MEASUREMENT_CNF;

/***********************************************************************
 * 3.20 Stop-Measurement Request				       *
 ***********************************************************************/
typedef HI_MSG_HDR WSM_HI_STOP_MEASUREMENT_REQ;

/***********************************************************************
 * 3.21 Stop-Measurement Confirmation				  *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_STOP_MEASUREMENT_CNF;

/***********************************************************************
 * 3.22 Measurement Complete Indication				*
 ***********************************************************************/
typedef struct WSM_MEAS_CHANNEL_LOAD_RESULTS_S
{
    uint8 Reserved;
    uint8 ChannelLoadCCA;
    uint16 ChannelNum;
    uint64 ActualMeasurementStartTime;
    uint16 MeasurementDuration;
    uint8 CCAbusyFraction;
    uint8 ChannelLoad;
} WSM_MEAS_CHANNEL_LOAD_RESULTS;

typedef struct WSM_MEAS_NOISE_HISTOGRAM_RESULTS_S
{
    uint16 Reserved;
    uint16 ChannelNum;
    uint64 ActualMeasurementStartTime;
    uint16 MeasurementDuration;
    uint8 AntennaID;
    uint8 IpiRpi;
    uint8 PI_0_Density;
    uint8 PI_1_Density;
    uint8 PI_2_Density;
    uint8 PI_3_Density;
    uint8 PI_4_Density;
    uint8 PI_5_Density;
    uint8 PI_6_Density;
    uint8 PI_7_Density;
    uint8 PI_8_Density;
    uint8 PI_9_Density;
    uint8 PI_10_Density;
    uint8 Reserved2;
} WSM_MEAS_NOISE_HISTOGRAM_RESULTS;

typedef struct WSM_MEAS_BEACON_RESULTS_S
{
    uint16 MeasurementDuration;
    uint16 Reserved;
    uint64 StartTsf;
    uint64 Duration;
} WSM_MEAS_BEACON_RESULTS;

typedef struct WSM_MEAS_STA_STATS_RESULTS_S
{
    uint16 MeasurementDuration;
    uint8 GroupId;
    uint8 StatisticsGroupDataLength;
    uint8 StatisticsGroupData[52];	/*variable length*/
} WSM_MEAS_STA_STATS_RESULTS;

typedef struct WSM_MEAS_LINK_MEASUREMENT_RESULTS_S
{
    sint16 TransmitPower;
    uint8 RxAntennaID;
    uint8 TxAntennaID;
    sint32 NoiseLeveldBm;
    sint8 LatestRssi;
    uint8 Reserved1;
    uint8 Reserved2;
    uint8 Reserved3;
} WSM_MEAS_LINK_MEASUREMENT_RESULTS;

typedef union WSM_MEAS_REPORT_U
{
    WSM_MEAS_CHANNEL_LOAD_RESULTS ChannelLoadResults;
    WSM_MEAS_NOISE_HISTOGRAM_RESULTS NoiseHistogramResults;
    WSM_MEAS_BEACON_RESULTS BeaconResults;
    WSM_MEAS_STA_STATS_RESULTS StaStatsResults;
    WSM_MEAS_LINK_MEASUREMENT_RESULTS LinkMeasurementResults;
} WSM_MEAS_REPORT;

typedef struct WSM_HI_MEASURE_CMPL_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Dot11PowerMgmtMode;
    uint8 MeasurementType;
    uint16 MoreInd;		/* Set to 1 if more indications are to follow for this measurement, otherwise 0*/
    uint32 Status;
    uint8 MeasurementReportLength;
    uint8 Reserved2[3];
    WSM_MEAS_REPORT MeasurementReport;
} WSM_HI_MEASURE_CMPL_IND;

/***********************************************************************
 * 3.23 Measurement Rx Beacon Frame indicatio                          *
 ***********************************************************************/
typedef struct WSM_HI_MEAS_RX_BEACON_FRAME_IND_S
{
    uint16  MsgLen;
    uint16  MsgId;
    uint8   AntennaID;
    uint8   Reserved;
    uint16  NoiseLeveldBm;
    uint64  ParentTsf;
    WSM_HI_RX_IND WsmReceiveInd;
} WSM_HI_MEAS_RX_BEACON_FRAME_IND;


/***********************************************************************
 * 3.24 Join Request						   *
 ***********************************************************************/
typedef struct WSM_HI_JOIN_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Mode;
    uint8 Band;
    uint16 ChannelNumber;
    uint8 BSSID[6];
    uint16 AtimWindow;
    uint8 PreambleType;
    uint8 ProbeForJoin;
    uint8 Reserved;
    uint8 Flags;
    uint32 SSIDLength;
    uint8 SSID[32];
    uint32 BeaconInterval;
    uint32 BasicRateSet;
} WSM_HI_JOIN_REQ;

/***********************************************************************
 * 3.25 Join Confirmation					      *
 ***********************************************************************/
typedef struct WSM_HI_JOIN_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    sint32 MinPowerLevel;
    sint32 MaxPowerLevel;
} WSM_HI_JOIN_CNF;

/***********************************************************************
 * 3.25b Join Complete Indication					      *
 ***********************************************************************/
typedef struct WSM_HI_JOIN_COMPLETE_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
} WSM_HI_JOIN_COMPLETE_IND;


/***********************************************************************
 * 3.26 Set-PM-Mode Request					    *
 ***********************************************************************/
typedef struct WSM_HI_SET_PM_MODE_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 PmMode;		        /* use flag WSM_PM_F_FAST_PSM_ENABLE to enable*/
                                /* the fast power-saving mode*/
    uint8 FastPsmIdlePeriod;	/* in unit of 500us; 0 to use default; */
    uint8 ApPsmChangePeriod;	/* in unit of 500us; 0 to use default; */
    uint8 MinAutoPsPollPeriod;	/* in unit of 500us; 0 to disable auto-pspoll; */
} WSM_HI_SET_PM_MODE_REQ;

/***********************************************************************
 * 3.27 Set-PM-Mode Confirmation				       *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_SET_PM_MODE_CNF;

/***********************************************************************
 * 3.28 Set-PM-Mode Completion					 *
 ***********************************************************************/
typedef struct WSM_HI_SET_PM_MODE_CMPL_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    uint8 PmMode;
    uint8 Reserved[3];
} WSM_HI_SET_PM_MODE_CMPL_IND;

/***********************************************************************
 * 3.29 Set-BssParams Request					  *
 ***********************************************************************/
typedef struct WSM_HI_SET_BSS_PARAMS_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Flags;
    uint8 BeaconLostCount;
    uint16 AID;
    uint32 OperationalRateSet;
} WSM_HI_SET_BSS_PARAMS_REQ;

/***********************************************************************
 * 3.30 Set-BssParams Confirmation				     *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_SET_BSS_PARAMS_CNF;

/***********************************************************************
 * 3.31 Add-Key Request						*
 ***********************************************************************/

typedef union WSM_PRIVACY_KEY_DATA_U
{
    struct
    {
        uint8 PeerAddress[6];
        uint8 Reserved;
        uint8 KeyLength;
        uint8 KeyData[16];
    } WepPairwiseKey;

    struct
    {
        uint8 KeyId;
        uint8 KeyLength;
        uint8 Reserved[2];
        uint8 KeyData[16];
    } WepGroupKey;

    struct
    {
        uint8 PeerAddress[6];
        uint8 Reserved[2];
        uint8 TkipKeyData[16];
        uint8 RxMicKey[8];
        uint8 TxMicKey[8];
    } TkipPairwiseKey;

    struct
    {
        uint8 TkipKeyData[16];
        uint8 RxMicKey[8];
        uint8 KeyId;
        uint8 Reserved[3];
        uint8 RxSequenceCounter[8];
    } TkipGroupKey;

    struct
    {
        uint8 PeerAddress[6];
        uint8 Reserved[2];
        uint8 AesKeyData[16];
    } AesPairwiseKey;

    struct
    {
        uint8 AesKeyData[16];
        uint8 KeyId;
        uint8 Reserved[3];
        uint8 RxSequenceCounter[8];
    } AesGroupKey;

    struct
    {
        uint8 PeerAddress[6];
        uint8 KeyId;
        uint8 Reserved;
        uint8 WapiKeyData[16];
        uint8 MicKeyData[16];
    } WapiPairwiseKey;

    struct
    {
        uint8 WapiKeyData[16];
        uint8 MicKeyData[16];
        uint8 KeyId;
        uint8 Reserved[3];
    } WapiGroupKey;

    struct
    {
        uint8 IGTKKeyData[16];
        uint8 KeyId;
        uint8 Reserved[3];
        uint8 IPN[8];	/* actual IPN is only 6 bytes long */
    } IGTKGroupKey;

} WSM_PRIVACY_KEY_DATA;

typedef struct WSM_HI_ADD_KEY_REQ_S WSM_HI_ADD_KEY_REQ;
struct WSM_HI_ADD_KEY_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Type;
    uint8 EntryIndex;
    uint16 Reserved;
    WSM_PRIVACY_KEY_DATA Key;
};

/***********************************************************************
 * 3.32 Add-Key Confirmation					   *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_ADD_KEY_CNF;

/***********************************************************************
 * 3.33 Remove-Key Request					     *
 ***********************************************************************/
typedef struct WSM_HI_REMOVE_KEY_REQ_S WSM_HI_REMOVE_KEY_REQ;
struct WSM_HI_REMOVE_KEY_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 EntryIndex;
    uint8 Reserved[3];
};

/***********************************************************************
 * 3.34 Remove-Key Confirmation					*
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_REMOVE_KEY_CNF;

/***********************************************************************
 * 3.35 Tx Queue Params Request					*
 ***********************************************************************/
typedef struct WSM_HI_TX_QUEUE_PARAMS_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 QueueId;
    uint8 Reserved2;
    uint8 AckPolicy;
    uint8 Reserved1;
    uint32 MaxTransmitLifetime;
    uint16 AllowedMediumTime;
    uint16 Reserved3;
} WSM_HI_TX_QUEUE_PARAMS_REQ;

/***********************************************************************
 * 3.36 Tx Queue Params Confirmation				   *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_TX_QUEUE_PARAMS_CNF;

/***********************************************************************
 * 3.37 EDCA Params Request					    *
 ***********************************************************************/
typedef struct WSM_HI_EDCA_PARAMS_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint16 CwMin[4];
    uint16 CwMax[4];//this is cwmax not ecwmax
    uint8 AIFSN[4];
    uint16 TxOpLimit[4];
    uint32 MaxReceiveLifetime[4];
} WSM_HI_EDCA_PARAMS_REQ;

/***********************************************************************
 * 3.38 EDCA Params Confirmation				       *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_EDCA_PARAMS_CNF;

/***********************************************************************
 * 3.39 Set System Info Request					*
 ***********************************************************************/
typedef struct WSM_HI_SET_SYSTEM_INFO_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 HostSwVersion[32];
    uint8 HostSwWsmApiSup[4];	/* Hex ascii rep of WSM_HI_API_VER */
    uint8 HostSwDateStamp[8];	/* format yyyymmdd */
    uint8 HostSwTimeStamp[8];	/* format hhmmss */
    uint8 HostIfVersion[32];
    uint8 HostIfWsmApiSup[4];	/* Hex ascii rep of WSM_HI_API_VER */
    uint8 HostIfDateStamp[8];	/* format yyyymmdd */
    uint8 HostIfTimeStamp[8];	/* format hhmmss */
} WSM_HI_SET_SYSTEM_INFO_REQ;

/***********************************************************************
 * 3.40 Set System Info Confirmation				   *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_SET_SYSTEM_INFO_CNF;

/***********************************************************************
 * 3.41 Switch-Channel Request				    *
 ***********************************************************************/
#define WSM_HI_SC_CHANNELMODE_ALLOWTX   0
#define WSM_HI_SC_CHANNELMODE_STOPTX    1
#define WSM_HI_SC_CHANNELMODE_ENHANCED  2   /* not supported for CW1250 */

/* not supported for CW1250 */
#define WSM_HI_SC_F_DEVICE_SYNC_ON_START    0x01
#define WSM_HI_SC_F_DEVICE_SYNC_AT_END      0x02
#define WSM_HI_SC_F_FOREIGN_BSS_SYNC        0x04
#define WSM_HI_SC_F_PREAMBLE_TYPE_MASK      0x30
#define WSM_HI_SC_F_NO_START_IND            0x40
#define WSM_HI_SC_F_ABORT                   0x80

#define WSM_HI_SC_F_PREAMBLE_TYPE_BITSHIFT  4
/* end of not supported for CW1250 */

#define WSM_HI_SC_STATE_COMPLETED           0
/* not supported for CW1250 */
#define WSM_HI_SC_STATE_COMPLETED_EARLY     1
#define WSM_HI_SC_STATE_ABORTED             2
#define WSM_HI_SC_STATE_SWITCHING           3
/* end of not supported for CW1250 */

typedef struct WSM_HI_SWITCH_CHANNEL_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 ChannelMode;
    uint8 ChannelSwitchCount;
    uint16 NewChannelNumber;
    /* The follwoing fields are added if mode is "Enhanced" */
    /* not supported for CW1250 */
    uint16  Flags;
    uint8   Band;
    uint8   NumTxSlotsReserved;
    uint32  BasicRateSet;
    uint16  DurationInKus;
    uint16  ForeignBssDtimPeriodInKus;
    uint32  ForeignBssTsfDiffLow;
    uint32  ForeignBssTsfDiffHigh;
    /* end of not supported for CW1250 */
} WSM_HI_SWITCH_CHANNEL_REQ;

/***********************************************************************
 * 3.42 Switch-Channel Confirmation				    *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_SWITCH_CHANNEL_CNF;

/***********************************************************************
 * 3.43 Switch-Channel Complete Indication			     *
 ***********************************************************************/
typedef struct WSM_HI_SWITCH_CHANNEL_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 State;
} WSM_HI_SWITCH_CHANNEL_IND;

/***********************************************************************
 * 3.44 Start Request						  *
 ***********************************************************************/
typedef struct WSM_HI_START_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Mode;
    uint8 Band;
    uint16 ChannelNumber;
    uint32 CTWindow;
    uint32 BeaconInterval;
    uint8 DTIMPeriod;
    uint8 PreambleType;
    uint8 ProbeDelay;
    uint8 SsidLength;
    uint8 Ssid[32];
    uint32 BasicRateSet;
} WSM_HI_START_REQ;

/***********************************************************************
 * 3.45 Start Confirmation					     *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_START_CNF;

/***********************************************************************
 * 3.46 Beacon-Transmit Request					*
 ***********************************************************************/
typedef struct WSM_HI_BEACON_TRANSMIT_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 EnableBeaconing;
    uint8 Reserved[3];
} WSM_HI_BEACON_TRANSMIT_REQ;

/***********************************************************************
 * 3.47 Beacon-Transmit Confirmation				   *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_BEACON_TRANSMIT_CNF;

/***********************************************************************
 * 3.48 Start-Find Request					     *
 ***********************************************************************/
typedef struct WSM_HI_START_FIND_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
} WSM_HI_START_FIND_REQ;

/***********************************************************************
 * 3.49 Start-Find Confirmation					*
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_START_FIND_CNF;

/***********************************************************************
 * 3.50 Stop-Find Request					      *
 ***********************************************************************/
typedef struct WSM_HI_STOP_FIND_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
} WSM_HI_STOP_FIND_REQ;

/***********************************************************************
 * 3.51 Stop-Find Confirmation					 *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_STOP_FIND_CNF;

/***********************************************************************
 * 3.52 Find-Complete Indication				       *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_FIND_CMPL_IND;

/***********************************************************************
 * 3.53 Suspend-Resume-Tx Indication				   *
 ***********************************************************************/
typedef struct WSM_HI_SUSPEND_RESUME_TX_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint16 Flags;                   /* CW1200 is 32-bit */
    uint16 TxResumeFlagsPerIf[3];   /* new to CW1250 */
} WSM_HI_SUSPEND_RESUME_TX_IND;

/***********************************************************************
 * 3.54 Update-IE Request					      *
 ***********************************************************************/
typedef struct WSM_HI_UPDATE_IE_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint16 Flags;
    uint16 NumIEs;
} WSM_HI_UPDATE_IE_REQ;

/***********************************************************************
 * 3.55 Update-IE Confirmation					 *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_UPDATE_IE_CNF;

/***********************************************************************
 * 3.56 Map-Link Request					       *
 ***********************************************************************/
typedef struct WSM_HI_MAP_LINK_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8  MacAddr[6];
    uint8  Flags;           /* new to CW1250, specify un-map, etc  */
    uint8  PeerStaId;       /* new to CW1250 */
} WSM_HI_MAP_LINK_REQ;

/***********************************************************************
 * 3.57 Map-Link Confirmation					  *
 ***********************************************************************/
typedef WSM_HI_GENERIC_CNF WSM_HI_MAP_LINK_CNF;

/***********************************************************************
 * 3.58 PTA Statistics Request                                         *
 ***********************************************************************/
typedef struct WSM_HI_PTA_STATISTICS_REQ_S
{
    uint16  MsgLen;
    uint16  MsgId;
}WSM_HI_PTA_STATISTICS_REQ;

/***********************************************************************
 * 3.59 PTA Statistics Confirmation				    *
 ***********************************************************************/
typedef struct WSM_HI_PTA_STATISTICS_INFO_PER_LINK_S
{
    uint32 BluetoothLinkId;
    uint32 NumberOfRequests;
    uint32 NumberRequestsGranted;
} WSM_HI_PTA_STATISTICS_INFO_PER_LINK;
typedef struct WSM_HI_PTA_STATISTICS_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    uint32 NumberOfBluetoothLinks;
    WSM_HI_PTA_STATISTICS_INFO_PER_LINK InfoPerLink[1];
} WSM_HI_PTA_STATISTICS_CNF;

/***********************************************************************
 * 3.60 Multi-Transmit Confirmation				    *
 ***********************************************************************/
typedef struct WSM_HI_MULTI_TRANSMIT_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
	uint32 NumTxConfs;
    uint32 TxConfPayload;	/* Variable length */
} WSM_HI_MULTI_TRANSMIT_CNF; /* This is the legacy one */

/***********************************************************************
 * 3.61 Debug Indication                                               *
 ***********************************************************************/
#define WSM_HI_DEBUG_IND__EPTA_NRT_STATS__RESERVED 6
typedef struct WSM_HI_DEBUG_IND_S {
    uint16 MsgLen;
    uint16 MsgId;
    uint32 DbgId;        /* WSM_DEBUG_IND_XXXX */
    union WSM_HI_DEBUG_IND__DEBUG_DATA_U
    {
        struct WSM_HI_DEBUG_IND__EPTA_RT_STATS_S
        {
            uint32 MsgStartIdentifier;
            uint32 IsBtRt;
            uint32 Timestamp;
            uint32 LinkId;
            uint32 NumRequests;
            uint32 NumGrants;
            uint32 ServiceWindow;
            uint32 ServiceInterval;
            uint32 BtTrafficPriority;
            uint32 BtTrafficType;
            uint32 IsBtMaster;
        } EptaRtStats;

        struct WSM_HI_DEBUG_IND__EPTA_NRT_STATS_S
        {
            uint32 MsgStartIdentifier;
            uint32 IsBtRt;
            uint32 Timestamp;
            uint32 NumRequests;
            uint32 NumGrants;
            uint32 Reserved[WSM_HI_DEBUG_IND__EPTA_NRT_STATS__RESERVED];
        } EptaNrtStats;
        uint32 RawData[1];
    } uDbgData;
} WSM_HI_DEBUG_IND;

/***********************************************************************
 * 3.62 Write Packet Filtering Request                                 *
 ***********************************************************************/
#define MAX_NUMBER_PACKET_FILTERS   10

#define FILTER_ID_DISABLE_ALL               ((uint8) 0x40)
#define FILTER_ID_ENABLE_ALL                ((uint8) 0x41)
#define FILTER_ID_SET_TO_DEFAULT            ((uint8) 0x42)
#define FILTER_ID_DELETE_DEFAULT            ((uint8) 0x43)

#define FILTER_ENABLE_TYPE_DISABLE          ((uint8) 0x00)
#define FILTER_ENABLE_TYPE_COALESCING       ((uint8) 0x01)
#define FILTER_ENABLE_TYPE_WAKEONLAN        ((uint8) 0x02)
#define FILTER_ENABLE_TYPE_DISCARD          ((uint8) 0x03)
#define FILTER_ENABLE_TYPE_ACCEPT           ((uint8) 0x04)

#define FILTER_PACKET_TYPE_UNICAST          ((uint8) 0x01)
#define FILTER_PACKET_TYPE_MULTICAST        ((uint8) 0x02)
#define FILTER_PACKET_TYPE_BROADCAST        ((uint8) 0x03)
#define FILTER_PACKET_TYPE_ALL_VALID        ((uint8) 0x04)

#define FILTER_CONDITION_MIB_MASK           ((uint8) 0x80)
#define FILTER_CONDITION_MIB_GROUP          ((uint8) 0x81)
#define FILTER_CONDITION_MIB_MAGIC          ((uint8) 0x82)
#define FILTER_CONDITION_MIB_ETHERNET       ((uint8) 0x83)
#define FILTER_CONDITION_MIB_UDP            ((uint8) 0x84)
#define FILTER_CONDITION_MIB_ARP            ((uint8) 0x85)

#define FILTER_CONDITION_MIB_MAC_ADDRESS    ((uint8) 0x86)
#define FILTER_CONDITION_MIB_IPV4_ADDRESS   ((uint8) 0x87)
#define FILTER_CONDITION_MIB_IPV6_ADDRESS   ((uint8) 0x88)
#define FILTER_CONDITION_MIB_NS             ((uint8) 0x89)

#define FILTER_OPERATION_EQUAL              ((uint8) 0x01)
#define FILTER_OPERATION_MASKED             ((uint8) 0x02)
#define FILTER_OPERATION_NOT_EQUAL          ((uint8) 0x03)

#define FILTER_HEADER_OFFSET_TYPE_MASK      ((uint16) 0xC000)
#define FILTER_HEADER_OFFSET_TYPE_MAC       ((uint16) 0x0000)
#define FILTER_HEADER_OFFSET_TYPE_LLC       ((uint16) 0x8000)
#define FILTER_HEADER_OFFSET_TYPE_PROTOCOL  ((uint16) 0x4000)

typedef struct tPacketFilterElement
{
    uint8  FilterId;
    uint8  EnableFilterType;
    uint8  MAC_PacketType;
    uint8  ConditionId;
}tPacketFilterElement;

typedef struct WSM_HI_WRITE_PACKET_FILTER_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    tPacketFilterElement PacketFilterElement;
} WSM_HI_WRITE_PACKET_FILTER_REQ;

/***********************************************************************
 * 3.63 Write Packet Filtering Configuration                           *
 ***********************************************************************/
typedef  WSM_HI_GENERIC_CNF  WSM_HI_WRITE_PACKET_FILTER_CNF;


/***********************************************************************
 * 3.xx Write Packet Filter Confirmation                               *
 ***********************************************************************/
#define MAX_NUM_PACKET_FILTER_COND   7

typedef struct tFilterConditionStruct
{
  uint16  HeaderFieldOffset;
  uint8   FieldSize;
  uint8   Operation;
  union Filter
  {
    // will be used when operation == 1 or 2
    uint8 asValue[4];

    // will only be used when operation == 3
    struct
    {
      uint8 MaskValue[2];
      uint8 ResultValue[2];
    } asMask;
  } u;
} tFilterConditionStruct;

typedef struct tFilterConditionElement
{
    uint8  ConditionId;
    uint8  NbrConditions;
    uint16 MaxCoalescingDelay;    // in 10 ms units
    tFilterConditionStruct Conditions[MAX_NUM_PACKET_FILTER_COND];
} tFilterConditionElement;

typedef struct WSM_HI_WRITE_FILTER_CONDITION_REQ_S {
    uint16 MsgLen;
    uint16 MsgId;
    tFilterConditionElement FilterConditionElement;
} WSM_HI_WRITE_FILTER_CONDITION_REQ;

typedef struct WSM_HI_WRITE_FILTER_CONDITION_CNF_S {
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
} WSM_HI_WRITE_FILTER_CONDITION_CNF;


/***********************************************************************
 * Configure Block Ack Agreement Request			       *
 ***********************************************************************/
typedef struct WSM_HI_CONFIG_BLOCK_ACK_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Mode;
    uint8 WinSize;
    uint8 TID;
    uint8 Reserved;
    uint8 TransmitAddress[6];
    uint16 SSN;
    uint16 Timeout;
    uint16 Reserved2;
} WSM_HI_CONFIG_BLOCK_ACK_REQ;

/***********************************************************************
 * Configure Block Ack Agreement Confirmation			  *
 ***********************************************************************/
typedef struct WSM_HI_CONFIG_BLOCK_ACK_CNF_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
    uint32 FreeAgreements;
} WSM_HI_CONFIG_BLOCK_ACK_CNF;

/***********************************************************************
 * Block Ack Timeout Indication					*
 ***********************************************************************/
typedef struct WSM_HI_BA_TIMEOUT_IND_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 TID;
    uint8 Reserved;
    uint8 TransmitAddress[6];
} WSM_HI_BA_TIMEOUT_IND;

/***********************************************************************
 * Traffic Map Request				*
 ***********************************************************************/
typedef struct WSM_HI_TRAFFIC_MAP_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint16 TrafficMapPerIf[3];
    uint16 Reserved;
} WSM_HI_TRAFFIC_MAP_REQ;

typedef WSM_HI_GENERIC_CNF WSM_HI_TRAFFIC_MAP_CNF;


/***********************************************************************
 * Give Buffer Request                                                 *
 ***********************************************************************/

/* GiveBuffer Flags Definitions */
#define WSM_MCFW_F_NO_MC_TO_SEND            (1 << 0)   /* No Multicast to send. FW can resume MC forwarding */
#define WSM_MCFW_F_NO_UC_TO_SEND            (1 << 1)   /* Reserved for future */

typedef struct WSM_HI_GIVE_BUFFER_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Flags;
    uint8 Reserved[3];
} WSM_HI_GIVE_BUFFER_REQ;



/***********************************************************************
 * Give Buffer Confirmation                                            *
 ***********************************************************************/
typedef struct WSM_HI_GIVE_BUFFER_CNF_S
{
    uint16  MsgLen;
    uint16  MsgId;
    uint32 Reserved;
}WSM_HI_GIVE_BUFFER_CNF;

/***********************************************************************
 * Request Buffer Request                                                 *
 ***********************************************************************/
typedef struct WSM_HI_REQUEST_BUFFER_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint8 Count;
    uint8 Reserved[3];
} WSM_HI_REQUEST_BUFFER_REQ;

/***********************************************************************
 * Request Buffer Confirmation                                            *
 ***********************************************************************/
typedef struct WSM_HI_REQUEST_BUFFER_CNF_S
{
    uint16  MsgLen;
    uint16  MsgId;
    uint32  PeerPsStatus;   // Bitmask of peer STAs PS state.
    uint8 Count;
    uint8 Reserved[3];
}WSM_HI_REQUEST_BUFFER_CNF;

/***********************************************************************
 * DBG_printf to host                                          *
 ***********************************************************************/
//#define DBG_PRINT_BUF_SIZE_MAX 300
typedef struct WSM_HI_DBG_PRINT_IND_S
{
    uint16  MsgLen;
    uint16  MsgId;
    uint16  Length;
    uint8   Dbg_print_buf[0];
}WSM_HI_DBG_PRINT_IND;

enum channel_type {    
         CH_OFF_20, //indicates the use of a 20 MH z channel (that is not part of a 40 MHz channel).
         CH_OFF_40, //indicates the entire 40 MHz channel.
         CH_OFF_20U, //indicates the upper 20  MHz of the 20 MHz channel, for first channel
         CH_OFF_20L, //indicates the lower 20 MHz of the 20 MHz channel.       
         CH_OFF_MAX
};

enum nl80211_channel_type {
        NL80211_CHAN_NO_HT,         //NO HT 20M
        NL80211_CHAN_HT20,                     //HT 20M
        NL80211_CHAN_HT40MINUS,        //HT40M second low
        NL80211_CHAN_HT40PLUS             //HT40 second up
};

#define HOST_TO_LMAC_CHANNELTYPE(chType) (chType == NL80211_CHAN_HT20 ? CH_OFF_20: chType)
#define LMAC_TO_HOST_CHANNELTYPE(chType) (chType)

/*
static int HOST_TO_LMAC_CHANNELTYPE(int hmac_type){
	int l_type;
	switch(hmac_type){
			break;
		case CH_OFF_20U:
			l_type =NL80211_CHAN_HT40MINUS;
			break;
		case CH_OFF_20L:
			l_type =NL80211_CHAN_HT40PLUS;
			break;
		case NL80211_CHAN_NO_HT:
		case NL80211_CHAN_HT20:
		default:
			l_type =CH_OFF_20;
			break;
	}
	return l_type;
}
static int LMAC_TO_HOST_CHANNELTYPE(int lmac_type){
	int h_type;
	switch(lmac_type){
			break;
		case NL80211_CHAN_HT40MINUS:
			h_type =CH_OFF_20U;
			break;
		case NL80211_CHAN_HT40PLUS:
			h_type =CH_OFF_20L;
			break;
		case CH_OFF_20:
		default:
			h_type =NL80211_CHAN_NO_HT;
			break;
	}
	return h_type;
}*/
#define WSM_SET_CHANTYPE_PRB_TPC		  BIT(3)
#define WSM_SET_CHANTYPE_FAST_CONFIG	  BIT(4) //SMARTCONFIG_SWITCH_CHAN
#define WSM_SET_CHANTYPE_STARTCONFIG	  BIT(5) //SMARTCONFIG_SWITCH_CHAN

#if (0 == MOD_PHY_ETF_SUPPORT)
#define WSM_SET_CHANTYPE_ETF_TEST_START  BIT(7)
#define WSM_SET_CHANTYPE_ETF_GREEDFILED  BIT(6)
#endif //(0 == MOD_PHY_ETF_SUPPORT)
//#define WSM_SET_CHANTYPE_STARTCONFIG		BIT(4)

typedef struct wsm_set_chantype_req_S
{
	uint16     MsgLen;
    uint16 	   MsgId;
	uint8      band;                 //0:2.4G,1:5G
	uint8      flag;                 //
	uint16     channelNumber;        // channel number
	uint32     channelType;          // channel type
}WSM_HI_SET_CHANTYPE_REQ;
#define WSM_HI_SEND_CHTYPEACTION_REQ__FLAGS_SEND_20M		(BIT(0))
#define WSM_HI_SEND_CHTYPEACTION_REQ__FLAGS_SEND_40M		(BIT(1))

typedef struct wsm_Send_ChwActionReq_S
{
	uint16     MsgLen;
    	uint16 	MsgId;
	uint8      	DAMacSddr[6];                 //0:2.4G,1:5G
	uint16    	flag;         
}WSM_HI_SEND_CHWACTION_REQ;

typedef struct wsm_Send_ChwActionReq_resp_S
{
	uint16     MsgLen;
    	uint16 	MsgId;
	uint32     Status;
}WSM_HI_SEND_CHWACTION_REQ_RESP;

typedef struct wsm_set_chantype_resp_S
{
	uint16     MsgLen;
    uint16 	   MsgId;
	uint32     Status;
}WSM_HI_SET_CHANTYPE_RESP;

typedef struct wsm_get_cca_req_s
{   
	uint16     MsgLen;
    uint16 	   MsgId;
	uint32     flags;
	uint32     rx_phy_enable_num_req;  //pri channel reg idle time (util 3.28ms)
}WSM_HI_GET_CCA_REQ;

#define WSM_GET_CCA_FLAGS__START_CCA   (BIT(0))
#define WSM_GET_CCA_FLAGS__STOP_CCA    (BIT(1))
#define WSM_GET_CCA_FLAGS__SET_INIT    (BIT(2))

typedef struct wsm_get_cca_resp_s
{
	uint16	   MsgLen;
	uint16	   MsgId;
	uint32    status;      
	uint32    rx_phy_enable_num_cnf ;  //pri channel conf idle time (util 3.28ms)
	uint32    pri_channel_idle_cnt ; //pri channel  idle time (util 3.28ms)
	uint32    pri_snd_channel_idle_cnt ; //pri & snd channel all idle time (util 3.28ms)
	
}WSM_HI_GET_CCA_RESP;

#if 0//(CFG_B2B_CASENUM==23)
typedef struct WSM_HI_AP_SEND_PROBERP_S
{
    uint16 MsgLen;
    uint16 MsgId;
    uint32 Status;
} WSM_HI_AP_SEND_PROBERP_IND;
#endif

typedef struct wsm_EfuseChangeData_resp_S
{
	uint16     MsgLen;
    uint16 	   MsgId;
	uint32     Status;
}WSM_HI_EfuseChangeData_RESP;

/* 802.11ax HE MAC capabilities */
#define IEEE80211_HE_MAC_CAP0_HTC_HE				0x01
#define IEEE80211_HE_MAC_CAP0_TWT_REQ				0x02
#define IEEE80211_HE_MAC_CAP0_TWT_RES				0x04
#define IEEE80211_HE_MAC_CAP0_DYNAMIC_FRAG_NOT_SUPP		0x00
#define IEEE80211_HE_MAC_CAP0_DYNAMIC_FRAG_LEVEL_1		0x08
#define IEEE80211_HE_MAC_CAP0_DYNAMIC_FRAG_LEVEL_2		0x10
#define IEEE80211_HE_MAC_CAP0_DYNAMIC_FRAG_LEVEL_3		0x18
#define IEEE80211_HE_MAC_CAP0_DYNAMIC_FRAG_MASK			0x18
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_1		0x00
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_2		0x20
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_4		0x40
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_8		0x60
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_16		0x80
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_32		0xa0
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_64		0xc0
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_UNLIMITED	0xe0
#define IEEE80211_HE_MAC_CAP0_MAX_NUM_FRAG_MSDU_MASK		0xe0

#define IEEE80211_HE_MAC_CAP1_MIN_FRAG_SIZE_UNLIMITED		0x00
#define IEEE80211_HE_MAC_CAP1_MIN_FRAG_SIZE_128			0x01
#define IEEE80211_HE_MAC_CAP1_MIN_FRAG_SIZE_256			0x02
#define IEEE80211_HE_MAC_CAP1_MIN_FRAG_SIZE_512			0x03
#define IEEE80211_HE_MAC_CAP1_MIN_FRAG_SIZE_MASK		0x03
#define IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_0US		0x00
#define IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_8US		0x04
#define IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_16US		0x08
#define IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_MASK		0x0c
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_1		0x00
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_2		0x10
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_3		0x20
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_4		0x30
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_5		0x40
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_6		0x50
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_7		0x60
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_8		0x70
#define IEEE80211_HE_MAC_CAP1_MULTI_TID_AGG_RX_QOS_MASK		0x70

/* Link adaptation is split between byte HE_MAC_CAP1 and
 * HE_MAC_CAP2. It should be set only if IEEE80211_HE_MAC_CAP0_HTC_HE
 * in which case the following values apply:
 * 0 = No feedback.
 * 1 = reserved.
 * 2 = Unsolicited feedback.
 * 3 = both
 */
#define IEEE80211_HE_MAC_CAP1_LINK_ADAPTATION			0x80

#define IEEE80211_HE_MAC_CAP2_LINK_ADAPTATION			0x01
#define IEEE80211_HE_MAC_CAP2_ALL_ACK				0x02
#define IEEE80211_HE_MAC_CAP2_TRS				0x04
#define IEEE80211_HE_MAC_CAP2_BSR				0x08
#define IEEE80211_HE_MAC_CAP2_BCAST_TWT				0x10
#define IEEE80211_HE_MAC_CAP2_32BIT_BA_BITMAP			0x20
#define IEEE80211_HE_MAC_CAP2_MU_CASCADING			0x40
#define IEEE80211_HE_MAC_CAP2_ACK_EN				0x80

#define IEEE80211_HE_MAC_CAP3_OMI_CONTROL			0x02
#define IEEE80211_HE_MAC_CAP3_OFDMA_RA				0x04

/* The maximum length of an A-MDPU is defined by the combination of the Maximum
 * A-MDPU Length Exponent field in the HT capabilities, VHT capabilities and the
 * same field in the HE capabilities.
 */
#define IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_0		0x00
#define IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_1		0x08
#define IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_2		0x10
#define IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_3		0x18
#define IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_MASK		0x18
#define IEEE80211_HE_MAC_CAP3_AMSDU_FRAG			0x20
#define IEEE80211_HE_MAC_CAP3_FLEX_TWT_SCHED			0x40
#define IEEE80211_HE_MAC_CAP3_RX_CTRL_FRAME_TO_MULTIBSS		0x80

#define IEEE80211_HE_MAC_CAP4_BSRP_BQRP_A_MPDU_AGG		0x01 //M
#define IEEE80211_HE_MAC_CAP4_QTP				0x02
#define IEEE80211_HE_MAC_CAP4_BQR				0x04
#define IEEE80211_HE_MAC_CAP4_PSR_RESP				0x08
#define IEEE80211_HE_MAC_CAP4_NDP_FB_REP			0x10
#define IEEE80211_HE_MAC_CAP4_OPS				0x20
#define IEEE80211_HE_MAC_CAP4_AMSDU_IN_AMPDU			0x40 //M
/* Multi TID agg TX is split between byte #4 and #5
 * The value is a combination of B39,B40,B41
 */
#define IEEE80211_HE_MAC_CAP4_MULTI_TID_AGG_TX_QOS_B39		0x80

#define IEEE80211_HE_MAC_CAP5_MULTI_TID_AGG_TX_QOS_B40		0x01
#define IEEE80211_HE_MAC_CAP5_MULTI_TID_AGG_TX_QOS_B41		0x02
#define IEEE80211_HE_MAC_CAP5_SUBCHAN_SELECTIVE_TRANSMISSION	0x04
#define IEEE80211_HE_MAC_CAP5_UL_2x996_TONE_RU			0x08
#define IEEE80211_HE_MAC_CAP5_OM_CTRL_UL_MU_DATA_DIS_RX		0x10
#define IEEE80211_HE_MAC_CAP5_HE_DYNAMIC_SM_PS			0x20
#define IEEE80211_HE_MAC_CAP5_PUNCTURED_SOUNDING		0x40
#define IEEE80211_HE_MAC_CAP5_HT_VHT_TRIG_FRAME_RX		0x80

#define IEEE80211_HE_VHT_MAX_AMPDU_FACTOR	20
#define IEEE80211_HE_HT_MAX_AMPDU_FACTOR	16

/* 802.11ax HE PHY capabilities */
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G		0x02
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_80MHZ_IN_5G	0x04
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_160MHZ_IN_5G		0x08
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_80PLUS80_MHZ_IN_5G	0x10
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_RU_MAPPING_IN_2G	0x20
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_RU_MAPPING_IN_5G	0x40
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_MASK			0xfe

#define IEEE80211_HE_PHY_CAP1_PREAMBLE_PUNC_RX_80MHZ_ONLY_SECOND_20MHZ	0x01
#define IEEE80211_HE_PHY_CAP1_PREAMBLE_PUNC_RX_80MHZ_ONLY_SECOND_40MHZ	0x02
#define IEEE80211_HE_PHY_CAP1_PREAMBLE_PUNC_RX_160MHZ_ONLY_SECOND_20MHZ	0x04
#define IEEE80211_HE_PHY_CAP1_PREAMBLE_PUNC_RX_160MHZ_ONLY_SECOND_40MHZ	0x08
#define IEEE80211_HE_PHY_CAP1_PREAMBLE_PUNC_RX_MASK			0x0f
#define IEEE80211_HE_PHY_CAP1_DEVICE_CLASS_A				0x10
#define IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD			0x20
#define IEEE80211_HE_PHY_CAP1_HE_LTF_AND_GI_FOR_HE_PPDUS_0_8US		0x40
/* Midamble RX/TX Max NSTS is split between byte #2 and byte #3 */
#define IEEE80211_HE_PHY_CAP1_MIDAMBLE_RX_TX_MAX_NSTS			0x80

#define IEEE80211_HE_PHY_CAP2_MIDAMBLE_RX_TX_MAX_NSTS			0x01
#define IEEE80211_HE_PHY_CAP2_NDP_4x_LTF_AND_3_2US			0x02
#define IEEE80211_HE_PHY_CAP2_STBC_TX_UNDER_80MHZ			0x04
#define IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ			0x08
#define IEEE80211_HE_PHY_CAP2_DOPPLER_TX				0x10
#define IEEE80211_HE_PHY_CAP2_DOPPLER_RX				0x20

/* Note that the meaning of UL MU below is different between an AP and a non-AP
 * sta, where in the AP case it indicates support for Rx and in the non-AP sta
 * case it indicates support for Tx.
 */
#define IEEE80211_HE_PHY_CAP2_UL_MU_FULL_MU_MIMO			0x40
#define IEEE80211_HE_PHY_CAP2_UL_MU_PARTIAL_MU_MIMO			0x80

#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_NO_DCM			0x00
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_BPSK			0x01
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_QPSK			0x02
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_16_QAM			0x03
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_MASK			0x03
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_TX_NSS_1				0x00
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_TX_NSS_2				0x04
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_NO_DCM			0x00
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_BPSK			0x08
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_QPSK			0x10
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_16_QAM			0x18
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_MASK			0x18
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_RX_NSS_1				0x00
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_RX_NSS_2				0x20
#define IEEE80211_HE_PHY_CAP3_RX_PARTIAL_BW_SU_IN_20MHZ_MU		0x40
#define IEEE80211_HE_PHY_CAP3_SU_BEAMFORMER				0x80

#define IEEE80211_HE_PHY_CAP4_SU_BEAMFORMEE				0x01
#define IEEE80211_HE_PHY_CAP4_MU_BEAMFORMER				0x02

/* Minimal allowed value of Max STS under 80MHz is 3 */
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_4		0x0c
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_5		0x10
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_6		0x14
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_7		0x18
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_8		0x1c
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_MASK	0x1c

/* Minimal allowed value of Max STS above 80MHz is 3 */
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_4		0x60
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_5		0x80
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_6		0xa0
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_7		0xc0
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_8		0xe0
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_MASK	0xe0

#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_1	0x00
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_2	0x01
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_3	0x02
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_4	0x03
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_5	0x04
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_6	0x05
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_7	0x06
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_8	0x07
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_MASK	0x07

#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_1	0x00
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_2	0x08
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_3	0x10
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_4	0x18
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_5	0x20
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_6	0x28
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_7	0x30
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_8	0x38
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_ABOVE_80MHZ_MASK	0x38

#define IEEE80211_HE_PHY_CAP5_NG16_SU_FEEDBACK				0x40
#define IEEE80211_HE_PHY_CAP5_NG16_MU_FEEDBACK				0x80

#define IEEE80211_HE_PHY_CAP6_CODEBOOK_SIZE_42_SU			0x01
#define IEEE80211_HE_PHY_CAP6_CODEBOOK_SIZE_75_MU			0x02
#define IEEE80211_HE_PHY_CAP6_TRIG_SU_BEAMFORMING_FB			0x04
#define IEEE80211_HE_PHY_CAP6_TRIG_MU_BEAMFORMING_PARTIAL_BW_FB		0x08
#define IEEE80211_HE_PHY_CAP6_TRIG_CQI_FB				0x10
#define IEEE80211_HE_PHY_CAP6_PARTIAL_BW_EXT_RANGE			0x20
#define IEEE80211_HE_PHY_CAP6_PARTIAL_BANDWIDTH_DL_MUMIMO		0x40
#define IEEE80211_HE_PHY_CAP6_PPE_THRESHOLD_PRESENT			0x80

#define IEEE80211_HE_PHY_CAP7_PSR_BASED_SR				0x01
#define IEEE80211_HE_PHY_CAP7_POWER_BOOST_FACTOR_SUPP			0x02
#define IEEE80211_HE_PHY_CAP7_HE_SU_MU_PPDU_4XLTF_AND_08_US_GI		0x04
#define IEEE80211_HE_PHY_CAP7_MAX_NC_1					0x08
#define IEEE80211_HE_PHY_CAP7_MAX_NC_2					0x10
#define IEEE80211_HE_PHY_CAP7_MAX_NC_3					0x18
#define IEEE80211_HE_PHY_CAP7_MAX_NC_4					0x20
#define IEEE80211_HE_PHY_CAP7_MAX_NC_5					0x28
#define IEEE80211_HE_PHY_CAP7_MAX_NC_6					0x30
#define IEEE80211_HE_PHY_CAP7_MAX_NC_7					0x38
#define IEEE80211_HE_PHY_CAP7_MAX_NC_MASK				0x38
#define IEEE80211_HE_PHY_CAP7_STBC_TX_ABOVE_80MHZ			0x40
#define IEEE80211_HE_PHY_CAP7_STBC_RX_ABOVE_80MHZ			0x80

#define IEEE80211_HE_PHY_CAP8_HE_ER_SU_PPDU_4XLTF_AND_08_US_GI		0x01
#define IEEE80211_HE_PHY_CAP8_20MHZ_IN_40MHZ_HE_PPDU_IN_2G		0x02
#define IEEE80211_HE_PHY_CAP8_20MHZ_IN_160MHZ_HE_PPDU			0x04
#define IEEE80211_HE_PHY_CAP8_80MHZ_IN_160MHZ_HE_PPDU			0x08
#define IEEE80211_HE_PHY_CAP8_HE_ER_SU_1XLTF_AND_08_US_GI		0x10
#define IEEE80211_HE_PHY_CAP8_MIDAMBLE_RX_TX_2X_AND_1XLTF		0x20
#define IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_242				0x00
#define IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_484				0x40
#define IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_996				0x80
#define IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_2x996				0xc0
#define IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_MASK				0xc0

#define IEEE80211_HE_PHY_CAP9_LONGER_THAN_16_SIGB_OFDM_SYM		0x01
#define IEEE80211_HE_PHY_CAP9_NON_TRIGGERED_CQI_FEEDBACK		0x02
#define IEEE80211_HE_PHY_CAP9_TX_1024_QAM_LESS_THAN_242_TONE_RU		0x04
#define IEEE80211_HE_PHY_CAP9_RX_1024_QAM_LESS_THAN_242_TONE_RU		0x08
#define IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_COMP_SIGB	0x10
#define IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_NON_COMP_SIGB	0x20
#define IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_0US			0x00
#define IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_8US			0x40
#define IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_16US			0x80
#define IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_RESERVED		0xc0
#define IEEE80211_HE_PHY_CAP9_NOMIMAL_PKT_PADDING_MASK			0xc0

#define IEEE80211_HE_PHY_CAP10_HE_MU_M1RU_MAX_LTF			0x01

/* 802.11ax HE TX/RX MCS NSS Support  */
#define IEEE80211_TX_RX_MCS_NSS_SUPP_HIGHEST_MCS_POS			(3)
#define IEEE80211_TX_RX_MCS_NSS_SUPP_TX_BITMAP_POS			(6)
#define IEEE80211_TX_RX_MCS_NSS_SUPP_RX_BITMAP_POS			(11)
#define IEEE80211_TX_RX_MCS_NSS_SUPP_TX_BITMAP_MASK			0x07c0
#define IEEE80211_TX_RX_MCS_NSS_SUPP_RX_BITMAP_MASK			0xf800

#define HE_PPE_THRES_MAX_LEN		25
typedef struct WSM_HE_MAC_CAP_S{
	u8 MacCapInfo[6];
	u8 PhyCapInfo[11];
	u8 PpeThres[HE_PPE_THRES_MAX_LEN];
}WSM_HE_MAC_CAP;

typedef struct WSM_HE_CFG_INFO_S{
	bool	bHtc;
	
}WSM_HE_CFG_INFO;

typedef struct WSM_HI_HE_CFG_REQ_S
{
    uint16 MsgLen;
    uint16 MsgId;
	WSM_HE_MAC_CAP sHEMacCap;
	WSM_HE_CFG_INFO sHECfgInfo;
} WSM_HI_HE_CFG_REQ;

typedef struct WSM_HI_HE_CFG_CNF_S
{
	uint16     MsgLen;
    uint16 	   MsgId;
	uint32     Status;
}WSM_HI_HE_CFG_CNF;


#if ENABLE_CSA
#define WSM_HI_BEACON_SCA_REQ_FLAGS_START BIT(0)
typedef struct WSM_HI_BEACON_SCA_REQ_S
{
	uint16 MsgLen;
    uint16 MsgId;
	/*
	*use for csa
	*/
    uint8 Flags;
	uint8 CSAMode;
	uint8 CSAChannel;
	uint8 CSACount;
} WSM_HI_BEACON_SCA_REQ;

typedef struct WSM_HI_CSA_CONCURRENT_REQ_VIF_S
{
	u8 IfId;
	u8 ChanType;
	u16 Channel;
}WSM_HI_CSA_CONCURRENT_REQ_VIF;
typedef struct WSM_HI_CSA_CONCURRENT_REQ_S
{
	uint16 MsgLen;
    uint16 MsgId;
	/*
	*use for csa
	*/
    WSM_HI_CSA_CONCURRENT_REQ_VIF Vifs[2];
} WSM_HI_CSA_CONCURRENT_REQ;

#endif
#endif				/* WSM_API_H */
