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



#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
//#include <memory.h>
//#include <pthread.h>
//#include <unistd.h>
//#include <sys/prctl.h>
//#include <sys/time.h>

#include "freeRTOS.h"
#include "semphr.h"
#include "iot_import.h"
#include "semphr.h"
#include "queue.h"
#include "hal.h"

typedef xSemaphoreHandle osi_mutex_t;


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
	xSemaphoreTake(*((osi_mutex_t*)mutex), portMAX_DELAY);
}

FLASH_FUNC void HAL_MutexUnlock(_IN_ void *mutex)
{
	return;

	xSemaphoreGive(*((osi_mutex_t*)mutex));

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
	if((ms > 0) && (ms < portTICK_PERIOD_MS))
	{
		ms = portTICK_PERIOD_MS;
	}
	vTaskDelay(ms / portTICK_PERIOD_MS);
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

FLASH_FUNC int HAL_GetPartnerID(char pid_str[PID_STRLEN_MAX])
{
    memset(pid_str, 0x0, PID_STRLEN_MAX);
#ifdef __UBUNTU_SDK_DEMO__
    strcpy(pid_str, "example.demo.partner-id");
#endif
    return strlen(pid_str);
}

FLASH_FUNC int HAL_GetModuleID(char mid_str[MID_STRLEN_MAX])
{
    memset(mid_str, 0x0, MID_STRLEN_MAX);
#ifdef __UBUNTU_SDK_DEMO__
    strcpy(mid_str, "example.demo.module-id");
#endif
    return strlen(mid_str);
}

