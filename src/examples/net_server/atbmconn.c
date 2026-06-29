
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "lwip/igmp.h"
#ifdef LWIP_2_1_2
#include "lwip/priv/sockets_priv.h"
#endif  //LWIP_2_1_2

#include "app_AT_cmd.h"
#include "atbmconn.h"
#include "atbm_wifi_driver_api_export.h"
#include "hi_spi.h"

#ifdef CONFIG_8266_AT_CMD
extern FLASH_FUNC void at_TcpUdpClient_recv_cb(void *arg, char *pdata, unsigned short len);
#endif
extern void at_tcpclient_recv_cb(void *arg, char *pdata, unsigned short len);
extern void Command_SetPolling(int Polling);

extern struct TCP_RECV_BUFFER_S stTcp_recv_buf;
static int	atbm_server_max_conn = ATBM_CONN_MAX_CNT;
static struct atbmconn *atbmServer[ATBM_SERVER_MAX_CNT] = {NULL};
static fd_set fdAtbmConn = {0};
static int atbmRecvThread = 0;
static struct atbmconn *atbmConnSave[MEMP_NUM_NETCONN] = {NULL};
struct atbmlink *atbmLinkId[ATBM_CONN_MAX_CNT] = {NULL};
static int atbm_conn_through_mode = 0;


FLASH_FUNC void atbmconn_regist_recv_cb(struct atbmconn *atbmconn, atbmconn_recv_callback recv_cb)
{
	if(atbmconn != NULL){
		atbmconn->recv_callback = recv_cb;
	}
}

FLASH_FUNC void atbmconn_regist_connect_cb(struct atbmconn *atbmconn, atbmconn_connect_callback connect_cb)
{
	if(atbmconn != NULL){
		atbmconn->connect_callback = connect_cb;
	}
}

FLASH_FUNC void atbmconn_regist_disconnect_cb(struct atbmconn *atbmconn, atbmconn_disconnect_callback disconnect_cb)
{
	if(atbmconn != NULL){
		atbmconn->disconnect_callback = disconnect_cb;
	}
}


static FLASH_FUNC void atbmconn_recv_thread_handle(void *arg)
{
	fd_set fdsr;
	struct timeval timeout;
	int i, j, ret, validsock, maxsock;
	int optval, optval_tcp;
    int optlen = sizeof(int);
	char temp[64];
	struct sockaddr_in from;
	socklen_t fromlen = (socklen_t)sizeof(struct sockaddr);
	char *recvBuf = malloc(ATBM_CONN_RCV_SIZE);;

	if(recvBuf == NULL){
		iot_printf("malloc err\n");
		atbmRecvThread = 0;
		return;
	}

	while(1){
		FD_ZERO(&fdsr);
		validsock = 0;
		maxsock = 0;
		for(i=LWIP_SOCKET_OFFSET; i<MEMP_NUM_NETCONN+LWIP_SOCKET_OFFSET; i++){
			if(FD_ISSET(i, &fdAtbmConn)){
				FD_SET(i, &fdsr);
				if(maxsock < i){
					maxsock = i;
				}
				validsock ++;
			}
		}
		
		if(validsock == 0){		//realse the thread
			if (atbm_conn_through_mode)
			{
				hal_sleep(10);
				continue;
			}
			free(recvBuf);
			atbmRecvThread = 0;
			return;
		}
		
		if(hal_ps_suspend_early()&&(hal_get_sleep_mode()==HAL_LIGHT_SLEEP))	{
			timeout.tv_sec = 0;
			timeout.tv_usec = 10000000;
		}
		else {
			timeout.tv_sec = 0;
			timeout.tv_usec = 10000;
		}

		
		ret = select(maxsock+1, &fdsr, NULL, NULL, &timeout);
		if(ret <= 0){
			continue;
		}
		
		for(i=LWIP_SOCKET_OFFSET; i<MEMP_NUM_NETCONN+LWIP_SOCKET_OFFSET; i++){
			if(FD_ISSET(i, &fdsr) && FD_ISSET(i, &fdAtbmConn)){
				getsockopt(i, SOL_SOCKET, SO_TYPE, &optval_tcp, (socklen_t *)&optlen);
				if(optval_tcp == SOCK_STREAM){
					ret = getsockopt(i, SOL_SOCKET, SO_ACCEPTCONN, &optval, (socklen_t *)&optlen);
					if(ret){
						optval = 0;
					}
				}
				if(optval == 1){//listen mode
					ret = accept(i, (struct sockaddr *)&from, (socklen_t *)&fromlen);
					if(ret < 0){
						continue;
					}	

					for(j=0; j<ATBM_CONN_MAX_CNT; j++){
						if(atbmLinkId[j] == NULL || atbmLinkId[j]->type == ATBMCONN_INVALID){
							break;
						}
					}
					
					if(j >= ATBM_CONN_MAX_CNT){
						iot_printf("MAX LINKID CONNECT, close\n");
						close(ret);
						continue;
					}
					
					if(atbmConnSave[i-LWIP_SOCKET_OFFSET] == NULL){
						iot_printf("accpet err!!!!!!!!!!!!!!\n");
						close(ret);
						continue;		
					}
					
					if(atbmConnSave[i-LWIP_SOCKET_OFFSET]->client_cnt >= atbm_server_max_conn){
						iot_printf("SERVER MAX CONN, close\n");
						close(ret);
						continue;	
					}
					if (atbmLinkId[j] == NULL)
					{
						atbmLinkId[j] = malloc(sizeof(struct atbmlink));
						if(atbmLinkId[j] == NULL){
							iot_printf("malloc err,close\n");
							close(ret);
							continue;
						}
					}
					memset(atbmLinkId[j], 0, sizeof(struct atbmlink));
					atbmLinkId[j]->remote_ip = from.sin_addr.s_addr;
					atbmLinkId[j]->remote_port = ntohs(from.sin_port);
					atbmLinkId[j]->type = ATBMCONN_TCP;
					atbmLinkId[j]->socket_num = ret;

					FD_SET(ret, &fdAtbmConn);	//save conn fd	
					//setsockopt(socket_s, IPPROTO_TCP, TCP_KEEPIDLE, &optval, optlen);
					// server conn cnt ++
					atbmConnSave[i-LWIP_SOCKET_OFFSET]->client_cnt ++;
					//record current socket from bind server
					atbmConnSave[ret-LWIP_SOCKET_OFFSET] = atbmConnSave[i-LWIP_SOCKET_OFFSET];
					if(atbmConnSave[ret-LWIP_SOCKET_OFFSET]->connect_callback){
						atbmConnSave[ret-LWIP_SOCKET_OFFSET]->connect_callback((void *)atbmLinkId[j]);
					}
#ifndef CONFIG_8266_AT_CMD
					memset(temp, 0, 64);
					sprintf(temp, "\"client ID\":%d, IP: %d.%d.%d.%d, Port: %d\n",
					                   j,
					                   ip4_addr1(&(from.sin_addr.s_addr)),
					                   ip4_addr2(&(from.sin_addr.s_addr)),
					                   ip4_addr3(&(from.sin_addr.s_addr)),
					                   ip4_addr4(&(from.sin_addr.s_addr)),
					                   ntohs(from.sin_port));

					Command_SetPolling(1);
					UART_TSPT_SendStr(temp);
					Command_SetPolling(0);
#else
					UART_SendString("%d,CONNECT\n", j);
#endif
#ifdef CONFIG_8266_AT_CMD
				}else  if ((stTcp_recv_buf.recvMode) && (optval_tcp == SOCK_STREAM)){//??????
					int rcvRealLen;
					for(j=0; j<ATBM_CONN_MAX_CNT; j++){
						if((atbmLinkId[j] != NULL) && (atbmLinkId[j]->socket_num == i)){
							break;
						}
					}
#ifdef CONFIG_SPI_SLAVE_FUNC
					if (1)//j == SPI_USE_LINKID)
					{
						rcvRealLen = ATBM_CONN_RCV_SIZE;
					}else
#endif
					if(j >= ATBM_CONN_MAX_CNT){
						rcvRealLen = ATBM_CONN_RCV_SIZE;
					}else{
						hal_wait_for_mutex(&stTcp_recv_buf.recv_buf_mutex, HAL_SUSPEND);	
						rcvRealLen = ATBM_CONN_RCV_SIZE - stTcp_recv_buf.putLen[j];
						hal_release_mutex(&stTcp_recv_buf.recv_buf_mutex);		
					}

					rcvRealLen = (rcvRealLen > (ATBM_CONN_RCV_SIZE - ATBM_EXTERN_TRANS_HDR_LEN))?(ATBM_CONN_RCV_SIZE - ATBM_EXTERN_TRANS_HDR_LEN):rcvRealLen;

					ret = recvfrom(i, recvBuf + ATBM_EXTERN_TRANS_HDR_LEN, rcvRealLen, MSG_DONTWAIT, 
									(struct sockaddr *)&from, (socklen_t *)&fromlen);
					if(atbmConnSave[i-LWIP_SOCKET_OFFSET] == NULL){
						iot_printf("recvfrom err Conn!!!!!!!!!!!!!!\n");
						continue;
					}
					if(j >= ATBM_CONN_MAX_CNT){
						iot_printf("recvfrom err Link!!!!!!!!!!!!!!\n");
						continue;
					}

					if (ret == 0)
					{
						if(rcvRealLen != 0)
						{
							atbmconn_disconnect(NULL, j);
						}
						
						continue;
					}
					
					if(ret < 0){	//socket err
						atbmconn_disconnect(NULL, j);
						continue;
					}

					if(atbmConnSave[i-LWIP_SOCKET_OFFSET]->recv_callback){
						atbmConnSave[i-LWIP_SOCKET_OFFSET]->recv_callback((void *)atbmLinkId[j], recvBuf, ret);
					}
#endif
				}else {//recv mode  udp or tcp

					ret = recvfrom(i, recvBuf + ATBM_EXTERN_TRANS_HDR_LEN, ATBM_CONN_RCV_SIZE - ATBM_EXTERN_TRANS_HDR_LEN, MSG_DONTWAIT, 
									(struct sockaddr *)&from, (socklen_t *)&fromlen);

					if(atbmConnSave[i-LWIP_SOCKET_OFFSET] == NULL){
						iot_printf("recvfrom err Conn!!!!!!!!!!!!!!\n");
						continue;
					}
					
					for(j=0; j<ATBM_CONN_MAX_CNT; j++){
						if((atbmLinkId[j] != NULL) && (atbmLinkId[j]->socket_num == i)){
							//updata remote ip and port
							if(atbmLinkId[j]->type == ATBMCONN_UDP){
								atbmLinkId[j]->remote_ip = from.sin_addr.s_addr;	
								atbmLinkId[j]->remote_port = ntohs(from.sin_port); 
							}
							break;
						}
					}
					if(j >= ATBM_CONN_MAX_CNT){
						iot_printf("recvfrom err Link!!!!!!!!!!!!!!\n");
						continue;
					}
					
					if(ret <= 0){	//socket err
#ifndef CONFIG_8266_AT_CMD
						memset(temp, 0, 64);
						sprintf(temp, "\"client ID\":%d, ERR, disconnect\r\n", j);
						Command_SetPolling(1);
						UART_TSPT_SendStr(temp);
						Command_SetPolling(0);
#endif
						atbmconn_disconnect(NULL, j);
						continue;
					}

					if(atbmConnSave[i-LWIP_SOCKET_OFFSET]->recv_callback){
						atbmConnSave[i-LWIP_SOCKET_OFFSET]->recv_callback((void *)atbmLinkId[j], recvBuf, ret);
					}
				}
			}
		} 
	}
}

static FLASH_FUNC void atbmconn_recv_thread_create(void)
{
	if(atbmRecvThread){
		return;
	}
	atbmRecvThread = 1;
	sys_thread_new("atbmconn_recv",atbmconn_recv_thread_handle,(void *)NULL,CONFIG_TCPIP_APP_STK_SIZE * 2,CONFIG_TCPAPP_THREAD_PRIORITY);
}

FLASH_FUNC int atbmconn_max_conn_set(int max_conn)
{
	if((max_conn<1) || (max_conn>ATBM_CONN_MAX_CNT)){
		return -1;
	}else{
		atbm_server_max_conn = max_conn;
		return 0;
	}
}

FLASH_FUNC int atbmconn_max_conn_get(void)
{
	return atbm_server_max_conn;
}

FLASH_FUNC int atbmconn_through_mode_set(bool on)
{
	atbm_conn_through_mode = on;
	return 0;
}


FLASH_FUNC struct atbmconn *atbmconn_create_server(enum atbmconn_type type, int port, int linkId, u32 remote_ip, int remote_port)
{
	int  socket_s=-1, ret, i, j, linkCnt = -1;
	struct sockaddr_in serv;
	int optval;

	if(type == ATBMCONN_UDP){
		if(linkId < 0){
			for(j=0; j<ATBM_CONN_MAX_CNT; j++){
				if(atbmLinkId[j] == NULL || atbmLinkId[j]->type == ATBMCONN_INVALID){
					linkCnt = j;
					break;
				}
			}
		}else if(linkId < ATBM_CONN_MAX_CNT){
			linkCnt = linkId;	
			if(atbmLinkId[linkCnt] != NULL  && atbmLinkId[linkCnt]->type != ATBMCONN_INVALID){
#ifdef CONFIG_8266_AT_CMD
				UART_TSPT_SendStr("\nALREADY CONNECTED\n");
#else
				UART_TSPT_SendStr("ALREADY CONNECTED\n");
#endif
				ret = -1;
				return NULL;	
			}
		}else{
			iot_printf("linkid is err\n");
			ret = -1;
			return NULL;
		}

		if(linkCnt < 0){
			iot_printf("MAX CONNECT,close\n");
			ret = -1;
			return NULL;
		}
	}

	for(i=0; i<ATBM_SERVER_MAX_CNT; i++){
		if(atbmServer[i] == NULL){
			atbmServer[i] = malloc(sizeof(struct atbmconn));
			if(atbmServer[i] == NULL){
				iot_printf("malloc err\n");
				return NULL;
			}
			memset(atbmServer[i], 0, sizeof(struct atbmconn));
			break;
		}
	}
	if(i >= ATBM_SERVER_MAX_CNT){
		iot_printf("max atbm server cnt\n");
		return NULL;
	}
	
	memset(&serv, 0, sizeof(struct sockaddr_in));
	serv.sin_family = AF_INET;
	serv.sin_port = htons(port);
	serv.sin_addr.s_addr = htonl(INADDR_ANY);

	if(type == ATBMCONN_TCP){
		socket_s = socket(AF_INET, SOCK_STREAM, 0);
	}else if(type == ATBMCONN_UDP){
		socket_s = socket(AF_INET, SOCK_DGRAM, 0);		
	}else{
		iot_printf("error protocol type\n");
		ret = -1;
		goto END;
	}
	
	if(socket_s < 0){
		iot_printf("socket creat err, may max NUM_SOCKETS\n");
		ret = -1;
		goto END;		
	}

	FD_SET(socket_s, &fdAtbmConn);
	atbmServer[i]->type = type;
	atbmServer[i]->socket_num = socket_s;
	atbmServer[i]->local_port = port;
	atbmServer[i]->local_ip = 0;
	atbmServer[i]->server_conn = 1;
	atbmConnSave[socket_s-LWIP_SOCKET_OFFSET] = atbmServer[i];
	
	optval = 1;
	setsockopt(socket_s, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(int));
	ret = bind(socket_s, (struct sockaddr*)&serv, sizeof(struct sockaddr_in));
	if(ret < 0){
		iot_printf("bind port err\n");
		ret = -1;
		goto END;		
	}
#ifndef CONFIG_8266_AT_CMD
	iot_printf("atbmconn_create_server bind %d, socket:%d\n", port, socket_s);
#endif
	if(type == ATBMCONN_TCP){
		iot_printf("tcp server max conn:%d\n", atbm_server_max_conn);
		ret = listen(socket_s, atbm_server_max_conn);
		if(ret < 0){
			iot_printf("tcp listen err\n");
			ret = -1;
			goto END;			
		}
	}else if(type == ATBMCONN_UDP){
		if (atbmLinkId[linkCnt] == NULL)
		{
			atbmLinkId[linkCnt] = malloc(sizeof(struct atbmlink));
			if(atbmLinkId[linkCnt] == NULL){
				iot_printf("malloc err,close\n");
				ret = -1;
				goto END;
			}
		}
		memset(atbmLinkId[linkCnt], 0, sizeof(struct atbmlink));
		atbmLinkId[linkCnt]->type = ATBMCONN_UDP;
		atbmLinkId[linkCnt]->socket_num = socket_s;
		atbmLinkId[linkCnt]->remote_ip = remote_ip;
		atbmLinkId[linkCnt]->remote_port = remote_port;
		atbmLinkId[linkCnt]->local_port = port;	
		atbmLinkId[linkCnt]->client_server_flag = 1;
	}else{
		iot_printf("unsupport net type\n");
		ret = -1;
		goto END;
	}
	atbmconn_recv_thread_create();
	ret = 0;
END:
	if(ret < 0){
		free(atbmServer[i]);
		atbmServer[i] = NULL;
		if(socket_s >= LWIP_SOCKET_OFFSET){
			close(socket_s);
			FD_CLR(socket_s, &fdAtbmConn);
			atbmConnSave[socket_s-LWIP_SOCKET_OFFSET] = NULL;
		}
	}
	return atbmServer[i];
}


FLASH_FUNC int atbmconn_close_server(struct atbmconn *atbmconn, int port)
{
	int i,j,k;
	
	for(i=0; i<ATBM_SERVER_MAX_CNT; i++){
		if(atbmServer[i] != NULL){
			if(atbmconn == NULL){
				if(atbmServer[i]->local_port == port){
					break;
				}
			}else{
				if(atbmServer[i] == atbmconn){
					break;
				}
			}
		}
	}
	if(i >= ATBM_SERVER_MAX_CNT){
		return -1;
	}
	//release the client socket in the server
	for(j=LWIP_SOCKET_OFFSET; j<MEMP_NUM_NETCONN+LWIP_SOCKET_OFFSET; j++){
		if(atbmConnSave[j-LWIP_SOCKET_OFFSET]==atbmServer[i]){
			close(j);
			FD_CLR(j, &fdAtbmConn);
			atbmConnSave[j-LWIP_SOCKET_OFFSET] = NULL;
			for(k=0; k<ATBM_CONN_MAX_CNT; k++){
				if(atbmLinkId[k] != NULL && atbmLinkId[k]->type != ATBMCONN_INVALID){
					if(atbmLinkId[k]->socket_num == j){
						//free(atbmLinkId[k]);
						//atbmLinkId[k] = NULL;
						memset(atbmLinkId[k], 0, sizeof(struct atbmlink));
						atbmLinkId[k]->socket_num = -1;
					}
				}
			}
		}
	}
	
	free(atbmServer[i]);
	atbmServer[i] = NULL;
	return 0;
}

FLASH_FUNC void atbmconn_close_all_server(void)
{
	int i,j,k;
	
	for(i=0; i<ATBM_SERVER_MAX_CNT; i++){
		for(j=LWIP_SOCKET_OFFSET; j<MEMP_NUM_NETCONN+LWIP_SOCKET_OFFSET; j++){
			if(atbmConnSave[j-LWIP_SOCKET_OFFSET]==atbmServer[i]){
				close(j);
				FD_CLR(j, &fdAtbmConn);
				atbmConnSave[j-LWIP_SOCKET_OFFSET] = NULL;
				for(k=0; k<ATBM_CONN_MAX_CNT; k++){
					if(atbmLinkId[k] != NULL && atbmLinkId[k]->type != ATBMCONN_INVALID){
						if(atbmLinkId[k]->socket_num == j){
							//free(atbmLinkId[k]);
							//atbmLinkId[k] = NULL;
							memset(atbmLinkId[k], 0, sizeof(struct atbmlink));
							atbmLinkId[k]->socket_num = -1;
						}
					}
				}
			}
		}
		free(atbmServer[i]);
		atbmServer[i] = NULL;		
	}	
}
FLASH_FUNC int atbmconn_set_nodalay(int fd)
{
	int flag;
	//flag = fcntl(fd, F_GETFL, 0);
	//if (flag == -1) {
	//	iot_printf("fcntl GET failed\n");
	//	return -1;
	//}

	//if (fcntl(fd, F_SETFL, flag & (~O_NONBLOCK)) == -1) {
	//	iot_printf("fcntl SET failed\n");
	//	return -1;
	//}
	flag = 1;
	if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)) == -1) {
		iot_printf("setsockopt failed\n");
		return -1;
	}
	return 0;
}

FLASH_FUNC struct atbmconn *atbmconn_connect(u32 addr, int port, int linkId, int *result)
{
	struct atbmconn *atbmconn;
	int i, j, socket_s = -1, ret, linkCnt = -1;
	int optval;
    int optlen = sizeof(int);
    struct sockaddr_in serv;
	struct sockaddr_in local;
	struct timeval timeout;
	fd_set fdsw;
	int flag = 1;
	socklen_t addrLen = sizeof(struct sockaddr_in);

	if(linkId < 0){
		for(j=0; j<ATBM_CONN_MAX_CNT; j++){
			if(atbmLinkId[j] == NULL || atbmLinkId[j]->type == ATBMCONN_INVALID){
				linkCnt = j;
				break;
			}
		}
	}else if(linkId < ATBM_CONN_MAX_CNT){
		linkCnt = linkId;	
		if(atbmLinkId[linkCnt] != NULL && atbmLinkId[linkCnt]->type != ATBMCONN_INVALID){
#ifdef CONFIG_8266_AT_CMD
			UART_TSPT_SendStr("\nALREADY CONNECTED\n\nERROR\n");
			if (result)
				*result = -2;
#else
			UART_TSPT_SendStr("ALREADY CONNECTED\n");
#endif
			ret = -1;
			return NULL;	
		}
	}else{
		iot_printf("linkid is err\n");
		ret = -1;
		return NULL;
	}

	if(linkCnt < 0){
		iot_printf("MAX CONNECT,close\n");
		ret = -1;
		return NULL;
	}

	atbmconn = malloc(sizeof(struct atbmconn));
	if(atbmconn == NULL){
		iot_printf("malloc err\n");
		return NULL;
	}
	memset(atbmconn, 0, sizeof(struct atbmconn));
	
	serv.sin_family = AF_INET;
	serv.sin_port = htons(port);
	serv.sin_addr.s_addr = addr;	
	
	socket_s = socket(AF_INET, SOCK_STREAM, 0);
	if(socket_s < 0){
		ret = -1;
		iot_printf("socket err\n");
		goto END;
	}
	iot_printf("client socket fd:%d\n", socket_s);

#ifdef CONFIG_8266_AT_CMD
	optval = 0;
	ret = ioctlsocket(socket_s, FIONBIO, &optval);
	if(ret < 0){
		ret = -1;
		iot_printf("ioctlsocket err\n");
		goto END;
	}

	ret = atbmconn_set_nodalay(socket_s);
	if(ret < 0){
		ret = -1;
		iot_printf("ioctlsocket err nodelay\n");
		goto END;
	}
#else
	optval = 1;
	ret = ioctlsocket(socket_s, FIONBIO, &optval);
	if(ret < 0){
		ret = -1;
		iot_printf("ioctlsocket err\n");
		goto END;
	}
#endif
	
	ret = connect(socket_s, (struct sockaddr*)&serv, sizeof(struct sockaddr_in));
	if(ret < 0){
		timeout.tv_sec = ATBM_CONN_MAX_TIME;
		timeout.tv_usec = 0;
		FD_ZERO(&fdsw);
		FD_SET(socket_s, &fdsw);
		ret = select(socket_s+1, NULL, &fdsw, NULL, &timeout);
		if(ret > 0){
			if(!FD_ISSET(socket_s, &fdsw)){
				ret = -1;
				goto END;				
			}
		}else{
			ret = -1;
			goto END;
		}
	}

	ret = getsockname(socket_s, (struct sockaddr*)&local, &addrLen);
	if(ret < 0){
		ret = -1;
		iot_printf("getsockname err\n");
		goto END;
	}
	
	FD_SET(socket_s, &fdAtbmConn);
	//setsockopt(socket_s, IPPROTO_TCP, TCP_KEEPIDLE, &optval, optlen);

	atbmconn->type = ATBMCONN_TCP;
	atbmconn->socket_num = socket_s;
	atbmconn->local_ip = local.sin_addr.s_addr;
	atbmconn->local_port = ntohs(local.sin_port);
	atbmConnSave[socket_s-LWIP_SOCKET_OFFSET] = atbmconn;

	if (atbmLinkId[linkCnt] == NULL)
	{
		atbmLinkId[linkCnt] = malloc(sizeof(struct atbmlink));
		if(atbmLinkId[linkCnt] == NULL){
			iot_printf("malloc err,close\n");
			ret = -1;
			goto END;
		}
	}
	memset(atbmLinkId[linkCnt], 0, sizeof(struct atbmlink));
	atbmLinkId[linkCnt]->type = ATBMCONN_TCP;
	atbmLinkId[linkCnt]->socket_num = socket_s;	
	atbmLinkId[linkCnt]->remote_ip = addr;
	atbmLinkId[linkCnt]->remote_port = port;
    atbmLinkId[linkCnt]->local_port = ntohs(local.sin_port);	
	atbmLinkId[linkCnt]->client_server_flag = 0;
	
	atbmconn_recv_thread_create();
	ret = 0;

END:
	if(ret < 0){
		iot_printf("connect failed \n");
		free(atbmconn);
		atbmconn = NULL;
		if(socket_s >= LWIP_SOCKET_OFFSET){
			closesocket(socket_s);
			FD_CLR(socket_s, &fdAtbmConn);
			atbmConnSave[socket_s-LWIP_SOCKET_OFFSET] = NULL;
		}
	}

	return atbmconn;
}

FLASH_FUNC void atbmconn_disconnect(struct atbmconn *atbmconn, int linkId)
{
	int i, socket, linkCnt = -1;
	struct atbmlink_ATCmdInfo link_ATCmdInfo;

	if(atbmconn == NULL){
		if(linkId < 0 || linkId >= ATBM_CONN_MAX_CNT){
			return;
		}
		if(atbmLinkId[linkId] == NULL	|| atbmLinkId[linkId]->type == ATBMCONN_INVALID){
			return;
		}
		linkCnt = linkId;
	}else{
		for(i=0; i<ATBM_SERVER_MAX_CNT; i++){
			if(atbmLinkId[i] != NULL && atbmLinkId[i]->type != ATBMCONN_INVALID){
				if(atbmconn->socket_num == atbmLinkId[i]->socket_num){
					break;
				}
			}
		}
		if(i >= ATBM_SERVER_MAX_CNT){
			return;
		}
		linkCnt = i;
	}

	socket = atbmLinkId[linkId]->socket_num;
	if (socket >= 0)
	{
		closesocket(socket);
		FD_CLR(socket, &fdAtbmConn);
	}

	if((socket >= 0) && atbmConnSave[socket-LWIP_SOCKET_OFFSET] != NULL && atbmConnSave[socket-LWIP_SOCKET_OFFSET]->disconnect_callback){
		atbmConnSave[socket-LWIP_SOCKET_OFFSET]->disconnect_callback((void *)atbmLinkId[linkId], 0);
	}

	link_ATCmdInfo.linkId = linkId;
	link_ATCmdInfo.type	=	atbmLinkId[linkId]->type;
	link_ATCmdInfo.remote_ip	= atbmLinkId[linkId]->remote_ip;
	link_ATCmdInfo.remote_port	= atbmLinkId[linkId]->remote_port;
	link_ATCmdInfo.local_port	= atbmLinkId[linkId]->local_port;

	if(atbmLinkId[linkId]->type == ATBMCONN_UDP){
		for(i=0; i<ATBM_SERVER_MAX_CNT; i++){
			if(atbmServer[i] == NULL){
				continue;
			}
			if(atbmServer[i]->socket_num == socket){
				free(atbmServer[i]);
				atbmServer[i] = NULL;
			}
		}
	}else{ //as server, only dec client_cnt
		if((socket >= 0)&& atbmConnSave[socket-LWIP_SOCKET_OFFSET] != NULL && atbmConnSave[socket-LWIP_SOCKET_OFFSET]->server_conn){
			if(atbmConnSave[socket-LWIP_SOCKET_OFFSET]->client_cnt > 0){
				atbmConnSave[socket-LWIP_SOCKET_OFFSET]->client_cnt --;
			}			
		}else{//as client free atbmConn
			if ((socket >= 0)&& atbmConnSave[socket-LWIP_SOCKET_OFFSET] != NULL)
				free(atbmConnSave[socket-LWIP_SOCKET_OFFSET]);
		}
	}
	atbmConnSave[socket-LWIP_SOCKET_OFFSET] = NULL;
	//free(atbmLinkId[linkId]);
	//atbmLinkId[linkId] = NULL;
	memset(atbmLinkId[linkId], 0, sizeof(struct atbmlink));
	atbmLinkId[linkId]->socket_num = -1;

	if (atbm_conn_through_mode)
	{
		struct atbmconn *atbmconn_reconnect;
		if (link_ATCmdInfo.type == ATBMCONN_TCP)
		{
			while((atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok()) != TRUE)
			{
				hal_sleep(100);
			}
			do{
				hal_sleep(10);
				atbmconn_reconnect = atbmconn_connect(link_ATCmdInfo.remote_ip, link_ATCmdInfo.remote_port, link_ATCmdInfo.linkId, NULL);
				if(atbmconn_reconnect == NULL){
					DBG_Printf("retry atbmconn_connect TCP [%d]%s,%d\n", link_ATCmdInfo.linkId, inet_ntoa(*(struct in_addr*)&link_ATCmdInfo.remote_ip), link_ATCmdInfo.remote_port);	
				}else
				{
					break;
				}
			}while(atbm_conn_through_mode);
#ifdef CONFIG_8266_AT_CMD
			atbmconn_regist_recv_cb(atbmconn_reconnect, at_TcpUdpClient_recv_cb);
#else
			atbmconn_regist_recv_cb(atbmconn_reconnect, at_tcpclient_recv_cb);
#endif
		}
		if (link_ATCmdInfo.type == ATBMCONN_UDP)
		{			
			while((atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok()) != TRUE)
			{
				hal_sleep(100);
			}
			do{
				hal_sleep(10);
				atbmconn_reconnect = atbmconn_create_server(ATBMCONN_UDP, link_ATCmdInfo.local_port, link_ATCmdInfo.linkId, 
					link_ATCmdInfo.remote_ip, link_ATCmdInfo.remote_port);
				if(atbmconn_reconnect == NULL){
					DBG_Printf("retry atbmconn_connect UDP [%d]%s,%d\n", link_ATCmdInfo.linkId, inet_ntoa(*(struct in_addr*)&link_ATCmdInfo.remote_ip), link_ATCmdInfo.remote_port);	
				}else
				{
					break;
				}
			}while(atbm_conn_through_mode);
#ifdef CONFIG_8266_AT_CMD
			atbmconn_regist_recv_cb(atbmconn_reconnect, at_TcpUdpClient_recv_cb);
#else
			atbmconn_regist_recv_cb(atbmconn_reconnect, at_tcpclient_recv_cb);
#endif
		}
	}
#ifdef CONFIG_8266_AT_CMD
	if (!atbm_conn_through_mode)
	{
		UART_SendString("\n%d,CLOSED\n", linkId);
	}
#endif
}

FLASH_FUNC void atbmconn_disconnect_pre(struct atbmconn *atbmconn, int linkId)
{
	int i, socket, linkCnt = -1;

	if(atbmconn == NULL){
		if(linkId < 0 || linkId >= ATBM_CONN_MAX_CNT){
			return;
		}
		if(atbmLinkId[linkId] == NULL	|| atbmLinkId[linkId]->type == ATBMCONN_INVALID){
			return;
		}
		linkCnt = linkId;
	}else{
		for(i=0; i<ATBM_SERVER_MAX_CNT; i++){
			if(atbmLinkId[i] != NULL && atbmLinkId[i]->type != ATBMCONN_INVALID){
				if(atbmconn->socket_num == atbmLinkId[i]->socket_num){
					break;
				}
			}
		}
		if(i >= ATBM_SERVER_MAX_CNT){
			return;
		}
		linkCnt = i;
	}

	socket = atbmLinkId[linkId]->socket_num;
	if (socket >= 0)
	{
		closesocket(socket);
	}
	{
		int retry_cnt = 1000;
		while((atbmLinkId[linkId] != NULL) && (atbmLinkId[linkId]->type != ATBMCONN_INVALID))
		{
			hal_sleep(10);
			if(--retry_cnt == 0)
				break;
		}
	}
}

FLASH_FUNC int atbmconn_select_send(int linkId,char *pdata, u16 len)
{
	int retryCount = 3;
	int ret=0;
	int sock;
	fd_set fdsr, exception;
	struct timeval timeout;
	struct sockaddr_in remote;
	socklen_t remote_len = sizeof(struct sockaddr_in);

	if(linkId<0 || linkId>=ATBM_CONN_MAX_CNT){
		return -1;
	}
	
	if(atbmLinkId[linkId] == NULL || atbmLinkId[linkId]->type == ATBMCONN_INVALID){
		return -1;
	}
	if (atbmLinkId[linkId]->type != ATBMCONN_UDP && atbmLinkId[linkId]->type != ATBMCONN_TCP)
	{
		return -1;
	}
	sock = atbmLinkId[linkId]->socket_num;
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
			if(atbmLinkId[linkId]->type == ATBMCONN_UDP){
				remote.sin_family = AF_INET;
				remote.sin_port = htons(atbmLinkId[linkId]->remote_port);
				remote.sin_addr.s_addr = atbmLinkId[linkId]->remote_ip;
				ret = sendto(sock, pdata, len, MSG_DONTWAIT, (struct sockaddr*)&remote, remote_len);		
			}else if(atbmLinkId[linkId]->type == ATBMCONN_TCP){
#ifdef CONFIG_8266_AT_CMD
				ret = send(sock, pdata, len, 0);
#else
				ret = send(sock, pdata, len, MSG_DONTWAIT);
#endif
			}
			break;
		}
	}
	return ret;
}
FLASH_FUNC int atbmconn_send(int linkId, char *pdata, u16 len)
{
	int ret;
	struct sockaddr_in remote;
	socklen_t remote_len = sizeof(struct sockaddr_in);

	if(linkId<0 || linkId>=ATBM_CONN_MAX_CNT){
		return -1;
	}
	
	if(atbmLinkId[linkId] == NULL || atbmLinkId[linkId]->type == ATBMCONN_INVALID){
		return -1;
	}
	if(atbmLinkId[linkId]->type == ATBMCONN_UDP){
		remote.sin_family = AF_INET;
		remote.sin_port = htons(atbmLinkId[linkId]->remote_port);
		remote.sin_addr.s_addr = atbmLinkId[linkId]->remote_ip;
		ret = sendto(atbmLinkId[linkId]->socket_num, pdata, len, MSG_DONTWAIT, (struct sockaddr*)&remote, remote_len);		
	}else if(atbmLinkId[linkId]->type == ATBMCONN_TCP){
		ret = send(atbmLinkId[linkId]->socket_num, pdata, len, MSG_DONTWAIT);
	}else{
		ret = -1;
	}
	return ret;
}

struct atbmlink *atbmconn_link_status(int linkId)
{
	if(linkId<0 || linkId>=ATBM_CONN_MAX_CNT){
		return NULL;
	}	
	return atbmLinkId[linkId];
}

int atbmconn_get_link_id(struct atbmlink *atbmlink)
{
	int i;
	
	for(i=0; i<ATBM_CONN_MAX_CNT; i++){
		if((atbmLinkId[i]!=NULL) && (atbmLinkId[i]==atbmlink)){
			break;
		}
	}
	if(i >= ATBM_CONN_MAX_CNT){
		return -1;
	}
	return i;
}

void atbmconn_wait_recv_thread_exit(void)
{
	int validsock = 0, i;
	int retry =100;
	for(i=LWIP_SOCKET_OFFSET; i<MEMP_NUM_NETCONN+LWIP_SOCKET_OFFSET; i++){
		if(FD_ISSET(i, &fdAtbmConn)){
			validsock ++;
		}
	}
	
	if(validsock == 0){ 	//realse the thread
		while(atbmRecvThread != 0)
		{
			hal_sleep(10);
			if (retry-- == 0)
				break;
		}
	}
	return;
}


