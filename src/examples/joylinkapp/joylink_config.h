#ifndef JOYLINK_CONFIG_H
#define JOYLINK_CONFIG_H

/*
*************************************************************************************************
*																														*
*		以下信息由开发者像京东获取，并填写到本文件中，demo使用的altobeam 默认注册信息								*
*																														*
*************************************************************************************************
UUID
28892E系统分配的产品唯一标识码
SecretKey
JPZERCMWAAM729RW一键配置的加密秘钥
品类
智能家居 > 生活电器 > 插座   (CID:25)
*品牌

AltoBeam
   (品牌ID:449)
*产品名称

智能插座
*产品型号

Plug001
  
+ 添加型号
设备类型
普通设备
技术方案
已选协议
Joylink2.0
已选技术方案
Wi-Fi方案
接入方式
直连 通过 Wi-Fi 直接接入京东云
通讯方式
与云端通讯方式:Wi-Fi

设备 ··· Wi-Fi··· 京东云
安全认证
认证方案
设备认证云端
公钥信息
035460576879F60ED35301D4B8415C36F7BB06113145F7EC9CFF77A7FCD34C9944
*/

/* 设备品类码 */

#define JOYLINK_CID 							"0025"

/*公钥信息*/
#define JOYLINK_CLOUD_PUBLIC_KEY				"035460576879F60ED35301D4B8415C36F7BB06113145F7EC9CFF77A7FCD34C9944"

/*系统分配的产品唯一标识码*/
#define JOYLINK_CLOUD_UUID						"28892E"

/*一键配置的加密秘钥*/
#define JOYLINK_SMARTCONFIG_SECRETKEY			"JPZERCMWAAM729RW"

/*
	是否支持局域网控制
    E_LAN_CTRL_DISABLE = 0,
    E_LAN_CTRL_ENABLE = 1
*/
#define JOYLINK_LAN_CONTROL							E_LAN_CTRL_ENABLE

/*
数据是使用json 或者lua script 方式传输
   E_CMD_TYPE_JSON = 0,
   E_CMD_TYPE_LUA_SCRIPT = 1
*/
#define JOYLINK_CMD_TRAN_TYPE						E_CMD_TYPE_LUA_SCRIPT

/*
设置类型，通过注册信息获取
    E_JLDEV_TYPE_NORMAL = 0,
    E_JLDEV_TYPE_GW = 1,
    E_JLDEV_TYPE_SUB = 2,
    E_JLDEV_TYPE_AGENT_GW = 3
*/
#define JOYLINK_DEV_TYPE								E_JLDEV_TYPE_NORMAL
/*
版本号，默认为1
*/
#define JOYLINK_VERSION									1
/*
服务器端口号，目前固定为2002
*/
#define JOYLINK_SERVER_PORT							2002

#endif //JOYLINK_CONFIG_H