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


#include "mem_stats.h"



FLASH_FUNC void *LITE_realloc_internal(const char *f, const int l, void *ptr, int size)
{
    return realloc(ptr, size);
}

FLASH_FUNC void *LITE_malloc_internal(const char *f, const int l, int size)
{
    void                   *ptr = NULL;
    ptr = HAL_Malloc(size);
    if(NULL == ptr){
        return NULL;
    }
    memset(ptr, 0, size);
    return ptr;
}

FLASH_FUNC void LITE_free_internal(void *ptr)
{
    HAL_Free(ptr);
}

FLASH_FUNC void *LITE_malloc_routine(int size)
{
    return LITE_malloc(size);
}

FLASH_FUNC void LITE_free_routine(void *ptr)
{
    LITE_free(ptr);
}

FLASH_FUNC void LITE_dump_malloc_free_stats(int level)
{
    log_err("WITH_MEM_STATS = %d", WITH_MEM_STATS);
    return;
}
