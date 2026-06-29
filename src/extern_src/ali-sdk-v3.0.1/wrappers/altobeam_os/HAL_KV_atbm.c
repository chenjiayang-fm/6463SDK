#include "hal.h"
#include "app_flash_param.h"
#include "awss_reset.h"


#define  LINKKIT_KV_PARAMS_ADDR FLASH_USR_DATA_SECTION_ADDR
#define FLASH_MASK               FLASH_OFFSET_MASK


struct linkkit_kv_flash{
	int valid;
	int reset;
};
DTCM_ZI struct linkkit_kv_flash  g_kv;

FLASH_FUNC void flash_user_KV_read(u32 addr,u8 *data,int len)
{

	memcpy(data,(unsigned char*)addr,len);

	//log_info("-->flash_user_KV_read data[0]:0x%x\n",data[0]);
}


NO_FLASH_FUNC void flash_user_KV_erase(u32 addr, int len)
{
	int i =0;

	for(i=addr; i<addr + len;i+=DEVICE_SECTOR_SIZE)
	{
		flash_sector_erase(i&FLASH_MASK);
	}
}



NO_FLASH_FUNC void flash_user_KV_write(u32 addr,u8 *data,int len)
{
	int i =0;
	for(i=addr; i<addr + len;i+=DEVICE_SECTOR_SIZE)
	{
		flash_sector_erase(i&FLASH_MASK);
	}

	//device program time
	for(i=0; i< len;i+=DEVICE_PAGE_SIZE)
	{
		//if(flash_page_program((i+addr)&FLASH_MASK,(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		if(flash_page_program((i+addr)&FLASH_MASK,(UINT32 *)(data+i),DEVICE_PAGE_SIZE)!= FLASH_SUCCESS)
		{
			iot_printf("flash_page_program error! page addr=0x%x  i=%d\t", addr, i);
			break;
		}
	}

}

NO_FLASH_FUNC void flash_kv_config_save(void)
{
	struct linkkit_kv_flash *flash_data = (struct linkkit_kv_flash *)LINKKIT_KV_PARAMS_ADDR;

	if(memcmp(flash_data,&g_kv,sizeof(g_kv))){
		iot_printf("flash_kv_config_save len=%d\n",sizeof(g_kv));
		flash_user_KV_write(LINKKIT_KV_PARAMS_ADDR,(unsigned char*)&g_kv,sizeof(g_kv));
	}
}


FLASH_FUNC void flash_kv_config_get(void)
{

	struct linkkit_kv_flash *flash_data = (struct linkkit_kv_flash *)LINKKIT_KV_PARAMS_ADDR;
	
	if((g_kv.valid != BOOT_VALID_FLAG) && (flash_data->valid == BOOT_VALID_FLAG)){
		memcpy(&g_kv,flash_data,sizeof(g_kv));
	}

	
}


int HAL_Kv_Set(const char *key, const void *val, int len, int sync)
{
	if(memcmp(AWSS_KV_RST,key,strlen(key))==0){
		flash_kv_config_get();
		g_kv.valid= BOOT_VALID_FLAG;
		g_kv.reset = 1;
		flash_kv_config_save();
   		return 0;//kv_set(key, (void *)val, len);
	}
    else {
		return -1;
    }
}
int HAL_Kv_Get(const char *key, const void *val, int len, int sync)
{

	if(memcmp(AWSS_KV_RST,key,strlen(key))==0){		 
		 struct linkkit_kv_flash *flash_data = (struct linkkit_kv_flash *)LINKKIT_KV_PARAMS_ADDR;
		 flash_kv_config_get();

		 return flash_data->reset;//kv_set(key, (void *)val, len);
	}
    else {
		return -1;
    }
}






