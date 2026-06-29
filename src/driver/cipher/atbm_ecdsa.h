#ifndef ATBM_RSA_HW_H
#define ATBM_RSA_HW_H


/*** @brief 初始化ECDSA验签硬件模块 
* 该函数用于初始化底层硬件资源，为后续ECDSA签名验签操作做好准备。  
* @return int 初始化结果 
* @retval 0 初始化成功 
* @retval <0 初始化失败（具体负值代表错误码）
*/
int atbm_init_ecdsa_verification(void);


/*** @brief 基于硬件加速执行ECDSA签名验证
** 调用硬件密码加速器，对给定消息哈希值、签名数据和公钥执行ECDSA签名验证。 
* 相比软件实现，可显著提升验签性能与安全性。 
* @param[in] hash_msg 待验证消息的哈希结果（输入） 
* @param[in] sign 待验证的签名数据（输入） 
* @param[in] pub 用于验签的公钥数据（输入） 
* @return int 验签结果 
* @retval 0 签名验证通过 
* @retval 1 签名验证失败 
* @retval <0 执行错误（如参数无效、硬件异常等）
*/
int atbm_ecdsa_sign_verify(uint8_t *hash_msg, uint8_t* sign, uint8_t* pub);


/*** @brief 基于硬件加速执行ECDSA签名验证
 atbm_ecdsa_sign_verify_tls和atbm_ecdsa_sign_verify类似， 差异是把sign参数及公钥参数拆分成两个参数
*/
int atbm_ecdsa_sign_verify_tls(uint8_t *hash_msg, uint8_t* signR, uint8_t* signS, uint8_t* pub_x, uint8_t* pub_y);


/*
//ECDSA sign verification test sample
void test_ecdsa()
{
      uint8_t  pub[64], p_priv[64], sig[64]; ///, hash[32];    
      int res;
      
      //software ecdsa generate public key. 
      p256_gen_keypair(p_priv, pub);  //generate private key and public key
      iot_printf("ecdsa start :%d \n", hal_time_get());
      
      p256_ecdsa_sign(sig, p_priv, hash_test_data, sizeof(hash_test_data));
      iot_printf("ecdsa sign end :%d \n", hal_time_get());
      
      //software ecdsa verification      
      //res = p256_ecdsa_verify(sig, pub, hash_64ka, sizeof(hash_64ka));    
      //software ecdsa sign end      

       //init ecdsa hardware         
       res = atbm_init_ecdsa_verification();
       //hardware ECDSA  sign verification
       iot_printf("ecdsa sign verify stat res:%d :%d \n", res, hal_time_get());
       res = atbm_ecdsa_sign_verify(hash_test_data, sig, pub);
       iot_printf("ecdsa sign verify end res:%d :%d \n", res, hal_time_get());
}
*/
#endif
