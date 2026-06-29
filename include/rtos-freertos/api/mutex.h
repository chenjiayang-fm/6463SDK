#ifndef _MUTEX_H_
#define _MUTEX_H_
#include "api.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#ifdef LWIP_2_1_2
#include "arch/sys_arch.h"
#else
#include "arch/sys_arch_opts.h"
#endif

#include "hal.h"

#if 1//def CONFIG_ALI_OS



typedef hal_mutex_t mutex_t;

#define mutex_init(_m)  hal_create_mutex(_m)
#define mutex_lock(_m)  hal_wait_for_mutex(_m,HAL_SUSPEND)
#define mutex_unlock(_m) hal_release_mutex(_m)
#define mutex_destroy(_m) hal_destroy_mutex(_m)






#else //freertos

typedef xSemaphoreHandle mutex_t;
typedef xSemaphoreHandle wait_queue_head_t;

void mutex_init(mutex_t * mutex);

int mutex_lock(mutex_t * mutex);

int mutex_unlock(mutex_t * mutex);

void mutex_destroy(mutex_t * mutex);

#define mutex_free mutex_destroy


#define wake_up(wq)  mutex_unlock((wait_queue_head_t *)&wq)
#define down(sem) mutex_lock(sem)
#define up(sem) mutex_unlock(sem)
#define down_trylock(sem) (!mutex_trylock(sem))

#endif//CONFIG_ALI_OS

#endif
