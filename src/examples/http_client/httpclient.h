
#ifndef __HTTPCLIENT_H__
#define __HTTPCLIENT_H__

#include "hal.h"
#ifdef CONFIG_MBEDTLS_SUPPORT
#include "mbedtls/config_atbm.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/certs.h"
#include "mbedtls/x509.h"
#include "mbedtls/ssl.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/timing.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/ssl_cache.h"
#include "mbedtls/error.h"
#endif

#define HTTP_MAX_WATI_TIME     0x7FFFFFFF
#define HTTP_FIELD_SIZE     512
#define HTTP_AUTHB_SIZE     128
#define CONFIG_HTTPS_CLIENT_STK_SIZE	8*1024

typedef enum {
    HTTPCLIENT_GET,
    HTTPCLIENT_POST,
    HTTPCLIENT_PUT,
    HTTPCLIENT_DELETE,
    HTTPCLIENT_HEAD
} HTTPCLIENT_REQUEST_TYPE;



#ifdef CONFIG_MBEDTLS_SUPPORT
typedef struct
{
	mbedtls_net_context server_fd;
	mbedtls_entropy_context entropy;
	mbedtls_ctr_drbg_context ctr_drbg;
	mbedtls_ssl_context ssl;
	mbedtls_ssl_config conf;
	mbedtls_x509_crt tlscert;
	mbedtls_pk_context pkey;
	mbedtls_timing_delay_context timer;
#if defined(MBEDTLS_SSL_CACHE_C)
	mbedtls_ssl_cache_context cache;
#endif
} HTTP_CLIENT_SSL;
#endif


typedef struct {
    BOOL    https;
    char    host[256];
    char    port[8];
    char    path[HTTP_FIELD_SIZE];
} HTTP_CLIENT_URL;


typedef struct
{
	int fd;
    HTTP_CLIENT_URL    url;			/**< https url. */
#ifdef CONFIG_MBEDTLS_SUPPORT
	char *ca_crt;
	size_t ca_crt_len;
    HTTP_CLIENT_SSL    tls;			/**< https strcut. */
#endif
	int  status_code;
	size_t post_len;            	/**< Post data length. */
	size_t content_length; 
	size_t chunked; 	
	char *header;					/**< Request custom header. */
    char *auth_user;                /**< Username for basic authentication. */
    char *auth_password;            /**< Password for basic authentication. */	
    char *post_content_type;     	/**< Content type of the post data. */
} HTTP_CLIENT_INFO;


int atbm_httpclient_write(HTTP_CLIENT_INFO *httpc, char *buffer, int len);
int atbm_httpclient_read(HTTP_CLIENT_INFO *httpc, char *buffer, int len, unsigned int timeout_ms);
int atbm_httpclient_get_chunk_size(HTTP_CLIENT_INFO *httpc);
int atbm_httpclient_send_request(HTTP_CLIENT_INFO *httpc, int method);
int atbm_httpclient_recv_response(HTTP_CLIENT_INFO *httpc, unsigned int timeout_ms);
int atbm_httpclient_open(HTTP_CLIENT_INFO *httpc, char *url);
int atbm_httpclient_close(HTTP_CLIENT_INFO *httpc);

#endif

