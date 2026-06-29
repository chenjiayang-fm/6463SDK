/*
此文件内容严禁修改！！！
*/
#include "ex_config.h"

/* SM_REGION_S */
PASRAM_RX uint32 g_RxFifo[SYS_RX_BUFFER_SIZE/4];

/* SM_VAR_S */
PASRAM uint32 g_HiInpBufs[SYS_HOST_TX_LIMIT+SYS_HOST_TX_LIMIT_SDIO][CONVERT_BYTE_SIZE_TO_WORD_SIZE(SYS_MAX_INP_MSG_SIZE+8+28)];//8:sdio tx frame pointer last & next pointer;28:enc_header+8
PASRAM uint32 g_HiIndBufs[CFG_HI_NUM_INDS][CONVERT_BYTE_SIZE_TO_WORD_SIZE(LMC_INP_MSG_SIZE)];// 4 * 384 = 1536 
PASRAM uint32 g_HiIndRxBufs[CFG_HI_NUM_RX_INDS][CONVERT_BYTE_SIZE_TO_WORD_SIZE(LMC_INP_RX_MSG_SIZE)];

/* SM_REGION2_S */
PASRAM2 EX_STRUCT_TMP g_SeqQueueTxDescriptor[TX_MAX_UMAC_ENTRIES+TX_MAX_LMAC_ENTRIES];

/* OTHERS */
DTCM_ZI EX_STRUCT_TMP2 g_TxDescriptorPool[TX_MAX_UMAC_ENTRIES];
DTCM_ZI HI_MSG_HDR *g_IndMsgs[CFG_HI_NUM_INDS];
DTCM_ZI HI_MSG_HDR *g_IndRxMsgs[CFG_HI_NUM_RX_INDS];
DTCM_ZI HI_MSG_HDR *g_HifInpItems[CFG_HI_NUM_REQS_BIG];

const uint8 g_host_tx_limit = SYS_HOST_TX_LIMIT;
const uint8 g_host_tx_limit_sdio = SYS_HOST_TX_LIMIT_SDIO;
const uint8 g_msg_num_inds = CFG_HI_NUM_INDS;
const uint8 g_msg_num_rx_inds = CFG_HI_NUM_RX_INDS;
const uint8 g_tx_max_umac_entries = TX_MAX_UMAC_ENTRIES;
const uint8 g_tx_max_lmac_entries = TX_MAX_LMAC_ENTRIES;
const uint8 g_rx_buff_size_4k = SYS_RX_BUFFER_SIZE_4K;
const uint32 g_sm_rx_fifo_size = SM_RX_FIFO_SIZE;
const uint8 g_hif_input_num = CFG_HI_NUM_REQS_BIG;
const uint32 g_max_rx_buf_len = CFG_HI_MAX_RX_BUFF_LEN;

ITCM bool atbmwifi_use_sdio()
{
#if (USE_HI_SDIO==1)
	return true;
#else
	return false;
#endif
}

#if !PSRAM_SUPPORT
const char _PSRAM_BASE = 0;
const char _PSRAM_SIZE = 0;
const char __psram_data_lmastart = 0;
const char __psram_data_start = 0;
const char PSRAM_CONST_SIZE = 0;
#endif

ITCM bool atbmwifi_use_psram()
{
#if PSRAM_SUPPORT
	return true;
#else
	return false;
#endif
}

ITCM bool atbmwifi_ultra_lowpower_config()
{
#if (ULTRA_LOWPOWER_SUPPORT==1)
	return true;
#else
	return false;
#endif
}

bool atbmwifi_nvr_ipc()
{
#if NVR_IPC_SUPPORT
	return true;
#else
	return false;
#endif
}

