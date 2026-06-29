/**************************************************************************************************************
 * altobeam iot at cmd file
 * Flash partition: 8M
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  redistribute it and/or modify
 *****************************************************************************************************************/
#ifndef _FLASH_CONFIG_PARAM_
#define _FLASH_CONFIG_PARAM_

/*============================================================================
 * 公共常量（与具体地址无关，用于长度/派生计算）
 *============================================================================*/
#define FLASH_CODE_UPDATA_FLAG_SECTION_LEN    DEVICE_PAGE_SIZE

/*============================================================================
 * 1. Boot 区（按地址升序：ADDR -> LEN）
 *============================================================================*/
#define FLASH_BOOT_CODE_SECTION_ADDR          (FLASH_BASE + 0x000000)   /* 引导代码 struct flash_boot_section */
#define FLASH_CONST_USER_PARAM_SECTION_ADDR   (FLASH_BASE + 0x00E000)   /* 常量用户参数*/
#define FLASH_BOOT_PARAM_SECTION_ADDR         (FLASH_BASE + 0x00F000)   /* 引导参数 struct flash_ap_config_section */
#define FLASH_BOOT_PARAM_SECTION_LEN          (0x1000)

/*============================================================================
 * 2. Code 区（按地址升序：ADDR -> LEN）
 *============================================================================*/
#define FLASH_CODE_SECTION_ADDR               (FLASH_BASE + 0x010000)
#define FLASH_CODE1_SECTION_ADDR              FLASH_CODE_SECTION_ADDR
#define FLASH_CODE2_SECTION_ADDR              (FLASH_BASE + 0x040000)
#define FLASH_CODE_CONFIG_SECTION_ADDR        (FLASH_BASE + 0x3FFC00)
#define FLASH_CODE_CONFIG_SECTION_LEN         0x300
#define FLASH_CODE_SECTION_LEN                (FLASH_CODE_CONFIG_SECTION_ADDR - FLASH_CODE_SECTION_ADDR)
#define FLASH_CODE1_SECTION_LEN               (FLASH_CODE2_SECTION_ADDR - FLASH_CODE1_SECTION_ADDR)
#define FLASH_CODE2_SECTION_LEN               (FLASH_BOOT_PARAM_SECTION2_ADDR - FLASH_CODE2_SECTION_ADDR - FLASH_CODE_UPDATA_FLAG_SECTION_LEN)
#define FLASH_CODE_FLAG_SECTION_ADDR          (FLASH_BASE + 0x3FFF00)    /* 运行码 OTA 标志 */

/*============================================================================
 * 3. 运行时参数与用户数据区（按地址升序：ADDR -> LEN）
 *============================================================================*/
#define FLASH_BOOT_PARAM_SECTION2_ADDR        (FLASH_BASE + 0x400000)   /* 运行时 boot 参数 */
#define FLASH_USR_KEY_SECTION_ADDR            (FLASH_BASE + 0x401000)
#define FLASH_USR_KEY_SECTION_LEN             (0x1000)
#define FLASH_BOOT_PARAM_SECTION2_BAK_ADDR    (FLASH_BASE + 0x402000)   /* boot 参数备份 */
#define FLASH_BOOT_PARAM_SECTION2_BAK_LEN     (0x1000)
#define FLASH_USR_DATA_SECTION_ADDR           (FLASH_BASE + 0x403000)   /* 用户数据1 */
#define FLASH_USR_DATA_SECTION_LEN            (0x8000)
#define FLASH_USR_DATA_SECTION2_ADDR          (FLASH_BASE + 0x40B000)   /* 用户数据2 / Debug Event */
#define FLASH_USR_DATA_SECTION2_LEN           (0x3000)
#define FLASH_DEBUG_EVENT_INDEX               FLASH_USR_DATA_SECTION2_ADDR
#define FLASH_DEBUG_EVENT_INFO_1              (FLASH_USR_DATA_SECTION2_ADDR + 0x1000)
#define FLASH_DEBUG_EVENT_INFO_2              (FLASH_USR_DATA_SECTION2_ADDR + 0x2000)
#define FLASH_DELTA_GAIN_TEMP_DCXO_ADDR       (FLASH_BASE + 0x40E000)    /* 校准数据 */
#define FLASH_REBOOT_USER_FLAG_ADDR           (FLASH_BASE + 0x40F000)   /* 重启用户标志 */
#define FLASH_REBOOT_USER_FLAG_LEN            (0x1000)
#define FLASH_USR_DATA_SECTION3_ADDR          (FLASH_BASE + 0x410000)   /* 用户数据3 */
#define FLASH_USR_DATA_SECTION3_LEN           (0x50000)

/*============================================================================
 * 4. OTA 更新区（按地址升序：ADDR -> LEN）
 *============================================================================*/
#if CONFIG_OTA_COMPRESS_BIN
/* 压缩 OTA：仅 Code1 更新区 */
#define FLASH_CODE1_UPDATA_SECTION_ADDR       (FLASH_BASE + 0x560000)   /* OTA 码1 缓存（压缩） */
#define FLASH_CODE1_UPDATA_SECTION_LEN        (0x2A0000 - FLASH_CODE_UPDATA_FLAG_SECTION_LEN)
#define FLASH_CODE2_UPDATA_SECTION_ADDR       (FLASH_CODE1_UPDATA_SECTION_ADDR + FLASH_CODE1_UPDATA_SECTION_LEN)
#define FLASH_CODE2_UPDATA_SECTION_LEN        (0)
#else
/* 非压缩 OTA：Code1 + Code2 更新区 */
#define FLASH_CODE1_UPDATA_SECTION_ADDR       (FLASH_BASE + 0x510000)   /* OTA 码1 缓存 */
#define FLASH_CODE1_UPDATA_SECTION_LEN        FLASH_CODE1_SECTION_LEN
#define FLASH_CODE2_UPDATA_SECTION_ADDR       (FLASH_CODE1_UPDATA_SECTION_ADDR + FLASH_CODE1_UPDATA_SECTION_LEN)
#define FLASH_CODE2_UPDATA_SECTION_LEN        FLASH_CODE2_SECTION_LEN
#endif

#define FLASH_CODE_UPDATA_FLAG_SECTION_ADDR   (FLASH_CODE2_UPDATA_SECTION_ADDR + FLASH_CODE2_UPDATA_SECTION_LEN)
#define FLASH_CODE2_UPDATA_SECTION_END_ADDR   FLASH_CODE_UPDATA_FLAG_SECTION_ADDR

/*============================================================================
 * 5. Boot Param 内子块（BLOCK_* 为 0x00F000 内偏移划分）
 *============================================================================*/
#define BLOCK_BOOT_PARAM_ADDR                 FLASH_BOOT_PARAM_SECTION_ADDR
#define BLOCK_BOOT_PARAM_LEN                  0x400
#define BLOCK_UART_PARAM_ADDR                 (FLASH_BOOT_PARAM_SECTION_ADDR + BLOCK_BOOT_PARAM_LEN)
#define BLOCK_UART_PARAM_LEN                  0x100
#define BLOCK_TCP_PARAM_ADDR                  (BLOCK_UART_PARAM_ADDR + BLOCK_UART_PARAM_LEN)
#define BLOCK_TCP_PARAM_LEN                   0x100

/*============================================================================
 * 6. 其它
 *============================================================================*/
#define IOT_MAX_SSFS_SIZE                     (1 * 1024 * 1024)
#define FLASH_OFFSET_MASK                     0x3fffff   /* 8M 寻址掩码 */

#endif /* _FLASH_CONFIG_PARAM_ */
