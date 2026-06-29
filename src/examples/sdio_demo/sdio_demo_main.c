#include "app_wifi.h"
#include "wsm_api.h"
#include "hi_api.h"
#include "wifi_api.h"
#include "wsm_version.h"

#include "hi_sdio.h"
#include "d11_defs.h"
#include "wsm_api.h"
#include "gpio.h"
#include "lwip/sockets.h"
#include "console.h"
#include "cmd_line.h"
#include "app_AT_cmd.h"
#include "app_net_AT_cmd.h"
#include "sntp.h"
#include "cli.h"
#include "atbm_etf.h"
#include "atbm_wifi_driver_api_export.h"
#include "irq.h"
#include "ieee80211.h"
#include "ex_config.h"

#define DEBUG_SDIO_INFO 0

typedef void (*LMAC_EVENT_HANDLER)(void);
typedef void (*TIMER_CALLBACK)(void * CallRef);
typedef struct lmac_TIMER_S lmac_TIMER;

struct lmac_TIMER_S
{
    lmac_TIMER *      pNext;     /* Must be the first field */
    lmac_TIMER *      pLast;
    uint32          TimeAtTimeout;
    TIMER_CALLBACK  Callback;
    void *          CallRef;
};

typedef struct HI_SDIO_AT_CMD_INFO{
	uint16					cmd_type;
	uint8					is_new_cmd;
	uint8					reserved[1];
	hal_mutex_t				mutex_protect;
	//hal_semaphore_t		sem_sync;
	HI_MSG_HDR				*pMsg;
	HI_SDIO_WIFI_SET_REQ	wifi_set;
	HI_SDIO_AP_CFG_REQ		ap_cfg;
	HI_SDIO_AP_TOUCH_REQ	ap_touch;
	HI_SDIO_ETF_REQ			etf;
	HI_SDIO_PARSE_CMD_REQ	parse_cmd;
}HI_SDIO_AT_CMD_INFO;

struct sdio_customer_cmd_req
{
	int cmd_id;
	char data[500];
};

struct IP_FRAG_IDS{
	uint16 src_tcpport;
	uint16 des_tcpport;
	uint16 identifier;
};

struct IP_FRAG_ID_POOL{
	struct IP_FRAG_ID_POOL *next;
	struct IP_FRAG_IDS ip_frag_ids;
	int cnt;
};

typedef struct 
{
	struct system_timer *timer;
	u32 period; //ms
	u32 tmo_cnt;
	u32 cur_cnt;
	bool is_alloc;
	bool is_start;
}Check_Alive_Info;

struct atbm_ba_params
{
	u8 action;
	u8 link_id;
	u8 win_size;
	u8 tid;
	u16 ssn;
	u16 timeout;
};

enum{
	AT_CMD_CHANNEL,
	AT_CMD_SDIO_SCAN,
	AT_CMD_AP_CFG,
	AT_CMD_SMT_START,
	AT_CMD_SMT_STOP,
	AT_CMD_AP_TOUCH_START,
	AT_CMD_AP_TOUCH_STOP,
	AT_CMD_ETF_TX_START,
	AT_CMD_ETF_SINGLETONE,
	AT_CMD_ETF_TX_STOP,
	AT_CMD_ETF_RX_START,
	AT_CMD_ETF_RX_STOP,
	AT_CMD_ETF_RX_RESET,
	AT_CMD_SDIO_PARSE_CMD,
	AT_CMD_SDIO_TIME,
	AT_CMD_SDIO_CLEAR_WIFI_CFG,
	AT_CMD_SDIO_WAKEUP,
	AT_CMD_SDIO_START_KEEPALIVE,
	AT_CMD_SDIO_STOP_KEEPALIVE,
	AT_CMD_CUSTOMER_COMMAND,
	AT_CMD_CUSTOMER_DIRECT_BUFFER,
	AT_CMD_FAST_CFG_RECV,
	AT_CMD_FAST_CFG_SEND,
};

PUBLIC u8 wakeup_host_reason = WAKEUP_TYPE_IO;
PUBLIC u32 wakeup_wifi_gpio = WAKEUP_WIFI_GPIO_ID;
PUBLIC u32 wakeup_host_gpio = WAKEUP_HOST_GPIO_ID;
//PUBLIC u32 sdioinit_indicate_gpio = SDIOINIT_INDICATE_GPIO_ID;
PUBLIC u32 wakeup_event_support_ext = 0; //IO.KEEPALIVE.AP FAIL default
PUBLIC int HiSDIOMsg_Table_Size = 0;
PUBLIC int HiSDIOExtendMsg_Table_Size = 0;
PUBLIC HI_DATA_HEAD Data_head;
//PUBLIC hal_semaphore_t ipc_data_notify;
PUBLIC bool sdio_auto_reconnect_enable = true;

PRIVATE struct IP_FRAG_ID_POOL ip_frag_id_pool;
PRIVATE Check_Alive_Info check_alive_sdio;
PRIVATE u8 tx_rate = RATE_INDEX_N_65M;
PRIVATE bool b_at_cmd_inited = 0;
PRIVATE lmac_TIMER SDIOTimer;
//PRIVATE hal_thread_t sdio_ipc_data_thread;
PRIVATE HI_SDIO_AT_CMD_INFO at_cmd_info;
PRIVATE struct HI_SDIO_NetPattern_Info NetPattern_Info[MAX_NETPATTERN_NUM];
PUBLIC struct HI_SDIO_Keepalive_Info KeepAlive_Info[MAX_KEEPALIVE_NUM];
PRIVATE HI_SDIO_WAKEUP_SSID_REQ Wk_Ssid_Info[MAX_WK_SSID_NUM];
PRIVATE u8 s_sdioStatus_detect = SDIO_INIT_WAIT;
PRIVATE bool s_sdioInit_done = false;
PRIVATE bool sdio_fast_cfg_send_flag = false;

extern lmac_TIMER 	hif_sdio_wdt_Timer;
extern u32 virtual_wakeup_gpio;
extern HIF_LOCAL Hif;
extern struct HI_SDIO_LINUX_CFG Hif_cfg;
extern struct atbmwifi_vif *g_vmac;
extern bool g_host_can_rx_data;
extern bool support_mgmt_frame_cb;
extern bool fast_cfg_get_config;
#if CONFIG_ATBM_PRODUCT_TEST
extern uint8 ETF_bStartTx;
extern uint8 ETF_bStartRx;
#endif

#define ATBM_MAX_TID_PARAMS 8
static bool tid_ba_save_init = false;
struct atbm_ba_params tid_ba_params[ATBM_MAX_TID_PARAMS];
struct atbm_ba_params tid_ba_params_bak[ATBM_MAX_TID_PARAMS];

#if (USE_HI_SDIO)
PRIVATE void Update_SDIOMsg_Table_Size(void);
PRIVATE int atbm_sdio_create_keepalive(u32 index);
PRIVATE int atbm_sdio_destroy_keepalive(u32 index);
PRIVATE void SDIO_Thread_Cmd_Init(void);
PRIVATE void sdio_at_cmd_thread();

extern void lmac_StartTimer(lmac_TIMER *pTimer, int Interval);
extern void lmac_InitTimer(lmac_TIMER *pTimer, TIMER_CALLBACK pCallback, void * CallRef);
extern bool lmac_CancelTimer(lmac_TIMER *pTimer);
extern void ap_deauth(struct atbmwifi_vif *priv,u8 *staMacAddr);
extern void lmac_SetPowerBusyEvent(uint32 Event);
extern void lmac_RegisterEventHandler  (uint32 SysEvent, LMAC_EVENT_HANDLER EventHandler) ;
#if ATCMD_SDIO_PRJ
extern void SDIO_AT_Cmd_Init(void);
extern void SDIO_AT_Cmd_Recv(HI_MSG_HDR *pMsg);
#endif
int atbm_sdio_update_saved_ba_params(struct atbm_ba_params *ba_params, bool force);
#endif

void set_udp_frag_identifier(u16 dport,u16 sport,u16 id)
{
	#if 0
	struct IP_FRAG_ID_POOL *tmp_frag = &ip_frag_id_pool;
	struct IP_FRAG_ID_POOL *last_before_frag = NULL;

	if (ip_frag_id_pool.cnt){
		while (tmp_frag->next != NULL){
			if (tmp_frag->next->ip_frag_ids.src_tcpport == sport &&
				tmp_frag->next->ip_frag_ids.des_tcpport == dport){
				tmp_frag->next->ip_frag_ids.identifier = id;
				return;
			}
			if (tmp_frag->next->next == NULL){
				last_before_frag = tmp_frag;
			}
			tmp_frag = tmp_frag->next;
		}
		if (tmp_frag->ip_frag_ids.src_tcpport == sport &&
			tmp_frag->ip_frag_ids.des_tcpport == dport){
			tmp_frag->ip_frag_ids.identifier = id;
			return;
		}
	}

	tmp_frag = malloc(sizeof(struct IP_FRAG_ID_POOL));
	if (tmp_frag){
		tmp_frag->ip_frag_ids.src_tcpport = sport;
		tmp_frag->ip_frag_ids.des_tcpport = dport;
		tmp_frag->ip_frag_ids.identifier = id;

		if (ip_frag_id_pool.cnt >= HI_SDIO_UDP_POOL_MAX_CNT){
			free(last_before_frag->next);
			last_before_frag->next = NULL;
			ip_frag_id_pool.cnt--;
		}

		tmp_frag->next = ip_frag_id_pool.next;
		ip_frag_id_pool.next = tmp_frag;
		ip_frag_id_pool.cnt++;
	}
	#endif
}

bool test_match_frag_identifier(u16 id)
{
	#if 0
	struct IP_FRAG_ID_POOL *tmp_frag = ip_frag_id_pool.next;

	if (ip_frag_id_pool.cnt){
		while (tmp_frag != NULL){
			if (tmp_frag->ip_frag_ids.identifier == id){
				return true;
			}
			tmp_frag = tmp_frag->next;
		}
	}
	#endif
	return false;
}

void clear_ip_frag_id_pool()
{
	#if 0
	struct IP_FRAG_ID_POOL *tmp_frag = ip_frag_id_pool.next;
	struct IP_FRAG_ID_POOL *tmp_frag_bak = NULL;

	while (tmp_frag != NULL){
		tmp_frag_bak = tmp_frag->next;
		free(tmp_frag);
		tmp_frag = tmp_frag_bak;
	}
	memset(&ip_frag_id_pool, 0, sizeof(ip_frag_id_pool));
	#endif
}

#if USE_HI_SDIO
int Wakeup_Gpio_Data_Get(void)
{
	if (WAKEUP_LOW_LEVEL){
		return 0;
	}
	else {
		return 1;
	}
}

static NORELOC void ITCM_PRI2_FLASH_FUNC force_start_Timer_func(void * param)
{
	Hif_cfg.force = 1;
	app_work_SetEvent(SDIO_TIMER_TASK_EVENT);
}

//can not change monitor for sdio status change. avoid irq interrupt sdio monitor process.
void HI_WakeupBT_handler(UINT32 channel_no)
{	
	u8 gpio_value=gpio_input_value(wakeup_wifi_gpio);
		
	gpio_interrupt_disable(wakeup_wifi_gpio);
	Hif_cfg.lastgpioValCnt=0;
	Hif_cfg.lastgpioVal=gpio_value;
	lmac_StartTimer(&SDIOTimer, SDIO_TIMEOUT_US);
}

//SDIO_Timer_func函数下半部
static void SDIO_Timer_func_Task()
{
	if (Hif_cfg.force){
		Hif_cfg.force = 0;
		HI_WakeupBT_Process(Wakeup_Gpio_Data_Get(),SDIO_INIT_START,0);
	}
	else if (Hif_cfg.lastgpioValCnt>=2){
		if (Hif_cfg.lastgpioVal == Wakeup_Gpio_Data_Get()){
			wakeup_host_reason = WAKEUP_TYPE_IO;
		}
		HI_WakeupBT_Process(Hif_cfg.lastgpioVal,0xFF,0);
		gpio_interrupt_enable(wakeup_wifi_gpio);
	}
}

//gpio 防抖
//SDIO_Timer_func函数上半部
static NORELOC void ITCM_PRI2_FLASH_FUNC SDIO_Timer_func(void * param)
{
	bool gpio_value=gpio_input_value(wakeup_wifi_gpio);
	u32 flags = lmac_DisableIrq();
	if(gpio_value == Hif_cfg.lastgpioVal){
		Hif_cfg.lastgpioValCnt++;
	}
	else {
		Hif_cfg.lastgpioVal = gpio_value;
		Hif_cfg.lastgpioValCnt=0;
	}
	lmac_RestoreIrq(flags);
	
	if(Hif_cfg.lastgpioValCnt>=2) {
		//not direct call HI_WakeupBT_Process,
		//because Timer task is too higher
		//change work task to call function
		// 不能直接调用HI_WakeupBT_Process 函数,
		// 主要是有些客户需要在HI_WakeupBT_Process中添加互斥锁等操作
		// 切换到timer 函数的下半部去真正执行 HI_WakeupBT_Process
		app_work_SetEvent(SDIO_TIMER_TASK_EVENT);
	}
	else {
		lmac_StartTimer(&SDIOTimer, SDIO_TIMEOUT_US);
	}
}

//SDIO_Wakup_Host
static void SDIO_Wakeup_Host_func()
{
	if (HOST_SDIO_can_wakeup_host()){
		virtual_wakeup_gpio = 1;
		gpio_interrupt_disable(wakeup_wifi_gpio);
		HI_WakeupBT_Process(Wakeup_Gpio_Data_Get(),SDIO_INIT_START,0);
		gpio_interrupt_enable(wakeup_wifi_gpio);
	}
}

FLASH_FUNC void  sdio_fast_cfg_recv_thread(void *param)
{
	u32 startMs;
	u32 duration;
	u8 lastStatus;
	HI_SDIO_FAST_CFG_RECV_REQ *pCmdReq=(HI_SDIO_FAST_CFG_RECV_REQ *)(param);
	
	startMs = hal_time_get();
	duration = (u32)pCmdReq->time * 1000;
	lastStatus = atbm_wifi_is_connect_ok();
	while(support_mgmt_frame_cb)
	{
		if(duration){
			if((int)(hal_time_get() - startMs) >= duration){
				break;
			}
		}
		if(lastStatus && (0 == atbm_wifi_is_connect_ok())){
			atbm_wifi_disconnect_call_task();
			atbmwifi_fast_cfg_channel(1);			
		}
		else{
			hal_sleep(200);
		}
		lastStatus = atbm_wifi_is_connect_ok();
	}

	if(support_mgmt_frame_cb){
		if(0 == atbm_wifi_is_connect_ok()){
			atbmwifi_monitor_disable();
		}
		support_mgmt_frame_cb = false;
	}
	else if(fast_cfg_get_config){
		atbmwifi_monitor_disable();
		atbm_wifi_connect_ap_autoMgmt();
	}

}

FLASH_FUNC void  sdio_fast_cfg_send_thread(void *param)
{
	
	u32 startMs;
	u32 duration;
	struct atbmwifi_configure config;
	struct atbm_fast_cfg_ie cfg_ie;
	HI_SDIO_FAST_CFG_SEND_REQ *pCmdReq=(HI_SDIO_FAST_CFG_SEND_REQ *)(param);

	os_memset(&cfg_ie, 0, sizeof(struct atbm_fast_cfg_ie));
	cfg_ie.ie_id = WLAN_EID_VENDOR_SPECIFIC;
	cfg_ie.ie_len = sizeof(struct atbm_fast_cfg_ie) - 2;	
	cfg_ie.OUI[0] = (ATBM_PRIVATE_OUI>>24) & 0xFF;
	cfg_ie.OUI[1] = (ATBM_PRIVATE_OUI>>16) & 0xFF;
	cfg_ie.OUI[2] = (ATBM_PRIVATE_OUI>>8) & 0xFF;
	cfg_ie.OUI[3] = ATBM_PRIVATE_OUI & 0xFF;

	if(pCmdReq->ssid_len){
		cfg_ie.ssid_len = pCmdReq->ssid_len;
		os_memcpy(cfg_ie.ssid, pCmdReq->ssid, pCmdReq->ssid_len);
		cfg_ie.password_len = pCmdReq->password_len;
		os_memcpy(cfg_ie.password, pCmdReq->password, pCmdReq->password_len);
	}
	else{
		atbm_wifi_get_config(&config);
		cfg_ie.ssid_len = config.ssid_len;
		os_memcpy(cfg_ie.ssid, config.ssid, config.ssid_len);
		cfg_ie.password_len = config.password_len;
		os_memcpy(cfg_ie.password, config.password, config.password_len);
	}

	startMs = hal_time_get();
	duration = (u32)pCmdReq->time * 1000;
	while(sdio_fast_cfg_send_flag)
	{
		if(duration){
			if((int)(hal_time_get() - startMs) >= duration){
				break;
			}
		}	
		atbm_wifi_scan_fast_cfg_send((u8 *)"ATBM_FAST_CFG", (u8)strlen("ATBM_FAST_CFG"), 
									(void *)&cfg_ie, sizeof(struct atbm_fast_cfg_ie));
		hal_sleep(5000);
		atbm_wifi_process_scan_result(NULL);
	}
	atbm_wifi_scan_fast_cfg_free();
	
	if(0 == atbm_wifi_is_connect_ok()){
		atbm_wifi_connect_ap_autoMgmt();
	}

	sdio_fast_cfg_send_flag = false;
}


void SDIO_Init_Gpio()
{
	gpio_deal_int int_info;

	Hif_cfg.tcp_filter.src_cnt =0;
	Hif_cfg.tcp_filter.des_cnt =0;

	Hif_cfg.b_needInitSdio =1;
	Hif_cfg.sdioInitstatus =0;
	Hif_cfg.lastgpioValCnt =0;
	Hif_cfg.lastgpioVal    =WAKEUP_LOW_LEVEL;

	Update_SDIOMsg_Table_Size();

	lmac_InitTimer(&SDIOTimer,SDIO_Timer_func,0);
	app_work_RegisterEventHandler(SDIO_ATCMD_TASK_EVENT, sdio_at_cmd_thread);
	app_work_RegisterEventHandler(SDIO_TIMER_TASK_EVENT, SDIO_Timer_func_Task);
	app_work_RegisterEventHandler(SDIO_WKUP_TASK_EVENT, SDIO_Wakeup_Host_func);
	gpio_init();

	iot_printf("wakeup_host_gpio %d\n",wakeup_host_gpio);
	gpio_set_pin_func(wakeup_host_gpio,GPIO_FUNC);
	gpio_output_config(wakeup_host_gpio);
	gpio_output_value(wakeup_host_gpio,0);//默认不唤醒主机
	//iot_printf("sdioinit_indicate_gpio %d\n",sdioinit_indicate_gpio); 
	//gpio_set_pin_func(sdioinit_indicate_gpio,GPIO_FUNC);
	//gpio_output_config(sdioinit_indicate_gpio);
	//gpio_output_value(sdioinit_indicate_gpio,1);//需要重新枚举

	iot_printf("wakeup_wifi_gpio %d\n",wakeup_wifi_gpio);
	memset(&int_info, 0, sizeof(gpio_deal_int));
	int_info.gpio_id = wakeup_wifi_gpio;
	int_info.is_internal = true;
	int_info.int_mode = GPIO_INT_DUAL_EDGE;
	int_info.low_level = WAKEUP_LOW_LEVEL;
	int_info.handler = HI_WakeupBT_handler;
	atbm_wifi_wkup_io_set_register(&int_info, 1);

	memset(&ip_frag_id_pool, 0, sizeof(ip_frag_id_pool));
	memset(&check_alive_sdio, 0, sizeof(check_alive_sdio));

	#if FORCE_STARTUP_INDICATION
	{
		struct system_timer *Timer = System_timer_malloc(force_start_Timer_func, NULL);
		System_timer_start(Timer, 20);
	}
	#else
	{
		u32 flags;
		u8 gpio_value=gpio_input_value(wakeup_wifi_gpio);
		if(gpio_value == Wakeup_Gpio_Data_Get()){
			flags = lmac_DisableIrq();
			HI_WakeupBT_handler(0);
			lmac_RestoreIrq(flags);
		}
	}
	#endif
}

static NORELOC void ITCM_PRI2_FLASH_FUNC HifSdio_Wdt(void * param)
{
	if(hif_sdio_wdt_Timer.CallRef==0){
		iot_printf("linux Output %x|%x slow\n",Hif.OutItemPut,Hif.Outstanding);
	}
	hif_sdio_wdt_Timer.CallRef = 0;
    if (Hif.Outstanding){
		//iot_printf("hif_wdt_Timer restart\n");
    	lmac_StartTimer(&hif_sdio_wdt_Timer,1000*1000/*1s*/);
	}
}

/**************************************************************************
**
** NAME         HifSdio_Init
**
** PARAMETERS:
**
** RETURNS:     void
**
** DESCRIPTION  The HIF hardware initialisation.
**              Identify the host interface type.
**
**************************************************************************/
NORELOC PUBLIC void ITCM_PRI3_FLASH_FUNC HifSdio_Init(void)
{
	u32 regdata=0;
	uint32	ConfigRegValue;

	memset(&Hif,0,sizeof(Hif));

	Hif.bNotNeedTxcnfEvent = 0;
	Hif.bHostBAParamSync = 0;
	Hif.HostType = HOST_TYPE_SDIO;
	DBG_Printf("SDIO Host\n");

	//enable clock
	regdata = HW_READ_REG(PWR_SMU_MODU_CLK_EN);
	HW_WRITE_REG(PWR_SMU_MODU_CLK_EN, regdata|PWR_SMU_CLK_HIF_EN);

	for (;;)
	{
		ConfigRegValue = HW_READ_REG(HIF_CONFIG_REG);
		if (!(ConfigRegValue & HIF_CONFIG_DIRECT_MODE))
		{
			/* not Direct mode */
			/* we break out only when message mode is configured */
			break;
		}
		hal_udelay(10000);
		break;
	}
	DBG_Printf("HifSdio_Init::: %x\n",ConfigRegValue);
}

/**************************************************************************
**
** NAME                HI_HandleErrorIndication
** PARAMETERS:   None.
** RETURNS:         None.
** DESCRIPTION   This function is called when any error bits are set in interrupt raw status
** NOTES:
**************************************************************************/
NORELOC PRIVATE ITCM_PRI3_FLASH_FUNC void HI_PrintIrqErrors(uint32 lu32IntRawStatus)
{
    DBG_Printf("HifIntCauses +%x\n",HW_READ_REG(HIF_INTERNAL_INT_ENABLE));

    if ( lu32IntRawStatus & HIF_INT_ERR7_HOST_MISSES_CRC_ERR_SDIO )
    {
        DBG_Printf("HIF HW ERR7: Host misses CRC Error (SDIO)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR6_RX_NO_DESC )
    {
        DBG_Printf("HIF HW ERR6: Rx No Descriptor (Host tries to send data with no hif input queue set)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR5_RX_LARGER )
    {
        DBG_Printf("HIF HW ERR5: Rx Larger (Host tries to send data larger than the hif input buffer)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR4_RX_OVERRUN )
    {
        DBG_Printf("HIF HW ERR4: Rx Overrun (Host tries to send data but device not able to pick it from from spi/sdio in time)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR3_TX_NO_DESC )
    {
        DBG_Printf("HIF HW ERR3: Tx No Descriptor (Host tries to read data with no hif output queue set)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR2_TX_SMALLER )
    {
        DBG_Printf("HIF HW ERR2: Tx Smaller (Host tries to read data less than the output queue length)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR1_TX_UNDERRUN )
    {
        DBG_Printf("HIF HW ERR1: Tx Underrun (Host tries to read data but device was not able to put in data on spi/sdio bus)!\n");
    }

    if ( lu32IntRawStatus & HIF_INT_ERR0__SPI_CSN_FRAMING__SDIO_BUFFER_NUM_MISMATCH )
    {
        if (Hif.HostType == HOST_TYPE_SPIPLUS)
        {
            DBG_Printf("HIF HW ERR0: CSN Framing!\n");
        }
        else
        {
            DBG_Printf("HIF HW ERR0: Buffer Number mismatch - SDIO!\n");
        }
    }
#if DEBUG_SDIO_INFO
	DBG_Printf("0134[%x,%x]0160[%x,%x,%x,%x]\n", HW_READ_REG(0xAB00134),HW_READ_REG(0xAB00138),
	HW_READ_REG(0xAB00160),HW_READ_REG(0xAB00168),HW_READ_REG(0xAB00170),HW_READ_REG(0xAB00174));
	DBG_Printf("0100[%x,%x,%x,%x,%x,%x,%x,%x]\n", 
		HW_READ_REG(0xAB00100),HW_READ_REG(0xAB00104),HW_READ_REG(0xAB00108),HW_READ_REG(0xAB0010C),
		HW_READ_REG(0xAB00110),HW_READ_REG(0xAB00114),HW_READ_REG(0xAB00118),HW_READ_REG(0xAB0011C));
#endif
}

/**************************************************************************
**
** NAME              HiSdio_IrqHandler
** PARAMETERS:  priority - priority of HIF (SPI) Controller Interrupt
** RETURNS:        None.
** DESCRIPTION  This is the interrupt handler for HIF (SPI) Controller Interrupt
**
**************************************************************************/
NORELOC PUBLIC void SEC_TEXT_SDIO_FUNC HiSdio_IrqHandler(unsigned priority)
{
	uint32 status_reg;
	uint32 reg;

	status_reg = HW_READ_REG(HIF_INTERNAL_INT_RAWSTATUS);   /* tells us -> which interrupt occurred */

	/* clear all the causes unconditionally */
	HW_WRITE_REG(HIF_INTERNAL_INT_CLEAR, status_reg);

	//DBG_Printf("HIF_IRQ: %x\n", status_reg);
	if ( status_reg & HIF_INT_ERR9_HOST_SEND_DATA_NO_SHORT_BUF )
	{
		//DBG_Printf("HIF HW ERR9: Host tries to tx with no HIF short input!\n");
	}
	if ( status_reg & HIF_INT_ERR8_HOST_SEND_DATA_NO_LONG_BUF )
	{
		DBG_Printf("HIF HW ERR8: Host tries to tx with no HIF long input!\n");
	}
	if ( status_reg & HIF_INT_WARN_WRITE_SMC )
	{
		//DBG_Printf("HIF HW WARN:Write to smc warning!\n");
	}
	if ( status_reg & HIF_INT_WARN_READ_SMC )
	{
		//DBG_Printf("HIF HW WARN:Read from smc warning !\n");
	}
	if (status_reg & Hif.IntErrSources)
	{
		HI_PrintIrqErrors(status_reg);
		HW_WRITE_REG_BIT(SDIO_SOFT_RESET_REG, 0, 0, 0x1);
		lmac_Wait(5);
		HW_WRITE_REG_BIT(SDIO_SOFT_RESET_REG, 0, 0, 0x0);
	}
	if (status_reg & HIF_INT_INP_MSG_CMPL)
	{
		lmac_SetEvent(SYS_EVENT_HI_INP_READY_SDIO);
	}
	if (status_reg & HIF_INT_OUTP_MSG_CMPL)
	{
		lmac_SetEvent(SYS_EVENT_HI_OUT_CMPL_SDIO);
	}
}

#if DEBUG_SDIO_INFO
struct SaveOutputInfo{
	u32 channel;
	u32 msg;
	u32 framenum;
	u32 outputid;
	u32 outgetid;
	u32 prog;
	u32 Get;
	u32 Cmpl;
};

static struct SaveOutputInfo s_Saved_SDIO_output_info[2][8] = {0};
static u32 s_output_in = 0;
static u32 s_output_out = 0;

void ShowSavedOutputInfo()
{
	int i = 0;
	Console_SetPolling(1);
	for (i=0;i<8;i++){
		iot_printf("OUT-Ch%x,pMsg%x,Num%d,OPId+%d,Prog%d.\n",
			s_Saved_SDIO_output_info[0][i].channel,
			s_Saved_SDIO_output_info[0][i].msg,
			s_Saved_SDIO_output_info[0][i].framenum,
			s_Saved_SDIO_output_info[0][i].outputid,
			s_Saved_SDIO_output_info[0][i].prog);
	}
	for (i=0;i<8;i++){
		iot_printf("COMCh%x,Get%d,pMsg%x,Num%d,[%d:%d],[%d:%d].\n",
			s_Saved_SDIO_output_info[1][i].channel,
			s_Saved_SDIO_output_info[1][i].Get,
			s_Saved_SDIO_output_info[1][i].msg,
			s_Saved_SDIO_output_info[1][i].framenum,
			s_Saved_SDIO_output_info[1][i].outgetid,
			s_Saved_SDIO_output_info[1][i].outputid,
			s_Saved_SDIO_output_info[1][i].Cmpl,
			s_Saved_SDIO_output_info[1][i].prog);
	}
	Console_SetPolling(0);
}
#endif

/**************************************************************************
**
** NAME         HiSdio_ProcessOutputComplete
** PARAMETERS:  void
** RETURNS:     void
** DESCRIPTION  This task is called when processing the event SYS_EVENT_HI_OUT_CMPL_SDIO.
**              Here we process further the messages that have been completely
**              sent or recieved.
                LMAC--->HMAC,hmac have get msg,Hmac get the msg and parse it
**************************************************************************/
SEC_TEXT_SDIO_FUNC void  HiSdio_ProcessOutputComplete(void)
{
	HI_CHAN  *pChannel;
	unsigned  Cmpl;
	pChannel = &Hif.OutChan;
	Cmpl = pChannel->Cmpl;
	uint32 flags;

	if ((Hif_cfg.sdioInitstatus==SDIO_INIT_WAIT))
	{
		return;
	}

	while(Hif.OutGetChanId != Hif.OutPutChanId)
	{
		uint32     Desc_B;
		unsigned   DescNum;
		HI_MSG_HDR *pMsg;
		unsigned   Get;
		u8         OutItemsNum=0;

		/* Each DESC has 2 registers associated with it - (a)sram_offset (b)length + enable_bit.
		We will extract contents of register (b) */
		DescNum = (Hif.OutGetChanId  & pChannel->DescMask);
		Desc_B  = HW_READ_REG((uint32)pChannel->DescBase + HIF_OFFSET_B(DescNum));

		/* if DESC has NOT been UNprogrammed by the SPI H/W,  break out of loop. */
		if (Desc_B & HIF_DESC_BUSY_BIT)
		{
			break;
		}

		Get = Hif.OutItemGet;
		pMsg = Hif.OutItems[Get & (CFG_HI_MAX_OUT_ITEMS-1)];
		OutItemsNum = Hif.OutItemsNum[Hif.OutGetChanId & (CFG_HI_MAX_OUT_ITEMS-1)];
		ASSERT(OutItemsNum != 0,0x7676);
		ASSERT(OutItemsNum <= CFG_HI_MAX_OUT_ITEMS,0x7677);

		Hif.OutGetChanId++;
		Cmpl += OutItemsNum;   /* increment the counter for DESC queue */
		pChannel->Cmpl = Cmpl;
		#if DEBUG_SDIO_INFO
		s_Saved_SDIO_output_info[1][s_output_out&7].channel = (u32)pChannel;
		s_Saved_SDIO_output_info[1][s_output_out&7].Get = Get;
		s_Saved_SDIO_output_info[1][s_output_out&7].msg = (u32)pMsg;
		s_Saved_SDIO_output_info[1][s_output_out&7].framenum = OutItemsNum;
		s_Saved_SDIO_output_info[1][s_output_out&7].outputid = Hif.OutPutChanId;
		s_Saved_SDIO_output_info[1][s_output_out&7].outgetid = Hif.OutGetChanId;
		s_Saved_SDIO_output_info[1][s_output_out&7].prog = pChannel->Prog;
		s_Saved_SDIO_output_info[1][s_output_out&7].Cmpl = pChannel->Cmpl;
		s_output_out++;
		#endif
		if(pChannel->Cmpl > pChannel->Prog)
        {
            DBG_Printf("pChannel Cmpl:%d Prog:%d OutItemsNum:%d\n", pChannel->Cmpl, pChannel->Prog, OutItemsNum);
			#if DEBUG_SDIO_INFO
			ShowSavedOutputInfo();
			#endif
        }
       
		ASSERT( pChannel->Cmpl <= pChannel->Prog,0x7678);

		flags = OS_DisableFiqIrq_Internal();
		/* Since we just freed a DESC -- fill it with the next ready output item (if any) of OutItems[]*/
		HiSdio_ProgramOutput();
		OS_RestoreFiqIrq_Internal(flags);

		do {
			Get++;
			Hif.OutItemGet = Get;
			Hif.Outstanding--;
			if(Hif.Outstanding){
				//lmac_StartTimer(&hif_wdt_Timer,1000*1000/*1s*/);
				hif_sdio_wdt_Timer.CallRef=(void *)0x1;
			}
			else {
				//iot_printf("hif_wdt_Timer cancel\n");
				lmac_CancelTimer(&hif_sdio_wdt_Timer);
			}

			
			if (pMsg->MsgId & HI_CNF_BASE)   /* If we are sending a CNF message */
			{
				//force reboot msg check
				if ((pMsg->MsgId&WSM_MSG_ID_MASK) == (0x003C|HI_CNF_BASE)){
					system_reboot();
				}
				//iot_printf("HI_CNF_BASE MsgId %x\n",pMsg->MsgId);
				/* Program the input channel first - as soon as the host receives */
				HiSdio_ProgramInput(HI_MSG_TO_SDIO_MSG(pMsg));
			}
			else if ( pMsg->MsgId & HI_IND_BASE )
			{
				pMsg->MsgId = pMsg->MsgId & HI_MSG_ID_MASK;   /* remove the 'Seq' part from 'pMsg->MsgId'. */
				HiSDIOMsg_Release(pMsg);
				HiSdio_InpChan_Check();
			}
#if ATCMD_SDIO_PRJ
			else if(pMsg->MsgId & HI_ATCMD_BASE )
			{
				pMsg->MsgId = pMsg->MsgId & HI_MSG_ID_MASK;   /* remove the 'Seq' part from 'pMsg->MsgId'. */
				HiSDIOMsg_Release(pMsg);
				HiSdio_InpChan_Check();
			}
#endif			
			pMsg = Hif.OutItems[Get & (CFG_HI_MAX_OUT_ITEMS-1)];

            if(Hif.OutItemGet > pChannel->Prog)
            {
               DBG_Printf("Hif OutItemGet:%d Prog:%d OutItemsNum:%d\n", Hif.OutItemGet, pChannel->Prog, OutItemsNum);
			   #if DEBUG_SDIO_INFO
			   ShowSavedOutputInfo();
			   #endif
            }

			ASSERT(Hif.OutItemGet  <= pChannel->Prog,0x7679);			
		}while(--OutItemsNum > 0);

		if (Hif.Outstanding == 0)
		{
			lmac_ClearPowerBusyEvent(SYS_PWR_EVENT_HI_OUTSTANDING_SDIO);
		}
	}
}

/**************************************************************************
**
** NAME         HiSdio_ProcessInputReady
** PARAMETERS:  void
** RETURNS:     void
** DESCRIPTION  This task is called when processing the event SYS_EVENT_HI_INP_READY_SDIO.
**              Here we process further the messages that have been completely
**              recieved from host.
**************************************************************************/
SEC_TEXT_SDIO_FUNC void HiSdio_ProcessInputReady(void)
{
	HI_MSG_HDR      *pMsg;
	HI_SDIO_MSG_HDR *CmdCnfMsg;
	HI_SDIO_MSG_HDR *pSdioMsg;
	HI_CHAN         *pChannel;
	uint32          uiMsgFlag;
	uint32          Desc_A;
	unsigned        DescIdex;
	uint16          Length;
	uint16          MsgId;
	unsigned        ReadCount = 0;

	if ((Hif_cfg.sdioInitstatus==SDIO_INIT_WAIT))
	{
		return;
	}

	while(1) {
		pChannel = &Hif.InpChan;
		if (pChannel->Cmpl == pChannel->Prog)
		{
			return;
		}

		/* Each DESC has 2 registers associated with it - (a)sram_offset (b)length + enable_bit.
		We will extract contents of register (b) */
		DescIdex = pChannel->Cmpl%pChannel->DescMask;
		Desc_A = HW_READ_REG((uint32)pChannel->DescBase + HIF_SDIO_INPUT_OFFSET(DescIdex));

		/* if DESC has NOT been UNprogrammed by the SPI H/W,  break out of loop. */
		if (Desc_A & BIT(17))
		{
			return;
		}
		if (ReadCount)
		{
			lmac_SetEvent(SYS_EVENT_HI_INP_READY_SDIO);
			break;
		}

		/* fetch the 'item' (from InpItems[]) corresponding to this UNprogrammed 'DESC' */
		/* remove the wsm_tx_header flag->4byte */
		pSdioMsg =(HI_SDIO_MSG_HDR *) Hif.InpItems[DescIdex];
		pMsg = (HI_MSG_HDR *)(SDIO_MSG_TO_HI_MSG(pSdioMsg));

		/* 'Desc_b' stores the message length in terms of number of '16-bit words' */
		Length = ((uint16)(Desc_A >> 18) & 0xFFF) << 1;   // convert it to 'Bytes' and subtract checksum size
		// LOG_DATA2(DBG_I_HIF,  "HI_Input Rx (Id=0x%x, Len=%d)\n", pMsg->MsgId, pMsg->MsgLen);
		if (Length < pMsg->MsgLen)
		{
			iot_printf("=======>MsgLen ERR1 %x:%x\n\n",Length,pMsg->MsgLen);
			for (int i=0;i<g_host_tx_limit_sdio;i++)
			{
				iot_printf("==%d=%x\n",i,HW_READ_REG(pChannel->DescBase + HIF_SDIO_INPUT_OFFSET(i)));
			}
			dump_mem(pSdioMsg, 64);
		}
		ASSERT(Length >= pMsg->MsgLen, PLAT_ERROR_CODE_6);   /* both are in 'bytes' */
		/* 'Seq' was added into MS Bits of 'pMsg->MsgId' for message synchronization between Host & Device. */
		MsgId = pMsg->MsgId;
		if (HI_GET_MSG_SEQ(MsgId) != (Hif.InpMsgIndex & HI_MSG_SEQ_RANGE))
		{
			iot_printf("=====>MsgId(%x) ERR2\n\n",MsgId);
			//LMAC_BREAK_1(PLAT_ERROR_CODE_32, MsgId);
		}
		//iot_printf("MsgId %x:%d:%d| %x\n",MsgId,(Hif.InpMsgIndex & HI_MSG_SEQ_RANGE), HI_GET_MSG_SEQ(MsgId),pSdioMsg);
		pMsg->MsgId = MsgId & HI_MSG_ID_MASK;   /* remove the 'Seq' part from 'pMsg->MsgId'. */

		pChannel->Cmpl++;

		Hif.InpItemGet++;
		ReadCount = 1;
		Hif.InpMsgIndex++;

		/*dec wsm_tx_header flag 4bytes*/
		pMsg->MsgLen = SDIO_MSGLEN_TO_HI_MSGLEN(pMsg->MsgLen);

		pSdioMsg->EncHdr.SourceAddr = SM_PTR_TO_PAS_ADDR(pSdioMsg) >> 2;
		pSdioMsg->EncHdr.DestAddr = SM_PTR_TO_PAS_ADDR(pSdioMsg) >> 2;

		HiSDIOMsg_Receive(pMsg);   /* pass the recieved message to upper layers. */
	}
}

NORELOC PRIVATE void ITCM_PRI3_FLASH_FUNC HiSdio_ProcessOutputFlush(void)
{
	HI_CHAN  *pChannel;
	unsigned Cmpl;
    uint32 flags =OS_DisableFiqIrq();
	
	pChannel = &Hif.OutChan;
	Cmpl = pChannel->Cmpl;

	if (Hif.Outstanding == 0)
	{
		lmac_ClearPowerBusyEvent(SYS_PWR_EVENT_HI_OUTSTANDING_SDIO);
	}

	while(Hif.OutItemGet != Hif.OutItemPut)
	{
		HI_MSG_HDR *pMsg;
		unsigned   Get;
		u8         OutItemsNum=0;

		Get = Hif.OutItemGet;
		pMsg = Hif.OutItems[Get & (CFG_HI_MAX_OUT_ITEMS-1)];

		Get++;
		Hif.OutItemGet = Get;

		Hif.Outstanding--;
		if ( pMsg->MsgId & HI_IND_BASE )
		{
			pMsg->MsgId = pMsg->MsgId & HI_MSG_ID_MASK;   /* remove the 'Seq' part from 'pMsg->MsgId'. */
			HiSDIOMsg_Release(pMsg);
		}
		else {
			Console_SetPolling(1);
			iot_printf(" pMsg->MsgId %x\n", pMsg->MsgId);
			ASSERT(0,0x7679);
		}
		//ASSERT(Hif.OutItemGet  <= pChannel->Prog,0x7678);

		if (Hif.Outstanding == 0)
		{
			lmac_ClearPowerBusyEvent(SYS_PWR_EVENT_HI_OUTSTANDING_SDIO);
		}
	}

	OS_RestoreFiqIrq(flags);
}

NORELOC PUBLIC void ITCM_PRI3_FLASH_FUNC HiSdio_Show()
{
	DBG_Printf("HIF outchan %d:%d\n",Hif.OutChan.Cmpl,Hif.OutChan.Prog);
	DBG_Printf("HIF inchan %d:%d,%d \n",Hif.InpChan.Cmpl,Hif.InpChan.Prog,Hif.InpItemGet);
}

NORELOC  PUBLIC void ITCM_PRI3_FLASH_FUNC HiSdio_Init(HI_SDIO_MSG_HDR **pInpBufs, unsigned NumBufs, unsigned BufSize)
{
	unsigned    i;
	uint32      HifIntCauses;


	DBG_Printf("HiSdio_Init \n");
	HW_WRITE_REG_BIT(0x161010DC,1,0,0);//de-latch sdio sw&hw
	ASSERT(NumBufs <= HIF_INP_NUM_DESCS, 0x8475);

	memset(&Hif, 0, sizeof(Hif));
	Hif.HostType = HOST_TYPE_SDIO;

	//SM_Region.Var.SdioTxCnt = 0;
	HiSdioInputChanCntInit();
	lmac_RegisterEventHandler(SYS_EVENT_HI_OUT_CMPL_SDIO, HiSdio_ProcessOutputComplete);
	lmac_RegisterEventHandler(SYS_EVENT_HI_INP_READY_SDIO, HiSdio_ProcessInputReady);

	Hif.InpChan.DescBase = HIF_INPUP_CHAN_POINTER_BASE;
	Hif.InpChan.DescMask = HIF_INP_NUM_DESCS;

	for(i=0;i<HIF_INP_NUM_DESCS;i++){
		HW_WRITE_REG(Hif.InpChan.DescBase + HIF_SDIO_INPUT_OFFSET(i),0); 
	}

	//Hif.InpChanSmall.DescBase = HIF_INPUP_CHAN_POINTER_BASE + HIF_OFFSET_A(HIF_INP_NUM_DESCS_BIG);
	//Hif.InpChanSmall.DescMask = HIF_INP_NUM_DESCS_SMALL ; 

	Hif.OutChan.DescBase = HIF_OUTPUT_CHAN_POINTER_BASE;
	Hif.OutChan.DescMask = HIF_OUTP_NUM_DESCS - 1; //can't change define by hw  HIF_INP_NUM_DESCS must == 4

	for(i=0;i<HIF_OUTP_NUM_DESCS;i++){
		HW_WRITE_REG(Hif.OutChan.DescBase + HIF_OFFSET_B(i),0);
	}

	Hif.OutPutChanId=0;    /* the initial index */
	Hif.OutGetChanId=0;    /* the initial index */
	Hif.InpUploadTxCnfId=NumBufs;

	Hif.InpBufSize = BufSize & 0xffff;   //low 16bit for bigbuffer bufsize
	// _HiSdio_Reset_Resume();

	//soft reset
	HW_WRITE_REG_BIT(SDIO_SOFT_RESET_REG, 0, 0, 0x1);
	lmac_Wait(5);
	HW_WRITE_REG_BIT(SDIO_SOFT_RESET_REG, 0, 0, 0x0);

	/*short buffer first addr, short buffer addr >= FirstShortBufAddr*/
	//	Hif.FirstShortBufAddr =(uint32 *) ((char *)pInpBufs[g_hif_input_num-1] + Hif.InpBufSize);
	for (i=0; i<NumBufs; i++)
	{
		//iot_printf("pInpBufs[%d],%x\n",i,pInpBufs[i]);
		HiSdio_ProgramInput(pInpBufs[i]);
	}

	HW_WRITE_REG(HIF_LONG_CHANNEL_NUM, 0);
	HW_WRITE_REG(HIF_CHANNEL_LENGHT,((Hif.InpBufSize) << 12)|0xfff);//bit[12:23]long buffersize, bit[0:11] =1728/2

#if	ENABLE_HIF_RECOVERY
	//IRQ_RegisterHandler(DEV_INT_NUM_I2C_SW, HiSdio_Hw_channel_clean_Irq);
#endif
	IRQ_RegisterHandler(DEV_INT_NUM_HIF, HiSdio_IrqHandler);

	HW_WRITE_REG(HIF_INTERNAL_INT_CLEAR, HIF_INT_CAUSES);
	/* Enable HIF Controller Interrupt */
	HifIntCauses = HIF_INT_CAUSES;

	Hif.IntErrSources = HifIntCauses & HIF_INT_ERR_ALL ;
	Hif.IntErrSources|=(HIF_INT_ERR0__SPI_CSN_FRAMING__SDIO_BUFFER_NUM_MISMATCH);
	Hif.IntErrSources&=~(HIF_INT_ERR2_TX_SMALLER);	

	HW_WRITE_REG(HIF_INTERNAL_INT_ENABLE, HifIntCauses);

	//this bit fill clear in host ,to indicate host is initial oK
	//Hif.IntErrSources|=(HIF_INT_ERR8_HOST_SEND_DATA_NO_LONG_BUF);
	HW_WRITE_REG(HIF_INTERNAL_INT_ENABLE, HifIntCauses|HIF_INT_ERR8_HOST_SEND_DATA_NO_LONG_BUF);
	//DBG_Printf("HifIntCauses +%x\n",HifIntCauses);
	//iot+sdio used this bit to show host driver have been rmmod
	//so set it when iot, remove it when host rmmod
	//HW_WRITE_REG_BIT(HIF_CONFIG_REG,16,16,1);

	SDIO_Thread_Cmd_Init();

#if ATCMD_SDIO_PRJ
	SDIO_AT_Cmd_Init();
#endif

}

ITCM_PRI3_FLASH_FUNC void  HiSDIOMsg_Init()
{
	unsigned        i;
	unsigned        cnt=0;
	uint32	HIF_CTLRegValue; 
	uint32  HIF_CCCRRegValue;

	HI_MSG_HDR      *InpBufs[g_host_tx_limit_sdio];

	HIF_CTLRegValue = HW_READ_REG(HIF_CONTROL_REG);
	HIF_CCCRRegValue = HW_READ_REG(HIF_CCCR);
	DBG_Printf("HiSDIOMsg_Init CTL:0x%x CCCR:0x%x\n",HIF_CTLRegValue, HIF_CCCRRegValue);

	hal_TaskSuspendAll();
	for (i=0; i<g_host_tx_limit_sdio; i++)
	{
		InpBufs[cnt] = (HI_MSG_HDR *)HiSdio_Get_HiInpBuffer(i+g_host_tx_limit);
		if (InpBufs[cnt]){
			cnt++;
		}
	}
	HiSdio_Init((HI_SDIO_MSG_HDR **)InpBufs, cnt, SYS_MAX_INP_MSG_SIZE);
	Hif_cfg.sdioInitstatus=SDIO_INIT_START;//must not delete
	hal_TaskResumeAll();
}
#endif

//this will call auto in wifi initial 
PUBLIC void ITCM_PRI3_FLASH_FUNC HIF_sdioInit(void)
{
#if USE_HI_SDIO
	DBG_Printf("HIF_Init sdioInitstatus++%d \n",Hif_cfg.sdioInitstatus);

	/*SDIO MUX*/
	//SDIO_DAT2
	HW_WRITE_REG_BIT(0x1740000c,3,0,1);
	//SDIO_DAT3
	HW_WRITE_REG_BIT(0x1740000c,19,16,1);
	//SDIO_CMD
	HW_WRITE_REG_BIT(0x17400010,3,0,1);
	//SDIO_CLK
	HW_WRITE_REG_BIT(0x17400010,19,16,1);
	//SDIO_DAT0
	HW_WRITE_REG_BIT(0x17400014,3,0,1);
	//SDIO_DAT1
	HW_WRITE_REG_BIT(0x17400014,19,16,1);
	//SDIO_PULLUP 
	HW_WRITE_REG_BIT(0x1740000c, 12, 11, 0x1);
	HW_WRITE_REG_BIT(0x1740000c, 28, 27, 0x1);
	HW_WRITE_REG_BIT(0x17400010, 12, 11, 0x1);
	HW_WRITE_REG_BIT(0x17400010, 28, 27, 0x1);
	HW_WRITE_REG_BIT(0x17400014, 12, 11, 0x1);
	HW_WRITE_REG_BIT(0x17400014, 28, 27, 0x1);

	SDIO_Init_Gpio();
	lmac_InitTimer(&hif_sdio_wdt_Timer,HifSdio_Wdt,0);
#endif
}

/**************************************************************************
**
** NAME              HiSdio_ProgOutput
** PARAMETERS   pMsg - specifies the message to be sent over the host interface.
** RETURNS         void
** DESCRIPTION  Put items in the host interface output queue to send them out through
**                        the SPI interface.
**
**************************************************************************/
NORELOC PUBLIC void SEC_TEXT_SDIO_FUNC HiSdio_ProgOutput(HI_MSG_HDR *pMsg)
{
#if USE_HI_SDIO
	unsigned        Put;

	uint32 flags = OS_DisableFiqIrq_Internal();

	ASSERT(pMsg != NULL, 0x84174);

	if ((pMsg->MsgId & WSM_MSG_ID_MASK) == WSM_HI_RX_IND_ID){
		if (!HOST_SDIO_INIT_DONE() || (atbm_wifi_is_iftype_station() && !g_host_can_rx_data)){
			OS_RestoreFiqIrq_Internal(flags);
			if (!HOST_SDIO_INIT_DONE()){
				iot_printf("SDIO not init done, just release buffer\n");
			}
			else {
				/* too many print */
				//iot_printf("Host not config network info, just release buffer\n");
			}
			//free tx msg
			SYS_HiIndMsgSent(pMsg);
			HiSdio_Rx2SdioCntDec();
			return;
		}
		else {
			HiSdio_Rx2SdioInputCntInc();
		}
	}

	if ((0 == (pMsg->MsgId & HI_IND_BASE)) &&  (0 == (pMsg->MsgId & HI_ATCMD_BASE)))
	{
		pMsg->MsgId |= HI_CNF_BASE;
	}

	Hif.Outstanding++;
	if (Hif.Outstanding == 1)
	{
		lmac_SetPowerBusyEvent(SYS_PWR_EVENT_HI_OUTSTANDING_SDIO);
		//some custom will not initial hif_sdio_wdt_Timer
		//we must check this hif_sdio_wdt_Timer have been initialed
		if(hif_sdio_wdt_Timer.Callback){
			hif_sdio_wdt_Timer.CallRef = 0;
			lmac_StartTimer(&hif_sdio_wdt_Timer,1000*1000/*1s*/);
		}
		//iot_printf("hif_wdt_Timer start\n");
	}

	//psw_flag = lmac_DisableIrq();
	Put = Hif.OutItemPut;

	if ((unsigned)(Put - Hif.OutItemGet) >= CFG_HI_MAX_OUT_ITEMS)
	{   /* there is no vacant space in Hif.OutItems[] */
		ASSERT(0, 0x84130);
	}

	/* queue the item onto the TX SW queue OutItems[] */
	Hif.OutItems[Put & (CFG_HI_MAX_OUT_ITEMS-1)] = pMsg;
	Put++;
	Hif.OutItemPut = Put;

	//LOG_DATA3(DBG_I_HIF,  "Outstanding++ %d Seq_MsgId=0x%x at OutItems[%d] \n",Hif.Outstanding, pMsg->MsgId, Put-1);
	/* if there is a VACANCY in O/P HW DESC queue,  fill it */
	if ( (int)(Hif.OutPutChanId - Hif.OutGetChanId) < HIF_OUTP_NUM_DESCS )
	{
		HiSdio_ProgramOutput();
	}

	OS_RestoreFiqIrq_Internal(flags);
#endif
}

/**************************************************************************
**
** NAME               HiSdio_ProgramOutput
** PARAMETERS:   None.
** RETURNS:         None.
** DESCRIPTION   This function is called when atleast one O/P HW Desc is free. It is called
**                         to queue the O/P SW Item onto the free Desc.
**************************************************************************/
SEC_TEXT_SDIO_FUNC void HiSdio_ProgramOutput(void)
{
#if USE_HI_SDIO
	HI_CHAN *       pChannel;
	HI_MSG_HDR *    pMsg;
	unsigned        Prog;
	unsigned        DescNum;
	uint32          Desc_A, Desc_B;
	uint32          RxFrameNum=0;
	uint16          MsgId;
	u32 			TotalLen =0;
	u32			offload = 0;
	u32			NextMsg = 0;
	uint32 flags = OS_DisableFiqIrq_Internal();

	pChannel = &Hif.OutChan;
	Prog = pChannel->Prog;
	if ( Hif.OutItemPut == Prog)
	{
		OS_RestoreFiqIrq_Internal(flags);
		return;
	}
	
	pMsg = Hif.OutItems[Prog & (CFG_HI_MAX_OUT_ITEMS-1)];

	MsgId = pMsg->MsgId&HI_MSG_ID_MASK;
	/* embed Sequence Num info in 'MsgId' parameter */
	MsgId = HI_PUT_MSG_SEQ(MsgId, Hif.OutPutChanId);
	//LOG_DATA(DBG_ALWAYS,"OutMsgId=%x\n",MsgId);
	
	pMsg->MsgId = MsgId;
	TotalLen += pMsg->MsgLen; 		
	Prog++;
	RxFrameNum++;

	Hif.OutItemsNum[Hif.OutPutChanId & (CFG_HI_MAX_OUT_ITEMS-1)] = RxFrameNum;
	DescNum = (Hif.OutPutChanId & (HIF_OUTP_NUM_DESCS - 1));

	Desc_A = (u32)(pMsg);
	if ((Desc_A & PAC_BASE_VADDRESS) == PAC_BASE_VADDRESS){
		Desc_A &= ~PAC_BASE_VADDRESS;
		Desc_A |= (PAC_BASE_MEM_ADDRESS | BIT(22));
	}
	Desc_A = SM_PTR_TO_PAS_ADDR(Desc_A) >> 2;/*byte to word*/

	HW_WRITE_REG(pChannel->DescBase + HIF_OFFSET_A(DescNum),   Desc_A);       /* NOTE: 'DescBase' is a 32-bit pointer. */
	Desc_B = HIF_MAKE_DESC_B(  ((TotalLen+1)/2)  ); /* this will also set BUSY BIT */
	HW_WRITE_REG((uint32)pChannel->DescBase + HIF_OFFSET_B(DescNum),   Desc_B);
	//Prog++;
	Hif.OutPutChanId++;
	pChannel->Prog = Prog;
	#if DEBUG_SDIO_INFO
	s_Saved_SDIO_output_info[0][s_output_in&7].channel = (u32)pChannel;
	s_Saved_SDIO_output_info[0][s_output_in&7].msg = (u32)pMsg;
	s_Saved_SDIO_output_info[0][s_output_in&7].framenum = RxFrameNum;
	s_Saved_SDIO_output_info[0][s_output_in&7].outputid = Hif.OutPutChanId;
	s_Saved_SDIO_output_info[0][s_output_in&7].prog = pChannel->Prog;
	s_output_in++;
	#endif
	OS_RestoreFiqIrq_Internal(flags);
#endif
}

NORELOC  PRIVATE void SEC_TEXT_SDIO_FUNC HiSdio_ProgramChannel(HI_CHAN *pChannel, HI_SDIO_MSG_HDR *pMsg,  unsigned DescIdex)
{
#if USE_HI_SDIO
	uint32  Desc_A = 0;

	/*  Each DESC has 2 registers associated with it -  (a)sram_offset  | enable_bit  |  length  */
	Desc_A |= (SM_PTR_TO_PAS_ADDR(pMsg)>>2) | (BIT(17));
	//DBG_Printf(" input Desc_B=0x%x,DescNum=%d\n",Desc_A, DescIdex);
	HW_WRITE_REG(pChannel->DescBase + HIF_SDIO_INPUT_OFFSET(DescIdex),   Desc_A);       /* NOTE: 'DescBase' is a 32-bit pointer. */
	pChannel->Prog++;
	
#if SDIO_DEBUG
	if(pChannel->Prog-pChannel->Cmpl > SYS_HOST_TX_LIMIT_SDIO){
		
		int i=0;
		int iDescIdex=pChannel->Prog;

		iot_printf("ProgramChannel %x DescIdex %d\n",pChannel->DescBase + HIF_SDIO_INPUT_OFFSET(DescIdex),DescIdex);
		for(i=0;i<pChannel->Prog-pChannel->Cmpl;i++){
			iDescIdex--;			
			DescIdex = iDescIdex%pChannel->DescMask ;
			iot_printf("ProgramChannel %x\n",HW_READ_REG(pChannel->DescBase + HIF_SDIO_INPUT_OFFSET(DescIdex)));
		}
	}
#endif  //#if SDIO_DEBUG

	ASSERT(pChannel->Prog-pChannel->Cmpl<=g_host_tx_limit_sdio, 0x7878);
	HiSdioInputChanInc();
	//iot_printf("txsdio Prog %d Cmpl %d\n",pChannel->Prog,pChannel->Cmpl);
	//HW_WRITE_REG(SDIO_WR_TEST_REG,pChannel->Prog);
#endif
}

/*used this to let host know how much input buffer free*/
SEC_TEXT_SDIO_FUNC void HiSdio_InpChan_Check()
{
#if USE_HI_SDIO
	if (!Hif.bNotNeedTxcnfEvent) {
		HI_CHAN* pChannel;

		pChannel = &Hif.InpChan;
		if (Hif.InpUploadTxCnfId + (g_host_tx_limit_sdio / 3) <= pChannel->Prog) {
			//update input chan event to host
			if (!LMACtoUMAC_EventIndicationSdio(0, HOST_SDIO_INPUTCHAN_EVENT_ID, (u8*)&pChannel->Prog, sizeof(pChannel->Prog))) {
				Hif.InpUploadTxCnfId = pChannel->Prog;
			}
		}
	}
#endif
}

SEC_TEXT_SDIO_FUNC void  HiSdio_ProgramInput(HI_SDIO_MSG_HDR *pBuf)
{
#if USE_HI_SDIO
	HI_CHAN     *pChannel;
	unsigned DescIdex;
	uint32 flags = OS_DisableFiqIrq_Internal();

	pChannel = &Hif.InpChan;
	
	/* We can't program (add) beyond the no. of elements in Hif.InpItems[] */
	/* queue the item onto the RX SW queue InpItems[] */
	DescIdex = pChannel->Prog%pChannel->DescMask ;
	
	Hif.InpItems[DescIdex] = pBuf;
	
	/* queue it in the RX HW DESC queue */
	HiSdio_ProgramChannel(pChannel, pBuf, DescIdex);		
	HiSdio_InpChan_Check();
	OS_RestoreFiqIrq_Internal(flags);
#endif
}

/**************************************************************************
**
** NAME         HiSdio_ProgInput
**
** PARAMETERS:  pMsg -  Pointer to message
**
** RETURNS:     void.
**
** DESCRIPTION  Function to free Tx Cnf buffers not sent back to host
**
**************************************************************************/
SEC_TEXT_SDIO_FUNC void  HiSdio_ProgInput(HI_MSG_HDR * pMsg)
{
#if USE_HI_SDIO
	HiSdio_ProgramInput(HI_MSG_TO_SDIO_MSG(pMsg));
#endif
}

SEC_TEXT_SDIO_FUNC void  HiSDIOMsg_Release(HI_MSG_HDR * pMsg)
{
#if USE_HI_SDIO
	unsigned    Put;
	if ((pMsg->MsgId & WSM_MSG_ID_MASK) == WSM_HI_RX_IND_ID){
		HiSdio_Rx2SdioOutputCntInc();
	}
	SYS_HiIndMsgSent(pMsg);
#endif
}

//host set bit 12 ,when setup
bool HOST_SDIO_INIT_DONE()
{
#if USE_HI_SDIO
	return ((HW_READ_REG(HIF_CONTROL_REG) & HIF_CONTROL_WLAN_WUP) && (Hif_cfg.sdioInitstatus==SDIO_INIT_DONE));
#else
	return false;
#endif
}

//wifi can wakeup host check
bool HOST_SDIO_can_wakeup_host()
{
#if USE_HI_SDIO
	return (Hif_cfg.sdioInitstatus == SDIO_INIT_WAIT);
#else
	return false;
#endif
}

//wifi can adapt lwip tmr
bool HI_SDIO_Can_Adapt_Tcp_Tmr(void)
{
#if USE_HI_SDIO
	return ((Hif_cfg.sdioInitstatus == SDIO_INIT_WAIT) || (Hif_cfg.sdioInitstatus == SDIO_INIT_START));
#else
	return false;
#endif
}

//set if support other ip packets received, except of TCP&UDP
bool HI_SDIO_Support_OtherIP_In_Sleep(void)
{
	return FALSE;
}

#if USE_HI_SDIO
void HIF_sdio_setup()
{
	// sdio mux resume when starting up indication
	HW_WRITE_REG_BIT(0x1740000c,3,0,1); //DAT2
	HW_WRITE_REG_BIT(0x1740000c,19,16,1); //DAT3
	HW_WRITE_REG_BIT(0x17400010,3,0,1); //CMD
	HW_WRITE_REG_BIT(0x17400010,19,16,1); //CLK
	HW_WRITE_REG_BIT(0x17400014,3,0,1); //DAT0
	HW_WRITE_REG_BIT(0x17400014,19,16,1); //DAT1
	
	HW_WRITE_REG_BIT(0x1740000c, 12, 11, 0x1);
	HW_WRITE_REG_BIT(0x1740000c, 28, 27, 0x1);
	HW_WRITE_REG_BIT(0x17400010, 12, 11, 0x1);
	HW_WRITE_REG_BIT(0x17400010, 28, 27, 0x1);
	HW_WRITE_REG_BIT(0x17400014, 12, 11, 0x1);
	HW_WRITE_REG_BIT(0x17400014, 28, 27, 0x1);
	/*
	reset sdio,需要注意该reset不能完全清除sdio错误导致的问题
	所以需要在逻辑到保证不能再sdio通讯一半时去掉电host
	如果出现sdio通讯一半恢复不了了,那么需要将sdio掉电才能恢复,也就是进入一次完整的lightsleep过程
	可以通过Hif_cfg.b_needInitSdio 是否为1判断中间sdio有没有掉电
	*/
	HiSdio_Soft_Reset();

	iot_printf("HIF_sdio_setup\n");
	HifSdio_Init();
	HiSDIOMsg_Init();
	//send first sdio msg to host
	HI_SDIO_StartUp_Indication();
}

void SDIO_Startup_Indication_OK(void)
{
	//set tcp timer low power off
	tcp_timer_update_itvl_250();
	//updata sta scan period to 1s
	sta_update_scan_period_1();
}

void SDIO_ForceRst()
{
	//-----------------------------------------------
	//还没有进入等6441 进入休眠,用户或者远程又想唤醒,强制sdio reset 与主机重新同步
	//同时唤醒主机
	//-----------------------------------------------
	/* close sdio alive timer last set*/
	if (check_alive_sdio.is_alloc && check_alive_sdio.is_start){
		System_timer_cancel(check_alive_sdio.timer);
		check_alive_sdio.is_start = false;
	}
	//设置状态机,防止sdio rx ready与tx complete执行
	Hif_cfg.sdioInitstatus=SDIO_INIT_WAIT;
	//关闭主机
	gpio_output_value(wakeup_host_gpio,0);
	//清除sdio缓存buffer
	HiSdio_ProcessOutputFlush();
	//重新唤醒主机
	gpio_output_value(wakeup_host_gpio,1);
	//初始化sdio
	HIF_sdio_setup();
	//修改状态ji
	Hif_cfg.sdioInitstatus=SDIO_INIT_START;
	//iot_printf("wakeup_host_gpio %x\n",HW_READ_REG(0x17400004));
	//gpio_output_value(sdioinit_indicate_gpio,0);
	//禁止light sleep
	HiSdio_SetPowerBusyEvent();
}

/*************************************************
*   SDIO Status Machine
*************************************************/
void HI_WakeupBT_Process(bool gpio_value, u8 excepted_status, bool go_sleep)
{
	//iot_printf("HI_WakeupBT %d %x\n",gpio_value,HW_READ_REG(0x17400004));
	iot_printf("HI_WakeupBT %d\n",gpio_value);
	iot_printf("status: %d\n", Hif_cfg.sdioInitstatus);

	if((Hif_cfg.sdioInitstatus) == excepted_status){
		iot_printf("after status: %d\n", Hif_cfg.sdioInitstatus);
		return;
	}

	switch(Hif_cfg.sdioInitstatus)
	{
	case SDIO_INIT_WAIT:
		if(gpio_value == Wakeup_Gpio_Data_Get()){
			//阻止light sleep
			HiSdio_SetPowerBusyEvent();
			//给host 上电,唤醒主机
			gpio_output_value(wakeup_host_gpio,1);
		    //初始化sdio
			HIF_sdio_setup();
			//修改状态ji
			Hif_cfg.sdioInitstatus=SDIO_INIT_START;
		}
		break;
	case SDIO_INIT_START:
		if (s_sdioInit_done){
			//sdio 通讯成功,修改状态机
			Hif_cfg.sdioInitstatus=SDIO_INIT_DONE;
		}
		break;
	case SDIO_INIT_DONE:
		if(gpio_value != Wakeup_Gpio_Data_Get()){
			//用户按下了休眠按键,询问主机是否可以休眠,等待HIF_CONTROL_WLAN_WUP 被清除
			LMACtoUMAC_EventIndicationSdio(0,HOST_RMMOD_EVENT_ID,NULL,0);
			Hif_cfg.sdioInitstatus=SDIO_INIT_RMMOD;
		}
		break;
	case SDIO_INIT_RMMOD:
		//-----------------------------------------------------------------------------------------------
		//进入休眠的状态机改变只能在idle task修改,主要是为了防止HiSdio_ProcessOutputFlush导致的临界区问题
		//-----------------------------------------------------------------------------------------------
		if (xTaskGetIdleTaskHandle() != xTaskGetCurrentTaskHandle())
		{
			iot_printf("ERROR!!! SDIO_INIT_RMMOD status should be called in IDLE task...\n");
			return;
		}
		//host sdio have been sleep
		//host 驱动清除了HIF_CONTROL_WLAN_WUP,同意进入休眠
		if((HW_READ_REG(HIF_CONTROL_REG)&HIF_CONTROL_WLAN_WUP)==0){
			if((gpio_value != Wakeup_Gpio_Data_Get()) && (virtual_wakeup_gpio==0)){
				//-----------------------------------------------
				//关闭主机,准备进入休眠
				//-----------------------------------------------
				gpio_output_value(wakeup_host_gpio,0);
				iot_printf("sleep_host_gpio\n");
				Hif_cfg.sdioInitstatus=SDIO_INIT_WAIT;
			}
			else
			{
				//-----------------------------------------------
				//还没有进入等6441 进入休眠,用户或者远程又想唤醒
				//-----------------------------------------------
				/* close sdio alive timer last set*/
				if (check_alive_sdio.is_alloc && check_alive_sdio.is_start){
					System_timer_cancel(check_alive_sdio.timer);
					check_alive_sdio.is_start = false;
				}
				//设置状态机,防止sdio rx ready与tx complete执行
				Hif_cfg.sdioInitstatus=SDIO_INIT_WAIT;
				//关闭主机
				gpio_output_value(wakeup_host_gpio,0);
				//清除sdio缓存buffer
				HiSdio_ProcessOutputFlush();
				//重新唤醒主机
				gpio_output_value(wakeup_host_gpio,1);
				//初始化sdio
				HIF_sdio_setup();
				//修改状态ji
				Hif_cfg.sdioInitstatus=SDIO_INIT_START;
				//iot_printf("wakeup_host_gpio %x\n",HW_READ_REG(0x17400004));
				//gpio_output_value(sdioinit_indicate_gpio,0);
				//禁止light sleep
				HiSdio_SetPowerBusyEvent();
			}
		}
		break;
	}
	iot_printf("after status: %d\n", Hif_cfg.sdioInitstatus);
	//s_sdioStatus_detect = Hif_cfg.sdioInitstatus;xff
	if ((Hif_cfg.sdioInitstatus != excepted_status)&&(excepted_status!=0xff)){
		iot_printf("WARN!!! Unmatched excepted status %x...\n", excepted_status);
	}
}

/*************************************************
*   SDIO Thread Create&Part Cmd Process
*************************************************/




PRIVATE int atbm_sdio_customer_cmd_parse(uint32 cmd_id, uint8 *cmd_buff)
{
	int ret = 0;

	// example customer command deal with
	switch (cmd_id){
		case 0:
		{
			struct sdio_customer_cmd_req req;
			memset(&req, 0, sizeof(req));
			strcpy(req.data, "hello123");
			atbm_wifi_customer_private_event_to_sdio((u8 *)&req,sizeof(struct sdio_customer_cmd_req));
			break;
		}
		case 1: 
		{	// 1 --> ap deauth
			ap_deauth(g_vmac, cmd_buff);//first 6 bytes mac addr, no return
			break;
		}
		default:
		{
			ret = -1;
			break;
		}
	}

	return ret;
}

PRIVATE void sdio_at_cmd_thread()
{
	HI_SDIO_AT_CMD_INFO *cmd_info = (HI_SDIO_AT_CMD_INFO *)&at_cmd_info;
	int ret = 0;

	//while (1){
	//	hal_pend_semaphore(&at_cmd_info.sem_sync,-1);
		hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
		if (cmd_info->is_new_cmd){
			switch(cmd_info->cmd_type){
				case AT_CMD_CHANNEL:
					atbm_wifi_set_channel(cmd_info->wifi_set.channel);
					iot_boot_volatile_sect.wifi_param.channel_no = cmd_info->wifi_set.channel;	
					atbmwifi_flash_param_wificonfig_change_force();
					break;
				case AT_CMD_SDIO_SCAN:
					atbmwifi_scan_printf(0);
					ret = atbm_wifi_scan();
					break;
				case AT_CMD_AP_CFG:
#if CONFIG_APSTA_NAPT && !NAPT_SPI_BRIDGE
					iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;	
					flash_param_get_wifi_config(iot_boot_volatile_sect.default_wifi_mode);
					atbm_wifi_change_wifimode(iot_boot_volatile_sect.default_wifi_mode);
					atbmwifi_flash_param_wificonfig_change_force();	
#else
					if(atbm_wifi_is_iftype_station()){
						atbm_wifi_stop_station_call_task();
					}
					else {
						atbm_wifi_stopap_call_task();
					}
					atbm_wifi_startap_call_task();
					iot_boot_volatile_sect.valid_wifi_param= BOOT_VALID_FLAG;
					iot_boot_volatile_sect.default_wifi_mode = flash_default_wifi_mode_ap;	
					atbmwifi_flash_param_wificonfig_change_force();	
#endif
					break;
#if SMARTCONFIG_SUPPORT
				case AT_CMD_SMT_START:
					ret = AT_SmartStart_Proc(NULL);
					break;
				case AT_CMD_SMT_STOP:
					AT_SmartStop_Proc(NULL);
					break;
#endif
				case AT_CMD_AP_TOUCH_START:
					ret = atbm_wifi_ap_touch_start(cmd_info->ap_touch.no_notify);
					break;
				case AT_CMD_AP_TOUCH_STOP:
					atbm_wifi_ap_touch_Stop(1);
					break;
				case AT_CMD_ETF_TX_START:
					{
						#if CONFIG_ATBM_PRODUCT_TEST
						if (ETF_bStartTx || ETF_bStartRx){
							iot_printf("Error! already ETF_bStartRx/ETF_bStartTx, please stop first!\n");
							ret = -1;
						}
						else
						#endif
						{
							struct atbmwifi_etf_tx_cfg etf_tx_cfg;
							atbm_wifi_disconnect_call_task();
							memset(&etf_tx_cfg, 0, sizeof(etf_tx_cfg));
							etf_tx_cfg.channel = cmd_info->etf.channel;
							etf_tx_cfg.rate = cmd_info->etf.rate;
							etf_tx_cfg.mode = cmd_info->etf.mode;
							etf_tx_cfg.is40M = cmd_info->etf.is40M;
							etf_tx_cfg.ldpc = cmd_info->etf.ldpc;
							etf_tx_cfg.dataLen = cmd_info->etf.dataLen;
							ret = atbm_wifi_etf_tx_start_call_task(&etf_tx_cfg);
						}
						break;
					}
				case AT_CMD_ETF_SINGLETONE:
					#if CONFIG_ATBM_PRODUCT_TEST
					if (ETF_bStartTx || ETF_bStartRx){
						iot_printf("Error! already ETF_bStartRx/ETF_bStartTx, please stop first!\n");
						ret = -1;
					}
					else
					#endif
					{
						atbm_wifi_disconnect_call_task();
						ret = atbm_wifi_etf_tx_single_tone_call_task(cmd_info->etf.channel);
					}
					break;
				case AT_CMD_ETF_TX_STOP:
					ret = atbm_wifi_etf_tx_stop_call_task();
					break;
				case AT_CMD_ETF_RX_START:
					#if CONFIG_ATBM_PRODUCT_TEST
					if(ETF_bStartTx || ETF_bStartRx){
						iot_printf("Error! already ETF_bStartRx/ETF_bStartTx, please stop first!\n");
						ret = -1;
					}
					else
					#endif
					{
						hal_set_sleep_mode(HAL_NO_SLEEP);
						atbm_wifi_set_deauth(0);
						atbm_wifi_disconnect_call_task();
						ret = atbm_wifi_etf_rx_start_call_task(cmd_info->etf.channel, cmd_info->etf.is40M);
					}
					break;
				case AT_CMD_ETF_RX_STOP:
					ret = atbm_wifi_etf_rx_stop_call_task();
					break;
				case AT_CMD_ETF_RX_RESET:
					ret = atbmwifi_etf_reset_rx();
					break;
				case AT_CMD_SDIO_PARSE_CMD:
					ret = cli_process_cmd((char *)cmd_info->parse_cmd.cmd);
					if (ret == 1){
						ret = 0;
					}
					else {
						ret = -1;
					}
					break;
				case AT_CMD_SDIO_TIME:
				{
					HI_SDIO_TIME_REQ *pTimeReq=(HI_SDIO_TIME_REQ *)(cmd_info->pMsg+1);
					uint32 time = 0;

					if (!atbm_wifi_is_connect_ok()){
						iot_printf("wifi is not connect\n");
						ret = -1;
					}
					else if (!atbm_wifi_is_get_ipaddr_ok()) {
						iot_printf("ipaddr is not get\n");
						ret = -1;
					}
					else {
						sntp_query_Init();
						hal_sleep(1000);
						time = sntp_get_current_timestamp();
						sntp_localtime_r((time_t *)&time, &(pTimeReq->time));
						ret = 0;
					}
					break;
				}
				case AT_CMD_SDIO_CLEAR_WIFI_CFG:
					atbm_wifi_disconnect_call_task();
					atbm_wifi_clear_config();
					atbmwifi_update_rtc_wakeup(0);
					ret = 0;
					break;
				case AT_CMD_SDIO_START_KEEPALIVE:
				{
					HI_SDIO_CONN_PARAM_REQ *pKeepAliveReq=(HI_SDIO_CONN_PARAM_REQ *)(cmd_info->pMsg+1);
					ret = atbm_sdio_create_keepalive(pKeepAliveReq->index);
					break;
				}
				case AT_CMD_SDIO_STOP_KEEPALIVE:
				{
					HI_SDIO_CONN_PARAM_REQ *pKeepAliveReq=(HI_SDIO_CONN_PARAM_REQ *)(cmd_info->pMsg+1);
					ret = atbm_sdio_destroy_keepalive(pKeepAliveReq->index);
					break;
				}
				case AT_CMD_CUSTOMER_COMMAND:
				{
					HI_SDIO_CUSTOMER_CMD_REQ *pCmdReq=(HI_SDIO_CUSTOMER_CMD_REQ *)(cmd_info->pMsg+1);
					ret = atbm_sdio_customer_cmd_parse(pCmdReq->cmd_id,pCmdReq->cmd_buff);
					break;
				}
				case AT_CMD_CUSTOMER_DIRECT_BUFFER:
				{
					HI_SDIO_DIRECT_BUFFER_REQ *pCmdReq=(HI_SDIO_DIRECT_BUFFER_REQ *)(cmd_info->pMsg+1);
					iot_printf("get %s\n", pCmdReq->trans);
					sprintf(pCmdReq->trans, "%s get_OK", pCmdReq->trans);
					iot_printf("set %s\n", pCmdReq->trans);
					break;
				}
				case AT_CMD_FAST_CFG_RECV:
				{
					HI_SDIO_FAST_CFG_RECV_REQ *pCmdReq=(HI_SDIO_FAST_CFG_RECV_REQ *)((HI_SDIO_EXTEND_MSG *)cmd_info->pMsg+1);
					if(pCmdReq->enable){
						if(support_mgmt_frame_cb == false){
							support_mgmt_frame_cb = true;
							if(0 == atbm_wifi_is_connect_ok()){
								atbm_wifi_disconnect_call_task();
								atbmwifi_fast_cfg_channel(1);
							}
							fast_cfg_get_config = false;
							sys_thread_new("FAST_CFG", sdio_fast_cfg_recv_thread, pCmdReq, 1024, CONFIG_WORK_QUEUE_PRIORITY);
						}
					}
					else{
						if(support_mgmt_frame_cb){
							if(0 == atbm_wifi_is_connect_ok()){
								atbmwifi_fast_cfg_disable();
							}
							support_mgmt_frame_cb = false;
							fast_cfg_get_config = false;
						}
					}			
					break;
				}
				case AT_CMD_FAST_CFG_SEND:
				{
					HI_SDIO_FAST_CFG_RECV_REQ *pCmdReq=(HI_SDIO_FAST_CFG_RECV_REQ *)((HI_SDIO_EXTEND_MSG *)cmd_info->pMsg+1);
					if(pCmdReq->enable){
						if(sdio_fast_cfg_send_flag == false){
							sdio_fast_cfg_send_flag = true;
							sys_thread_new("FAST_CFG", sdio_fast_cfg_send_thread, pCmdReq, 1024, CONFIG_WORK_QUEUE_PRIORITY);	
						}		
					}
					else{
						sdio_fast_cfg_send_flag = false;
					}			
					break;
				}

				default:
					ret = 0xFFFF;
					iot_printf("invalid at cmd\n");
					break;
			}

			if (ret != 0xFFFF){
				HI_SDIO_GENERIC_REQ *req=(HI_SDIO_GENERIC_REQ *)(cmd_info->pMsg+1);
				if (ret){
					req->status = -1;
				}
				else {
					req->status = 0;
				}
				HiSdio_ProgOutput(cmd_info->pMsg);
			}
			cmd_info->is_new_cmd = 0;
			ret = 0;
		}
		hal_release_mutex(&at_cmd_info.mutex_protect);
	//}
}

NORELOC PRIVATE void ITCM_PRI3_FLASH_FUNC SDIO_Thread_Cmd_Init(void)
{
	if (!b_at_cmd_inited){
		memset(&at_cmd_info, 0, sizeof(at_cmd_info));
		hal_create_mutex(&at_cmd_info.mutex_protect);
		

		memset(&NetPattern_Info, 0, sizeof(NetPattern_Info));
		memset(&KeepAlive_Info, 0, sizeof(KeepAlive_Info));
		memset(&Wk_Ssid_Info, 0, sizeof(Wk_Ssid_Info));

		b_at_cmd_inited = 1;
	}
}

/*************************************************
*   SDIO Msg Command
*************************************************/
NORELOC PUBLIC ITCM_PRI3_FLASH_FUNC void HI_SDIO_ReadMemory(HI_MSG_HDR *pMsg)
{
	HI_MEM_READ_REQ * pReq;
	HI_MEM_READ_CNF * pCnf;
	uint32 *    src;
	uint32 *    dest;
	int         Length;
	uint32      IState=0;
	uint16      Flags;

	pReq = (HI_MEM_READ_REQ *) pMsg;
	//DBG_Printf("HI_ReadMemory: (Id=0x%x, Len=%d, Address =0x%x,length=%d )\n", pReq->MsgId, pReq->MsgLen,pReq->Address,pReq->Length);

	Flags = pReq->Flags;

	pCnf = (HI_MEM_READ_CNF *) pReq;
	src    = (uint32 *)pReq->Address;
	dest = pCnf->Data;
	Length = pReq->Length;
	if (Length > sizeof(pCnf->Data))
	{
		Length = sizeof(pCnf->Data);
	}
	pCnf->MsgLen = offsetof(HI_MEM_READ_CNF,Data) + Length;

	if (Flags & HI_RW_F_PROTECT_MASK)
	{
		IState = OS_DisableFiqIrq();
	}

	for (; Length>0; Length-=4)
	{
		*dest++ = *src++;
	}

	if (Flags & HI_RW_F_PROTECT_MASK)
	{
		OS_RestoreFiqIrq(IState);
	}

	pCnf->MsgId |= HI_CNF_BASE;
	pCnf->Result = HI_STATUS_SUCCESS;

	HiSdio_ProgOutput(pMsg);
}

NORELOC PUBLIC ITCM_PRI3_FLASH_FUNC  void HI_SDIO_WriteMemory(HI_MSG_HDR *pMsg)
{
	HI_MEM_WRITE_REQ * pReq;
	HI_MEM_WRITE_CNF * pCnf;
	uint8 *     src;
	uint8 *     dest;
	int         Length;
	uint32      IState=0;
	uint16      Flags;
	unsigned    off;
	
	pReq = (HI_MEM_WRITE_REQ *) pMsg;
	//DBG_Printf("HI_WriteMemory: (Id=0x%x, Len=%d, Address =0x%x,length=%d )\n", pReq->MsgId, pReq->MsgLen,pReq->Address,pReq->Length);


	Flags = pReq->Flags;

	dest   = (uint8 *)pReq->Address;
	off = ((unsigned)dest) & 3;
	src = ((uint8 *)pReq->Data) + off;
	Length = pReq->Length - off;
	//DBG_Printf("HI_WriteMemory: (length=%d )\n", Length);

	if (Flags & HI_RW_F_PROTECT_MASK)
	{
		IState = OS_DisableFiqIrq();
	}

	if (off & 1)
	{
		*dest++ = *src++;
	}
	if (off & 2)
	{
		*(uint16 *)dest = *(uint16 *)src;
		dest+=2; /* to get rid of warnings */
		src+=2;
	}

	for (; Length>=4; Length-=4)
	{
		*(uint32 *)dest = *(uint32 *)src;
		dest+=4;/* to get rid of warnings */
		src+=4;
	}

	if (Length & 2)
	{
		*(uint16 *)dest = *(uint16 *)src;
		dest+=2;/* to get rid of warnings */
		src+=2;
	}
	if (Length & 1)
	{
		*dest++ = *src++;
	}

	if (Flags & HI_RW_F_PROTECT_MASK)
	{
		OS_RestoreFiqIrq(IState);
	}

	pCnf = (HI_MEM_WRITE_CNF *) pReq;
	pCnf->Result = HI_STATUS_SUCCESS;
	pCnf->MsgLen = sizeof(HI_MEM_WRITE_CNF);
	pCnf->MsgId |= HI_CNF_BASE;

	HiSdio_ProgOutput((HI_MSG_HDR *)pCnf);
	//    LOG_EVENT(DBG_I_HIF,  "<HI_WriteMemory() Complete\n");
}

NORELOC PUBLIC ITCM_PRI3_FLASH_FUNC void HI_SDIO_GetConfig(HI_MSG_HDR *pMsg)
{
	struct HI_SDIO_GETCONFIG_CNF * pCnf=(struct HI_SDIO_GETCONFIG_CNF *)pMsg;
	
	pCnf->MsgLen = sizeof(struct HI_SDIO_GETCONFIG_CNF);
	pCnf->MsgId |= HI_CNF_BASE;
	pCnf->WifiMode = atbm_wifi_is_iftype_ap();
	if (pCnf->WifiMode){
		atbm_wifi_get_ip_info(&pCnf->con_event.ipaddr,&pCnf->con_event.ipmask,&pCnf->con_event.gwaddr);
		atbm_wifi_get_connected_ssid(pCnf->con_event.ssid, (int *)&(pCnf->con_event.ssidlen));
	}
	else {
		if(atbm_wifi_is_connect_ok()) {
			struct cfg80211_bss bss;

			pCnf->bConnect  = 1;
			SdioBuildConnectEvent(&pCnf->con_event);

			atbm_wifi_get_bss(&bss);

			pCnf->bss.channel_num = bss.channel_num;
			pCnf->bss.channel_type = bss.channel_type;
			memcpy(&pCnf->bss.bssid[0], &bss.bssid[0], 6);
			pCnf->bss.dtim_period = bss.dtim_period;
			pCnf->bss.aid = bss.aid;
			pCnf->bss.rssi = bss.rssi;
			pCnf->bss.capability = bss.capability;
			pCnf->bss.wpa = bss.wpa;
			pCnf->bss.wps = bss.wps;
			pCnf->bss.p2p = bss.p2p;
			pCnf->bss.uapsd_supported = bss.uapsd_supported;
			pCnf->bss.wmm_used = bss.wmm_used;
			pCnf->bss.has_erp_value = bss.has_erp_value;
			pCnf->bss.rate_11b = bss.rate_11b;
			pCnf->bss.ht = bss.ht;
			pCnf->bss.short_preamble = bss.short_preamble;
			pCnf->bss.use_cts_prot = bss.use_cts_prot;
			pCnf->bss.use_short_slot = bss.use_short_slot;
			pCnf->bss.ps_enabled = bss.ps_enabled;
			pCnf->bss.ht_40M = bss.ht_40M;
			pCnf->bss.greenfield = bss.greenfield;
			pCnf->bss.short_gi = bss.short_gi;
			pCnf->bss.dtim_check = bss.dtim_check;
			pCnf->bss.atbm_ap = bss.atbm_ap;
			pCnf->bss.he = bss.he;
			pCnf->bss.vht = bss.vht;
			pCnf->bss.beacon_interval = bss.beacon_interval;
		}
		else {
			pCnf->bConnect	= 0;
		}
	}
	pCnf->firmwareVersion = 0x6463;
	atbm_wifi_get_mac_addr(pCnf->macaddr);
	//memcpy(pCnf->macaddr,&sMibTable.dot11StationId,6);
	//dump_mem(&sMibTable.dot11StationId, 6);

	//iot_printf("SDIO_GetConfig\n");
	HiSdio_ProgOutput(pMsg);
}

void HI_SDIO_SetHostConfig(HI_MSG_HDR *pMsg)
{
	struct HI_SDIO_SETCONFIG_S * pCnf=(struct HI_SDIO_SETCONFIG_S  *)pMsg;
	iot_printf("HI_SDIO_SetHostConfig +%x+\n",pCnf->Msgflags[0]);
	pCnf->MsgLen = sizeof(struct HI_SDIO_SETCONFIG_S);
	pCnf->MsgId |= HI_CNF_BASE;
	pCnf->MsgStatus = 0;

	if (pCnf->Msgflags[1] & MSG_F1_HOST_BA_PARAM_SYNC_REVERSE){
		int i = 0;
		for (i=0;i<ATBM_MAX_TID_PARAMS;i++){
			tid_ba_params_bak[i].ssn = pCnf->BASsn[i];
		}
	}
	else {
		if(pCnf->Msgflags[0] & MSG_F0_EVENT_TXCFM_CANCEL){
			iot_printf("bNotNeedTxcnfEvent\n");
			Hif.bNotNeedTxcnfEvent = 1;
		}
		if(pCnf->Msgflags[1] & MSG_F1_HOST_BA_PARAM_SYNC){
			iot_printf("bHostBAParamSync\n");
			Hif.bHostBAParamSync = 1;
			atbm_sdio_update_saved_ba_params(NULL, true);
		}
		if (pCnf->Msgflags[1] & MSG_F1_HOST_AP_LINKID_SYNC){
			iot_printf("bHostLinkidSync\n");
			atbmwifi_ap_sta_conn_notify();
		}
	}
	HiSdio_ProgOutput(pMsg);
}
FLASH_FUNC NORELOC void HI_SDIO_JoinReq(HI_MSG_HDR *pMsg)
{
	HI_SDIO_JOIN_PARAMETERS * pJoin;
	//uint32 Status;

	/* Set up LMAC pointer to start at Mode parameter */
	pJoin = (HI_SDIO_JOIN_PARAMETERS *)(&pMsg->MsgId + 1);

	atbm_wifi_set_config(pJoin->SSID,pJoin->SSIDLength,
						pJoin->key,pJoin->keyLength,
						pJoin->keyMgmt,pJoin->keyId,
						pJoin->BSSID);

	atbm_wifi_connect_ap_autoMgmt();
	
	//if(Status != LMC_STATUS_CODE__SUCCESS)
	{
		WSM_HI_JOIN_CNF * pJoinCnf;

		pJoinCnf = (WSM_HI_JOIN_CNF *)pMsg  ;
		pJoinCnf->MsgLen = sizeof(WSM_HI_JOIN_CNF)  ;
		pJoinCnf->Status = Get_WSM_Status(0);
		pJoinCnf->MinPowerLevel = 0;
		pJoinCnf->MaxPowerLevel = 0;
		pJoinCnf->MsgId |= HI_CNF_BASE;
		HiSdio_ProgOutput((HI_MSG_HDR *)pJoinCnf);
	}
}

SEC_TEXT_SDIO_FUNC void HI_SDIO_TxReq(HI_MSG_HDR *pMsg)
{
	WSM_HI_TX_REQ * pTransmitReq=(WSM_HI_TX_REQ *)pMsg;
	D11_HEADER * pHdr = (D11_HEADER *)&pTransmitReq->Frame;

	if((atbmwifi_get_status()==WIFI_CONNECT_SUCCESS)||(atbm_wifi_is_iftype_ap())){
		if(pTransmitReq->Flags & LMAC_TX_F_TWO_BYTE_OFFSET){
			pHdr = (D11_HEADER *)((u8 *)&pTransmitReq->Frame+2);
		}
	
		//dump_mem(pHdr, 32);
		//pTransmitReq->HtTxParameters |= WSM_TXC_F_TX_HOST_FRAME;
		atbmwifi_linux_host_rate(pHdr->u.Raw.FrameCtl,(u8 *)&pHdr->u.Raw.A1,HI_MSG_TO_SDIO_MSG(pTransmitReq));

		{
			if(atbmwifi_data_packet_rate(pHdr->u.Raw.FrameCtl,(u8 *)&pHdr->u.Raw.A1)){
				tx_rate = RATE_INDEX_N_65M;
			}
			else {
				tx_rate = pTransmitReq->MaxTxRate;
			}
		}

		WSM_TransmitReq(pMsg);
	}
	else {
		//just free msg
		HiSdio_ProgInput((HI_MSG_HDR *)pMsg);
	}
}

NORELOC  PUBLIC ITCM_PRI3_FLASH_FUNC  void HI_SDIO_DefaultMsgHandler(HI_MSG_HDR *pMsg)
{
	iot_printf("HI_SDIO_DefaultMsgHandler\n");
	pMsg->MsgId |= HI_CNF_BASE;
	// pMsg->MsgLen = 4;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_PSMode_Set(HI_MSG_HDR *pMsg)
{
	HI_POWERSAVE_MODE_REQ * pPsModeReq=(HI_POWERSAVE_MODE_REQ *)(pMsg+1);
	
	if((pPsModeReq->powersave_level > POWERSAVE_MAX_LEVEL)||
		(pPsModeReq->powersave_mode >HAL_DEEP_SLEEP)){
		iot_printf("<ERR>PSMode %d %d\n",pPsModeReq->powersave_mode,pPsModeReq->powersave_level);
		pPsModeReq->status = -1;
	}
	else {	
		iot_printf("PSSet %d L%d\n",pPsModeReq->powersave_mode,pPsModeReq->powersave_level);
		iot_boot_volatile_sect.wifi_param.system_sleep_mode = pPsModeReq->powersave_mode;
		SET_LMAC_SLEEP_MODE(iot_boot_volatile_sect.wifi_param.system_sleep_mode);
		 atbm_wifi_cmd_call_task_noack(AT_CMD_SET_PS_MODE, (u32)iot_boot_volatile_sect.wifi_param.system_sleep_mode!=HAL_NO_SLEEP, 0);
		 PS_Change_PsLevel(pPsModeReq->powersave_level);
		 pPsModeReq->status = 0;
	}

	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_TCP_FILTER(HI_MSG_HDR *pMsg)
{
	HI_SDIO_TCP_FILTER_REQ * pTcpFilterReq=(HI_SDIO_TCP_FILTER_REQ *)(pMsg+1);
	if(pTcpFilterReq->src_cnt > HI_SDIO_TCP_FILTER_PORT_MAX_CNT
	|| pTcpFilterReq->des_cnt > HI_SDIO_TCP_FILTER_PORT_MAX_CNT){
		pTcpFilterReq->status = -1;
		iot_printf("src_cnt %d des_cnt %d err\n",pTcpFilterReq->src_cnt, pTcpFilterReq->des_cnt);
		dump_mem(pMsg,24);
	}
	else {
		int i=0;
		pTcpFilterReq->status =0;
		memcpy(&Hif_cfg.tcp_filter,pTcpFilterReq,sizeof(HI_SDIO_TCP_FILTER_REQ));
		clear_ip_frag_id_pool();
	
		iot_printf("src_cnt%d des_cnt%d Flags %x\n",pTcpFilterReq->src_cnt,pTcpFilterReq->des_cnt,pTcpFilterReq->Flags);
		//dump_mem(pMsg,24);
				//IP header is Big Endian!
		for(i=0;i<Hif_cfg.tcp_filter.src_cnt;i++){
			iot_printf("src_tcpport[%d]%d\n",i,Hif_cfg.tcp_filter.src_tcpport[i]);			
		}
		for(i=0;i<Hif_cfg.tcp_filter.des_cnt;i++){
			iot_printf("des_tcpport[%d]%d\n",i,Hif_cfg.tcp_filter.des_tcpport[i]);			
		}
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Scan(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_SDIO_SCAN;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

static void CipherScanInfo2HostScanInfo(struct HostScanResultInfo *HostScanInfo, struct atbmwifi_scan_result_info  *CipherScanInfo)
{
	memcpy(&HostScanInfo->ssid[0], &CipherScanInfo->ssid[0], 33);
	memcpy(&HostScanInfo->bssid[0], &CipherScanInfo->bssid[0], 6);
	HostScanInfo->ssidlen = CipherScanInfo->ssidlen;
	HostScanInfo->channel = CipherScanInfo->channel;
	HostScanInfo->ht = CipherScanInfo->ht;
	HostScanInfo->wpa = CipherScanInfo->wpa;
	HostScanInfo->rsn = CipherScanInfo->rsn;
	HostScanInfo->wps = CipherScanInfo->wps;
	HostScanInfo->p2p = CipherScanInfo->p2p;
	HostScanInfo->b40M = CipherScanInfo->b40M;
	HostScanInfo->encrypt = CipherScanInfo->encrypt;
	HostScanInfo->wpa3Only = CipherScanInfo->wpa3Only;
	HostScanInfo->rssi = CipherScanInfo->rssi;
	HostScanInfo->he = CipherScanInfo->he;
	HostScanInfo->isNonTransBss = CipherScanInfo->isNonTransBss;
}

NORELOC  PUBLIC  void HI_SDIO_Get_ScanInfo(HI_MSG_HDR *pMsg)
{
	HI_SDIO_SCAN_RESULT * pScanResult=(HI_SDIO_SCAN_RESULT *)pMsg;
	struct atbmwifi_scan_result *scan_result;
	int i = 0;
	int is_scanning = 0;

	if (atbm_wifi_scan_is_done() == -1){
		is_scanning = 1;
	}

	pScanResult->MsgLen = sizeof(struct HI_SDIO_SCAN_RESULT);
	pScanResult->MsgId |= HI_CNF_BASE;

	if (is_scanning){
		pScanResult->status = -1;
	}
	else {
		scan_result = atbm_wifi_scan_get_result();
		pScanResult->status = 0;

		if (scan_result->len > HI_SDIO_SCAN_RESULT_MAX_CNT){
			if (pScanResult->offset+HI_SDIO_SCAN_RESULT_MAX_CNT < scan_result->len){
				pScanResult->remain = 1;
				for (i=pScanResult->offset; i<pScanResult->offset+HI_SDIO_SCAN_RESULT_MAX_CNT; i++){
					CipherScanInfo2HostScanInfo(&pScanResult->scan_info[i-pScanResult->offset], &scan_result->info[i]);
				}
				pScanResult->scan_cnt = HI_SDIO_SCAN_RESULT_MAX_CNT;
				pScanResult->offset += HI_SDIO_SCAN_RESULT_MAX_CNT;
			}
			else {
				pScanResult->remain = 0;
				for (i=pScanResult->offset; i<scan_result->len; i++){
					CipherScanInfo2HostScanInfo(&pScanResult->scan_info[i-pScanResult->offset], &scan_result->info[i]);
				}
				pScanResult->scan_cnt = i-pScanResult->offset;
			}
		}
		else {
			pScanResult->remain = 0;
			for (i=0; i<scan_result->len; i++){
				CipherScanInfo2HostScanInfo(&pScanResult->scan_info[i], &scan_result->info[i]);
			}
			pScanResult->scan_cnt = i;
		}
	}

	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_TCP_FILTER(HI_MSG_HDR *pMsg)
{
	HI_SDIO_TCP_FILTER_REQ * pTcpFilterGet=(HI_SDIO_TCP_FILTER_REQ *)(pMsg+1);

	memcpy(pTcpFilterGet, &Hif_cfg.tcp_filter, sizeof(HI_SDIO_TCP_FILTER_REQ));
	pTcpFilterGet->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_TCP_FILTER_REQ) + sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Set_Wifi_Mode(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WIFI_SET_REQ * pWifiSetReq=(HI_SDIO_WIFI_SET_REQ *)(pMsg+1);

	if(((atbm_wifi_is_iftype_ap()) && (pWifiSetReq->is_ap == 1))
		|| ((atbm_wifi_is_iftype_station()) && (pWifiSetReq->is_ap == 0))){
		iot_printf("The same wifi mode\n");
	}
	else {
		iot_boot_volatile_sect.default_wifi_mode = atbm_wifi_is_iftype_ap()?0:1;
		flash_param_get_wifi_config(iot_boot_volatile_sect.default_wifi_mode);
		atbmwifi_flash_param_wificonfig_change_force();
		atbm_wifi_change_wifimode(atbm_wifi_is_iftype_station());
	}

	pWifiSetReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

static  PUBLIC int WifiConfigCheck(HI_SDIO_JOIN_PARAMETERS * pAPCfg)
{
	u32 password_ascii[33];	

	if (pAPCfg->keyLength > 0){
		switch(pAPCfg->keyMgmt){
			case KEY_WPA:
			case KEY_WPA2:
				if((pAPCfg->keyLength<8)||(pAPCfg->keyLength>64)){

					iot_printf("<ERR> keylength: %d\n", pAPCfg->keyLength);
					return -1;
				}
				break;

			case KEY_WEP:
			case KEY_WEP_SHARE:
				if((pAPCfg->keyLength!=5)&&(pAPCfg->keyLength!=13)&&(pAPCfg->keyLength!=10)&&(pAPCfg->keyLength!=26)){

					iot_printf("<ERR>  keylen err! need len=5 or 13 ,but now[%d]\n",pAPCfg->keyLength);
					return -1;
				}
				/*
				//todo add hex mode
				if((pAPCfg->keyLength==10)||(pAPCfg->keyLength==26)){
					//hex to ascii
					hexstr2bin( (u8 *)password_ascii,pAPCfg->key,pAPCfg->keyLength);
					memcpy(pAPCfg->key, password_ascii, sizeof(password_ascii));
					pAPCfg->keyLength = pAPCfg->keyLength/2;
				}*/
				break;
			case KEY_NONE:
			default:
				iot_printf("<ERR> key mgmt err!\n");
				return -1;
		}
	}

	if ((pAPCfg->keyMgmt> KEY_NONE) && (pAPCfg->keyLength == 0)){
		iot_printf("<ERR>  key mgmt err!\n");
		return -1;
	}
	
	switch(pAPCfg->keyMgmt){

		case KEY_WEP:
		case KEY_WEP_SHARE:
			if(pAPCfg->keyId>3){
				iot_printf("<ERR> keyid err!\n");
				return -1;
			}
			break;
		case KEY_WPA:
		case KEY_WPA2:
		case KEY_NONE:
		default:
			if (pAPCfg->keyId > 0){
				iot_printf("<ERR> key mgmt err!\n");
				return -1;
			}
			break;
	}

	if((pAPCfg->SSIDLength < 1)||(pAPCfg->SSIDLength > 32)){

		iot_printf("<ERR> ssid err!\n");
		return -1;
	}

	flash_param_get_wifi_config(flash_default_wifi_mode_ap);
	atbm_wifi_set_config(pAPCfg->SSID, pAPCfg->SSIDLength, pAPCfg->key, pAPCfg->keyLength, pAPCfg->keyMgmt, pAPCfg->keyId, pAPCfg->BSSID);
	return 0;
}

NORELOC  PUBLIC  void HI_SDIO_AP_Cfg(HI_MSG_HDR *pMsg)
{
	HI_SDIO_AP_CFG_REQ * pAPCfg=(HI_SDIO_AP_CFG_REQ *)(&pMsg->MsgId + 1);

	if (WifiConfigCheck(&pAPCfg->join_parameter) == 0){
		hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
		pMsg->MsgId |= HI_CNF_BASE;
		at_cmd_info.pMsg = pMsg;
		at_cmd_info.cmd_type = AT_CMD_AP_CFG;
		memcpy(&at_cmd_info.ap_cfg, pAPCfg, sizeof(HI_SDIO_AP_CFG_REQ));
		at_cmd_info.is_new_cmd = 1;
		hal_release_mutex(&at_cmd_info.mutex_protect);
		app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
	}
	else {
		pAPCfg->status = -1;
		pMsg->MsgId |= HI_CNF_BASE;
		HiSdio_ProgOutput(pMsg);
	}
}

NORELOC  PUBLIC  void HI_SDIO_Set_Wifi_Channel(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WIFI_SET_REQ * pWifiSetReq=(HI_SDIO_WIFI_SET_REQ *)(pMsg+1);

	if (pWifiSetReq->channel <= 0 || pWifiSetReq->channel > 14){
		iot_printf("<ERR> Channel: %d\n", pWifiSetReq->channel);
		pWifiSetReq->status = -1;
		pMsg->MsgId |= HI_CNF_BASE;
		HiSdio_ProgOutput(pMsg);
	}
	else {
		hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
		pMsg->MsgId |= HI_CNF_BASE;
		at_cmd_info.pMsg = pMsg;
		at_cmd_info.cmd_type = AT_CMD_CHANNEL;
		at_cmd_info.wifi_set.channel = pWifiSetReq->channel;
		at_cmd_info.is_new_cmd = 1;
		hal_release_mutex(&at_cmd_info.mutex_protect);
		app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
	}
}

NORELOC  PUBLIC  void HI_SDIO_Set_CountryId(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WIFI_SET_REQ * pWifiSetReq=(HI_SDIO_WIFI_SET_REQ *)(pMsg+1);

	if (pWifiSetReq->countryId >= country_MAX){
		iot_printf("<ERR> countryId: %d\n", pWifiSetReq->countryId);
		pWifiSetReq->status = -1;
	}
	else {
		atbm_wifi_set_country_code(pWifiSetReq->countryId);	
		iot_boot_volatile_sect.wifi_param.country_id = pWifiSetReq->countryId;
		atbmwifi_flash_param_wificonfig_change_force();
		pWifiSetReq->status = 0;
	}

	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_CountryId(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WIFI_SET_REQ * pWifiSetReq=(HI_SDIO_WIFI_SET_REQ *)(pMsg+1);

	pWifiSetReq->countryId = atbm_wifi_get_country();
	pWifiSetReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_WIFI_SET_REQ) + sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_StaList(HI_MSG_HDR *pMsg)
{
	HI_SDIO_STA_LIST_REQ * pStaListReq=(HI_SDIO_STA_LIST_REQ *)(pMsg+1);
	struct atbmwifi_stainfo info[WSM_MAX_NUM_LNK_AP]={0};
	int realsta_num = 0;

	if(atbm_wifi_is_iftype_ap()){
		realsta_num = atbm_wifi_get_sta_info(info, WSM_MAX_NUM_LNK_AP);
		memcpy(pStaListReq->info, info, sizeof(info));
		pStaListReq->sta_cnt = realsta_num;
	}

	pStaListReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_STA_LIST_REQ) + sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Smart_Cfg_Start(HI_MSG_HDR *pMsg)
{	
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_SMT_START;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Smart_Cfg_Stop(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_SMT_STOP;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_AP_Touch_Start(HI_MSG_HDR *pMsg)
{
	HI_SDIO_AP_TOUCH_REQ * pApTouchReq=(HI_SDIO_AP_TOUCH_REQ *)(pMsg+1);

	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_AP_TOUCH_START;
	at_cmd_info.ap_touch.no_notify = pApTouchReq->no_notify;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_AP_Touch_Stop(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_AP_TOUCH_STOP;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_Start_Tx(HI_MSG_HDR *pMsg)
{
	HI_SDIO_ETF_REQ * pEtfReq=(HI_SDIO_ETF_REQ *)(pMsg+1);

	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_TX_START;
	memcpy(&at_cmd_info.etf, pEtfReq, sizeof(HI_SDIO_ETF_REQ));
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_SingleTone(HI_MSG_HDR *pMsg)
{
	HI_SDIO_ETF_REQ * pEtfReq=(HI_SDIO_ETF_REQ *)(pMsg+1);

	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_SINGLETONE;
	at_cmd_info.etf.channel = pEtfReq->channel;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_Stop_Tx(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_TX_STOP;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_Start_Rx(HI_MSG_HDR *pMsg)
{
	HI_SDIO_ETF_REQ * pEtfReq=(HI_SDIO_ETF_REQ *)(pMsg+1);

	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_RX_START;
	at_cmd_info.etf.channel = pEtfReq->channel;
	at_cmd_info.etf.is40M = pEtfReq->is40M;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_Stop_Rx(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	HiSDIO_Set_Etf_RX_No_drop_Enable(false);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_RX_STOP;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_Reset_Rx(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_RX_RESET;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Adaptive(HI_MSG_HDR *pMsg)
{
	HI_SDIO_ADAPTIVE_REQ * pAdaptiveReq=(HI_SDIO_ADAPTIVE_REQ *)(pMsg+1);

	Set_adaptive(pAdaptiveReq->adaptive_flag);
	pAdaptiveReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_Version(HI_MSG_HDR *pMsg)
{
	HI_SDIO_VER_REQ * pVerReq=(HI_SDIO_VER_REQ *)(pMsg+1);

	extern u16 atbmwifi_get_hw_MinorVer(void);
	sprintf((char *)pVerReq->hw_ver, "ATBM:%x fwVer:%d SDK ver:%s\n",atbmwifi_get_hw_MinorVer(), FW_VERS, VERDION);
	pVerReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_VER_REQ) + sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_SDK_Version(HI_MSG_HDR *pMsg)
{
	HI_SDIO_VER_REQ * pVerReq=(HI_SDIO_VER_REQ *)(pMsg+1);

	sprintf((char *)pVerReq->sdk_ver, "%s\n", IOT_SDK_VER);
	pVerReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_VER_REQ) + sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC PRIVATE void RebootCb(void *arg)
{
	system_reboot();
}

NORELOC  PUBLIC  void HI_SDIO_Firmware_Update(HI_MSG_HDR *pMsg)
{
	HI_SDIO_UPDATE_REQ *pUpdateReq=(HI_SDIO_UPDATE_REQ *)(pMsg+1);
	int err_ret = 0;

	if (!pUpdateReq->start && !pUpdateReq->end){
		if (HAL_Firmware_Persistence_Start() != 0){
			iot_printf("<ERR> HAL_Firmware_Persistence_Start fail\n");
			err_ret = 1;
		}
	}
	else if (pUpdateReq->start){
		if (HAL_Firmware_Persistence_Write(pUpdateReq->data, pUpdateReq->len) != 0){
			iot_printf("<ERR> HAL_Firmware_Persistence_Write fail\n");
			err_ret = 1;
		}
	}
	else if (pUpdateReq->end){
		if (HAL_Firmware_Persistence_Stop() != 0){
			iot_printf("<ERR> HAL_Firmware_Persistence_Stop fail\n");
			err_ret = 1;
		}
		else {
			if (pUpdateReq->restart){
				struct system_timer *reboot_timer = System_timer_malloc(RebootCb, NULL);
				System_timer_start(reboot_timer,3000);
			}
		}
	}

	if (err_ret){
		pUpdateReq->status = -1;
	}
	else {
		pUpdateReq->status = 0;
	}

    pMsg->MsgId |= HI_CNF_BASE;
    HiSdio_ProgOutput(pMsg);
	
}


NORELOC  PUBLIC  void HI_SDIO_Get_AP_Cfg(HI_MSG_HDR *pMsg)
{
	HI_SDIO_AP_CFG_GET_REQ * pAPCfg=(HI_SDIO_AP_CFG_GET_REQ *)(pMsg+1);
	struct atbmwifi_configure ap_config;

	if(atbm_wifi_is_iftype_ap()){
		atbm_wifi_get_config(&ap_config);
		memcpy(&pAPCfg->ap_cfg.ssid[0], &ap_config.ssid[0], 32);
		pAPCfg->ap_cfg.ssid_len = ap_config.ssid_len;
		memcpy(&pAPCfg->ap_cfg.bssid[0], &ap_config.bssid[0], 6);
		pAPCfg->ap_cfg.password_len = ap_config.password_len;
		memcpy(&pAPCfg->ap_cfg.password[0], &ap_config.password[0], 64);
		pAPCfg->ap_cfg.key_mgmt = ap_config.key_mgmt;
		pAPCfg->ap_cfg.key_id = ap_config.key_id;
		pAPCfg->ap_cfg.auth_alg = ap_config.auth_alg;
		pAPCfg->status = 0;
	}
	else {
		pAPCfg->status = -1;
	}

	pMsg->MsgLen = sizeof(HI_MSG_HDR)+sizeof(HI_SDIO_AP_CFG_GET_REQ);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Set_Beacon_Intvl(HI_MSG_HDR *pMsg)
{
	HI_SDIO_BEACON_INTVL_REQ * pBeaconIntvlReq=(HI_SDIO_BEACON_INTVL_REQ *)(pMsg+1);

	if ((pBeaconIntvlReq->interval == 0) || (pBeaconIntvlReq->interval > 20)){
		iot_printf("<ERR> beacon interval is too big or zero.\n");
		pBeaconIntvlReq->status = -1;
	}
	else {
		atbm_wifi_set_BcnListenIntvl(pBeaconIntvlReq->interval);
		iot_boot_volatile_sect.wifi_param.beacon_listen_intvl = pBeaconIntvlReq->interval;
		atbmwifi_flash_param_wificonfig_change_force();
		pBeaconIntvlReq->status = 0;
	}

	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Parse_Cmd(HI_MSG_HDR *pMsg)
{
	HI_SDIO_PARSE_CMD_REQ *pParseCmdReq=(HI_SDIO_PARSE_CMD_REQ *)(pMsg+1);

	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_SDIO_PARSE_CMD;
	memcpy(at_cmd_info.parse_cmd.cmd, pParseCmdReq->cmd, sizeof(pParseCmdReq->cmd));
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Dbg_Print_Set(HI_MSG_HDR *pMsg)
{
	HI_SDIO_DBG_PRINT_SET_REQ *pPrintSetReq=(HI_SDIO_DBG_PRINT_SET_REQ *)(pMsg+1);
	Set_Dbg_Print_Enable(pPrintSetReq->enable);
	pPrintSetReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_ETF_Start_Rx_No_Drop(HI_MSG_HDR *pMsg)
{
	HI_SDIO_ETF_REQ * pEtfReq=(HI_SDIO_ETF_REQ *)(pMsg+1);

	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	HiSDIO_Set_Etf_RX_No_drop_Enable(true);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_ETF_RX_START;
	at_cmd_info.etf.channel = pEtfReq->channel;
	at_cmd_info.etf.is40M = pEtfReq->is40M;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_FW_Sleep(HI_MSG_HDR *pMsg)
{
	HI_SDIO_GENERIC_REQ *pSleepReq=(HI_SDIO_GENERIC_REQ *)(pMsg+1);

	pSleepReq->status = 0;
    pMsg->MsgId |= HI_CNF_BASE;
    HiSdio_ProgOutput(pMsg);
	iot_printf("rmmod sdio %d\n",Hif_cfg.wakeupCnt);
	virtual_wakeup_gpio = 0;
	hal_TaskSuspendAll();
	HI_WakeupBT_Process(Hif_cfg.lastgpioVal,SDIO_INIT_RMMOD,1);	
	hal_TaskResumeAll();

	Hif_cfg.wakeupCnt++;

	if (check_alive_sdio.is_alloc && check_alive_sdio.is_start){
		System_timer_cancel(check_alive_sdio.timer);
		check_alive_sdio.is_start = false;
	}
}

NORELOC  PUBLIC  void HI_SDIO_Get_TxRate(HI_MSG_HDR *pMsg)
{
	HI_SDIO_TX_RATE_REQ *pRateReq=(HI_SDIO_TX_RATE_REQ *)(pMsg+1);
	pRateReq->rate = tx_rate;
	pRateReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_TX_RATE_REQ)+sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Send_IPC_Data(HI_MSG_HDR *pMsg)
{
#if 0
	HI_SDIO_IPC_DATA_REQ *node = NULL;
	HI_SDIO_IPC_DATA_REQ *ipc_data = (HI_SDIO_IPC_DATA_REQ *)(pMsg + 1);
	
	hal_TaskSuspendAll();
	if (Data_head.tail == NULL){
		Data_head.next = ipc_data;
		ipc_data->next = NULL;
		Data_head.tail = ipc_data;
		
	}
	else {
		node = Data_head.tail;
		node->next = ipc_data;
		ipc_data->next = NULL;
		Data_head.tail = ipc_data;
			
	}
	hal_TaskResumeAll();
	hal_post_semaphore(&ipc_data_notify);
#else
	//just free msg
	HiSdio_ProgInput((HI_MSG_HDR *)pMsg);
#endif
}

NORELOC  PUBLIC  void HI_SDIO_Get_Scan_State(HI_MSG_HDR *pMsg)
{
	HI_SDIO_SCAN_STATE_REQ *pStatReq=(HI_SDIO_SCAN_STATE_REQ *)(pMsg+1);
	int ret = atbm_wifi_scan_is_done();
	pStatReq->scan_state = (-1==ret)?1:0;
	pStatReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_SCAN_STATE_REQ)+sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_RSSI(HI_MSG_HDR *pMsg)
{
	HI_SDIO_RSSI_REQ *pRssiReq=(HI_SDIO_RSSI_REQ *)(pMsg+1);
	pRssiReq->rssi = atbm_wifi_get_rssi();
	pRssiReq->status = 0;
	pMsg->MsgLen = sizeof(HI_SDIO_RSSI_REQ)+sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Get_Time(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	pMsg->MsgLen = sizeof(HI_SDIO_TIME_REQ)+sizeof(HI_MSG_HDR);
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_SDIO_TIME;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Clear_Wifi_Cfg(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_SDIO_CLEAR_WIFI_CFG;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Get_Etf_Rx_Info(HI_MSG_HDR *pMsg)
{
	HI_SDIO_ETF_RX_INFO_REQ *pEtfRxReq=(HI_SDIO_ETF_RX_INFO_REQ *)(pMsg+1);
	if (CmdLine_Get_Etf_Rx_Info(&pEtfRxReq->rx_success_cnt,&pEtfRxReq->fcs_err_cnt,&pEtfRxReq->rssi)){
		pEtfRxReq->status = -1;
	}
	else {
		pEtfRxReq->status = 0;
	}
	pMsg->MsgLen = sizeof(HI_SDIO_ETF_RX_INFO_REQ)+sizeof(HI_MSG_HDR);
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Add_NetPattern(HI_MSG_HDR *pMsg)
{
	HI_SDIO_NETPATTERN_REQ *pNetPatternReq=(HI_SDIO_NETPATTERN_REQ *)(pMsg+1);

	if (pNetPatternReq->index >= MAX_NETPATTERN_NUM){
		pNetPatternReq->status = -1;
	}
	else {
		pNetPatternReq->status = 0;
		memcpy(&NetPattern_Info[pNetPatternReq->index].net_pattern, pNetPatternReq, sizeof(HI_SDIO_NETPATTERN_REQ));
		NetPattern_Info[pNetPatternReq->index].is_used = 1;
		iot_printf("%s index:%d ip:0x%x port:%d protol:%s\n", __func__, 
			NetPattern_Info[pNetPatternReq->index].net_pattern.index,
			NetPattern_Info[pNetPatternReq->index].net_pattern.ip_addr,
			NetPattern_Info[pNetPatternReq->index].net_pattern.ip_port,
			NetPattern_Info[pNetPatternReq->index].net_pattern.is_tcp==1?"TCP":"UDP");
	}

	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Del_NetPattern(HI_MSG_HDR *pMsg)
{
	HI_SDIO_NETPATTERN_REQ *pNetPatternReq=(HI_SDIO_NETPATTERN_REQ *)(pMsg+1);

	if (pNetPatternReq->index >= MAX_NETPATTERN_NUM){
		pNetPatternReq->status = -1;
	}
	else {
		pNetPatternReq->status = 0;
		NetPattern_Info[pNetPatternReq->index].is_used = 0;
	}

	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Add_Conn_KeepAlive(HI_MSG_HDR *pMsg)
{
	HI_SDIO_CONN_PARAM_REQ *pKeepAliveReq=(HI_SDIO_CONN_PARAM_REQ *)(pMsg+1);
	int len = 0;

	if (pKeepAliveReq->index >= MAX_KEEPALIVE_NUM){
		pKeepAliveReq->status = -1;
		
	}
	else {
		pKeepAliveReq->status = 0;
		if (KeepAlive_Info[pKeepAliveReq->index].is_created){
			atbm_sdio_destroy_keepalive(pKeepAliveReq->index);
		}
		KeepAlive_Info[pKeepAliveReq->index].addr = pKeepAliveReq->ip_addr;
		KeepAlive_Info[pKeepAliveReq->index].port = pKeepAliveReq->ip_port;
		KeepAlive_Info[pKeepAliveReq->index].period = pKeepAliveReq->interval;
		KeepAlive_Info[pKeepAliveReq->index].is_tcp = pKeepAliveReq->is_tcp;
		len = strlen(pKeepAliveReq->data);
		if (len > 0){
			len = len>63?63:len;
			memcpy(KeepAlive_Info[pKeepAliveReq->index].text, pKeepAliveReq->data, len);
			KeepAlive_Info[pKeepAliveReq->index].text[len] = '\0';
		}
		KeepAlive_Info[pKeepAliveReq->index].is_used = 1;
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Del_Conn_KeepAlive(HI_MSG_HDR *pMsg)
{
	HI_SDIO_CONN_PARAM_REQ *pKeepAliveReq=(HI_SDIO_CONN_PARAM_REQ *)(pMsg+1);

	if (pKeepAliveReq->index >= MAX_KEEPALIVE_NUM || !KeepAlive_Info[pKeepAliveReq->index].is_used){
		pKeepAliveReq->status = -1;
	}
	else {
		pKeepAliveReq->status = 0;
		if (KeepAlive_Info[pKeepAliveReq->index].is_created){
			atbm_sdio_destroy_keepalive(pKeepAliveReq->index);
		}
		memset(&KeepAlive_Info[pKeepAliveReq->index], 0, sizeof(KeepAlive_Info[pKeepAliveReq->index]));
	}

	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_KeepAlive_Switch(HI_MSG_HDR *pMsg)
{
	HI_SDIO_CONN_SWITCH_REQ *pSwitchReq=(HI_SDIO_CONN_SWITCH_REQ *)(pMsg+1);

	if (pSwitchReq->index >= MAX_KEEPALIVE_NUM || !KeepAlive_Info[pSwitchReq->index].is_used){
		pSwitchReq->status = -1;
		pMsg->MsgId |= HI_CNF_BASE;
		HiSdio_ProgOutput(pMsg);
	}
	else if (KeepAlive_Info[pSwitchReq->index].is_created == pSwitchReq->start_enable){
		pSwitchReq->status = 0;
		pMsg->MsgId |= HI_CNF_BASE;
		HiSdio_ProgOutput(pMsg);
	}
	else {
		hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
		pMsg->MsgId |= HI_CNF_BASE;
		at_cmd_info.pMsg = pMsg;
		at_cmd_info.cmd_type = pSwitchReq->start_enable?AT_CMD_SDIO_START_KEEPALIVE:AT_CMD_SDIO_STOP_KEEPALIVE;
		at_cmd_info.is_new_cmd = 1;
		hal_release_mutex(&at_cmd_info.mutex_protect);
		app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
	}
}

NORELOC  PUBLIC  void HI_SDIO_KeepAlive_Lose_Map(HI_MSG_HDR *pMsg)
{
	HI_SDIO_CONN_LOSE_REQ *pLoseReq=(HI_SDIO_CONN_LOSE_REQ *)(pMsg+1);
	int i = 0;

	pLoseReq->lose_map = 0;

	for (i=0; i<MAX_KEEPALIVE_NUM; i++){
		if (KeepAlive_Info[i].is_created && KeepAlive_Info[i].lose_conn){
			pLoseReq->lose_map |= BIT(i);
		}
	}

	pLoseReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	pMsg->MsgLen = sizeof(HI_MSG_HDR)+sizeof(HI_SDIO_CONN_LOSE_REQ);
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Set_Wakeup_Ssid(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WAKEUP_SSID_REQ *pWkSsidReq = (HI_SDIO_WAKEUP_SSID_REQ *)(pMsg+1);
	int i = 0;
	int noused_index = -1;

	pWkSsidReq->status = 0;

	for (i=0; i<MAX_WK_SSID_NUM; i++){
		if (Wk_Ssid_Info[i].ssid_len != 0){
			if (Wk_Ssid_Info[i].ssid_len == pWkSsidReq->ssid_len){
				if (memcmp(Wk_Ssid_Info[i].ssid, pWkSsidReq->ssid, pWkSsidReq->ssid_len) == 0){
					break;
				}
			}
		}
		else {
			if (noused_index == -1){
				noused_index = i;
			}
		}
	}
	if (i == MAX_WK_SSID_NUM){
		if (noused_index != -1){
			memcpy(&Wk_Ssid_Info[noused_index], pWkSsidReq, sizeof(HI_SDIO_WAKEUP_SSID_REQ));
		}
		else {
			pWkSsidReq->status = -1;
		}
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Clear_Wakeup_Ssid(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WAKEUP_SSID_REQ *pWkSsidReq = (HI_SDIO_WAKEUP_SSID_REQ *)(pMsg+1);
	int i = 0;

	for (i=0; i<MAX_WK_SSID_NUM; i++){
		if (Wk_Ssid_Info[i].ssid_len != 0 && Wk_Ssid_Info[i].ssid_len == pWkSsidReq->ssid_len){
			if (memcmp(Wk_Ssid_Info[i].ssid, pWkSsidReq->ssid, pWkSsidReq->ssid_len) == 0){
				memset(&Wk_Ssid_Info[i], 0, sizeof(Wk_Ssid_Info[i]));
				break;
			}
		}
	}
	if (i == MAX_WK_SSID_NUM){
		pWkSsidReq->status = -1;
	}
	else {
		pWkSsidReq->status = 0;
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Auto_Reconnect_Enable(HI_MSG_HDR *pMsg)
{
	HI_SDIO_AUTORECONNECT_REQ *pAutoReconnectReq = (HI_SDIO_AUTORECONNECT_REQ *)(pMsg+1);

	sdio_auto_reconnect_enable = pAutoReconnectReq->auto_enable;
	pAutoReconnectReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Wakeup_Event_Enable(HI_MSG_HDR *pMsg)
{
	HI_SDIO_WAKEUP_EVENT_REQ *pEventReq = (HI_SDIO_WAKEUP_EVENT_REQ *)(pMsg+1);
	if (pEventReq->wakeup_event == 0){
		wakeup_event_support_ext = 0;
	}
	else {
		wakeup_event_support_ext |= BIT(pEventReq->wakeup_event);
	}
	pEventReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Customer_Cmd(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_CUSTOMER_COMMAND;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC PUBLIC void HI_SDIO_Customer_Cert_Save(HI_MSG_HDR *pMsg)
{
	HI_SDIO_CUSTOMER_CERT_REQ *pCertReq = (HI_SDIO_CUSTOMER_CERT_REQ *)(pMsg+1);
	if (save_cert_flash_info(pCertReq->cert_type, pCertReq->data, pCertReq->length, pCertReq->first, pCertReq->remain)){
		pCertReq->status = -1;
	}
	else {
		pCertReq->status = 0;
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

PRIVATE void check_alive_cb(void *arg)
{
	check_alive_sdio.cur_cnt++;
	if (check_alive_sdio.cur_cnt >= check_alive_sdio.tmo_cnt){
		OS_DisableFiqIrq();
		Console_SetPolling(1);
		iot_printf("host alive failed... reboot two devices\n");
		gpio_output_value(wakeup_host_gpio,0);//wakeup host set 0
		//wait 10ms ,wait printf done
		lmac_Wait(10000);
		Hardware_Reboot(); //reboot
	}
	else {
		System_timer_start(check_alive_sdio.timer, check_alive_sdio.period);
	}
}

NORELOC PUBLIC void HI_SDIO_Check_Alive(HI_MSG_HDR *pMsg)
{
	HI_SDIO_CHECK_ALIVE_REQ *pCertReq = (HI_SDIO_CHECK_ALIVE_REQ *)(pMsg+1);
	pCertReq->status = 0;
	if (pCertReq->alive_notify != 1212 || pCertReq->period < 1 || pCertReq->tmo_cnt < 2){
		iot_printf("invalid host alive notify params!\n");
		pCertReq->status = -1;
	}
	else {
		if (!check_alive_sdio.is_alloc){
			check_alive_sdio.timer = System_timer_malloc(check_alive_cb, NULL);
			if (check_alive_sdio.timer == NULL){
				iot_printf("System_timer_malloc fail\n");
				pCertReq->status = -1;
			}
			else {
				check_alive_sdio.is_alloc = true;
				check_alive_sdio.is_start = false;
			}
		}
		else {
			if (check_alive_sdio.is_start){
				System_timer_cancel(check_alive_sdio.timer);
				check_alive_sdio.is_start = false;
			}
		}
		check_alive_sdio.cur_cnt = 0;
		check_alive_sdio.tmo_cnt = pCertReq->tmo_cnt;
		check_alive_sdio.period = pCertReq->period * 1000; // to ms
		pCertReq->alive_notify = 2121;
		System_timer_start(check_alive_sdio.timer, check_alive_sdio.period);
		check_alive_sdio.is_start = true;
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Direct_Buffer(HI_MSG_HDR *pMsg)
{
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_CUSTOMER_DIRECT_BUFFER;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Force_Reboot(HI_MSG_HDR *pMsg)
{
	HI_SDIO_GENERIC_REQ *pRebootReq=(HI_SDIO_GENERIC_REQ *)(pMsg+1);
	pRebootReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
	iot_boot_volatile_sect.wifi_param.system_sleep_mode = HAL_NO_SLEEP;
}

NORELOC  PUBLIC  void HI_SDIO_Host_Network_Ok(HI_MSG_HDR *pMsg)
{
	HiSdio_ProgInput(pMsg);
	g_host_can_rx_data = true;
}

NORELOC  PUBLIC  void HI_SDIO_Host_Reboot_Notify(HI_MSG_HDR *pMsg)
{
	HI_SDIO_GENERIC_REQ *pRebootReq=(HI_SDIO_GENERIC_REQ *)(pMsg+1);
	pRebootReq->status = 0;
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
	virtual_wakeup_gpio = 0xFE;
	Hif_cfg.wakeupCnt++;
}

void HI_SDIO_CryptoExpConfig(HI_MSG_HDR *pMsg)
{
	int ret = 0;
	struct HI_SDIO_CRYPTO_EXP_REQ * pReq=(struct HI_SDIO_CRYPTO_EXP_REQ  *)(pMsg+1);
	iot_printf("HI_SDIO_CryptoExpConfig++[%x]\n", pReq->result_step);
	if (pReq->result_step == 0x1111)
	{
		iot_printf("atbmwifi_get_crypto_exp_config->\n");
		atbmwifi_get_crypto_exp_config(pReq->base,&pReq->base_len,pReq->power,&pReq->power_len,
			pReq->modulus,&pReq->modulus_len,&pReq->result_len);
		pReq->status = 0;
		pReq->result_step = 0x2222;
	}
	else if (pReq->result_step == 0x3333)
	{
		iot_printf("atbmwifi_update_crypto_exp_result->\n");
		pReq->status = 0;
		pReq->result_step = 0x4444;
		atbmwifi_update_crypto_exp_result(pReq->result,pReq->result_step);
	}
	else
	{
		atbmwifi_crypto_exp_sem_post(pReq->result_step);
		pReq->status = -2;
	}
	pMsg->MsgId |= HI_CNF_BASE;
	HiSdio_ProgOutput(pMsg);
}

NORELOC  PUBLIC  void HI_SDIO_Extend_Fast_Cfg_Recv(HI_MSG_HDR *pMsg)
{	
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_FAST_CFG_RECV;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC  PUBLIC  void HI_SDIO_Extend_Fast_Cfg_Send(HI_MSG_HDR *pMsg)
{	
	hal_wait_for_mutex(&at_cmd_info.mutex_protect,-1);
	pMsg->MsgId |= HI_CNF_BASE;
	at_cmd_info.pMsg = pMsg;
	at_cmd_info.cmd_type = AT_CMD_FAST_CFG_SEND;
	at_cmd_info.is_new_cmd = 1;
	hal_release_mutex(&at_cmd_info.mutex_protect);
	app_work_SetEvent(SDIO_ATCMD_TASK_EVENT);
}

NORELOC const DTCM_CONST HI_MSG_HANDLER HiSDIOExtendMsg_DispatchTable[] =
{
	HI_SDIO_Extend_Fast_Cfg_Recv,  	//Message ID    0x00
	HI_SDIO_Extend_Fast_Cfg_Send,  	//Message ID    0x01	
};

NORELOC  PUBLIC  void HI_SDIO_Extend_Msg(HI_MSG_HDR *pMsg)
{
	uint8 extendId;
	HI_SDIO_EXTEND_MSG *pExtendMsg = (HI_SDIO_EXTEND_MSG *)(pMsg);
	
	extendId = pExtendMsg->extendId;

	if (extendId >= HiSDIOExtendMsg_Table_Size)
	{
		iot_printf("HI_SDIO_MsgId too big %x\n",extendId);
		pExtendMsg->status = -1;
		pMsg->MsgId |= HI_CNF_BASE;
		HiSdio_ProgOutput(pMsg);
		return;
	}
	
	(*HiSDIOExtendMsg_DispatchTable[extendId])(pMsg);
}

NORELOC const  DTCM_CONST HI_MSG_HANDLER HiSDIOMsg_DispatchTable[] =
{
    HI_SDIO_ReadMemory ,		//0
    HI_SDIO_WriteMemory,		//1	
    HI_SDIO_GetConfig  , 		//2
    HI_SDIO_JoinReq    ,		//3 join
	HI_SDIO_TxReq	   ,	    //Message ID    0x0004
    HI_SDIO_SetHostConfig,      //Message ID    0x0005
	HI_SDIO_CryptoExpConfig,	//Message ID    0x0006
	HI_SDIO_DefaultMsgHandler,	//Message ID    0x0007
	HI_SDIO_PSMode_Set    ,	    //Message ID    0x0008
	HI_SDIO_TCP_FILTER	   ,	//Message ID    0x0009
	HI_SDIO_Scan          ,     //Message ID    0x000A
	HI_SDIO_Get_ScanInfo  ,     //Message ID    0x000B
	HI_SDIO_Get_TCP_FILTER ,    //Message ID    0x000C
	HI_SDIO_Set_Wifi_Mode,      //Message ID    0x000D
	HI_SDIO_AP_Cfg         ,    //Message ID    0x000E
	HI_SDIO_Set_Wifi_Channel,   //Message ID    0x000F
	HI_SDIO_Set_CountryId  ,    //Message ID    0x0010
	HI_SDIO_Get_CountryId  ,    //Message ID    0x0011
	HI_SDIO_Get_StaList    ,    //Message ID    0x0012
	HI_SDIO_Smart_Cfg_Start,    //Message ID    0x0013
	HI_SDIO_Smart_Cfg_Stop ,    //Message ID    0x0014
	HI_SDIO_AP_Touch_Start ,    //Message ID    0x0015
	HI_SDIO_AP_Touch_Stop  ,    //Message ID    0x0016
	HI_SDIO_ETF_Start_Tx   ,    //Message ID    0x0017
	HI_SDIO_ETF_SingleTone ,    //Message ID    0x0018
	HI_SDIO_ETF_Stop_Tx    ,    //Message ID    0x0019
	HI_SDIO_ETF_Start_Rx   ,    //Message ID    0x001A
	HI_SDIO_ETF_Stop_Rx    ,    //Message ID    0x001B
	HI_SDIO_ETF_Reset_Rx   ,    //Message ID    0x001C
	HI_SDIO_Adaptive       ,    //Message ID    0x001D
	HI_SDIO_Get_Version    ,    //Message ID    0x001E
	HI_SDIO_Get_SDK_Version,    //Message ID    0x001F
	HI_SDIO_Firmware_Update,    //Message ID    0x0020
	HI_SDIO_Get_AP_Cfg     ,    //Message ID    0x0021
	HI_SDIO_Set_Beacon_Intvl,   //Message ID    0x0022
	HI_SDIO_Parse_Cmd      ,    //Message ID    0x0023
	HI_SDIO_Dbg_Print_Set  ,    //Message ID    0x0024
	HI_SDIO_ETF_Start_Rx_No_Drop,//Message ID   0x0025// sdio monitor used for linux smartconfig
	HI_SDIO_FW_Sleep       ,    //Message ID    0x0026
	HI_SDIO_Get_TxRate     ,    //Message ID    0x0027
	HI_SDIO_Send_IPC_Data  ,    //Message ID    0x0028
	HI_SDIO_Get_Scan_State ,    //Message ID    0x0029
	HI_SDIO_Get_RSSI       ,    //Message ID    0x002A
	HI_SDIO_Get_Time       ,    //Message ID    0x002B
	HI_SDIO_Clear_Wifi_Cfg ,    //Message ID    0x002C
	HI_SDIO_Get_Etf_Rx_Info,    //Message ID    0x002D
	HI_SDIO_Add_NetPattern,     //Message ID    0x002E
	HI_SDIO_Del_NetPattern,     //Message ID    0x002F
	HI_SDIO_Add_Conn_KeepAlive, //Message ID    0x0030
	HI_SDIO_Del_Conn_KeepAlive, //Message ID    0x0031
	HI_SDIO_KeepAlive_Switch,   //Message ID    0x0032
	HI_SDIO_KeepAlive_Lose_Map, //Message ID    0x0033
	HI_SDIO_Set_Wakeup_Ssid,    //Message ID    0x0034
	HI_SDIO_Clear_Wakeup_Ssid,  //Message ID    0x0035
	HI_SDIO_Auto_Reconnect_Enable,//Message ID  0x0036
	HI_SDIO_Wakeup_Event_Enable,//Message ID    0x0037
	HI_SDIO_Customer_Cmd,       //Message ID    0x0038
	HI_SDIO_Customer_Cert_Save, //Message ID    0x0039
	HI_SDIO_Check_Alive,        //Message ID    0x003A
	HI_SDIO_Direct_Buffer,      //Message ID    0x003B
	HI_SDIO_Force_Reboot,       //Message ID    0x003C
	HI_SDIO_Host_Network_Ok,    //Message ID    0x003D
	HI_SDIO_Host_Reboot_Notify, //Message ID    0x003E
	HI_SDIO_Extend_Msg,			//Message ID    0x003F
	//if add new msg please use HI_SDIO_Extend_Msg
};

static void Update_SDIOMsg_Table_Size(void)
{
	HiSDIOMsg_Table_Size = (sizeof(HiSDIOMsg_DispatchTable)/sizeof(HI_MSG_HANDLER));
	HiSDIOExtendMsg_Table_Size = (sizeof(HiSDIOExtendMsg_DispatchTable)/sizeof(HI_MSG_HANDLER));
}

//host setup done
ITCM_PRI3_FLASH_FUNC void HI_SDIO_Update_Init_Done(void)
{
	//sdio 通讯成功
	if(Hif_cfg.b_needInitSdio ==1){
		//gpio_output_value(sdioinit_indicate_gpio,0);
		s_sdioInit_done = true;
		HI_WakeupBT_Process(Wakeup_Gpio_Data_Get(),SDIO_INIT_DONE,0);
		Hif_cfg.b_needInitSdio =0;
		iot_printf("SDIO_INIT_DONE %x\n",HW_READ_REG(HIF_CONFIG_REG));
		atbmwifi_reason_event_indicate(WIFI_WAKEUP_REASON, 0);
		SDIO_Startup_Indication_OK();
	}
	else if(Hif_cfg.sdioInitstatus==SDIO_INIT_START){
		s_sdioInit_done = true;
		HI_WakeupBT_Process(Wakeup_Gpio_Data_Get(),SDIO_INIT_DONE,0);
		iot_printf("SDIO_INIT_DONE2 %x\n",HW_READ_REG(HIF_CONFIG_REG));
	}
}

NORELOC void SEC_TEXT_SDIO_FUNC HiSDIOMsg_Receive(HI_MSG_HDR *pMsg)
{
	unsigned      MsgId;

	MsgId  = pMsg->MsgId  ;

	//sdio 通讯成功
	HI_SDIO_Update_Init_Done();

	//sLmcGlobal.HiSdioReqInterfaceId = (uint8)WSM_MSG_GET_IF_ID(MsgId);
	// if(sLmcGlobal.HiSdioReqInterfaceId >= WSM_MAX_NUM_INTERFACE)
	//{
	///    MsgId = 0x0FFF;
	// }
	MsgId  = (MsgId & WSM_MSG_ID_MASK) ;
	
#if ATCMD_SDIO_PRJ
	if(MsgId & HI_ATCMD_BASE){
		SDIO_AT_Cmd_Recv(pMsg);
		return;
	}
#endif

	if (MsgId >= HiSDIOMsg_Table_Size)
	{
		iot_printf("HI_SDIO_MsgId too big %x\n",MsgId);
		MsgId = HiSDIOMsg_Table_Size - 1;
	}
	(*HiSDIOMsg_DispatchTable[MsgId])(pMsg);
}

//this function must call in idle task
//this function custom can't call
//host clear bit 12 ,when rmmod
//wifi can gosleep check
bool HOST_SDIO_can_sleep(){
	bool ret =0;
	hal_TaskSuspendAll();

	//先判断是否可以休眠,这个必须先判断
	if (Hif_cfg.sdioInitstatus == SDIO_INIT_WAIT) {
		ret= 1;
	}
	//when sdio init done(sdioInitstatus>= SDIO_INIT_DONE),host driver insmod,
	//HIF_CONTROL_REG bit clear by host ,we just goto sleep
	else if(Hif_cfg.sdioInitstatus >= SDIO_INIT_DONE){
		//linux driver will clear this bit in function atbm_fw_sleep
		//when host call atbm_fw_sleep, 6441 goto sleep not wait rmmod driver
		if((HW_READ_REG(HIF_CONTROL_REG)&HIF_CONTROL_WLAN_WUP)==0){	
		    //不再需要host发送休眠(fw_sleep) wsm cmd,直接进入休眠模式
			Hif_cfg.sdioInitstatus = SDIO_INIT_RMMOD;
			//host reboot notify check
			if (virtual_wakeup_gpio != 0xFE){
				virtual_wakeup_gpio=0;
			}
			g_host_can_rx_data=false;
			HI_WakeupBT_Process(Hif_cfg.lastgpioVal,SDIO_INIT_WAIT,1);
			virtual_wakeup_gpio=0;
			s_sdioInit_done=false;
			if (Hif_cfg.sdioInitstatus == SDIO_INIT_WAIT){
				if (!Hif_cfg.b_needInitSdio){
					HiSdio_ProcessOutputFlush();
				}
				clear_ip_frag_id_pool();// clear udp frag pool
				//清除busy 标识
				HiSdio_ClearPowerBusyEvent();
				//release sdio alive timer resource
				if (check_alive_sdio.is_alloc && check_alive_sdio.is_start){
					System_timer_cancel(check_alive_sdio.timer);
					check_alive_sdio.is_start = false;
				}
				iot_printf("go sleep\n");
				ret= 1;
				goto __exit;
			}
		}
		ret= 0;
	}
__exit:
	hal_TaskResumeAll();
	return ret;
}

bool HI_SDIO_Host_In_Rmmod(void)
{
	return HI_SDIO_Can_Adapt_Tcp_Tmr();
}

void HI_SDIO_RESUME()
{
	Hif_cfg.sdioInitstatus = SDIO_INIT_WAIT;	
	Hif_cfg.b_needInitSdio =1;
	s_sdioStatus_detect = SDIO_INIT_WAIT;
}

void HI_SDIO_SUSPEND()
{
}

void HI_SDIO_Notify_WakeUp(void)
{
	if (HOST_SDIO_can_wakeup_host()){
		app_work_SetEvent(SDIO_WKUP_TASK_EVENT);
	}
}

/*************************************************************************
 *
 * NAME         : LMACtoUMAC_EventIndication
 *
 * PARAMETERS   : (EVENT_INDICATION *) pEventIndication
 *
 * RETURNS      : void
 *
 * DESCRIPTION  :
 *
 *************************************************************************
 */
int LMACtoUMAC_EventIndicationSdio(u8 InterfaceId,u16 EventId,u8 *buffer,int len)
{
	WSM_HI_SDIO_EVENT_IND * pWsmEventInd;

	if ((EventId==HOST_SDIO_INPUTCHAN_EVENT_ID) && (Hif_cfg.sdioInitstatus==SDIO_INIT_START)){
		iot_printf("when sdio_init_start staus, force send inputchan event to sdio\n");
	}
	else {
		if(HOST_SDIO_INIT_DONE()==0){		
			DBG_Printf("sdio not init but use sdio tx event,event drop\n");
			return 0;
		}
	}
	if(MAX_SDIO_EVENT_BUFFER_LEN < len){
		DBG_Printf("LMACtoUMAC_EventSdio len %d bug %x\n",len,EventId);
		return -1;
	}

	/* get Indication Buffer */
	pWsmEventInd = (WSM_HI_SDIO_EVENT_IND *) HiMsg_RequestRxIndBuf(sizeof(WSM_HI_SDIO_EVENT_IND));

	if (pWsmEventInd)
	{
		pWsmEventInd->MsgId  = EMBED_LINK_ID_IN_MSG(WSM_HI_SDIO_EVENT_IND_ID, InterfaceId); /* Message Id */
		pWsmEventInd->MsgLen = sizeof(WSM_HI_SDIO_EVENT_IND);
		pWsmEventInd->EventId = EventId;
		if(buffer!= NULL){
			memcpy(pWsmEventInd->buffer,buffer,len);
		}
		//dump_mem(pWsmEventInd,64);
		/* Receive Packet Indication to HOST */
		HiSdio_ProgOutput((HI_MSG_HDR *)pWsmEventInd);
	}
	else 
	{
		//LMAC_BREAK(ADAPT_ERROR_CODE_5 );
		DBG_Printf("LMACtoUMAC_EventSdi too many bug %x\n ",EventId);
		return -1;
	}
	return 0;
}

void check_magic_pkt_match(UDP_HDR *pUdpHdr)
{
	u8 *data = (u8 *)pUdpHdr + sizeof(UDP_HDR);
	u16 data_len = ntohs(pUdpHdr->Length) - sizeof(UDP_HDR);
	u8 sync_data[6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
	u8 mac_addr[6];
	int i = 0;

	if (!(wakeup_event_support_ext&BIT(WAKEUP_TYPE_MAGIC_PKT))){
		return;
	}
	if (!HOST_SDIO_can_wakeup_host()){
		return;
	}
	if (data_len != (6+96) && data_len != (6+96+4) && data_len != (6+96+6)){
		return;
	}
	dump_mem(data, 24);
	if (memcmp(sync_data, data, 6)){
		return;
	}

	atbm_wifi_get_mac_addr((u8 *)&mac_addr);
	data += 6;

	for (i=0; i<96; i+=6){
		if (memcmp(&mac_addr, data+i, 6)){
			return;
		}
	}
	wakeup_host_reason = WAKEUP_TYPE_MAGIC_PKT;
	HI_SDIO_Notify_WakeUp();
}

ITCM_PRI3_FLASH_FUNC void check_netpattern_match(IP_HDR *pIPHdr, TCP_HDR *pTcpHdr, UDP_HDR *pUdpHdr, u16 sport, bool is_tcp)
{
	int i = 0;
	u8 *data = NULL;
	u16 data_len = 0;
	int in_used = 0;
	unsigned int src_addr = 0;

	if ((is_tcp && !(wakeup_event_support_ext&BIT(WAKEUP_TYPE_TCP_NETPATTERN)))
		|| (!is_tcp && !(wakeup_event_support_ext&BIT(WAKEUP_TYPE_UDP_NETPATTERN)))){
		return;
	}
	if (!HOST_SDIO_can_wakeup_host()){
		return;
	}
	for (i=0; i<MAX_NETPATTERN_NUM; i++){
		if (NetPattern_Info[i].is_used
			&& NetPattern_Info[i].net_pattern.is_tcp == is_tcp
			&& NetPattern_Info[i].net_pattern.ip_port == sport){
			in_used = 1;
			break;
		}
	}
	if (!in_used){
		return;
	}

	src_addr = pIPHdr->Source_adr[0]|(pIPHdr->Source_adr[1]<<8)|(pIPHdr->Source_adr[2]<<16)|(pIPHdr->Source_adr[3]<<24);

	if (is_tcp){
		data = (u8 *)(pTcpHdr)+(ntohs(pTcpHdr->_hdrlen_rsvd_flags)>>12) * sizeof(uint32);
		data_len = ntohs(pIPHdr->Length) - pIPHdr->Hdr_length * sizeof(uint32) - (ntohs(pTcpHdr->_hdrlen_rsvd_flags)>>12) * sizeof(uint32);
	}
	else {
		data = (u8 *)(pUdpHdr+1);
		data_len = ntohs(pUdpHdr->Length) - sizeof(UDP_HDR);
	}
	for (i=0; i<MAX_NETPATTERN_NUM; i++){
		if (NetPattern_Info[i].is_used
			&& NetPattern_Info[i].net_pattern.is_tcp == is_tcp
			&& NetPattern_Info[i].net_pattern.ip_port == sport
			&& NetPattern_Info[i].net_pattern.ip_addr == src_addr
			&& NetPattern_Info[i].net_pattern.data_len == data_len
			&& memcmp(NetPattern_Info[i].net_pattern.data, data, data_len) == 0){
			if (is_tcp){
				wakeup_host_reason = WAKEUP_TYPE_TCP_NETPATTERN;
			}
			else {
				wakeup_host_reason = WAKEUP_TYPE_UDP_NETPATTERN;
			}
			HI_SDIO_Notify_WakeUp();
		}
	}
}

PRIVATE void keepalive_timer(void *arg)
{
	int ret = 0;
	int index = (int)arg;

	if (KeepAlive_Info[index].is_tcp){
		ret = send(KeepAlive_Info[index].socket, KeepAlive_Info[index].text, strlen(KeepAlive_Info[index].text), MSG_DONTWAIT);
		if (ret < 0){
			wifi_printk(WIFI_DBG_ERROR, "tcp send error\n");
			lwip_close(KeepAlive_Info[index].socket);
			KeepAlive_Info[index].lose_conn = 1;
		}
	}
	else {
		struct sockaddr_in addrto;
		memset(&addrto, 0, sizeof(struct sockaddr_in));
		addrto.sin_addr.s_addr = KeepAlive_Info[index].addr;
		addrto.sin_family = AF_INET;
		addrto.sin_port = htons(KeepAlive_Info[index].port);
		ret = lwip_sendto(KeepAlive_Info[index].socket, KeepAlive_Info[index].text, strlen(KeepAlive_Info[index].text), 0, (struct sockaddr *)&addrto, sizeof(struct sockaddr_in));
		if (ret < 0) {
			wifi_printk(WIFI_DBG_ERROR, "udp send error\n");
			lwip_close(KeepAlive_Info[index].socket);
			KeepAlive_Info[index].lose_conn = 1;
		}
	}

	System_timer_start(KeepAlive_Info[index].timer, KeepAlive_Info[index].period);
}

PRIVATE int atbm_sdio_create_socket(u32 addr, u16 port, u8 is_tcp)
{
	int socket;
	int type;

	if (is_tcp){
		type = SOCK_STREAM;
	}
	else {
		type = SOCK_DGRAM;
	}

	socket = socket(AF_INET, type, 0);
	if (socket == -1 || socket >= NUM_SOCKETS){
		wifi_printk(WIFI_DBG_ERROR, "socket fail ------");
		return -1;
	}

	if (is_tcp){
		struct sockaddr_in serv;

		memset(&serv, 0, sizeof(struct sockaddr_in));
		serv.sin_family = AF_INET;
		serv.sin_port = htons(port);
		serv.sin_addr.s_addr = addr;
		if((connect(socket, (struct sockaddr*)&serv, sizeof(struct sockaddr_in))) == -1)
		{
			wifi_printk(WIFI_DBG_ERROR, "connect fail ------\n");
			lwip_close(socket);
			return -1;
		}
	}
	return socket;
}

PRIVATE int atbm_sdio_create_keepalive(u32 index)
{
	int socket = 0;

	if (!KeepAlive_Info[index].is_used){
		wifi_printk(WIFI_DBG_ERROR, "atbm_sdio_create_keepalive %d not config\n");
		return -1;
	}

	if (KeepAlive_Info[index].is_created){
		wifi_printk(WIFI_DBG_ERROR, "atbm_sdio_create_keepalive %d has been created\n");
		return -1;
	}
	
	socket = atbm_sdio_create_socket(KeepAlive_Info[index].addr, KeepAlive_Info[index].port, KeepAlive_Info[index].is_tcp);
	if(socket == -1){
		wifi_printk(WIFI_DBG_ERROR, "atbm_sdio_create_socket err\n");
		KeepAlive_Info[index].lose_conn = 1;
		return -1;
	}
	if (KeepAlive_Info[index].lose_conn){
		KeepAlive_Info[index].lose_conn = 0;
	}

	KeepAlive_Info[index].timer = System_timer_malloc(keepalive_timer, (void *)index);
	if (KeepAlive_Info[index].timer == NULL){
		wifi_printk(WIFI_DBG_ERROR, "System_timer_malloc err\n");
		lwip_close(socket);
		return -1;
	}
	KeepAlive_Info[index].socket = socket;
	KeepAlive_Info[index].is_created = 1;
	System_timer_start(KeepAlive_Info[index].timer, KeepAlive_Info[index].period);
	return 0;
}

PRIVATE int atbm_sdio_destroy_keepalive(u32 index)
{
	if (KeepAlive_Info[index].is_used && KeepAlive_Info[index].is_created){
		System_timer_cancel(KeepAlive_Info[index].timer);
		System_timer_free(KeepAlive_Info[index].timer);
		lwip_close(KeepAlive_Info[index].socket);
		KeepAlive_Info[index].lose_conn = 0;
		KeepAlive_Info[index].is_created = 0;
	}
	return 0;
}
#endif

PUBLIC void atbm_sdio_check_wk_ssid(char *ssid, int ssid_length)
{
#if USE_HI_SDIO
	int i = 0;

	if (!(wakeup_event_support_ext&BIT(WAKEUP_TYPE_SSID_MATCH))){
		return;
	}
	for (i=0; i<MAX_WK_SSID_NUM; i++){
		if (Wk_Ssid_Info[i].ssid_len != 0 && Wk_Ssid_Info[i].ssid_len == ssid_length){
			if (memcmp(Wk_Ssid_Info[i].ssid, ssid, ssid_length) == 0){
				wakeup_host_reason = WAKEUP_TYPE_SSID_MATCH;
				HI_SDIO_Notify_WakeUp();
				break;
			}
		}
	}
#endif
}

PUBLIC int atbm_wifi_customer_private_event_to_sdio(u8 *buffer, u16 len)
{
#if USE_HI_SDIO
	return LMACtoUMAC_EventIndicationSdio(0, HOST_CUSTOMER_PRIVATE_EVENT_ID, buffer, len);
#else
	return -1;
#endif
}

PUBLIC int atbm_sdio_update_saved_ba_params(struct atbm_ba_params *ba_params, bool force)
{
#if USE_HI_SDIO
	if (!tid_ba_save_init)
	{
		memset(&tid_ba_params, 0xff, sizeof(tid_ba_params));
		memset(&tid_ba_params_bak, 0xff, sizeof(tid_ba_params_bak));
		tid_ba_save_init = true;
	}
	if (!force)
	{
		if (ba_params && (ba_params->tid < ATBM_MAX_TID_PARAMS))
		{
			memcpy(&tid_ba_params[ba_params->tid], ba_params, sizeof(struct atbm_ba_params));
			memcpy(&tid_ba_params_bak[ba_params->tid], ba_params, sizeof(struct atbm_ba_params));
		}
	}
	if (Hif.bHostBAParamSync)
	{
		if (HOST_SDIO_INIT_DONE())
		{
			DBG_Printf("Notify HOST BA params.\n");
			if (force){
				LMACtoUMAC_EventIndicationSdio(0, HOST_BA_PARAMS_NOTIFY_EVENT_ID,(u8 *) &tid_ba_params_bak, sizeof(tid_ba_params_bak));
			}
			else
			{
				LMACtoUMAC_EventIndicationSdio(0, HOST_BA_PARAMS_NOTIFY_EVENT_ID, (u8 *)&tid_ba_params, sizeof(tid_ba_params));
			}
			DBG_Printf("Clear notifyed BA params.\n");
			memset(&tid_ba_params, 0xff, sizeof(tid_ba_params));
		}
	}
#endif
	return 0;
}

PUBLIC void atbm_sdio_saved_ba_params_reset(void)
{
#if USE_HI_SDIO
	memset(&tid_ba_params, 0xff, sizeof(tid_ba_params));
	memset(&tid_ba_params_bak, 0xff, sizeof(tid_ba_params_bak));
#endif
}

