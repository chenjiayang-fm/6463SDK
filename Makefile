
MY_SRC ?=$(shell pwd)
RTOS_TOP := $(MY_SRC)/

include $(MY_SRC)/config.include

LWIP_SOURCE_SDK := y
##EROS
CHIP ?= EROS
#MAPING TYPE
#0/1/2/3/4/5/6/7/8/9/10/11/12/13/14/15/16
TYPE_NUM=15
#cache type
#itcm_64K/itcm_32K/ahb_64K/ahb_32K/no_cache
CACHE_TYPE=itcm_32K
#ota compress support
OTA_COMPRESS_BIN := y

##Model feature SETTING
ifeq ($(CONFIG_CHIP_MODEL), AH4)
MODEL_FEATURE = AH4
endif

##FLASH size SETTING
ifeq ($(CONFIG_FLASH_SIZE), 2M)
FLASH_SIZE = 2M
else
ifeq ($(CONFIG_FLASH_SIZE), 4M)
FLASH_SIZE = 4M
else
ifeq ($(CONFIG_FLASH_SIZE), 8M)
FLASH_SIZE = 8M
else
FLASH_SIZE = 2M
endif
endif
endif

##DCDC config SETTING
ifeq ($(CONFIG_DCDC_SET), single_dcdc)
DCDC_CONFIG = single_dcdc
else
ifeq ($(CONFIG_DCDC_SET), double_ioctrl_atbm)
DCDC_CONFIG = double_ioctrl_atbm
else
ifeq ($(CONFIG_DCDC_SET), double_ioctrl)
DCDC_CONFIG = double_ioctrl
else
DCDC_CONFIG = double_inverter
endif
endif
endif

##32K config SETTING
ifeq ($(CONFIG_32K_SET), no_32k)
CRYSTAL32_CONFIG = no_32k
else
ifeq ($(CONFIG_32K_SET), inner_32k)
CRYSTAL32_CONFIG = inner_32k
else
ifeq ($(CONFIG_32K_SET), outer_32k)
CRYSTAL32_CONFIG = outer_32k
else
CRYSTAL32_CONFIG = outer_32k
endif
endif
endif

##Matter config SETTING
ifeq ($(CONFIG_SUPPORT_MATTER), y)
SUPPORT_MATTER = y
else
SUPPORT_MATTER = n
endif

##IPV6 config SETTING
ifeq ($(CONFIG_SUPPORT_IPV6), y)
SUPPORT_IPV6 = y
else
SUPPORT_IPV6 = n
endif

##BLE config SETTING
ifeq ($(CONFIG_BLE_CONFIG), none)
BLE_HOST = none
else
ifeq ($(CONFIG_BLE_CONFIG), nimble_v42)
BLE_HOST = nimble_v42
else
BLE_HOST = none
endif
endif

include Makefile.ver_svn
include $(RTOS_TOP)/Makefile.include
RTOS_COMM_PATH := $(RTOS_TOP)/src/
SDK_LWIP_PATH := $(RTOS_COMM_PATH)/extern_src/lwip
ALI_SDK_PATH := $(RTOS_COMM_PATH)/extern_src/ali_sdk
ifeq ($(SUPPORT_MATTER),y)
MBEDTLS_SDK_PATH := $(RTOS_COMM_PATH)/extern_src/mbedtls-2.28.2
else
MBEDTLS_SDK_PATH := $(RTOS_COMM_PATH)/extern_src/mbedtls
endif
ifeq ($(MBEDTLS_NEW),y)
MBEDTLS_SDK_PATH := $(RTOS_COMM_PATH)/extern_src/mbedtls-3.6.4
endif
FREERTOS_SDK_PATH := $(RTOS_COMM_PATH)/extern_src/rtos-freertos
APP_ALIYUN_PATH			:= $(RTOS_COMM_PATH)/examples/aliyun_app
APP_JOYLINK_PATH		:= $(RTOS_COMM_PATH)/examples/joylinkapp
ALI_HTTP_SAMPLE := $(sort $(wildcard $(APP_ALIYUN_PATH)/http/*.c))
ALI_MQTT_SAMPLE := $(sort $(wildcard $(APP_ALIYUN_PATH)/mqtt/*.c))
ALI_OTA_SAMPLE := $(sort $(wildcard $(APP_ALIYUN_PATH)/ota/*.c))
JOYLINK_SAMPLE := $(sort $(wildcard $(APP_JOYLINK_PATH)/*.c))
DMA_DRIVER_SRC		:= $(RTOS_COMM_PATH)/driver/dma/dmad.c
SPI_DRIVER_SRC	:= $(RTOS_COMM_PATH)/driver/spi/spi.c
PS_DRIVER_SRC	:= $(RTOS_COMM_PATH)/driver/powersave/powersave.c
WDT_DRIVER_SRC	:= $(RTOS_COMM_PATH)/driver/wdt/wdt.c

APP_WIFI_SRC	:=	$(RTOS_COMM_PATH)/examples/wifi/app_wifi.c \
						$(RTOS_COMM_PATH)/examples/wifi/wifi.c  \
						$(RTOS_COMM_PATH)/examples/tcp_socket/tcpapp.c \
						$(RTOS_COMM_PATH)/examples/udp_socket/udpapp.c \
						$(RTOS_COMM_PATH)/examples/webserver/webserver.c \
						$(RTOS_COMM_PATH)/examples/net_server/net_server.c  \
						$(RTOS_COMM_PATH)/examples/net_server/atbmconn.c \
						$(RTOS_COMM_PATH)/examples/tftp_client/tftp_app.c  \
						$(RTOS_COMM_PATH)/examples/test/sys_test.c \
						$(RTOS_COMM_PATH)/examples/mbedtls_app/atbm_mbedtls_app.c \
						$(RTOS_COMM_PATH)/examples/iperf_ssl/iperf_ssl.c \
						$(RTOS_COMM_PATH)/examples/http_client/httpclient.c \
						$(RTOS_COMM_PATH)/examples/sdio_demo/sdio_demo_main.c  \
						$(RTOS_COMM_PATH)/examples/ex_config/ex_config.c  \
						$(ALI_OTA_SAMPLE) \
						$(ALI_HTTP_SAMPLE) \
						$(ALI_MQTT_SAMPLE) \
						$(JOYLINK_SAMPLE) \
						$(RTOS_COMM_PATH)/driver/spi/spi.c\
						$(RTOS_COMM_PATH)/driver/spi/spi_bridge_master.c \
						$(RTOS_COMM_PATH)/driver/spi/spi_bridge_slave.c \
						$(RTOS_COMM_PATH)/driver/dma/dmad.c\
						$(RTOS_COMM_PATH)/driver/gpio/gpio.c\
						$(RTOS_COMM_PATH)/driver/i2c/i2c.c\
						$(RTOS_COMM_PATH)/driver/pwm/pwm.c


ifeq ($(CONFIG_UART_USE_NEW),y)
APP_WIFI_SRC		+= $(RTOS_COMM_PATH)/driver/uart_new/uart.c
else
APP_WIFI_SRC		+= $(RTOS_COMM_PATH)/driver/uart/uart.c
endif

ifeq (y,$(CONFIG_SPI_SLAVE_FUNC))
APP_WIFI_SRC	+= $(RTOS_COMM_PATH)/driver/spi/hi_spi.c
SPI_DRIVER_SRC += $(RTOS_COMM_PATH)/driver/spi/hi_spi.c
endif
								
ifeq (y,$(CONFIG_CSJON_ENABLE))				
APP_WIFI_SRC	+=	$(RTOS_COMM_PATH)/extern_src/json/cJSON.c
endif	
				
ifeq ($(CONFIG_OTA_SUPPORT),y)
APP_WIFI_SRC	+=		$(RTOS_COMM_PATH)/examples/http_ota/http_ota.c 
endif
				
ifeq ($(CONFIG_OTA_SUPPORT),y)
APP_WIFI_SRC	+=		$(RTOS_COMM_PATH)/examples/http_ota/http_ota.c 
endif

ifeq ($(CONFIG_FILE_SYSTEM_SUPPORT),y)
APP_WIFI_SRC	+=		$(RTOS_COMM_PATH)/examples/super_simple_fs/ssfs.c
endif

ifeq ($(CONFIG_ALI_LIGHT),y)
APP_WIFI_SRC += $(sort $(wildcard $(APP_ALIYUN_PATH)/light/*.c))
else ifeq ($(CONFIG_ALI_SWITCH),y)
APP_WIFI_SRC += $(sort $(wildcard $(APP_ALIYUN_PATH)/switch/*.c))
else
APP_WIFI_SRC += $(RTOS_COMM_PATH)/examples/user_app/user_main.c
endif

APP_ATCMD_SRC	:=	$(RTOS_COMM_PATH)/at/app_wifi_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_flash_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_AT_cmd.c

ifeq ($(CONFIG_AT_CMD_SUPPORT),y)

APP_ATCMD_SRC	+=			$(RTOS_COMM_PATH)/at/app_sys_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_net_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_mqtt_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_websocket_AT_cmd.c	\
						$(RTOS_COMM_PATH)/at/app_http_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_dev_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_wifi_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_new_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_AT_cmd.c  \
						$(RTOS_COMM_PATH)/at/app_AT_cmd_comm.c  \
						$(RTOS_COMM_PATH)/at/app_custom_AT_cmd.c
endif

ifeq ($(CONFIG_UART_USE_NEW),y)
LIB_CLI_SRC :=$(RTOS_COMM_PATH)/cli_new/command.c\
							$(RTOS_COMM_PATH)/cli_new/console.c\
							$(RTOS_COMM_PATH)/cli_new/cli.c 
else
LIB_CLI_SRC :=$(RTOS_COMM_PATH)/cli/uart1.c \
							$(RTOS_COMM_PATH)/cli/uart2.c \
							$(RTOS_COMM_PATH)/cli/command.c \
							$(RTOS_COMM_PATH)/cli/console.c \
							$(RTOS_COMM_PATH)/cli/cli.c
endif

APP_WIFI_SRC	+=	${SPI_DRIVER_SRC} \
						${DMA_DRIVER_SRC} \
						${PS_DRIVER_SRC}\
						${WDT_DRIVER_SRC}

SDK_LIB_MQTT_SRC := \
	$(LIB_MQTT_PATH)/library/MQTTClient.c \
	$(LIB_MQTT_PATH)/library/MQTTConnectClient.c \
	$(LIB_MQTT_PATH)/library/MQTTConnectServer.c \
	$(LIB_MQTT_PATH)/library/MQTTDeserializePublish.c \
	$(LIB_MQTT_PATH)/library/MQTTPacket.c \
	$(LIB_MQTT_PATH)/library/MQTTSerializePublish.c \
	$(LIB_MQTT_PATH)/library/MQTTSubscribeClient.c \
	$(LIB_MQTT_PATH)/library/MQTTSubscribeServer.c \
	$(LIB_MQTT_PATH)/library/MQTTUnsubscribeClient.c \
	$(LIB_MQTT_PATH)/library/MQTTUnsubscribeServer.c \
	$(LIB_MQTT_PATH)/platform/MQTTFreeRTOS.c
ifeq (y,$(MQTT_V5))
SDK_LIB_MQTT_SRC += $(LIB_MQTT_PATH)/library/V5/MQTTProperties.c \
				$(LIB_MQTT_PATH)/library/V5/MQTTV5Format.c \
				$(LIB_MQTT_PATH)/library/V5/MQTTV5Packet.c \
				$(LIB_MQTT_PATH)/library/V5/MQTTV5Log.c
else
SDK_LIB_MQTT_SRC += $(LIB_MQTT_PATH)/library/V3/MQTTFormat.c
endif

SDK_LIB_WEBSOCKET_SRC := \
	$(LIB_WEBSOCKET_PATH)/websocket.c \
	$(LIB_WEBSOCKET_PATH)/wslay/wslay_event.c \
	$(LIB_WEBSOCKET_PATH)/wslay/wslay_frame.c \
	$(LIB_WEBSOCKET_PATH)/wslay/wslay_net.c \
	$(LIB_WEBSOCKET_PATH)/wslay/wslay_queue.c \
	$(LIB_WEBSOCKET_PATH)/wslay/wslay_stack.c
	

ifeq (y,$(CONFIG_MQTT_AT_CMD_LIB))
SDK_LIB_MQTT_SRC_OBJS := $(patsubst %.c,%.o,${SDK_LIB_MQTT_SRC})
MQTT_TARGET = libmqtt.a
else
MQTT_TARGET =
endif

ifeq (y,$(CONFIG_WEBSOCKET_LIB))
SDK_LIB_WEBSOCKET_SRC_OBJS := $(patsubst %.c,%.o,${SDK_LIB_WEBSOCKET_SRC})
WEBSOCKET_TARGET = libwebsocket.a
else
WEBSOCKET_TARGET =
endif


SDK_LIB_MBEDTLS_LIB_SRC := $(sort $(wildcard $(MBEDTLS_SDK_PATH)/library/*.c)) 
SDK_LIB_MBEDTLS_SRC_OBJS := $(patsubst %.c,%.o,${SDK_LIB_MBEDTLS_LIB_SRC})


SDK_LIB_FREERTO_LIB_SRC := $(sort $(wildcard $(FREERTOS_SDK_PATH)/*.c)) 
SDK_LIB_FREERTO_LIB_SRC += $(FREERTOS_SDK_PATH)/portable/heap_2.c
SDK_LIB_FREERTO_SRC_OBJS := $(patsubst %.c,%.o,${SDK_LIB_FREERTO_LIB_SRC})

ifeq ($(SUPPORT_MATTER),y)
COM_MATTER_SRC := 
COM_MATTER_SRC	+=$(LIB_EASYFLASH_PATH)/src/easyflash.c \
					$(LIB_EASYFLASH_PATH)/src/ef_env.c \
					$(LIB_EASYFLASH_PATH)/src/ef_env_legacy.c \
					$(LIB_EASYFLASH_PATH)/src/ef_env_legacy_wl.c \
					$(LIB_EASYFLASH_PATH)/src/ef_iap.c \
					$(LIB_EASYFLASH_PATH)/src/ef_log.c \
					$(LIB_EASYFLASH_PATH)/src/ef_utils.c \
					$(LIB_EASYFLASH_PATH)/port/ef_port.c

COM_MATTER_SRC	+=$(sort $(wildcard $(ROUTE_HOOK_PATH)/*.c))

COM_MATTER_SRC	+=$(LIB_MATTER_PATH)/atbm_cpp_atomic.cpp
#COM_MATTER_SRC +=$(LIB_MATTER_PATH)/__atomic_compare_exchange_1.S
endif

ifeq ($(CONFIG_MQTT_AT_CMD_LIB),y)
#APP_ATCMD_SRC	+=			$(LIB_ALI_SDK_SRC) 
endif
##################################################################
#								 																								#
# We have applications									 												#
##################################################################
APP ?= WIFI

WIFI_DRIVER_SRC	:= ${UART_DRIVER_SRC}\
									${FLASH_DRIVER_SRC} \
									${GPIO_DRIVER_SRC} \
	
##########################################################################



CONFIG_H = $(RTOS_TOP)/include/rtos-comm/include/config/ae210p.h


#################################################################
#																																#
# Source code to each application																#
#																																#
#################################################################
SRCS := \
	${NDS32_SRC} \
	${RTOS_SRC} \
	${LIBC_SRC} \
	${${APP}_DRIVER_SRC} \
	${${APP}_LIB_SRC} \
	${RTOS_API_SRC} \
	${APP_ATCMD_SRC}
	


${APP}_SRCS		:= ${SRCS} ${APP_${APP}_SRC} 
${APP}_AS_SRCS	+= ${BOOT_SRC}

# % can match to all the strings
${APP}_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${${APP}_SRCS}))
${APP}_AS_OBJS := $(patsubst %.S,%.o,${${APP}_AS_SRCS})

OBJS = ${${APP}_OBJS} ${${APP}_AS_OBJS}


	
.PHONY: all clean distclean
all: ${APP}.elf
	if test ! -d ./build; then \
		mkdir ./build; \
	fi
	mv ${APP}.elf  ./build
	mv  ./build/$(APP).elf  ./build/iot.out
	mv  ./link.map  ./build/ap_link.map
	
	#$(MY_SRC)/combin.exe  -l  196608  -L  49152  -n  $(BUILD)$(VARIANT).bin  -v  $WCREV$
	$(OBJCOPY) -O binary -R .note -R .comment -R .sbss -R .dtcm_alloc -R .psram_alloc -R SM_REGION_SHARE -R SM_REGION_ZI -R SM2_REGION_ZI -R SM_REGION_PACKET_RX -R SM_REGION_PACKET -R SM_REGION_CODE -S  ./build/iot.out ap.bin
	#$(OBJCOPY) -O binary -j  .FLASH_CODE  -j SM_REGION_CODE  -S  rtos-freertos/build/ap.out flash.bin	
	#用于在bin 文件最后产生checksum，用于升级，具体请看《12	Wifi iot OTA 流程 function》
	$(RTOS_TOP)/tools/combin_iot_hare.exe NULL.bin ap.bin -o fw_update1.bin fw_update2.bin  -p 12967 $(SVN_VER) 0 196608
	
	mv *.bin 		./bin/
	@echo ">>>>>>>>>>>>>> sdk make end <<<<<<<<<<<<<<"

	
.SUFFIXES : .o .c .S

.c.o :
	$(CC)  -c $(CFLAGS) $< -o $@
.cpp.o :
	$(CPP) -c $(CPPFLAGS) $< -o $@
.S.o :
	$(CC)  -c $(CFLAGS) $(AFLAGS) $< -o $@
	
#################### ALL OBJS FOR LIBRARY ########################

SDK_LIB_LWIP_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${LIB_LWIP_SRC}))
APP_WIFI_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${APP_WIFI_SRC}))
APP_ATCMD_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${APP_ATCMD_SRC}))
LIB_CLI_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${LIB_CLI_SRC}))

ifneq (none, $(BLE_HOST))
LIB_NIMBLE_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${LIB_NIMBLE_SRC}))
endif

COM_MATTER_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.cpp,%.o,$(patsubst %.c,%.o,${COM_MATTER_SRC})))
##################################################################

#SDK_LIB_ALI_SRC_OBJS := $(patsubst %.S,%.o,$(patsubst %.c,%.o,${LIB_ALI_SDK_SRC}))
libaliyun.a:${ALI_YUN_SRC_OBJS}
	$(AR) rc libaliyun.a ${ALI_YUN_SRC_OBJS}
	mv libaliyun.a ${RTOS_TOP}/lib
	
libapp.a: ${APP_WIFI_SRC_OBJS}
	$(AR) rc libapp.a ${APP_WIFI_SRC_OBJS}
	mv libapp.a ${RTOS_TOP}/lib
	

libatcmd.a: ${APP_ATCMD_SRC_OBJS}
	$(AR) rc libatcmd.a ${APP_ATCMD_SRC_OBJS}
	mv libatcmd.a ${RTOS_TOP}/lib

libcli.a: ${LIB_CLI_SRC_OBJS}
	$(AR) rc libcli.a ${LIB_CLI_SRC_OBJS}
	mv libcli.a ${RTOS_TOP}/lib

libmbedtls.a: ${SDK_LIB_MBEDTLS_SRC_OBJS}
	$(AR) rc libmbedtls.a ${SDK_LIB_MBEDTLS_SRC_OBJS}
	mv libmbedtls.a ${RTOS_TOP}/lib
	
librtos.a: ${SDK_LIB_FREERTO_SRC_OBJS}
	$(AR) rc librtos.a ${SDK_LIB_FREERTO_SRC_OBJS}
	mv librtos.a ${RTOS_TOP}/lib
liblwip.a: ${SDK_LIB_LWIP_SRC_OBJS}
	$(AR) rc liblwip.a ${SDK_LIB_LWIP_SRC_OBJS}
	mv liblwip.a ${RTOS_TOP}/lib

ifeq (y,$(CONFIG_MQTT_AT_CMD_LIB))	
$(MQTT_TARGET):$(SDK_LIB_MQTT_SRC_OBJS)
	$(AR) rc $(MQTT_TARGET) $(SDK_LIB_MQTT_SRC_OBJS)
	mv $(MQTT_TARGET) ${RTOS_TOP}/lib
endif

ifeq (y,$(CONFIG_WEBSOCKET_LIB))	
$(WEBSOCKET_TARGET):$(SDK_LIB_WEBSOCKET_SRC_OBJS)
	$(AR) rc $(WEBSOCKET_TARGET) $(SDK_LIB_WEBSOCKET_SRC_OBJS)
	mv $(WEBSOCKET_TARGET) ${RTOS_TOP}/lib
endif

ifneq (none, $(BLE_HOST))
libnimble.a: ${LIB_NIMBLE_SRC_OBJS}
	$(AR) rc libnimble.a ${LIB_NIMBLE_SRC_OBJS}
	mv libnimble.a ${RTOS_TOP}/lib
endif

libcom_matter.a: ${COM_MATTER_SRC_OBJS}
	$(AR) rc libcom_matter.a ${COM_MATTER_SRC_OBJS}
	mv libcom_matter.a ${RTOS_TOP}/lib

##################################################################
	
SDK_LIBS := librtos.a liblwip.a libmbedtls.a libcli.a libatcmd.a libapp.a libaliyun.a $(MQTT_TARGET) $(WEBSOCKET_TARGET)

ifneq (none, $(BLE_HOST))
SDK_LIBS += libnimble.a
endif

ifeq ($(SUPPORT_MATTER),y)
SDK_LIBS += libcom_matter.a
endif

##################################################################
	
IOT_LIBS := libwifi.a \
		libwifi_hmac.a \
		libbsp.a \
		libcom.a \
		$(SDK_LIBS) \
		liblwipapps.a \
		libdev.a \
		libapi.a \
		libboot.a \
		libjoylink.a

ifeq ($(SUPPORT_MATTER),y)
IOT_LIBS += liblwip_timer_adaptor_ipv6.a libMatter.a libCHIP.a libCHIPShell.a libMatterDeviceInfoProviderExample.a
else
ifeq ($(SUPPORT_IPV6),y)
IOT_LIBS += liblwip_timer_adaptor_ipv6.a
else
IOT_LIBS += liblwip_timer_adaptor.a
endif
endif

ALL_IOT_LIBS := $(addprefix ./lib/,${IOT_LIBS})
ALL_SDK_LIBS := $(addprefix ./lib/,${SDK_LIBS})

${APP}.elf: $(CONFIG_H) ${KCONFIG_CONFIG} ${${APP}_OBJS} ${${APP}_AS_OBJS}  ${SDK_LIBS}
	@echo ">>>>>>>>>>>>>> sdk make start <<<<<<<<<<<<<<"
ifeq ($(SUPPORT_MATTER),y)
	cp $(LIB_MATTER_PATH)/lib/*.a ${RTOS_TOP}/lib
	cp $(LIB_MATTER_PATH)/lwip_adaptor/*.a ${RTOS_TOP}/lib
else
ifeq ($(SUPPORT_IPV6),y)
	cp $(LIB_MATTER_PATH)/lwip_adaptor/*.a ${RTOS_TOP}/lib
endif
endif
	chmod 777 -R ${RTOS_TOP}/lib
	@echo  ${ALL_IOT_LIBS}
	$(CC) -T$(LDSCRIPT) -Wl,-Map,link.map -Xlinker "-(" ${ALL_IOT_LIBS} -Xlinker "-)" ${LIB_NDS_AUDIO_A} $(LD_FLAGS) $(LFLAGS_EXT) -o $@
	$(OBJDUMP) -d -S ${APP}.elf > $(APP).S
	$(NM) $(NMFLAGS) ${APP}.elf > ${APP}.map
	$(SIZE) ${APP}.elf
	


	

clean:
	$(RM) ./bin/iot_iccm.bin
	$(RM) ./bin/flash.bin
	$(RM) $(ALL_SDK_LIBS)
	$(RM) $(OBJS) $(SDK_LIB_LWIP_SRC_OBJS) $(APP_ATCMD_SRC_OBJS) $(APP_WIFI_SRC_OBJS) $(ALI_YUN_SRC_OBJS)  $(SDK_LIB_MBEDTLS_SRC_OBJS)  $(SDK_LIB_MQTT_SRC_OBJS) $(SDK_LIB_WEBSOCKET_SRC_OBJS) $(LIB_CLI_SRC_OBJS)
	$(RM)	$(RTOS_COMM_PATH)/driver/uart/uart.o  $(RTOS_COMM_PATH)/driver/spi/*.o  $(RTOS_COMM_PATH)/driver/dma/dmad.o   $(RTOS_COMM_PATH)/driver/gpio/gpio.o
	$(RM) $(SDK_LIB_FREERTO_SRC_OBJS)
ifneq (none, $(BLE_HOST))
	$(RM) $(LIB_NIMBLE_SRC_OBJS)
endif
ifeq ($(SUPPORT_MATTER),y)
	$(RM) ${COM_MATTER_SRC_OBJS}
endif
	#echo $(RM) $(OBJS) $(SDK_LIB_LWIP_SRC_OBJS) $(APP_ATCMD_SRC_OBJS) $(APP_WIFI_SRC_OBJS) $(SDK_LIB_ALI_SRC_OBJS) $(SDK_LIB_FREERTO_SRC_OBJS)
	
	

distclean: clean
	$(RM) -rf build/
