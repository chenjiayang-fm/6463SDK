
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <hal.h>
#include <stdio.h>
#include "joylink_log.h"
#include "lwip/netdb.h"
#include "lwip/api.h"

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
#include "http_client.h"
#include "joylink_porting_layer.h"
#include "joylink_auth_crc.h"
#include "app_flash_param.h"
#include "os_api.h"


//char ota_http_get[]   = "GET %s HTTP/1.1\r\n";
char ota_http_accept[]= "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n";
char ota_http_agent[] =	"User-Agent: Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537(KHTML, like Gecko) Chrome/47.0.2526Safari/537.36\r\n";
//char ota_http_host[]  =	"Host: %s\r\n";
char ota_http_live[]  =	"Connection: keep-alive\r\n";
char ota_http_end[]  =	"\r\n";

static char host[64] = {0};		 
/*
function: parse_http_url
input:    url
output: 
host
port
filename, the file name can be used as downloaded filename
*/
FLASH_FUNC void parse_http_url(const char *url, char *host, int *port, char *file_name)
{
	int j = 0, uri_start = 0; 
	int i = 0;
	int start = 0;
	*port = 80;
	char *url_header[] = {"http://", "https://", NULL};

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
}


FLASH_FUNC  int parse_http_header(const char *response,  struct HTTP_RES_HEADER *resp)
{
	/*获取响应头的信息*/
	//struct HTTP_RES_HEADER resp;
    int ret = 0;
	char *pos = strstr(response, "HTTP/");
	if (pos)//获取返回代码
		sscanf(pos, "%*s %d", &resp->status_code);

	pos = strstr(response, "Content-Type:");
	if (pos)//获取返回文档类型
		sscanf(pos, "%*s %s", resp->content_type);

	pos = strstr(response, "Content-Length:");
	if (pos)//获取返回文档长度
		sscanf(pos, "%*s %ld", &resp->content_length);

	return ret;
}

FLASH_FUNC void get_ip_addr(char *host_name, char *ip_addr)
{
	/*通过域名得到相应的ip地址*/
	int i = 0;
	log_info("get_ip_addr host name:%s \n",host_name);
	struct hostent *host = gethostbyname(host_name);//此函数将会访问DNS服务器

	
	if (!host)
	{
		log_info("get_ip_addr host == NULL, return\n");
		ip_addr = NULL;
		return;
	}

	for (i = 0; host->h_addr_list[i]; i++)
	{
		strcpy(ip_addr, inet_ntoa( * (struct in_addr*) host->h_addr_list[i]));
		break;
	}
}



struct ota_fw_header_old
{
	unsigned int fw1_length;
	unsigned int fw2_length;
};


char *fw_file1 = "fw_update1.bin";
char *fw_file2 = "fw_update2.bin";


#define HTTP_BLOCKSIZE 512 // data segment size

unsigned long httpFW1BlockIndex = 0;
unsigned long httpFW2BlockIndex = 0;





FLASH_FUNC int http_store_block(char * file_name,unsigned char *buf,int len)
{
	if((httpFW1BlockIndex == 0)&&(httpFW2BlockIndex == 0))
		return 0;

	///todo save to flash
	//
	if(os_memcmp(file_name,"fw_update1.bin",strlen("fw_update1.bin"))==0){
		if(httpFW1BlockIndex == 1){
			//iot_printf("flash_updatafw1_erase \n");
			flash_updatafw1_block_erase();
		}
		log_debug("http_store_block fw1 httpFW1BlockIndex:%d len 0x%x\n",httpFW1BlockIndex, len);
		flash_updatafw1_write((httpFW1BlockIndex-1)*HTTP_BLOCKSIZE,buf,len);
	}
	else if(os_memcmp(file_name,"fw_update2.bin",strlen("fw_update2.bin"))==0){
		if(httpFW2BlockIndex == 1){
			//iot_printf("flash_updatafw2_erase \n");
			flash_updatafw2_block_erase();
		}
		log_debug("http_store_block fw2 httpFW2BlockIndex:%d len 0x%x\n",httpFW2BlockIndex, len);
		flash_updatafw2_write((httpFW2BlockIndex - 1)*HTTP_BLOCKSIZE,buf,len);
	}
	else if(os_memcmp(file_name,"fw_update3.bin",strlen("fw_update3.bin"))==0){
		flash_updatafwFlag_write();
	}
	return 0;
}



SEC_TEXT_L0_FUNC int  ota_flash_update()
{
	int ret = 0;
	ret = flash_updatafwFlag_write();
	return ret;
}


FLASH_FUNC uint32_t  http_download(int client_socket, long content_length)
{
	
	long hasrecieve = 0;        

	int packet_size = HTTP_BLOCKSIZE;
	int received_pkt_len = HTTP_BLOCKSIZE;
	int buf_len = packet_size;
	int len;
	//unsigned char *flash_data_addr;
	int read_counter = 0;
	unsigned int fw1_length = 0;
	unsigned int fw2_length = 0;
	int data_left_size = content_length;

	struct ota_fw_header *pota_header;

	char *buf = (char *) malloc(packet_size * sizeof(char));

	if(buf == NULL)
		{	
			log_info("http_download malloc error\n");
			return 0;
		}else
			{
		//	log_info("http_download malloc done!\n");
			}
		
	memset(buf, '\0', packet_size);

	/*get fw header and parse  fw file size.*/
	len = read(client_socket, buf, buf_len);
	
	if(len == buf_len)
	{	
		pota_header= (struct ota_fw_header * )&buf[0];
		fw1_length = pota_header->fw1_length;
		fw2_length = pota_header->fw2_length;
		log_debug("down header fw1 size:0x%x, fw2 size: 0x%x\n", fw1_length, fw2_length);
	}else
	{
		log_debug("first packet download error len:0x%x\n", len);
		return 0;
	}

	//download  firmware 
	while (hasrecieve < content_length)
	{
		received_pkt_len = 0;

        if((data_left_size < buf_len)&&(data_left_size >0)) //last packet.
        {
       	   buf_len = data_left_size;
        }
		len = read(client_socket, buf, buf_len);

		hasrecieve += len;

		received_pkt_len = received_pkt_len + len;

		//flash write in page size, so here collect more...
		read_counter = 0;
		while((received_pkt_len < packet_size)&&(received_pkt_len + hasrecieve < content_length)&&(data_left_size >= packet_size))  {

			len = read(client_socket, (unsigned char *)(buf + received_pkt_len), (packet_size - received_pkt_len));
			
			if(len > 0)
			{
				hasrecieve += len;			
				received_pkt_len = received_pkt_len + len;
			}
			if(read_counter > 10)
			{
				log_debug("time out\n ");
				break;
			}
			read_counter = read_counter + 1;
			if(read_counter >5)
			{
				log_debug("WWWWWWWWWW read not complete delay ..................hasrecieve:%d content_length: %d\n", hasrecieve, content_length);
			
				mdelay(10);  
			}			
		}

		if(hasrecieve <= fw1_length)  /*save fw1 part to flash */
		{
			//printf("fw1 hasrecieve %d, pota_header->fw1_length %d first 2bytes [0x%x 0x%x]\n",  hasrecieve, fw1_length,buf[0], buf[1]); 
			httpFW1BlockIndex = httpFW1BlockIndex +1;
			http_store_block(fw_file1,(unsigned char*)buf,received_pkt_len);
		}else  /*save fw2 part to flash */
		{
		//	printf("fw2 hasrecieve %d, pota_header->fw1_length %d first 2bytes [0x%x 0x%x]\n",  hasrecieve, fw2_length, buf[0], buf[1]); 
			httpFW2BlockIndex = httpFW2BlockIndex + 1;
			http_store_block(fw_file2,(unsigned char*)buf,received_pkt_len);
		}

		data_left_size = content_length - hasrecieve - HTTP_BLOCKSIZE;


		log_debug("received %d, retrieve %d total revceived %d, total_length %d left_size:%d\n", received_pkt_len, buf_len, hasrecieve, content_length, data_left_size); 


		memset(buf, '\0', sizeof(packet_size));


		joylink_fota_set_upgrade_status(FOTA_STATUS_DOWNLOAD, (hasrecieve*100)/content_length, FOTA_ERROR_CODE_NONE);



		if ((hasrecieve + HTTP_BLOCKSIZE)  >= content_length)
		{
		   log_debug("done data received %d, retrieve %d total revceived %d, total_length %d read_counter:%d\n", received_pkt_len, buf_len, hasrecieve, content_length, read_counter); 
			break;
		}
	}

	free(buf);
	buf = NULL;
	//log_info("http_download mem free!\n");
	hasrecieve = hasrecieve + HTTP_BLOCKSIZE;
	log_debug("WWWWWWWWWW Done data received %d, retrieve %d total revceived %d, total_length %d\n", received_pkt_len, buf_len, hasrecieve, content_length); 
	return hasrecieve;
}

FLASH_FUNC int httpclient_get_response_code(int http_socket)
{
	return 200;  //fixme to be done 
}


FLASH_FUNC int httpclient_recv_response(int http_socket, struct ota_http_client_data *client_data)
{

	int ret = 0;
	int mem_size = 1024;
	int length = 0;
	int len;
	int i = 0, read_counter = 0;
	struct HTTP_RES_HEADER resp;
	
	char *buf = (char *) malloc(16 * sizeof(char));
	char *response = (char *) malloc(mem_size * sizeof(char));
	

   if((buf == NULL )||(response == NULL))  
	{	
		log_info("httpclient_recv_response malloc error\n");
		return -1;
	}else
		{
		//log_info("httpclient_recv_response malloc done!\n");
		}	
	


	memset(buf, '\0', 16*sizeof(char));
	memset(response, '\0', mem_size*sizeof(char));

	
	log_info("parsing http response header");
	read(http_socket, response, 200);
	length += 200;
	while ((len = read(http_socket, buf, 1)) != 0)
	{
	
		buf[len] = '\0';
		strcat(response, buf);

		//找到响应头的头部信息
		int flag = 0;
		for (i = strlen(response) - 1; response[i] == '\n' || response[i] == '\r'; i--, flag++);
		if (flag == 4)//连续两个换行和回车表示已经到达响应头的头尾, 即将出现的就是需要下载的内容
			break;   
		length += len;
		read_counter = read_counter + 1;
	}

	parse_http_header(response, &resp);
	log_info("parse_http_header  done!\n");
	

	log_info("\tHTTP response: %d\n", resp.status_code);
	if (resp.status_code != 200)
	{
		log_info("Error, response status: %d\n", resp.status_code);	
		sys_heapShow(MEM_SRAM);
		free(buf);
		buf = NULL;
		free(response);
		response = NULL;
		return 0;
	}
	log_info("\tHTTP TYPE:%s\n", resp.content_type);
	log_info("\tHTTP total length: %ld\n\n", resp.content_length);

	memcpy(client_data->response_buf,resp.content_type, strlen(resp.content_type) );
	//log_info("\tHTTP TYPE:%s\n", client_data->content_type);

	client_data->response_buf_len = resp.content_length;

	
	//log_info("httpclient_recv_response func done!\n");
	
	free(buf);
	buf = NULL;
	free(response);
	response = NULL;
	//log_info("httpclient_recv_response mem free done!\n");	
	
	return ret;

}


#define HTTP_REQ_FILED_LEN 128
FLASH_FUNC int httpclient_send_request(int http_socket, char const *get_url, ota_httpclient_data_t *client_data)
{
	int ret = 0;
	char *tmp;
	
	char *ota_http_get = (char *)malloc(HTTP_REQ_FILED_LEN);	
	
	
	tmp = (char*)client_data->response_buf;
	
	memset(ota_http_get, '\0', HTTP_REQ_FILED_LEN);

	sprintf(ota_http_get, "GET %s HTTP/1.1\r\n", get_url);	
    memcpy(tmp, ota_http_get, strlen(ota_http_get));
	tmp = tmp + strlen(ota_http_get);
	//printf("GET=>:%s\n", ota_http_get);

	
	memcpy(tmp, ota_http_accept, sizeof(ota_http_accept));
	tmp = tmp + strlen(ota_http_accept);
	
	memcpy(tmp, ota_http_agent, sizeof(ota_http_agent));
	tmp = tmp + strlen(ota_http_agent);
	
	memset(ota_http_get, '\0', HTTP_REQ_FILED_LEN);
	sprintf(ota_http_get, "Host: %s\r\n", host);	
	memcpy(tmp, ota_http_get, strlen(ota_http_get));
	tmp = tmp + strlen(ota_http_get);
	//printf("host=>:%s\n", ota_http_get);
	
	memcpy(tmp, ota_http_live, sizeof(ota_http_live));
	tmp = tmp + strlen(ota_http_live);
	
	memcpy(tmp, ota_http_end, sizeof(ota_http_end));

	free(ota_http_get);
	ota_http_get = NULL;
#if 0
	sprintf(client_data->response_buf, \
		"GET %s HTTP/1.1\r\n"\
		"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n"\
        "User-Agent: Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537(KHTML, like Gecko) Chrome/47.0.2526Safari/537.36\r\n"\
		"Host: %s\r\n"\
		"Connection: keep-alive\r\n"\
		"\r\n"\
		,get_url, host);
#endif

	log_info("5: sending http request...");
	ret = write(http_socket, (char*)client_data->response_buf, strlen(client_data->response_buf));	
	return ret;

}


FLASH_FUNC int httpclient_connect(int *http_socket, char const *url)
{
	
	char ip_addr[16] = {0};			
	int  port = 80;					
	char *file_name_uri = (char *)malloc(128);		
	
	memset(file_name_uri, '\0', 128);


	log_info("1,parsing host name and filename...");
	parse_http_url(url, host, &port, file_name_uri);


	log_info("2: get host ip address fron DNS server...");
	get_ip_addr(host, ip_addr);        

	log_info("get_ip_addr ip_addr:%s \n", ip_addr);
	if (strlen(ip_addr) == 0)
	{	
		log_info("error IP address invalid!!\n");
		
		get_ip_addr(host, ip_addr);  
		if (strlen(ip_addr) == 0)
		{	
			log_info("error IP address invalid!!!\n");
			free(file_name_uri);
			return -1;
		}
	}

	
	log_info("Url: %s\n", url);
	log_info("Hostname: %s %s %d\n", host, ip_addr, port);
	log_info("Filename: %s\n\n", file_name_uri);



	log_info("3: create TCP socket");
	int client_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (client_socket < 0)
	{
		log_info("create socket error: %d\n", client_socket);
		free(file_name_uri);
		return (-1);
	}

	
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = inet_addr(ip_addr);
	addr.sin_port = htons(port);
	
	log_info("4: connect with remote host...");
	int res = connect(client_socket, (struct sockaddr *) &addr, sizeof(addr));
	if (res == -1)
	{
		log_info("connect with remote host failed, error: %d\n", res);
		free(file_name_uri);
		return (-1);
	}

	*http_socket = client_socket;
	log_info("connect with remote host succeed:%d \n" ,client_socket);   
	free(file_name_uri);
	return 0;
}


FLASH_FUNC int httpclient_close(int _g_fota_httpclient)
{
	int ret = 0;
	ret = shutdown(_g_fota_httpclient, 2);
	return ret;
}

