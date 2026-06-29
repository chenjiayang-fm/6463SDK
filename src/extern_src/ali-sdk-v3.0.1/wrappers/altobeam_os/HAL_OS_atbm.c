/*
 * Copyright (c) 2014-2016 Alibaba Group. All rights reserved.
 * License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

#define HAL_SEM_MAX_COUNT           (10)
#define HAL_SEM_INIT_COUNT          (0)

#define DEFAULT_THREAD_NAME         "linkkit_task"
#define DEFAULT_THREAD_SIZE         (256)
#define TASK_STACK_ALIGN_SIZE       (4)



//#include <memory.h>
//#include <pthread.h>
//#include <unistd.h>
//#include <sys/prctl.h>
//#include <sys/time.h>
#include "hal.h"

#include "freeRTOS.h"
#include "semphr.h"
#include "semphr.h"
#include "queue.h"
#include "infra_types.h"
#include "infra_defs.h"
#include "wrappers_defs.h"
#include "aliyun_config.h"

typedef xSemaphoreHandle osi_mutex_t;

  
char _product_key[IOTX_PRODUCT_KEY_LEN + 1]       = PRODUCT_KEY;
char _product_secret[IOTX_PRODUCT_SECRET_LEN + 1] = PRODUCT_SECRET ;
char _device_name[IOTX_DEVICE_NAME_LEN + 1]       = DEVICE_NAME;
char _device_secret[IOTX_DEVICE_SECRET_LEN + 1]   = DEVICE_SECRET;
 
   
FLASH_FUNC void *HAL_MutexCreate(void)
{
#if 0
	osi_mutex_t *p_mutex = NULL;

    hal_mutex_t *mutex = (hal_mutex_t *)HAL_Malloc(sizeof(hal_mutex_t));
    if (NULL == mutex) {
        return NULL;
    }

	//hal_create_mutex(mutex);
	hal_create_semaphore((hal_semaphore_t *)mutex, 1, 1);
	if(NULL == mutex){
		iot_printf("create mutex failed\n");
	}

	p_mutex = mutex->obj;

    return p_mutex;
#else
	osi_mutex_t *p_mutex = NULL;
    p_mutex = (osi_mutex_t *)malloc(sizeof(osi_mutex_t));
    if(p_mutex == NULL)
        return NULL;

    //*p_mutex = xSemaphoreCreateMutex();
    return p_mutex;
#endif
}

FLASH_FUNC void HAL_MutexDestroy(_IN_ void *mutex)
{
#if 0
	vSemaphoreDelete(*((osi_mutex_t*)mutex));
#endif
    HAL_Free(mutex);
}

FLASH_FUNC void HAL_MutexLock(_IN_ void *mutex)
{

	return;
	//xSemaphoreTake(*((osi_mutex_t*)mutex), portMAX_DELAY);
}

FLASH_FUNC void HAL_MutexUnlock(_IN_ void *mutex)
{
	return;

	//xSemaphoreGive(*((osi_mutex_t*)mutex));

}

FLASH_FUNC void *HAL_Malloc(_IN_ uint32_t size)
{
    return malloc(size);
}

FLASH_FUNC void HAL_Free(_IN_ void *ptr)
{
    free(ptr);
}

FLASH_FUNC uint64_t HAL_UptimeMs(void)
{
    uint64_t            time_ms;

	time_ms = hal_time_get();

    return time_ms;
}

FLASH_FUNC void HAL_SleepMs(_IN_ uint32_t ms)
{
	hal_sleep(ms);
}

void HAL_Srandom(uint32_t seed)
{
	/* 不需要种子，在os_random() 函数中有种子*/
    //srandom(seed);
    return;
}

FLASH_FUNC uint32_t HAL_Random(uint32_t region)
{
    return os_random();
}

FLASH_FUNC int HAL_Snprintf(_IN_ char *str, const int len, const char *fmt, ...)
{
    va_list args;
    int     rc;

    va_start(args, fmt);
    rc = vsnprintf(str, len, fmt, args);
    va_end(args);

    return rc;
}

FLASH_FUNC int HAL_Vsnprintf(_IN_ char *str, _IN_ const int len, _IN_ const char *format, va_list ap)
{
    return vsnprintf(str, len, format, ap);
}

FLASH_FUNC void HAL_Printf(_IN_ const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    //fflush(stdout);
    iot_printf("\n");
}




/**
 * @brief   create a semaphore
 *
 * @return semaphore handle.
 * @see None.
 * @note The recommended value of maximum count of the semaphore is 255.
 */
void *HAL_SemaphoreCreate(void)
{
    QueueHandle_t sem = 0;
    sem = xSemaphoreCreateCounting(HAL_SEM_MAX_COUNT, HAL_SEM_INIT_COUNT);
    if (0 == sem) {
        return NULL;
    }

    return sem;
}

/**
 * @brief   destory a semaphore
 *
 * @param[in] sem @n the specified sem.
 * @return None.
 * @see None.
 * @note None.
 */
void HAL_SemaphoreDestroy(void *sem)
{
    QueueHandle_t queue;

    if (sem == NULL) {
        return;
    }
    queue = (QueueHandle_t)sem;

    vSemaphoreDelete(queue);
}

/**
 * @brief   signal thread wait on a semaphore
 *
 * @param[in] sem @n the specified semaphore.
 * @return None.
 * @see None.
 * @note None.
 */
void HAL_SemaphorePost(void *sem)
{
    QueueHandle_t queue;
    if (sem == NULL) {
        return;
    }
    queue = (QueueHandle_t)sem;
    (void)xSemaphoreGive(queue);
}


/**
 * @brief   wait on a semaphore
 *
 * @param[in] sem @n the specified semaphore.
 * @param[in] timeout_ms @n timeout interval in millisecond.
     If timeout_ms is PLATFORM_WAIT_INFINITE, the function will return only when the semaphore is signaled.
 * @return
   @verbatim
   =  0: The state of the specified object is signaled.
   =  -1: The time-out interval elapsed, and the object's state is nonsignaled.
   @endverbatim
 * @see None.
 * @note None.
 */
int HAL_SemaphoreWait(void *sem, uint32_t timeout_ms)
{
    BaseType_t ret = 0;
    QueueHandle_t queue;
    if (sem == NULL) {
        return -1;
    }

    queue = (QueueHandle_t)sem;
    ret = xSemaphoreTake(queue, timeout_ms);
    if (pdPASS != ret) {
        return -1;
    }
    return 0;
}

FLASH_FUNC int HAL_SetProductKey(char *product_key)
{
    int len = strlen(product_key);

    if (len > IOTX_PRODUCT_KEY_LEN) {
        return -1;
    }
    memset(_product_key, 0x0, IOTX_PRODUCT_KEY_LEN + 1);
    strncpy(_product_key, product_key, len);

    return len;
}


FLASH_FUNC int HAL_SetDeviceName(char *device_name)
{
    int len = strlen(device_name);

    if (len > IOTX_DEVICE_NAME_LEN) {
        return -1;
    }
    memset(_device_name, 0x0, IOTX_DEVICE_NAME_LEN + 1);
    strncpy(_device_name, device_name, len);

    return len;
}

FLASH_FUNC int HAL_SetProductSecret(char *product_secret)
{
    int len = strlen(product_secret);

    if (len > IOTX_PRODUCT_SECRET_LEN) {
        return -1;
    }
    memset(_product_secret, 0x0, IOTX_PRODUCT_SECRET_LEN + 1);
    strncpy(_product_secret, product_secret, len);

    return len;
}

FLASH_FUNC int HAL_SetDeviceSecret(char *device_secret)
{
    int len = strlen(device_secret);

    if (len > IOTX_DEVICE_SECRET_LEN) {
        return -1;
    }
    memset(_device_secret, 0x0, IOTX_DEVICE_SECRET_LEN + 1);
    strncpy(_device_secret, device_secret, len);

    return len;
}

FLASH_FUNC int HAL_GetProductKey(char product_key[IOTX_PRODUCT_KEY_LEN + 1])
{
    int len = strlen(_product_key);
    memset(product_key, 0x0, IOTX_PRODUCT_KEY_LEN + 1);

    strncpy(product_key, _product_key, len);

    return len;
}

FLASH_FUNC int HAL_GetProductSecret(char product_secret[IOTX_PRODUCT_SECRET_LEN + 1])
{
    int len = strlen(_product_secret);
    memset(product_secret, 0x0, IOTX_PRODUCT_SECRET_LEN + 1);

    strncpy(product_secret, _product_secret, len);

    return len;
}

FLASH_FUNC int HAL_GetDeviceName(char device_name[IOTX_DEVICE_NAME_LEN + 1])
{
    int len = strlen(_device_name);
    memset(device_name, 0x0, IOTX_DEVICE_NAME_LEN + 1);

    strncpy(device_name, _device_name, len);

    return strlen(device_name);
}

FLASH_FUNC int HAL_GetDeviceSecret(char device_secret[IOTX_DEVICE_SECRET_LEN + 1])
{
    int len = strlen(_device_secret);
    memset(device_secret, 0x0, IOTX_DEVICE_SECRET_LEN + 1);

    strncpy(device_secret, _device_secret, len);

    return len;
}

FLASH_FUNC void HAL_Reboot(void)
{
  hal_system_reboot();
}

FLASH_FUNC int HAL_GetFirmwareVersion(char *version)
{
    int len = strlen(ALI_SDK_VER);
    memset(version, 0x0, IOTX_FIRMWARE_VER_LEN);
    strncpy(version, ALI_SDK_VER, IOTX_FIRMWARE_VER_LEN); 
    version[len] = '\0';
    return strlen(version);
}

FLASH_FUNC void *HAL_Timer_Create(const char *name, void (*func)(void *), void *user_data)
{
	struct system_timer * timer = System_timer_malloc(func,user_data);

    if (timer == NULL) {
        return NULL;
    }


    return (void *)timer;
}

FLASH_FUNC int HAL_Timer_Start(void *timer, int ms)
{

    /* check parameter */
    if (timer == NULL) {
        return -1;
    }

    System_timer_start(timer,ms);

    return 0;
}

FLASH_FUNC int HAL_Timer_Stop(void *timer)
{

    /* check parameter */
    if (timer == NULL) {
        return -1;
    }

   System_timer_cancel(timer);

    return 0;
}

int HAL_Timer_Delete(void *timer)
{
    int ret = 0;

    /* check parameter */
    if (timer == NULL) {
        return -1;
    }

   System_timer_free(timer);


    return 0;
}

FLASH_FUNC int HAL_GetNetifInfo(char *nif_str)
{
    const char *net_info = "WiFi|03ACDEFF0032";

    memset(nif_str, 0x0, IOTX_NETWORK_IF_LEN);

    /* if the device have only WIFI, then list as follow, note that the len MUST NOT exceed NIF_STRLEN_MAX */
    strncpy(nif_str, net_info, IOTX_NETWORK_IF_LEN);
    /* if the device have ETH, WIFI, GSM connections, then list all of them as follow, note that the len MUST NOT exceed NIF_STRLEN_MAX */
    /* const char *multi_net_info = "ETH|0123456789abcde|WiFi|03ACDEFF0032|Cellular|imei_0123456789abcde|iccid_0123456789abcdef01234|imsi_0123456789abcde|msisdn_86123456789ab"); */
    /* strncpy(nif_str, multi_net_info, strlen(multi_net_info)); */

    return strlen(nif_str);
}
extern struct netif * g_wifinetif[MAX_VMAC_NUM];

#include "lwip/init.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"

FLASH_FUNC uint32_t HAL_Wifi_Get_IP(char ip_str[NETWORK_ADDR_LEN], const char *ifname)
{

    strncpy(ip_str,
            inet_ntoa(*(struct in_addr*)&g_wifinetif[0]->ip_addr.addr),
            NETWORK_ADDR_LEN);

    return g_wifinetif[0]->ip_addr.addr;
}

FLASH_FUNC int HAL_ThreadCreate(
            void **thread_handle,
            void *(*work_routine)(void *),
            void *arg,
            hal_os_thread_param_t *hal_os_thread_param,
            int *stack_used)
{
	hal_thread_t sys_test_th1;

    if (stack_used) {
        *stack_used = 0;
    }

	//create task1
	sys_test_th1.fn 		= work_routine;
	sys_test_th1.name 		= hal_os_thread_param->name;
	sys_test_th1.ptos		= NULL;
	sys_test_th1.stack_size = hal_os_thread_param->stack_size;
	sys_test_th1.arg 		= arg;
	sys_test_th1.prio 		= CONFIG_TCPAPP_THREAD_PRIORITY;
	sys_test_th1.task		= NULL;

	if(HAL_FAILURE == hal_create_thread(&sys_test_th1)){
		iot_printf("[SYS] error, task1 create(%x) failed.\n",work_routine);
		return -1;
	}
	*thread_handle = sys_test_th1.task;
	
    return 0;
}

void HAL_ThreadDetach(void *thread_handle)
{
   // pthread_detach((pthread_t)thread_handle);
   
}

FLASH_FUNC void HAL_ThreadDelete(void *thread_handle)
{
	hal_thread_t sys_test_th1;
    if (NULL == thread_handle) {
		hal_destroy_thread(NULL);
    } else {
		sys_test_th1.task		= thread_handle;
		hal_destroy_thread(&sys_test_th1);
    
    }
}

static int file_offset=0;
struct ota_fw_header *pota_header=NULL;

void HAL_Firmware_Persistence_Start(void)
{
	//iot_printf("HAL_Firmware_Persistence_Start \n");
   pota_header = malloc(sizeof(struct ota_fw_header));
   if(pota_header==NULL){
   		iot_printf("\n<ERR>Firmware_ota alloc fail\n");
		return;
   }
   flash_updatafw1_block_erase();
   flash_updatafw2_block_erase();
   pota_header->fw1_length=0;
   file_offset= 0;
   return;
}
#define FIRMWARE_HEAR
int HAL_Firmware_Persistence_Write(char *buffer, uint32_t length)
{
   // unsigned int written_len = 0;
  //  written_len = fwrite(buffer, 1, length, fp);
   if(pota_header==NULL){
   		iot_printf("\n<ERR>%s Write fail\n",__func__);
		return -1;
   }
   
   if((file_offset == 0)&&(pota_header->fw1_length==0)){
   		if(length & (OTA_FW_HEAD_LEN-1)){
			iot_printf("\n<ERR>%s Write fail2\n",__func__);
			return -1;
	    }
		memcpy(pota_header,buffer,sizeof(struct ota_fw_header));
		//iot_printf("\npota_header->fw1_length %x %x\n",pota_header->fw1_length,pota_header->fw2_length);
		if(length > OTA_FW_HEAD_LEN){	
			length-=OTA_FW_HEAD_LEN;
			flash_updatafw1_write(file_offset,buffer,length);
			file_offset+=1;
		}
		return 0;
   }
   
    if(file_offset < pota_header->fw1_length){
		//iot_printf("fw1_write len %d %x %x\n",length,file_offset,pota_header->fw1_length);
		flash_updatafw1_write(file_offset,buffer,length);
		if((file_offset+length) > pota_header->fw1_length){			
			iot_printf("\n<ERR>%s fail3 len %d %d\n",__func__,length,(file_offset+length));
			return -1;
		}
    }
	else {
		//iot_printf("fw2_write len %d  %x %x\n",length,file_offset,pota_header->fw1_length);
		flash_updatafw2_write(file_offset-pota_header->fw1_length,buffer,length);
	}
	file_offset+= length;
    return 0;
}

int HAL_Firmware_Persistence_Stop(void)
{  
	//iot_printf("HAL_Firmware_Persistence_Stop \n");
   if(pota_header==NULL){
   		iot_printf("\n<ERR>Firmware_ota Write fail\n");
		return;
   }

    /* check file md5, and burning it to flash ... finally reboot system */
    flash_updatafwFlag_write();
    if(pota_header){
		free(pota_header);
		pota_header=NULL;
   	}
    return 0;
}


