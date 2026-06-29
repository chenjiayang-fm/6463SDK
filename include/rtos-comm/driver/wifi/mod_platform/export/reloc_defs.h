/* -*-H-*-
*******************************************************************************
* altobeam
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by altobeam
******************************************************************************/
/**
* \file
* \ingroup PLATFORM
*
* \brief Relocation constant definitions
*/
/*
***************************************************************************
* Copyright (c) 2007 altobeam Ltd
* Copyright altobeam, 2009 ?All rights reserved.
*
* This information, source code and any compilation or derivative thereof are
* the proprietary information of altobeam and/or its licensors and are
* confidential in nature. Under no circumstances is this software to be exposed
* to or placed under an Open Source License of any type without the expressed
* written permission of altobeam.
*
* Although care has been taken to ensure the accuracy of the information and the
* software, altobeam assumes no responsibility therefore.
*
* THE INFORMATION AND SOFTWARE ARE PROVIDED "AS IS" AND "AS AVAILABLE".
*
* altobeam MAKES NO REPRESENTATIONS OR WARRANTIES OF ANY KIND, EITHER EXPRESS
* OR IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OR MERCHANTABILITY, FITNESS
* FOR A PARTICULAR PURPOSE OR NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS,
*
****************************
* Updates
****************************************************************************/

#ifndef RELOC_DEFS_H
#define RELOC_DEFS_H

#include "cfg_cw1260_iot_fpga.h"

//#define INDIRECT_ROM_PATCH 0
//#define JUMPTABLE_ROM_PATCH 1

// name of all functions and variables must be made global for initialising reloc table when used

#define QUOTEME(x) #x

#define NO_USED_FUNC		__attribute__((unused))

#if (FLASH_CODE)
#define ITCM_PATCH			__attribute__ ((section (".itcm_patch")))
#define ROM_DTCM_ZI			__attribute__ ((section (".rom_dtcm_zi")))
#define ROM_DTCM			__attribute__ ((section (".rom_dtcm_data")))
#elif (ROM_CODE)
#define ITCM_PATCH
#define ROM_DTCM_ZI			__attribute__ ((section (".rom_dtcm_zi")))
#define ROM_DTCM			__attribute__ ((section (".rom_dtcm_data")))
#else //itcm
#define ITCM_PATCH
#define ROM_DTCM_ZI			DTCM_ZI
#define ROM_DTCM			DTCM
#endif//(FLASH_CODE)

#ifdef BUILD_ROM
#define PASRAM_RX
#define PASRAM
#define PASRAM_SHARE

#define PASRAM_ZI
#define PASRAM_DATA

#define FLASH_FUNC
#define FLASH_FUNC2
#define FLASH_CONFIG
#define INDIRECT_CALL_FUNC	__attribute__((indirect_call))
#define DISCARD_FUNC		__attribute__ ((section (".SM_REGION_ZI")))
#define PAD_CODE			(*((unsigned int *)0x800000) = 0)
#else
#define PASRAM_RX			__attribute__ ((section ("SM_REGION_PACKET_RX")))
#define PASRAM				__attribute__ ((section ("SM_REGION_PACKET")))
#define PASRAM_SHARE		__attribute__ ((section ("SM_REGION_SHARE")))  //NOTE:can not used this
#define PASRAM2				__attribute__ ((section ("SM2_REGION_ZI")))

#define PASRAM_ZI 			__attribute__ ((section ("SM_REGION_ZI")))		//NOTE:can not used this
#define PASRAM_DATA			__attribute__ ((section ("SM_REGION_DATA")))	//NOTE:can used this,can not put need iniital data

#define DISCARD_FUNC
#define FLASH_FUNC			__attribute__ ((section (".FLASH_CODE")))
#define FLASH_FUNC2			__attribute__ ((section (".FLASH_CODE2")))
#ifdef FLASH_USE_8MBYTE_SIZE
#define FLASH_NOCACHE_FUNC	__attribute__ ((section (".FLASH_NOCACHE_CODE")))
#else
#define FLASH_NOCACHE_FUNC
#endif
#define FLASH_CONFIG		__attribute__ ((section (".FLASH_CONFIG")))
#define FLASH_SDK_CONFIG	__attribute__ ((section (".FLASH_SDK_CONFIG")))
#define INDIRECT_CALL_FUNC
#define PAD_CODE
#endif

#ifdef CONFIG_ALI_OS
#define RECORD_RAM			__attribute__ ((section ("SM_REGION_ZI")))
#else
#define RECORD_RAM
#endif

//(.text_OS .text_irq  .itcm_text0  .text_hmac .text_tx .text_rx .text_ps .text_enc .text_smt .text_L1 )

#ifdef BUILD_ROM
#define NOCACHE_NOFLASH_FUNC
#define NO_FLASH_OS_FUNC
#define SEC_TEXT_L0_FUNC
#define SEC_TEXT_L1_FUNC
#define SEC_TEXT_L2_FUNC

#define NO_FLASH_HMAC_FUNC
#define NO_FLASH_TX_FUNC
#define NO_FLASH_RX_FUNC
#define NO_FLASH_PS_FUNC
#define NO_FLASH_ENC_FUNC
#define NO_FLASH_IRQ_FUNC

#define SEC_TEXT_LWIP_FUNC
#define SEC_TEXT_SPEC_SDIO_FUNC
#define SEC_TEXT_SPEC_IOT_FUNC
#define SEC_TEXT_SMARTCONFIG_FUNC
#define SEC_TEXT_SDIO_FUNC

#define NO_FLASH_RDATA
#define FLASH_RDATA

#define ITCM
#define ITCM_PRI1_FLASH_FUNC
#define ITCM_PRI2_FLASH_FUNC
#define ITCM_PRI3_FLASH_FUNC

#define AHBRAM_CODE
#define DTCM_START

// NORELOC DTCM is intended for the data to be placed in 32K NORELOC DTCM
// DTCM_2 is for the data that can be placed in the extra NORELOC DTCM
// ITCM_PRI3_FLASH_FUNC is for the code used every 100ms and takes big load, creating jitter

#define DTCM_CONST
#define DTCM
#define DTCM_ZI
#define DTCM2_CONST
#define DTCM2
#define DTCM2_ZI	
#define AHBRAM
#define DTCM_ALLOC	
#define VTRACEMEM
#define KEEP_FUNC

#define PSRAM_DATA
#define PSRAM_ALLOC

#else

#define NOCACHE_NOFLASH_FUNC			__attribute__ ((section (".EILM_REGION_CODE"))) 
#define NO_FLASH_OS_FUNC				__attribute__ ((section (".text_OS")))  __attribute__((used,no_execit))
#define SEC_TEXT_L0_FUNC				__attribute__ ((section (".text_L0")))
#define SEC_TEXT_L1_FUNC				__attribute__ ((section (".text_L1")))
#define SEC_TEXT_L2_FUNC				__attribute__ ((section (".text_L2")))

#define NO_FLASH_HMAC_FUNC				__attribute__ ((section (".text_hmac")))
#define NO_FLASH_TX_FUNC				__attribute__ ((section (".text_tx")))
#define NO_FLASH_RX_FUNC				__attribute__ ((section (".text_rx")))
#define NO_FLASH_PS_FUNC				__attribute__ ((section (".text_ps")))
#define NO_FLASH_ENC_FUNC				__attribute__ ((section (".text_enc")))
#define NO_FLASH_IRQ_FUNC				__attribute__ ((section (".text_irq")))  __attribute__((used,no_execit))

#define SEC_TEXT_LWIP_FUNC				__attribute__ ((section (".text_lwip")))
#define SEC_TEXT_SPEC_SDIO_FUNC			__attribute__ ((section (".text_spec_sdio")))
#define SEC_TEXT_SPEC_IOT_FUNC			__attribute__ ((section (".text_spec_iot")))
#define SEC_TEXT_SMARTCONFIG_FUNC		__attribute__ ((section (".text_smt")))
#define SEC_TEXT_SDIO_FUNC				__attribute__ ((section (".text_sdio")))

#define NO_FLASH_RDATA	
#define FLASH_RDATA						__attribute__ ((section (".flash_rodata")))

#define ITCM							__attribute__ ((section (".itcm_text0")))
#define ITCM_PRI1_FLASH_FUNC			__attribute__ ((section (".itcm_text1")))
#define ITCM_PRI2_FLASH_FUNC			__attribute__ ((section (".itcm_text2")))
#define ITCM_PRI3_FLASH_FUNC			__attribute__ ((section (".itcm_text3")))

#define ITCM_DATA						__attribute__ ((section (".ITCM_DATA")))

#define AHBRAM_CODE						FLASH_FUNC // __attribute__ ((section(".itcm_text")))
#define DTCM_START						NORELOC //__attribute__ ((section (".debugaddr")))

// NORELOC DTCM is intended for the data to be placed in 32K NORELOC DTCM
// DTCM_2 is for the data that can be placed in the extra NORELOC DTCM
// ITCM_PRI3_FLASH_FUNC is for the code used every 100ms and takes big load, creating jitter  

#define DTCM_CONST						NORELOC __attribute__ ((section (".dtcm_const")))
#define DTCM							NORELOC __attribute__ ((section (".dtcm_data")))
#define DTCM_ZI							NORELOC __attribute__ ((section (".dtcm_zi")))
#define DTCM2_CONST						NORELOC __attribute__ ((section (".dtcm_const")))
#define DTCM2							NORELOC __attribute__ ((section (".dtcm_data")))
#define DTCM2_ZI						PASRAM_ZI //NORELOC __attribute__ ((section (".dtcm_zi")))
#define AHBRAM							NORELOC __attribute__ ((section (".ahbram_data")))
#define DTCM_ALLOC						NORELOC __attribute__ ((section (".dtcm_alloc")))	
#define VTRACEMEM						NORELOC __attribute__ ((section ("AHB_SRAM_BEGIN")))
#define KEEP_FUNC						//__attribute__ ((section(".keep_text"))) 

#if PSRAM_SUPPORT
#define PSRAM_CODE						NORELOC __attribute__ ((section (".PSRAM_CODE")))
#define PSRAM_DATA						NORELOC __attribute__ ((section (".psram_data")))
#define PSRAM_ALLOC						NORELOC __attribute__ ((section (".psram_alloc")))
#else
#define PSRAM_CODE
#define PSRAM_DATA
#define PSRAM_ALLOC
#endif

#endif

#if INDIRECT_ROM_PATCH
#define ROM_PATCH_FUNC		__attribute__((indirect_call)) 
#else
#define ROM_PATCH_FUNC		//__attribute__((indirect_call))
#endif
#define RAM_PATCH
#define ROM
#define ROM_FUNC			//rom code add function 

#define V_HWREGLIST(_v)                _v
#define V_RDT_NRAGCGAIN_CONST(_v)      _v
#define V_RDT_NRPARTABLE_CONST(_v)     _v
#define V_RDF_NRSMTHCOEFBUF0_CONST(_v) _v
#define V_RDF_NRSMTHCOEFBUF1_CONST(_v) _v
#define V_RDF_NRSMTHCOEFBUF2_CONST(_v) _v

//#define USE_RELOC  1
#if JUMPTABLE_ROM_PATCH
#define USE_RELOC  1
#endif

#if USE_RELOC
#define PATCH __attribute__ ((section (".patch_text")))
#define FNROM(_f)  _f##_def 
#define FNNROM(_f)  _f##_def
#define FNNRAM(_f)  _f##_RAM
#define FNNTCM(_f)  _f##_TCM
#define VROM(_v)   _v##_def
#define VRAM(_v)   _v##_RAM
#define VTCM(_v)   _v##_TCM
#define VNROM(_v)   _v##_def
#define VNRAM(_v)   _v##_RAM
#define VNTCM(_v)   _v##_TCM
//#include "full/wsm_rltab_variables.h"
//#include "full/wsm_rltab_instinit.h"
#include "wsm_rltab_macros.h"
//#include "wsm_rltab_prototypes.h"
//#include "wsm_rltab_instinit.h"

#else // USE_RELOC
#define PATCH 
#define FNROM(_f)  _f
#define FNNROM(_f) _f
#define FNNRAM(_f) _f
#define FNNTCM(_f) _f
#define FNTCM(_f) _f
#define VROM(_v)  _v
#define VRAM(_v)  _v
#define VTCM(_v)  _v
#endif

#ifndef NORELOC
#define NORELOC
#endif //NORELOC

#ifndef UNUSED_ARG
#define UNUSED_ARG(x) (void)x
#endif /* LWIP_UNUSED_ARG */

#endif


