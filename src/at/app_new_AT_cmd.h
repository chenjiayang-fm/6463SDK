/**************************************************************************************************************
* altobeam iot at cmd file 
*
* Copyright (c) 2018, altobeam.inc   All rights reserved.
* Permission is hereby granted for use on Altobeam IOT 6421 only,
* in which case ,it is free to  redistribute it and/or modify
*
*****************************************************************************************************************/

#ifndef _APP_NEW_AT_CMD_H_
#define _APP_NEW_AT_CMD_H_


enum new_enc_type{
	NEW_OPEN,
	NEW_WEP,
	NEW_WPA_PSK,
	NEW_WPA2_PSK,
	NEW_WPA_WPA2_PSK
};

enum new_cipher_type{
	NEW_CIPHER_NONE = 0,
	NEW_CIPHER_WEP40 = 1,
	NEW_CIPHER_WEP104 = 2,
	NEW_CIPHER_TKIP = 3,
	NEW_CIPHER_CCMP = 4,
	NEW_CIPHER_TKIP_CCMP = 5,
	NEW_CIPHER_UNKNOWN
};


enum new_smartconfig_type{
	NEW_AP_TOUCH = 1,
	NEW_AIRKISS = 2,
	NEW_WEB_CONFIG = 3,
	NEW_AP_TOUCH_NOTIFY = 4,
};

#endif//_APP_NEW_AT_CMD_H_

