/*******************************************************************************
 * Copyright (c) 2014, 2015 IBM Corp.
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v1.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *    http://www.eclipse.org/legal/epl-v10.html
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Allan Stockdill-Mander - initial API and implementation and/or initial documentation
 *    Ian Craggs - convert to FreeRTOS
 *******************************************************************************/


#include "MQTTFreeRTOS.h"
#include "netdb.h"

#define MQTT_TASK_STACK		1024*2

int ThreadStart(Thread* thread, void (*fn)(void*), void* arg)
{	
	thread->task.fn 		= fn;
	thread->task.name 	= "MQTTTask";
	thread->task.ptos		= NULL;
	thread->task.stack_size = MQTT_TASK_STACK;
	thread->task.arg 		= arg;
	thread->task.prio 	= CONFIG_TCPAPP_THREAD_PRIORITY;
	thread->task.task		= NULL;
	
	return hal_create_thread(&thread->task);
}

int ThreadStop(Thread* thread)
{
	int ret = -1;
	if(thread->task.task){
		ret = hal_destroy_thread(&thread->task);
		thread->task.task = NULL;
	}
	return ret;
}


void MutexInit(Mutex* mutex)
{
	hal_create_mutex(&mutex->sem);
}


int MutexLock(Mutex* mutex)
{
	return hal_wait_for_mutex(&mutex->sem, portMAX_DELAY);
}


int MutexUnlock(Mutex* mutex)
{
	return hal_release_mutex(&mutex->sem);
}

void MutexDestroy(Mutex* mutex)
{
	if(mutex->sem.obj){
		hal_destroy_mutex(&mutex->sem);
		mutex->sem.obj = NULL;
	}
}


void TimerCountdownMS(Timer* timer, unsigned int timeout_ms)
{
    timer->xTicksToWait = timeout_ms / portTICK_RATE_MS; /* convert milliseconds to ticks */
    vTaskSetTimeOutState(&timer->xTimeOut); /* Record the time at which this function was entered. */
}


void TimerCountdown(Timer* timer, unsigned int timeout)
{
    TimerCountdownMS(timer, timeout * 1000);
}


int TimerLeftMS(Timer* timer)
{
    xTaskCheckForTimeOut(&timer->xTimeOut, &timer->xTicksToWait); /* updates xTicksToWait to the number left */
    return (timer->xTicksToWait < 0) ? 0 : (timer->xTicksToWait * portTICK_RATE_MS);
}


char TimerIsExpired(Timer* timer)
{
    return xTaskCheckForTimeOut(&timer->xTimeOut, &timer->xTicksToWait) == pdTRUE;
}


void TimerInit(Timer* timer)
{
    timer->xTicksToWait = 0;
    memset(&timer->xTimeOut, '\0', sizeof(timer->xTimeOut));
}


static int atbm_read(Network* n, unsigned char* buffer, unsigned int len, unsigned int timeout_ms)
{
    portTickType xTicksToWait = timeout_ms / portTICK_RATE_MS; /* convert milliseconds to ticks */
    xTimeOutType xTimeOut;
    int recvLen = 0;
    int rc = 0;
	int i;

    struct timeval timeout;
    fd_set fdset;

    FD_ZERO(&fdset);
    FD_SET(n->my_socket, &fdset);

    timeout.tv_sec = timeout_ms/1000;
    timeout.tv_usec = (timeout_ms%1000) * 1000;

    vTaskSetTimeOutState(&xTimeOut); /* Record the time at which this function was entered. */
    if (select(n->my_socket + 1, &fdset, NULL, NULL, &timeout) > 0) {
        if (FD_ISSET(n->my_socket, &fdset)) {
            do {
                rc = recv(n->my_socket, buffer + recvLen, len - recvLen, MSG_DONTWAIT);

                if (rc > 0) {
                    recvLen += rc;
                } else if (rc < 0) {
                    recvLen = rc;
                    break;
                }
            } while (recvLen < len && xTaskCheckForTimeOut(&xTimeOut, &xTicksToWait) == pdFALSE);			
        }
    }

    return recvLen;
}


static int atbm_write(Network* n, unsigned char* buffer, unsigned int len, unsigned int timeout_ms)
{
    portTickType xTicksToWait = timeout_ms / portTICK_RATE_MS; /* convert milliseconds to ticks */
    xTimeOutType xTimeOut;
    int sentLen = 0;
    int rc = 0;
    int readysock;

    struct timeval timeout;
    fd_set fdset;

    FD_ZERO(&fdset);
    FD_SET(n->my_socket, &fdset);

    timeout.tv_sec = timeout_ms/1000;
    timeout.tv_usec = (timeout_ms%1000) * 1000;

    vTaskSetTimeOutState(&xTimeOut); /* Record the time at which this function was entered. */

    do {
        readysock = select(n->my_socket + 1, NULL, &fdset, NULL, &timeout);
    } while (readysock <= 0);

    if (FD_ISSET(n->my_socket, &fdset)) {
        do {
            rc = send(n->my_socket, buffer + sentLen, len - sentLen, MSG_DONTWAIT);

            if (rc > 0) {
                sentLen += rc;
            } else if (rc < 0) {
                sentLen = rc;
                break;
            }
        } while (sentLen < len && xTaskCheckForTimeOut(&xTimeOut, &xTicksToWait) == pdFALSE);
    }

    return sentLen;
}


static void atbm_disconnect(Network* n)
{
    close(n->my_socket);
}


void NetworkInit(Network* n)
{
    n->my_socket = 0;
    n->mqttread = atbm_read;
    n->mqttwrite = atbm_write;
    n->disconnect = atbm_disconnect;
}


int NetworkConnect(Network* n, char* addr, int port)
{
    struct sockaddr_in sAddr;
    int retVal = -1;
    struct hostent* ipAddress;

    if ((ipAddress = gethostbyname(addr)) == 0) {
        goto exit;
    }

    sAddr.sin_family = AF_INET;
    sAddr.sin_addr.s_addr = ((struct in_addr*)(ipAddress->h_addr))->s_addr;
    sAddr.sin_port = htons(port);

    if ((n->my_socket = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        goto exit;
    }

    if ((retVal = connect(n->my_socket, (struct sockaddr*)&sAddr, sizeof(sAddr))) < 0) {
        close(n->my_socket);
        goto exit;
    }

exit:
    return retVal;
}

void Networkclose(Network* n)
{
	n->disconnect(n);
}


#ifdef CONFIG_MBEDTLS_SUPPORT

static int atbm_ssl_read(Network* n, unsigned char* buffer, unsigned int len, unsigned int timeout_ms)
{
    int recvLen = 0;
    int rc = 0;
	static int  net_status = 0;
	char            err_str[33];
	int i;

    mbedtls_ssl_conf_read_timeout(&n->conf, timeout_ms);
    while (recvLen < len) {
        rc = mbedtls_ssl_read(&n->ssl, buffer + recvLen, len-recvLen);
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


static int atbm_ssl_write(Network* n, unsigned char* buffer, unsigned int len, unsigned int timeout_ms)
{
    int sentLen = 0;
    int rc = 0;
	char err_str[33];

    while (sentLen < len) {
        rc = mbedtls_ssl_write(&n->ssl, buffer + sentLen, len-sentLen);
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


static void atbm_ssl_disconnect(Network* n)
{
	mbedtls_net_free(&n->server_fd);
	mbedtls_x509_crt_free(&n->tlscert);
	mbedtls_ssl_free(&n->ssl);
	mbedtls_ssl_config_free(&n->conf);
	mbedtls_ctr_drbg_free(&n->ctr_drbg);
	mbedtls_entropy_free(&n->entropy);
}

void NetworkInitSSL(Network* n)
{
	n->my_socket = 0;
    n->mqttread = atbm_ssl_read;
    n->mqttwrite = atbm_ssl_write;
    n->disconnect = atbm_ssl_disconnect;
	mbedtls_net_init(&n->server_fd);
	mbedtls_ssl_init(&n->ssl);
	mbedtls_ssl_config_init(&n->conf);
	mbedtls_x509_crt_init(&n->tlscert);
	mbedtls_ctr_drbg_init(&n->ctr_drbg);	
	mbedtls_entropy_init(&n->entropy);

}

int NetworkConnectSSL(Network* n, char* addr, int port)
{
    int ret = -1;
	uint32_t flags;
	const char *pers = "AtbmMqttTls";
	char ports[10]={0};

	if ((ret = mbedtls_ctr_drbg_seed(&n->ctr_drbg, mbedtls_entropy_func,
			&n->entropy, (const unsigned char *)pers, strlen(pers)))!= 0) {
			printf(" failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret);
		goto exit;
	} 

	if(n->crt && n->crt_len){
		ret = mbedtls_x509_crt_parse(&n->tlscert, (u8 *)n->crt, n->crt_len);
		if (ret < 0) {
			printf(" failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret);
			goto exit;
		}	
	}

	sprintf(ports, "%u", (uint32_t)port);

	if ((ret = mbedtls_net_connect(&n->server_fd, addr, ports, MBEDTLS_NET_PROTO_TCP)) != 0) {
		printf("failed\n  ! mbedtls_net_connect returned %d\n\n", ret);
		goto exit;
	}

	if ((ret = mbedtls_ssl_config_defaults(&n->conf, MBEDTLS_SSL_IS_CLIENT,
			MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
		printf(" failed\n	! mbedtls_ssl_config_defaults returned %d\n\n", ret);
		goto exit;
	}

	if(n->crt && n->crt_len){
		mbedtls_ssl_conf_authmode(&n->conf, MBEDTLS_SSL_VERIFY_OPTIONAL);
	}else{
		mbedtls_ssl_conf_authmode(&n->conf, MBEDTLS_SSL_VERIFY_NONE);
	}
	mbedtls_ssl_conf_ca_chain(&n->conf, &n->tlscert, NULL);
	mbedtls_ssl_conf_rng(&n->conf, mbedtls_ctr_drbg_random, &n->ctr_drbg);

	if ((ret = mbedtls_ssl_setup(&n->ssl, &n->conf)) != 0) {
		printf(" failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret);
		goto exit;
	}	

	if ((ret = mbedtls_ssl_set_hostname(&n->ssl, addr)) != 0) {
		printf(" failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret);
		goto exit;
	}	

	mbedtls_ssl_set_bio(&n->ssl, &n->server_fd, mbedtls_net_send, mbedtls_net_recv, mbedtls_net_recv_timeout);	

	while ((ret = mbedtls_ssl_handshake(&n->ssl)) != 0)
	{
		if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
			printf(" failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n",-ret);
			goto exit;
		}
	}	
	
	if(n->crt && n->crt_len){
		if ((flags = mbedtls_ssl_get_verify_result(&n->ssl)) != 0) {
			char vrfy_buf[512];
			printf("failed \n");
			mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), "	! ", flags);
			printf("%s\n", vrfy_buf);
			ret = -1;
		} else{
			printf(" mbedtls ssl connect ok\n");
		}
	}else{
		printf(" mbedtls ssl connect ok, buf no verify crt\n");
	}
	
	return ret;

exit:	
	atbm_ssl_disconnect(n);
    return ret;
}
#endif

