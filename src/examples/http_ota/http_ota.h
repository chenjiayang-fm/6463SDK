/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#ifndef _JOYLINK_HTTP_CLIENT_H_
#define _JOYLINK_HTTP_CLIENT_H_


/**********************************************************
OTA porting part:
ota status update.
***********************************************************/
#define NOT_USED_PARAMS(X) (*(volatile typeof(X)*)&(X) = (X))

/*
 * OTA status definition
 */
typedef enum E_HTTP_OTA_STATUS{
		HTTP_OTA_START = 0,
		HTTP_OTA_DOWNLOADING,
		HTTP_OTA_INSTALLING,
		HTTP_OTA_SUCCEED,
		HTTP_OTA_CANCELED,
		HTTP_OTA_CONNECT_ERR,
		HTTP_OTA_DOWNLOAD_ERR,
		HTTP_OTA_CRC_ERR,
		HTTP_OTA_FLASH_ERR,
		HTTP_OTA_FAILED
}SAMPLE_HTTP_OTA_STATUS;

/*porting function, please port this function for client ota code 
   send OTA satus to server.
*/
int  sample_http_ota_update_status(enum E_HTTP_OTA_STATUS status, uint32_t download_progressX100);

extern void (*update_status_func)(SAMPLE_HTTP_OTA_STATUS status, int download_progressX100);






/**********************************************************
OTA internal functions:
***********************************************************/
#define HTTP_OTA_BUF_SIZE 1024
typedef struct   ota_http_client_data
{
	char 		 *response_buf;
	unsigned int response_buf_len; 
	unsigned int chunked; 
}ota_http_client_data_t;




struct HTTP_RES_HEADER
{
    int  status_code;		//HTTP/1.1 '200' OK
    char content_type[64];	//Content-Type: application/gzip
    long content_length;	//Content-Length
    char  transfer_encoding[16];
    int  chunked_flag;
};

#define HTTPCLIENT_RETRIEVE_MORE_DATA 1
/*internal function*/
int  sample_parse_http_header(const char *response,  struct HTTP_RES_HEADER *resp);
void sample_get_ip_addr(char *host_name, char *ip_addr);
void sample_parse_http_url(const char *url, char *host, int *port, char *file_name);
int sample_http_store_block(char * file_name,unsigned char *buf,int len);
SAMPLE_HTTP_OTA_STATUS sample_http_ota_status();



int sample_httpclient_connect(int *http_socket, char const *url);
int sample_httpclient_send_request(int http_socket, ota_http_client_data_t *client_data, int startByteIndex);
int sample_httpclient_recv_response(int http_socket, struct ota_http_client_data *client_data);
uint32_t  sample_http_download(int client_socket, struct ota_http_client_data *client_data,  char const *url);

int sample_httpclient_close(int fota_httpclient);

int  sample_ota_flash_update();

void sample_http_ota_APP_Init(char *http_url);

#endif
