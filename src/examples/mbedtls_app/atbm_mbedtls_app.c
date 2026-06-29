#include <stdio.h>
//#include "lmac_os.h"
#include "hal.h"
#include "cli.h"
#include "netdb.h"
#include "atbm_mbedtls_app.h"
#include "atbmconn.h"
#include "app_AT_cmd.h"
#include "uart/uart.h"
#include "hi_spi.h"


extern struct atbmlink *atbmLinkId[ATBM_CONN_MAX_CNT];
#define	 ATBM_SSL_VERIFY_NONE	1
#ifdef CONFIG_8266_AT_CMD
extern u8 g_atPassthroughMode;
extern 	int cout1,cont2,coun3,coun4;
extern void at_SSLClient_recv_cb(char *pdata, unsigned short len);
#endif
static mbedtls_st session;
static mbedtls_st local_session;
static mbedtls_st client_session;
/*
thead create = 1
thead wait exit = 0
thead exit end= -1
*/
int atbm_ssl_connect_on = -1;
void *atbm_ssl_task = NULL;
#ifdef CONFIG_8266_AT_CMD
int atbm_ssl_connect_success = -1;
#endif
FLASH_RDATA const char mbedtls_test_cas_pem[] =
		"-----BEGIN CERTIFICATE-----\r\n"
		"MIIDhzCCAm+gAwIBAgIBADANBgkqhkiG9w0BAQUFADA7MQswCQYDVQQGEwJOTDER\r\n"
		"MA8GA1UEChMIUG9sYXJTU0wxGTAXBgNVBAMTEFBvbGFyU1NMIFRlc3QgQ0EwHhcN\r\n"
		"MTEwMjEyMTQ0NDAwWhcNMjEwMjEyMTQ0NDAwWjA7MQswCQYDVQQGEwJOTDERMA8G\r\n"
		"A1UEChMIUG9sYXJTU0wxGTAXBgNVBAMTEFBvbGFyU1NMIFRlc3QgQ0EwggEiMA0G\r\n"
		"CSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDA3zf8F7vglp0/ht6WMn1EpRagzSHx\r\n"
		"mdTs6st8GFgIlKXsm8WL3xoemTiZhx57wI053zhdcHgH057Zk+i5clHFzqMwUqny\r\n"
		"50BwFMtEonILwuVA+T7lpg6z+exKY8C4KQB0nFc7qKUEkHHxvYPZP9al4jwqj+8n\r\n"
		"YMPGn8u67GB9t+aEMr5P+1gmIgNb1LTV+/Xjli5wwOQuvfwu7uJBVcA0Ln0kcmnL\r\n"
		"R7EUQIN9Z/SG9jGr8XmksrUuEvmEF/Bibyc+E1ixVA0hmnM3oTDPb5Lc9un8rNsu\r\n"
		"KNF+AksjoBXyOGVkCeoMbo4bF6BxyLObyavpw/LPh5aPgAIynplYb6LVAgMBAAGj\r\n"
		"gZUwgZIwDAYDVR0TBAUwAwEB/zAdBgNVHQ4EFgQUtFrkpbPe0lL2udWmlQ/rPrzH\r\n"
		"/f8wYwYDVR0jBFwwWoAUtFrkpbPe0lL2udWmlQ/rPrzH/f+hP6Q9MDsxCzAJBgNV\r\n"
		"BAYTAk5MMREwDwYDVQQKEwhQb2xhclNTTDEZMBcGA1UEAxMQUG9sYXJTU0wgVGVz\r\n"
		"dCBDQYIBADANBgkqhkiG9w0BAQUFAAOCAQEAuP1U2ABUkIslsCfdlc2i94QHHYeJ\r\n"
		"SsR4EdgHtdciUI5I62J6Mom+Y0dT/7a+8S6MVMCZP6C5NyNyXw1GWY/YR82XTJ8H\r\n"
		"DBJiCTok5DbZ6SzaONBzdWHXwWwmi5vg1dxn7YxrM9d0IjxM27WNKs4sDQhZBQkF\r\n"
		"pjmfs2cb4oPl4Y9T9meTx/lvdkRYEug61Jfn6cA+qHpyPYdTH+UshITnmp5/Ztkf\r\n"
		"m/UTSLBNFNHesiTZeH31NcxYGdHSme9Nc/gfidRa0FLOCfWxRlFqAI47zG9jAQCZ\r\n"
		"7Z2mCGDNMhjQc+BYcdnl0lPXjdDK6V0qCg1dVewhUBcW5gZKzV7e9+DpVA==\r\n"
		"-----END CERTIFICATE-----\r\n";


const size_t mbedtls_test_cas_pem_len = sizeof(mbedtls_test_cas_pem);


#if !defined(MBEDTLS_CERTS_C)
const char mbedtls_test_srv_crt_rsa[] =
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

const char mbedtls_test_srv_key_rsa[] =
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
const size_t mbedtls_test_srv_crt_rsa_len = sizeof( mbedtls_test_srv_crt_rsa );
const size_t mbedtls_test_srv_key_rsa_len = sizeof( mbedtls_test_srv_key_rsa );
#endif //MBEDTLS_CERTS_C

static bool TlsSvrStartFlag = false;

extern void Console_SetPolling(int Polling);
extern void Command_SetPolling(int Polling);
extern void UART_TSPT_Sendbuff(char *str,int num);
extern void UART_TSPT_SendStr(const char *str);
extern  int atbmconn_set_nodalay(int fd);

FLASH_FUNC int atbm_mbedtls_client_connect(void *pArg)
{
	int ret = -1;
	uint32_t flags;
	const char *pers = "AtbmTlsCli";
	mbedtls_cli_connect_t *pCli = (mbedtls_cli_connect_t *) pArg;
#ifdef CONFIG_8266_AT_CMD
retry:
	while((atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok()) != TRUE)
	{
		if (atbm_ssl_connect_on == 0)
		{
			goto exit;
		}
		hal_sleep(10);
	}
	iot_printf(" Connecting to tcp %d, %d, %d, %d /%s/%s\n", cout1,cont2,coun3,coun4, pCli->svr_info.Host,pCli->svr_info.Port);
#endif

	/*   初始化     */
	mbedtls_net_init(&pCli->server_fd);
	mbedtls_ssl_init(&session.ssl);
	mbedtls_ssl_config_init(&session.conf);
	mbedtls_x509_crt_init(&session.tlscert);
	mbedtls_ctr_drbg_init(&session.ctr_drbg);

	mbedtls_printf("\n  . Seeding the random number generator...\n");

	mbedtls_entropy_init(&session.entropy);
	

	if ((ret = mbedtls_ctr_drbg_seed(&session.ctr_drbg, mbedtls_entropy_func,
			&session.entropy, (const unsigned char *) pers, strlen(pers)))
			!= 0) {
		iot_printf(" failed\n  ! mbedtls_ctr_drbg_seed returned %d\n",
				ret);
		goto exit;
	}
	mbedtls_printf(" ok\n");

	/*
	 * 0. Initialize certificates
	 */
#if !ATBM_SSL_VERIFY_NONE
	ret = mbedtls_x509_crt_parse(&session.tlscert,
			(const unsigned char *) mbedtls_test_cas_pem,
			mbedtls_test_cas_pem_len);
	if (ret < 0) {
		iot_printf(
				" failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n",
				-ret);
		goto exit;
	}

	mbedtls_printf(" ok (%d skipped)\n", ret);
#endif

	/*
	 * 1. Start the connection
	 */
	//mbedtls_printf(" Connecting\n");
	//mbedtls_printf(" Connecting to tcp /%s/%s\n", pCli->svr_info.Host,pCli->svr_info.Port);

	if ((ret = mbedtls_net_connect(&pCli->server_fd, (pCli->svr_info.Host),
			(pCli->svr_info.Port), MBEDTLS_NET_PROTO_TCP)) != 0) {
		iot_printf("failed\n  ! mbedtls_net_connect returned %d\n\n", ret);
		goto exit;
	}

	ret = atbmconn_set_nodalay(pCli->server_fd.fd);
	if(ret < 0){
		ret = -1;
		iot_printf("failed\n  ! ioctlsocket err nodelay\n");
		goto exit;
	}
	mbedtls_printf(" Connect ok!\n");

	/*
	 * 2. Setup stuff
	 */
	mbedtls_printf(" Setting up the SSL/TLS structure\n");

	if ((ret = mbedtls_ssl_config_defaults(&session.conf, MBEDTLS_SSL_IS_CLIENT,
			MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
		iot_printf(
				" failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n",
				ret);
		goto exit;
	}

	mbedtls_printf(" ok\n");

	/* OPTIONAL is not optimal for security,
	 * but makes interop easier in this simplified example */
#if !ATBM_SSL_VERIFY_NONE
	mbedtls_ssl_conf_authmode(&session.conf, MBEDTLS_SSL_VERIFY_OPTIONAL);
#else
	mbedtls_ssl_conf_authmode(&session.conf, MBEDTLS_SSL_VERIFY_NONE);
#endif

	mbedtls_ssl_conf_ca_chain(&session.conf, &session.tlscert, NULL);
	mbedtls_ssl_conf_rng(&session.conf, mbedtls_ctr_drbg_random,
			&session.ctr_drbg);
	//mbedtls_ssl_conf_dbg( &session.conf, my_debug, stdout );

	if ((ret = mbedtls_ssl_setup(&session.ssl, &session.conf)) != 0) {
		iot_printf(" failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret);
		goto exit;
	}

	if ((ret = mbedtls_ssl_set_hostname(&session.ssl,
			pCli->svr_info.Host/*SERVER_NAME*/)) != 0) {
		iot_printf(" failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n",
				ret);
		goto exit;
	}

	mbedtls_ssl_set_bio(&session.ssl, &pCli->server_fd, mbedtls_net_send,
			mbedtls_net_recv, mbedtls_net_recv_timeout);

	/*
	 * 4. Handshake
	 */
	mbedtls_printf(" Performing the SSL/TLS handshake\n");

	while ((ret = mbedtls_ssl_handshake(&session.ssl)) != 0)
	{
		if (ret != MBEDTLS_ERR_SSL_WANT_READ&& ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
			iot_printf(" failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n",-ret);
			goto exit;
		}
	}

	mbedtls_printf(" ok\n");

	/*
	 * 5. Verify the server certificate
	 */
	mbedtls_printf("Verifying peer X.509 certificate\n");
#if !ATBM_SSL_VERIFY_NONE
	/* In real life, we probably want to bail out when ret != 0 */
	if ((flags = mbedtls_ssl_get_verify_result(&session.ssl)) != 0) {
		char vrfy_buf[512];
		iot_printf("failed \n");
		mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), "  ! ", flags);
		iot_printf("%s\n", vrfy_buf);
		ret = -1;
		goto exit;
	} else
#endif 
	{
#ifndef CONFIG_8266_AT_CMD
		Console_SetPolling(1);
		UART_TSPT_SendStr("atbm ssl connect ok\n");
		Console_SetPolling(0);
#else
		u32_t linkID;
		struct sockaddr_in local,remote;
		socklen_t addrLen = sizeof(struct sockaddr_in);

		linkID = pCli->linkID;

		if (atbmLinkId[linkID] == NULL)
		{
			atbmLinkId[linkID] = malloc(sizeof(struct atbmlink));
		}
		if(atbmLinkId[linkID] != NULL){				
			memset(atbmLinkId[linkID], 0, sizeof(struct atbmlink));
			atbmLinkId[linkID]->type = ATBMCONN_SSL;
			if (getpeername(pCli->server_fd.fd, (struct sockaddr*)&remote, &addrLen) == 0 &&
				getsockname(pCli->server_fd.fd, (struct sockaddr*)&local, &addrLen) == 0)
			{
				atbmLinkId[linkID]->socket_num = pCli->server_fd.fd; 
				atbmLinkId[linkID]->remote_ip = remote.sin_addr.s_addr;
				atbmLinkId[linkID]->remote_port = ntohs(remote.sin_port);
				atbmLinkId[linkID]->local_port = ntohs(local.sin_port); 
				atbmLinkId[linkID]->client_server_flag = 0;
			}
		}else
		{
			iot_printf("atbm ssl connect linkid malloc failed\n");
			ret = -1;
			goto exit;
		}
		iot_printf("atbm ssl connect ok\n");
#endif
		ret = 0;
	}

	ret = atbm_mbedtls_read(pCli);
	
#ifdef CONFIG_8266_AT_CMD
	if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
	{
		goto retry;
	}
#endif
	atbm_ssl_connect_on = -1;

	return ret;

	exit:
	atbm_mbedtls_client_disconnect(pCli);
#ifdef CONFIG_8266_AT_CMD	
	if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
	{
		goto retry;
	}
#endif
	atbm_ssl_connect_on = -1;
	return ret;
}

FLASH_FUNC int atbm_mbedtls_connect_thread_create(void *pArg)
{
	if(atbm_ssl_connect_on>0){
		return -1;
	}
	atbm_ssl_connect_on = 1;

	sys_thread_new("SSLCON", (void *)atbm_mbedtls_client_connect, pArg, 
					CONFIG_MBEDTLS_STACK_SIZE, CONFIG_TCPAPP_THREAD_PRIORITY);
	return 0;
}



FLASH_FUNC int atbm_mbedtls_server_create(void *pArg)
{
    int ret, len;
    mbedtls_net_context listen_fd, client_fd;
    unsigned char buf[1024];
    const char *pers = "ssl_server";

    mbedtls_net_init( &listen_fd );
    mbedtls_net_init( &client_fd );

    mbedtls_ssl_init( &local_session.ssl );
    mbedtls_ssl_config_init( &local_session.conf );
    mbedtls_x509_crt_init( &local_session.tlscert );
    mbedtls_pk_init( &local_session.pkey );
    mbedtls_entropy_init( &local_session.entropy );
    mbedtls_ctr_drbg_init( &local_session.ctr_drbg );

    /*
     * 1. Load the certificates and private RSA key
     */
    mbedtls_printf( "\n  . Loading the server cert. and key " );
    /*
	 * This demonstration program uses embedded test certificates.
	 * Instead, you may want to use mbedtls_x509_crt_parse_file() to read the
	 * server and CA certificates, as well as mbedtls_pk_parse_keyfile().
	 */
	ret = mbedtls_x509_crt_parse( &local_session.tlscert, (const unsigned char *) mbedtls_test_srv_crt_rsa,
			                      mbedtls_test_srv_crt_rsa_len );
	if( ret != 0 )
	{
		mbedtls_printf( " failed\n  !  mbedtls_x509_crt_parse returned %d\n\n", ret );
		goto exit;
	}

#if (MBEDTLS_VERSION_MAJOR < 3)
	ret =  mbedtls_pk_parse_key( &local_session.pkey, (const unsigned char *) mbedtls_test_srv_key_rsa,
	                         mbedtls_test_srv_key_rsa_len, NULL, 0 );
#else
	ret =  mbedtls_pk_parse_key( &local_session.pkey, (const unsigned char *) mbedtls_test_srv_key_rsa,
								 mbedtls_test_srv_key_rsa_len, NULL, 0, NULL, 0 );
#endif
	if( ret != 0 )
	{
		mbedtls_printf( " failed\n  !  mbedtls_pk_parse_key returned %d\n\n", ret );
		goto exit;
	}

	mbedtls_printf( " ok\n" );

	/*
	 * 2. Setup the listening TCP socket
	 */
	mbedtls_printf( "  . Bind on https://localhost:4433/ ..." );
//	if( ( ret = mbedtls_net_bind( &listen_fd, LOACAL_NAME, "4433", MBEDTLS_NET_PROTO_TCP ) ) != 0 )
	if( ( ret = mbedtls_net_bind( &listen_fd, NULL, "4433", MBEDTLS_NET_PROTO_TCP ) ) != 0 )
	{
		mbedtls_printf( " failed\n  ! mbedtls_net_bind returned %d\n\n", ret );
		goto exit;
	}

	mbedtls_printf( " ok\n" );


	/*
	 * 3. Seed the RNG
	 */
	mbedtls_printf( "  . Seeding the random number generator..." );

	if( ( ret = mbedtls_ctr_drbg_seed( &local_session.ctr_drbg, mbedtls_entropy_func, &local_session.entropy,
							   (const unsigned char *) pers,
							   strlen( pers ) ) ) != 0 )
	{
		mbedtls_printf( " failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret );
		goto exit;
	}

	mbedtls_printf( " ok\n" );

	/*
	 * 4. Setup stuff
	 */
	mbedtls_printf( "  . Setting up the SSL data...." );

	if( ( ret = mbedtls_ssl_config_defaults( &local_session.conf,
					MBEDTLS_SSL_IS_SERVER,
					MBEDTLS_SSL_TRANSPORT_STREAM,
					MBEDTLS_SSL_PRESET_DEFAULT ) ) != 0 )
	{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n", ret );
		goto exit;
	}

	mbedtls_ssl_conf_rng( &local_session.conf, mbedtls_ctr_drbg_random, &local_session.ctr_drbg );

	//mbedtls_ssl_conf_ca_chain( &local_session.conf, &(local_session.srvcert.next), NULL );
	if( ( ret = mbedtls_ssl_conf_own_cert( &local_session.conf, &local_session.tlscert, &local_session.pkey ) ) != 0 )
	{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_conf_own_cert returned %d\n\n", ret );
		goto exit;
	}

	if( ( ret = mbedtls_ssl_setup( &local_session.ssl, &local_session.conf ) ) != 0 )
	{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret );
		goto exit;
	}

	mbedtls_printf( " ok\n" );

	/*
	 * 3. Wait until a client connects
	 */
	mbedtls_printf( "  . Waiting for a remote connection ..." );

	if( ( ret = mbedtls_net_accept( &listen_fd, &client_fd,
									NULL, 0, NULL ) ) != 0 )
	{
		mbedtls_printf( " failed\n  ! mbedtls_net_accept returned %d\n\n", ret );
		goto exit;
	}

	mbedtls_ssl_set_bio( &local_session.ssl, &client_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

	mbedtls_printf( " ok\n" );

	/*
	 * 5. Handshake
	 */
	mbedtls_printf( "  . Performing the SSL/TLS handshake..." );
	fflush( stdout );

	while( ( ret = mbedtls_ssl_handshake( &local_session.ssl ) ) != 0 )
	{
		if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
		{
			mbedtls_printf( " failed\n  ! mbedtls_ssl_handshake returned %d\n\n", ret );
		}
	}

	mbedtls_printf( " ok\n" );

	exit:
    iot_printf("exit\n");
    return 0;
}
FLASH_FUNC void atbm_mbedtls_client_flush(mbedtls_cli_connect_t *pCli)
{
	if (pCli != NULL)
	{
		mbedtls_net_free(&pCli->server_fd);
	}
}
FLASH_FUNC void atbm_mbedtls_client_disconnect(mbedtls_cli_connect_t *pCli)
{
#ifdef CONFIG_8266_AT_CMD
	int i ;
	int linkId = 0;
	
	mbedtls_net_free(&pCli->server_fd);
	mbedtls_x509_crt_free(&session.tlscert);
	mbedtls_ssl_free(&session.ssl);
	mbedtls_ssl_config_free(&session.conf);
	mbedtls_ctr_drbg_free(&session.ctr_drbg);
	mbedtls_entropy_free(&session.entropy);
	
	for (i	= 0; i < ATBM_CONN_MAX_CNT;i++)
	{
		if ((atbmLinkId[i] != NULL) && (ATBMCONN_SSL == atbmLinkId[i]->type))
		{
			linkId = i;
			break;
		}
	}
	
	if ((atbmLinkId[linkId] != NULL) && (ATBMCONN_SSL == atbmLinkId[linkId]->type ))
	{
		//free(atbmLinkId[linkId]);
		//atbmLinkId[linkId] = NULL;
		memset(atbmLinkId[linkId], 0, sizeof(struct atbmlink));
		atbmLinkId[linkId]->socket_num = -1;
		if (CIP_MODE_PASSTHROUGH == g_atPassthroughMode)
		{
			iot_printf("atbm ssl disconnect\n");
		}else{
			UART_SendString("\n%d,CLOSED\n", linkId);
		}
	}
#else
	hal_thread_t task_thread;
	if(atbm_ssl_connect_on < 0){
		return;
	}
	atbm_ssl_connect_on = 0;

	mbedtls_net_free(&pCli->server_fd);
	mbedtls_x509_crt_free(&session.tlscert);
	mbedtls_ssl_free(&session.ssl);
	mbedtls_ssl_config_free(&session.conf);
	mbedtls_ctr_drbg_free(&session.ctr_drbg);
	mbedtls_entropy_free(&session.entropy);

	Console_SetPolling(1);
	UART_TSPT_SendStr("atbm ssl disconnect\n");
	Console_SetPolling(0);
#endif
}
FLASH_FUNC void atbm_mbedtls_client_disconnect_pre(mbedtls_cli_connect_t *pCli)
{
	atbm_ssl_connect_on = 0;
	atbm_mbedtls_client_flush(pCli);
}

FLASH_FUNC int atbm_mbedtls_read(void *pArg)
{
	int ret, len;
	unsigned char *ssl_rcv_buff;
	ssl_rcv_buff = (unsigned char*)os_malloc(ATBM_MBEDTLS_SOCKET_BUF_MAX);
    if(ssl_rcv_buff == NULL){
        iot_printf("MBEDTLS_ERR malloc\n");
        return -1;
   }
	mbedtls_cli_connect_t *pClient = (mbedtls_cli_connect_t *) pArg;
    
	do {
		//memset(ssl_rcv_buff, 0, ATBM_MBEDTLS_SOCKET_BUF_MAX);

		ret = mbedtls_ssl_read(&session.ssl, ssl_rcv_buff + ATBM_EXTERN_TRANS_HDR_LEN, ATBM_MBEDTLS_SOCKET_BUF_MAX - ATBM_EXTERN_TRANS_HDR_LEN);

#if 1
		if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE){
			continue;
		}else if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY){
			//关闭连接
			iot_printf("MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n");
			if (ssl_rcv_buff)
				os_free(ssl_rcv_buff);
			atbm_mbedtls_client_disconnect(pClient);
			return -1;
		}else if ((ret == MBEDTLS_ERR_SSL_TIMEOUT)
					|| (ret == MBEDTLS_ERR_SSL_CONN_EOF)
					|| (ret == MBEDTLS_ERR_SSL_SESSION_TICKET_EXPIRED)
					|| (ret == MBEDTLS_ERR_SSL_NON_FATAL)){
			iot_printf("MBEDTLS_ERR_SSL %x\n", ret);
			continue;
		}else if(ret < 0){
			iot_printf(" failed\n  ! mbedtls_ssl_read returned %d\n\n",
					ret);
			if (ssl_rcv_buff)
				os_free(ssl_rcv_buff);
			atbm_mbedtls_client_disconnect(pClient);
			return -1;
		}
#else
		if(ret < 0){
			iot_printf(" failed\n  ! mbedtls_ssl_read returned %d\n\n",
					ret);
			if (ssl_rcv_buff)
				os_free(ssl_rcv_buff);
			atbm_mbedtls_client_disconnect(pClient);
			return -1;
		}
#endif		
		if(ret > 0){
#ifdef CONFIG_8266_AT_CMD
			at_SSLClient_recv_cb((char *)ssl_rcv_buff, ret);
#else
			char *buffer=(char*)malloc(40); 
			if (buffer != NULL){
				memset(buffer, 0, 40);
				sprintf((char *)buffer,"SSL RECV, len %d:", ret);
#ifdef CONFIG_SHENGTENG			
				UART_TSPT_SendData(buffer, strlen(buffer), (char *)ssl_rcv_buff, ret, NULL, 0);
#else
				UART_TSPT_SendData(buffer, strlen(buffer), (char *)ssl_rcv_buff, ret, "\n", 1);
#endif
				free(buffer);
			}
#endif
		}
	} while (1);
	if (ssl_rcv_buff)
		os_free(ssl_rcv_buff);
	return ret;
}
FLASH_FUNC int atbm_mbedtls_select_write(mbedtls_cli_connect_t *pCli, unsigned char *pdata, size_t len)
{
	int retryCount = 3;
	int ret=0;
	int sock;
	fd_set fdsr, exception;
	struct timeval timeout;
	
	if(atbm_ssl_connect_on <= 0){
		return -1;
	}

	if(len > ATBM_MBEDTLS_SOCKET_BUF_MAX){
		return -1;
	}

	sock = pCli->server_fd.fd;
	if (sock == -1)
		return -1;
	while(retryCount-- > 0){
		timeout.tv_sec = 0;
		timeout.tv_usec = 10000;
		FD_ZERO(&fdsr);
		FD_ZERO(&exception);
		FD_SET(sock, &fdsr);
		FD_SET(sock, &exception);
		ret = select(sock + 1,  NULL, &fdsr, &exception, &timeout);
		if(ret <= 0){
			continue;
		}
		if(FD_ISSET(sock, &exception))
		{
			ret = -1;
			break;
		}
		if(FD_ISSET(sock, &fdsr))
		{
			ret = mbedtls_ssl_write(&session.ssl, pdata, len);
			if (ret <= 0) {
				iot_printf("ssl write fail\n");
			}	
			break;
		}
	}

	return ret;
}

FLASH_FUNC int atbm_mbedtls_write(mbedtls_cli_connect_t *pCli, unsigned char *pdata, size_t len)
{
	int ret = -1;
	int sentLen = 0;
	
	if(atbm_ssl_connect_on <= 0){
		return -1;
	}

	if(len > ATBM_MBEDTLS_SOCKET_BUF_MAX){
		return -1;
	}
	while(sentLen < len){
		ret = mbedtls_ssl_write(&session.ssl, pdata + sentLen, len - sentLen);
        if (ret > 0) {
            sentLen += ret;
            continue;
        } else if (ret == 0) {
            iot_printf("ssl write timeout\n");
            return 0;
        } else {   
            iot_printf("ssl write fail\n");
#ifdef CONFIG_8266_AT_CMD
			//atbm_mbedtls_client_disconnect_pre(pCli);
#else
			atbm_mbedtls_client_disconnect(pCli);
#endif
            return -1;
        }		
	}
	return sentLen;
}

FLASH_FUNC void atbm_mbedtls_wait_thread_exit(void)
{
	int retry = 300;
	while(atbm_ssl_connect_on >= 0)
	{
		hal_sleep(10);
		if (retry-- == 0){
			iot_printf("ERR:mbedtls_th_wait timeout\n");
			break;
		}
	}
}

#if 0
/*
 *  test
 */

static void my_debug( void *ctx, int level,
                      const char *file, int line,
                      const char *str )
{
    ((void) level);

    mbedtls_printf( (FILE *) ctx, "%s:%04d: %s", file, line, str );
    fflush(  (FILE *) ctx  );
}

FLASH_FUNC int ssl_client_test( void )
{
    int ret, len;
    mbedtls_net_context server_fd;
    uint32_t flags;
    unsigned char buf[1024];
    const char *pers = "ssl_client";

    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_x509_crt cacert;

    /*
     * 0. Initialize the RNG and the session data
     */
    mbedtls_net_init( &server_fd );
    mbedtls_ssl_init( &ssl );
    mbedtls_ssl_config_init( &conf );
    mbedtls_x509_crt_init( &cacert );
    mbedtls_ctr_drbg_init( &ctr_drbg );

    mbedtls_printf( "\n  . Seeding the random number generator" );

    mbedtls_entropy_init( &entropy );
    if( ( ret = mbedtls_ctr_drbg_seed( &ctr_drbg, mbedtls_entropy_func, &entropy,
                               (const unsigned char *) pers,
                               strlen( pers) ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret );
        goto exit;
    }

    mbedtls_printf( " ok\n" );

    /*
     * 0. Initialize certificates
     */
    mbedtls_printf( "  . Loading the CA root certificate " );

    ret = mbedtls_x509_crt_parse( &cacert, (const unsigned char *) mbedtls_test_cas_pem,
                          mbedtls_test_cas_pem_len );
    if( ret < 0 )
    {
        mbedtls_printf( " failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret );
        goto exit;
    }

    mbedtls_printf( " ok (%d skipped)\n", ret );

    /*
     * 1. Start the connection
     */
    mbedtls_printf( "  . Connecting to tcp/%s/%s", SERVER_NAME, SERVER_PORT );

    if( ( ret = mbedtls_net_connect( &server_fd, SERVER_NAME, SERVER_PORT, MBEDTLS_NET_PROTO_TCP ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_net_connect returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_printf( " ok\n" );

    /*
     * 2. Setup stuff
     */
    mbedtls_printf( "  . Setting up the SSL/TLS structure..." );

    if( ( ret = mbedtls_ssl_config_defaults( &conf,
                    MBEDTLS_SSL_IS_CLIENT,
                    MBEDTLS_SSL_TRANSPORT_STREAM,
                    MBEDTLS_SSL_PRESET_DEFAULT ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_printf( " ok\n" );

    /* OPTIONAL is not optimal for security,
     * but makes interop easier in this simplified example */
    mbedtls_ssl_conf_authmode( &conf, MBEDTLS_SSL_VERIFY_OPTIONAL );
    mbedtls_ssl_conf_ca_chain( &conf, &cacert, NULL );
    mbedtls_ssl_conf_rng( &conf, mbedtls_ctr_drbg_random, &ctr_drbg );
    mbedtls_ssl_conf_dbg( &conf, my_debug, stdout );

    if( ( ret = mbedtls_ssl_setup( &ssl, &conf ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret );
        goto exit;
    }

    if( ( ret = mbedtls_ssl_set_hostname( &ssl, SERVER_NAME ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_ssl_set_bio( &ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

    /*
     * 4. Handshake
     */
    mbedtls_printf( "  . Performing the SSL/TLS handshake..." );

    while( ( ret = mbedtls_ssl_handshake( &ssl ) ) != 0 )
    {
        if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
        {
            mbedtls_printf( " failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n", -ret );
            goto exit;
        }
    }

    mbedtls_printf( " ok\n" );

    /*
     * 5. Verify the server certificate
     */
    mbedtls_printf( "  . Verifying peer X.509 certificate..." );

    /* In real life, we probably want to bail out when ret != 0 */
    if( ( flags = mbedtls_ssl_get_verify_result( &ssl ) ) != 0 )
    {
        char vrfy_buf[512];

        mbedtls_printf( " failed\n" );

        mbedtls_x509_crt_verify_info( vrfy_buf, sizeof( vrfy_buf ), "  ! ", flags );

        mbedtls_printf( "%s\n", vrfy_buf );
    }
    else
        mbedtls_printf( " ok\n" );

    /*
     * 3. Write the GET request
     */
    mbedtls_printf( "  > Write to server:" );
    fflush( stdout );

    len = sprintf( (char *) buf, GET_REQUEST );

    while( ( ret = mbedtls_ssl_write( &ssl, buf, len ) ) <= 0 )
    {
        if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
        {
            mbedtls_printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
            goto exit;
        }
    }

    len = ret;
    mbedtls_printf( " %d bytes written\n\n%s", len, (char *) buf );

    /*
     * 7. Read the HTTP response
     */
    mbedtls_printf( "  < Read from server:" );

    do
    {
        len = sizeof( buf ) - 1;
        memset( buf, 0, sizeof( buf ) );
        ret = mbedtls_ssl_read( &ssl, buf, len );

        if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
            continue;

        if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
            break;

        if( ret < 0 )
        {
            mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
            break;
        }

        if( ret == 0 )
        {
            mbedtls_printf( "\n\nEOF\n\n" );
            break;
        }

        len = ret;
        mbedtls_printf( " %d bytes read\n\n%s", len, (char *) buf );
    }
    while( 1 );

    mbedtls_ssl_close_notify( &ssl );

exit:

    mbedtls_net_free( &server_fd );
    mbedtls_x509_crt_free( &cacert );
    mbedtls_ssl_free( &ssl );
    mbedtls_ssl_config_free( &conf );
    mbedtls_ctr_drbg_free( &ctr_drbg );
    mbedtls_entropy_free( &entropy );

    return( ret );
}


FLASH_FUNC int ssl_server_test( void )
{
    int ret, len;
    mbedtls_net_context listen_fd, client_fd;
    unsigned char buf[1024];
    const char *pers = "ssl_server";

    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_x509_crt srvcert;
    mbedtls_pk_context pkey;

    mbedtls_net_init( &listen_fd );
    mbedtls_net_init( &client_fd );
    mbedtls_ssl_init( &ssl );
    mbedtls_ssl_config_init( &conf );

    mbedtls_x509_crt_init( &srvcert );
    mbedtls_pk_init( &pkey );
    mbedtls_entropy_init( &entropy );
    mbedtls_ctr_drbg_init( &ctr_drbg );

    /*
     * 1. Load the certificates and private RSA key
     */
    mbedtls_printf( "\n  . Loading the server cert. and key..." );
    fflush( stdout );

    /*
     * This demonstration program uses embedded test certificates.
     * Instead, you may want to use mbedtls_x509_crt_parse_file() to read the
     * server and CA certificates, as well as mbedtls_pk_parse_keyfile().
     */
    ret = mbedtls_x509_crt_parse( &srvcert, (const unsigned char *) mbedtls_test_srv_crt_rsa,
    		mbedtls_test_srv_crt_rsa_len );
    if( ret != 0 )
    {
        mbedtls_printf( " failed\n  !  mbedtls_x509_crt_parse returned %d\n\n", ret );
        goto exit;
    }

    ret = mbedtls_x509_crt_parse( &srvcert, (const unsigned char *) mbedtls_test_cas_pem,
                          mbedtls_test_cas_pem_len );
    if( ret != 0 )
    {
        mbedtls_printf( " failed\n  !  mbedtls_x509_crt_parse returned %d\n\n", ret );
        goto exit;
    }

    ret =  mbedtls_pk_parse_key( &pkey, (const unsigned char *) mbedtls_test_srv_crt_rsa,
    		mbedtls_test_srv_crt_rsa_len, NULL, 0 );
    if( ret != 0 )
    {
        mbedtls_printf( " failed\n  !  mbedtls_pk_parse_key returned %d\n\n", ret );
        goto exit;
    }
    mbedtls_printf( " ok\n" );

    /*
     * 2. Setup the listening TCP socket
     */
    mbedtls_printf( "  . Bind on https://192.168.1.135:4433/ ..." );
    fflush( stdout );

    if( ( ret = mbedtls_net_bind( &listen_fd, LOACAL_NAME , LOACAL_PORT, MBEDTLS_NET_PROTO_TCP ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_net_bind returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_printf( " ok\n" );

    /*
     * 3. Seed the RNG
     */
    mbedtls_printf( "  . Seeding the random number generator..." );
    fflush( stdout );

    if( ( ret = mbedtls_ctr_drbg_seed( &ctr_drbg, mbedtls_entropy_func, &entropy,
                               (const unsigned char *) pers,
                               strlen( pers ) ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret );
        goto exit;
    }

    mbedtls_printf( " ok\n" );

    /*
     * 4. Setup stuff
     */
    mbedtls_printf( "  . Setting up the SSL data...." );
    fflush( stdout );

    if( ( ret = mbedtls_ssl_config_defaults( &conf,
                    MBEDTLS_SSL_IS_SERVER,
                    MBEDTLS_SSL_TRANSPORT_STREAM,
                    MBEDTLS_SSL_PRESET_DEFAULT ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_ssl_conf_rng( &conf, mbedtls_ctr_drbg_random, &ctr_drbg );
    mbedtls_ssl_conf_dbg( &conf, my_debug, stdout );

    mbedtls_ssl_conf_ca_chain( &conf, srvcert.next, NULL );
    if( ( ret = mbedtls_ssl_conf_own_cert( &conf, &srvcert, &pkey ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ssl_conf_own_cert returned %d\n\n", ret );
        goto exit;
    }

    if( ( ret = mbedtls_ssl_setup( &ssl, &conf ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_printf( " ok\n" );

reset:

    mbedtls_net_free( &client_fd );
    mbedtls_ssl_session_reset( &ssl );
    /*
     * 3. Wait until a client connects
     */
    mbedtls_printf( "  . Waiting for a remote connection ..." );
    fflush( stdout );

    if( ( ret = mbedtls_net_accept( &listen_fd, &client_fd,
                                    NULL, 0, NULL ) ) != 0 )
    {
        mbedtls_printf( " failed\n  ! mbedtls_net_accept returned %d\n\n", ret );
        goto exit;
    }

    mbedtls_ssl_set_bio( &ssl, &client_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

    mbedtls_printf( " ok\n" );

    /*
     * 5. Handshake
     */
    mbedtls_printf( "  . Performing the SSL/TLS handshake..." );
    fflush( stdout );

    while( ( ret = mbedtls_ssl_handshake( &ssl ) ) != 0 )
    {
        if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
        {
            mbedtls_printf( " failed\n  ! mbedtls_ssl_handshake returned %d\n\n", ret );
            goto reset;
        }
    }

    mbedtls_printf( " ok\n" );

    /*
     * 6. Read the HTTP Request
     */
    mbedtls_printf( "  < Read from client:" );
    fflush( stdout );

    do
    {
        len = sizeof( buf ) - 1;
        memset( buf, 0, sizeof( buf ) );
        ret = mbedtls_ssl_read( &ssl, buf, len );

        if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
            continue;

        if( ret <= 0 )
        {
            switch( ret )
            {
                case MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY:
                    mbedtls_printf( " connection was closed gracefully\n" );
                    break;

                case MBEDTLS_ERR_NET_CONN_RESET:
                    mbedtls_printf( " connection was reset by peer\n" );
                    break;

                default:
                    mbedtls_printf( " mbedtls_ssl_read returned -0x%x\n", -ret );
                    break;
            }

            break;
        }

        len = ret;
        mbedtls_printf( " %d bytes read\n\n%s", len, (char *) buf );

        if( ret > 0 )
            break;
    }
    while( 1 );

    /*
     * 7. Write the 200 Response
     */
    mbedtls_printf( "  > Write to client:" );
    fflush( stdout );

    len = sprintf( (char *) buf, HTTP_RESPONSE,
                   mbedtls_ssl_get_ciphersuite( &ssl ) );

    while( ( ret = mbedtls_ssl_write( &ssl, buf, len ) ) <= 0 )
    {
        if( ret == MBEDTLS_ERR_NET_CONN_RESET )
        {
            mbedtls_printf( " failed\n  ! peer closed the connection\n\n" );
            goto reset;
        }

        if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
        {
            mbedtls_printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
            goto exit;
        }
    }

    len = ret;
    mbedtls_printf( " %d bytes written\n\n%s\n", len, (char *) buf );

    mbedtls_printf( "  . Closing the connection..." );

    while( ( ret = mbedtls_ssl_close_notify( &ssl ) ) < 0 )
    {
        if( ret != MBEDTLS_ERR_SSL_WANT_READ &&
            ret != MBEDTLS_ERR_SSL_WANT_WRITE )
        {
            mbedtls_printf( " failed\n  ! mbedtls_ssl_close_notify returned %d\n\n", ret );
            goto reset;
        }
    }

    mbedtls_printf( " ok\n" );

    ret = 0;
    goto reset;

exit:
    mbedtls_net_free( &client_fd );
    mbedtls_net_free( &listen_fd );
    mbedtls_x509_crt_free( &srvcert );
    mbedtls_pk_free( &pkey );
    mbedtls_ssl_free( &ssl );
    mbedtls_ssl_config_free( &conf );

    mbedtls_ctr_drbg_free( &ctr_drbg );
    mbedtls_entropy_free( &entropy );

    return( ret );
}
#endif

