/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#ifndef __NET_SERVER_H__
#define __NET_SERVER_H__

#define NET_SERVER_RCV_SIZE 1600
typedef int (*net_recv_callback)(int sock_num, char * packet ,int packetlength);
typedef int (*net_close_callback)(int sock_num);
/*register socket rx frame call back func,the call back func return  != 0 will close the socket auto in the socket rx thread */
FLASH_FUNC int net_register_socket_callback(int socket_num,net_recv_callback func,net_close_callback close_func);
/*
demo code ,usb lwip socket to setup tcp server
this func will call net_register_socket_callback
register socket rx frame call back func,if the call back func return ( != 0) , will close the socket auto in the socket rx thread 
*/
FLASH_FUNC void tcp_server_init_socket(u16 port,u32 ip, net_recv_callback func,net_close_callback close_func);
FLASH_FUNC int tcp_client_init_socket(u16 port,u32 ip, net_recv_callback func, net_close_callback close_func, u8 low_power);

FLASH_FUNC int net_register_socket_close(int socket_num);
FLASH_FUNC void net_server_init_socket(u8 low_power);
int close_socket(int socket_num);

#endif //__NET_SERVER_H__
