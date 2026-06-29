http_ota_firmware_pack_SVNxxxx

tool 1:把两个bin文件fw_update1.bin,fw_update2.bin 合并成一个bin文件, Http下载升级使用。

tool 2:把 boot_flash.bin      (bootloadder）
          firmware_iccm.bin  (运行在CPU内部RAM的code，bootloader启动后把这部分code从flash拷贝到RAM区)
          firmware_flash.bin  (运行在flash的code)
          打包成一个Flash文件.