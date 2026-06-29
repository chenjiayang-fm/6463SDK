/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/

#include "hal.h"
#include "cli.h"
#include "app_AT_cmd.h"
#include "cmd_line.h"
#include "command.h"


/***********************************************************************/
/***               Internally Visible Static Data                    ***/
/***********************************************************************/
typedef struct CMDLINE_LOCAL_S
{
    unsigned            InpCount;
	unsigned            getCount;
//#ifdef CONFIG_ANGEL
//	char                Line[1024];
//#else
    char                Line[240];
//#endif
    struct cli_cmd_struct *cmds;
}CMDLINE_LOCAL; 

NORELOC PRIVATE void cli_help(char *arg);
NORELOC PRIVATE FLASH_FUNC void CmdLine_ReadMemory(char *arg);
NORELOC PRIVATE FLASH_FUNC void CmdLine_WriteMemory(char *arg);
NORELOC static FLASH_FUNC void CmdLine_ReadMemoryBit(char *arg);
NORELOC static FLASH_FUNC void CmdLine_WriteMemoryBit(char *arg);

PRIVATE NORELOC DTCM  CMDLINE_LOCAL CmdLine = { 0 };

PRIVATE NORELOC DTCM  struct cli_cmd_struct GenericCommands[] =
{
	{.cmd ="help",	.fn = cli_help,		.next = (void*)0 },		
	{.cmd ="AT+rmem",	  /* "rmem [h_addr][d_size]",  */ .fn = CmdLine_ReadMemory ,		.next = (void*)0},
	{.cmd ="AT+wmem",	  /* "wmem [h_addr][h_data]",  */  .fn = CmdLine_WriteMemory,		.next = (void*)0},
	{.cmd ="AT+rmem_bit",	  /* "rmem [h_addr][endbit][startbit]",  */ .fn = CmdLine_ReadMemoryBit ,		.next = (void*)0},
	{.cmd ="AT+wmem_bit",	  /* "wmem [h_addr][endbit][startbit][h_data]",  */  .fn = CmdLine_WriteMemoryBit,		.next = (void*)0},
};


extern u32_t Uart_TSPT_Echo_flag;
extern uint32 ITCM RTL_StringCompare(char *pStr1,char *pStr2);
extern void DBG_PrintDwords(const uint32 * data, unsigned length);


FLASH_FUNC void cli_main(void)
{
    cli_add_cmds(&GenericCommands[0],
		sizeof(GenericCommands)/sizeof(GenericCommands[0]));
	while (1) {	
		OS_APPTASK_HOLD(HAL_SUSPEND);
		CmdLine_ProcessingInput();
     }

}

/**/
NO_FLASH_IRQ_FUNC void CmdLine_SetEvent()
{
    OS_APP_SCHED_IRQ();
}

/**************************************************************************
**
** NAME            CmdLine_GetLine
**
** PARAMETERS:    None
**
** RETURNS:        The line read. NULL - if a full line is not ready.
**
** DESCRIPTION    Read cli
**
**************************************************************************/
char last_r_n=0;
FLASH_FUNC char * CmdLine_GetLine(void)
{
    unsigned    Count;
	
    Count = CmdLine.InpCount;
    while(Count < sizeof(CmdLine.Line))
    {
        char Ch;
		if (!Command_ReadRxFifo(&Ch))
		{
			break;
		}
#ifndef CONFIG_8266_AT_CMD
		if ( (Ch == '\r') || (Ch == '\n') || (Ch == 0x1B) || (Count == (sizeof(CmdLine.Line)-1)) )
		{
			CmdLine.Line[Count] = 0;
			CmdLine.InpCount = 0;
			last_r_n = Ch;

			if(Uart_TSPT_Echo_flag == 1)
			{
				UART_TSPT_SendStr(">");
				UART_TSPT_SendStr(CmdLine.Line);
				UART_TSPT_SendStr("\n");
			}
			CmdLine.getCount = Count;
			return CmdLine.Line;
		}
#else
		if ( ('\n' == Ch) || (Count == (sizeof(CmdLine.Line)-1)) )
		{
			CmdLine.Line[Count] = 0;
			CmdLine.InpCount = 0;

			if (('\n' == Ch) && (Count > 0) && ('\r' == CmdLine.Line[Count - 1]))
			{
				CmdLine.Line[Count - 1] = 0;
			}

			if(Uart_TSPT_Echo_flag == 1)
			{
				if ((1 == Count) && (0 == CmdLine.Line[0]))
				{
					UART_TSPT_SendStr("\nERROR\n"); 		
				}else
				{
					UART_TSPT_SendData(NULL, 0, CmdLine.Line, strlen(CmdLine.Line), "\r\n", strlen("\r\n"));
				}
			}
			return CmdLine.Line;
		}
#endif
        CmdLine.Line[Count] = Ch;
        Count++;
    }
    CmdLine.InpCount = Count;
	//CMD_UART_INTR_En(1);

    return NULL;
}



//static struct cli_cmd_struct *cmds;

NORELOC PRIVATE void cli_help(char *arg)
{
	if (hal_uart_dbg_is_open())
	{
		struct cli_cmd_struct *cmd = CmdLine.cmds;

		UART_TSPT_SendStr( "\nSupported commands:\n");
		do {
			UART_TSPT_SendStr(cmd->cmd);
			UART_TSPT_SendStr("\n");
			cmd = cmd->next;

		} while (cmd);
	}
	return;
}

NORELOC FLASH_FUNC void cli_remove_cmd(struct cli_cmd_struct *cmds)
{
    struct cli_cmd_struct *p1 = CmdLine.cmds;
    struct cli_cmd_struct *p2 = p1;
    while(p1){
        if (RTL_StringCompare(cmds->cmd, p1->cmd)){

             
              if(p2 == p1)
                CmdLine.cmds = p1->next;
              else
                p2->next = p1->next;

               iot_printf("cmd remove %s\n",cmds->cmd);
              return ;
        }
        p2 = p1;
        p1 = p1->next;
        
    }
}


NORELOC FLASH_FUNC void cli_add_cmd(struct cli_cmd_struct *cmd)
{
	cmd->next = CmdLine.cmds;
	CmdLine.cmds = cmd;
}

NORELOC FLASH_FUNC void cli_add_cmds(struct cli_cmd_struct *cmds, int len)
{
	int i,n;
    struct cli_cmd_struct *p = CmdLine.cmds;

    n=0;
    while(p){
        if (RTL_StringCompare(cmds->cmd, p->cmd)){
              iot_printf("---- cmd exit----\n");
              return ;
        }
        p = p->next;
        n++;
    }

    iot_printf(" cli_add_cmds- %d\n",n);
	for (i = 0; i < len; i++)
		cli_add_cmd(cmds++);
}

NORELOC FLASH_FUNC int cli_process_cmd(char * Line)
{  
	struct cli_cmd_struct *p = CmdLine.cmds;
    char *      Token;
    //iot_printf("cli_process_cmd \n");
    Token = CmdLine_GetToken(&Line);

    if (Token[0] == 0)
    {
#ifndef CONFIG_8266_AT_CMD
		if(CmdLine.getCount > 0){
			UART_TSPT_SendStr( "+ERR\n");
		}
#endif
        return -1;
    }

	while (p) {

		if (RTL_StringCompare(Token, p->cmd)){
			Line = CmdLine_SkipSpace(Line);
			p->fn(Line);
			Command_SetIndication();
			return 1;
		}

		p = p->next;
	}
#ifdef CONFIG_8266_AT_CMD
	UART_TSPT_SendStr( "\nERROR\n");
#else
	UART_TSPT_SendStr( "+ERR\n");
	DBG_Printf( "Unknown cmd: %s\n", Token);
#endif
	Command_SetIndication();
	return 0;
}



/**************************************************************************
**
** NAME     CmdLine_ProcessingInput
**
** PARAMETERS:
**
** RETURNS:
**
** DESCRIPTION  Processing input and execute commands in non-IRQ context.
**
**************************************************************************/
NORELOC FLASH_FUNC void CmdLine_ProcessingInput(void)
{
	//not powersave 20s,when AT cmd 
	CmdLine_DelayPowerSave();

    /* Don't know how much we are going to print. So set polling.
          We are in non-IRQ context. It is OK to poll - other event handlers
          are suspended anyway.
       */
    Command_SetPolling(TRUE);

    for (;;)
    {
        char * Line;
		//char *pdata;
		//DBG_Printf("%s uart_net.get_tx_data_falg:%d \n",__func__, uart_net.get_tx_data_falg);

		 Line = CmdLine_GetLine();
      	 if(Line == NULL)
       	 {            
            break;
         }
         cli_process_cmd(Line);			

    }    
	
    Command_SetPolling(FALSE);
}


/**************************************************************************
**
** NAME            CmdLine_ReadMemory
**
** PARAMETERS:    None
**
** RETURNS:
**
** DESCRIPTION    Process "mem" command
**
**************************************************************************/
NORELOC PRIVATE FLASH_FUNC void CmdLine_ReadMemory(char *arg)
{
	u32 ReadMemAddr;
	u32 ReadMemSize;
    CmdLine_GetHex(&arg, &ReadMemAddr);
    CmdLine_GetInteger(&arg, &ReadMemSize);
    if (ReadMemSize == 0)
    {
        ReadMemSize = 256;
    }
	if(ReadMemSize > 1024){
		ReadMemSize = 1024;
	}
    ReadMemAddr &= (~0x03);
    DBG_Printf("Memory at %08X:\n", ReadMemAddr);
    DBG_PrintDwords((uint32 *)ReadMemAddr, ReadMemSize);
	UART_Send_status(0);
}


/**************************************************************************
**
** NAME            CmdLine_WriteMemory
**
** PARAMETERS:    None
**
** RETURNS:
**
** DESCRIPTION    Process "fill" command
**
**************************************************************************/
NORELOC PRIVATE FLASH_FUNC void CmdLine_WriteMemory(char *arg)
{
    uint32  Addr;

    if (CmdLine_GetHex(&arg, &Addr))
    {
        uint32  Data;

        Addr &= (~0x03);
        if (CmdLine_GetHex(&arg, &Data))
        {
            *(uint32 *)Addr = Data;
            DBG_Printf("  [%08x] <= %08x\n", Addr, Data);
			UART_Send_status(0);
            return;
        }
    }
	UART_Send_status(0);
}

/**************************************************************************
**
** NAME            CmdLine_ReadMemoryBit
**
** PARAMETERS:    None
**
** RETURNS:
**
** DESCRIPTION    Process "mem" command
**
**************************************************************************/
NORELOC static FLASH_FUNC void CmdLine_ReadMemoryBit(char *arg)
{
	u32 ReadMemAddr;
	u32 ReadEndBit;
	u32 ReadStartBit;
    CmdLine_GetHex(&arg, &ReadMemAddr);
    CmdLine_GetInteger(&arg, &ReadEndBit);
    CmdLine_GetInteger(&arg, &ReadStartBit);

    ReadMemAddr &= (~0x03);
    DBG_Printf("Memory at %08X[%u:%u]: %08x\n", ReadMemAddr, ReadEndBit, ReadStartBit, HW_READ_REG_BIT(ReadMemAddr, ReadEndBit, ReadStartBit));
	UART_Send_status(0);
}


/**************************************************************************
**
** NAME            CmdLine_WriteMemoryBit
**
** PARAMETERS:    None
**
** RETURNS:
**
** DESCRIPTION    Process "fill" command
**
**************************************************************************/
NORELOC static FLASH_FUNC void CmdLine_WriteMemoryBit(char *arg)
{
    uint32  Addr;
    u32 WriteEndBit;
    u32 WriteStartBit;

    if (CmdLine_GetHex(&arg, &Addr))
    {
        uint32  Data;

        Addr &= (~0x03);
        CmdLine_GetInteger(&arg, &WriteEndBit);
        CmdLine_GetInteger(&arg, &WriteStartBit);
        if (CmdLine_GetHex(&arg, &Data))
        {
            HW_WRITE_REG_BIT(Addr, WriteEndBit, WriteStartBit, Data);
            DBG_Printf("  [%08x][%u:%u] <= %08x\n", Addr, WriteEndBit, WriteStartBit, Data);
			if (HW_READ_REG_BIT(Addr, WriteEndBit, WriteStartBit) != Data)
			{
				DBG_Printf("Write check failed, write value = %08x.\n", HW_READ_REG_BIT(Addr, WriteEndBit, WriteStartBit));
				UART_Send_status(-1);
			}
			else
			{
				UART_Send_status(0);
			}
            return;
        }
    }
	UART_Send_status(0);
}

