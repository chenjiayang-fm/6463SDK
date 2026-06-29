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

#ifndef __OTA_FETCH_C_H__
#define __OTA_FETCH_C_H__

#include <string.h>
#include "iot_import_ota.h"

/* ofc, OTA fetch channel */

typedef struct {

    const char *url;
    httpclient_t http;              /* http client */
    httpclient_data_t http_data;    /* http client data */

} otahttp_Struct_t, *otahttp_Struct_pt;

extern int httpclient_common(httpclient_t *client,
                             const char *url,
                             int port,
                             const char *ca_crt,
                             HTTPCLIENT_REQUEST_TYPE method,
                             uint32_t timeout_ms,
                             httpclient_data_t *client_data);

extern const char *iotx_ca_get(void);


FLASH_FUNC void *ofc_Init(const char *url)
{
    otahttp_Struct_pt h_odc;

    if (NULL == (h_odc = OTA_MALLOC(sizeof(otahttp_Struct_t)))) {
        OTA_LOG_ERROR("allocate for h_odc failed");
        return NULL;
    }

    memset(h_odc, 0, sizeof(otahttp_Struct_t));
	h_odc->http.net.handle = -1;

    /* set http request-header parameter */
    h_odc->http.header = "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n" \
                         "Accept-Encoding: gzip, deflate\r\n";

    h_odc->url = url;

    return h_odc;
}


FLASH_FUNC int32_t ofc_Fetch(void *handle, char *buf, uint32_t buf_len, uint32_t timeout_s)
{
    int diff;
	unsigned int starttime, timestamp;
    otahttp_Struct_pt h_odc = (otahttp_Struct_pt)handle;

    h_odc->http_data.response_buf = buf;
    h_odc->http_data.response_buf_len = buf_len;
    diff = h_odc->http_data.response_content_len - h_odc->http_data.retrieve_len;;
	starttime  = HAL_TIME_MS();
    if (0 != httpclient_common(&h_odc->http, h_odc->url, 443, iotx_ca_get(), HTTPCLIENT_GET, timeout_s * 1000,
                               &h_odc->http_data)) {

		OTA_LOG_ERROR("Dbg fetch firmware failed");
        return -1;
    }
	timestamp = HAL_TIME_MS();
	timestamp = timestamp - starttime;

	
	log_err("ofc_Fetch return response_content_len:%d retrieve_len: %d diff:%d time:%d", h_odc->http_data.response_content_len,h_odc->http_data.retrieve_len, diff, timestamp);
    return h_odc->http_data.response_content_len - h_odc->http_data.retrieve_len - diff;
}


FLASH_FUNC int ofc_Deinit(void *handle)
{
	otahttp_Struct_pt h_odc = (otahttp_Struct_pt)handle;
	httpclient_close(&h_odc->http);

    if (NULL != handle) {
        OTA_FREE(handle);
    }

    return 0;
}

#endif
