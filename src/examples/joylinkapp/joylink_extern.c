/* --------------------------------------------------
 * @brief: 
 *
 * @version: 1.0
 *
 * @date: 10/08/2015 09:28:27 AM
 *
 * --------------------------------------------------
 */
#include <hal.h>
#include "joylink.h"
#include "joylink_config.h"
#include "joylink_packets.h"
#include "joylink_json.h"
#include "joylink_extern_json.h"
#include "joylink_auth_crc.h"
#include "atbm_wifi_driver_api_export.h"


#ifdef __ATBM_6421__
#include "joylink_porting_layer.h"
#endif
extern struct atbmwifi_vif *  g_vmac;
extern int joylink_parse_jlp(JLPInfo_t *jlp, char * pMsg);
extern void flash_joylinkv2_config_save(void);
extern void flash_joylinkv2_config_get(void);

LightManage_t _g_lightMgr = {
	.conn_st 				= -1,	
	.jlp.mac 				= "00:00:01:02:03:08",
    .jlp.devtype 			= JOYLINK_DEV_TYPE,
    .jlp.version 			= JOYLINK_VERSION,
    .jlp.uuid 				= JOYLINK_CLOUD_UUID,	
    .jlp.lancon 			= JOYLINK_LAN_CONTROL,
    .jlp.cmd_tran_type 		= JOYLINK_CMD_TRAN_TYPE,
    .jlp.accesskey 			= "",
    .jlp.localkey 			= "",
    .jlp.feedid 			= "",
    //.jlp.joylink_server = "sbdevicegw.jd.com",
    .jlp.joylink_server 	= "",
    .jlp.server_port 		= JOYLINK_SERVER_PORT, 
    .idt.type 				= 0,
    .idt.cloud_pub_key 		= JOYLINK_CLOUD_PUBLIC_KEY,
	
	.lightCtrl.cmd 			= LIGHT_CMD_NONE,
    .lightCtrl.para_value 	= LIGHT_CTRL_OFF
};

LightManage_t *_g_pLightMgr = &_g_lightMgr;

extern int  joylink_set_power_state(unsigned char power_state);
extern int joylink_get_power_state(unsigned char *power_state);



FLASH_FUNC int
joylink_util_cut_ip_port(const char *ipport, char *out_ip, int *out_port);

/**
 * brief: 
 *
 * @Returns: 
 */
FLASH_FUNC int
joylink_dev_get_random()
{
    /**
     *FIXME:must to do
     */
    return hal_random_get();
}


FLASH_FUNC E_JLRetCode_t
joylink_dev_is_net_ok()
{
    /**
     *FIXME:must to do
     */
	int ret = 0;	
	if(atbm_wifi_wait_connect()){
	    ret = E_RET_TRUE;
	}else
		{
	}
	 //int ret =  E_RET_FAIL;
    return ret;
}

/**
 * brief: 
 *
 * @Param: st
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_set_connect_st(int st)
{
    /**
     *FIXME:must to do
     */
    char buff[64] = {0};
    int ret = 0;
    sprintf(buff, "{\"conn_status\":\"%d\"}", st);
	log_info("--set_connect_st:%s\n", buff);
	
	// Save the state.
	_g_pLightMgr->conn_st = st;
	
    return ret;
}

/**
 * brief: 
 *
 * @Param: jlp
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_set_attr_jlp(JLPInfo_t *jlp)
{
    if(NULL == jlp){
        return E_RET_ERROR;
    }
    /**
     *FIXME:must to do
     *Must save jlp info to flash 
     */
    int ret = E_RET_ERROR;


#if defined(__ATBM_6421__)

#if 0

	char buff[256];

	JLPInfo_t *pJLPInfo = &(_g_pLightMgr->jlp);
	
    bzero(buff, sizeof(buff));
    if(strlen(jlp->feedid)){
		strcpy(pJLPInfo->feedid, jlp->feedid);		
        sprintf(buff, "{\"feedid\":\"%s\"}", jlp->feedid);
        log_debug("--set buff:%s", buff);		
		if(joylink_set_feedid(buff)){
			log_error("set error");
			goto RET;
		}
    }
	
	bzero(buff, sizeof(buff));
    if(strlen(jlp->accesskey)){
		strcpy(pJLPInfo->accesskey, jlp->accesskey);
        sprintf(buff, "{\"accesskey\":\"%s\"}", jlp->accesskey);
        log_debug("--set buff:%s", buff);
		if(joylink_set_accesskey(buff)){
			log_error("set error");
			goto RET;
		}
    }

    bzero(buff, sizeof(buff));
    if(strlen(jlp->localkey)){
		strcpy(pJLPInfo->localkey, jlp->localkey);
        sprintf(buff, "{\"localkey\":\"%s\"}", jlp->localkey);
        log_debug("--set buff:%s", buff);
		if(joylink_set_localkey(buff)){
			log_error("set error");
			goto RET;
		}
    }

    bzero(buff, sizeof(buff));
    if(strlen(jlp->joylink_server)){
		strcpy(pJLPInfo->joylink_server, jlp->joylink_server);
		pJLPInfo->server_port = jlp->server_port;
		
        sprintf(buff, "%s:%d", jlp->joylink_server, jlp->server_port);
        log_debug("--set buff:%s", buff);
		if(joylink_set_server_info(buff)){
			log_error("set error");
			goto RET;
		}
    }

	pJLPInfo->version = jlp->version;
	
    bzero(buff, sizeof(buff));
    sprintf(buff, "{\"version\":%d}", jlp->version);
    log_debug("--set buff:%s", buff);	
	if(joylink_set_version(buff)){
		log_error("set error");
		goto RET;
	}

#endif
	 memcpy(&_g_pLightMgr->jlp, jlp, sizeof(JLPInfo_t));
	 flash_joylinkv2_config_save();
	 
	 flash_joylinkv2_config_get();	 
#else  //defined(__ATBM_6421__)
     memcpy(&_g_pLightMgr->jlp, jlp, sizeof(JLPInfo_t));
#endif	 //defined(__ATBM_6421__)
    ret = E_RET_OK;

#if defined(__ATBM_6421__)
RET:
#endif

    return ret;
}

/**
 * brief: 
 *
 * @Param: jlp
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_get_idt(jl2_d_idt_t *pidt)
{
    if(NULL == pidt){
        return E_RET_ERROR; 
    }

    strcpy(pidt->pub_key, _g_pLightMgr->idt.pub_key);
    strcpy(pidt->sig, _g_pLightMgr->idt.sig);
    strcpy(pidt->rand, _g_pLightMgr->idt.rand);
    strcpy(pidt->f_sig, _g_pLightMgr->idt.f_sig);
    strcpy(pidt->f_pub_key, _g_pLightMgr->idt.f_pub_key);
    strcpy(pidt->cloud_pub_key, _g_pLightMgr->idt.cloud_pub_key);

    return E_RET_OK;
}

/**
 * brief: 
 *
 * @Param: jlp
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_get_jlp_info(JLPInfo_t *jlp)
{
    if(NULL == jlp){
        return -1;
    }
    /**
     *FIXME:must to do
     *Must get jlp info from flash 
     */
    int ret = E_RET_OK;
    
    /**
     *FIXME: not use memcpy, it will cover jlp->pubkeyS
     *   memcpy(jlp, &_g_pLightMgr->jlp, sizeof(JLPInfo_t));
     */
#if defined(__ATBM_6421__)

	//flash_joylinkv2_config_save();

	iot_printf("flash_joylinkv2_config_get\n");
	flash_joylinkv2_config_get();
	iot_printf("flash_joylinkv2_config_get done\n");

	//flash_joylinkv2_config_save();
	//flash_joylinkv2_config_get();
#if 0
	char buff[256];

    bzero(buff, sizeof(buff));
	if(!joylink_get_accesskey(buff, sizeof(buff))){
		log_debug("-->accesskey:%s\n", buff);            
		joylink_parse_jlp(jlp, buff);
	}else{
		log_error("get accesskey error");
	}
	
	bzero(buff, sizeof(buff));
	if(!joylink_get_localkey(buff, sizeof(buff))){
		log_debug("-->localkey:%s\n", buff);
		joylink_parse_jlp(jlp, buff);
	}else{
		log_error("get localkey error");
	}
	
	bzero(buff, sizeof(buff));
	if(!joylink_get_feedid(buff, sizeof(buff))){
		log_debug("-->feedid:%s\n", buff);
		joylink_parse_jlp(jlp, buff);
	}else{
		log_error("get feedid error");
	}
	
	bzero(buff, sizeof(buff));
	if(!joylink_get_server_info(buff, sizeof(buff))){
		log_info("-->server_info:%s\n", buff);
		joylink_util_cut_ip_port(buff, jlp->joylink_server, &jlp->server_port);
	}else{
		log_error("get server_info error");
	}
	
	bzero(buff, sizeof(buff));
	if(!joylink_get_version(buff, sizeof(buff))){
		log_info("-->version:%s\n", buff);
		joylink_parse_jlp(jlp, buff);
	}else{
		log_error("get version error");
	}		

#endif //0
#endif //defined(__ATBM_6421__)

    strcpy(jlp->feedid, _g_pLightMgr->jlp.feedid);
    strcpy(jlp->accesskey, _g_pLightMgr->jlp.accesskey);
    strcpy(jlp->localkey, _g_pLightMgr->jlp.localkey);
    strcpy(jlp->joylink_server, _g_pLightMgr->jlp.joylink_server);
    jlp->server_port =  _g_pLightMgr->jlp.server_port;

	jlp->devtype = _g_pLightMgr->jlp.devtype;
    jlp->lancon = _g_pLightMgr->jlp.lancon;
    jlp->cmd_tran_type = _g_pLightMgr->jlp.cmd_tran_type;
    jlp->version = _g_pLightMgr->jlp.version;
    strcpy(jlp->mac, _g_pLightMgr->jlp.mac);
    strcpy(jlp->uuid, _g_pLightMgr->jlp.uuid);

    return ret;
}

/**
 * brief: 
 *
 * @Param: out_modelcode
 * @Param: out_max
 *
 * @Returns: 
 */
FLASH_FUNC int
joylink_dev_get_modelcode(char *out_modelcode, int32_t out_max)
{
    if(NULL == out_modelcode || out_max < 0){
        return 0;
    }
    /**
     *FIXME:must to do
     */
    int len = 0;
	LightCtrl_t *pCtrl = &(_g_pLightMgr->lightCtrl);
	
    char *packet_data =  joylink_dev_modelcode_info(0, pCtrl);
    if(NULL !=  packet_data){
        len = strlen(packet_data);
        iot_printf("------>%s:len:%d\n", packet_data, len);
        if(len < out_max){
            memcpy(out_modelcode, packet_data, len); 
        }else{
            len = 0;
        }
    }

    if(NULL !=  packet_data){
        free(packet_data);
    }

    return len;
}

/**
 * brief: 
 *
 * @Param: out_snap
 * @Param: out_max
 *
 * @Returns: 
 */
FLASH_FUNC int
joylink_dev_get_snap_shot_with_retcode(int32_t ret_code, 
        char *out_snap, int32_t out_max)
{
    if(NULL == out_snap || out_max < 0){
        return 0;
    }
    /**
     *FIXME:must to do
     */
    int len = 0;
	unsigned char power_state;
	LightCtrl_t *pCtrl = &(_g_pLightMgr->lightCtrl);

	joylink_get_power_state(&power_state);
	
	pCtrl->para_value = power_state;
	
    char *packet_data =  joylink_dev_package_info(ret_code, pCtrl);
    if(NULL !=  packet_data){
        len = strlen(packet_data);
        iot_printf("------>%s:len:%d\n", packet_data, len);
        if(len < out_max){
            memcpy(out_snap, packet_data, len); 
        }else{
            len = 0;
        }
    }

    if(NULL !=  packet_data){
        free(packet_data);
    }

    return len;
}

/**
 * brief: 
 *
 * @Param: out_snap
 * @Param: out_max
 *
 * @Returns: 
 */
FLASH_FUNC int
joylink_dev_get_snap_shot(char *out_snap, int32_t out_max)
{
    return joylink_dev_get_snap_shot_with_retcode(0, out_snap, out_max); 
}

/**
 * brief: 
 *
 * @Param: out_snap
 * @Param: out_max
 * @Param: code
 * @Param: feedid
 *
 * @Returns: 
 */
FLASH_FUNC int
joylink_dev_get_json_snap_shot(char *out_snap, int32_t out_max, int code, char *feedid)
{
    /**
     *FIXME:must to do
     */
    sprintf(out_snap, "{\"code\":%d, \"feedid\":\"%s\"}", code, feedid);

    return strlen(out_snap);
}

/**
 * brief: 
 *
 * @Param: json_cmd
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_lan_json_ctrl(const char *json_cmd)
{
    /**
     *FIXME:must to do
     */	
    log_debug("json ctrl:%s", json_cmd);
    return E_RET_OK;
}

/**
 * brief: 
 *
 * @Param: src
 * @Param: src_len
 * @Param: ctr
 * @Param: from_server
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_script_ctrl(const char *src, int src_len, JLContrl_t *ctr, int from_server)
{
    UNUSED_ARG(from_server);
    if(NULL == src || NULL == ctr){
        return -1;
    }
    /**
     *FIXME:must to do
     */
    int ret = -1;
    ctr->biz_code = (int)(*((int *)(src + 4)));
    ctr->serial = (int)(*((int *)(src +8)));

	LightCtrl_t *pCtrl = &(_g_pLightMgr->lightCtrl);
	
   // time_t tt = hal_time_get();
 //   log_info("bcode:%d:server:%d:time:%ld", ctr->biz_code, from_server,(long)tt);

    if(ctr->biz_code == JL_BZCODE_GET_SNAPSHOT){
        /*
         *Nothing to do!
         */
        ret = 0;
    }else if(ctr->biz_code == JL_BZCODE_CTRL){
        joylink_dev_parse_ctrl(pCtrl, src + 12);

		
#ifdef __ATBM_6421__
	log_info("gpio_ligt_ctrl \n");

	//gpio_ligt_ctrl(pCtrl->para_value);
#endif
		if(pCtrl->cmd == LIGHT_CMD_POWER){
			if(pCtrl->cmd == LIGHT_CTRL_ON){ //Open light.
				log_info("LIGHT_CTRL_ON LIGHT_CTRL--[value %d]--\n", pCtrl->para_value);				
				joylink_set_power_state(pCtrl->para_value);
					
					
			}else{			 //Close light.
				log_info("LIGHT_CTRL_NONE_OR_OFF LIGHT_CTRL--[value %d]--\n", pCtrl->para_value);
				joylink_set_power_state(LIGHT_CTRL_OFF);
			}
		}
		
        ret = 0;
    }else{
        log_error("unKown biz_code:%d", ctr->biz_code);
    }
    
    return ret;
}

/**
 * brief: 
 *
 * @Param: otaOrder
 *
 * @Returns: 
 */
FLASH_FUNC E_JLRetCode_t
joylink_dev_ota(JLOtaOrder_t *otaOrder)
{
    if(NULL == otaOrder){
        return -1;
    }
    int ret = E_RET_OK;

    log_debug("serial:%d | feedid:%s | productuuid:%s | version:%d | versionname:%s | crc32:%d | url:%s\n",
     otaOrder->serial, otaOrder->feedid, otaOrder->productuuid, otaOrder->version, 
     otaOrder->versionname, otaOrder->crc32, otaOrder->url);	
	log_debug("OTA start!!\n");
	
	 strcpy(_g_fota_ctx.download_url, (const char*)otaOrder->url);
	// strcpy(_g_fota_ctx.download_url, (const char*)"http://storage.360buyimg.com/devh5/1.0.4388_ota_fw_1526355449580.bin");
	 _g_fota_ctx.crc32 = otaOrder->crc32;
	
	 log_debug("OTA crc32:0x%x\n",otaOrder->crc32);
	 log_debug("OTA task start!!\n");
	 joylink_fota_download_package();

    return ret;
}


/**
 * brief: 
 */
FLASH_FUNC void
joylink_dev_ota_status_upload()
{
    JLOtaUpload_t otaUpload;    
    strcpy(otaUpload.feedid, _g_pdev->jlp.feedid);
    strcpy(otaUpload.productuuid, _g_pdev->jlp.uuid);	

#ifdef __ATBM_6421__
   otaUpload.status = _g_fota_ctx.upgrade_status;
   otaUpload.progress = _g_fota_ctx.progress;
   strcpy(otaUpload.status_desc, joylink_fota_get_status_desc(FOTA_ERROR_CODE_NONE));
#endif
    joylink_server_ota_status_upload_req(&otaUpload);   
}
/**
 * brief: 
 */
void
joylink_dev_set_wait_to_active()
{
    _g_pdev->jlp.is_actived = 0;
}
