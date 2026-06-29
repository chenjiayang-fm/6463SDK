
#ifndef ATBM_ECDH_HW_H
#define ATBM_ECDH_HW_H


/*** @brief 初始化ECDH KEY生成硬件模块 
* 该函数用于初始化底层硬件资源，为后续ECDH KEY 的生成做好准备。  
* @return int 初始化结果 
* @retval 0 初始化成功 
* @retval <0 初始化失败（具体负值代表错误码）
*/
int atbm_ecdh_init_hardware(void);


/*随机数生成32字节本地私钥*/
int atbm_ecdh_private_key_gen(uint8_t *d);


/*** @brief 基于硬件加速生成public key
** 调用硬件加速器，对给定消息私钥、生成ECDH公钥。 
* @param[in] priv 本地私钥（输入） 
* @param[out] pub_x 公钥X部分（输出） 
* @param[out] pub_y 公钥Y部分（输出） 
* @return int  返回公钥生成状态
* @retval 0   公钥生成成功 
* @retval <0 执行错误（如参数无效、硬件异常等）
*/
int atbm_ecdh_public_key_gen(uint8_t *priv, uint8_t *pub_x, uint8_t *pub_y);


/*** @brief 基于硬件加速生成共享密钥shared  key
* @param[in] pub_x 公钥X部分（输入） 
* @param[in] pub_y 公钥Y部分（输入） 
* @param[in] d 本地私钥（输入） 
* @param[out] s 共享密钥（输出） 

* @return    返回状态 
* @retval 0   共享密钥生成成功
* @retval <0 执行错误（如参数无效、硬件异常等）
*/
int atbm_ecdh_shared_key_gen(uint8_t *x, uint8_t *y, uint8_t *d, uint8_t *s);



/*
void test_ecdh_sample()
{
    int ret;
 #if TEST_USED_GOLD_DATA
   //test used golden data
 #else
	uint8_t local_priv[32];
    uint8_t peer_priv[32]; 
 #endif       
	uint8_t local_x[32];
	uint8_t local_y[32];
	uint8_t peer_x[32];
	uint8_t peer_y[32];
    
	uint8_t shared_key_local[32];    	
    uint8_t shared_key_peer[32];
   
	// the whole process of ECDH is:
	// 1. generate a local private-key d;
	// 2. use local private-key d to generate local public-key (local_x, local_y);
	// 3. send local public-key (local_x, local_y) to the peer;
	// 4. receive peer public-key (peer_x, peer_y) from the peer;
	// 5. use local private-key d and peer public-key (peer_x, peer_y) to generate shared-key s;
	// then we can use shared-key s to obtain an encrypted channel.
    
	// load instructions and constants
    atbm_ecdh_init_hardware();
    
	// 1. generate a local private-key d;
	atbm_ecdh_private_key_gen(local_priv);	    
	// 2. use local private-key d to generate local public-key (local_x, local_y);
	atbm_ecdh_public_key_gen(local_priv, local_x, local_y);
	DBG_Printf("local key done!!!\n");
	// 3. send local public-key (local_x, local_y) to the peer;
	//send_to_peer(local_x, local_y);	
	// 4. receive peer public-key (peer_x, peer_y) from the peer;
	//receive_from_peer(*peer_x, *peer_y);

    //3,4 use local generated public key for test.    
     //atbm_ecdh_private_key_gen(peer_priv);     
    atbm_ecdh_public_key_gen(peer_priv, peer_x, peer_y);
    DBG_Printf("peer key done!!!\n");
    	
	// 5. use local private-key d and peer public-key (peer_x, peer_y) to generate shared-key s;
	atbm_ecdh_shared_key_gen(peer_x, peer_y, local_priv, shared_key_local);

    // 6. use peer private-key d and local public-key (local_x, local_y) to generate shared-key s;
    atbm_ecdh_shared_key_gen(local_x, local_y, peer_priv, shared_key_peer);
	
    //compare local generated shared key with peer generated shared key
    ret = memcmp(shared_key_local, shared_key_peer, 32);
    iot_printf("compare ret:%d s:0x%x s:0x%x\n", ret, shared_key_local[0], shared_key_peer[0]);	
}
*/
#endif
