/**************************************************************************************************************
* altobeam iot at cmd file 
*
* Copyright (c) 2018, altobeam.inc   All rights reserved.
* Permission is hereby granted for use on Altobeam IOT 6421 only,
* in which case ,it is free to  redistribute it and/or modify
*
*****************************************************************************************************************/

#ifdef CONFIG_MQTT_AT_CMD
#include "hal.h"
#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "lwip_apps/sntp/sntp.h"

#include "app_AT_cmd.h"
#include "app_mqtt_AT_cmd.h"
#include "atbm_wifi_driver_api_export.h"

 
#define MQTT_YIELD_TIME 500
#define CONFIG_MQTT_APP_STK_SIZE 1024*8 //MQTT+TLS
#define AT_MQTT_SSL_VERIFY_NONE		1


extern char UART_TSPT_RxStr[TSPT_RX_BUF_SIZE];
extern u32_t Uart_TSPT_buffer_len;
extern void Command_SetPolling(int Polling);
extern void Console_SetPolling(int Polling);


DTCM_ZI ATBM_MQTT_CONTEXT  at_mqtt_client_cxt;


/*192.168.100.101,8883 mqtt test server certificate */
FLASH_RDATA const char *iotx_ca_crt_test_server = \
{
	\
		"-----BEGIN CERTIFICATE-----\r\n"
		"MIIDpzCCAo+gAwIBAgIJAOUrMX46QhBbMA0GCSqGSIb3DQEBCwUAMGkxCzAJBgNV\r\n"
		"BAYTAkNOMRAwDgYDVQQIDAdiZWlqaW5nMRAwDgYDVQQHDAdiZWlqaW5nMQ0wCwYD\r\n"
		"VQQKDARhdGJtMQ0wCwYDVQQLDARhdGJtMRgwFgYDVQQDDA8xOTIuMTY4LjEwMC4x\r\n"
		"MDEwIBcNMTkxMTA4MDMxNTQ3WhgPMjExOTEwMTUwMzE1NDdaMGkxCzAJBgNVBAYT\r\n"
		"AkNOMRAwDgYDVQQIDAdiZWlqaW5nMRAwDgYDVQQHDAdiZWlqaW5nMQ0wCwYDVQQK\r\n"
		"DARhdGJtMQ0wCwYDVQQLDARhdGJtMRgwFgYDVQQDDA8xOTIuMTY4LjEwMC4xMDEw\r\n"
		"ggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQCi7KaebjW92+PijNm72uHd\r\n"
		"HjzpQhX3GvjPulJRUYnK2Yyo2aHwzJhX0k+T/64gG/esQft3NO1g0q+46wcbMA7T\r\n"
		"qa5nquopcasdHYvnm5PmPm2N2PCu4Y3pot2uHrSir6lQyA+2yh92SutKyOOH06Ho\r\n"
		"u9I3/kHZKKhQ/jOQWOeC00WhLI/zDBFu4GfBMvq1C5YFl5Spr8HnLOLMSjgNeFZG\r\n"
		"Q5fMUOOHMTha1P4sFRMvjqCuoTI+8ntMMjIeBCXbxy6MshCy5r76Tu2WNd14fxTM\r\n"
		"4UVBdQe36oprEKyJ+gmMlIoYIkBJfxIDLDCBEtBLnLGYFkiuvrEy1Huh0A/qwDvd\r\n"
		"AgMBAAGjUDBOMB0GA1UdDgQWBBScwuI6qmad/fZghOWbMR/CuHcQcDAfBgNVHSME\r\n"
		"GDAWgBScwuI6qmad/fZghOWbMR/CuHcQcDAMBgNVHRMEBTADAQH/MA0GCSqGSIb3\r\n"
		"DQEBCwUAA4IBAQAWnLyIJwldIDYWB6pBsOBRYGFee+aCHnSyMlw7CxL6N0GTYuaR\r\n"
		"YLyMJxo1o03ihv1yDsCcWlEcDWaAXVOw8zGVmHS3hqGH7s7s4UNWJsnu+K6Bg955\r\n"
		"ehU88rur/dfI9A4hRJ89DZYQL+PIL0Q4pXm3H1RNy3GC1IbZb6SStXTesjt/jK8o\r\n"
		"WASLqB4XLn7GdtA5IlNJlTMTRLjOpbU3mt0u9ziLMwacF7EtQ2M20wY0FA7twvkO\r\n"
		"MLlXveOVRmMP2sQOWOFZhcuq6ns/VvhoBpzD7IxEZRG/jDqm7Aj2iu7o/6r/PXxL\r\n"
		"Ou1nyuTXx4D7wyPi2McWTc34xQAQPNtBVnmP\r\n"
		"-----END CERTIFICATE-----\r\n"
};


extern void Command_SetPolling(int Polling);
extern void UART_TSPT_Sendbuff(char *str,int num);
extern void UART_TSPT_SendStr(const char *str);


FLASH_FUNC static void mqtt_message_arrive(MessageData* data)
{
	char mqtt_msg_dump[64] = {0};
	
	memset(mqtt_msg_dump, '\0', sizeof(mqtt_msg_dump));		
	sprintf(mqtt_msg_dump,"+TOPIC_LEN=%d,PAYLOAD_LEN=%d:", 
		data->topicName->lenstring.len, data->message->payloadlen);
	Console_SetPolling(1);
	UART_TSPT_Sendbuff(mqtt_msg_dump, strlen(mqtt_msg_dump));
	UART_TSPT_Sendbuff(data->topicName->lenstring.data, data->topicName->lenstring.len);
	UART_TSPT_SendStr(", ");
	UART_TSPT_Sendbuff((char*)data->message->payload, data->message->payloadlen);
	Console_SetPolling(0);
}

FLASH_FUNC static void mqtt_send_callback(int send_status)
{
	if(send_status == 0)
	{
		UART_TSPT_SendStr("+Send OK\r\n");
	}else
	{
		UART_TSPT_SendStr("+Send ERR\r\n");
	}
}

FLASH_FUNC static int mqtt_at_close(void)
{
	if(at_mqtt_client_cxt.mqtt_status != ATBM_MQTT_CONNECTED)
	{
		return -1;
	}
	at_mqtt_client_cxt.mqtt_status = ATBM_MQTT_DISCONNECTING;
	
	MQTTDisconnect(&at_mqtt_client_cxt.at_mqtt_client);
	hal_sleep(100);
	Networkclose(&at_mqtt_client_cxt.network);

	if (NULL != at_mqtt_client_cxt.msg_buf) {
		free(at_mqtt_client_cxt.msg_buf);
		at_mqtt_client_cxt.msg_buf = NULL;
	}

	if (NULL != at_mqtt_client_cxt.msg_readbuf) {
		free(at_mqtt_client_cxt.msg_readbuf);
		at_mqtt_client_cxt.msg_readbuf = NULL;
	}

	Console_SetPolling(1);
	UART_TSPT_SendStr("MQTT disconnect!\r\n");
	Console_SetPolling(0);
	at_mqtt_client_cxt.mqtt_status = ATBM_MQTT_DISCONNECTED;
	
	return 0;
}


static void mqtt_disconnect_callback(void)
{
	if(at_mqtt_client_cxt.at_mqtt_client.isconnected == 0){
		mqtt_at_close();
	}
}

static int mqtt_connect()
{
	int rc = 0;
	char* address = at_mqtt_client_cxt.mqtt_client_info.host;
	int port = at_mqtt_client_cxt.mqtt_client_info.port;
#if defined(MQTTV5)
	MQTTV5Packet_connectData connectData = MQTTV5Packet_connectData_initializer;
#else
	MQTTPacket_connectData connectData = MQTTPacket_connectData_initializer;
#endif /* MQTTV5 */

	if (NULL == (at_mqtt_client_cxt.msg_buf = (char *)malloc(ATBM_MQTT_MSG_MAX_LEN))) {
		iot_printf("not enough memory");
		rc = -1;
		return rc;
	}

	if (NULL == (at_mqtt_client_cxt.msg_readbuf = (char *)malloc(ATBM_MQTT_MSG_MAX_LEN))) {
		iot_printf("not enough memory");
		rc = -1;
		return rc;
	}

#if defined(MQTTV5)
	memcpy(&at_mqtt_client_cxt.connectData, &connectData, sizeof(MQTTV5Packet_connectData));
#else
	memcpy(&at_mqtt_client_cxt.connectData, &connectData, sizeof(MQTTPacket_connectData));
#endif /* MQTTV5 */
	memset(&at_mqtt_client_cxt.network, 0, sizeof(Network));
	memset(&at_mqtt_client_cxt.at_mqtt_client, 0, sizeof(MQTTClient));
	
	MQTTClientInit(&at_mqtt_client_cxt.at_mqtt_client, &at_mqtt_client_cxt.network, 10000, 
		(u8 *)at_mqtt_client_cxt.msg_buf, ATBM_MQTT_MSG_MAX_LEN, (u8 *)at_mqtt_client_cxt.msg_readbuf, ATBM_MQTT_MSG_MAX_LEN);

	if(at_mqtt_client_cxt.mqtt_client_info.linkType == ATBM_MQTT_DIRECT){
		NetworkInit(&at_mqtt_client_cxt.network);
	    if ((rc = NetworkConnect(&at_mqtt_client_cxt.network, address, port)) != 0) {
	        iot_printf("Return code from network connect is %d\n", rc);
			return rc;
	    }
	}else {
#ifdef CONFIG_MBEDTLS_SUPPORT
#if AT_MQTT_SSL_VERIFY_NONE
		at_mqtt_client_cxt.network.crt = NULL;
		at_mqtt_client_cxt.network.crt_len = 0;
#else
		at_mqtt_client_cxt.network.crt = iotx_ca_crt_test_server;
		at_mqtt_client_cxt.network.crt_len = strlen(iotx_ca_crt_test_server) + 1;
#endif
		NetworkInitSSL(&at_mqtt_client_cxt.network);
	    if ((rc = NetworkConnectSSL(&at_mqtt_client_cxt.network, address, port)) != 0) {
	        iot_printf("Return code from network connect is %d\n", rc);
			return rc;
	    }
#else
		iot_printf("MbedTls is not open, unsupport MQTT+TLS\n", rc);
		rc = -1;
		return rc;
#endif
	}	

	//at_mqtt_client_cxt.connectData.MQTTVersion = 4;
	at_mqtt_client_cxt.connectData.clientID.cstring = at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.client_id;
	if(strlen(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.user_name)){
		at_mqtt_client_cxt.connectData.username.cstring = at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.user_name;
	}

	if(strlen(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.password)){
		at_mqtt_client_cxt.connectData.password.cstring = at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.password;
	}

	at_mqtt_client_cxt.at_mqtt_client.disconnectHandler = mqtt_disconnect_callback;

	rc = MQTTConnect(&at_mqtt_client_cxt.at_mqtt_client, &at_mqtt_client_cxt.connectData);
	if(rc != 0){
        iot_printf("MQTTConnect error code is %d\n", rc);
		return rc;
	}else{
		at_mqtt_client_cxt.mqtt_status = ATBM_MQTT_CONNECTED;
		MQTTStartTask(&at_mqtt_client_cxt.at_mqtt_client);
	}

	return rc;
}


FLASH_FUNC static void  mqtt_at_process_main(void *param)
{
	int ret;
	
	ret = mqtt_connect();
	if(ret != 0)
	{
		wifi_printk(WIFI_ATCMD,"mqtt_connect error\n");
		UART_Send_status(1);
	}
	else
	{
		wifi_printk(WIFI_ATCMD,"mqtt_connect ok\n");
		UART_Send_status(0);
	}
}

FLASH_FUNC static void mqtt_at_proc_thread(void)
{
	if((at_mqtt_client_cxt.mqtt_status ==  ATBM_MQTT_CONNECTED )||(at_mqtt_client_cxt.mqtt_status ==  ATBM_MQTT_DISCONNECTING))
	{
		iot_printf("mqtt_at_proc_thread  STATUS:%d\n",at_mqtt_client_cxt.mqtt_status);
		UART_Send_status(1);
		return;
	}else
	{
		iot_printf("mqtt_at_main++ %d\n",CONFIG_MQTT_APP_STK_SIZE);
		sys_thread_new("mqtt_at_proc", mqtt_at_process_main, NULL,CONFIG_MQTT_APP_STK_SIZE,CONFIG_TCPAPP_THREAD_PRIORITY);
	}
}


FLASH_FUNC static void mqtt_publish_send(char *topic, char *pmsg,unsigned char u8qos)
{
	int rc = 0;
	MQTTMessage topic_msg;

	iot_printf("mqtt_publish_send:%s,%s\n",topic, pmsg);

	if(at_mqtt_client_cxt.at_mqtt_client.isconnected == 0)
	{
		UART_TSPT_SendStr("MQTT is not established!\r\n");
		return;
	}else
	{
		/* Initialize topic information */
		memset(&topic_msg, 0x0, sizeof(MQTTMessage));
		//strcpy(msg_pub, "message: hello! start!");

		topic_msg.qos = u8qos;
		topic_msg.retained = 0;
		topic_msg.payload = (void *)pmsg;
		topic_msg.payloadlen = strlen(pmsg);

		rc = MQTTPublish(&at_mqtt_client_cxt.at_mqtt_client, topic, &topic_msg);
	}

	if(rc  < 0 )
	{
		iot_printf("error occur when publish:%d,%d\n");
		at_mqtt_client_cxt.send_callback(rc);

	}
	else
	{	
		at_mqtt_client_cxt.send_callback(0);	
	}			
}


/*
Format:
AT+MQTT_CLIENT_INFO  CLIENT_ID=abcdxxxx, USER_NAME=abcdxxx, PWD=12345678xx
sample:
AT+MQTT_CLIENT_INFO  CLIENT_ID=abcdxxxx	
AT+MQTT_CLIENT_INFO  CLIENT_ID=abcdxxxx, USER_NAME=abcdxxx, PWD=12345678xx
*/
FLASH_FUNC void  AT_MqttClientInfo(char* pLine)
{	
	char * str;

	memset(&at_mqtt_client_cxt.mqtt_client_info, 0, sizeof(MQTT_CLIENT_INFO));

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("CLIENT_ID",pLine,strlen("CLIENT_ID")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		wifi_printk(WIFI_ATCMD,"CLIENT_ID is %s\n",str);			
		memcpy(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.client_id, str, strlen(str));
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("USER_NAME",pLine,strlen("USER_NAME")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		wifi_printk(WIFI_ATCMD,"USER_NAME %s\n",str);	
		memcpy(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.user_name, str, strlen(str));
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PWD",pLine,strlen("PWD")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		wifi_printk(WIFI_ATCMD,"PWD %s\n",str);	
		memcpy(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_user.password, str, strlen(str));
	}
	
	
	at_mqtt_client_cxt.mqtt_client_info.mqtt_sever_id = ATBM_MQTT_TEST;
	UART_Send_status(0);
}


/*
Format:
AT+MQTT_CLIENT_INFO_ALI  PRODUCT_KEY=product_keyxx, DEVICE_NAME=device_namexx, DEVICE_SECRET=device_secretxx
sample:
AT+MQTT_CLIENT_INFO_ALI  PRODUCT_KEY=a16INy8YJxw, DEVICE_NAME=atbm6421_test0_1, DEVICE_SECRET=RWhL1AUgXe18QyN07EdcmGIgcUaIfAqE
*/
FLASH_FUNC void  AT_MqttClientInfoAli(char* pLine)
{
	char * str;

	memset(&at_mqtt_client_cxt, 0x0, sizeof(at_mqtt_client_cxt));

	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("PRODUCT_KEY",pLine,strlen("PRODUCT_KEY")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		wifi_printk(WIFI_ATCMD,"PRODUCT_KEY %s\n",str);			
		memcpy(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_aliyun_user.product_key, str, strlen(str));
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("DEVICE_NAME",pLine,strlen("DEVICE_NAME")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		wifi_printk(WIFI_ATCMD,"DEVICE_NAME %s\n",str);			
		memcpy(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_aliyun_user.device_name, str, strlen(str));
	}
	pLine = CmdLine_SkipSpace(pLine);
	if (!memcmp("DEVICE_SECRET",pLine,strlen("DEVICE_SECRET")))
	{
		str = CmdLine_GetToken(&pLine);
		str = CmdLine_GetToken(&pLine);
		wifi_printk(WIFI_ATCMD,"PWD %s\n",str); 		
		memcpy(at_mqtt_client_cxt.mqtt_client_info.u.mqtt_aliyun_user.device_secret, str, strlen(str));
	}
	
	at_mqtt_client_cxt.mqtt_client_info.mqtt_sever_id = ATBM_MQTT_ALIYUN;
	UART_Send_status(0);
}


/*
* AT+MQTT_CONNECT=  <type>,<remote host>,<remote port>
* Description: 
* Connect with MQTT sever with TLS or without TLS.
* Input: 	AT command line string, will parsing the follwoing field.   
* Parameters��
*       <type>   : connect type "TCP", "TLS"
*       <host>   : mqtt host name or IP address
*       <remote port> mqtt port
*Response:OK
*      	   ERROR
*       	   ALREADY CONNECTED
Sample:
1, MQTT test no TLS
AT+MQTT_CONNECT=TCP,test.mosquitto.org,1883
2, MQTT test with TLS
AT+MQTT_CONNECT=TLS,192.168.100.101,8883
*/
FLASH_FUNC void AT_MqttConnect(char* pLine)
{
	char *LinkType;
	char *HostName;
	u8_t len;
	ATBM_MQTT_LINK_TYPE linkType = ATBM_MQTT_INVALID;
	char ipTemp[128];
	u32_t re_port;
	u32_t ip = 0;  
	int ret;

	if(!atbm_wifi_is_connect_ok())
	{
		iot_printf("wifi is not connect\n");
		UART_Send_status(-1);
		return;
	}

	if(!atbm_wifi_is_get_ipaddr_ok()){
		iot_printf("ipaddr is not get\n");
		UART_Send_status(-1);
		return;		
	}

	LinkType  = CmdLine_GetToken(&pLine);         //获取连接类型
	HostName = CmdLine_GetToken(&pLine);         //获取IP地址
	CmdLine_GetInteger(&pLine,&re_port);         //获取远端端口�?
	len = strlen(HostName);
	if(len > (sizeof(ipTemp)-1))
	{
		len= (sizeof(ipTemp)-1);
	}
	memcpy(ipTemp,HostName,len);
	ipTemp[len] = 0;

	if(memcmp("TCP_TLS",LinkType,strlen("TCP_TLS")) == 0)
	{
		linkType = ATBM_MQTT_TLS_DIRECT;
	}
	else if(memcmp("TCP",LinkType,strlen("TCP")) ==0)
	{
		linkType = ATBM_MQTT_DIRECT;
	}	 
	else if(memcmp("TLS",LinkType,strlen("TLS")) == 0)
	{
		linkType = ATBM_MQTT_TLS_GUIDER;
	}
	else
	{
		//UART_TSPT_SendStr("+ERR already connected\r\n");;
		UART_Send_status(HAL_ERR_NOT_PRESENT);
		return;
	}

	if(at_mqtt_client_cxt.mqtt_status == ATBM_MQTT_CONNECTED)
	{
		//UART_TSPT_SendStr("+ERR already connected\r\n");
		UART_Send_status(1);
		return;
	}
	memcpy(at_mqtt_client_cxt.mqtt_client_info.host, ipTemp, strlen(ipTemp));
	at_mqtt_client_cxt.mqtt_client_info.host[strlen(ipTemp)] = '\0';
	ip = inet_addr(ipTemp);
	iot_printf("ip = %x  str:%s\n",ip, ipTemp);	
	at_mqtt_client_cxt.mqtt_client_info.linkType = linkType;
	at_mqtt_client_cxt.send_callback = mqtt_send_callback;

	//may be different, actually for ALIYun  when TLS auth used, 
	//the port and host name of MQTT server  is not set here.
	switch(linkType)
	{
	case ATBM_MQTT_DIRECT:
	case ATBM_MQTT_TLS_DIRECT:
	case ATBM_MQTT_TLS_GUIDER:
		at_mqtt_client_cxt.mqtt_client_info.port = re_port;		
		mqtt_at_proc_thread();
		break;

	default:
		break;
	}
}


/*
sample:
AT+MQTT_PUBLISH=  /a16INy8YJxw/atbm6421_test0_1/data,0, 12
hello world!
*/
FLASH_FUNC void  AT_MqttPublish(char* pLine)
{
	u8_t u8Qos = 0;
	u32_t u32Tmp = 0;	
	char *pTopic;
	u16_t u16msg_len = 0;
	char *pMsg;

	if(at_mqtt_client_cxt.mqtt_status != ATBM_MQTT_CONNECTED)
	{
		UART_TSPT_SendStr("MQTT is not connected!\r\n");
		return;
	}

	if(at_mqtt_client_cxt.at_mqtt_client.isconnected == 0)
	{
		UART_TSPT_SendStr("MQTT is not established!\r\n");
		return;
	}
	pLine = CmdLine_SkipSpace(pLine);	
	pTopic = CmdLine_GetToken(&pLine);	 

	pLine = CmdLine_SkipSpace(pLine);
	CmdLine_GetInteger(&pLine, &u32Tmp);	
	u8Qos = (u8_t)u32Tmp;		

	pLine = CmdLine_SkipSpace(pLine);
	CmdLine_GetInteger(&pLine, &u32Tmp);
	u16msg_len = (u16_t)u32Tmp;	

	if(u8Qos > 2)
	{
		UART_TSPT_SendStr("qos error\r\n");
		return;
	}		
	wifi_printk(WIFI_ATCMD,"Topic: %s\n",pTopic); 
	
	Uart_TSPT_buffer_len = 0;
	memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
	Console_SetPolling(1);
	UART_TSPT_SendStr("> ");
	Console_SetPolling(0);
	while(UART_TSPT_NetData_GetLine() == NULL)
	{
		mdelay(20);
	}
	if(strlen(UART_TSPT_RxStr) > u16msg_len)
	{
		UART_TSPT_RxStr[u16msg_len]='\0';  //force msg length as input.
	}
	else
	{

	}
	pMsg = UART_TSPT_RxStr;
	wifi_printk(WIFI_ATCMD,"msg: %s\n",pMsg); 
	mqtt_publish_send(pTopic, pMsg, u8Qos);

}

/*
Sample:
1,Aliyun sample:
AT+MQTT_SUBSCRIBE=/a16INy8YJxw/atbm6421_test0_1/data, 0

2, Mqtt test sample:
AT+MQTT_SUBSCRIBE=   a16INy8YJxw/atbm6421_test0_1/data, 0
*/
FLASH_FUNC void  AT_MqttSubscribe(char* pLine)
{
	int rc = 0;
	u8_t u8Qos = 0;
	u32_t u32Qos = 0;
	char *pTopic;

	if(at_mqtt_client_cxt.mqtt_status != ATBM_MQTT_CONNECTED)
	{
		UART_TSPT_SendStr("MQTT is not connected!\r\n");
		return;
	}
	if(at_mqtt_client_cxt.at_mqtt_client.isconnected == 0)
	{
		UART_TSPT_SendStr("MQTT is not established!\r\n");
		return;
	}

	pTopic = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &u32Qos);
	u8Qos = (u8_t)u32Qos;	

	rc = MQTTSubscribe(&at_mqtt_client_cxt.at_mqtt_client, pTopic, u8Qos, mqtt_message_arrive);

	if (rc < 0) {
		iot_printf("IOT_MQTT_Subscribe() failed, rc = %d", rc);
		rc = -1;
		UART_Send_status(rc);
	}else{
		UART_Send_status(0);	
	}
}


/*
Sample:
1,Aliyun sample:
AT+MQTT_UNSUBSCRIBE=/a16INy8YJxw/atbm6421_test0_1/data

2, Mqtt test sample:
AT+MQTT_UNSUBSCRIBE= a16INy8YJxw/atbm6421_test0_1/data
*/
FLASH_FUNC void  AT_MqttUnSubscribe(char* pLine)
{
	char *pTopic;
	int ret = 0;

	if(at_mqtt_client_cxt.mqtt_status != ATBM_MQTT_CONNECTED)
	{
		UART_TSPT_SendStr("MQTT is not connected!\r\n");
		return;
	}
	if(at_mqtt_client_cxt.at_mqtt_client.isconnected == 0)
	{
		UART_TSPT_SendStr("MQTT is not established!\r\n");
		return;
	}

	pTopic = CmdLine_GetToken(&pLine);
	if(pTopic!= NULL)
	{
		ret = MQTTUnsubscribe(&at_mqtt_client_cxt.at_mqtt_client, pTopic);
		if(ret <0)
		{
			UART_Send_status(-1);
		}else
		{
			UART_Send_status(0);
		}		
	}else
	{
		ret = -1;
		UART_Send_status(ret);
	}
	wifi_printk(WIFI_ATCMD,"AT_MqttUnSubscribe ret: %d topic:%s\n",ret, pTopic);
}


/*
There is parameters for this command.
AT+MQTT_CLOSE
*/
FLASH_FUNC void  AT_MqttClose(char* pLine)
{
	int ret;
	
	ret = mqtt_at_close();
	UART_Send_status(ret);
}

/*
There is parameters for this command.
AT+MQTT_STATUS
*/
FLASH_FUNC void  AT_MqttStatus(char* pLine)
{

	UN_USED_PARAMS(*pLine);
	if(at_mqtt_client_cxt.mqtt_status == ATBM_MQTT_CONNECTED)
	{
		UART_TSPT_SendStr("+MQTT_CONNECTED\r\n");
	}
	else if(at_mqtt_client_cxt.mqtt_status == ATBM_MQTT_DISCONNECTED)
	{
		UART_TSPT_SendStr("+MQTT_DISCONNECTED\r\n");
	}
	else if(at_mqtt_client_cxt.mqtt_status == ATBM_MQTT_DISCONNECTING)
	{
		UART_TSPT_SendStr("+MQTT_DISCONNECTING\r\n");
	}else if(at_mqtt_client_cxt.mqtt_status == ATBM_MQTT_STATUS_UNINIT)
	{
		UART_TSPT_SendStr("+MQTT_STATUS_UNINIT\r\n");
	}else
	{
		UART_TSPT_SendStr("+MQTT_STATUS_UNKNOWN\r\n");
	}

}

struct cli_cmd_struct ATCommands_mqtt[] =
{

	{.cmd ="AT+MQTT_CLIENT_INFO",	   .fn = AT_MqttClientInfo,		.next = (void*)0},	
	{.cmd ="AT+MQTT_CLIENT_INFO_ALI",  .fn = AT_MqttClientInfoAli,  .next = (void*)0},	
	{.cmd ="AT+MQTT_CONNECT",		   .fn = AT_MqttConnect,	    .next = (void*)0},	
	{.cmd ="AT+MQTT_PUBLISH",		   .fn = AT_MqttPublish,		.next = (void*)0},
	{.cmd ="AT+MQTT_SUBSCRIBE",		   .fn = AT_MqttSubscribe,		.next = (void*)0},
	{.cmd ="AT+MQTT_UNSUBSCRIBE",	   .fn = AT_MqttUnSubscribe,	.next = (void*)0},
	{.cmd ="AT+MQTT_CLOSE",		   	   .fn = AT_MqttClose,			.next = (void*)0},
	{.cmd ="AT+MQTT_STATUS",		   .fn = AT_MqttStatus,		    .next = (void*)0},

};

FLASH_FUNC void ATCmd_init_mqtt(void)
{
	cli_add_cmds(ATCommands_mqtt,sizeof(ATCommands_mqtt)/sizeof(ATCommands_mqtt[0]));
}
#endif  //CONFIG_ALI_YUN

