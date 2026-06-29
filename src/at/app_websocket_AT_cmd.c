
#ifdef CONFIG_WEBSOCKET
#include "hal.h"
#include "app_AT_cmd.h"
#include "websocket.h"
#include "uart/uart.h"


FLASH_RDATA const char websocket_srv_crt[] =
"-----BEGIN CERTIFICATE-----\r\n"
"MIIDNzCCAh+gAwIBAgIBAjANBgkqhkiG9w0BAQUFADA7MQswCQYDVQQGEwJOTDER\r\n"
"MA8GA1UEChMIUG9sYXJTU0wxGTAXBgNVBAMTEFBvbGFyU1NMIFRlc3QgQ0EwHhcN\r\n"
"MTEwMjEyMTQ0NDA2WhcNMjEwMjEyMTQ0NDA2WjA0MQswCQYDVQQGEwJOTDERMA8G\r\n"
"A1UEChMIUG9sYXJTU0wxEjAQBgNVBAMTCWxvY2FsaG9zdDCCASIwDQYJKoZIhvcN\r\n"
"AQEBBQADggEPADCCAQoCggEBAMFNo93nzR3RBNdJcriZrA545Do8Ss86ExbQWuTN\r\n"
"owCIp+4ea5anUrSQ7y1yej4kmvy2NKwk9XfgJmSMnLAofaHa6ozmyRyWvP7BBFKz\r\n"
"NtSj+uGxdtiQwWG0ZlI2oiZTqqt0Xgd9GYLbKtgfoNkNHC1JZvdbJXNG6AuKT2kM\r\n"
"tQCQ4dqCEGZ9rlQri2V5kaHiYcPNQEkI7mgM8YuG0ka/0LiqEQMef1aoGh5EGA8P\r\n"
"hYvai0Re4hjGYi/HZo36Xdh98yeJKQHFkA4/J/EwyEoO79bex8cna8cFPXrEAjya\r\n"
"HT4P6DSYW8tzS1KW2BGiLICIaTla0w+w3lkvEcf36hIBMJcCAwEAAaNNMEswCQYD\r\n"
"VR0TBAIwADAdBgNVHQ4EFgQUpQXoZLjc32APUBJNYKhkr02LQ5MwHwYDVR0jBBgw\r\n"
"FoAUtFrkpbPe0lL2udWmlQ/rPrzH/f8wDQYJKoZIhvcNAQEFBQADggEBAJxnXClY\r\n"
"oHkbp70cqBrsGXLybA74czbO5RdLEgFs7rHVS9r+c293luS/KdliLScZqAzYVylw\r\n"
"UfRWvKMoWhHYKp3dEIS4xTXk6/5zXxhv9Rw8SGc8qn6vITHk1S1mPevtekgasY5Y\r\n"
"iWQuM3h4YVlRH3HHEMAD1TnAexfXHHDFQGe+Bd1iAbz1/sH9H8l4StwX6egvTK3M\r\n"
"wXRwkKkvjKaEDA9ATbZx0mI8LGsxSuCqe9r9dyjmttd47J1p1Rulz3CLzaRcVIuS\r\n"
"RRQfaD8neM9c1S/iJ/amTVqJxA1KOdOS5780WhPfSArA+g4qAmSjelc3p4wWpha8\r\n"
"zhuYwjVuX6JHG0c=\r\n"
"-----END CERTIFICATE-----\r\n";

FLASH_RDATA const char websocket_srv_key[] =
"-----BEGIN RSA PRIVATE KEY-----\r\n"
"MIIEpAIBAAKCAQEAwU2j3efNHdEE10lyuJmsDnjkOjxKzzoTFtBa5M2jAIin7h5r\r\n"
"lqdStJDvLXJ6PiSa/LY0rCT1d+AmZIycsCh9odrqjObJHJa8/sEEUrM21KP64bF2\r\n"
"2JDBYbRmUjaiJlOqq3ReB30Zgtsq2B+g2Q0cLUlm91slc0boC4pPaQy1AJDh2oIQ\r\n"
"Zn2uVCuLZXmRoeJhw81ASQjuaAzxi4bSRr/QuKoRAx5/VqgaHkQYDw+Fi9qLRF7i\r\n"
"GMZiL8dmjfpd2H3zJ4kpAcWQDj8n8TDISg7v1t7HxydrxwU9esQCPJodPg/oNJhb\r\n"
"y3NLUpbYEaIsgIhpOVrTD7DeWS8Rx/fqEgEwlwIDAQABAoIBAQCXR0S8EIHFGORZ\r\n"
"++AtOg6eENxD+xVs0f1IeGz57Tjo3QnXX7VBZNdj+p1ECvhCE/G7XnkgU5hLZX+G\r\n"
"Z0jkz/tqJOI0vRSdLBbipHnWouyBQ4e/A1yIJdlBtqXxJ1KE/ituHRbNc4j4kL8Z\r\n"
"/r6pvwnTI0PSx2Eqs048YdS92LT6qAv4flbNDxMn2uY7s4ycS4Q8w1JXnCeaAnYm\r\n"
"WYI5wxO+bvRELR2Mcz5DmVnL8jRyml6l6582bSv5oufReFIbyPZbQWlXgYnpu6He\r\n"
"GTc7E1zKYQGG/9+DQUl/1vQuCPqQwny0tQoX2w5tdYpdMdVm+zkLtbajzdTviJJa\r\n"
"TWzL6lt5AoGBAN86+SVeJDcmQJcv4Eq6UhtRr4QGMiQMz0Sod6ettYxYzMgxtw28\r\n"
"CIrgpozCc+UaZJLo7UxvC6an85r1b2nKPCLQFaggJ0H4Q0J/sZOhBIXaoBzWxveK\r\n"
"nupceKdVxGsFi8CDy86DBfiyFivfBj+47BbaQzPBj7C4rK7UlLjab2rDAoGBAN2u\r\n"
"AM2gchoFiu4v1HFL8D7lweEpi6ZnMJjnEu/dEgGQJFjwdpLnPbsj4c75odQ4Gz8g\r\n"
"sw9lao9VVzbusoRE/JGI4aTdO0pATXyG7eG1Qu+5Yc1YGXcCrliA2xM9xx+d7f+s\r\n"
"mPzN+WIEg5GJDYZDjAzHG5BNvi/FfM1C9dOtjv2dAoGAF0t5KmwbjWHBhcVqO4Ic\r\n"
"BVvN3BIlc1ue2YRXEDlxY5b0r8N4XceMgKmW18OHApZxfl8uPDauWZLXOgl4uepv\r\n"
"whZC3EuWrSyyICNhLY21Ah7hbIEBPF3L3ZsOwC+UErL+dXWLdB56Jgy3gZaBeW7b\r\n"
"vDrEnocJbqCm7IukhXHOBK8CgYEAwqdHB0hqyNSzIOGY7v9abzB6pUdA3BZiQvEs\r\n"
"3LjHVd4HPJ2x0N8CgrBIWOE0q8+0hSMmeE96WW/7jD3fPWwCR5zlXknxBQsfv0gP\r\n"
"3BC5PR0Qdypz+d+9zfMf625kyit4T/hzwhDveZUzHnk1Cf+IG7Q+TOEnLnWAWBED\r\n"
"ISOWmrUCgYAFEmRxgwAc/u+D6t0syCwAYh6POtscq9Y0i9GyWk89NzgC4NdwwbBH\r\n"
"4AgahOxIxXx2gxJnq3yfkJfIjwf0s2DyP0kY2y6Ua1OeomPeY9mrIS4tCuDQ6LrE\r\n"
"TB6l9VGoxJL4fyHnZb8L5gGvnB1bbD8cL6YPaDiOhcRseC9vBiEuVg==\r\n"
"-----END RSA PRIVATE KEY-----\r\n";


const size_t websocket_srv_crt_len = sizeof(websocket_srv_crt);
const size_t websocket_srv_key_len = sizeof(websocket_srv_key);


PASRAM_DATA static websocket_t websocket_data; 
PASRAM_DATA static websocket_client_t websocket_client;
PASRAM_DATA static websocket_server_t websocket_server;
PASRAM_DATA static int websocket_start = 0;

extern char UART_TSPT_RxStr[TSPT_RX_BUF_SIZE];
extern u32_t Uart_TSPT_buffer_len;

extern void Command_SetPolling(int Polling);
extern void Console_SetPolling(int Polling);
extern int Command_ClearRxFifo();
extern int UART_TSPT_NetData_GetLine_Ex(u8 *Uart_TSPT_RxStr, int TSPT_RxSize, int timeout);


FLASH_FUNC static int websocket_parse_url(char *url, int *tls, char *host, char *port, char *path)
{
    char *p1, *p2;
    char *str = malloc(256);

	if(str == NULL){
		return -1;
	}
    memset(str, 0, 256);

    if(strncmp(url, "ws://", 5)==0) {
        p1=&url[5];
        *tls = 0;
    } else if(strncmp(url, "wss://", 6)==0) {
        p1=&url[6];
        *tls = 1;
    } else {
        p1 = &url[0];
        *tls = 0;
    }

    if((p2=strstr(p1, "/")) == NULL)
    {
        sprintf(str, "%s", p1);
        sprintf(path, "/");
    }
    else
    {
        strncpy(str, p1, p2-p1);
        snprintf(path, 128, "%s", p2);
    }

    if((p1=strstr(str, ":")) != NULL)
    {
        *p1=0;
        snprintf(host, 128, "%s", str);
        snprintf(port, 5, "%s", p1+1);
    }
    else
    {
        snprintf(host, 128, "%s", str);

        if(*tls == 0)
            snprintf(port, 5, "80");
        else
            snprintf(port, 5, "443");
    }
	free(str);
    return 0;
}


static void at_websocket_msg_cb(void *websocket, websocket_on_msg_arg *arg)
{
	char temp[64] = {0};
	int i;
	websocket_t *data = (websocket_t *)websocket;

	Console_SetPolling(1);
	Command_SetPolling(1);	
	if(data->state == WEBSOCKET_RUN_CLIENT){
		if(WEBSOCKET_CHECK_TEXT_FRAME(arg->opcode)){
			sprintf(temp, "CLIENT RECV len(%d):", arg->msg_length);
			UART_TSPT_SendStr(temp);
			UART_TSPT_Sendbuff((char *)arg->msg, (int)arg->msg_length);
			UART_TSPT_SendStr("\n");
		}else if(WEBSOCKET_CHECK_CTRL_CLOSE(arg->opcode)){
			UART_TSPT_SendStr("SEVER DISCONNECT\n");
			websocket_start = 0;
		}
	}else if(data->state == WEBSOCKET_RUN_SERVER){
		for(i=0; i<WEBSOCKET_MAX_CLIENT; i++){
			if(data == websocket_server_client_info(i)){
				break;
			}
		}
		if(i >= WEBSOCKET_MAX_CLIENT){
			printf("CLIENT ERROR\n");
			return;
		}
		if(WEBSOCKET_CHECK_TEXT_FRAME(arg->opcode)){
			sprintf(temp, "SERVER RECV(LINKID:%d) len(%d):", i, arg->msg_length);
			UART_TSPT_SendStr(temp);
			UART_TSPT_Sendbuff((char *)arg->msg, (int)arg->msg_length);
			UART_TSPT_SendStr("\n");
		}else if(WEBSOCKET_CHECK_CTRL_CLOSE(arg->opcode)){
			sprintf(temp, "CLIENT(LINKID:%d) DISCONNECT\n", i);
			UART_TSPT_SendStr(temp);
		}
	}
	Console_SetPolling(0);
	Command_SetPolling(0);

}

static void at_websocket_connect_cb(void *websocket)
{
	char temp[64] = {0};
	int i;
	websocket_t *data = (websocket_t *)websocket;

	Console_SetPolling(1);
	Command_SetPolling(1);

	if(data->state == WEBSOCKET_RUN_CLIENT){
		UART_TSPT_SendStr("CONNECT TO SERVER\n");
	}else if(data->state == WEBSOCKET_RUN_SERVER){
		for(i=0; i<WEBSOCKET_MAX_CLIENT; i++){
			if(data == websocket_server_client_info(i)){
				break;
			}
		}
		if(i >= WEBSOCKET_MAX_CLIENT){
			printf("CLIENT ERROR\n");
			return;
		}
		sprintf(temp, "LINKID:%d CONNECTED, IP: %d.%d.%d.%d, Port: %d\r\n", 
	                   i,ip4_addr1(&(data->re_addr)),ip4_addr2(&(data->re_addr)),
	                   ip4_addr3(&(data->re_addr)),ip4_addr4(&(data->re_addr)),
	                   ntohs(data->re_port));
		UART_TSPT_SendStr(temp);
	}
	Console_SetPolling(0);
	Command_SetPolling(0);

}

static void at_websocket_status_updata_cb(void *websocket)
{
	int i;
	char temp[64] = {0};
	websocket_t *data = (websocket_t *)websocket;

	Console_SetPolling(1);
	Command_SetPolling(1);
	
	for(i=0; i<WEBSOCKET_MAX_CLIENT; i++){
		if(data == websocket_server_client_info(i)){
			if(data->state == WEBSOCKET_STOP){
				sprintf(temp, "CLIENT(LINKID:%d) STOP\n", i);
				UART_TSPT_SendStr(temp);
			}else if(data->state == WEBSOCKET_ERROR){
				sprintf(temp, "CLIENT(LINKID:%d) ERROR\n", i);
				UART_TSPT_SendStr(temp);
			}				
			return;
		}
	}
	
	if(data->state == WEBSOCKET_STOP){
		UART_TSPT_SendStr("WEBSOCKET CONNECT STOP\n");
		websocket_start = 0;
	}else if(data->state == WEBSOCKET_ERROR){
		UART_TSPT_SendStr("WEBSOCKET CONNECT ERROR\n");
		websocket_start = 0;
	}
	
	Console_SetPolling(0);
	Command_SetPolling(0);
}


FLASH_FUNC void at_websocket_connect_task(void *url)
{
	BOOL    tls = 0;
    char    host[128] = {0};
    char    port[8] = {0};
    char    path[128] = {0};

	websocket_parse_url((char *)url, (int *)&tls, host, port, path);
	
	memset(&websocket_client, 0, sizeof(websocket_client_t));
	websocket_client.tls_mode = tls;
	websocket_client.host = host;
	websocket_client.port = port;
	websocket_client.path = path;
	websocket_data.msg_callback = at_websocket_msg_cb;
	websocket_data.connect_callback = at_websocket_connect_cb;
	websocket_data.status_updata_callback = at_websocket_status_updata_cb;

	if(WEBSOCKET_SUCCESS != websocket_client_create(&websocket_data, &websocket_client)){
		UART_TSPT_SendStr("CONNECT ERROR\n");
		websocket_start = 0;
	}
}

FLASH_FUNC void at_websocket_server_task(void *arg)
{
	char *LinkType;
	u32_t local_port = 0;
	char *pLine;

	pLine = (char *)arg;
	LinkType  = CmdLine_GetToken(&pLine);
	CmdLine_GetInteger(&pLine, &local_port); 

	memset(&websocket_server, 0, sizeof(websocket_server_t));
	if(memcmp("TCP", LinkType, strlen("TCP")) == 0){
		websocket_server.tls_mode = 0;
	}else if(memcmp("TLS", LinkType, strlen("TLS")) == 0){
		websocket_server.tls_mode = 1;
	}else{
		UART_Send_status(HAL_ERR_NOT_PRESENT);
		return;
	}
	websocket_server.local_port = local_port;
	if(websocket_server.tls_mode){
		printf("crt len:%d, key len:%d\n", websocket_srv_crt_len, websocket_srv_key_len);
		websocket_server.server_crt = (char *)websocket_srv_crt;
		websocket_server.server_crt_len = websocket_srv_crt_len;
		websocket_server.server_key = (char *)websocket_srv_key;
		websocket_server.server_key_len = websocket_srv_key_len;
	}
	
	websocket_data.msg_callback = at_websocket_msg_cb;
	websocket_data.connect_callback = at_websocket_connect_cb;
	websocket_data.status_updata_callback = at_websocket_status_updata_cb;
	websocket_server_create(&websocket_data, &websocket_server);
	websocket_start = 0;
}

//AT+WS_CONN=wss://192.168.100.101:8443/test
//AT+WS_CONN=ws://192.168.100.100:80/test

FLASH_FUNC void AT_websocketConnect(char* pLine)
{
	if(websocket_start){
		UART_TSPT_SendStr("websocket already start\r\n");
		return;
	}
	websocket_start = 1;
	sys_thread_new("wsCon", at_websocket_connect_task, pLine, 8*1024, CONFIG_TCPAPP_THREAD_PRIORITY);
	UART_Send_status(0);
}

//AT+WS_DISCONN
FLASH_FUNC void AT_websocketDisconnect(char* pLine)
{
	if(websocket_data.state == WEBSOCKET_RUN_CLIENT){
		websocket_client_release(&websocket_data);
		websocket_start = 0;
	}

	UART_Send_status(0);
}

//AT+WS_SEND=100
//xxxxxxxxxxxxxxxx
FLASH_FUNC void AT_websocketSend(char* pLine)
{
	u32_t sendLen = 0;
	u32_t getLen = 0;
	int ret = -1;
	websocket_frame_t tx_frame;

	if(websocket_data.state != WEBSOCKET_RUN_CLIENT){
		UART_TSPT_SendStr("websocket no connect\r\n");
		return;		
	}
	
	CmdLine_GetInteger(&pLine, &sendLen);
	
	if(sendLen > TSPT_RX_BUF_SIZE){
		UART_TSPT_SendStr("too long\r\n");
		return;
	}else if(sendLen == 0){
		UART_TSPT_SendStr("sendLen err\r\n");
		return;
	}	
	
	Uart_TSPT_buffer_len = 0;
	memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
	Command_ClearRxFifo();
	UART_TSPT_SendStr("> ");
	CMD_UART_INTR_En(1);
	getLen = UART_TSPT_NetData_GetLine_Ex((u8 *)UART_TSPT_RxStr, (int)sendLen, 5000);
	if(getLen >= sendLen){
		tx_frame.opcode = WEBSOCKET_TEXT_FRAME;
		tx_frame.msg = (u8 *)UART_TSPT_RxStr;
		ret = websocket_queue_msg(&websocket_data, &tx_frame);
	}
	if(ret == 0){
		UART_SendString("SEND OK\n");
	}else{
		UART_SendString("SEND FAIL\n");
	}
}

//AT+WS_SERVER=TCP,8080
//AT+WS_SERVER=TLS,8443
FLASH_FUNC void AT_websocketServer(char* pLine)
{	
	if(websocket_start){
		UART_TSPT_SendStr("websocket already start\r\n");
		return;
	}
	websocket_start = 1;

	sys_thread_new("wsSever", at_websocket_server_task, (void *)pLine, 2*1024, CONFIG_TCPAPP_THREAD_PRIORITY);
	UART_Send_status(0);
}

//AT+WS_SERVER_STOP
FLASH_FUNC void AT_websocketServerStop(char* pLine)
{
	if(websocket_data.state == WEBSOCKET_RUN_SERVER){
		websocket_server_release(&websocket_data);
		websocket_start = 0;
	}
	UART_Send_status(0);
}

//AT+WS_SERVER_LINKED
FLASH_FUNC void AT_websocketServerLinked(char* pLine)
{
	int i;
	char temp[64];
	websocket_t *data;
	
	if(websocket_data.state != WEBSOCKET_RUN_SERVER){
		UART_TSPT_SendStr("websocket server no open\r\n");
		return;			
	}
	Console_SetPolling(1);
	Command_SetPolling(1);

	for(i=0; i<WEBSOCKET_MAX_CLIENT; i++){
		data = websocket_server_client_info(i);
		if(data == NULL){
			continue;
		}
		if(data->state == WEBSOCKET_RUN_SERVER){
			memset(temp, 0, 64);
			sprintf(temp, "\"client ID\":%d, IP: %d.%d.%d.%d, Port: %d\r\n",
			                   i,
			                   ip4_addr1(&(data->re_addr)),
			                   ip4_addr2(&(data->re_addr)),
			                   ip4_addr3(&(data->re_addr)),
			                   ip4_addr4(&(data->re_addr)),
			                   ntohs(data->re_port));
			UART_TSPT_SendStr(temp);		
		}
	}
	Console_SetPolling(0);
	Command_SetPolling(0);

	UART_Send_status(0);
}

//AT+WS_SERVER_SEND=0,100
FLASH_FUNC void AT_websocketServerSend(char* pLine)
{
	int linkId = -1;
	u32_t sendLen = 0;
	u32_t getLen = 0;
	int ret = -1;
	websocket_t *data;
	websocket_frame_t tx_frame;
	
	if(websocket_data.state != WEBSOCKET_RUN_SERVER){
		UART_TSPT_SendStr("websocket server no open\r\n");
		return;			
	}	
	
	CmdLine_GetInteger(&pLine, (u32 *)&linkId);
	CmdLine_GetInteger(&pLine, &sendLen);

	if(linkId < 0 || linkId >= WEBSOCKET_MAX_CLIENT){
		UART_TSPT_SendStr("linkID err\r\n");
		return;
	}
	
	if(sendLen > TSPT_RX_BUF_SIZE){
		UART_TSPT_SendStr("too long\r\n");
		return;
	}else if(sendLen == 0){
		UART_TSPT_SendStr("sendLen err\r\n");
		return;
	}
	
	data = websocket_server_client_info(linkId);
	if(data == NULL){
		UART_TSPT_SendStr("linkID err\r\n");
		return;		
	}
	if(data->state != WEBSOCKET_RUN_SERVER){
		UART_TSPT_SendStr("client disconnect\r\n");
		return;		
	}

	Uart_TSPT_buffer_len = 0;
	memset(UART_TSPT_RxStr, 0, TSPT_RX_BUF_SIZE);
	Command_ClearRxFifo();
	UART_TSPT_SendStr("> ");
	CMD_UART_INTR_En(1);
	getLen = UART_TSPT_NetData_GetLine_Ex((u8 *)UART_TSPT_RxStr, (int)sendLen, 5000);
	if(getLen >= sendLen){
		tx_frame.opcode = WEBSOCKET_TEXT_FRAME;
		tx_frame.msg = (u8 *)UART_TSPT_RxStr;
		ret = websocket_queue_msg(&websocket_data, &tx_frame);
	}
	if(ret == 0){
		UART_SendString("SEND OK\n");
	}else{
		UART_SendString("SEND FAIL\n");
	}
}

struct cli_cmd_struct ATCommands_websocket[] =
{
	{.cmd ="AT+WS_CONN",		   	.fn = AT_websocketConnect,	   		.next = (void*)0},
	{.cmd ="AT+WS_DISCONN",	   		.fn = AT_websocketDisconnect,	   	.next = (void*)0},
	{.cmd ="AT+WS_SEND",	   		.fn = AT_websocketSend,	   			.next = (void*)0},
	{.cmd ="AT+WS_SERVER",	   		.fn = AT_websocketServer,	   		.next = (void*)0},
	{.cmd ="AT+WS_SERVER_STOP",	   	.fn = AT_websocketServerStop,	   	.next = (void*)0},
	{.cmd ="AT+WS_SERVER_LINKED",	.fn = AT_websocketServerLinked,	   	.next = (void*)0},
	{.cmd ="AT+WS_SERVER_SEND",		.fn = AT_websocketServerSend,	   	.next = (void*)0},
};

FLASH_FUNC void ATCmd_init_websocket(void)
{
	cli_add_cmds(ATCommands_websocket, sizeof(ATCommands_websocket)/sizeof(ATCommands_websocket[0]));
}


#endif

