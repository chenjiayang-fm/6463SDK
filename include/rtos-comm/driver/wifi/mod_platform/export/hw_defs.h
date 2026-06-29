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
* \brief Basic Hardware definition
*/
/*
***************************************************************************
* Copyright (c) 2007 altobeam. All rights reserved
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
* 16/04/2009 - WBF00003856 - http://cqweb.zav.st.com/cqweb/url/default.asp?db=WBF&id=WBF00003856
****************************************************************************/

#ifndef HW_DEFS_H
#define HW_DEFS_H





/* Number of PAS system clocks per us */
#define SYS_PAS_CLOCKS_PER_US           80



#define HW_WRITE_REG(_Reg,_Value)   (*((volatile uint32*)(_Reg)) = (uint32)(_Value))
#define HW_READ_REG(_Reg)           (*((volatile uint32*)(_Reg)))

extern uint32 HW_READ_REG_BIT(uint32 addr,int endbit, int startbit);
extern void HW_WRITE_REG_BIT(u32 addr,u8 endBit,u8 startBit,u32 data );
#if CFG_B2B_SIMU 
#if CIPHER_HIF_COMBINED
#define PRINT_ENC_DATA_FLAG BIT(0)
#define PRINT_ENC_CMP_DATA_FLAG BIT(1)
#define PRINT_KEY_FLAG BIT(2)
#define PRINT_DEC_CMP_DATA_FLAG BIT(3)
#define PRINT_HEADER_DEBUG_FLAG BIT(4)
#define TEST_DIFF_ADDR BIT(5)
#define CCMP_TSC_DEBUG BIT(6)
#define DUMP_KEY_FLAG BIT(7)


#define ATBM_ALLOW_DROP_PACKET_DEBUG BIT(8)
#define ATBM_USB_ERROR_TEST BIT(9)
#define ATBM_USB_COMBIN_TEST BIT(10)
#define ATBM_USB_PRIORITY_CHANNEL_TEST BIT(11)
#define ATBM_USB_PRIORITY_CHANNEL_GR512_TEST BIT(12)
#define ATBM_USB_RX_ONLY_TEST BIT(13)


#define ATBM_SDIO_DEBUG BIT(16)

#define ATBM_RX_CHECKSUM_TEST BIT(24)
#define ATBM_RX_CHECKSUM_ICMP_TEST BIT(25)

#define ATBM_TEST_FLAG (*((u32 *)(0x901fffc)))
#endif
#endif
#endif /* Sentry */




