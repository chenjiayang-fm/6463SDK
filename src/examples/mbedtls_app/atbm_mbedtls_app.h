/*
 * atbm_mbedtls_app.h
 *
 *  Created on: 2018-10-16
 *      Author: NANXIAOFENG
 */

#ifndef ATBM_MBEDTLS_APP_H_
#define ATBM_MBEDTLS_APP_H_

#include "lwip/sockets.h"
#include "wifi_api.h"
#include "mbedtls/config_atbm.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/certs.h"
#include "mbedtls/x509.h"
#include "mbedtls/ssl.h"
//#include "mbedtls/ssl_cookie.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/error.h"
//#include "mbedtls/debug.h"
#include "mbedtls/timing.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/ssl_cache.h"
#ifdef CONFIG_8266_AT_CMD
#define ATBM_MBEDTLS_SOCKET_BUF_MAX (4096)
#else
#define ATBM_MBEDTLS_SOCKET_BUF_MAX (2048)
#endif
//#define mbedtls_fprintf iot_printf
//#define mbedtls_printf  iot_printf

#define mbedtls_fprintf
#define mbedtls_printf(...)


typedef struct
{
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
}mbedtls_st;

typedef enum
{
    MBEDTLS_CLIENT_STATE_IDLE = 0,
    MBEDTLS_CLIENT_STATE_CONNECTED,

}MBEDTLS_CLIENT_STATE_e;

typedef struct
{
    char Host[256];
    char Port[8];
}mbedtls_svr_info_t;

typedef struct
{
    MBEDTLS_CLIENT_STATE_e state;
    mbedtls_net_context server_fd;
    mbedtls_svr_info_t svr_info;
#ifdef CONFIG_8266_AT_CMD
	u32_t linkID;
#endif
}mbedtls_cli_connect_t;

FLASH_FUNC int atbm_mbedtls_client_connect(void *pArg );
FLASH_FUNC void atbm_mbedtls_client_disconnect( mbedtls_cli_connect_t *pCli );
FLASH_FUNC int atbm_mbedtls_read(void *pArg );
FLASH_FUNC int atbm_mbedtls_write(mbedtls_cli_connect_t *pCli, unsigned char *pdata, size_t len);
FLASH_FUNC int atbm_mbedtls_select_write(mbedtls_cli_connect_t *pCli, unsigned char *pdata, size_t len);
int atbm_mbedtls_connect_thread_create(void *pArg);
void atbm_mbedtls_client_disconnect_pre(mbedtls_cli_connect_t *pCli);
void atbm_mbedtls_wait_thread_exit(void);


#endif /* ATBM_MBEDTLS_APP_H_ */
