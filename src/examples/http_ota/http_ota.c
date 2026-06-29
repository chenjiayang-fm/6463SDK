/**************************************************************************************************************
* altobeam iot at cmd file 
*
* Copyright (c) 2018, altobeam.inc   All rights reserved.
* Permission is hereby granted for use on Altobeam IOT 6421 only,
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
#include "debug.h"
#include "app_wifi.h"
#include "lwip/sockets.h"

#include "os_api.h"
#include <string.h>
#include <stdlib.h>
#include <hal.h>
#include <stdio.h>
#include <stdarg.h>
#include "lwip/netdb.h"
#include "lwip/api.h"
#include "app_flash_param.h"
#include "atbm_wifi_driver_api_export.h"


#include "lwip_apps/sntp/sntp.h"
#include "gpio.h"
#include "http_ota.h"
#include "app_AT_cmd.h"

extern int atbmwifi_wait_connect();
extern  char ConvertHexChar(char ch);

int sample_ota_httpclient_socket = 0;
int sample_ota_thread_start = 0;
//char sample_ota_http_url[] = "http://192.168.1.194:8080/http_ota_fw_V1.0.4388.bin";
//char sample_ota_http_url[] = "http://219.232.97.118:5001/http_ota_fw_V1.0.4388_test.bin";                  //altobeam test server

//char sample_ota_http_url[] = "http://yunpan.hailin.com:8183/api/file/down?fileId=100009";  //hailin test server an test server
//char sample_ota_http_url[] = "http://192.168.1.131:5001/http_ota_fw_V1.0.4388_test.bin";  // Lan test server


char sample_ota_http_url[] = "http://iot.altobeam.com:80/wifi/http_ota_fw_V1.0.6311.bin";  // Lan test server

//char sample_ota_http_url[] = "http://iot.altobeam.com:80/wifi/user2.1024.new.2.bin";  // Lan test server

//char sample_ota_http_url[] = "http://storage.360buyimg.com/devh5/1.0.4388_ota_fw_1526355449580.bin";  //JD test server

char file_name_uri[128];	


#define HAILIN_SERVER

static char *fw_file1 = "fw_update1.bin";
static char *fw_file2 = "fw_update2.bin";
#define HTTP_BLOCKSIZE 512 // data segment size
static  unsigned long httpFW1BlockIndex = 0;
static unsigned long httpFW2BlockIndex = 0;

#if OTA_HASH_ECDSA_SIGN_CHECK
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
extern struct OtaFwHashEcdsaSignHeader gOtaEdcsaHeader;  
#endif
#endif

//#define magic_header0 0x5a
//#define magic_header1 0x47


//char ota_http_get[]   = "GET %s HTTP/1.1\r\n";
char sample_http_accept[]= "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n";
//char sample_http_accept[]= "Accept:*/*\r\n";

char sample_http_agent[] =	"User-Agent: Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537(KHTML, like Gecko) Chrome/47.0.2526Safari/537.36\r\n";
//char ota_http_host[]  =	"Host: %s\r\n";
char sample_http_live[]  =	"Connection: keep-alive\r\n";
char sample_http_end[]  =	"\r\n";

static char host[64] = {0};

SAMPLE_HTTP_OTA_STATUS ota_status = HTTP_OTA_START;

FLASH_FUNC SAMPLE_HTTP_OTA_STATUS sample_http_ota_status()
{
	return ota_status;
}

FLASH_FUNC void sample_parse_http_url(const char *url, char *host, int *port, char *file_name)
{
	int j = 0, uri_start = 0; 
	int i = 0;
	int start = 0;
	*port = 80;
	char *url_header[] = {"http://", "https://", NULL};
	iot_printf("sample_parse_http_url\n");

	for (i = 0; url_header[i]; i++)
		if (strncmp(url, url_header[i], strlen(url_header[i])) == 0)
			start = strlen(url_header[i]);

	//parse host name and port
	for (i = start; url[i] != '/' && url[i] != '\0'; i++, j++)
		host[j] = url[i];
	host[j] = '\0';

	//parse port
	char *pos = strstr(host, ":");
	if (pos)
		sscanf(pos, ":%d", port);

	//get host name
	for (i = 0; i < (int)strlen(host); i++)
	{
		if (host[i] == ':')
		{
			host[i] = '\0';
			break;
		}
	}
	//parse filename
	j = 0;
	for (i = start; url[i] != '\0'; i++)
	{
		if ((url[i] == '/')&&(!uri_start))
		{
			uri_start = 1;

			if (i !=  (int)(strlen(url) - 1))
				j = 0;

			file_name[j++]='/';
			continue;
		}
		else
			file_name[j++] = url[i];
	}
	file_name[j] = '\0';

	iot_printf("sample_parse_http_url done\n");
}


FLASH_FUNC  int sample_parse_http_header(const char *response,  struct HTTP_RES_HEADER *resp)
{	
	//struct HTTP_RES_HEADER resp;
	int ret = 0;
	char *pos = stristr(response, "HTTP/");
	if (pos)
		sscanf(pos, "%*s %d", &resp->status_code);
	pos = stristr(response, "Content-Type:");
	if (pos)
		sscanf(pos, "%*s %63s", resp->content_type);
	pos = stristr(response, "Content-Length:");
	if (pos)
		sscanf(pos, "%*s %ld", &resp->content_length);


	pos = stristr(response, "Transfer-Encoding:");
	if (pos)//获取返回文档长度
	{
		sscanf(pos, "%*s %15s", &resp->transfer_encoding);
		pos = stristr(response, "chunked");
		if(pos)
		{
			resp->chunked_flag = 1;
			iot_printf("sample_parse_http_header  ts_enc:%s  chunked_flag = 1\n",resp->transfer_encoding);
		}	  		  	
	}	
	return ret;
}

FLASH_FUNC void sample_get_ip_addr(char *host_name, char *ip_addr)
{
	int i = 0;
	iot_printf("get_ip_addr host name:%s \n",host_name);
	struct hostent *host = gethostbyname(host_name);	
	if (!host)
	{
		iot_printf("get_ip_addr host == NULL, return\n");
		ip_addr = NULL;
		return;
	}

	for (i = 0; host->h_addr_list[i]; i++)
	{
		strcpy(ip_addr, inet_ntoa( * (struct in_addr*) host->h_addr_list[i]));
		break;
	}
}


FLASH_FUNC int sample_http_store_block(char * file_name,unsigned char *buf,int len)
{

	//printf("sample_http_store_block0:%s \n", file_name);

	if((httpFW1BlockIndex == 0)&&(httpFW2BlockIndex == 0))
		return 0;

	//
	//printf("sample_http_store_block1:%s \n", file_name);
	if(os_memcmp(file_name,"fw_update1.bin",strlen("fw_update1.bin"))==0){


		if(httpFW1BlockIndex == 1){
			//iot_printf("flash_updatafw1_erase \n");
			flash_updatafw1_block_erase();
		}
		//iot_printf("http_store_block fw1 httpFW1BlockIndex:%d len 0x%x\n",httpFW1BlockIndex, len);
		flash_updatafw1_write((httpFW1BlockIndex-1)*HTTP_BLOCKSIZE,buf,len);
	}
	else if(os_memcmp(file_name,"fw_update2.bin",strlen("fw_update2.bin"))==0){
		if(httpFW2BlockIndex == 1){
			//iot_printf("flash_updatafw2_erase \n");
			flash_updatafw2_block_erase();
		}
		//iot_printf("http_store_block fw2 httpFW2BlockIndex:%d len 0x%x\n",httpFW2BlockIndex, len);
		flash_updatafw2_write((httpFW2BlockIndex - 1)*HTTP_BLOCKSIZE,buf,len);
	}
	else if(os_memcmp(file_name,"fw_update3.bin",strlen("fw_update3.bin"))==0){
		flash_updatafwFlag_write();
	}

	return 0;
}

SEC_TEXT_L0_FUNC int  sample_ota_flash_update()
{
	int ret = 0;
	ret = flash_updatafwFlag_write();
	return ret;
}

FLASH_FUNC int  sample_http_ota_update_status(enum E_HTTP_OTA_STATUS status, uint32_t download_progressX100)
{
	// if(update_status_func!= NULL)
	//	update_status_func(status, progress, 0);
	iot_printf("update status:%d download progress:%d\n", status, download_progressX100);
	return 0;
}

FLASH_FUNC uint32_t  sample_http_download(int client_socket, struct ota_http_client_data *client_data,  char const *url)
{

	unsigned int received_length = 0;

	unsigned int packet_size = HTTP_BLOCKSIZE;
	unsigned int received_pkt_len = HTTP_BLOCKSIZE;
	unsigned int buf_len = packet_size;
	unsigned int content_length = 0;
	int len;
	//unsigned char *flash_data_addr;
	unsigned int read_counter = 0;
	unsigned int fw1_length = 0;
	unsigned int fw2_length = 0;
	unsigned int data_left_size = 0;
	unsigned char magic_data[4];
	unsigned char chunk_data[8];
	struct ota_fw_header *pota_header;
	unsigned int magic_length = 0;
	int percent = 1;

	int iter = 0, chunk_size = 0,m = 0, chunk_field_len = 0;
	unsigned char *buf = (unsigned char *) os_malloc(packet_size * sizeof(char));
	iot_printf("sample_http_download...\n");

	if(buf == NULL)
	{	
		iot_printf("http_download malloc error\n");
		return 0;
	}else
	{
		//	iot_printf("http_download malloc done!\n");
	}

	memset(buf, '\0', packet_size);
	memset(magic_data, '\0', sizeof(magic_data));
	memset(chunk_data, '\0', sizeof(chunk_data));


	/*parse chunk size*/
	if(client_data->chunked)
	{ 
		read(client_socket, chunk_data, 5);  //chunk size at least 3 bytes , at most 4 bytes
		for(m =0; m <5; m++)
		{
			//iot_printf(" chunk_data[%d]: %02X\n", m, chunk_data[m]); 
			if(chunk_data[m] == '\r')
			{
				iot_printf("chunk_size: %d m:%d", chunk_size, m); 
				chunk_field_len = m + 4;
				break;
			}					
			chunk_size = chunk_size*16 + ConvertHexChar(chunk_data[m]);
		}     

	}	  


   if(sizeof(struct ota_fw_header)  > 8)
   	{
   	iot_printf("http_download...ota_fw_header len:%d\n", sizeof(struct ota_fw_header));
   	magic_length = 4;
	for(iter = 0; iter <512; iter++)
		{
			read(client_socket, &magic_data[0], 1);
			//printf("0x%x 0x%x\n", magic_data[0], magic_header0);
			if(magic_data[0] == magic_header0)
			{
				read(client_socket, &magic_data[1], 1);
				if(magic_data[1] == magic_header1)   //found magic header
				{
					iot_printf("http_download found magic header 0x%x\n",magic_data[1]);
					read(client_socket, &magic_data[2], 2);
					break;
				}else
				{
					continue;
				}
			}else
			{
				continue;
			}
		}
		if (iter >= 512)
		{
			iot_printf("http_download not found magic header, invalid 0x%x 0x%x\n",magic_data[0],magic_data[1]);
            if(buf != NULL)
            {
              os_free(buf);
            }
			return 0;
		}
	memcpy(buf, magic_data, magic_length);
   	}
   
	/*get fw header and parse  fw file size.*/
	len = read(client_socket, &buf[magic_length], (buf_len-magic_length));  //first section without magic header
	iot_printf("http_download...magic_length:%d\n", magic_length);

	//iot_printf("len:%d key 4 bytes: 0x%x 0x%x 0x%x 0x%x\n",len, buf[16], buf[17], buf[0], buf[1]);
	//mdelay(2000);
	iot_printf("http_download...\n");

	if(len == buf_len-magic_length)
	{	
		pota_header= (struct ota_fw_header * )&buf[0];
		fw1_length = pota_header->fw1_length;		
		fw2_length = pota_header->fw2_length;
#if OTA_HASH_ECDSA_SIGN_CHECK
#if OTA_HASH_ECDSA_SIGN_PUT_IN_OTA_HEADER
        if(pota_header->reserved[0] == 0x39)
        {
           memcpy(&gOtaEdcsaHeader, &buf[32],104);
           iot_printf("down header gOtaEdcsaHeader sha256_flag:0x%x, ecdsa_flag: 0x%x\n", gOtaEdcsaHeader.sha256_flag, gOtaEdcsaHeader.ecdsa_flag);
        }
#endif
#endif
		iot_printf("down header fw1 size:0x%x, fw2 size: 0x%x\n", fw1_length, fw2_length);
	}else
	{
		iot_printf("first packet download error len:0x%x\n", len);
		return len;
	}

	received_length = received_length + 512; //add header

	//mdelay(10000);  always 8k

	//download  firmware 
	//iot_printf("Timestamp:%d content_length:%d\n ",os_time_get(), content_length);
	content_length = fw1_length + fw2_length + 512;  /*(header section)*/
	data_left_size = fw1_length + fw2_length;

	iot_printf("content_length:%d\n ", content_length);
	while (received_length < content_length)
	{
		received_pkt_len = 0;
		
		if(received_length*10/percent > content_length){
			UART_SendString("OTA PERCENT:(%d%%)\n", percent*10);
			percent ++;
		}

		if((data_left_size < buf_len)&&(data_left_size >0)) //last packet.
		{
			buf_len = data_left_size;
		}
		//len = read(client_socket, buf, buf_len);
		//iot_printf("read buf_len:%d act get:%d...\n ", buf_len, len);

		//received_pkt_len = received_pkt_len + len;

		//flash write in page size, so here collect more...
		read_counter = 0;
		while((received_pkt_len < packet_size)&&(received_pkt_len + received_length < content_length)&&(data_left_size > 0))  {

			//iot_printf("READ len be :%d\n",  (packet_size - received_pkt_len));

			len = read(client_socket, (unsigned char *)(buf + received_pkt_len), (packet_size - received_pkt_len));

			if(len >= 0)
			{
				//iot_printf("read fragment\n ");
				//mdelay(20);
				//	received_length += len;			
				received_pkt_len = received_pkt_len + len;
			}else
			{
				int ret;
				int result = -1;
				int retry = 5;
				
				iot_printf("repeat READ len :%d received_pkt_len:%d \n", len, received_pkt_len);
				iot_printf("errno=%d\n", errno);
				retry = 20;
				while(retry-- > 0) 
				{
					if (atbm_wifi_is_get_ipaddr_ok())
						break;
					hal_sleep(100);
				}
				sample_httpclient_close(sample_ota_httpclient_socket);					  //close TCP  connection...
				retry = 10;
				while(retry-- > 0)
				{
					hal_sleep(100);
					ret = sample_httpclient_connect(&sample_ota_httpclient_socket, url);  //TCP connect...
					if (!ret)
					{
						ret = sample_httpclient_send_request(sample_ota_httpclient_socket, client_data, received_pkt_len + received_length);
						//iot_printf("httpclient_send_request SOCKET:%d ret:%d\n", sample_ota_httpclient_socket, ret);
						if (ret > 0) {
							ret = sample_httpclient_recv_response(sample_ota_httpclient_socket, client_data);									
							if (ret >= 0) {
								result = 0;
								client_socket = sample_ota_httpclient_socket;
								break;
							}
						}
					}
				}
				
				if (result < 0)
				{
					iot_printf("socket abort\n");
					os_free(buf);
					buf = NULL;
					return received_length;
				}
			}
			if(read_counter > 10)
			{
				iot_printf("time out\n ");
				os_free(buf);
				buf = NULL;
				return received_length;
			}
			read_counter = read_counter + 1;
			if(read_counter >5)
			{
				iot_printf("read not complete delay ..................received_length:%d content_length: %d\n", received_length, content_length);

				mdelay(600);  
			}			
		}
		//mdelay(10);

		//iot_printf("READ received_length:%d [%x %x %x %x %x]\n", received_pkt_len,buf[0],buf[1],buf[2], buf[3], buf[received_pkt_len-1]);
		received_length += received_pkt_len; 	


		if(received_length <= fw1_length+ 512)  /*save fw1 part to flash , add 512 bytes header*/
		{
			//printf("fw1 received_length %d, pota_header->fw1_length %d first 2bytes [0x%x 0x%x]\n",  received_length, fw1_length,buf[0], buf[1]); 
			httpFW1BlockIndex = httpFW1BlockIndex +1;
			sample_http_store_block(fw_file1,(unsigned char*)buf,received_pkt_len);
		}else  /*save fw2 part to flash */
		{
			//	printf("fw2 received_length %d, pota_header->fw1_length %d first 2bytes [0x%x 0x%x]\n",  received_length, fw2_length, buf[0], buf[1]); 
			httpFW2BlockIndex = httpFW2BlockIndex + 1;
			sample_http_store_block(fw_file2,(unsigned char*)buf,received_pkt_len);
		}

		data_left_size = content_length - received_length;


		//iot_printf("received %d, retrieve %d total revceived %d, total_length %d left_size:%d\n", received_pkt_len, buf_len, received_length, content_length, data_left_size);

		mdelay(10);

		memset(buf, '\0', HTTP_BLOCKSIZE);


		//transfer format:
		//size,data......, size,data......
		if(client_data->chunked)
		{ 
			if((received_length % chunk_size) == 0)
			{
				m = 0;
				read_counter = 0;

                while(m < chunk_field_len)
                {                
				   len = read(client_socket, chunk_data, 1);				   
				   m = m + len;
				   if(len == 1)
				   {
				   		buf[m] = chunk_data[0];
				   }
                   if((m>2)&&(chunk_data[0] == '\n')) //the last chunk_field_len is unknown.
                   {
                  	 	break;
                   }		
				   				  
				   if(read_counter > 10)
				   {
				  	 mdelay(50);
				   }
				   if(read_counter > 50)  //in void of no data case.
				   {
				  	 break;
				   }
				   read_counter = read_counter + 1;
                }				
				iot_printf("chunk size field len:%d fisrt 4 bytes: 0x%x 0x%x 0x%x 0x%x\n",m, buf[0], buf[1], buf[2], buf[3]);
			}
		}
		
		//sample_http_ota_update_status(HTTP_OTA_DOWNLOADING, (received_length*100)/content_length);


		if ((received_length)  >= content_length)
		{
			iot_printf("done data received %d, retrieve %d total revceived %d, total_length %d read_counter:%d\n", received_pkt_len, buf_len, received_length, content_length, read_counter); 
			break;
		}
	}

	os_free(buf);
	buf = NULL;
	//iot_printf("http_download mem free!\n");
	//received_length = received_length + HTTP_BLOCKSIZE;
	client_data->response_buf_len = content_length;
	iot_printf("Done data received %d, retrieve %d total revceived %d, total_length %d\n", received_pkt_len, buf_len, received_length, content_length); 
	return received_length;
}


FLASH_FUNC int sample_httpclient_recv_response(int http_socket, struct ota_http_client_data *client_data)
{

	int ret = 0;
	int mem_size = 1024;
	int length = 0;
	int len;
	int i = 0, read_counter = 0;
	struct HTTP_RES_HEADER resp;

	char *Tmpbuf = (char *) os_malloc(16 * sizeof(char));    
	if(Tmpbuf == NULL )  
	{	
		iot_printf("httpclient_recv_response malloc error\n");
		return -1;
	}else
	{
		//iot_printf("httpclient_recv_response malloc done!\n");
	}	
	char *response = (char *) os_malloc(mem_size * sizeof(char));
	if(response == NULL )  
	{	
		iot_printf("httpclient_recv_response malloc error\n");
        os_free(Tmpbuf);
		return -1;
	}else
	{
		//iot_printf("httpclient_recv_response malloc done!\n");
	}	

	memset(Tmpbuf, '\0', 16*sizeof(char));
	memset(response, '\0', mem_size*sizeof(char));
	memset((unsigned char*)&resp, '\0', sizeof(struct HTTP_RES_HEADER));

	iot_printf("5, parsing http response read header...\n");

	len = read(http_socket, response, 200);
	if (len < 0)
	{
		iot_printf("read response error\n");
		ret = -1;
		goto out;
	}
	length += len;
	while ((len = read(http_socket, Tmpbuf, 1)) != 0)
	{
		if (len < 0)
		{
			iot_printf("read response 1 byte error\n");
			ret = -1;
			goto out;
		}
		//iot_printf("read len :%d: %02X \n", len, Tmpbuf[0]);

		Tmpbuf[len] = '\0';
		strcat(response, Tmpbuf);		
		int flag = 0;
		for (i = strlen(response) - 1; response[i] == '\n' || response[i] == '\r'; i--, flag++);
		if (flag == 4)//连续两个换行和回车表示已经到达响应头的头尾, 即将出现的就是需要下载的内容
			break;   
		length += len;
		read_counter = read_counter + 1;
	}
	iot_printf("parsing http response header\n");	
	//iot_printf("parse_http_header:%s!\n", response);
	//mdelay(10);
	sample_parse_http_header(response, &resp);
	mdelay(10);
	iot_printf("\tHTTP response: %s\n", response);

	if ((resp.status_code != 200) && (resp.status_code != 206))
	{
		iot_printf("Error, response status: %d\n", resp.status_code);
		//sys_heapShow(MEM_SRAM);
		os_free(Tmpbuf);
		Tmpbuf = NULL;
		os_free(response);
		response = NULL;
		return -1;
	}
	//iot_printf("\tHTTP TYPE:%s\n", resp.content_type);
	//iot_printf("\tHTTP total length: %ld\n\n", resp.content_length);

	memcpy(client_data->response_buf,resp.content_type, strlen(resp.content_type) );
	//iot_printf("\tHTTP TYPE:%s\n", client_data->content_type);

	client_data->response_buf_len = resp.content_length;
	client_data->chunked = resp.chunked_flag;
out:
	os_free(Tmpbuf);
	Tmpbuf = NULL;
	os_free(response);
	response = NULL;

	return ret;

}



#define HTTP_REQ_FILED_LEN 128
FLASH_FUNC int sample_httpclient_send_request(int http_socket, ota_http_client_data_t *client_data, int startByteIndex)
{
	int ret = 0;
	char *tmp;

	char *ota_http_get = (char *)os_malloc(HTTP_REQ_FILED_LEN);	


	tmp = (char*)client_data->response_buf;

	memset(ota_http_get, '\0', HTTP_REQ_FILED_LEN);

	sprintf(ota_http_get, "GET %s HTTP/1.1\r\n", file_name_uri);	
	memcpy(tmp, ota_http_get, strlen(ota_http_get));
	tmp = tmp + strlen(ota_http_get);
	iot_printf("GET=> :%s\n", ota_http_get);

	memcpy(tmp, sample_http_accept, sizeof(sample_http_accept));
	tmp = tmp + strlen(sample_http_accept);

	memcpy(tmp, sample_http_agent, sizeof(sample_http_agent));
	tmp = tmp + strlen(sample_http_agent);

	memset(ota_http_get, '\0', HTTP_REQ_FILED_LEN);
	sprintf(ota_http_get, "Host: %s\r\n", host);	
	memcpy(tmp, ota_http_get, strlen(ota_http_get));
	tmp = tmp + strlen(ota_http_get);
	//printf("host=>:%s\n", ota_http_get);
	tmp += sprintf(tmp, "Range: bytes=%d-\r\n", startByteIndex);

	memcpy(tmp, sample_http_live, sizeof(sample_http_live));
	tmp = tmp + strlen(sample_http_live);

	memcpy(tmp, sample_http_end, sizeof(sample_http_end));

	os_free(ota_http_get);
	ota_http_get = NULL;

	iot_printf("4: sending http request(%d)...%s\n", strlen(client_data->response_buf),(char*)client_data->response_buf);
		
	ret = write(http_socket, (char*)client_data->response_buf, strlen(client_data->response_buf));	
	return ret;

}


FLASH_FUNC int sample_httpclient_connect(int *http_socket, char const *url)
{

	char ip_addr[16] = {0};			
	int  port = 80;					
	int timeout = 5000;

	memset(file_name_uri, '\0', sizeof(file_name_uri));

	iot_printf("1,parsing host name and filename...url:%s \n ", url);
	sample_parse_http_url(url, host, &port, file_name_uri);


	iot_printf("2: get host ip address fron DNS server...");
	sample_get_ip_addr(host, ip_addr);

	iot_printf("get_ip_addr ip_addr:%s \n", ip_addr);
	if (strlen(ip_addr) == 0)
	{	
		iot_printf("error IP address invalid!!\n");

		sample_get_ip_addr(host, ip_addr);
		if (strlen(ip_addr) == 0)
		{	
			iot_printf("error IP address invalid!!!\n");			
			return -1;
		}
	}

	iot_printf("Url: %s\n", url);
	iot_printf("Hostname: %s %s %d\n", host, ip_addr, port);
	iot_printf("Filename: %s\n\n", file_name_uri);

	int client_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (client_socket < 0)
	{
		iot_printf("create socket error: %d\n", client_socket);		
		return (-1);
	}


	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = inet_addr(ip_addr);
	addr.sin_port = htons(port);

	iot_printf("3, connect with remote host...\n");
	int res = connect(client_socket, (struct sockaddr *) &addr, sizeof(addr));
	if (res == -1)
	{
		iot_printf("connect with remote host failed, error: %d\n", res);
		closesocket(client_socket);
		return (-1);
	}

	*http_socket = client_socket;
	iot_printf("connect with remote host succeed:%d \n" ,client_socket);

	if( setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0 )
	{
		closesocket(client_socket);
		iot_printf("connect set SO_RCVTIMEOt failed,\n");
		return (-1);
	}
	return 0;
}


FLASH_FUNC int sample_httpclient_close(int _g_fota_httpclient)
{
	int ret = 0;
	//ret = shutdown(_g_fota_httpclient, 2);
	ret = closesocket(_g_fota_httpclient);
	return ret;
}

/*
FLASH_FUNC sample_http_ota_get_fw_version(SAMPLE_HTTP_OTA_STATUS  status, uint32_t progress)
{

}*/


//Porting function, callback function.

FLASH_FUNC void sample_http_ota_update_status_xx(SAMPLE_HTTP_OTA_STATUS  status, uint32_t progress)
{
	// porting... sample
	/*
	_g_fota_ctx.upgrade_status = status;
	_g_fota_ctx.progress = progress;
	if(status == HTTP_OTA_CRC_ERR){
	_g_fota_ctx.error_code = FOTA_ERROR_CODE_CRC32_ERROR;
	}
	else if(status ==  HTTP_OTA_DOWNLOAD_ERR){
	_g_fota_ctx.error_code = FOTA_ERROR_CODE_DOWNLOAD_ERROR;
	}
	else if(status ==  HTTP_OTA_CONNECT_ERR){
	_g_fota_ctx.error_code = FOTA_ERROR_CODE_CONNECT_SERVER_ERROR;	
	}
	else{
	_g_fota_ctx.error_code = FOTA_ERROR_CODE_NONE;
	}	

	*/
	iot_printf("update status:%d download progress:%d\n", status, progress);
}




FLASH_FUNC int32_t sample_http_ota_retrieve_get(char* buf, uint32_t len,  char const *url)
{

	int32_t ret = 0; //HTTPCLIENT_ERROR_CONN;

	ota_http_client_data_t client_data = {0};
	//char *get_url = sample_ota_http_url;
	uint32_t total_received = 0;

	//uint32_t fw_file_len = 0;

	client_data.response_buf = buf;
	client_data.response_buf_len = len;	

	iot_printf("http url: %s\n",sample_ota_http_url);

	ret = sample_httpclient_send_request(sample_ota_httpclient_socket, &client_data, 0);
	iot_printf("httpclient_send_request SOCKET:%d ret:%d\n", sample_ota_httpclient_socket, ret);
	if (ret < 0) {
		sample_http_ota_update_status(HTTP_OTA_FAILED, 0);
		return ret;
	}


	ret = sample_httpclient_recv_response(sample_ota_httpclient_socket, &client_data);									
	if (ret < 0) {
		sample_http_ota_update_status(HTTP_OTA_FAILED, 0);
		return ret;
	}

	/*real update file size parse in http downloading, fw length field */
	//fw_file_len = client_data.response_buf_len; //save file size
	//iot_printf("Timestamp:%d -->httpclient_recv_response ret:%d fw length:%d \n", os_time_get(), ret, fw_file_len);

	total_received = sample_http_download(sample_ota_httpclient_socket, &client_data, url);

	iot_printf("total_received:%d  respose content_length: %d\n",total_received, client_data.response_buf_len);

	if (total_received != client_data.response_buf_len) {
		iot_printf("data received not completed, or invalid error code, total_received:%d, client_data.response_buf_len:%d \r\n", total_received, client_data.response_buf_len);
		sample_http_ota_update_status(HTTP_OTA_FAILED, 0);
		return -1;
	}
	else if (client_data.response_buf_len == 0) {
		//    LOG_E( "receive length is zero, file not found \n");
		return -2;
	}
	else {
		ret = 0;
		//  LOG_I( "download success \n");
	}

	return ret;
}


/* sample http ota task */
FLASH_FUNC void sample_http_fota_download_task(void *parameter)
{

	char *get_url = NULL;
	int32_t ret = 0; // HTTPCLIENT_ERROR_CONN;
	char* buf = (char*)os_malloc(HTTP_OTA_BUF_SIZE);

	if(parameter== NULL)
	{
     	iot_printf("warning! no URL input, using default test URL! %s\r\n", sample_ota_http_url);
		get_url = sample_ota_http_url;
	}else
	{
		get_url = parameter;

	}	
	httpFW1BlockIndex = 0;
	httpFW2BlockIndex = 0;
	
	NOT_USED_PARAMS(parameter);

	if (buf == NULL) {
		iot_printf("buf malloc failed.\r\n");
		ota_status = HTTP_OTA_FAILED;
		goto out;	
	}

	TaskDebug_Put();

	wifi_printk(WIFI_OS,"sample_http_fota_download_task++++++++++\n");
	
	ret = (atbm_wifi_is_connect_ok() && atbm_wifi_is_get_ipaddr_ok());
	if(ret == TRUE){
		ota_status = HTTP_OTA_START;
		
		UART_SendString("OTA START\n");	

		sample_http_ota_update_status(ota_status, 0);                         //OTA status...
		
		ret = sample_httpclient_connect(&sample_ota_httpclient_socket, get_url);  //TCP connect...

		sample_http_ota_update_status(HTTP_OTA_DOWNLOADING, 0);                   

		if (!ret) {
			ret = sample_http_ota_retrieve_get(buf, HTTP_OTA_BUF_SIZE, get_url);           //http requst and download...    
			if(!ret){
				//download success		
				sample_http_ota_update_status(HTTP_OTA_INSTALLING, 100);
			}else
				{
					sample_http_ota_update_status(HTTP_OTA_DOWNLOAD_ERR, 100);
				}
		}else {
			sample_http_ota_update_status(HTTP_OTA_DOWNLOAD_ERR, 100);
		}

		iot_printf ("Download result = %d \r\n", ret);    

		sample_httpclient_close(sample_ota_httpclient_socket);                    //close TCP  connection...
		os_free(buf);
		buf = NULL; 

		if(ret){
			UART_SendString("OTA ERROR(%d)\n", ret);
			goto out;
		}

		// download success
		if(!ret){
			ota_status = HTTP_OTA_SUCCEED;
			sample_http_ota_update_status(ota_status, 100);		
			vTaskDelay(10);

			ret = flash_updatafwFlag_reboot(0);
			if(ret != 0){
				UART_SendString("OTA ERROR, CHECK ERR\n");
			}else{
				UART_SendString("OTA SUCCESS, REBOOT\n");
				mdelay(2000);
				system_reboot();
			}
		}
	}else{
		UART_SendString("OTA ERROR(%d)\n", ret);
		os_free(buf);
		buf = NULL; 
	}
out:
	if (parameter)
	{
		os_free(parameter);
	
	}
	sample_ota_thread_start = 0;
}


/*create sample http ota task */
FLASH_FUNC void sample_http_ota_APP_Init(char * http_url)
{
	if (sample_ota_thread_start == 0)
	{	
		char* phttp_url = (char*)os_malloc(strlen(http_url) + 1);
		if (phttp_url == NULL)
		{
			iot_printf("sample_http_ota_APP_Init malloc failed\n");
			return;
		}
		strcpy(phttp_url, http_url);
		iot_printf("http_ota_APP_Init main+++ \n");
		sample_ota_thread_start = 1;
		sys_thread_new("http_ota", sample_http_fota_download_task, phttp_url,2048,CONFIG_TCPAPP_THREAD_PRIORITY);
        phttp_url = NULL;
	}
}


