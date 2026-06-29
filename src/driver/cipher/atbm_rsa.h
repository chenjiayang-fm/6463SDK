#ifndef ATBM_RSA_HW_H
#define ATBM_RSA_HW_H

/**
 * This function initializes an RSA2048 hardware.
 */
int atbm_rsa_hardware_init();


/**
 * This function used to generate RSA2048 signed value or generate RSA2048 hash value .
 
 function: generate RSA signed value: 
   input: hash, n and d
   hash: The encoded hash msg
   d:    The private exponent
   n:    The public modulus.  
   output: s
   s: rsa signed data.   
   
   atbm_rsa_execute(hash, d, n, 8);
   atbm_rsa_result(s, 8); 
   
 function: generate encoded hash msg
   input: s, e and n
   s: rsa signed value
   e: The public exponent
   n: The public modulus.
   output: hash_res
   hash_res: encoded hash msg, rsa verification used.
   
   atbm_rsa_execute(s, e, n, 8);
   atbm_rsa_result(hash_res, 8);
 */
bool atbm_rsa_execute(uint8_t* man, uint8_t* exp, uint8_t* mod, uint8_t num);


/**
 * This function save atbm_rsa_execute generated value .
 */
bool atbm_rsa_result(u8* res, u8 num);





/*
typically use case
1, init rsa hardware
 atbm_rsa_hardware_init();

2, rsa signature generation
  use hash, n and d, get rsa signed s
   d: The private exponent
   n:  The public modulus.
   s: rsa signed value
  atbm_rsa_execute(hash, d, n, 8);
  atbm_rsa_result(s, 8);   

3, signature verification
   use s, e and n generate hash value
   s: rsa signed value
   e: The public exponent
   n: The public modulus.
   hash_res: verify result: padding hash value
  atbm_rsa_execute(s, e, n, 8);
  atbm_rsa_result(hash_res, 8);
 
 4, compare hash value
    memcmp(hash, hash_res, 32);
*/

#endif
