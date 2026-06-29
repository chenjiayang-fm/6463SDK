/* -*-H-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup WSM SYS
*
* \brief WSM Project configurations
*/
/*
***************************************************************************
* Copyright (c) 2007 altobeam Ltd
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
* 31/03/2009 - WBF00003544 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003544
* 27/04/2009 - WBF00003694 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003694
****************************************************************************/

#ifndef SYSCONFIG_H
#define SYSCONFIG_H

//****************************************************************************************
// Target Related Definitions
//****************************************************************************************
#define AB_APOLLO_MOD_SIMULATION	   0x00000007
#define AB_APOLLO_MOD_ASIC            0x00070009
#define AB_APOLLO_MOD_FPGA            0x00070015
#define AB_APOLLO_IOT_FPGA            0x00080015

#define HOST_TYPE_DEFAULT           0
#define HOST_TYPE_SWIFT             1
#define HOST_TYPE_WAFFLE            2
#define HOST_TYPE_NDIS              3
#define HOST_TYPE_HREF              4
#define HOST_TYPE_ASIC_2GHZ			5

/*AP 模式时自动查看对端sta 是否处在powersave 模式*/
#define OFFLOAD_INACTIVITY_TO_DEVICE		1
#define INTERFACE_MAC_ADDR					1

//****************************************************************************************
// Project properrty or makefile defines HW_VERSION, WSC_CFG_TYPE
//****************************************************************************************


#include "cfg_cw1260_iot_fpga.h"

//****************************************************************************************
// AB_APOLLO_MOD_SIMULATION Specific Configuration
//#elif (HW_VERSION == AB_APOLLO_MOD_SIMULATION)
//#include "cfg_cw1260_c11_asic.h"
//****************************************************************************************

#ifndef HOST_TYPE
#define HOST_TYPE                       0     // the default
#endif

#define FEATURE_KEEP_ALIVE_FILTER   0   /* Enable Keep Alive Null Data frame handling */
#define FEATURE_MINIAP_SUPPORT      1

                                     
//( HOST_TYPE == HOST_TYPE_ASIC_2GHZ )

#define HOST_AGGR_RX_REORDERING         1
#define ENABLE_NEW_DATA_FILTERING       1

#if (ENABLE_DATA_FRAME_FILTER==0)
#undef ENABLE_NEW_DATA_FILTERING
#define ENABLE_NEW_DATA_FILTERING       0
#endif //ENABLE_DATA_FRAME_FILTER


#if (SUPPORT_BAB==0)
#undef HOST_AGGR_RX_REORDERING         
#define HOST_AGGR_RX_REORDERING         1
#endif

#if ENABLE_5GHZ
#define DISABLE_5GHZ					0
#define CM00028287						1
#endif


#define ENABLE_COALESING_FILTERING      0   //ENABLE_NEW_DATA_FILTERING


//****************************************************************************************
// Platform configurations for debugging, temporary code, do not check in
//****************************************************************************************
#define COUNT_CPU_LOAD                  0

//****************************************************************************************
// Platform configuation fixed for WSC firmware, but may be different for other firmwares
//****************************************************************************************
#define USE_HOST_INTERFACE              1

//#if CONFIG_USB_AGGR_URB_TX
//	#define SYS_MAX_INP_MSG_SIZE        2048    /* Max Size of Input Buffers */
//#else //CONFIG_USB_AGGR_URB_TX
//#if (FULLMASK_SDIO==0)	
	#define SYS_MAX_INP_MSG_SIZE        1632    /* Max Size of Input Buffers */
//#else //#if (FULLMASK_SDIO==0)	
//	#define SYS_MAX_INP_MSG_SIZE        1728    /* Max Size of Input Buffers */
//#endif//#if (FULLMASK_SDIO==0)	
//#endif //CONFIG_USB_AGGR_URB_TX


#define SYS_MAX_INP_SMALL_MSG_SIZE  4


#define SYS_RX_BUFFER_SIZE          ( SYS_RX_BUFFER_SIZE_4K * 4096 )

/* Size of the Rx buffer */
#define SM_RX_FIFO_SIZE                SYS_RX_BUFFER_SIZE

/* Number of General Indication message buffers (i.e.Scan complete) supported by the Host Interface */

#define CFG_HI_NUM_INDS             (4+CFG_HI_NUM_INDS_SDIO)    /* must be power of 2 */
#define CFG_HI_NUM_RX_INDS          (4+CFG_HI_NUM_RX_INDS_SDIO)    /* must be power of 2 */

#if ((SYS_HOST_TX_LIMIT + SYS_HOST_TX_LIMIT_SDIO+ CFG_HI_NUM_INDS + CFG_HI_MAX_RX_INDS_IN_PROGRESS) > CFG_HI_MAX_OUT_ITEMS)
#error Wrong CFG_HI_MAX_OUT_ITEMS
#endif
#if ((SYS_HOST_TX_LIMIT ) > CFG_HI_MAX_IN_ITEMS)
#error Wrong SYS_HOST_TX_LIMIT
#endif

//****************************************************************************************
// Platfrom configuation for new features and bug fixes, remove later
//****************************************************************************************



//****************************************************************************************
// PHY configuation fixed for WSC firmware, but may be different for other firmwares
//****************************************************************************************
#define MOD_PHY_ETF_SUPPORT        		0
#define COMMON_FREQ_BIAS 2300

#define PHY_ENABLE_PWR_DET              0

#define PHY_ENABLE_ADC_CORRECTION		1

#if (PHY_ENABLE_POWER_CONTROL)
#define USE_PHY_TUNING                  1 // Closed loop power control  etc
#else
#define USE_PHY_TUNING                  0 // Closed loop power control  etc
#endif

#define CH_ID_2308M 24
#define CH_ID_2320M 25
#define CH_ID_2332M 26
#define CH_ID_2400M 27
#define CH_ID_2480M 28
#define CH_ID_2548M 29
#define CH_ID_2560M 30
#define CH_ID_2572M 31
#define CH_ID_2321M 32
#define CH_ID_2401M 33
#define CH_ID_2481M 34
#define CH_ID_2561M 35

#define CH_ID_2380M 38
#define CH_ID_2504M 36
#define CH_ID_2340M 42
#define CH_ID_2544M 40

//****************************************************************************************
// EPTA configuation fixed for WSC firmware, but may be different for other firmwares
//****************************************************************************************
#if USE_EPTA
#define USE_TWO_EPTA_VARIANTS                           0
#if USE_TWO_EPTA_VARIANTS // build 3w or 4w in separate variants to save memory
    #define USE_3W_PTA                                  1
    #if USE_3W_PTA
      #define EPTA_4W_EPTA_SUPPORT                      0 // includes code exclusively used for 4-wire ePTA, not needed for 3-wire PTA
      #define EPTA_FAST_PS                              0 // use fast PS to flow control the AP, needed for 4W EPTA
      #define EPTA_3W_PTA_SUPPORT                       1
    #else
      #define EPTA_4W_EPTA_SUPPORT                      1 // includes code exclusively used for 4-wire ePTA, not needed for 3-wire PTA
      #define EPTA_FAST_PS                              1 // use fast PS to flow control the AP, needed for 4W EPTA
      #define EPTA_3W_PTA_SUPPORT                       0
    #endif
#else
    #define EPTA_4W_EPTA_SUPPORT                    1 // includes code exclusively used for 4-wire ePTA, not needed for 3-wire PTA
    #define EPTA_FAST_PS                            1 // use fast PS to flow control the AP, needed for 4W EPTA
    #define EPTA_3W_PTA_SUPPORT                     1
#endif
    #define USE_EPTA_CTS_PROT                           1 // send periodic CTS to self to protect medium
    #define EPTA_WLAN_RECOVER_RX_RATE                   1 // recover rx rate in sco/esco cases
#if EPTA_FAST_PS
    #define EPTA_PSPOLL_FALLBACK                        1 // fall back to PSPOLL at low rx phy rates
#endif
    #define EPTA_WAIT_B4_JOIN                           1
    #define EPTA_USE_FAST_PS_ON_START                   0 // under development
    #define USE_EPTA_HIGH_PRIO_ACK                      0 // ack for unexpected rx frame goes at high prio
    #define USE_EPTA_DBG_CM00022070                     1 // when bt abort err is not indicated by EBM
    #define EPTA_WAIT_FOR_MIN_DUR                       1
    #define USE_CM00022757_NO_BTNEG_INTR                1 // workaround for CM00022757 (no intr when bt req is < 40us)
    #define USE_CM00024362_MED_WITH_WLAN_ON_STARTUP     1 // workaround for CM00024362 (med goes to wlan on startup)
    #define USE_CM00025241_KEEP_BAND_INFO               1 // workaround for CM00025241 (keep band info in hw (2.4G/5G)

    #define EPTA_PRIO_NOT_FILLED_BY_UMAC                0 // was 1   // when umac implements prio in pta_prio, then it can be removed
    #define EPTA_USE_HIGH_PRIO_WLAN_FOR_CONNECTION_SETUP    0   // was 1
    #define EPTA_OPTIMISED_MED_REQ                      0
    #define EPTA_LA_DEBUG_ON_SILICON                    0 // for debugging on silicon setup // ensure SDD is configured correctly
    #define EPTA_LA_SI_WLAN_REQ                         0 // shows WLAN med req and WLAN has med
    #define EPTA_LA_SI_VIS_RT_NRT                       0 // visualizes BT RT ongoing, BT NRT ongoing (requires EPTA_VISUALIZE_RT_NRT)
    #define EPTA_LA_SI_FAST_PS                          0
    #define EPTA_UAPSD_SEND_MULT_TX_IN_SP               0 // send more than 1 tx pkt in max service period (uapsd)
    #define EPTA_NO_BA_UNDER_BT_BASEBAND_CONNECTION     1 // 0

    #define LMC_EPTA_PSPOLL_ADD_UCAST_BACKOFF           1 // add estimate of unicast backoff in PsPoll-Ack-Ucast-Ack dur
    #define LMC_EPTA_INCREASED_BCN_DUR                  1 // Increase beacon dur from 2 to 4 ms; avoids BSS lost in Noida under BT voice due to beacon jitter

    #define EPTA_CTS_PROT_FROM_BT_NRT                   1 // send cts to self for protecting bt nrt - not working yet

    // all the four macros below should be set to 0
    #define EPTA_CTS_USE_IN_INFRA_NW                    0 // use cts to self method also in infrastructure nw


    // debug mode
    #define USE_EPTA_RETRY_TX__DBG_MUL_REQ              0
    #define EPTA_DEBUG_UAPSD                            0 // debug uapsd

    #define EPTA_DEBUG_EPTA_TX_OUTSTANDING              0 // debug tx outstanding in epta
    #define EPTA_DEBUG_EPTA_TX_OUTSTANDING__START_STUCK_TX  0 // start tx pkt stuck in epta

    #if (USE_CM00024362_MED_WITH_WLAN_ON_STARTUP) && (!USE_CM00022757_NO_BTNEG_INTR)
        #error "define USE_CM00022757_NO_BTNEG_INTR to use USE_CM00024362_MED_WITH_WLAN_ON_STARTUP"
    #endif

    #if EPTA_3W_PTA_SUPPORT
        #define EPTA_DONT_GRANT_MED_TO_BT_WHEN_EXP_BCN  1
    #else
    #define EPTA_DONT_GRANT_MED_TO_BT_WHEN_EXP_BCN  0
    #endif

        // silicon
        #define EPTA_DEBUG_MODE                         0 // debug mode
        #define EPTA_CTS_DEBUG                          0
        #define EPTA_DEBUG_WLAN_REQUESTS                0
        #define EPTA_CTS_DEBUG__USE_6MBPS               0 // normally shud be 0
        #define USE_EPTA_SIM                            0

    #define EPTA_VERIFY_393537                          0 // Test Hw Bug: ER393537
    #define EPTA_VERIFY_393537__ENABLE_HW_FIX           0
    #define EPTA_VERIFY_392204                          0 // Test Hw Bug: ER392204
    #define EPTA_VERIFY_392204__ENABLE_HW_FIX           0 // Test Hw Bug: ER392204

    #define EPTA_BLOCK_ACK_RX_NOW_ALLOWED_IND           1  // send indication to host for resuming Rx BA by disconnecting/reconnecting
    #define USE_ER427256                                1  // should be enabled but appearently not working when 5Ghz is used

#if EPTA_BLOCK_ACK_RX_NOW_ALLOWED_IND
    #define EPTA_BLOCK_ACK_RX_NOW_ALLOWED_IND_NUM_BEACONS 1000 // Once BA Rx is again allowed, after this nbr of beacons,
                                                               // if BA Rx has not resumed, send ind to host (BCM is seen to resume after 50 seconds)
#endif

#endif  // #if USE_EPTA

//****************************************************************************************
// PAS configuation fixed for WSC firmware, but may be different for other firmwares
//****************************************************************************************
#define BAB_MAX_AGREEMENTS 		16

#define BAB_MAX_TX_BUFFER_SIZE 20


#define BAB_MAX_RX_BA_WIN_SIZE  64
#define BAB_MAX_TX_BA_WIN_SIZE  64//BAB_MAX_TX_BUFFER_SIZE  /* maximum agreement size to negotiate with the AP, this is not the actual size. */

//****************************************************************************************
// PAS configuation for new features and bug fixes, accept then remove later
//****************************************************************************************

#define USE_RALINK_RX_HACK              1
#if USE_RALINK_RX_HACK
#define BAB_MAX_RX_HW_BUFFER_SIZE 64
#endif
/* Note that h/w BAP feature used to speed up beacon filtering */
/* has a CRC Rx FIFO problem see CM00023472 for YODA or        */
/* CM00023474 for ATLAS. The workaround therefore needs to be  */
/* enabled when the BAP feature itself is enabled              */





#define DBG_BCN_TIME_ISSUE              1
#define USE_FIX_TX_HANG_CM00031322		1



//****************************************************************************************
// LMC configurations for debugging, temporary code, do not check in
//****************************************************************************************
#define LMC_DEBUG_TX_OUTSTANDING        1 // used to detect a tx frame stuck for a long time
#define LMC_NO_AP_SLEEP                 1 // used to make sure device does not sleep in AP mode

//****************************************************************************************
// LMC configuation for new features and bug fixes, remove later
//****************************************************************************************

#define DISABLE_BSSID_FILTER			1
#define TX_STALL_WORKAROUND				1 // CM27698

#if ENABLE_P2P
#define USE_CM00028687                  1
#define USE_CM00028642                  1
#define USE_CM00028621                  1
#define USE_CM00028769                  1
#define USE_CM00028640                  1
#define USE_CM00028624                  1
#define USE_CM00028925                  1
#define USE_CM00029064                  1
#define USE_CM00028644                  1
#define USE_CM00029182                  1
#define USE_CM00029235                  1
#define USE_CM00029304                  1
#define USE_CM00029453                  1
#define USE_CM00029508                  1
#define USE_CM00029513                  1
#define USE_CM00029530                  1
#define USE_CM00029507                  1
#define USE_CM00031322                  1
#define USE_CM00031733                  1
#endif//ENABLE_P2P

#define USE_CM00032795					1 /*IOT workaround - AP honoring PM bit in probe requests during BG scan*/
/*
  Note: The templates allocated for Beacon & Probe Response frames in templates.c are
  not used for AP like roles [MiniAP and P2P-GO]. When in these roles, firmware uses
  the memory allocated for stored beacons for beacon filtering- which is a feature not
  used in AP like roles. so, in future, if  some NORELOC DTCM memory is required in AP roles,
  The templates space [348 x 2 bytes] is available.
 */

#if ENABLE_MINIAP
#define USE_MINIAP_BCN_FILTER			1
#define MAX_BCN_INT_TO_REPORT_BCN		5
#endif//ENABLE_MINIAP
#define SWAP_CHANNEL_CTS                1

#define USE_OPEN_MAC_SUPPORT            1  /* Invokes changes required for OPEN MAC */

#define EBM_STOP                        1  /* allows stopping of PAS in an asynchronous way */
                                           /* this also allows use of NullTX for immmediate stop*/

/** This is the maximum number of Rx decsriptors that can be present in the system */

#define CPU_PROFILING                   (COUNT_CPU_LOAD | 0)


#define ERROR_LINK 255
#define AGC_HIGH_GAIN 60

#endif //SYSCONFIG_H
