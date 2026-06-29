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
* \brief Command line support
*/
/*
***************************************************************************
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

#ifndef CMD_LINE_H
#define CMD_LINE_H


#if (USE_CMD_LINE)

struct cmd_struct{

	const char *cmd;
	int (*fn)(const char *argv);
	struct cmd_struct *next;
};

/***********************************************************************/
/***                        Data Types and Constants                 ***/
/***********************************************************************/

typedef struct CLI_COMMAND_DEF_S
{
    const char *    Name;
    const char *    HelpLine;
    /* See CmdLine_ReadMemory(), CmdLine_ReadMemory() and CmdLine_Dump() for example.
    */
    void            (*Handler)(char *Args);
}CLI_COMMAND_DEF;

struct cli_cmd_struct{

	char *cmd;
	void (*fn)(char *args);
	struct cli_cmd_struct *next;
};

extern NORELOC void cli_add_cmd(struct cli_cmd_struct *cmd);
extern NORELOC void cli_add_cmds(struct cli_cmd_struct *cmds, int len);

/***********************************************************************/
/***                        Public Functions                         ***/
/***********************************************************************/

/**************************************************************************
**
** NAME        CmdLine_GetToken
** 
** PARAMETERS:    *pLine -    current line location to parse.
**
** RETURNS:        the token located. It never be NULL, but can be "\0" 
**              *pLine - next line location to parse.              
**
** DESCRIPTION    Locate the next token from a cli.
**
**************************************************************************/
NORELOC char * CmdLine_GetToken(char ** pLine);


/**************************************************************************
**
** NAME        CmdLine_GetHex
** 
** PARAMETERS:  *pLine - the current line location to parse.
**
** RETURNS:        TRUE if the next token is a hexdecimal integer.
**              *pDword - the integer returned. Unchanged if return FALSE.
**              *pLine - next line location to parse.              
**
** DESCRIPTION    Read a hexdecimal integer from a cli.
**
**************************************************************************/
NORELOC int CmdLine_GetHex(char ** pLine, uint32 *pDword);

/**************************************************************************
**
** NAME        CmdLine_GetInteger
** 
** PARAMETERS:  *pLine - the current line location to parse.
**
** RETURNS:        TRUE if the next token is an unsigned decimal integer.
**              *pDword - the integer returned. Unchanged if return FALSE.
**              *pLine - next line location to parse.              
**
** DESCRIPTION    Read an unsigned decimal integer from a cli.
**
**************************************************************************/
NORELOC int CmdLine_GetInteger(char ** pLine, uint32 *pDword);
NORELOC void CmdLine_ProcessingInput(void);

extern void cli_add_cmd(struct cli_cmd_struct *cmd);
extern void cli_add_cmds(struct cli_cmd_struct *cmds, int len);
extern void cli_remove_cmd(struct cli_cmd_struct *cmds);
extern void cli_main(void);

/**************************************************************************
**
** NAME        CmdLine_GetPlatformVar
** 
** PARAMETERS:  *buf - the memory to save platform.
                           len  - the size of memory
**
** RETURNS:        none
**            
** DESCRIPTION    Read platform information, save in arg memory.
**
**************************************************************************/

NORELOC void CmdLine_GetPlatformVar(char *buf, int len);


extern 	void CmdLine_DelayPowerSave();




NORELOC  void CmdLine_PollOnException(void);

#endif //USE_CMD_LINE

#if (USE_PHY_DEBUG)
NORELOC void CmdLine_PhyDbgCntUpdata(RX_INDICATE *pRxIndicate);
#endif //#if (USE_PHY_DEBUG)

#endif /* Sentry */

