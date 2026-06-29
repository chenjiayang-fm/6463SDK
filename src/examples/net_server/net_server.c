/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "hal.h"
#include "tcp.h"
#include "os_api.h"
#include "debug.h"
#include "app_wifi.h"
#include "net_server.h"
#include "uart/uart.h"
#ifdef LWIP_2_1_2
#include "lwip/priv/sockets_priv.h"
#endif  //LWIP_2_1_2
#include "app_flash_param.h"
#include "atbm_wifi_driver_api_export.h"

#define TCP_CONN_MAX_TIME  (10)

extern mutex_t socket_mutex;
static fd_set rfds;

static DTCM_ZI bool b_net_server_init=0;

DTCM_ZI static net_recv_callback socket_callback_func[NUM_SOCKETS];
DTCM_ZI static net_recv_callback socket_callback_func_reg[NUM_SOCKETS];

DTCM_ZI static net_close_callback socket_close_callback_func[NUM_SOCKETS];
DTCM_ZI static net_close_callback socket_close_callback_func_reg[NUM_SOCKETS];
DTCM_ZI static bool	socket_close_enable[NUM_SOCKETS];
extern void lwip_force_select_stop(int socket);

FLASH_FUNC int net_register_socket_callback(int socket_num,net_recv_callback func,net_close_callback closefunc)
{
	if((socket_num >= MEMP_NUM_NETCONN) ||(socket_num <0)){
		p_err("reg sock_cb err s=[%d]\n",socket_num);
		return -1;
	}
	//iot_printf("register_socket_callback %d\n",socket_num);
	socket_callback_func[socket_num] = func;
	socket_close_callback_func[socket_num] = closefunc;
	socket_close_enable[socket_num] = 0;
	
	return 0;
}

FLASH_FUNC int net_register_socket_close(int socket_num)
{
	if((socket_num >= MEMP_NUM_NETCONN) ||(socket_num <0)){
		p_err("reg sock_cb err s=[%d]\n",socket_num);
		return -1;
	}
	if(socket_callback_func[socket_num] != NULL)
		socket_close_enable[socket_num] = 1;
	
	return 0;
}

FLASH_FUNC int net_recv_socket_callback(int socket_num,char * buffer, int len)
{
	if(socket_callback_func[socket_num] != NULL){
		return socket_callback_func[socket_num](socket_num,buffer,len);  
	}
	else {		
		//p_err("sock_cb err s=[%d]\n",socket_num);
		return 0;
	}
}

FLASH_FUNC int close_socket(int socket_num)
{
	struct lwip_sock *sock;
	int ret;
	p_dbg_enter;
	sock = get_socket(socket_num);

	if (!sock || !sock->conn)
	{
	    UART_TSPT_SendStr("close_socket err1\n");
		return  - 1;
	} 
	/*
	if (sock->conn->state != NETCONN_CONNECT)
	{
		if(socket_close_callback_func[socket_num] != NULL){
			socket_close_callback_func[socket_num](socket_num);
			net_register_socket_callback(socket_num,NULL,NULL);
		}
		UART_TSPT_SendStr("close_socket err2\n");
		return  - 1;
	}*/
	mutex_lock(&socket_mutex);
	//shutdown(socket_num, 0);
	ret = lwip_close(socket_num);
	if (ret ==  - 1){
		UART_TSPT_SendStr("close_socket err4\n");
	}
	if (FD_ISSET(socket_num, &rfds))
		FD_CLR(socket_num, &rfds);
	
	if(socket_close_callback_func[socket_num] != NULL){
		socket_close_callback_func[socket_num](socket_num);  
	}
	net_register_socket_callback(socket_num,NULL,NULL);
	shutdown(socket_num, 0);
	ret = closesocket(socket_num);
	//if (ret ==  - 1){
	//	p_err("close_socket err4:%d\n", ret);
	//}
	if (FD_ISSET(socket_num, &rfds))
		FD_CLR(socket_num, &rfds);
	
	socket_close_enable[socket_num] = 0;
	mutex_unlock(&socket_mutex);
	p_dbg_exit;
	return ret;
}

//
//used socket select thread must create by sys_thread_new,can't used other function to create
//
FLASH_FUNC void net_recv_thread(void *arg)
{
	int i, size, retval, select_size, fd_cnt;
	struct lwip_sock *sock;
	char *net_rcv_buff;
	struct timeval tv;
	u32 low_power = (u32)arg;

	iot_printf("net_recv_thread++, low_power:%d\n", low_power);
	net_rcv_buff = (char*)malloc(NET_SERVER_RCV_SIZE+1);
	while (1)
	{
		fd_cnt = 0;
		mutex_lock(&socket_mutex);
		FD_ZERO(&rfds);  //~{C?4NQ-;76<R*Ge?U</:O#,7qTr2;D\<l2b5=ChJv7{1d;/~}
		for (i = 0; i < MEMP_NUM_NETCONN; i++)
		{
			sock = get_socket(i);
			/*socket~{9X1U:M=SJU9X1UTr2;D\=SJU~}*/
			if (sock && sock->conn && sock->conn->recvmbox)
			{
				if (socket_callback_func[i] != NULL){
					FD_SET(i, &rfds);
					fd_cnt++;
				}
			}
		}
		mutex_unlock(&socket_mutex);

		//~{Hg9{3,J1#,EP6O~}socket~{JG7q4fTZ~}
		 for (i = 0; i < MEMP_NUM_NETCONN; i++)
		{
			
			if(socket_callback_func[i] != NULL){				
				
				if(socket_close_enable[i])
				{		
					//UART_TSPT_SendStr("socket_close_callback_func1\n");
					close_socket(i);
					fd_cnt--;
					continue;						
				}
				
				sock = get_socket(i);
				if((sock!=NULL)&&(sock->conn)&&(sock->conn->pcb.tcp))
				{   
					if(sock->conn->pcb.tcp->state == CLOSED)
					{
						//UART_TSPT_SendStr("socket_close_callback_func3\n");
						close_socket(i);
						fd_cnt--;
					}
				}
				else
				{
					//UART_TSPT_SendStr("socket_close_callback_func2\n");
					mutex_lock(&socket_mutex);
					if(socket_close_callback_func[i] != NULL){
						socket_close_callback_func[i](i);
					}
					net_register_socket_callback(i,NULL,NULL);
					mutex_unlock(&socket_mutex);
				}
			}
		}

		if (fd_cnt == 0){
			break;
		}

		//iot_printf("fd_bits %x\n",rfds.fd_bits[0]);

		select_size = MEMP_NUM_NETCONN;
		if (low_power)
		{
			tv.tv_sec = 100;
		}
		else
		{
			tv.tv_sec = 5;
		}
		tv.tv_usec = 0;
		//iot_printf("select++ %d ms fd_bits %x\n",hal_time_get(),rfds.fd_bits[0]);
		retval = select(select_size, &rfds, NULL, NULL, &tv);
		//iot_printf("select-- %d ms\n",hal_time_get());
		if ((retval ==  -1) || (retval == 0))
		{
			sleep(200);
		}
		else
		{
			if (retval)
			{
				for (i = 0; i < select_size; i++)
				{
					if (FD_ISSET(i, &rfds))
					{
						//struct sockaddr remote_addr;

						mutex_lock(&socket_mutex);						
						size = recv(i, net_rcv_buff, NET_SERVER_RCV_SIZE, MSG_DONTWAIT);
						//iot_printf("net_rcv_buff %s",net_rcv_buff);
						mutex_unlock(&socket_mutex);
						if (size ==  - 1)
						{
							if (errno == EWOULDBLOCK || errno == ENOMEM /* ||errno == EINTR*/)
							{
								p_err("tcp_recv err:%d,%d\n", i, errno);
								sleep(10);
							}
							else
							{
								p_err("tcp_recv fatal err:%d,%d\n", i, errno);
								close_socket(i);
							}
							continue;
						}
						/*~{4z1mA,=SRQ>-9X1U~}*/
						if (size == 0)
						{
							if (errno != 0)	{
								close_socket(i);
							}
							else {
								p_err("rcv 0 byte?\n");
							}
							continue;
						}

						net_rcv_buff[size] = '\0';
						//iot_printf("socket_callback %d ms\n",os_time_get());
						if(net_recv_socket_callback(i,net_rcv_buff, size) != 0){
							iot_printf("recv_socket_callback %d",i);
							//UART_TSPT_SendStr("recv_socket_callback\n");
							//s = i;
							//close_socket(i);
						}
						
					} //end of if(FD_ISSET(i,&rfds))
				} //end of for(i = 0; i < select_size; i++)
			}
		}
	}
	os_free(net_rcv_buff);
	iot_printf("no socket in use, just close recv thread\n");
	b_net_server_init = 0;
	hal_destroy_thread(NULL);
}


FLASH_FUNC void net_server_accept_thread(void *arg)
{
	int socket_s = (int)arg;
	int socket_id, size;
	struct sockaddr addr;
	
	while(1)
	{
		size = sizeof(struct sockaddr);
		socket_id = accept(socket_s, &addr, (socklen_t*)&size);
		if(socket_id == -1)
		{
			iot_printf("accept err1");
			sleep(300);
			continue;
		}
		//iot_printf("accept+1 %d ms\n",os_time_get());
		mutex_lock(&socket_mutex);
		net_register_socket_callback(socket_id,socket_callback_func_reg[socket_s],socket_close_callback_func_reg[socket_s]);
		mutex_unlock(&socket_mutex);			
	}
	//hal_destroy_thread(NULL);
}
//
//used socket thread must create by sys_thread_new,can't used other function to create
//
extern FLASH_FUNC void net_recv_thread(void *arg);
/*
demo code ,usb lwip socket to setup tcp serverr
*/
FLASH_FUNC void tcp_server_init_socket(u16 port,u32 ip, net_recv_callback func, net_close_callback close_func)
{
	int  socket_s, err;
	struct sockaddr_in serv;

	memset(&serv, 0, sizeof(struct sockaddr_in));	

	serv.sin_family = AF_INET;
	serv.sin_port = htons(port);	
	serv.sin_addr.s_addr = htonl(ip); // htons(INADDR_ANY);

	mutex_lock(&socket_mutex);		
	socket_s = socket(AF_INET, SOCK_STREAM, 0);
	if((socket_s == -1)||( socket_s>=NUM_SOCKETS))
	{
		iot_printf("%s err1,port %d sock %d", __FUNCTION__,port,socket_s);
		mutex_unlock(&socket_mutex);
		return;
	}
	err = bind(socket_s, (struct sockaddr*)&serv, sizeof(struct sockaddr_in));
	if(err == -1)
	{
		iot_printf("%s err2,port %d", __FUNCTION__,port);
		socket_callback_func_reg[socket_s] = NULL;
		socket_close_callback_func_reg[socket_s] = NULL;
		lwip_close(socket_s);
		mutex_unlock(&socket_mutex);
		return;
	}
	err = listen(socket_s, 4);
	if(err == -1)
	{
		iot_printf("%s err3,port %d", __FUNCTION__,port);
		socket_callback_func_reg[socket_s] = NULL;
		socket_close_callback_func_reg[socket_s] = NULL;
		mutex_unlock(&socket_mutex);
		return;
	}
	socket_callback_func_reg[socket_s] = func;
	socket_close_callback_func_reg[socket_s] = close_func;
	socket_close_enable[socket_s] = 0;
	mutex_unlock(&socket_mutex);	
	
	//
	//used socket thread must create by sys_thread_new,can't used other function to create
	//
	sys_thread_new("accept", net_server_accept_thread, (void*)socket_s,CONFIG_NET_REC_STK_SIZE,CONFIG_TCPAPP_THREAD_PRIORITY);
	
	net_server_init_socket(0);

}

/*
demo code ,usb lwip socket to setup tcp client
*/
FLASH_FUNC int tcp_client_init_socket(u16 port,u32 ip, net_recv_callback func, net_close_callback close_func, u8 low_power)
{
	int socket_s, ret, optval, i;
	u8 cur_beacon_itvl_save;
	u8 connect_err = 0;
	BOOL bKeepAlive = TRUE;
	int keepalive_idle = 60; //first time send tcp keepalive
	int keepalive_intvl = 60; //send tcp keepalive interval
	int keepalive_cnt = 3; //send tcp keepalive max count
	struct sockaddr_in serv;
	struct sockaddr_in local;
	struct timeval timeout;
	fd_set fdsw;
	socklen_t addrLen = sizeof(struct sockaddr_in);

	//UART_TSPT_SendStr("tcp_client_init_socket\n");
	memset(&serv, 0, sizeof(struct sockaddr_in));
	serv.sin_family = AF_INET;
	serv.sin_port = htons(port);
	serv.sin_addr.s_addr = htonl(ip); // htons(INADDR_ANY);
	//UART_TSPT_SendStr("socket +++++\n");
	mutex_lock(&socket_mutex);

	//UART_TSPT_SendStr("socket ------\n");
	socket_s = socket(AF_INET, SOCK_STREAM, 0);
	if ((socket_s == -1)||( socket_s>=NUM_SOCKETS)){
		iot_printf("socket fail ------");
		mutex_unlock(&socket_mutex);
		return -1;
	}
	iot_printf("socket_s = %d\n",socket_s);
	//UART_TSPT_SendStr("socket OK +++++\n");

	//UART_TSPT_SendStr("socket non block------\n");
	optval = 1;
	ret = ioctlsocket(socket_s, FIONBIO, &optval);
	if (ret < 0){
		iot_printf("ioctlsocket err\n");
		goto release_socket;
	}
	//UART_TSPT_SendStr("socket non block OK ------\n");

	if (!low_power){
		if (setsockopt(socket_s,SOL_SOCKET,SO_KEEPALIVE,(void *)&bKeepAlive,sizeof(bKeepAlive))){
			iot_printf("setsockopt err\n");
		}
	}

	setsockopt(socket_s,SOL_SOCKET,SO_KEEPALIVE,(void *)&bKeepAlive,sizeof(bKeepAlive));
	setsockopt(socket_s,IPPROTO_TCP,TCP_KEEPIDLE,(void *)&keepalive_idle,sizeof(keepalive_idle));
	setsockopt(socket_s,IPPROTO_TCP,TCP_KEEPINTVL,(void *)&keepalive_intvl,sizeof(keepalive_intvl));
	setsockopt(socket_s,IPPROTO_TCP,TCP_KEEPCNT,(void *)&keepalive_cnt,sizeof(keepalive_cnt));

	cur_beacon_itvl_save = iot_boot_volatile_sect.wifi_param.beacon_listen_intvl;
	if (cur_beacon_itvl_save > 1){
		atbm_wifi_set_BcnListenIntvl(1);
	}

	iot_printf("tcp_client_init_socket %d port %d,ip%x,low_power %d\n",socket_s,serv.sin_port,serv.sin_addr.s_addr,low_power);
	ret = connect(socket_s, (struct sockaddr*)&serv, sizeof(struct sockaddr_in));
	if (ret < 0){
		iot_printf("first connect fail. retry...\n");
		timeout.tv_sec = TCP_CONN_MAX_TIME;
		timeout.tv_usec = 0;
		FD_ZERO(&fdsw);
		FD_SET(socket_s, &fdsw);
		ret = select(socket_s+1, NULL, &fdsw, NULL, &timeout);
		if (ret > 0){
			if (!FD_ISSET(socket_s, &fdsw)){
				iot_printf("connect fail\n");
				connect_err = 1;
			}
		}
		else {
			iot_printf("connect fail\n");
			connect_err = 1;
		}
	}

	for (i = 0; i < MEMP_NUM_NETCONN; i++){
		if (FD_ISSET(i, &rfds)){
			lwip_force_select_stop(i);
		}
	}

	//During socket connection, if listen intvl was changed, no need to update wifi_set_BcnListenIntvl
	if (iot_boot_volatile_sect.wifi_param.beacon_listen_intvl
		&& (iot_boot_volatile_sect.wifi_param.beacon_listen_intvl == cur_beacon_itvl_save)){
		atbm_wifi_set_BcnListenIntvl(cur_beacon_itvl_save);
	}

	//Cannot delete
	ret = getsockname(socket_s, (struct sockaddr*)&local, &addrLen);
	if (ret < 0){
		iot_printf("getsockname err\n");
		connect_err = 1;
	}

	if (connect_err){
		iot_printf("tcp_client_init_socket fail\n");
		goto release_socket;
	}

	//UART_TSPT_SendStr("socket block------\n");
	optval = 0;
	ret = ioctlsocket(socket_s, FIONBIO, &optval);
	if (ret < 0){
		iot_printf("ioctlsocket block err\n");
		goto release_socket;
	}
	//UART_TSPT_SendStr("socket block OK ------\n");

	//UART_TSPT_SendStr("connect OK ++++\n");
	socket_callback_func[socket_s] = func;
	socket_close_callback_func[socket_s] = close_func;
	socket_close_enable[socket_s] = 0;
	mutex_unlock(&socket_mutex);

	net_server_init_socket(low_power);

	return socket_s;

release_socket:
	lwip_close(socket_s);
	socket_callback_func_reg[socket_s] = NULL;
	socket_close_callback_func_reg[socket_s] = NULL;
	mutex_unlock(&socket_mutex);
	return -1;
}

/*
demo code ,usb lwip socket to setup web server
*/
FLASH_FUNC void net_server_init_socket(u8 low_power)
{
	//net server thread just need create once
	if(b_net_server_init == 1)
	{
		iot_printf("net server thread just need create once\n");
		return;

	}
	b_net_server_init = 1;
	//
	//used socket thread must create by sys_thread_new,can't used other function to create
	//
	sys_thread_new("rxthread",net_recv_thread,(void *)((u32)low_power),CONFIG_TCPIP_APP_STK_SIZE ,CONFIG_TCPAPP_THREAD_PRIORITY);
}


