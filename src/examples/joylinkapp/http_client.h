#ifndef _JOYLINK_HTTP_CLIENT_H_
#define _JOYLINK_HTTP_CLIENT_H_


/**********************************************************
OTA porting part:
ota status update.
***********************************************************/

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
}HTTP_OTA_STATUS;

/*porting function, please port this function for client ota code 
   send OTA satus to server.
*/
int sample_http_ota_update_status(HTTP_OTA_STATUS status, uint32_t download_progressX100);

extern void (*update_status_func)(HTTP_OTA_STATUS status, int download_progressX100);






/**********************************************************
OTA internal functions:
***********************************************************/
typedef struct   ota_http_client_data
{
	char 		 *response_buf;
	unsigned int response_buf_len; 
}ota_httpclient_data_t;


struct HTTP_RES_HEADER
{
    int  status_code;		//HTTP/1.1 '200' OK
    char content_type[64];	//Content-Type: application/gzip
    long content_length;	//Content-Length
};

#define HTTPCLIENT_RETRIEVE_MORE_DATA 1

int httpclient_connect(int *http_socket, char const *url);
int httpclient_send_request(int http_socket, char const *get_url, struct ota_http_client_data *client_data);
int httpclient_recv_response(int http_socket, struct ota_http_client_data *client_data);
uint32_t  http_download(int client_socket, long content_length);

int httpclient_close(int fota_httpclient);

int  ota_flash_update();

void http_ota_APP_Init(unsigned char *http_ota_url);

#endif
