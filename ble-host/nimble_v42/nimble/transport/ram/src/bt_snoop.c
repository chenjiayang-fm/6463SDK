#include "bt_snoop.h"
#include "cfg_cw1260_iot_fpga.h"

#ifdef BT_SNOOP

extern unsigned int hal_get_os_ms_time(void);
extern unsigned int hal_get_os_us_time(void);


int btsnoop_fd = -1;
uint32_t btsnoop_timer=0;

//static const uint64_t BTSNOOP_EPOCH_DELTA = 0x00dcddb30f2f8000ULL;
//static const uint8 BTSNOOP_EPOCH_DELTA[8] = {0x00,0xdc,0xdd,0xb3,0x0f,0x2f,0x80,0x00};
#if USE_HI_SDIO
extern SEC_TEXT_SDIO_FUNC int LMACtoUMAC_EventIndicationSdio(u8 InterfaceId,u16 EventId,u8 *buffer,int len);
#endif
void send_data_linux(u8 *buffer,int len)
{
#if USE_HI_SDIO

	uint8 data[504];
	int rc;
	memset(data,0,504);
	data[0]=len;
	memcpy(&data[1],buffer,len);
	rc=LMACtoUMAC_EventIndicationSdio(0,0x2323,data,len+1);

	if(rc)
	{
		Console_SetPolling(1);
		printf(" hci send error=0x%x\n",rc);
		Console_SetPolling(0);
	}
#endif
}
void convert_to_us(uint32_t ms, uint32_t us, uint8_t *byte_array) {
    // 将毫秒转换为微秒
    uint32_t ms_in_us = ms * 1000;
	uint8_t byte_array_64[8];
	memset(byte_array_64,0,8);
	uint32_t temp_us=0;
	us=us%1000;
	if(ms<=4294966)//不会溢出32bit
	{
		ms=ms * 1000;
	}
	else
	{
		temp_us=(ms-4294967)*1000;
		ms=4294966*1000;
	}
	ms=ms+us;

    // 将毫秒转换后的微秒时间分解为 4 个字节
    byte_array[0] = (temp_us >> 24) & 0xFF;
    byte_array[1] = (temp_us >> 16) & 0xFF;
    byte_array[2] = (temp_us >> 8) & 0xFF;
    byte_array[3] = temp_us & 0xFF;

    // 将不超过 1000 微秒的部分分解为 4 个字节
    byte_array[4] = (ms >> 24) & 0xFF;
    byte_array[5] = (ms >> 16) & 0xFF;
    byte_array[6] = (ms >> 8) & 0xFF;
    byte_array[7] = ms & 0xFF;
}


void be_store_32(uint8_t *buffer,uint32_t value)
{
	uint8_t index = 0;
	
	buffer[index++] = (uint8_t)(value >> 24);
	buffer[index++] = (uint8_t)(value >> 16);
	buffer[index++] = (uint8_t)(value >> 8);
	buffer[index++] = (uint8_t)(value);
}

void be_store_64(uint8_t *buffer,uint8_t * value)
{
	uint8_t index = 0;
	
	buffer[index++] = value[0];
	buffer[index++] = value[1];
	buffer[index++] = value[2];
	buffer[index++] = value[3];
	buffer[index++] = value[4];
	buffer[index++] = value[5];
	buffer[index++] = value[6];
	buffer[index++] = value[7];
} 

void btsnoop_open(void)
{
    int rc=0;
	uint8_t data[] = {
		  'b', 't', 's', 'n', 'o', 'o', 'p',  // "btsnoop"
		  0, 0, 0, 0,						  // 四个空字节
		  1,								  // 0x01
		  0, 0, 							  // 两个空字节
		  3, 0xea							  // 0x03 和 0xea
	 };

	//??????????
	//btsnoop_fd = open(file_name, O_RDWR | O_CREAT, S_IRWXU | S_IRGRP | S_IROTH|O_TRUNC);  
	if (btsnoop_fd != 1) 
	{  
		#if USE_HI_SDIO
		if(HOST_SDIO_INIT_DONE()==0){		
			//DBG_Printf("sdio not init btsnoop_open\n");
		}
		else
		#endif
		{
			//send_data_linux(data,sizeof(data));
			if(!rc)
			{
				btsnoop_fd=1;
				btsnoop_timer=0;
			}
		}
	}  
		
}

uint8_t btsnoop_close(void)
{
	if(-1 != btsnoop_fd)
	{//????
		//close(btsnoop_fd);
		btsnoop_fd = -1;
	}	
}

uint8_t btsnoop_write(uint8_t type,uint8_t in,uint8_t *data,uint16_t data_len)
{
	int i;
	uint32_t orig_len = 0;
	uint32_t include_len = 0;
	uint32_t flags = 0;
	uint32_t drops = 0;
	uint32_t timestamp = 0;
	uint32_t tv_usec;
	uint8 timestamp_64_s[8];
	uint8 time_us[8];
	uint8 btsnoop_data[500];
	uint16 bt_data_len=0;
	btsnoop_open();
	if(btsnoop_fd != -1)
	{
		#if USE_HI_SDIO==0
		Console_SetPolling(1);
		#endif
		if(TRANSPORT_TYPE_CMD == type)
		{
			flags = 2;
			#if USE_HI_SDIO==0
			printf(">L");
			#endif
		}
		else if(TRANSPORT_TYPE_ACL == type)
		{

			flags = in;
			#if USE_HI_SDIO==0
			if(in)
				printf("<A");
			else
				printf(">A");
			#endif
		}
		else if(TRANSPORT_TYPE_EVT == type)
		{
			flags = 3;
			#if USE_HI_SDIO==0
			printf("<C");
			#endif
		}
		#if USE_HI_SDIO==0
		Console_SetPolling(0);
		#endif
		uint32_t tv_msec;
		tv_msec=hal_get_os_ms_time();
		tv_usec=hal_get_os_us_time();
		if(!btsnoop_timer)
		{
			btsnoop_timer=tv_msec;
		}
		Console_SetPolling(1);
		printf("\n%umsf\n",tv_msec-btsnoop_timer);
		Console_SetPolling(0);
		#if USE_HI_SDIO		
		convert_to_us(tv_msec,tv_usec,time_us);
	// 现在，‌ts.tv_sec和ts.tv_nsec包含了从系统启动以来的秒数和纳秒数
		be_store_32((uint8_t *)&orig_len,data_len);
		//printf("orig_len = %x,data_len = %x\r\n",orig_len,data_len);
		
		be_store_32((uint8_t *)&include_len,data_len);
		///printf("include_len = %x,data_len = %x\r\n",include_len,data_len);
		
		be_store_32((uint8_t *)&flags,flags);
		//printf("flags = %x,flags = %x\r\n",flags,flags);
		
		//be_store_32((uint8_t *)&drops,0);
		//printf("drops = %x,drops = %x\r\n",drops,drops);
		
		//be_store_64(timestamp_64_s,time_us);
		memcpy(timestamp_64_s,time_us,8);
		//printf("timestamp = %lx,tv_usec = %lx\r\n",timestamp,tv_usec);
#if 0
		iot_printf("data_len=0x%x\n",data_len);
		for(i=0;i<data_len;i++)//
		{
			iot_printf("0x%x ",data[i]);
		}
		iot_printf("\n");
#endif
		memset(btsnoop_data,0,500);
        memcpy(btsnoop_data,&orig_len,4);//1
		bt_data_len=bt_data_len+4;

		memcpy(btsnoop_data+bt_data_len,&include_len,4);//2
		bt_data_len=bt_data_len+4;

		memcpy(btsnoop_data+bt_data_len,&flags,4);//3
		bt_data_len=bt_data_len+4;

		memcpy(btsnoop_data+bt_data_len,&drops,4);//4
		bt_data_len=bt_data_len+4;

		memcpy(btsnoop_data+bt_data_len,timestamp_64_s,8);//5
		bt_data_len=bt_data_len+8;
		
		memcpy(btsnoop_data+bt_data_len,data,data_len);//6
		bt_data_len=bt_data_len+data_len;
		send_data_linux(btsnoop_data,bt_data_len);
		#endif
	}
	return 0;
	
}


#endif









