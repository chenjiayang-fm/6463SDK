
#ifdef CONFIG_HTTP_CLIENT

#include "httpclient.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/api.h"


#define HTTPC_ACCEPT \
"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n"
#define HTTPC_AGENT \
"User-Agent: Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537(KHTML, like Gecko) Chrome/47.0.2526Safari/537.36\r\n"
#define HTTPC_ALIVE "Connection: keep-alive\r\n"


extern  char ConvertHexChar(char ch);

#ifdef CONFIG_MBEDTLS_SUPPORT
FLASH_FUNC static int https_init(HTTP_CLIENT_INFO *httpc)
{
	mbedtls_net_init(&httpc->tls.server_fd);
	mbedtls_ssl_init(&httpc->tls.ssl);
	mbedtls_ssl_config_init(&httpc->tls.conf);
	mbedtls_x509_crt_init(&httpc->tls.tlscert);
	mbedtls_ctr_drbg_init(&httpc->tls.ctr_drbg);	
	mbedtls_entropy_init(&httpc->tls.entropy);
    httpc->url.https = TRUE;

    return 0;
}

FLASH_FUNC static int https_close(HTTP_CLIENT_INFO *httpc)
{
	mbedtls_net_free(&httpc->tls.server_fd);
	mbedtls_x509_crt_free(&httpc->tls.tlscert);
	mbedtls_ssl_free(&httpc->tls.ssl);
	mbedtls_ssl_config_free(&httpc->tls.conf);
	mbedtls_ctr_drbg_free(&httpc->tls.ctr_drbg);
	mbedtls_entropy_free(&httpc->tls.entropy);
	httpc->url.https = FALSE;
	
	return 0;
}

FLASH_FUNC static int https_connect(HTTP_CLIENT_INFO *httpc)
{
    int ret = -1;
	uint32_t flags;
	const char *pers = "AtbmHttpTls";

	if(httpc->url.https != TRUE){
		return -1;
	}

	if ((ret = mbedtls_ctr_drbg_seed(&httpc->tls.ctr_drbg, mbedtls_entropy_func,
			&httpc->tls.entropy, (const unsigned char *)pers, strlen(pers)))!= 0) {
		iot_printf(" failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret);
		goto exit;
	} 

	if(httpc->ca_crt && httpc->ca_crt_len){
		ret = mbedtls_x509_crt_parse(&httpc->tls.tlscert, (u8 *)httpc->ca_crt, httpc->ca_crt_len);
	}else{
		ret = 0;
		iot_printf("no ca_crt, will not verify server_crt is not safe !!!\n");
	}

	if (ret < 0) {
		iot_printf(" failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret);
		goto exit;
	}	

	if ((ret = mbedtls_net_connect(&httpc->tls.server_fd, httpc->url.host, httpc->url.port, MBEDTLS_NET_PROTO_TCP)) != 0) {
		iot_printf("failed\n  ! mbedtls_net_connect returned %d\n\n", ret);
		goto exit;
	}

	if ((ret = mbedtls_ssl_config_defaults(&httpc->tls.conf, MBEDTLS_SSL_IS_CLIENT,
			MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
		iot_printf(" failed\n	! mbedtls_ssl_config_defaults returned %d\n\n", ret);
		goto exit;
	}
	if(httpc->ca_crt && httpc->ca_crt_len){
		mbedtls_ssl_conf_authmode(&httpc->tls.conf, MBEDTLS_SSL_VERIFY_OPTIONAL);
	}else{
		mbedtls_ssl_conf_authmode(&httpc->tls.conf, MBEDTLS_SSL_VERIFY_NONE);
	}
	
	mbedtls_ssl_conf_ca_chain(&httpc->tls.conf, &httpc->tls.tlscert, NULL);
	mbedtls_ssl_conf_rng(&httpc->tls.conf, mbedtls_ctr_drbg_random, &httpc->tls.ctr_drbg);

	mbedtls_ssl_conf_read_timeout(&httpc->tls.conf, 20000);

	if ((ret = mbedtls_ssl_setup(&httpc->tls.ssl, &httpc->tls.conf)) != 0) {
		iot_printf(" failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret);
		goto exit;
	}	

	if ((ret = mbedtls_ssl_set_hostname(&httpc->tls.ssl, httpc->url.host)) != 0) {
		iot_printf(" failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret);
		goto exit;
	}	

	mbedtls_ssl_set_bio(&httpc->tls.ssl, &httpc->tls.server_fd, mbedtls_net_send, mbedtls_net_recv, mbedtls_net_recv_timeout);	

	while ((ret = mbedtls_ssl_handshake(&httpc->tls.ssl)) != 0){
		if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
			iot_printf(" failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n",-ret);
			goto exit;
		}
	}	

	if(httpc->ca_crt && httpc->ca_crt_len){
		if ((flags = mbedtls_ssl_get_verify_result(&httpc->tls.ssl)) != 0) {
			char vrfy_buf[512];
			iot_printf("failed \n");
			mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), "	! ", flags);
			iot_printf("%s\n", vrfy_buf);
			ret = -1;
		} else{
			iot_printf(" mbedtls ssl connect ok\n");
		}
	}else{
		iot_printf(" mbedtls ssl connect ok, buf has no verify server_crt!!!\n");
	}

	return ret;

exit:	
	https_close(httpc);
    return ret;	
}
FLASH_FUNC int https_select_write(HTTP_CLIENT_INFO *httpc, char *buffer, int len)
{
	int retryCount = 3;
    int sentLen = 0;
    int ret = 0;
	int sock;
	fd_set fdsr, exception;
	struct timeval timeout;
	
	if(httpc->url.https != TRUE){
		return -1;
	}

	sock = httpc->tls.server_fd.fd;
	if (sock == -1)
	{
		iot_printf("ssl write fail, sock < 0\n");
		return -1;
	}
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
			ret = mbedtls_ssl_write(&httpc->tls.ssl, (u8 *)buffer + sentLen, (size_t)(len-sentLen));
			if (ret <= 0) {
				iot_printf("ssl write fail\n");
			}else
			{
				sentLen += ret;
				if (sentLen < len)
				{
					retryCount = 3;
					continue;
				}
				ret = sentLen;
			}
			break;
		}
	}

	return ret;
}

FLASH_FUNC static int https_write(HTTP_CLIENT_INFO *httpc, char *buffer, int len)
{
    int sentLen = 0;
    int ret = 0;
	char err_str[33];

	if(httpc->url.https != TRUE){
		return -1;
	}

    while (sentLen < len) {
        ret = mbedtls_ssl_write(&httpc->tls.ssl, (u8 *)buffer + sentLen, (size_t)(len-sentLen));
        if (ret > 0) {
            sentLen += ret;
            continue;
        } else if (ret == 0) {
            iot_printf("ssl write timeout\n");
            return 0;
        } else {   
            mbedtls_strerror(ret, err_str, sizeof(err_str));
            iot_printf("ssl write fail, code=%d, str=%s\n", ret, err_str);
            return -1; /* Connnection error */
        }
    }
    return sentLen;
}

FLASH_FUNC static int https_read(HTTP_CLIENT_INFO *httpc, char *buffer, int len, unsigned int timeout_ms)
{
    int recvLen = 0;
    int ret = 0;
	static int  net_status = 0;
	char            err_str[33];
	int i;

	if(httpc->url.https != TRUE){
		return -1;
	}

    mbedtls_ssl_conf_read_timeout(&httpc->tls.conf, timeout_ms);
    while (recvLen < len) {
        ret = mbedtls_ssl_read(&httpc->tls.ssl, (u8 *)buffer + recvLen, (size_t)(len-recvLen));
        if (ret > 0) {
            recvLen += ret;
            net_status = 0;
        } else if (ret == 0) {
            /* if ret is 0 and net_status is -2, indicate the connection is closed during last call */
            return (net_status == -2) ? net_status : recvLen;
        } else {
            if (MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY == ret) {
                mbedtls_strerror(ret, err_str, sizeof(err_str));
                iot_printf("ssl recv error: code = %d, err_str = '%s'\n", ret, err_str);
                net_status = -2; /* connection is closed */
                break;
            } else if ((MBEDTLS_ERR_SSL_TIMEOUT == ret)
                       || (MBEDTLS_ERR_SSL_CONN_EOF == ret)
                       || (MBEDTLS_ERR_SSL_SESSION_TICKET_EXPIRED == ret)
                       || (MBEDTLS_ERR_SSL_NON_FATAL == ret)) {
                return recvLen;
            } else {
                mbedtls_strerror(ret, err_str, sizeof(err_str));
                iot_printf("ssl recv error: code = %d, err_str = '%s'\n", ret, err_str);
                net_status = -1;
                return -1; /* Connection error */
            }
        }
    }
	
    return (recvLen > 0) ? recvLen : net_status;	
}

FLASH_FUNC static void https_connect_main(void *param)
{
	HTTP_CLIENT_INFO *httpc = (HTTP_CLIENT_INFO *)param;
	
	https_init(httpc);
	https_connect(httpc);
	httpc->fd = -1;
}

FLASH_FUNC static int https_thread_connect(HTTP_CLIENT_INFO *httpc)
{
	sys_thread_new("https_task", https_connect_main, (void *)httpc, CONFIG_HTTPS_CLIENT_STK_SIZE, CONFIG_TCPAPP_THREAD_PRIORITY);
	return 0;
}

#endif

FLASH_FUNC static void http_base64enc(char *out, const char *in)
{
    const char code[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";
    int i = 0, x = 0, l = 0;

    for (; *in; in++) {
        x = x << 8 | *in;
        for (l += 8; l >= 6; l -= 6) {
            out[i++] = code[(x >> (l - 6)) & 0x3f];
        }
    }
    if (l > 0) {
        x <<= 6 - l;
        out[i++] = code[x & 0x3f];
    }
    for (; i % 4;) {
        out[i++] = '=';
    }
    out[i] = '\0' ;
}


FLASH_FUNC static int http_parse_url(char *url, int *https, char *host, char *port, char *path)
{
    char *p1, *p2;
    char *str = malloc(1024);

	if(str == NULL){
		return -1;
	}
    memset(str, 0, 1024);

    if(strncmp(url, "http://", 7)==0) {
        p1=&url[7];
        *https = 0;
    } else if(strncmp(url, "https://", 8)==0) {
        p1=&url[8];
        *https = 1;
    } else {
        p1 = &url[0];
        *https = 0;
    }

    if((p2=strstr(p1, "/")) == NULL)
    {
        sprintf(str, "%s", p1);
        sprintf(path, "/");
    }
    else
    {
        strncpy(str, p1, p2-p1);
        snprintf(path, 256, "%s", p2);
    }

    if((p1=strstr(str, ":")) != NULL)
    {
        *p1=0;
        snprintf(host, 256, "%s", str);
        snprintf(port, 5, "%s", p1+1);
    }
    else
    {
        snprintf(host, 256, "%s", str);

        if(*https == 0)
            snprintf(port, 5, "80");
        else
            snprintf(port, 5, "443");
    }
	free(str);
    return 0;
}

FLASH_FUNC static int http_connect(HTTP_CLIENT_INFO *httpc)
{
	struct addrinfo hints, *addr_list, *cur;
	int ret = 0;

    memset( &hints, 0, sizeof( hints ) );
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;	

	if(getaddrinfo(httpc->url.host, httpc->url.port, &hints, &addr_list ) != 0){
		return -1;
	} 
	
    for(cur = addr_list; cur != NULL; cur = cur->ai_next)
    {
        httpc->fd = (int) socket( cur->ai_family, cur->ai_socktype,
                            cur->ai_protocol );
        if(httpc->fd < 0)
        {
            ret = -1;
            continue;
        }

        if(connect(httpc->fd, cur->ai_addr, cur->ai_addrlen) == 0)
        {
            ret = 0;
            break;
        }

        close(httpc->fd);
		httpc->fd = -1;
        ret = -1;
    }

    freeaddrinfo(addr_list);
	
	return ret;
}

FLASH_FUNC static int http_write(HTTP_CLIENT_INFO *httpc, char *buffer, int len)
{
	int ret, sendlen;
	
	sendlen = 0;
	while(sendlen < len){
		ret = write(httpc->fd, buffer, len-sendlen);
		if(ret >= 0){
			sendlen += ret;
		}else{
			return -1;
		}
	}
	return sendlen;
}

FLASH_FUNC static int http_read(HTTP_CLIENT_INFO *httpc, char *buffer, int len, unsigned int timeout_ms)
{
    struct timeval timeout;
    fd_set fdset;	
	int ret;
	int recvLen = 0;
	unsigned int recordTime;
	
    FD_ZERO(&fdset);
    FD_SET(httpc->fd, &fdset);
    timeout.tv_sec = timeout_ms/1000;
    timeout.tv_usec = (timeout_ms%1000) * 1000;	

	recordTime = hal_get_os_ms_time();
	
    if (select(httpc->fd + 1, &fdset, NULL, NULL, &timeout) > 0) {
        if (FD_ISSET(httpc->fd, &fdset)) {
            do {
                ret = recv(httpc->fd, buffer + recvLen, len - recvLen, MSG_DONTWAIT);
                if (ret > 0) {
                    recvLen += ret;
                } else if (ret < 0) {
                    recvLen = ret;
                    break;
                }
            } while((recvLen < len) && (recordTime+timeout_ms > hal_get_os_ms_time()));			
        }
    }

	return recvLen;
}

FLASH_FUNC static int http_close(HTTP_CLIENT_INFO *httpc)
{
	int ret = 0;
	shutdown(httpc->fd, 2 );
	ret = close(httpc->fd);
	httpc->fd = -1;
	return ret;	
}

FLASH_FUNC  static int http_parse_header(HTTP_CLIENT_INFO *httpc, char *response)
{		
	char *pos = strstr(response, "HTTP/");
	if (pos){
		sscanf(pos, "%*s %d", &httpc->status_code);
	}else{
		return -1;
	}

	if(httpc->status_code != 200){
		iot_printf("Error http code:%d\n", httpc->status_code);
		return -1;
	}
		
	pos = stristr(response, "Content-Length:");
	if (pos){
		sscanf(pos, "%*s %ld", &httpc->content_length);
	}else{
		pos = stristr(response, "Transfer-Encoding:");
		if (pos){
			pos = stristr(response, "chunked");
			if(pos){
				httpc->content_length = 0;
				httpc->chunked = 1;
			}else{
				return -1;
			}				
		}else{
			return -1;
		}	
	}

	return 0;
}

FLASH_FUNC static int http_add_auth(HTTP_CLIENT_INFO *httpc, char *request)
{
    char b_auth[(int)((HTTP_AUTHB_SIZE + 3) * 4 / 3 + 1)] ;
    char base64buff[HTTP_AUTHB_SIZE + 3] ;

	strcat(request, "Authorization: Basic ");
	sprintf(base64buff, "%s:%s", httpc->auth_user, httpc->auth_password) ;
	http_base64enc(b_auth, base64buff) ;
    b_auth[strlen(b_auth) + 1] = '\0' ;
    b_auth[strlen(b_auth)] = '\n' ;
	strcat(request, b_auth);

	return 0;
}

FLASH_FUNC int atbm_httpclient_write(HTTP_CLIENT_INFO *httpc, char *buffer, int len)
{
	int ret;

	if(httpc == NULL){
		return -1;
	}
	
	if((httpc->url.https == FALSE) && (httpc->fd == -1)){
		return -1;
	}

	if(httpc->url.https == TRUE){
#ifdef CONFIG_MBEDTLS_SUPPORT	
		ret = https_select_write(httpc, buffer, len);
#else
		ret = -1;
#endif
	}else{
		ret = http_write(httpc, buffer, len);
	}

	return ret;
}

FLASH_FUNC int atbm_httpclient_read(HTTP_CLIENT_INFO *httpc, char *buffer, int len, unsigned int timeout_ms)
{
	int ret;

	if(httpc == NULL){
		return -1;
	}
	
	if((httpc->url.https == FALSE) && (httpc->fd == -1)){
		return -1;
	}

	if(httpc->url.https == TRUE){
#ifdef CONFIG_MBEDTLS_SUPPORT	
		ret = https_read(httpc, buffer, len, timeout_ms);
#else
		ret = -1;
#endif
	}else{
		ret = http_read(httpc, buffer, len, timeout_ms);
	}

	return ret;	
}

FLASH_FUNC int atbm_httpclient_get_chunk_size(HTTP_CLIENT_INFO *httpc)
{
	int i=0, cnt = 0, chunk_size = 0;
	char data;
	char chunk_data[8] = {0};

	if(httpc == NULL){
		return -1;
	}
	
	if((httpc->url.https == FALSE) && (httpc->fd == -1)){
		return -1;
	}

	while(cnt < 8){
		atbm_httpclient_read(httpc, &chunk_data[cnt], 1, 3000);
		if((cnt > 0) && (chunk_data[cnt]=='\n') && (chunk_data[cnt-1]=='\r')){
			if(cnt == 1){
				cnt = 0;
				continue;
			}else {
				for(i=0; i<=(cnt-2); i++){
					data = ConvertHexChar(chunk_data[i]);
					if(data < 0){
						return -1;
					}
					chunk_size = chunk_size*16 + data;
				}
				return chunk_size;
			}
		}
		cnt ++;
	}
	return -1;	
}

FLASH_FUNC int atbm_httpclient_send_request(HTTP_CLIENT_INFO *httpc, int method)
{
	int ret;
	char *meth, *request;
	
	if(httpc == NULL){
		return -1;
	}
	
	if((httpc->url.https == FALSE) && (httpc->fd == -1)){
		return -1;
	}

	request = malloc(2048);
	if(request == NULL){
		return -1;
	}
	
	meth = (method == HTTPCLIENT_GET) ? "GET" : 
			(method == HTTPCLIENT_POST) ? "POST" : 
			(method == HTTPCLIENT_PUT) ? "PUT" : 
			(method == HTTPCLIENT_DELETE) ? "DELETE" : 
			(method == HTTPCLIENT_HEAD) ? "HEAD" : "";

	memset(request, 0, 2048);

	snprintf(request, 2048, "%s %s HTTP/1.1\r\nHost: %s\r\n", meth, httpc->url.path, httpc->url.host);
	strcat(request, HTTPC_ACCEPT);
	strcat(request, HTTPC_AGENT);
	strcat(request, HTTPC_ALIVE);	
	if(httpc->auth_user){
		http_add_auth(httpc, request);
	}
	if (httpc->header){
		strcat(request, httpc->header);
	}
	if (httpc->post_len) {
        sprintf(request+strlen(request), "Content-Length: %d\r\n", httpc->post_len);
        if (httpc->post_content_type != NULL)  {
			sprintf(request+strlen(request), "Content-Type: %s\r\n", httpc->post_content_type);
        }
	}	
	strcat(request, "\r\n");
	ret = atbm_httpclient_write(httpc, request, strlen(request));
	if(ret < 0){
		goto END;
	}	
	
END:	
	free(request);	
	return ret;
}

FLASH_FUNC int atbm_httpclient_recv_response(HTTP_CLIENT_INFO *httpc, unsigned int timeout_ms)
{
	char *respbuf, *temp;
	int len, ret, i;
	unsigned int recordTime;
	
	if(httpc == NULL){
		return -1;
	}
	
	if((httpc->url.https == FALSE) && (httpc->fd == -1)){
		return -1;
	}

	respbuf = malloc(4096);
	if(respbuf == NULL){
		return -1;
	}
	memset(respbuf, 0, 4096);
	recordTime = hal_get_os_ms_time();
	ret = atbm_httpclient_read(httpc, respbuf, 100, timeout_ms);
	if(ret <= 0){
		ret = -1;
		goto END;
	}
	temp = respbuf + ret;
	if(hal_get_os_ms_time()-recordTime >= timeout_ms){
		ret = -1;
		goto END;
	}
	
	while ((len = atbm_httpclient_read(httpc, temp, 1, 1000)) != 0){		
		int flag = 0;
		for (i = strlen(respbuf) - 1; 
			respbuf[i] == '\n' || respbuf[i] == '\r'; i--, flag++);
		if (flag == 4){
			break; 
		}
		
		temp += len;
		if(temp >= respbuf+4096){
			ret = -1;
			goto END;
		}
		
		if(hal_get_os_ms_time()-recordTime >= timeout_ms){
			ret = -1;
			goto END;
		}
	}
		
	ret = http_parse_header(httpc, respbuf);

END:
	free(respbuf);
	return ret;
}



FLASH_FUNC int atbm_httpclient_open(HTTP_CLIENT_INFO *httpc, char *url)
{
	int ret, https;
	char ip_addr[16] = {0};			
	int  port;	
	
	if((httpc==NULL) || (url==NULL)){
		return -1;
	}
	 
	ret = http_parse_url(url, &https, httpc->url.host, httpc->url.port, httpc->url.path);
	if(ret){
		return -1;
	}

	if(https){
#ifdef CONFIG_MBEDTLS_SUPPORT
		https_thread_connect(httpc);
		while(httpc->fd != -1){
			hal_sleep(100);
		}
		if(httpc->url.https != TRUE){
			return -1;
		}
#else
		iot_printf("MbedTls is not open, unsupport HTTPS\n");
		return -1;
#endif
	}else{
		ret = http_connect(httpc);
		if(ret){
			return -1;
		}
	}

	return 0;
}

FLASH_FUNC int atbm_httpclient_close(HTTP_CLIENT_INFO *httpc)
{
	if(httpc == NULL){
		return -1;
	}
	
	if((httpc->url.https == FALSE) && (httpc->fd == -1)){
		return -1;
	}

	if(httpc->url.https == TRUE){
#ifdef CONFIG_MBEDTLS_SUPPORT
		return https_close(httpc);
#else
		return -1;
#endif
	}else{
		return http_close(httpc);
	}
}


#ifdef HTTP_CLIENT_TEST
FLASH_RDATA const char test_ca_crt[] = {
	"-----BEGIN CERTIFICATE-----\r\n"
	"MIIDdTCCAl2gAwIBAgILBAAAAAABFUtaw5QwDQYJKoZIhvcNAQEFBQAwVzELMAkG\r\n"
	"A1UEBhMCQkUxGTAXBgNVBAoTEEdsb2JhbFNpZ24gbnYtc2ExEDAOBgNVBAsTB1Jv\r\n"
	"b3QgQ0ExGzAZBgNVBAMTEkdsb2JhbFNpZ24gUm9vdCBDQTAeFw05ODA5MDExMjAw\r\n"
	"MDBaFw0yODAxMjgxMjAwMDBaMFcxCzAJBgNVBAYTAkJFMRkwFwYDVQQKExBHbG9i\r\n"
	"YWxTaWduIG52LXNhMRAwDgYDVQQLEwdSb290IENBMRswGQYDVQQDExJHbG9iYWxT\r\n"
	"aWduIFJvb3QgQ0EwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDaDuaZ\r\n"
	"jc6j40+Kfvvxi4Mla+pIH/EqsLmVEQS98GPR4mdmzxzdzxtIK+6NiY6arymAZavp\r\n"
	"xy0Sy6scTHAHoT0KMM0VjU/43dSMUBUc71DuxC73/OlS8pF94G3VNTCOXkNz8kHp\r\n"
	"1Wrjsok6Vjk4bwY8iGlbKk3Fp1S4bInMm/k8yuX9ifUSPJJ4ltbcdG6TRGHRjcdG\r\n"
	"snUOhugZitVtbNV4FpWi6cgKOOvyJBNPc1STE4U6G7weNLWLBYy5d4ux2x8gkasJ\r\n"
	"U26Qzns3dLlwR5EiUWMWea6xrkEmCMgZK9FGqkjWZCrXgzT/LCrBbBlDSgeF59N8\r\n"
	"9iFo7+ryUp9/k5DPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNVHRMBAf8E\r\n"
	"BTADAQH/MB0GA1UdDgQWBBRge2YaRQ2XyolQL30EzTSo//z9SzANBgkqhkiG9w0B\r\n"
	"AQUFAAOCAQEA1nPnfE920I2/7LqivjTFKDK1fPxsnCwrvQmeU79rXqoRSLblCKOz\r\n"
	"yj1hTdNGCbM+w6DjY1Ub8rrvrTnhQ7k4o+YviiY776BQVvnGCv04zcQLcFGUl5gE\r\n"
	"38NflNUVyRRBnMRddWQVDf9VMOyGj/8N7yy5Y0b2qvzfvGn9LhJIZJrglfCm7ymP\r\n"
	"AbEVtQwdpf5pLGkkeB6zpxxxYu7KyJesF12KwvhHhm4qxFYxldBniYUr+WymXUad\r\n"
	"DKqC5JlR3XC321Y9YeRq4VzW9v493kHMB65jUr9TU/Qr6cf9tveCX4XSQRjbgbME\r\n"
	"HMUfpIBvFSDJ3gyICh3WZlXi/EjJKSZp4A==\r\n"
	"-----END CERTIFICATE-----\r\n"
};

static void httpclient_get_test(void)
{
	int ret, chunked_size, recvLen, len;
	HTTP_CLIENT_INFO *http = malloc(sizeof(HTTP_CLIENT_INFO));
	char *buf = malloc(1028);

	if((buf==NULL) || (http==NULL)){
		printf("malloc err\n");
		goto END;
	}

	memset(http, 0, sizeof(HTTP_CLIENT_INFO));
#ifdef CONFIG_MBEDTLS_SUPPORT
	http->ca_crt = test_ca_crt;
	http->ca_crt_len = sizeof(test_ca_crt);
#endif
	ret = atbm_httpclient_open(http, "https://www.baidu.com");
	//ret = httpclient_open(http, "http://192.168.100.101/test/test.img");

	if(ret < 0){
		printf("http open err\n");
		goto END;
	}
	
	ret = atbm_httpclient_send_request(http, HTTPCLIENT_GET);
	if(ret < 0){
		printf("http send request err\n");
		goto END;
	}
	
	ret = atbm_httpclient_recv_response(http, 10000);
	if(ret < 0){
		printf("http get resp err\n");
		goto END;
	}
	recvLen = 0;
	//recv get content
	if(http->chunked){
		printf("chunked mode\n");
		while(1){
			chunked_size = atbm_httpclient_get_chunk_size(http);
			if(chunked_size <= 0){
				break;
			}
			printf("chunked_size:%d\n", chunked_size);
			while(chunked_size > 0){
				memset(buf, 0, 1028);
				if(chunked_size > 1024){
					ret = atbm_httpclient_read(http, buf, 1024, 5000);
					chunked_size -= 1024;
				}else{
					ret = atbm_httpclient_read(http, buf, chunked_size, 5000);
					chunked_size = 0;
				}
				if(ret <= 0){
					break;
				}
				recvLen += ret;
				Console_SetPolling(1);
				printf("%s", buf);
				Console_SetPolling(0);
			}
		}
	}else{
		if(http->content_length <= 0){
			printf("http get content length 0\n");
			goto END;
		}
		printf("content_length:%d\n", http->content_length);	
		while(recvLen < http->content_length){
			len = (http->content_length-recvLen)>1024? 1024:(http->content_length-recvLen);
			ret = atbm_httpclient_read(http, buf, len, 5000);
			if(ret < 0){
				break;
			}
			recvLen += ret;
			Console_SetPolling(1);
			printf("%s", buf);
			Console_SetPolling(0);
		} 
	}
	
	Console_SetPolling(1);
	printf("\r\n");
	printf("http test get end, recvLen:%d\n", recvLen);	
	Console_SetPolling(0);
	
END:
	atbm_httpclient_close(http);
	if(buf){
		free(buf);
	}
	if(http){
		free(http);
	}
}

#define TEST_UPLOAD		"--%s\r\n"\
						"Content-Disposition: form-data; name=\"file\"; filename=\"%s\"\r\n"\
						"Content-Type: application/octet-stream\r\n\r\n"

void httpclient_post_test(void)
{
	int ret, i, start_len, end_len;
	HTTP_CLIENT_INFO *http = malloc(sizeof(HTTP_CLIENT_INFO));
	char *post_buf = malloc(1024);
	char *start_req = malloc(512);
	char *end_req = malloc(256);

	if((post_buf==NULL) || (start_req==NULL) || (end_req==NULL) || (http==NULL)){
		printf("malloc err\n");
		goto END;
	}
	
	memset(http, 0, sizeof(HTTP_CLIENT_INFO));
	ret = atbm_httpclient_open(http, "http://192.168.100.101/test/");
	if(ret < 0){
		printf("http open err\n");
		goto END;
	}
	start_len = snprintf(start_req, 512, TEST_UPLOAD, "----TestBoundarypcF2tYQ9k7FT33bE","test.bin");
	end_len = snprintf(end_req, 256, "\r\n--%s--\r\n", "----TestBoundarypcF2tYQ9k7FT33bE");

	http->post_len = start_len + end_len + 3*1024;
	http->post_content_type = "multipart/form-data; boundary=----TestBoundarypcF2tYQ9k7FT33bE";
	ret = atbm_httpclient_send_request(http, HTTPCLIENT_POST);
	if(ret < 0){
		printf("http send request err\n");
	}
	
	ret = atbm_httpclient_write(http, start_req, start_len);
	if(ret < 0){
		printf("http write post content err1\n");
		goto END;
	}
	for(i=0; i<3; i++){
		memset(post_buf, i+0x30, 1024);
		ret = atbm_httpclient_write(http, post_buf, 1024);
		if(ret < 0){
			printf("http write post content err2\n");
			goto END;
		}		
	}
	ret = atbm_httpclient_write(http, end_req, end_len);
	if(ret < 0){
		printf("http write post content err3\n");
		goto END;
	}

	ret = atbm_httpclient_recv_response(http, 10000);
	if(ret < 0){
		printf("http post resp err\n");
		goto END;		
	}
	printf("http test post end\n");

END:
	atbm_httpclient_close(http);
	if(post_buf){
		free(post_buf);
	}
	if(http){
		free(http);
	}
	if(start_req){
		free(start_req);
	}
	if(end_req){
		free(end_req);
	}
}

#endif

#endif

