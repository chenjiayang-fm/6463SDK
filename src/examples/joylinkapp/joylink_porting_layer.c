//#include "hal_sys.h"
#include "lwip/sys.h"
#include "joylink_porting_layer.h"
#include "joylink_log.h"
#include "joylink_ret_code.h"
#include "joylink_dev.h"
#include "joylink_auth_crc.h"
#include "flash.h"
#include "http_client.h"
#include "app_flash_param.h"
#include "hal.h"
#include "atbm_wifi_driver_api_export.h"

#define JD_JOYLINK_V2 1

#ifdef JD_JOYLINK_V2
#define  JD_JOYLINK_PARAMS_ADDR FLASH_USR_DATA_SECTION_ADDR
#endif

#define FLASH_MASK               FLASH_OFFSET_MASK

joylink_fota_ctx_t _g_fota_ctx;
//httpclient_t _g_fota_httpclient = {0};
static int _g_fota_httpclient = 0; //http socket.

extern struct atbmwifi_vif * g_vmac;

static const char fota_status_desc[][24] = {
	{"downloading"},
	{"crc32 not match"},
	{"download fail"},
	{"connect server fail"}
};

unsigned char testdata[16];


FLASH_FUNC void flash_user_jk_read(u32 addr,u8 *data,int len)
{

	memcpy(data,(unsigned char*)addr,len);

	log_info("-->flash_user_jk_read data[0]:0x%x\n",data[0]);
}


SEC_TEXT_L0_FUNC void flash_user_jk_erase(u32 addr, int len)
{
	int i =0;

	for(i=addr; i<addr + len;i+=DEVICE_SECTOR_SIZE)
	{
		flash_sector_erase(i&FLASH_MASK);
	}
}



SEC_TEXT_L0_FUNC void flash_user_jk_write(u32 addr,u8 *data,int len)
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

SEC_TEXT_L0_FUNC void flash_joylinkv2_config_save(void)
{
	JLPInfo_t *flash_data = (JLPInfo_t *)JD_JOYLINK_PARAMS_ADDR;

	if(memcmp(flash_data,&_g_lightMgr.jlp,sizeof(_g_lightMgr.jlp))){
		iot_printf("joylink flash_param_config_save len=%d\n",sizeof(_g_lightMgr.jlp));
		flash_user_jk_write(JD_JOYLINK_PARAMS_ADDR,(unsigned char*)&_g_lightMgr.jlp,sizeof(_g_lightMgr.jlp));
	}
}


FLASH_FUNC void flash_joylinkv2_config_get(void)
{

	uint8 mac_addr[6];
	JLPInfo_t *flash_data = (JLPInfo_t *)JD_JOYLINK_PARAMS_ADDR;
	log_info("-->flash_data->uuid %s _g_lightMgr.jlp.uuid:%s\n",flash_data->uuid,  _g_lightMgr.jlp.uuid);
	if(!memcmp(&flash_data->uuid[0],_g_lightMgr.jlp.uuid,strlen(_g_lightMgr.jlp.uuid)))
	{
		log_info("-->found equal uuid:%d\n", _g_lightMgr.jlp.uuid);

		memcpy(&_g_lightMgr.jlp,flash_data,sizeof(_g_lightMgr.jlp));
	}
	iot_printf("%s\n", _g_lightMgr.jlp.mac);

	atbm_wifi_get_mac_addr(mac_addr);
	sprintf(_g_lightMgr.jlp.mac, "%02x:%02x:%02x:%02x:%02x:%02x", mac_addr[0], 
																	mac_addr[1], 
																	mac_addr[2],
																	mac_addr[3], 
																	mac_addr[4], 
																	mac_addr[5]);

	log_info("-->joylink_server:%s %s\n", _g_lightMgr.jlp.joylink_server, _g_lightMgr.jlp.mac);
	log_info("-->joylink_server port:%d\n", _g_lightMgr.jlp.server_port);
	log_info("-->feedid:%s:accesskey:%s\n", _g_lightMgr.jlp.feedid, _g_lightMgr.jlp.accesskey);

}


FLASH_FUNC void joylink_v2_init()
{
	return;
}

/*
FLASH_FUNC void joylink_v2_task(void *args)
{
joylink_main_start();
}
*/


FLASH_FUNC void* joylink_malloc(size_t sz)
{
	void *buf = NULL;
	buf = kmalloc(sz);

	if(NULL == buf)
		log_error("joylink_malloc() Error! size:%d", sz);
	return  buf;

}

FLASH_FUNC void joylink_free(void *ptr)
{
	if(ptr)
	{
		kfree(ptr);
		ptr = NULL;
	}
}

#if 0
FLASH_FUNC int joylink_get_feedid(char *buf, unsigned int buf_sz)
{
	nvdm_status_t status;

	status = nvdm_read_data_item(
		"User",
		"joylink_feedid",
		buf,
		&buf_sz);

	// log_debug("joylink_get_feedid() status:%d, buf_sz:%d", status, buf_sz);

	if('\0' == *buf)
		return 1;

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_set_feedid(const char *json_in)
{
	nvdm_status_t status;

	status = nvdm_write_data_item(
		"User",
		"joylink_feedid",
		NVDM_DATA_ITEM_TYPE_STRING,
		(uint8_t *)json_in,
		strlen(json_in));

	// log_debug("joylink_set_feedid() status:%d", status);

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_get_accesskey(char *buf, unsigned int buf_sz)
{
	nvdm_status_t status;

	status = nvdm_read_data_item(
		"User",
		"joylink_accesskey",
		buf,
		&buf_sz);

	// log_debug("joylink_get_accesskey() status:%d, buf_sz:%d", status, buf_sz);

	if('\0' == *buf)
		return 1;

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_set_accesskey(const char *json_in)
{
	nvdm_status_t status;

	status = nvdm_write_data_item(
		"User",
		"joylink_accesskey",
		NVDM_DATA_ITEM_TYPE_STRING,
		(uint8_t *)json_in,
		strlen(json_in));

	// log_debug("joylink_set_accesskey() status:%d", status);

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_get_localkey(char *buf, unsigned int buf_sz)
{
	nvdm_status_t status;

	status = nvdm_read_data_item(
		"User",
		"joylink_localkey",
		buf,
		&buf_sz);

	// log_debug("joylink_get_localkey() status:%d, buf_sz:%d", status, buf_sz);

	if('\0' == *buf)
		return 1;

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_set_localkey(const char *json_in)
{
	nvdm_status_t status;

	status = nvdm_write_data_item(
		"User",
		"joylink_localkey",
		NVDM_DATA_ITEM_TYPE_STRING,
		(uint8_t *)json_in,
		strlen(json_in));

	// log_debug("joylink_set_localkey() status:%d", status);

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_get_server_info(char *buf, unsigned int buf_sz)
{
	nvdm_status_t status;

	status = nvdm_read_data_item(
		"User",
		"joylink_server_info",
		buf,
		&buf_sz);

	// log_debug("joylink_get_server_info() status:%d, buf_sz:%d", status, buf_sz);

	if('\0' == *buf)
		return 1;

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_set_server_info(const char *json_in)
{
	nvdm_status_t status;

	status = nvdm_write_data_item(
		"User",
		"joylink_server_info",
		NVDM_DATA_ITEM_TYPE_STRING,
		(uint8_t *)json_in,
		strlen(json_in));

	// log_debug("joylink_set_server_info() status:%d", status);

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_get_version(char *buf, unsigned int buf_sz)
{
	nvdm_status_t status;

	status = nvdm_read_data_item(
		"User",
		"joylink_version",
		buf,
		&buf_sz);

	// log_debug("joylink_get_version() status:%d, buf_sz:%d", status, buf_sz);

	if('\0' == *buf)
		return 1;

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

FLASH_FUNC int joylink_set_version(const char *json_in)
{
	nvdm_status_t status;

	status = nvdm_write_data_item(
		"User",
		"joylink_version",
		NVDM_DATA_ITEM_TYPE_STRING,
		(uint8_t *)json_in,
		strlen(json_in));

	// log_debug("joylink_set_version() status:%d", status);

	return (NVDM_STATUS_OK == status) ? 0 : 1;
}

#endif

#if 1
extern int httpclient_get_response_code(int http_socket);

FLASH_FUNC void joylink_fota_set_upgrade_status(joylink_fota_status_t status, uint32_t progress, joylink_fota_error_code_t error_code)
{
	_g_fota_ctx.upgrade_status = status;
	_g_fota_ctx.progress = progress;
	_g_fota_ctx.error_code = error_code;
}

FLASH_FUNC int32_t joylink_fota_http_retrieve_get(char* buf, uint32_t len, uint32_t *crc32)
{
	if(!crc32){
		return -1;
	}

	int32_t ret = 0; //HTTPCLIENT_ERROR_CONN;
	ota_httpclient_data_t client_data = {0};
	char *get_url = _g_fota_ctx.download_url;
	int32_t total_received = 0;
	uint32_t crc = 0;
	uint32_t fw_file_len = 0;



	client_data.response_buf = ( char *)buf;
	client_data.response_buf_len = len;

	ret = httpclient_send_request(_g_fota_httpclient, get_url, &client_data);
	log_info("-->httpclient_send_request _g_fota_httpclient:%d ret:%d\n", _g_fota_httpclient, ret);
	if (ret < 0) {
		joylink_fota_set_upgrade_status(FOTA_STATUS_FAILURE, 0, FOTA_ERROR_CODE_DOWNLOAD_ERROR);
		return ret;
	}
	//log_debug("httpclient_send_request done!\n");


	ret = httpclient_recv_response(_g_fota_httpclient, &client_data);
	if (ret < 0) {
		return ret;
	}
	fw_file_len = client_data.response_buf_len; //save file size

	log_info("-->httpclient_recv_response ret:%d fw length:%d \n", ret, fw_file_len);


	total_received = http_download(_g_fota_httpclient, fw_file_len);

#if 0
	do {

		client_data.response_buf_len = FOTA_BUF_SIZE;
		//log_info("_g_fota_httpclient :%d read length:%d \n",_g_fota_httpclient,  client_data.response_buf_len);
		http_socket = (int)_g_fota_httpclient;
		log_info("len: %d read length:%d \n", len,buf_len);

		len = read(http_socket, tmp_buf, buf_len);

		log_info("len: %d read length:%d \n", len,buf_len);

		len = read(_g_fota_httpclient, client_data.response_buf, client_data.response_buf_len);

		//if (recv_temp == 0){
		//    recv_temp = client_data.response_buf_len;
		// }

		//data_len = strlen(client_data.response_buf);
		data_len = len;
		total_received += len;
		//recv_temp = client_data.response_buf_len;
		//hal_sleep(100);/* Print log may block other task, so sleep some ticks */

		//   write_ret = fota_write(FOTA_PARITION_TMP, (const uint8_t*)client_data.response_buf, data_len);
		//   if (FOTA_STATUS_OK != write_ret) {
		//      printf("fail to write flash, write_ret = %d\r\n", write_ret);
		//       return ret;
		//  }

		//crc32 calc.
		//crc = make_crc(crc, client_data.response_buf, data_len);

		joylink_fota_set_upgrade_status(FOTA_STATUS_DOWNLOAD, (total_received*100)/fw_file_len, FOTA_ERROR_CODE_NONE);

		printf("data received %d, retrieve %d total revceived %d, total_length %d\n", data_len, FOTA_BUF_SIZE, total_received, FOTA_BUF_SIZE, fw_file_len);

	} while (ret == HTTPCLIENT_RETRIEVE_MORE_DATA);

#endif


	log_debug("total length: %d\n", client_data.response_buf_len);

	//joylink_fota_set_upgrade_status(FOTA_STATUS_SUCCESS, 0, FOTA_ERROR_CODE_NONE);
	//joylink_fota_set_upgrade_status(FOTA_STATUS_FAILURE, 0, FOTA_ERROR_CODE_DOWNLOAD_ERROR);  //debug////////////////////////////////////


	if (total_received != fw_file_len || httpclient_get_response_code(_g_fota_httpclient) != 200) {
		log_debug("data received not completed, or invalid error code\r\n");
		joylink_fota_set_upgrade_status(FOTA_STATUS_FAILURE, 0, FOTA_ERROR_CODE_DOWNLOAD_ERROR);
		return -1;
	}

	else if (fw_file_len == 0) {
		//    LOG_E(fota_dl_api, "[FOTA DL] receive length is zero, file not found \n");
		return -2;
	}
	else {
		//  LOG_I(fota_dl_api, "[FOTA DL] download success \n");
	}

	_g_fota_ctx.data_len = total_received;

	*crc32 = crc;

	return ret;
}


FLASH_FUNC void	joylink_fota_download_task(void *parameter)
{
	char *get_url = _g_fota_ctx.download_url;
	int32_t ret = 0; // HTTPCLIENT_ERROR_CONN;
	uint32_t crc32 = 0;
	uint32_t data_len;
	joylink_fota_status_t read_ret;
	joylink_fota_error_code_t fota_ret;


    UNUSED_ARG(parameter);
#if 1
	unsigned char * buf = (unsigned char *)os_malloc(FOTA_BUF_SIZE);
	if (buf == NULL) {
		log_debug("buf os_malloc failed.\r\n");
		return;
	}
	memset(buf, '\0', FOTA_BUF_SIZE);
    log_debug("joylink_fota_download_task os_malloc done!\n");
	ret = httpclient_connect(&_g_fota_httpclient, get_url);

	if (!ret) {
		ret = joylink_fota_http_retrieve_get((char *)buf, FOTA_BUF_SIZE, &crc32);
		if(!ret){
			//download succeed
			joylink_fota_set_upgrade_status(FOTA_STATUS_INSTALL, 0, FOTA_ERROR_CODE_NONE);
			joylink_dev_ota_status_upload();
		}
	}else {
		joylink_fota_set_upgrade_status(FOTA_STATUS_FAILURE, 0, FOTA_ERROR_CODE_CONNECT_SERVER_ERROR);
	}

	log_debug ("Download result = %d \r\n", ret);
	httpclient_close(_g_fota_httpclient);

#if 0
	// crc32 check
	uint32_t len;
	data_len = _g_fota_ctx.data_len;
	make_crc32_table();
	while (data_len > 0) { /* read 1KB data every time */
		if (data_len > FOTA_BUF_SIZE) {
			len = FOTA_BUF_SIZE;
			data_len -= FOTA_BUF_SIZE;
		}else { /* read the last time when < 1KB */
			len = data_len;
			data_len = 0;
		}

		read_ret = fota_read(FOTA_PARITION_TMP, buf, len);
		if (FOTA_STATUS_OK != read_ret) {
			printf("fail to read flash, %d\r\n", read_ret);
			break;
		}

		crc = make_crc(crc, buf, len);
	}
#endif
	crc32 = _g_fota_ctx.crc32;  // fixme crc check to be done.
	log_info("flash data final CRC32 value:%u\n", crc32);

	os_free(buf);
	buf = NULL;
#else
	ret = fota_download_by_http(get_url);
#endif
	hal_sleep(1000);
	if (_g_fota_ctx.crc32 == crc32) {

		log_debug("crc32 ok, [0x%x]-[0x%x]!\r\n", _g_fota_ctx.crc32, crc32);
		// download success
		joylink_fota_set_upgrade_status(FOTA_STATUS_SUCCESS, 0, FOTA_ERROR_CODE_NONE);
		joylink_dev_ota_status_upload();

		hal_sleep(10);
		log_debug("-----------hal_wdt_software_reset----------\n");
		fota_ret = ota_flash_update();
		if(fota_ret !=  0){
			log_error("ota_flash_update error:%d\n", fota_ret);
			return;
		}

		/*
		// TODO: reboot device
		hal_wdt_config_t wdt_config;
		wdt_config.mode = HAL_WDT_MODE_RESET;
		wdt_config.seconds = 1;
		hal_wdt_init(&wdt_config);
		hal_wdt_software_reset();
		*/
	}else {
		log_debug("crc32 error, [%x]-[%x]!\r\n", _g_fota_ctx.crc32, crc32);
		// download fail, crc32 not match.
		joylink_fota_set_upgrade_status(FOTA_STATUS_FAILURE, 0, FOTA_ERROR_CODE_CRC32_ERROR);
	}

}


FLASH_FUNC void joylink_fota_download_package()
{
	// create task to execute download operation.
	sys_thread_new("FOTADownloadTask", joylink_fota_download_task, NULL,6*1024/sizeof(portSTACK_TYPE),CONFIG_TCPAPP_THREAD_PRIORITY);
}

FLASH_FUNC const char* joylink_fota_get_status_desc(joylink_fota_error_code_t error_code)
{
	return fota_status_desc[error_code];
}

#endif
