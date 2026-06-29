#ifdef CONFIG_MBEDTLS_SUPPORT
#include "hal.h"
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

#include "lwip/sockets.h"
#include "lwip/api.h"
#include "lwip/lwipopts.h"
#include "wifi_api.h"
#include "uart/uart.h"
#include "cli.h"
#include "app_AT_cmd.h"


#define	 IPERF_SSL_PORT	5001
#define	 IPERF_SSL_VERIFY_NONE	1

struct iperf_ssl {
	char *crt;
	size_t crt_len;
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
};
static struct iperf_ssl iperf_test;

/*192.168.100.101,8883 mqtt test server certificate */
FLASH_RDATA const char *iperf_ca_crt_test_server = \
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




static void iperf_init_ssl(void)
{
	mbedtls_net_init(&iperf_test.server_fd);
	mbedtls_ssl_init(&iperf_test.ssl);
	mbedtls_ssl_config_init(&iperf_test.conf);
	mbedtls_x509_crt_init(&iperf_test.tlscert);
	mbedtls_ctr_drbg_init(&iperf_test.ctr_drbg);	
	mbedtls_entropy_init(&iperf_test.entropy);
}

static void iperf_ssl_disconnect(void)
{
	mbedtls_net_free(&iperf_test.server_fd);
	mbedtls_x509_crt_free(&iperf_test.tlscert);
	mbedtls_ssl_free(&iperf_test.ssl);
	mbedtls_ssl_config_free(&iperf_test.conf);
	mbedtls_ctr_drbg_free(&iperf_test.ctr_drbg);
	mbedtls_entropy_free(&iperf_test.entropy);
}

static int iperf_connect_ssl(char* addr, int port)
{
    int ret = -1;
	uint32_t flags;
	const char *pers = "AtbmIperfTls";
	char ports[10]={0};

	if ((ret = mbedtls_ctr_drbg_seed(&iperf_test.ctr_drbg, mbedtls_entropy_func,
			&iperf_test.entropy, (const unsigned char *)pers, strlen(pers)))!= 0) {
			printf(" failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret);
		goto exit;
	} 

#if !IPERF_SSL_VERIFY_NONE
	ret = mbedtls_x509_crt_parse(&iperf_test.tlscert, (const unsigned char *)iperf_test.crt, iperf_test.crt_len);
	if (ret < 0) {
		printf(" failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret);
		goto exit;
	}	
#endif

	sprintf(ports, "%u", (u32)port);

	if ((ret = mbedtls_net_connect(&iperf_test.server_fd, addr, ports, MBEDTLS_NET_PROTO_TCP)) != 0) {
		printf("failed\n  ! mbedtls_net_connect returned %d\n\n", ret);
		goto exit;
	}

	if ((ret = mbedtls_ssl_config_defaults(&iperf_test.conf, MBEDTLS_SSL_IS_CLIENT,
			MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
		printf(" failed\n	! mbedtls_ssl_config_defaults returned %d\n\n", ret);
		goto exit;
	}

#if !IPERF_SSL_VERIFY_NONE
	mbedtls_ssl_conf_authmode(&iperf_test.conf, MBEDTLS_SSL_VERIFY_OPTIONAL);
#else
	mbedtls_ssl_conf_authmode(&iperf_test.conf, MBEDTLS_SSL_VERIFY_NONE);
#endif
	mbedtls_ssl_conf_ca_chain(&iperf_test.conf, &iperf_test.tlscert, NULL);
	mbedtls_ssl_conf_rng(&iperf_test.conf, mbedtls_ctr_drbg_random, &iperf_test.ctr_drbg);

	if ((ret = mbedtls_ssl_setup(&iperf_test.ssl, &iperf_test.conf)) != 0) {
		printf(" failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret);
		goto exit;
	}	

	if ((ret = mbedtls_ssl_set_hostname(&iperf_test.ssl, addr)) != 0) {
		printf(" failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret);
		goto exit;
	}	

	mbedtls_ssl_set_bio(&iperf_test.ssl, &iperf_test.server_fd, mbedtls_net_send, mbedtls_net_recv, mbedtls_net_recv_timeout);	

	while ((ret = mbedtls_ssl_handshake(&iperf_test.ssl)) != 0)
	{
		if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
			printf(" failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n",-ret);
			goto exit;
		}
	}
	
#if !IPERF_SSL_VERIFY_NONE
	if ((flags = mbedtls_ssl_get_verify_result(&iperf_test.ssl)) != 0) {
		char vrfy_buf[512];
		printf("failed \n");
		mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), "	! ", flags);
		printf("%s\n", vrfy_buf);
	} else
#endif
	{
		printf(" mbedtls ssl connect ok\n");
	}
		
	return ret;

exit:	
	iperf_ssl_disconnect();
    return ret;
}

static int iperf_ssl_read(unsigned char* buffer, unsigned int len)
{
    int recvLen = 0;
    int rc = 0;
	static int  net_status = 0;
	char            err_str[33];
	int i;

    mbedtls_ssl_conf_read_timeout(&iperf_test.conf, 500);
    while (recvLen < len) {
        rc = mbedtls_ssl_read(&iperf_test.ssl, buffer + recvLen, len-recvLen);
        if (rc > 0) {
            recvLen += rc;
            net_status = 0;
        } else if (rc == 0) {
            /* if ret is 0 and net_status is -2, indicate the connection is closed during last call */
            return (net_status == -2) ? net_status : recvLen;
        } else {
            if (MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY == rc) {
                mbedtls_strerror(rc, err_str, sizeof(err_str));
                printf("ssl recv error: code = %d, err_str = '%s'\n", rc, err_str);
                net_status = -2; /* connection is closed */
                break;
            } else if ((MBEDTLS_ERR_SSL_TIMEOUT == rc)
                       || (MBEDTLS_ERR_SSL_CONN_EOF == rc)
                       || (MBEDTLS_ERR_SSL_SESSION_TICKET_EXPIRED == rc)
                       || (MBEDTLS_ERR_SSL_NON_FATAL == rc)) {
                return recvLen;
            } else {
                mbedtls_strerror(rc, err_str, sizeof(err_str));
                printf("ssl recv error: code = %d, err_str = '%s'\n", rc, err_str);
                net_status = -1;
                return -1; /* Connection error */
            }
        }
    }
	
    return (recvLen > 0) ? recvLen : net_status;
}

static int iperf_ssl_write(unsigned char* buffer, unsigned int len)
{
    int sentLen = 0;
    int rc = 0;
	char err_str[33];

    while (sentLen < len) {
        rc = mbedtls_ssl_write(&iperf_test.ssl, buffer + sentLen, len-sentLen);
        if (rc > 0) {
            sentLen += rc;
            continue;
        } else if (rc == 0) {
            printf("ssl write timeout\n");
            return 0;
        } else {   
            mbedtls_strerror(rc, err_str, sizeof(err_str));
            printf("ssl write fail, code=%d, str=%s\n", rc, err_str);
            return -1; /* Connnection error */
        }
    }
    return sentLen;
}
#define IPERF_SEND_TEST_BUF_LEN 1400
FLASH_FUNC void iperf_ssl_thread(void *param)
{
	int ret;
	u32 starttime = 0, rcv_byte_counter = 0, pre_couner = 0, timeindex = 0;
	unsigned char *net_rcv_buff = NULL;
	int size;
	u8 *send_buf;
	int sendtime = 11*10000;/*ms*/	
	char *mode;
	char *host;	
	int iperf_mode;
	char *pline=param;
	
	mode = CmdLine_GetToken(&pline); 
	host = CmdLine_GetToken(&pline); 

	if(0==strcmp(mode, "R")){
		iperf_mode = 0;
	}else if(0==strcmp(mode, "T")){
		iperf_mode = 1;
	}else{
		UART_Send_status(HAL_ERR_NOT_PRESENT);
		return;
	}

	net_rcv_buff = os_malloc(1600);
	send_buf = os_malloc(IPERF_SEND_TEST_BUF_LEN+128);
	if((net_rcv_buff == NULL)||(send_buf==NULL)){
		iot_printf("malloc err\n");
		goto done;
	}

	iperf_test.crt = (char *)iperf_ca_crt_test_server;
	iperf_test.crt_len = strlen(iperf_ca_crt_test_server) + 1;
	iperf_init_ssl();
	if ((ret = iperf_connect_ssl(host, IPERF_SSL_PORT)) != 0) {
		iot_printf("Return code from network connect is %d\n", ret);
		goto done;
	}	
	
	iot_printf("SSL connected to iperf server\n");

	starttime = jiffies;
	if(iperf_mode){
		//tx
		do {
			ret = iperf_ssl_write(send_buf, IPERF_SEND_TEST_BUF_LEN);
			if(ret < 0){
				iot_printf("ssl write err\n");
				break;			
			}
			//if(((s32)jiffies - (s32)starttime)>sendtime){
				//hal_sleep(10);
			//	break;
			//}
		}while(1);
	}
	else{
		//rx
		while(1)
		{
			size = iperf_ssl_read(net_rcv_buff, 1200);
			if(size < 0){
				iot_printf("ssl read err\n");
				break;
			}else if(size == 0){
				continue;
			}
			
			if(((s32)jiffies - (s32)starttime) > 1000)	//update status every 1 second.
			{
				iot_printf("Time:[%d-%d]second, Rx:[%d]Kbytes [%d]Kbps/sec\n",
					timeindex, (timeindex+1), (rcv_byte_counter - pre_couner), (rcv_byte_counter - pre_couner) *8/1000);
				starttime = jiffies;
				pre_couner = rcv_byte_counter;
				timeindex = timeindex + 1;
			}
		
			rcv_byte_counter = rcv_byte_counter + size; 
		}	
	}
	
	iot_printf("iperf end\n");

done:
	os_free(net_rcv_buff);   
    os_free(send_buf);
	iperf_ssl_disconnect();

}

#endif



