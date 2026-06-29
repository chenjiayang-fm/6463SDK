/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6441 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include <netif.h>
#include "cli.h"
#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "hal.h"
#include "app_flash_param.h"


#undef USED_SOCKET
//tftp packet
struct tftp_package
{
	unsigned short optcode;				/*packet type*/
	union
	{
		unsigned short blocknum;		/*block # */
		unsigned short errcode;			/*error code*/
	}u;
	unsigned char data[0];				/*data or error string*/

}__packed;


#define TFTP_PORT 69 /*Well known TFTP port # */
#define TIMEOUT 5000UL  /*Millisecs to timeout for lost pkt*/


#define TIMEOUT_COUNT 10 /*# of timeouts before giving up*/

#define TFTP_BLOCKSIZE 512 // data segment size



#define TFTP_HEADSIZE (4)

/*Tftp send/recv MTU size*/
#define TFTP_SEGSIZE (TFTP_BLOCKSIZE + TFTP_HEADSIZE)

/*
 *TFTP operations
 */
#define TFTP_RRQ	 1
#define TFTP_WRQ 	 2
#define TFTP_DATA 	 3
#define TFTP_ACK 	 4
#define TFTP_ERROR 	 5
#define TFTP_OACK	 6

static unsigned long TftpTimeoutMSecs = TIMEOUT;
//static int TftpTimeoutCountMax = TIMEOUT_COUNT;

//static struct sockaddr_in tmpaddr; 	// inaddr for RECV
/*
 *TFTP state
 */
#define STATE_RRQ 			1
#define STATE_DATA 	 		2
#define STATE_TOO_LARGE 	3
#define STATE_BAD_MAGIC 	4
#define STATE_OACK 			5

/*
 *TFTP error code
 */

enum{
	TFTP_ERR_UNDEFINED 				= 0,
	TFTP_ERR_FILE_NOT_FOUND 		= 1,
	TFTP_ERR_ACCESS_DENIED			= 2,
	TFTP_ERR_DISK_FULL				= 3,
	TFTP_ERR_UNEXPECTED_OPCODE 		= 4,
	TFTP_ERR_UNKNOWN_TRANSFER_ID	= 5,
	TFTP_ERR_FILE_ALREADY_EXISTS	= 6,
};

#define MAX_LEN 128


struct tftp_s {
	/*
	 *tftp send/recv buf
	 */
	unsigned char TftpSendBuf[TFTP_SEGSIZE];
	/*
	 *tftp send/recv buf
	 */
	unsigned char *TftpRecvBuf[TFTP_SEGSIZE];
	
	/*Tftp State*/
	unsigned long TftpNowBlock;/*packet sequence number*/
	unsigned long TftpLastBlock;/*last packet sequence number */
	int TftpState;

	/*tftp request filename*/
	char tftp_filename[MAX_LEN];

	/*tftp host addr*/
	struct sockaddr_in dest_addr;
	/*tftp host addr*/
	struct sockaddr_in tmpaddr;
};

DTCM_ZI static struct tftp_s * pTftp;


FLASH_FUNC void TftpClose(int sockfd);

FLASH_FUNC void TftpSend(int sockfd)
{
	int len = 0;
	unsigned char *pkt = pTftp->TftpSendBuf;
	unsigned char *xp;
	unsigned short *s = NULL;
    int BytesSent;
	//iot_printf("TftpSend %d %d sockfd %d\n",TftpState,TftpNowBlock,sockfd);

	switch(pTftp->TftpState)
	{
	case STATE_RRQ:
		xp = pkt;
		s  = (unsigned short *)pkt;
		*s++ = htons(TFTP_RRQ);
		pkt = (unsigned char *)s;
		strcpy((char *)pkt,pTftp->tftp_filename);
		pkt += strlen(pTftp->tftp_filename) + 1;
		strcpy((char *)pkt,"octet");
		pkt += 5/*strlen("octet")*/ + 1;
		strcpy((char *)pkt,"timeout");
		pkt += 7/*strlen("timeout")*/ + 1;
		sprintf((char *)pkt,"%lu",TftpTimeoutMSecs / 1000);
		pkt += strlen((char *)pkt) + 1;
		/*try for more effic .blk size*/
		pkt += sprintf((char *)pkt,"blksize%c%d%c",0,TFTP_BLOCKSIZE,0);
		len = pkt - xp;
		break;

	case STATE_OACK:
	case STATE_DATA:
		s = (unsigned short *)pkt;
		*s++ = htons(TFTP_ACK);
		*s++ = htons(pTftp->TftpNowBlock);
		pkt   = (unsigned char *)s;
		len = 4;
		break;
	
	}

	BytesSent = sendto(sockfd,pTftp->TftpSendBuf,len,0,(struct sockaddr *)&pTftp->dest_addr,sizeof(struct sockaddr));
	if(BytesSent != len){
		iot_printf("sendto %d err need len %d\n",BytesSent,len);
	}
	return;
}

FLASH_FUNC int store_block(char * file_name,unsigned char *buf,int len)
{
	if(pTftp->TftpNowBlock == 0)
		return -1;
	//iot_printf("TftpNowBlock %d\n",pTftp->TftpNowBlock);
	//
	///todo save to flash
	//
	if(os_memcmp(file_name,"fw_update1.bin",strlen("fw_update1.bin"))==0){
		if(pTftp->TftpNowBlock == 1){
			//iot_printf("flash_updatafw1_erase \n");
			flash_updatafw1_block_erase();
		}
		flash_updatafw1_write((pTftp->TftpNowBlock-1)*TFTP_BLOCKSIZE,buf,len);
	}
	else if(os_memcmp(file_name,"fw_update2.bin",strlen("fw_update2.bin"))==0){
		if(pTftp->TftpNowBlock == 1){
			//iot_printf("flash_updatafw2_erase \n");
			flash_updatafw2_block_erase();
		}
		flash_updatafw2_write((pTftp->TftpNowBlock-1)*TFTP_BLOCKSIZE,buf,len);
	}
	else if(os_memcmp(file_name,"fw_update3.bin",strlen("fw_update3.bin"))==0){
		flash_updatafwFlag_write();
	}
	return 0;
}
FLASH_FUNC int TftpReSync(int sockfd)
{
	return 0;
}
FLASH_FUNC int handle_tftp_rx(int sockfd, char * packet ,int packetlength)
{
	int optcode;
	//socklen_t addrlen = sizeof(struct sockaddr);
	struct tftp_package *tpkt = (struct tftp_package *)packet;
	int ret = 0;

	//iot_printf("tftp_rx sockfd %d optcode %d len %d\n",sockfd,tpkt->optcode,packetlength);
	
	optcode = tpkt->optcode;
	switch(ntohs(optcode))
	{
		case TFTP_OACK:
			pTftp->TftpState = STATE_OACK;
			TftpSend(sockfd);
			break;

		case TFTP_DATA:
			pTftp->TftpState = STATE_DATA;
			pTftp->TftpNowBlock = ntohs(tpkt->u.blocknum);
			
			if((pTftp->TftpNowBlock) % 10 == 0)
				iot_printf("#");
			//iot_printf("TftpNowBlock %d\n",TftpNowBlock);
			
			// If this is the first block, reset our port number.
			if(pTftp->TftpNowBlock == pTftp->TftpLastBlock)
			{
				/*
				 *Same block again; ignore it.
				 */
				//TftpReSync(sockfd);
				//TftpSend(sockfd);
				break;
			}
			if(pTftp->TftpNowBlock != pTftp->TftpLastBlock+1)
			{
				
				/*
				 *error block, resync
				 */
				TftpReSync(sockfd);
				TftpSend(sockfd);
				break;
			}
			if(pTftp->TftpNowBlock == 1){
				pTftp->dest_addr.sin_port = pTftp->tmpaddr.sin_port;
			}
			
			pTftp->TftpLastBlock = pTftp->TftpNowBlock;
			store_block(pTftp->tftp_filename,tpkt->data,packetlength-4);
			TftpSend(sockfd);

			if(packetlength < TFTP_BLOCKSIZE)
			{
				iot_printf("tftp done\n");
				ret= 1;
			}
			break;	
		
		case TFTP_ERROR:
			switch(ntohs(tpkt->u.errcode))
			{
				case TFTP_ERR_FILE_NOT_FOUND:
					iot_printf("Error : %s\n",tpkt->data);
					ret= -1;
					break;

				case TFTP_ERR_UNKNOWN_TRANSFER_ID:
					iot_printf("Error : Unknown Transfer ID.\n");
					ret= -2;
					break;

				case TFTP_ERR_UNEXPECTED_OPCODE:
					iot_printf("Error : Bad TFTP optcode");
					ret= -3;
					break;
			
				default:
					iot_printf("Error : ...\n");
					ret= -4;
					break;
		 }
	}

	return ret;
}



FLASH_FUNC static void TftpRecv(int sockfd)
{
	int size;
	socklen_t addrlen = sizeof(struct sockaddr);
	int rxerr_cnt =0;
	

	while(1)
	{
		size = recvfrom(sockfd,pTftp->TftpRecvBuf,sizeof(pTftp->TftpRecvBuf),0,(struct sockaddr *)&pTftp->tmpaddr,&addrlen);
		if(size < 0 ){
			iot_printf("tftp rxerr0 size  %d\n", size);
			break;
		}
		if(size == 0 ){
			rxerr_cnt++;
			if(rxerr_cnt> 10)
				break;
			hal_sleep(100*rxerr_cnt);
		}
		else{
			rxerr_cnt =0;
		}
	    // If this packet is not from our tftp server,
	    if( pTftp->tmpaddr.sin_addr.s_addr != pTftp->dest_addr.sin_addr.s_addr) {
			iot_printf("tftp rxerr1 %x %x port %d\n", pTftp->tmpaddr.sin_addr.s_addr , pTftp->dest_addr.sin_addr.s_addr,htons(pTftp->tmpaddr.sin_port));
	        continue;
	    }

	    // If the peer port is NOT TFTP, then it must match our expected port
	    //
	    if( pTftp->dest_addr.sin_port !=  htons(TFTP_PORT) )
	    {
	        if( pTftp->tmpaddr.sin_port != pTftp->dest_addr.sin_port ){
				iot_printf("tftp rxerr2 %x %x\n", htons(pTftp->tmpaddr.sin_port), htons(pTftp->dest_addr.sin_port));
				continue;
	        }
	    }
	
		if(handle_tftp_rx(sockfd,(char *)pTftp->TftpRecvBuf,size) != 0)
			break;
	}
	
	TftpClose(sockfd);
	close(sockfd);

	return;
}
FLASH_FUNC void TftpClose(int sockfd)
{
	iot_printf("TftpClose\n");
	if(pTftp){
		os_free(pTftp);
		pTftp=NULL;
	}
	//close(sockfd);
}
FLASH_FUNC void TftpStart(u32 ip,int sockfd,char *filename)
{
	
	os_memcpy(pTftp->tftp_filename,filename,strlen(filename) + 1);
	/*
	 *PORT = 69
	 *IP = ip
	 */
	os_memset(&pTftp->dest_addr,0,sizeof(pTftp->dest_addr));
	pTftp->dest_addr.sin_family = AF_INET;
	pTftp->dest_addr.sin_port   = htons(TFTP_PORT);
	pTftp->dest_addr.sin_addr.s_addr = (ip);
	pTftp->TftpNowBlock = 0;
	pTftp->TftpLastBlock = 0;
	pTftp->TftpState = STATE_RRQ;
	TftpSend(sockfd);

	//iot_printf("TftpStart:sockfd %d\n",sockfd);
	
	return;
}

#define TFTP_SOCK_TIMEOUT       1000     // Packet Timeout in ms
FLASH_FUNC int Tftp_APP_Init(u32 ip,char *filename)
{
	int socket_fd;
	//struct sockaddr netaddr;

    int timeout;


	pTftp = os_malloc(sizeof(struct tftp_s));
    os_memset( pTftp, 0,sizeof(struct tftp_s) );

	if((socket_fd = socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP)) < 0)
	{
		iot_printf("Fail to create socket");
		return -1;
	}    

    // Initialize the bind the local address
    pTftp->tmpaddr.sin_family  = AF_INET;
    // Assign local name to the unnamed socket
    // Do not care about local Host Address or Port (both 0)
    // If no error, bind returns 0
    if( bind(socket_fd, (struct sockaddr *)&pTftp->tmpaddr, sizeof(struct sockaddr_in) ) < 0 )
    {
		return -1;
    }

	
    // Set the socket IO timeout
    timeout  = TFTP_SOCK_TIMEOUT;
	if( setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0 )
    {
		return -1;
    }
	
	TftpStart(ip,socket_fd,filename);
	
	TftpRecv(socket_fd);
	return 0;
}
