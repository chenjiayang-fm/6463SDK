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
 *******************************************************************************/

#if !defined(MQTTFreeRTOS_H)
#define MQTTFreeRTOS_H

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


typedef struct Timer {
    portTickType xTicksToWait;
    xTimeOutType xTimeOut;
} Timer;

typedef struct Network Network;

struct Network {
    int my_socket;
    int (*mqttread)(Network*, unsigned char*, unsigned int, unsigned int);
    int (*mqttwrite)(Network*, unsigned char*, unsigned int, unsigned int);
    void (*disconnect)(Network*);
	
#ifdef CONFIG_MBEDTLS_SUPPORT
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
#endif
};


void TimerInit(Timer*);
char TimerIsExpired(Timer*);
void TimerCountdownMS(Timer*, unsigned int);
void TimerCountdown(Timer*, unsigned int);
int TimerLeftMS(Timer*);

typedef struct Mutex {
    hal_mutex_t sem;
} Mutex;

void MutexInit(Mutex*);
int MutexLock(Mutex*);
int MutexUnlock(Mutex*);
void MutexDestroy(Mutex* mutex);


typedef struct Thread {
    hal_thread_t task;
} Thread;


int ThreadStart(Thread*, void (*fn)(void*), void* arg);
int ThreadStop(Thread* thread);


/**
 * @brief Initialize the network structure
 *
 * @param m - network structure
 *
 * @return void
 */
void NetworkInit(Network*);

/**
 * @brief connect with mqtt broker
 *
 * @param n           - mqtt network struct
 * @param addr        - mqtt broker address
 * @param port        - mqtt broker port
 *
 * @return connect status
 */
int NetworkConnect(Network* n, char* addr, int port);

void Networkclose(Network* n);

#ifdef CONFIG_MBEDTLS_SUPPORT
void NetworkInitSSL(Network* n);
int NetworkConnectSSL(Network* n, char* addr, int port);
#endif

#endif

