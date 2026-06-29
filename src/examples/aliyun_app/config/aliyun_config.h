#ifndef __ALIYUN_CONFIG__
#define __ALIYUN_CONFIG__

/* PRODUCT_KEY, DEVICE_NAME and DEVICE_SECRET applied by the console for the equipment certification  */

#if 0
#define PRODUCT_KEY 		   	"a16INy8YJxw"
#define DEVICE_NAME			   	"atbm6421_test0_1"
#define DEVICE_SECRET		   	"RWhL1AUgXe18QyN07EdcmGIgcUaIfAqE"

/* These are pre-defined topics */
#define TOPIC_UPDATE              "/"PRODUCT_KEY"/"DEVICE_NAME"/update"
#define TOPIC_ERROR               "/"PRODUCT_KEY"/"DEVICE_NAME"/update/error"
#define TOPIC_GET                 "/"PRODUCT_KEY"/"DEVICE_NAME"/get"
#define TOPIC_DATA                "/"PRODUCT_KEY"/"DEVICE_NAME"/data"

#else

//"product_key": "a1gfWyNUYDY", "device_name": "test1", "device_secret": "7hblKrEgoEBngdfLmAc2C88Wle3U4Bw0"
//"product_key": "a1gfWyNUYDY", "device_name": "test_cvt", "device_secret": "lR3oJTWVKSGiT2Ar5IGg39E3SscrcRre"
//"product_key": "a1gfWyNUYDY", "device_name": "test2", "device_secret": "KKTdcJlM5zzS292pxj9s0tGY7l2m2Pl8"
//"product_key": "a1gfWyNUYDY", "device_name": "test3", "device_secret": "bDYsjjSpNXspyfe6eKGFYWb5ygNj6NuW"
//"product_key": "a1gfWyNUYDY", "device_name": "test4", "device_secret": "Gd1SLoVMU693lWG756x45KNdHfwxjMks"
//"product_key": "a1gfWyNUYDY", "device_name": "test5", "device_secret": "iw8P4X9RUly6VW6vOGzU3iWvaoO1mukK"
//"product_key": "a1gfWyNUYDY", "device_name": "test6", "device_secret": "sHfzBIkAIa3CCKOJDoAE9MC9uI2RIHkK"
//"product_key": "a1gfWyNUYDY", "device_name": "test7", "device_secret": "BAKUZLoTeILI1wf27CXzPo9aJQilJZa5"
//"product_key": "a1gfWyNUYDY", "device_name": "test8", "device_secret": "PPOhjVgX9TsgxQGycnG9GCKrWRkjW33A"

//"product_key": "a1gfWyNUYDY", "device_name": "test9", "device_secret": "pFfWuH4vdAODxvyqo5qzUFzRqXcnYtAN"
//"product_key": "a1gfWyNUYDY", "device_name": "test10", "device_secret": "WBuomc2Zigk7I7kUb67emisLACgc1Xdu"
//"product_key": "a1gfWyNUYDY", "device_name": "test11", "device_secret": "zsNsxc6Pe34OSsXXA9ZvSeZHJlCD0y3E"
//"product_key": "a1gfWyNUYDY", "device_name": "test12", "device_secret": "QbdSrXkVgV9bpvZ0zH5UV0QyCPSaR5eW"
//"product_key": "a1gfWyNUYDY", "device_name": "test13", "device_secret": "fFwq2T5tyIIQpbNZZr5orsjc5f6WlkGX"
//"product_key": "a1gfWyNUYDY", "device_name": "test14", "device_secret": "jqeuBAESJK9SdMeCyshJL5GuCTGwU2Ti"
//"product_key": "a1gfWyNUYDY", "device_name": "test15", "device_secret": "lh5cEarUdjQA2F0lBK06lzvS7Q1aOmjR"
//"product_key": "a1gfWyNUYDY", "device_name": "test16", "device_secret": "imjdC4jXDXSfoseKjlkyokal9ZezlUS1"
//"product_key": "a1gfWyNUYDY", "device_name": "test17", "device_secret": "3oVWIzoExZhovb0lrvzcVO8aDIcJciwr"
//"product_key": "a1gfWyNUYDY", "device_name": "test18", "device_secret": "KVECQG5NiFxr4Z5epTIbP3IFU5cbnZdd"
//"product_key": "a1gfWyNUYDY", "device_name": "test19", "device_secret": "828IbnfxopxGsHFexTyZwBeYlR60WwtQ"
//"product_key": "a1gfWyNUYDY", "device_name": "test20", "device_secret": "yPmORZgfbAqc6NSy3d3Bpo3z2HNdI4kG"

#define PRODUCT_KEY 		   	"a1gfWyNUYDY"
#define PRODUCT_SECRET 		   	"GmcYO16foisjl97V"
#define DEVICE_NAME			   	"test2"
#define DEVICE_SECRET		   	"KKTdcJlM5zzS292pxj9s0tGY7l2m2Pl8"


#define TOPIC_GET                "/sys/"PRODUCT_KEY"/"DEVICE_NAME"/thing/service/property/get"
#define TOPIC_SET                 "/sys/"PRODUCT_KEY"/"DEVICE_NAME"/thing/service/property/set"
#define TOPIC_POST                "/sys/"PRODUCT_KEY"/"DEVICE_NAME"/thing/service/property/post" 

#endif
#define IOTX_DEVICE_ID           PRODUCT_KEY"."DEVICE_NAME
#define IOTX_DEFAULT_SECUREMODE	 MODE_TLS_DIRECT


/* http_example, default timeout time  */
#define DEFAULT_TIMEOUT_MS 		5000

/* mqtt_example, the maximal length of mqtt msg_buf */
#define MQTT_MSGLEN             (2048)

/* ota_mqtt_example, the maximal length of ota_mqtt msg_buf */
#define OTA_MQTT_MSGLEN         (2048)

#define  ALI_SDK_VER			"0.2.6"



#define EXAMPLE_TRACE(fmt, ...)  \
    do { \
        HAL_Printf("%s|%03d :: ", __func__, __LINE__); \
        HAL_Printf(fmt, ##__VA_ARGS__); \
        HAL_Printf("%s", "\r\n"); \
    } while(0)


#endif

