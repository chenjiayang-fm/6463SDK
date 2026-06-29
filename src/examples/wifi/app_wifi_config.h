/**************************************************************************************************************
 * altobeam iot at cmd file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#ifndef APP_WIFI_CONFIG_H
#define APP_WIFI_CONFIG_H 1

#if CONFIG_ATBM_PRODUCT_TEST
#define DEFAULT_CHANNEL_VALUE    	7
#else
#define DEFAULT_CHANNEL_VALUE    	1
#endif

#define DEFAULT_STA_SSID 		"wifi_atbm"
#define DEFAULT_STA_PWD 		"1234567890"
#define DEFAULT_AP_SSID 		"atbm_default_iot_ap"
#define DEFAULT_AP_PWD 			"1234567890"
#define DEFAULT_AP_KEYMGM 		KEY_WPA2
#define DEFAULT_COUNTRY			country_chinese

#ifdef CONFIG_TX_POWER_LIMIT_COUNTRY 
#define DEFAULT_COUNTRY			country_xx
#endif

#endif //APP_WIFI_CONFIG_H

