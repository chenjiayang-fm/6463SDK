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
* \brief Prototypes for IRQ Handler functions
*/
/*
***************************************************************************
* Copyright (c) 2001-2004 Synad Technologies LTD
* Copyright (c) 2004      STMicroelectroincs
* Copyright altobeam, 2009 All rights reserved.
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

#ifndef _IRQ_H
#define _IRQ_H

#include "dev_int.h"

/***********************************************************************/
/***                        Data Types and Constants                 ***/
/***********************************************************************/

/***********************************************************************/
/***                        Public Functions                         ***/
/***********************************************************************/


typedef void (*IRQ_HANDLER)(unsigned IrqPriority);
/* IRQ numbers are defined in dev_int.h */
void IRQ_RegisterHandler(unsigned IrqNum, IRQ_HANDLER IrqHandler);



#endif /* Sentry */

