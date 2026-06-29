/*******************************************************************************
 * Copyright (c) 2017, 2023 IBM Corp.
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v1.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *    http://www.eclipse.org/legal/epl-v10.html
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Ian Craggs - initial API and implementation and/or initial documentation
 *******************************************************************************/

#ifndef MQTTPROPERTIES_H_
#define MQTTPROPERTIES_H_

enum MQTTPropertyNames {
  MQTTPROPERTY_CODE_PAYLOAD_FORMAT_INDICATOR = 1,	//有效载荷标识
  MQTTPROPERTY_CODE_MESSAGE_EXPIRY_INTERVAL = 2,	//消息过期间隔
  MQTTPROPERTY_CODE_CONTENT_TYPE = 3,				//内容类型
  MQTTPROPERTY_CODE_RESPONSE_TOPIC = 8,				//请求/响应模式，响应主题
  MQTTPROPERTY_CODE_CORRELATION_DATA = 9,			//对比数据
  MQTTPROPERTY_CODE_SUBSCRIPTION_IDENTIFIER = 11,	//订阅标识
  MQTTPROPERTY_CODE_SESSION_EXPIRY_INTERVAL = 17,	//会话过期间隔
  MQTTPROPERTY_CODE_ASSIGNED_CLIENT_IDENTIFER = 18,	//分配的客户端ID
  MQTTPROPERTY_CODE_SERVER_KEEP_ALIVE = 19,			//服务端keepalive
  MQTTPROPERTY_CODE_AUTHENTICATION_METHOD = 21,		//认证方法
  MQTTPROPERTY_CODE_AUTHENTICATION_DATA = 22,		//认证数据
  MQTTPROPERTY_CODE_REQUEST_PROBLEM_INFORMATION = 23,//请求问题信息
  MQTTPROPERTY_CODE_WILL_DELAY_INTERVAL = 24,		//遗嘱延时间隔
  MQTTPROPERTY_CODE_REQUEST_RESPONSE_INFORMATION = 25,//请求响应信息
  MQTTPROPERTY_CODE_RESPONSE_INFORMATION = 26,		//响应信息
  MQTTPROPERTY_CODE_SERVER_REFERENCE = 28,			//服务端重定向
  MQTTPROPERTY_CODE_REASON_STRING = 31,				//原因
  MQTTPROPERTY_CODE_RECEIVE_MAXIMUM = 33,			//最大收包数量
  MQTTPROPERTY_CODE_TOPIC_ALIAS_MAXIMUM = 34,		//主题别名最大数量
  MQTTPROPERTY_CODE_TOPIC_ALIAS = 35,				//主题别名
  MQTTPROPERTY_CODE_MAXIMUM_QOS = 36,				//最高支持的QoS
  MQTTPROPERTY_CODE_RETAIN_AVAILABLE = 37,			//是否支持保留消息
  MQTTPROPERTY_CODE_USER_PROPERTY = 38,				//用户属性
  MQTTPROPERTY_CODE_MAXIMUM_PACKET_SIZE = 39,		//最大支持的包大小
  MQTTPROPERTY_CODE_WILDCARD_SUBSCRIPTION_AVAILABLE = 40,//服务端是否支持遗嘱订阅
  MQTTPROPERTY_CODE_SUBSCRIPTION_IDENTIFIER_AVAILABLE = 41,//服务端是否支持订阅标识
  MQTTPROPERTY_CODE_SHARED_SUBSCRIPTION_AVAILABLE = 42	//服务端是否支持共享订阅
};

enum MQTTPropertyTypes {
  MQTTPROPERTY_TYPE_BYTE,
  MQTTPROPERTY_TYPE_TWO_BYTE_INTEGER,
  MQTTPROPERTY_TYPE_FOUR_BYTE_INTEGER,
  MQTTPROPERTY_TYPE_VARIABLE_BYTE_INTEGER,
  MQTTPROPERTY_TYPE_BINARY_DATA,
  MQTTPROPERTY_TYPE_UTF_8_ENCODED_STRING,
  MQTTPROPERTY_TYPE_UTF_8_STRING_PAIR
};

typedef struct {
  MQTTLenString key;
  MQTTLenString val;
} MQTTStringPair;

typedef struct
{
  int identifier; /* mbi */
  union {
    char byte;
    short integer2;
    int integer4;
    MQTTLenString data;
    MQTTStringPair string_pair; /* for user properties */
  } value;
} MQTTProperty;

typedef struct MQTTProperties
{
  int count; /* number of property entries */
  int max_count;
  int length; /* mbi: byte length of all properties */
  MQTTProperty *array;  /* array of properties */
} MQTTProperties;

#define MQTTProperties_initializer {0, 0, 0, NULL}

DLLExport int MQTTProperties_len(MQTTProperties* props);

/**
 * Add the property pointer to the property array, no allocation, just a reference
 * @param props
 * @param prop
 * @return whether the write succeeded or not, number of bytes written or < 0
 */
DLLExport int MQTTProperties_add(MQTTProperties* props, MQTTProperty* prop);

DLLExport int MQTTProperties_write(unsigned char** pptr, MQTTProperties* properties);

DLLExport int MQTTProperties_read(MQTTProperties* properties, unsigned char** pptr, unsigned char* enddata);

/**
 * @brief MQTTProperty_getType returns the type of the property based on the identifier (key).
 * @param identifier the `PropertyNames` property identifier.
 * @return the `PropertyTypes` type of the property
 */
DLLExport int MQTTProperty_getType(int identifier);

void v5property_print(MQTTProperty property);
const char* v5reasoncode_to_string(enum MQTTReasonCodes  reasoncode);


#endif // MQTTPROPERTIES_H_
