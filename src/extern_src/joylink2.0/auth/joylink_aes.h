#ifndef JOYLINK2_AES_H
#define JOYLINK2_AES_H 

#ifdef __cplusplus
extern "C"
{
#endif

#include "type.h"

enum
{
    JOYLINK_SUCCESS                 = 0,
    JOYLINK_BUFFER_SPACE_ERR        = -100,             /*buffer涓嶈冻**/
    JOYLINK_RECV_LEN_ERR            = -101,             /*鎺ユ敹鏁版嵁闀垮害鏈夎*/
    JOYLINK_CHECKSUM_ERR            = -102,             /*鏁版嵁鏍￠獙澶辫触**/
    JOYLINK_GET_CMD_ERR             = -103,             /*鎺ユ敹鍛戒护绫诲瀷鏈夎*/
    JOYLINK_GET_DEVID_ERR           = -104,             /*璁惧ID涓嶄竴鑷�/*/
    JOYLINK_DEVID_ERR               = -105,             /*璁惧ID鏈夎**/
    JOYLINK_TOKEN_ERR               = -106,             /*璁惧TOKEN鏈夎**/
    JOYLINK_ENCTYPE_ERR             = -107,             /*涓嶆敮鎸佺殑鍔犲瘑绛栫暐*/
    JOYLINK_MAGIC_ERR               = -108,             /*鏃犳晥鏁版嵁鍖�magic鏈夎**/
    JOYLINK_ENCINFO_ERR             = -109,             /*鍔犲瘑淇℃伅鏈夎**/
    
    
    JOYLINK_PARAM_INVALID           = -1000,            /*鍙傛暟鏁版嵁鏈夎**/
    JOYLINK_SYSTEM_ERR              = -1001,            /*绯荤粺璋冪敤閿欒,渚嬪鍒涘缓socket澶辫触**/
    JOYLINK_NETWORK_TIMEOUT         = -1002,            /*缃戠粶瓒呮椂*/
    JOYLINK_RECV_DATA_ERR           = -1003,             /*鎺ユ敹鍒扮殑鏁版嵁鏈夎*/
    JOYLINK_CANCEL_ERR              = -1004,            /*鐢ㄦ埛鍙栨秷鎿嶄綔**/
};

// ARC4 crypt, 鑻ユ湁鐢ㄦ埛鑷繁瀹炵幇, 鍒欏畯瀹氫箟涓�
#define HARDWARE_ARC4   0
extern int joylinkEnc1Crypt(UINT8 *key, UINT32 keyLen, UINT8 *data, UINT32 len);

#define JOYLINK_ENC2_ENCRYPT     1
#define JOYLINK_ENC2_DECRYPT     0

//#define JOYLINK_ERR_ENC2_INVALID_KEY_LENGTH                -0x0020  /**< Invalid key length. */
//#define JOYLINK_ERR_ENC2_INVALID_INPUT_LENGTH              -0x0022  /**< Invalid data input length. */

//AES crypt, 鑻ョ敤鎴疯嚜宸卞疄鐜帮紝鍒欏畯瀹氫箟涓�
#define HARDWARE_AES    0
extern int joylinkEnc2Crypt(UINT8 *key, UINT32 keyLen, UINT8 *iv, UINT8 *data, UINT32 *len, UINT32 maxLen, int isPKCS5, int type);

//MD5 crypt, 鑻ョ敤鎴疯嚜宸卞疄鐜帮紝鍒欏畯瀹氫箟涓�
#define HARDWARE_MD5    1
extern void joylinkENC3(UINT8 *input, UINT32 inputlen, UINT8 output[16]);


#define JOYLINK_ENC4_KEY_BIT     1024
#define JOYLINK_ENC4_ENCRYPT     1
#define JOYLINK_ENC4_DECRYPT     0
//RSA crypt, 闇�鐢辩敤鎴疯嚜宸卞疄鐜�
#define HARDWARE_RSA    1
extern int joylinkEnc4Crypt(UINT8 *input, UINT32 inputLen, UINT8 *output, UINT32 maxLen, UINT8 *key, int type);

#ifdef __cplusplus
}
#endif
    
#endif
