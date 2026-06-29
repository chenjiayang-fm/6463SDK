
//#include "os_api.h"
#include "hal.h"

PASRAM_SHARE  u8 sram_pool[1];
DTCM_ALLOC u8 heap_pool[1];

NORELOC FLASH_FUNC  char * CmdLine_SkipSpace(char * line)
{
    char ch;
	int loop =0;
	

    /* escape white space */
    ch = line[0];
    while(ch != 0)
    {
        /* CmdLine_GetLine() has already replaced '\n' '\r' with 0 */
        if ( (ch == ' ') || (ch == ',') || (ch == '\t') || (ch == '='))
        {
            line++;
            ch = line[0];
			//闂傚啫寮堕姹歍 cmd 閻℃帒锕﹂弲锟?	    	loop++;
			if(loop > 1600)
				break;
			
            continue;
        }
        break;
    }
    return line;
}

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
NORELOC FLASH_FUNC  char * CmdLine_GetToken(char ** pLine)
{
    char *    str;
    char *    line;
    char ch;
	int loop =0;
	
    line = *pLine;

    /* escape white space */
    ch = line[0];
    while(ch != 0)
    {
        /* CmdLine_GetLine() has already replaced '\n' '\r' with 0 */
        if ( (ch == ' ') || (ch == ',') || (ch == '\t'))
        {
            line++;
            ch = line[0];
			//闂傚啫寮堕姹歍 cmd 閻℃帒锕﹂弲锟?	    	loop++;
			if(loop > 1600)
				break;
			
            continue;
        }
        break;
    }

    str = line;
    while(ch != 0)
    {
        if ( (ch == ' ') || (ch == ',') || (ch == '\t'))
        {
            line[0] = 0;
            /* CmdLine_GetLine() has replaced '\n' '\r' with 0, so we can do line++ */
            line++;
            break;
        }
        line++;
        ch = line[0];
		//闂傚啫寮堕姹歍 cmd 閻℃帒锕﹂弲锟?    	loop++;
		if(loop > 1600)
			break;
    }

    *pLine = line;

    return str;
}
/*get string between " " */
char * CmdLine_GetToken_String(char ** ppLine)
{
	
	char *	  str;
	char *	  pLine;
	int index = 0;
	int first_flag =0;
	
	pLine = *ppLine;
	
	
	pLine = CmdLine_SkipSpace(pLine);
	if(pLine[0] == '"'){
		first_flag=1;
		index=1;
		str = &pLine[1];
		while(pLine[index] != 0)
		{
			if (pLine[index] == '"')
			{
				first_flag++;
				//if (first_flag == 1)
				//{
				//	str = &pLine[index + 1];
				//}else
				//{
					pLine[index] = 0;
					index++;
					break;
				//}
			}
			index++;
		}
	}
		
	if (first_flag == 2)
		pLine += index;
	else{
		str = CmdLine_GetToken(&pLine);
	}
	*ppLine=pLine;
	
	return str;
}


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
NORELOC FLASH_FUNC  int CmdLine_GetHex(char **pLine, uint32 *pDword)
{
    char *  str;
    char *  str0;
    int     got_hex;
    uint32  d = 0;

    str = CmdLine_GetToken(pLine);
    if (str[0] == 0)
    {
        return FALSE;
    }

    str0 = str;
    got_hex = FALSE;
    for (;;)
    {
        char    ch;

        ch = str[0];
        if (ch == 0)
        {
            break;
        }
        if (ch >= '0' && ch <= '9')
        {
            d = (d<<4) | (ch - '0');
        }
        else if (ch >= 'a' && ch <= 'f')
        {
            d = (d<<4) | (ch - 'a' + 10);
        }
        else if (ch >= 'A' && ch <= 'F')
        {
            d = (d<<4) | (ch - 'A' + 10);
        }
        else
        {
            got_hex = FALSE;
            break;
        }
        got_hex = TRUE;
        str++;
    }
    if (got_hex)
    {
        *pDword = d;
    }
    else
    {
        DBG_Printf("Invalid hexdecimal: %s\n", str0);
    }

    return got_hex;
}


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
NORELOC  FLASH_FUNC  int CmdLine_GetInteger(char **pLine, uint32 *pDword)
{
    char *  str;
    char *  str0;
    int     got_int;
    uint32  d = 0;

    str = CmdLine_GetToken(pLine);
    if (str[0] == 0)
    {
        return FALSE;
    }

    str0 = str;
    got_int = FALSE;
    for (;;)
    {
        char    ch;

        ch = str[0];
        if (ch == 0)
        {
            break;
        }
        if (ch >= '0' && ch <= '9')
        {
            d = d*10 + (ch - '0');
            got_int = TRUE;
            str++;
        }
        else
        {
            got_int = FALSE;
            break;
        }
    }
    if (got_int)
    {
        *pDword = d;
    }
    else
    {
        DBG_Printf("Invalid unsigned decimal: %s\n", str0);
    }

    return got_int;
}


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
** DESCRIPTION    Read an signed decimal integer from a cli.
**
**************************************************************************/
NORELOC  FLASH_FUNC  int CmdLine_GetSignInteger(char **pLine, int *pDword)
{
    char *  str;
    char *  str0;
    int     got_int;
	int negativeFlag = 0;
    int  d = 0;

    str = CmdLine_GetToken(pLine);
    if (str[0] == 0)
    {
        return FALSE;
    }

    str0 = str;
    got_int = FALSE;
    for (;;)
    {
        char    ch;

        ch = str[0];
        if (ch == 0)
        {
            break;
        }
		if((ch == '-') && (str0 == str))
		{
			negativeFlag = -1;
            str++;
		}else if (ch >= '0' && ch <= '9')
        {
            d = d*10 + (ch - '0');
            got_int = TRUE;
            str++;
        }
        else
        {
            got_int = FALSE;
            break;
        }
    }
    if (got_int)
    {
    	if (negativeFlag < 0)
        	*pDword = d * negativeFlag;
    	else
    		*pDword = d;	
    }
    else
    {
        DBG_Printf("Invalid unsigned decimal: %s\n", str0);
    }

    return got_int;
}




#define AT_CMD_SET_RETURN_STATUS 1
	


FLASH_FUNC void UART_Send_status(int ret)
{
	char *strTmp0  = "+OK\n";
	char *strTmp1  = "+ERR\n";	
	char *strTmp2  = "+UNSUPPORT\n";	
	Console_SetPolling(1);
	if(ret == 0)
	{
		DBG_Puts(strTmp0);
	}
	else if(ret == HAL_ERR_NOT_PRESENT)
	{
		DBG_Puts(strTmp2);
	}else
	{
		DBG_Puts(strTmp1);
	}
	Console_SetPolling(0);
}

NORELOC PUBLIC uint32 ITCM RTL_StringCompare(char *pStr1,char *pStr2)
{
    while(*pStr1)
    {
        if (*pStr1 != *pStr2)
            return FALSE;
        pStr1++;
        pStr2++;
    }
    return *pStr2 == 0;
}

hal_bh_t app_bh;
//void 	CORE_Start(void);

void  OS_TaskApp(void *param)
{		
	iot_printf("\n\n\n#######################################################\n");
	iot_printf("# 		                                     #\n");
	iot_printf("# 		  ALTOBEAM IOT  BLE                 #\n");
	iot_printf("# 		                                     #\n");
	iot_printf("#######################################################\n");

	/***********************init wifi end******************************/ 
	//wifi_save_ande_printk_Stack();	
	//wait wifi init
	//hal_sleep(10);
	//
	//atbm_uart0_init();

 	//
	//ATCmd_init();
	//
	{
		//CORE_Start();
		nimble_main();
		//user_app_init();
	}
	/*AT cmd loop function,this function will not return*/
	cli_main();
	

}
#define INIT_STACK_LEN (1024*2)
/****** main() function *******/  
/**************************************************************************************************
注意:APP_Init 中不能修改任何函数，
连打印也不能删除和添加，否则会出现未知错误
***************************************************************************************************/
void APP_Init(void)
{
	extern char STACK_NZI_BEGIN;/*define in ld script file*/
	u32 heap_pool_len =(u32)DTCM_LEN- ((u32)&heap_pool[0]-DTCM_ADDRESS);
	u32 sram_pool_len =SRAM_ADDRESS +  SRAM_LEN -64/*just for debug*/  - (u32)&sram_pool[0]; 
	//_pre_user_app_init();
	


	hal_init_os((char*)sram_pool,sram_pool_len,(char*)heap_pool,heap_pool_len);
	app_bh.th.fn 		= OS_TaskApp;
	app_bh.th.name 		= "main";
	app_bh.th.stack_size = CONFIG_MAIN_STACK_SIZE;
	app_bh.th.arg 		= &app_bh; 
	app_bh.th.prio 		= CONFIG_MAIN_TASK_PRIORITY;// CONFIG_MAIN_TASK_PRIORITY;  
	app_bh.th.task		= NULL;
	app_bh.th.ptos		= NULL;	

	if(hal_create_bh(&app_bh) != HAL_SUCCESS){
		iot_printf("app_bh fail\n");
		return;
    } 
	
	//os tick  	
	Tmr_TickInit();		/* Initialize tick ISR */

	hal_start_os();
	
}
