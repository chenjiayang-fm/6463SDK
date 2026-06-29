#include <netif.h>
#include "cli.h"
#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"

#include "debug.h"
#include "app_wifi.h"
#include "lwip/sockets.h"

#include "lwip_apps/sntp/sntp.h"
#include "gpio.h"
#include "wifi_api.h"
#include "app_AT_cmd.h"
#include "joylink_config.h"
#include "joylink_plug_app.h"
#include "joylink_dev.h"


extern uint8 smt_type;





//#include "joy_cjson.h"
//#include "iot.h"

extern int UART_set_baudrate_test(unsigned long baudrate);
	

u32_t smartconfig_done_flag = 1;
uint32 s_push_down_start_time = 0, s_push_down_end_time = 0;
unsigned char floating_state = 1;



void Gpio_reload_Handler(UINT32 channel_no)
{

	//int  level;
	//int gpo_level ;

	uint32 time_stamp = 0;
	time_stamp = hal_time_get();

	//level = (int)gpio_input_value(channel_no);
	//gpo_level = (int)(level);

	if((gpio_input_value(channel_no)) == 1)
	{		
		if(floating_state == 0)  //state switch  from low level to high level.
		{
			s_push_down_end_time = time_stamp;
			iot_printf("Currnt state on high level-->s_push_down_end_time:%u \n", s_push_down_end_time);
		}		  
		floating_state = 1;		
	}
	else
	{			
		if((floating_state == 1)&&(time_stamp > s_push_down_end_time + 100))  //state switch  from high level to low level &&  not push down within 100ms after pop up. 
		{ 		
			s_push_down_start_time = time_stamp;
			s_push_down_end_time = 0;
			iot_printf("Currnt state on  low level-->s_push_down_start_time :%u\n",s_push_down_start_time);
		}
		floating_state = 0;			
	}	
	//DBG_Printf("time:%u level:%d gpo_level:%d\n",time_stamp, level, gpo_level);
}

void GPIO_indicate_thread()
{

	uint32 s_time_push_down = 0;
	//int ret = 0;
	int wifi_connected = 0;
	while(1)
	{

		s_time_push_down = 0;
		if(s_push_down_end_time > s_push_down_start_time + 100)
		{
			s_time_push_down = s_push_down_end_time - s_push_down_start_time;
			iot_printf("push duration:%u start:%u  end %u\n",s_time_push_down, s_push_down_start_time,s_push_down_end_time);
		}
		
		s_push_down_end_time = 0;	
		
		if((s_time_push_down > 2500)&&(s_time_push_down < 8000))
		{
			atbm_wifi_smart_config_start(JOYLINK_CONFIGURE);
			smartconfig_done_flag = 0;			
			iot_printf("smart config status will blinking...\n");
			continue;
		}				
		
		if(!smartconfig_done_flag){	
		    iot_printf("smart config status blinking...\n");
			gpio_output_value(GPIO2,0);
			mdelay(100);
			gpio_output_value(GPIO2,1);
			mdelay(100);
		}
		wifi_connected = atbm_wifi_is_connect_ok();

        if((wifi_connected)&&(dhcp_supplied_address(g_wifinetif[0]) ))
        {
           	//iot_printf("g_wifinetif[0]->dhcp->state:%d wifi_connected:%d\n",(struct netif *)g_wifinetif[0]->dhcp->state, wifi_connected);		
      	 	 smartconfig_done_flag = 1;
        }
		//iot_printf("g_wifinetif[0]->dhcp->state:%d wifi_connected:%d\n",(struct netif *)g_wifinetif[0]->dhcp->state, wifi_connected);
		
		mdelay(200);
	}
}

FLASH_FUNC void Joylink_GPIO_Init_config(void)
{

	gpio_init();

	//配置nReload 引脚 输入 上拉
	gpio_set_pin_func(GPIO0, GPIO_FUNC);
	gpio_input_config(GPIO0);
//	gpio_pull_value(GPIO0,1);
	gpio_interrupt_config(GPIO0, GPIO_INT_DUAL_EDGE, Gpio_reload_Handler);

	//配置nLink 引脚 输出
	
	gpio_set_pin_func(GPIO2, GPIO_FUNC);
    gpio_output_config(GPIO2);
    gpio_pull_value(GPIO2,1);
	//UART_set_baudrate_test(115200);*/
	{
		hal_thread_t	thread; 
		thread.fn		= GPIO_indicate_thread; 
		thread.name 		= "GPIO_indicate";
		thread.stack_size	= CONFIG_MAIN_STACK_SIZE;
		thread.arg		= NULL;
		thread.prio 		= 8;
		thread.task 	= NULL;
		thread.ptos 	= NULL;
		hal_create_thread(&thread);
	}

}




extern int joylink_main_start();

extern int atbmwifi_wait_connect();

#define EVB_TEST_BOARD //the polarity is inverted

#ifdef EVB_TEST_BOARD
#define JOYLINK_PLUG_POWER_ON       0
#define JOYLINK_PLUG_POWER_OFF      1
#define JOYLINK_PLUG_POWER_GPIO_CH_NUM 2
//GPIO polarity.
#define JOYLINK_POWER_ON_GPO_POLARITY   0
#define JOYLINK_POWER_OFF_GPO_POLARITY  1
#else 
#define JOYLINK_PLUG_POWER_ON       1
#define JOYLINK_PLUG_POWER_OFF      0
#define JOYLINK_PLUG_POWER_GPIO_CH_NUM 2
//GPIO polarity.
#define JOYLINK_POWER_ON_GPO_POLARITY  1
#define JOYLINK_POWER_OFF_GPO_POLARITY  0
#endif


FLASH_FUNC int joylink_power_on_pin_mux_cfg(void)
{
	//HW_WRITE_REG_BIT(APB_SMU_REGS+0xaC, 18,16,2);
	gpio_set_pin_func(GPIO2,GPIO_FUNC);
	gpio_output_config(JOYLINK_PLUG_POWER_GPIO_CH_NUM);
	return 0;
}

FLASH_FUNC int  joylink_set_power_state(unsigned char power_state)
{
	//gpio_output_config(channel_no);
	unsigned char u8level;
	unsigned char channel_no = JOYLINK_PLUG_POWER_GPIO_CH_NUM;	

	gpio_pull_value(channel_no,1);

	//iot_printf("KKKKKKKKKKK joylink_set_power_state:%d\n", power_state);

	u8level = get_gpio_output_value(channel_no);

	iot_printf(" joylink_set_power_state:%d level before set:%d \n", power_state, u8level);

	if(power_state)
	{
		if(u8level != JOYLINK_POWER_ON_GPO_POLARITY)  //if power on already, do nothing
		{
			gpio_output_value(channel_no,JOYLINK_POWER_ON_GPO_POLARITY); //power on
		}
	}else{
		gpio_output_value(channel_no,JOYLINK_POWER_OFF_GPO_POLARITY);  //cut off		
	}

	return 0;

}
FLASH_FUNC int joylink_get_power_state(unsigned char *power_state)
{
	//gpio_output_config(channel_no);
	unsigned char u8level;
	unsigned char channel_no = JOYLINK_PLUG_POWER_GPIO_CH_NUM;	

	//gpio_pull_value(channel_no,1);

	u8level = get_gpio_output_value(channel_no);

	if(u8level  == JOYLINK_PLUG_POWER_ON)
	{
		*power_state = 1;
	}else{
		*power_state = 0;
	}
	iot_printf(" joylink_get_power_state  power_state:%d u8level:%d\n", *power_state, u8level);

	return 0;

}




/*
uint32 sntp_get_current_timestamp();
char* sntp_get_real_time(time_t t);
void sntp_init(void);
void sntp_stop(void);

sint8 sntp_get_timezone(void);
bool sntp_set_timezone(sint8 timezone);
void sntp_setserver(u8_t idx, const ip_addr *addr); 
void sntp_setservername(u8_t idx, char *server);

*/

int ylink_get_jlp_info(joylink_info_t *joylink_info)
{
   // JOYLINK_PARAM_CHECK(!joylink_info);

    memcpy(&(joylink_info->device_info), &(_g_pdev), sizeof(JLDevice_t));
    joylink_info->innet_aes_key = JOYLINK_SMARTCONFIG_SECRETKEY;

    return JOYLINK_OK;
}

void esp_joylink_set_version(uint8_t version)
{
    joylink_dev_get_jlp_info(&_g_pdev->jlp);

    if (_g_pdev->jlp.version != version) {
        _g_pdev->jlp.version = version;
        iot_printf("set firmware version as %d\n", version);
        joylink_dev_set_attr_jlp(&(_g_pdev->jlp));
    }
}



void joylink_product_info_init()
{
	
	joylink_info_t *product_info = (joylink_info_t*)malloc(sizeof(joylink_info_t));
	
		if(!product_info)
			iot_printf("malloc failed\n");
	
		memset(product_info, 0, sizeof(joylink_info_t));
		
		product_info->innet_aes_key = JOYLINK_SMARTCONFIG_SECRETKEY;
		product_info->device_info.local_port = 80;
		product_info->device_info.jlp.version = JOYLINK_VERSION;
		product_info->device_info.jlp.devtype = JOYLINK_DEV_TYPE;
		product_info->device_info.jlp.cmd_tran_type = E_CMD_TYPE_LUA_SCRIPT,
		strncpy(product_info->device_info.jlp.joylink_server, "",sizeof(product_info->device_info.jlp.joylink_server));
		product_info->device_info.jlp.server_port = JOYLINK_SERVER_PORT;
		strncpy(product_info->device_info.jlp.firmwareVersion, "", sizeof(product_info->device_info.jlp.firmwareVersion));
		strncpy(product_info->device_info.jlp.modelCode, "", sizeof(product_info->device_info.jlp.modelCode));
		strncpy(product_info->device_info.jlp.uuid, JOYLINK_CLOUD_UUID, sizeof(product_info->device_info.jlp.uuid));
		product_info->device_info.jlp.lancon = E_LAN_CTRL_ENABLE;
		strncpy(product_info->device_info.idt.cloud_pub_key, JOYLINK_CLOUD_PUBLIC_KEY, sizeof(product_info->device_info.idt.cloud_pub_key));
	
		strncpy(product_info->device_info.jlp.CID, JOYLINK_CID, sizeof(product_info->device_info.jlp.CID));
	 
		uint8 mac_addr[6] = {0};
		atbm_wifi_get_mac_addr(mac_addr);
	
		iot_printf("%02x:%02x:%02x:%02x:%02x:%02x\n", mac_addr[0], mac_addr[1],mac_addr[2],mac_addr[3],mac_addr[4],mac_addr[5]);
		
		snprintf(product_info->device_info.jlp.mac, sizeof(product_info->device_info.jlp.mac), MACSTR, MAC2STR(mac_addr));

		memcpy(_g_pdev, &(product_info->device_info), sizeof(JLDevice_t));
		free(product_info);
}

void sntp_sample_code()
{
	time_t time;

	/*Set ntp server*/
	sntp_setservername(0, "cn.ntp.org.cn");
	sntp_setservername(1, "cn.pool.ntp.org");
	sntp_setservername(2, "us.pool.ntp.org");

	/*Set time zone, here set as East 8 time zone, Beijing time*/
	sntp_set_timezone(8);

	/*start sntp query*/
	sntp_init();

	mdelay(1000);

	/*get ntp time and print converted date*/
	time = sntp_get_current_timestamp();	
	printf("time:%u  date:%s\n", time, sntp_get_real_time(time));

	sntp_stop();
}




#define CONFIG_JOYLINK_APP_STK_SIZE (1024*2)
FLASH_FUNC void  joylink_plug_app_thread(void *param)
{
	//struct ip_addr netmask, gw, ip_addr;
	int ret = TRUE;
	//int i = 0;
	//unsigned char power_state = 0;
	TaskDebug_Put();

	wifi_printk(WIFI_OS,"joylink_plug_app_thread++++++++++\n");
	ret = atbmwifi_wait_connect();
	if(ret == TRUE){
		mdelay(2000);
		joylink_power_on_pin_mux_cfg();
		mdelay(2000);
	
		smartconfig_done_flag = 1;	//net connected.

		//sntp_sample_code();
		joylink_main_start();
	}
}



FLASH_FUNC void Joylink_Plug_APP_Init(void)
{
	mdelay(200);

	iot_printf("Joylink_Plug_APP_Init main++ \n");
	Joylink_GPIO_Init_config();
	joylink_product_info_init();
    smt_type = JOYLINK_CONFIGURE;
	sys_thread_new("joylink", joylink_plug_app_thread, NULL,CONFIG_JOYLINK_APP_STK_SIZE,CONFIG_TCPAPP_THREAD_PRIORITY);

}


