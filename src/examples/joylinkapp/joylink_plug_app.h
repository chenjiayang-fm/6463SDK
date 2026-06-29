#ifndef __APP_JOYLINK_H__
#define __APP_JOYLINK_H__

#include "joylink.h"

#define JOYLINK_OK 	0
#define JOYLINK_ERR 	-1



typedef struct {
    JLDevice_t device_info;
    const char *innet_aes_key;
} joylink_info_t;


/**
  * @brief get the system jlp info, e.g. "feedid".
  *
  * @param jlp  memory must be ready.
  *
  * @return
  *    - JOYLINK_OK: get ok
  *    - JOYLINK_ERR: get err
  */
int ylink_get_jlp_info(joylink_info_t *joylink_info);

/**
  * @brief set the fimware version to the flash.
  *
  * @param version fimware version.
  *
  * @return
  *    - void
  */
void esp_joylink_set_version(uint8_t version);



#endif

