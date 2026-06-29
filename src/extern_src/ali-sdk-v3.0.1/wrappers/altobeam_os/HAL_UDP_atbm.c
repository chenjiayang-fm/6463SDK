/*
 * Copyright (c) 2014-2016 Alibaba Group. All rights reserved.
 * License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */


#include "hal.h"

#include "lwip/sockets.h"
#include "lwip/api.h"
#include "lwip/sys.h"
#include "lwip/igmp.h"
#include "lwip/inet.h"
#include <netdb.h>

#include "infra_types.h"
#include "infra_defs.h"
//#include "infra_compat.h"
#include "wrappers_defs.h"

#include <netif.h>
#include "iot_export.h"
#include "os_api.h"

#define _IN_
#define intptr_t int
#define INET_ADDRLEN	20
#define TRANSPORT_ADDR_LEN 16

#ifndef IP_PKTINFO
#define IP_PKTINFO IP_MULTICAST_IF
#endif

#ifndef IPV6_PKTINFO
#define IPV6_PKTINFO IPV6_V6ONL
#endif

#define NETWORK_ADDR_LEN (16)

#define LOG_TAG "HAL_TL"

#define platform_err(...) iot_printf(__VA_ARGS__)

extern mutex_t socket_mutex;

/**
 * @brief Create a UDP socket.
 *
 * @param [in] port: @n Specify the UDP port of UDP socket
 *
 * @retval  < 0 : Fail.
 * @retval >= 0 : Success, the value is handle of this UDP socket.
 * @see None.
 */
FLASH_FUNC intptr_t HAL_UDP_create(_IN_ char *host, _IN_ unsigned short port)
{
    int                flag      = 1;
    int                ret       = -1;
    int                socket_id = -1;
    struct sockaddr_in local_addr; /*local addr*/

    if ((socket_id = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        fprintf(stderr, "socket create failed\r\n");
        return -1;
    }

    ret = setsockopt(socket_id, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(flag));
    if (ret < 0) {
        close(socket_id);
        fprintf(stderr, "setsockopt SO_REUSEADDR failed");
        return -1;
    }

    flag = 1;
#ifdef IP_RECVPKTINFO
    if ((ret = setsockopt(socket_id, IPPROTO_IP, IP_RECVPKTINFO, &flag,
                          sizeof(flag))) < 0)
#else  /* IP_RECVPKTINFO */
    if ((ret = setsockopt(socket_id, IPPROTO_IP, IP_PKTINFO, &flag,
                          sizeof(flag))) < 0)
#endif /* IP_RECVPKTINFO */
        if (ret < 0) {
            close(socket_id);
            fprintf(stderr, "setsockopt IP_PKTINFO failed\r\n");
            return -1;
        }


    memset(&local_addr, 0x00, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    if (NULL != host) {
        inet_aton(host, &local_addr.sin_addr);
    } else {
        local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    }
    local_addr.sin_port = htons(port);
    ret = bind(socket_id, (struct sockaddr *)&local_addr, sizeof(local_addr));

    // fprintf(stderr,"\r\n[%s LINE #%d]  Create socket port %d fd %d ret
    // %d\r\n",
    //                    __FILE__, __LINE__, port, socket_id, ret);
    return socket_id;
}

FLASH_FUNC intptr_t HAL_UDP_create_without_connect(const char *host, unsigned short port)
{
    int                flag      = 1;
    int                ret       = -1;
    int                socket_id = -1;
    struct sockaddr_in local_addr; /*local addr*/

    if ((socket_id = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        platform_err("socket create failed\r\n");
        return (intptr_t)-1;
    }

    ret = setsockopt(socket_id, SOL_SOCKET, SO_BROADCAST, &flag, sizeof(flag));
    if (ret < 0) {
        close(socket_id);
        platform_err("setsockopt SO_REUSEADDR failed");
        return (intptr_t)-1;
    }

    flag = 1;
#ifdef IP_RECVPKTINFO
    if ((ret = setsockopt(socket_id, IPPROTO_IP, IP_RECVPKTINFO, &flag,
                          sizeof(flag))) < 0)
#else  /* IP_RECVPKTINFO */
    if ((ret = setsockopt(socket_id, IPPROTO_IP, IP_PKTINFO, &flag,
                          sizeof(flag))) < 0)
#endif /* IP_RECVPKTINFO */
        if (ret < 0) {
            close(socket_id);
            platform_err("setsockopt IP_PKTINFO failed\r\n");
            return (intptr_t)-1;
        }


    memset(&local_addr, 0x00, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    if (NULL != host) {
        inet_aton(host, &local_addr.sin_addr);
    } else {
        local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    }
    local_addr.sin_port = htons(port);
    ret = bind(socket_id, (struct sockaddr *)&local_addr, sizeof(local_addr));

   // printf("\r\n Create socket port %d fd %d ret %d\r\n", port, socket_id, ret);
    return (intptr_t)socket_id;
}

int HAL_UDP_close_without_connect(_IN_ intptr_t sockfd)
{
    return close((int)sockfd);
}

int HAL_UDP_connect(_IN_ intptr_t sockfd, _IN_ const char *host,
                    _IN_ unsigned short port)
{
    return 0;
}

FLASH_FUNC int HAL_UDP_recvfrom(intptr_t sockfd, NetworkAddr *p_remote,
                     unsigned char *p_data, unsigned int datalen,
                     unsigned int timeout_ms)
{
    int             socket_id = -1;
    struct sockaddr from;
    int             count = -1, ret = -1;
    socklen_t       addrlen = 0;
    struct timeval  tv;
    fd_set          read_fds;

    if (NULL == p_remote || NULL == p_data) {
        return -1;
    }

    socket_id = (int)sockfd;

    FD_ZERO(&read_fds);
    FD_SET(socket_id, &read_fds);

    tv.tv_sec  = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    ret = select(socket_id + 1, &read_fds, NULL, NULL,
                 timeout_ms == 0 ? NULL : &tv);

    /* Zero fds ready means we timed out */
    if (ret == 0) {
        return -2; /* receive timeout */
    }

    if (ret < 0) {
        if (errno == EINTR) {
            return -3; /* want read */
        }
        return -4; /* receive failed */
    }

    addrlen = sizeof(struct sockaddr);
	//mutex_lock(&socket_mutex);
    count   = recvfrom(socket_id, p_data, (size_t)datalen, 0, &from, &addrlen);
	//mutex_unlock(&socket_mutex);
	if (-1 == count) {
        return -1;
    }

    if (from.sa_family == AF_INET) {
        struct sockaddr_in *sin = (struct sockaddr_in *)&from;
        inet_ntop(AF_INET, &sin->sin_addr, (char *)p_remote->addr,
                  NETWORK_ADDR_LEN);
        p_remote->port = ntohs(sin->sin_port);
    }
    return count;
}

int HAL_UDP_recv(intptr_t sockfd, unsigned char *p_data, unsigned int datalen,
                 unsigned int timeout_ms)
{
    return 0;
}


FLASH_FUNC int HAL_UDP_sendto(intptr_t sockfd, const NetworkAddr *p_remote,
                   const unsigned char *p_data, unsigned int datalen,
                   unsigned int timeout_ms)
{
    int                rc        = -1;
    int                socket_id = -1;
    struct sockaddr_in remote_addr;    
	struct in_addr in;    
	struct hostent *hp;    
	uint32 ip;

    if (NULL == p_remote || NULL == p_data) {
        return -1;
    }

    socket_id              = (int)sockfd;
    remote_addr.sin_family = AF_INET;
	

    if (inet_aton((char *)p_remote->addr, &in)) {
        ip = *(uint32_t *)&in;
    } else {
        hp = gethostbyname((char *)p_remote->addr);
        if (!hp) {
            printf("can't resolute the host address \n");
            return -1;
        }
        ip = *(uint32_t *)(hp->h_addr);
    }
	remote_addr.sin_addr.s_addr = ip;

	//iot_printf("sockfd %d->addr %s\n",sockfd,p_remote->addr);
	
    remote_addr.sin_port = htons(p_remote->port);
	
	//mutex_lock(&socket_mutex);
    rc                   = sendto(socket_id, p_data, (size_t)datalen, 0,
                (const struct sockaddr *)&remote_addr, sizeof(remote_addr));
	//mutex_unlock(&socket_mutex);

	if (-1 == rc) {
        return -1;
    }
    return rc;
}

FLASH_FUNC int HAL_UDP_send(_IN_ intptr_t sockfd, _IN_ const unsigned char *p_data,
                 _IN_ unsigned int datalen, _IN_ unsigned int timeout_ms)
{
    int            ret;
    fd_set         write_fds;
    struct timeval timeout = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };

    FD_ZERO(&write_fds);
    FD_SET(sockfd, &write_fds);

    ret = select(sockfd + 1, NULL, &write_fds, NULL, &timeout);
    if (ret == 0) {
        return 0; /* write timeout */
    }

    if (ret < 0) {
        if (errno == EINTR) {
            return -3; /* want write */
        }
        return -4; /* write failed */
    }
	//mutex_lock(&socket_mutex);
    ret = send(sockfd, (char *)p_data, (int)datalen, 0);
	//mutex_unlock(&socket_mutex);

    if (ret < 0) {
        platform_err("send");
    }

    return ret;
}

FLASH_FUNC int HAL_UDP_read(intptr_t p_socket, unsigned char *p_data, unsigned int datalen)
{
    long socket_id = -1;
    int  count     = -1;
	iot_printf("HAL_UDP_read++ %d\n",p_socket);

    if (NULL == p_data || 0 == p_socket) {
		iot_printf("HAL_UDP_read-- %d\n",__LINE__);
        return -1;
    }

    socket_id = (long)p_socket;
	//mutex_lock(&socket_mutex);
    count     = (int)read(socket_id, p_data, datalen);
	//mutex_unlock(&socket_mutex);

    return count;
}

FLASH_FUNC int HAL_UDP_joinmulticast(intptr_t sockfd, char *p_group)
{
    int err       = -1;
    int socket_id = -1;

    if (NULL == p_group) {
        return -1;
    }
    /*set loopback*/
    int loop  = 1;
    socket_id = (int)sockfd;
#if 0
    err =
      setsockopt(socket_id, IPPROTO_IP, IP_MULTICAST_LOOP, &loop, sizeof(loop));
    if (err < 0) {
        fprintf(stderr, "setsockopt():IP_MULTICAST_LOOP failed\r\n");
        return err;
    }
#endif
    struct ip_mreq mreq;
    mreq.imr_multiaddr.s_addr = inet_addr(p_group);
    mreq.imr_interface.s_addr = htonl(INADDR_ANY); /*default networt interface*/

    /*join to the mutilcast group*/
    err =  setsockopt(socket_id, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq));
    if (err < 0) {
        fprintf(stderr, "setsockopt():IP_ADD_MEMBERSHIP failed\r\n");
        return err;
    }

    return 0;
}

void HAL_UDP_close(_IN_ intptr_t sockfd)
{
    long socket_id = -1;

    socket_id = (int)sockfd;
    close(socket_id);
}

FLASH_FUNC int HAL_UDP_write(intptr_t p_socket, const unsigned char *p_data,
                  unsigned int datalen)
{
    int  rc        = -1;
    long socket_id = -1;

    socket_id = (long)p_socket;
	//mutex_lock(&socket_mutex);
    rc        = send(socket_id, (char *)p_data, (int)datalen, 0);
	//mutex_unlock(&socket_mutex);

	if (-1 == rc) {
        return -1;
    }

    return rc;
}

FLASH_FUNC int HAL_UDP_readTimeout(intptr_t p_socket, unsigned char *p_data,
                        unsigned int datalen, unsigned int timeout)
{
    int            ret;
    struct timeval tv;
    fd_set         read_fds;
    long           socket_id = -1;

    if (0 == p_socket || NULL == p_data) {
        return -1;
    }
    socket_id = (long)p_socket;

    if (socket_id < 0) {
        return -1;
    }

    FD_ZERO(&read_fds);
    FD_SET(socket_id, &read_fds);

    tv.tv_sec  = timeout / 1000;
    tv.tv_usec = (timeout % 1000) * 1000;

    ret =
      select(socket_id + 1, &read_fds, NULL, NULL, timeout == 0 ? NULL : &tv);

    /* Zero fds ready means we timed out */
    if (ret == 0) {
        return -2; /* receive timeout */
    }

    if (ret < 0) {
        if (errno == EINTR) {
            return -3; /* want read */
        }

        return -4; /* receive failed */
    }

    /* This call will not block */
    return HAL_UDP_read(p_socket, p_data, datalen);
}
