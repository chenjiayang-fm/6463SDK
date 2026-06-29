
#ifdef CONFIG_HTTP_CLIENT

#include "hal.h"
#include "app_AT_cmd.h"
#include "httpclient.h"
#include "uart/uart.h"

#define AT_HTTP_MAX_CONN		5
#define AT_HTTP_UART_SIZE		1024

HTTP_CLIENT_INFO *at_httpc[AT_HTTP_MAX_CONN] = {NULL};

extern void Command_SetPolling(int Polling);
extern int Command_ReadRxFifo(char *pChar);
extern void UART_DIRECT_Sendbuff(char *buf, int num);
extern void Console_SetPolling(int Polling);

static int http_at_close(int linkId)
{
	char temp[64] = {0};
	
	if(linkId<0 || linkId>=AT_HTTP_MAX_CONN){
		return -1;
	}
	
	if(at_httpc[linkId] == NULL){
		return -1;		
	}
	
	sprintf(temp, "http server closed the linkId(%d)\r\n", linkId);
	Command_SetPolling(1);
	UART_TSPT_SendStr(temp);
	Command_SetPolling(0);

	atbm_httpclient_close(at_httpc[linkId]);

	if(at_httpc[linkId]->header){
		free(at_httpc[linkId]->header);
		at_httpc[linkId]->header = NULL;
	}
	if(at_httpc[linkId]->post_content_type){
		free(at_httpc[linkId]->post_content_type);
		at_httpc[linkId]->post_content_type = NULL;
	}
	free(at_httpc[linkId]);
	at_httpc[linkId] = NULL;

	return 0;
}


//AT+HTTPOPEN=0,"https://www.baidu.com"
//AT+HTTPOPEN=0,"http://192.168.100.101/test/"
FLASH_FUNC void AT_HttpOpen(char* pLine)
{
	u32 linkId;
	char *url = NULL;
	int ret;

	CmdLine_GetInteger(&pLine, &linkId);        
	url = CmdLine_GetToken_String(&pLine); 

	if((linkId>=AT_HTTP_MAX_CONN) || (url==NULL)){
		UART_Send_status(HAL_ERR_INVALID_ENTRY);
		return;
	}
	wifi_printk(WIFI_ATCMD, "linkId:%d, url:%s\n", linkId, url);

	if(at_httpc[linkId] != NULL){
		wifi_printk(WIFI_ATCMD, "linkId is opened\n");
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;		
	}

	at_httpc[linkId] = malloc(sizeof(HTTP_CLIENT_INFO));
	if(at_httpc[linkId] == NULL){
		UART_Send_status(HAL_ERR_NO_MEMORY);
		return;
	}
	memset(at_httpc[linkId], 0, sizeof(HTTP_CLIENT_INFO));
	ret = atbm_httpclient_open(at_httpc[linkId], url);
	if(ret < 0){
		UART_Send_status(HAL_ERR_INVALID_OPERATION);
		free(at_httpc[linkId]);
		at_httpc[linkId] = NULL;
		return;
	}
	UART_Send_status(0);
	wifi_printk(WIFI_ATCMD,"http connect ok\n");	
}

//AT+HTTPCONF=0,"Content-Type","multipart/form-data; boundary=----TestBoundarypcF2tYQ9k7FT33bE"
FLASH_FUNC void AT_HttpConf(char* pLine)
{
	u32 linkId;
	char *key, *value;
	int len;
	
	CmdLine_GetInteger(&pLine, &linkId); 
	key = CmdLine_GetToken_String(&pLine); 
	value = CmdLine_GetToken_String(&pLine);
	
	if((linkId>=AT_HTTP_MAX_CONN) || (key==NULL) || (value==NULL)){
		UART_Send_status(HAL_ERR_INVALID_ENTRY);
		return;
	}
	wifi_printk(WIFI_ATCMD, "linkId:%d, key:%s, value:%s\n", linkId, key, value);
	if(at_httpc[linkId] == NULL){
		wifi_printk(WIFI_ATCMD, "linkId is not opened\n");
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;		
	}

	if(0 == strcmp(key, "Content-Type")){
		if (at_httpc[linkId]->post_content_type != NULL)
		{
			free(at_httpc[linkId]->post_content_type);
			at_httpc[linkId]->post_content_type = NULL;
		}
		at_httpc[linkId]->post_content_type = malloc(strlen(value)+1);
		if(at_httpc[linkId]->post_content_type == NULL){
			UART_Send_status(HAL_ERR_NO_MEMORY);
			return;
		}
		memset(at_httpc[linkId]->post_content_type, 0, strlen(value)+1);
		strcpy(at_httpc[linkId]->post_content_type, value);
	}else{		
		if (at_httpc[linkId]->header != NULL)
		{
			char *header_old = at_httpc[linkId]->header;
			int len_old = strlen(at_httpc[linkId]->header);
			
			len = strlen(key)+strlen(": ")+strlen(value)+strlen("\r\n");
			
			at_httpc[linkId]->header = malloc(len + len_old + 1);
			if(at_httpc[linkId]->header == NULL){
				free(header_old);
				UART_Send_status(HAL_ERR_NO_MEMORY);
				return;		
			}
			memset(at_httpc[linkId]->header, 0, len);
			strcpy(at_httpc[linkId]->header, header_old);
			strcat(at_httpc[linkId]->header, key);
			strcat(at_httpc[linkId]->header, ": ");
			strcat(at_httpc[linkId]->header, value);
			strcat(at_httpc[linkId]->header, "\r\n");
			
			free(header_old);
		}else
		{
			len = strlen(key)+strlen(": ")+strlen(value)+strlen("\r\n")+1;
			at_httpc[linkId]->header = malloc(len);
			if(at_httpc[linkId]->header == NULL){
				UART_Send_status(HAL_ERR_NO_MEMORY);
				return;		
			}
			memset(at_httpc[linkId]->header, 0, len);
			strcpy(at_httpc[linkId]->header, key);
			strcat(at_httpc[linkId]->header, ": ");
			strcat(at_httpc[linkId]->header, value);
			strcat(at_httpc[linkId]->header, "\r\n");
		}
	}
	UART_Send_status(0);
}

//AT+HTTPREQ=linkId,method,dataLen,timeOut
//AT+HTTPREQ=0,"GET",0,10
//AT+HTTPREQ=0,"POST",1000,10
//xxxxxxxxxxxxxxxxxxxxxxxxx(POST数据)
FLASH_FUNC void AT_HttpReq(char* pLine)
{
	u32 linkId, dataLen=0, timeOut=0, sendLen=0, recordTime, count;
	char *meth=NULL, *uartBuf=NULL;
	char Ch;
	int method, ret, chunked_size, len, recvLen;
	char respbuf[40] = {0};
	int wantRxLen = 0;

	Console_SetPolling(1);

	CmdLine_GetInteger(&pLine, &linkId);
	meth = CmdLine_GetToken_String(&pLine); 
	CmdLine_GetInteger(&pLine, &dataLen);
	CmdLine_GetInteger(&pLine, &timeOut);

	if((linkId>=AT_HTTP_MAX_CONN) || (meth==NULL)){
		UART_Send_status(HAL_ERR_INVALID_ENTRY);
		return;		
	}
	wifi_printk(WIFI_ATCMD, "linkId:%d, meth:%s, datalen:%d, timeOut:%d\n", 
				linkId, meth, dataLen, timeOut);

	if(at_httpc[linkId] == NULL){
		wifi_printk(WIFI_ATCMD, "linkId is not opened\n");
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;		
	}
	
	timeOut = timeOut * 1000;
	
	if(!strcmp(meth, "POST")){
		method = HTTPCLIENT_POST;
	}else if(!strcmp(meth, "GET")){
		method = HTTPCLIENT_GET;
	}else if(!strcmp(meth, "PUT")){
		method = HTTPCLIENT_PUT;
	}else if(!strcmp(meth, "DELETE")){
		method = HTTPCLIENT_DELETE;
	}else if(!strcmp(meth, "HEAD")){
		method = HTTPCLIENT_HEAD;
	}else{
		UART_Send_status(HAL_ERR_INVALID_ENTRY);
		return;		
	}
	
	if((method==HTTPCLIENT_POST) || (method==HTTPCLIENT_PUT)){
		at_httpc[linkId]->post_len = dataLen;
	}

	ret = atbm_httpclient_send_request(at_httpc[linkId], method);
	if(ret < 0){
		http_at_close(linkId);
		UART_Send_status(HAL_ERR_INVALID_OPERATION);
		return;		
	}
	
	uartBuf = malloc(AT_HTTP_UART_SIZE);
	if(uartBuf == NULL){
		UART_Send_status(HAL_ERR_NO_MEMORY);
		return; 				
	}

	if((method==HTTPCLIENT_POST) || (method==HTTPCLIENT_PUT)){
		recordTime = hal_get_os_ms_time();
		while(sendLen < dataLen){
			if ((dataLen - sendLen) <= AT_HTTP_UART_SIZE)
			{
				wantRxLen = (dataLen - sendLen);
			}else
			{
				wantRxLen = AT_HTTP_UART_SIZE;
			}
			
			count = UART_TSPT_NetData_GetLine_Ex(uartBuf, wantRxLen, 5000);
			if(count > 0){
				ret = atbm_httpclient_write(at_httpc[linkId], uartBuf, count);
				if(ret < 0){
					free(uartBuf);
					http_at_close(linkId);
					UART_Send_status(HAL_ERR_INVALID_OPERATION);
					return; 	
				}
			}
			sendLen += count;
			if((timeOut!=0) && (hal_get_os_ms_time()-recordTime>=timeOut)){
				free(uartBuf);
				UART_Send_status(HAL_ERR_TIMEOUT);
				return;					
			}
		}
	}
	if(timeOut == 0){
		timeOut = HTTP_MAX_WATI_TIME;
	}
	at_httpc[linkId]->status_code = 0;
	ret = atbm_httpclient_recv_response(at_httpc[linkId], timeOut);
	if(ret < 0){
		sprintf(respbuf, "+ERR=%d\n", at_httpc[linkId]->status_code);	
	}else{
		sprintf(respbuf, "+OK=%d\n", at_httpc[linkId]->status_code);	
	}
	Command_SetPolling(1);
	UART_TSPT_SendStr(respbuf);
	Command_SetPolling(0);
	recvLen = 0;
	if(at_httpc[linkId]->chunked){
		while(1){
			chunked_size = atbm_httpclient_get_chunk_size(at_httpc[linkId]);
			if(chunked_size <= 0){
				goto END;
			}
			while(chunked_size > 0){
				memset(uartBuf, 0, AT_HTTP_UART_SIZE);
				len = chunked_size>AT_HTTP_UART_SIZE? AT_HTTP_UART_SIZE:chunked_size;
				ret = atbm_httpclient_read(at_httpc[linkId], uartBuf, len, 5000);
				chunked_size -= len;
				if(ret <= 0){
					goto END;
				}
				sprintf(respbuf, "\n+HTTPRECV=%d,%d\n",linkId, ret);
				recvLen += ret;
				UART_TSPT_SendData((u8 *)respbuf, strlen(respbuf), (u8 *)uartBuf, ret, NULL, 0);
			}
		}
	}else{
		if(at_httpc[linkId]->content_length <= 0){
			goto END;
		}
		while(recvLen < at_httpc[linkId]->content_length){
			len = (at_httpc[linkId]->content_length-recvLen)>AT_HTTP_UART_SIZE? 
					AT_HTTP_UART_SIZE:(at_httpc[linkId]->content_length-recvLen);
			memset(uartBuf, 0, AT_HTTP_UART_SIZE);
			ret = atbm_httpclient_read(at_httpc[linkId], uartBuf, len, 5000);
			if(ret < 0){
				goto END;
			}
			recvLen += ret;
			sprintf(respbuf, "\n+HTTPRECV=%d,%d:", linkId,ret);
			UART_TSPT_SendData((u8 *)respbuf, strlen(respbuf), (u8 *)uartBuf, ret, NULL, 0);
		} 
	}
END:
	sprintf(respbuf, "+HTTPEND=%d,%d\n",linkId, recvLen);
	Command_SetPolling(1);
	UART_TSPT_SendStr(respbuf);
	Command_SetPolling(0);
	if(uartBuf){
		free(uartBuf);
	}
}

//AT+HTTPCLOSE=0
FLASH_FUNC void AT_HttpClose(char* pLine)
{
	u32 linkId;
	int ret;
	
	CmdLine_GetInteger(&pLine, &linkId);
	if(linkId>=AT_HTTP_MAX_CONN){
		UART_Send_status(HAL_ERR_INVALID_ENTRY);
		return;
	}	
	
	if(at_httpc[linkId] == NULL){
		wifi_printk(WIFI_ATCMD, "linkId is not opened\n");
		UART_Send_status(HAL_ERR_UNAVAILABLE);
		return;		
	}
	
	wifi_printk(WIFI_ATCMD, "linkId:%d\n", linkId);

	ret = atbm_httpclient_close(at_httpc[linkId]);

	if(at_httpc[linkId]->header){
		free(at_httpc[linkId]->header);
		at_httpc[linkId]->header = NULL;
	}
	if(at_httpc[linkId]->post_content_type){
		free(at_httpc[linkId]->post_content_type);
		at_httpc[linkId]->post_content_type = NULL;
	}
	free(at_httpc[linkId]);
	at_httpc[linkId] = NULL;

	//printf("mem size:%d, ret:%d\n", sys_mem_free_size_get(), ret);

	UART_Send_status(0);
}


struct cli_cmd_struct ATCommands_http[] =
{
	{.cmd ="AT+HTTPOPEN",	   .fn = AT_HttpOpen,		.next = (void*)0},	
	{.cmd ="AT+HTTPCONF",	   .fn = AT_HttpConf,		.next = (void*)0},	
	{.cmd ="AT+HTTPREQ",	   .fn = AT_HttpReq,		.next = (void*)0},
	{.cmd ="AT+HTTPCLOSE",	   .fn = AT_HttpClose,		.next = (void*)0},
};

FLASH_FUNC void ATCmd_init_http(void)
{
	cli_add_cmds(ATCommands_http,sizeof(ATCommands_http)/sizeof(ATCommands_http[0]));
}

#endif

