/*
 * Copyright (c) 2001-2003 Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 */

/* This httpd supports for a
 * rudimentary server-side-include facility which will replace tags of the form
 * <!--#tag--> in any file whose extension is .shtml, .shtm or .ssi with
 * strings provided by an include handler whose pointer is provided to the
 * module via function httpd_set_ssi_handler().
 * Additionally, a simple common
 * gateway interface (CGI) handling mechanism has been added to allow clients
 * to hook functions to particular request URIs.
 *
 * To enable SSI support, define label LWIP_HTTPD_SSI in lwipopts.h.
 * To enable CGI support, define label LWIP_HTTPD_CGI in lwipopts.h.
 *
 * By default, the server assumes that HTTP headers are already present in
 * each file stored in the file system.  By defining LWIP_HTTPD_DYNAMIC_HEADERS in
 * lwipopts.h, this behavior can be changed such that the server inserts the
 * headers automatically based on the extension of the file being served.  If
 * this mode is used, be careful to ensure that the file system image used
 * does not already contain the header information.
 *
 * File system images without headers can be created using the makefsfile
 * tool with the -h command line option.
 *
 *
 * Notes about valid SSI tags
 * --------------------------
 *
 * The following assumptions are made about tags used in SSI markers:
 *
 * 1. No tag may contain '-' or whitespace characters within the tag name.
 * 2. Whitespace is allowed between the tag leadin "<!--#" and the start of
 *    the tag name and between the tag name and the leadout string "-->".
 * 3. The maximum tag name length is LWIP_HTTPD_MAX_TAG_NAME_LEN, currently 8 characters.
 *
 * Notes on CGI usage
 * ------------------
 *
 * The simple CGI support offered here works with GET method requests only
 * and can handle up to 16 parameters encoded into the URI. The handler
 * function may not write directly to the HTTP output but must return a
 * filename that the HTTP server will send to the browser as a response to
 * the incoming CGI request.
 *
 * @todo:
 * - don't use mem_malloc() (for SSI/dynamic headers)
 * - split too long functions into multiple smaller functions?
 * - support more file types?
 */
 
 /**************************************************************************************************************
  * altobeam iot httpd app file 
  *
  * Copyright (c) 2018, altobeam.inc   All rights reserved.
  * Permission is hereby granted for use on Altobeam IOT 6421 only,
  * in which case ,it is free to  modify it
  *
 *****************************************************************************************************************/

#include "hal.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "httpd_socket.h"
#include "httpd_structs_socket.h"
#include "httpd_fs.h"
#include "atbmconn.h"
#include "os_api.h"
//#include "lwip/tcp.h"
//#include "lwip/debug.h"
//#include "lwip/stats.h"
#include "../super_simple_fs/ssfs.h"


/** The server port for HTTPD to use */
#ifndef HTTPD_SERVER_PORT
#define HTTPD_SERVER_PORT                   80
#endif

/** Maximum retries before the connection is aborted/closed.
 * - number of times pcb->poll is called -> default is 4*500ms = 2s;
 * - reset when pcb->sent is called
 */
#ifndef HTTPD_MAX_RETRIES
#define HTTPD_MAX_RETRIES                   4
#endif


/** Set this to 1 on platforms where strnstr is not available */
#ifndef LWIP_HTTPD_STRNSTR_PRIVATE
#define LWIP_HTTPD_STRNSTR_PRIVATE          1
#endif



/** Set this to 0 to drop support for HTTP/0.9 clients (to save some bytes) */
#ifndef LWIP_HTTPD_SUPPORT_V09
#define LWIP_HTTPD_SUPPORT_V09              0
#endif


/** Maximum length of the filename to send as response to a POST request,
 * filled in by the application when a POST is finished.
 */
#ifndef LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN
#define LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN 63
#endif

/** Set this to 0 to not send the SSI tag (default is on, so the tag will
 * be sent in the HTML page */
#ifndef LWIP_HTTPD_SSI_INCLUDE_TAG
#define LWIP_HTTPD_SSI_INCLUDE_TAG           0
#endif

/** Set this to 1 to call tcp_abort when tcp_close fails with memory error.
 * This can be used to prevent consuming all memory in situations where the
 * HTTP server has low priority compared to other communication. */
#ifndef LWIP_HTTPD_ABORT_ON_CLOSE_MEM_ERROR
#define LWIP_HTTPD_ABORT_ON_CLOSE_MEM_ERROR  0
#endif

#define MAX_TX_BUFFER_LEN 1024
/*á?μ?μ?httpd μ?óDD§clientμ?×?′óêy??, 3?1y??êy??, oldest client ??±?é?3y*/
#define MAX_HS_CLIENT_ACTIVE 2



/** Minimum length for a valid HTTP/0.9 request: "GET /\r\n" -> 7 bytes */
#define MIN_REQ_LEN   7

#define CRLF "\r\n"

#define HTTPD_PRINTF(...)  //iot_printf
#define MIN(a,b) ( ((a)>(b)) ? (b):(a) )


typedef struct
{
  const char *name;
  u8_t shtml;
} default_filename;

static const default_filename g_psDefaultFilenames[] = {
  {"/index.shtml", TRUE },
  {"/index.ssi", TRUE },
  {"/index.shtm", TRUE },
  {"/index.html", FALSE },
  {"/index.htm", FALSE }
};

#define NUM_DEFAULT_FILENAMES (sizeof(g_psDefaultFilenames) /   \
                               sizeof(default_filename))



/** A list of strings used in HTTP headers */
static const char * const g_psHTTPHeaderStrings[] =
{
 "Content-type: text/html\r\n",
 "Content-type: text/html\r\nExpires: Fri, 10 Apr 2008 14:00:00 GMT\r\nPragma: no-cache\r\n",
 "Content-type: image/gif\r\n",
 "Content-type: image/png\r\n",
 "Content-type: image/jpeg\r\n",
 "Content-type: image/bmp\r\n",
 "Content-type: image/x-icon\r\n",
 "Content-type: application/octet-stream\r\n",
 "Content-type: application/x-javascript\r\n",
 "Content-type: application/x-javascript\r\n",
 "Content-type: text/css\r\n",
 "Content-type: application/x-shockwave-flash\r\n",
 "Content-type: text/xml\r\n",
 "Content-type: text/plain\r\n",
 "HTTP/1.0 200 OK\r\n",
 "HTTP/1.0 404 File not found\r\n",
 "HTTP/1.0 400 Bad Request\r\n",
 "HTTP/1.0 501 Not Implemented\r\n",
 "HTTP/1.1 200 OK\r\n",
 "HTTP/1.1 404 File not found\r\n",
 "HTTP/1.1 400 Bad Request\r\n",
 "HTTP/1.1 501 Not Implemented\r\n",
 "Content-Length: ",
 "Connection: Close\r\n",
 "Server: "HTTPD_SERVER_AGENT"\r\n",
 "\r\n<html><body><h2>404: The requested file cannot be found.</h2></body></html>\r\n",
 "Content-Encoding: gzip\r\n",
 "Connection: Close\r\nRefresh: 5\r\n",
};
/** A list of extension-to-HTTP header strings */
static const  tHTTPHeader g_psHTTPHeaders[] =
{
 { "html", HTTP_HDR_HTML},
 { "htm",  HTTP_HDR_HTML},
 { "shtml",HTTP_HDR_SSI},
 { "shtm", HTTP_HDR_SSI},
 { "ssi",  HTTP_HDR_SSI},
 { "gif",  HTTP_HDR_GIF},
 { "png",  HTTP_HDR_PNG},
 { "jpg",  HTTP_HDR_JPG},
 { "bmp",  HTTP_HDR_BMP},
 { "ico",  HTTP_HDR_ICO},
 { "class",HTTP_HDR_APP},
 { "cls",  HTTP_HDR_APP},
 { "js",   HTTP_HDR_JS},
 { "ram",  HTTP_HDR_RA},
 { "css",  HTTP_HDR_CSS},
 { "swf",  HTTP_HDR_SWF},
 { "xml",  HTTP_HDR_XML}
};

#define NUM_HTTP_HEADERS (sizeof(g_psHTTPHeaders) / sizeof(tHTTPHeader))




FLASH_RDATA const char err_404_page[] = "HTTP/1.1 404 Object Not Found\r\n\
Connection: close\r\n\
Content-Length: 75\r\n\
Content-Type: text/html\r\n\
\r\n\
<html><head><title>Error</title></head><body>Object Not Found</body></html>\r\n";


#if LWIP_HTTPD_DYNAMIC_HEADERS
/* The number of individual strings that comprise the headers sent before each
 * requested file.
 */
#define NUM_FILE_HDR_STRINGS 3
#endif /* LWIP_HTTPD_DYNAMIC_HEADERS */
#if LWIP_HTTPD_SSI

#define HTTPD_LAST_TAG_PART 0xFFFF

static const char * const g_pcSSIExtensions[] = {
  ".shtml", ".shtm", ".ssi", ".xml"
};

#define NUM_SHTML_EXTENSIONS (sizeof(g_pcSSIExtensions) / sizeof(const char *))

enum tag_check_state {
  TAG_NONE,       /* Not processing an SSI tag */
  TAG_LEADIN,     /* Tag lead in "<!--#" being processed */
  TAG_FOUND,      /* Tag name being read, looking for lead-out start */
  TAG_LEADOUT,    /* Tag lead out "-->" being processed */
  TAG_SENDING     /* Sending tag replacement string */
};
#endif /* LWIP_HTTPD_SSI */


struct http_state {
  
  struct httpd_file *handle; 

#if LWIP_HTTPD_SSI || LWIP_HTTPD_DYNAMIC_HEADERS
  char *buf;        /* File read buffer. */
  int buf_len;      /* Size of file read buffer, buf. */
#endif /* LWIP_HTTPD_SSI || LWIP_HTTPD_DYNAMIC_HEADERS */
  u32_t send_left;       /* Number of unsent bytes in buf. */
  u8_t retries;
#if LWIP_HTTPD_SSI
  const char *parsed;     /* Pointer to the first unparsed byte in buf. */
#if !LWIP_HTTPD_SSI_INCLUDE_TAG
  char *tag_started;/* Poitner to the first opening '<' of the tag. */
#endif /* !LWIP_HTTPD_SSI_INCLUDE_TAG */
  const char *tag_end;    /* Pointer to char after the closing '>' of the tag. */
  u32_t parse_left; /* Number of unparsed bytes in buf. */
  u16_t tag_index;   /* Counter used by tag parsing state machine */
  u16_t tag_insert_len; /* Length of insert in string tag_insert */
  u8_t tag_check;   /* true if we are processing a .shtml file else false */
  u8_t tag_name_len; /* Length of the tag name in string tag_name */
  char tag_name[LWIP_HTTPD_MAX_TAG_NAME_LEN + 1]; /* Last tag name extracted */
  char tag_insert[LWIP_HTTPD_MAX_TAG_INSERT_LEN + 1]; /* Insert string for tag_name */
  enum tag_check_state tag_state; /* State of the tag processor */
#endif /* LWIP_HTTPD_SSI */
#if LWIP_HTTPD_CGI
  char *params[LWIP_HTTPD_MAX_CGI_PARAMETERS]; /* Params extracted from the request URI */
  char *param_vals[LWIP_HTTPD_MAX_CGI_PARAMETERS]; /* Values for each extracted param */
#endif /* LWIP_HTTPD_CGI */
#if LWIP_HTTPD_DYNAMIC_HEADERS
  const char *hdrs[NUM_FILE_HDR_STRINGS]; /* HTTP headers to be sent. */
#endif /* LWIP_HTTPD_DYNAMIC_HEADERS */
#if LWIP_HTTPD_SUPPORT_POST
  u32_t post_content_len_left;
#endif /* LWIP_HTTPD_SUPPORT_POST*/
  char txbuf[MAX_TX_BUFFER_LEN];//used to save txhttp head, rx post data
  int txbuf_len;
  int pfnCGIHandler_id;
  int socketid;
  struct atbmconn * atbmconnect;
  u16 http_post_payload_len;
  u32 time;
};

static int http_find_file(struct http_state *hs, const char *uri, int is_09);
static int http_init_file(struct http_state *hs, struct httpd_file *file, int is_09, const char *uri);

static int httpd_post_begin(void *connection, const char *uri, const char *http_request,
                       u16_t http_request_len, int content_len, char *response_uri,
                       u16_t response_uri_len);

static int httpd_post_receive_data(void *connection,u8 *pdata, unsigned short tot_len);
static void httpd_post_finished(void *connection, char *response_uri, u16_t response_uri_len);
static int http_extract_uri_parameters(struct http_state *hs, char *params,int len);


static char http_post_response_filename[LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN];

#if LWIP_HTTPD_SSI
/* SSI insert handler function pointer. */
static int g_iNumTags = 0;
static const tSSI *g_SSI_Table = NULL;

#define LEN_TAG_LEAD_IN 5
static const char * const g_pcTagLeadIn = "<!--#";

#define LEN_TAG_LEAD_OUT 3
static const char * const g_pcTagLeadOut = "-->";
#endif /* LWIP_HTTPD_SSI */

#if LWIP_HTTPD_CGI
/* CGI handler information */
static const tCGI *g_pCGIs;
static int g_iNumCGIs;
#endif /* LWIP_HTTPD_CGI */

DTCM_ZI static struct http_state  * hs_table[MAX_HS_CLIENT_ACTIVE];

/** Allocate a struct http_state. */
FLASH_FUNC static struct http_state*
http_state_alloc(void)
{
  struct http_state *ret;
  ret = (struct http_state *)hal_malloc(sizeof(struct http_state));

  if (ret != NULL) {
    /* Initialize the structure. */
    memset(ret, 0, sizeof(struct http_state));
  }
  return ret;
}

/** Free a struct http_state.
 * Also frees the file data if dynamic.
 */
FLASH_FUNC static void
http_state_free(struct http_state *hs)
{
  if (hs != NULL) {
    if(hs->handle) {
      httpd_file_close(hs->handle);
      hs->handle = NULL;
    }
#if  LWIP_HTTPD_DYNAMIC_HEADERS
    if (hs->buf != NULL) {
      hal_free(hs->buf);
      hs->buf = NULL;
    }
#endif /* LWIP_HTTPD_SSI || LWIP_HTTPD_DYNAMIC_HEADERS */

    hal_free(hs);
  }
}


/** Called when a POST request has been received. The application can decide
 * whether to accept it or not.
 *
 * @param connection Unique connection identifier, valid until httpd_post_end
 *        is called.
 * @param uri The HTTP header URI receiving the POST request.
 * @param http_request The raw HTTP request (the first packet, normally).
 * @param http_request_len Size of 'http_request'.
 * @param content_len Content-Length from HTTP header.
 * @param response_uri Filename of response file, to be filled when denying the
 *        request
 * @param response_uri_len Size of the 'response_uri' buffer.
 * @param post_auto_wnd Set this to 0 to let the callback code handle window
 *        updates by calling 'httpd_post_data_recved' (to throttle rx speed)
 *        default is 1 (httpd handles window updates automatically)
 * @return ERR_OK: Accept the POST request, data may be passed in
 *         another int: Deny the POST request, send back 'bad request'.
 */

FLASH_FUNC static int httpd_post_begin(void *connection, const char *uri, const char *http_request,
                       u16_t http_request_len, int content_len, char *response_uri,
                       u16_t response_uri_len)
{
#if LWIP_HTTPD_CGI
  int i = 0;
#endif
struct http_state *hs = (struct http_state *)connection;
 
 
 if(!uri || (uri[0] == '\0')) {
    return ERR_ARG;
 }
 
 hs->pfnCGIHandler_id = -1;  
#if LWIP_HTTPD_CGI 
  if (g_iNumCGIs && g_pCGIs) {
    for (i = 0; i < g_iNumCGIs; i++) {
      if (strcmp(uri, g_pCGIs[i].pcCGIName) == 0) {
         
         hs->pfnCGIHandler_id = i; 
         break;
       }
    }
  }  
  if(i == g_iNumCGIs) {
    return ERR_ARG; // ?′?òμ?CGI handler 
  }
#endif
 
  return ERR_OK;
}
 
#define LWIP_HTTPD_POST_MAX_PAYLOAD_LEN     MAX_TX_BUFFER_LEN
/** Called for each pbuf of data that has been received for a POST.
 * ATTENTION: The application is responsible for freeing the pbufs passed in!
 *
 * @param connection Unique connection identifier.
 * @param p Received data.
 * @return ERR_OK: Data accepted.
 *         another int: Data denied, http_post_get_response_uri will be called.
 */
FLASH_FUNC static int httpd_post_receive_data(void *connection,u8 *pdata, unsigned short tot_len)
{
    struct http_state *hs = (struct http_state *)connection;
    int count=0;

	u8 *response_file=NULL;
	int response_file_len;
	
	if(hs->buf == NULL){
		hs->buf = (char*)hal_malloc(1500);
		if(hs->buf==NULL){
			return ERR_OK;
		}
	}
	HTTPD_PRINTF("httpd_post_receive_data id=%d len_left %d tot_len %d\n",hs->pfnCGIHandler_id,hs->post_content_len_left,tot_len);
	if(hs->pfnCGIHandler_id <0){
         hs->http_post_payload_len = 0;
		 return ERR_OK;
	}
	/* adjust remaining Content-Length */ 
	if (hs->post_content_len_left < tot_len) {
		hs->post_content_len_left = 0;
	} else {
		hs->post_content_len_left -= tot_len;
	}
	
	HTTPD_PRINTF("hs->post_content_len_left %d\n",hs->post_content_len_left);
	//CALLBACK POST
	if(g_pCGIs[hs->pfnCGIHandler_id].pfnPostCallBack){
		HTTPD_PRINTF("pfnPostCallBack\n");
	    response_file = (u8 *)g_pCGIs[hs->pfnCGIHandler_id].pfnPostCallBack(hs->http_post_payload_len,pdata,tot_len,hs->post_content_len_left);
		hs->http_post_payload_len += tot_len;
	}
	else  {
		HTTPD_PRINTF("else find pfnCGIHandler\n");
		if((hs->http_post_payload_len==0)&&(hs->post_content_len_left==0)){
			HTTPD_PRINTF("http_extract_uri_parameters\n");
	        count = http_extract_uri_parameters(hs, (char *)pdata,tot_len);
		}
		else {
			/* adjust remaining Content-Length */ 
			if (hs->http_post_payload_len+tot_len < LWIP_HTTPD_POST_MAX_PAYLOAD_LEN) {
				HTTPD_PRINTF("httpd_post copy rx hs->txbuf \n");
				MEMCPY(hs->txbuf+hs->http_post_payload_len,pdata, tot_len);
				hs->http_post_payload_len += tot_len;
				if(hs->post_content_len_left==0) {
					count = http_extract_uri_parameters(hs, hs->txbuf,hs->http_post_payload_len); 
				}
			} else {				
				hs->http_post_payload_len = 0;
				hs->pfnCGIHandler_id = -1;
				HTTPD_PRINTF("http_post_payload_len too long!! (%d + %d)\n",hs->http_post_payload_len+tot_len);
			}
		}
		//CALLBACK CGI
		if(hs->post_content_len_left == 0) {  
			HTTPD_PRINTF("call pfnCGIHandler\n");
			if(hs->pfnCGIHandler_id != -1)
	        response_file = (u8 *)g_pCGIs[hs->pfnCGIHandler_id].pfnCGIHandler(hs->pfnCGIHandler_id, count, hs->params,
	                                             hs->param_vals); 
	    }
	}
	//POST response URL
	if(hs->post_content_len_left == 0 && response_file){  
		response_file_len = strlen((char *)response_file);
		response_file_len=MIN(response_file_len,LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN-1);
		memcpy(http_post_response_filename,response_file,response_file_len);
		http_post_response_filename[response_file_len]=0;
		hs->http_post_payload_len = 0;
	}
    return ERR_OK;
}



/** Called when all data is received or when the connection is closed.
 * The application must return the filename/URI of a file to send in response
 * to this POST request. If the response_uri buffer is untouched, a 404
 * response is returned.
 *
 * @param connection Unique connection identifier.
 * @param response_uri Filename of response file, to be filled when denying the request
 * @param response_uri_len Size of the 'response_uri' buffer.
 */

FLASH_FUNC static void httpd_post_finished(void *connection, char *response_uri, u16_t response_uri_len)
{
}




/**
 * The connection shall be actively closed.
 * Reset the sent- and recv-callbacks.
 *
 * @param pcb the tcp pcb to reset callbacks
 * @param hs connection state to free
 */
FLASH_FUNC static int
http_close_conn(struct http_state *hs)
{
	int i;

	HTTPD_PRINTF("http Closing connection %p socketid %d\n", (void*)hs,hs->socketid);

	if (hs == NULL)	{
		return 0;
	}
	for(i=0;i<MAX_HS_CLIENT_ACTIVE;i++){
	  if(hs_table[i]==hs){
		  hs_table[i]=NULL;
		  break;
	  }
	}  

	if(hs->socketid == -1){
	HTTPD_PRINTF("http Closing err connection socketid %d\n", hs->socketid);
		return 0;
	}
	hs->socketid = -1;
#if LWIP_HTTPD_SUPPORT_POST
	if (hs != NULL) {
		if ((hs->post_content_len_left != 0)) {
		  /* make sure the post code knows that the connection is closed */
		  http_post_response_filename[0] = 0;
		  httpd_post_finished(hs, http_post_response_filename, LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN);
		}
	}
#endif /* LWIP_HTTPD_SUPPORT_POST*/

	if(hs != NULL) {	
		http_state_free(hs);
	}
	return 0;
}

#if LWIP_HTTPD_CGI
/**
 * Extract URI parameters from the parameter-part of an URI in the form
 * "test.cgi?x=y" @todo: better explanation!
 * Pointers to the parameters are stored in hs->param_vals.
 *
 * @param hs http connection state
 * @param params pointer to the NULL-terminated parameter string from the URI
 * @return number of parameters extracted
 */
FLASH_FUNC static int http_extract_uri_parameters(struct http_state *hs, char *params,int len)
{
  char *pair;
  char *equals;
  int loop;

  /* If we have no parameters at all, return immediately. */
  if(!params || (params[0] == '\0')) {
      return(0);
  }

  /* Get a pointer to our first parameter */
  pair = params;

  /* Parse up to LWIP_HTTPD_MAX_CGI_PARAMETERS from the passed string and ignore the
   * remainder (if any) */
  for(loop = 0; (loop < LWIP_HTTPD_MAX_CGI_PARAMETERS) && pair; loop++) {

    /* Save the name of the parameter */
    hs->params[loop] = pair;

    /* Remember the start of this name=value pair */
    equals = pair;

    /* Find the start of the next name=value pair and replace the delimiter
     * with a 0 to terminate the previous pair string. */
    pair = strchr(pair, '&');
    if(pair) {
      *pair = '\0';
      pair++;
    } else {
       /* We didn't find a new parameter so find the end of the URI and
        * replace the space with a '\0' */
        pair = strchr(equals, ' ');
        if(pair) {
            *pair = '\0';
        }

        /* Revert to NULL so that we exit the loop as expected. */
        pair = NULL;
    }

    /* Now find the '=' in the previous pair, replace it with '\0' and save
     * the parameter value string. */
    equals = strchr(equals, '=');
    if(equals) {
      *equals = '\0';
      hs->param_vals[loop] = equals + 1;
    } else {
      hs->param_vals[loop] = NULL;
    }
  }

  return loop;
}
#endif /* LWIP_HTTPD_CGI */

#if LWIP_HTTPD_SSI
/**
 * Insert a tag (found in an shtml in the form of "<!--#tagname-->" into the file.
 * The tag's name is stored in hs->tag_name (NULL-terminated), the replacement
 * should be written to hs->tag_insert (up to a length of LWIP_HTTPD_MAX_TAG_INSERT_LEN).
 * The amount of data written is stored to hs->tag_insert_len.
 *
 * @todo: return tag_insert_len - maybe it can be removed from struct http_state?
 *
 * @param hs http connection state
 */
static void
get_tag_insert(struct http_state *hs)
{
  int loop;
  size_t len;

  if( g_SSI_Table && g_iNumTags) {
    /* Find this tag in the list we have been provided. */
    for(loop = 0; loop < g_iNumTags; loop++) {
      if(strcmp(hs->tag_name, g_SSI_Table[loop].pSSIName) == 0) {
        hs->tag_insert_len =  g_SSI_Table[loop].pfnSSIHandler(hs->tag_insert, LWIP_HTTPD_MAX_TAG_INSERT_LEN);
        return;
      }
    }
  }

  /* If we drop out, we were asked to serve a page which contains tags that
   * we don't have a handler for. Merely echo back the tags with an error
   * marker. */
#define UNKNOWN_TAG1_TEXT "<b>***UNKNOWN TAG "
#define UNKNOWN_TAG1_LEN  18
#define UNKNOWN_TAG2_TEXT "***</b>"
#define UNKNOWN_TAG2_LEN  7
  len = MIN(strlen(hs->tag_name),
    LWIP_HTTPD_MAX_TAG_INSERT_LEN - (UNKNOWN_TAG1_LEN + UNKNOWN_TAG2_LEN));
  MEMCPY(hs->tag_insert, UNKNOWN_TAG1_TEXT, UNKNOWN_TAG1_LEN);
  MEMCPY(&hs->tag_insert[UNKNOWN_TAG1_LEN], hs->tag_name, len);
  MEMCPY(&hs->tag_insert[UNKNOWN_TAG1_LEN + len], UNKNOWN_TAG2_TEXT, UNKNOWN_TAG2_LEN);
  hs->tag_insert[UNKNOWN_TAG1_LEN + len + UNKNOWN_TAG2_LEN] = 0;

  len = strlen(hs->tag_insert);
  LWIP_ASSERT("len <= 0xffff", len <= 0xffff);
  hs->tag_insert_len = (u16_t)len;
}

#if LWIP_HTTPD_SSI_EX
SEC_TEXT_L0_FUNC void http_ssi_check_tag(struct http_state *hs,char *uri)
{
	 int loop;
      /*
       * See if we have been asked for an shtml file and, if so,
       * enable tag checking.
       */
      // iot_printf("http_ssi_check_tag++\n");
      hs->tag_check = false;
	  for (loop = 0; loop < g_iNumTags; loop++) {	  
		  iot_printf("[%d]%s\n",loop,g_SSI_Table[loop].url,uri);
		if(g_SSI_Table[loop].url)
	  	if(strcmp(g_SSI_Table[loop].url,uri)==0){
			iot_printf("hs->tag_check = true \n");
          hs->tag_check = true;
          break;
	  	}
	  }
}
#endif //LWIP_HTTPD_SSI_EX



#endif /* LWIP_HTTPD_SSI */

#if LWIP_HTTPD_DYNAMIC_HEADERS
/**
 * Generate the relevant HTTP headers for the given filename and write
 * them into the supplied buffer.
 */
FLASH_FUNC static void
http_set_headers(struct http_state *pState, char *pszURI)
{
  unsigned int iLoop;
  char *pszWork;
  char *pszExt=NULL;
  char *pszVars;

  /* Ensure that we initialize the loop counter. */
  iLoop = 0;
  
  HTTPD_PRINTF("http_set_headers \n");
  /* In all cases, the second header we send is the server identification
     so set it here. */
  pState->hdrs[1] = g_psHTTPHeaderStrings[HTTP_HDR_SERVER];

  /* Is this a normal file or the special case we use to send back the
     default "404: Page not found" response? */
  if (pszURI == NULL) {
    //pState->hdrs[0] = g_psHTTPHeaderStrings[HTTP_HDR_NOT_FOUND];
    //pState->hdrs[2] = g_psHTTPHeaderStrings[DEFAULT_404_HTML];
	memset(pState->txbuf,0,MAX_TX_BUFFER_LEN);	
 	memcpy(pState->txbuf,err_404_page,strlen(err_404_page));
  	pState->txbuf_len = strlen(err_404_page);	
	return;
	
  } else {
    /* We are dealing with a particular filename. Look for one other
       special case.  We assume that any filename with "404" in it must be
       indicative of a 404 server error whereas all other files require
       the 200 OK header. */
    if (strstr(pszURI, "404")) {
      pState->hdrs[0] = g_psHTTPHeaderStrings[HTTP_HDR_NOT_FOUND];
    } else if (strstr(pszURI, "400")) {
      pState->hdrs[0] = g_psHTTPHeaderStrings[HTTP_HDR_BAD_REQUEST];
    } else if (strstr(pszURI, "501")) {
      pState->hdrs[0] = g_psHTTPHeaderStrings[HTTP_HDR_NOT_IMPL];
    } else {
      pState->hdrs[0] = g_psHTTPHeaderStrings[HTTP_HDR_OK];
    }

    /* Determine if the URI has any variables and, if so, temporarily remove 
       them. */
    pszVars = strchr(pszURI, '?');
    if(pszVars) {
      *pszVars = '\0';
    }

    /* Get a pointer to the file extension.  We find this by looking for the
       last occurrence of "." in the filename passed. */
    pszExt = NULL;
    pszWork = strchr(pszURI, '.');
	/*
	filename = xxx.html.gz
	pszExt= html
	pszExt_gzip = gz
	*/
    while(pszWork) {		
      pszExt = pszWork + 1;
      pszWork = strchr(pszExt, '.');
    }
	
    /* Now determine the content type and add the relevant header for that. */
    for(iLoop = 0; (iLoop < NUM_HTTP_HEADERS) && pszExt; iLoop++) {
      /* Have we found a matching extension? */
      if(!strcmp(g_psHTTPHeaders[iLoop].extension, pszExt)) {
        pState->hdrs[2] =
          g_psHTTPHeaderStrings[g_psHTTPHeaders[iLoop].headerIndex];
        break;
      }
    }

    /* Reinstate the parameter marker if there was one in the original URI. */
    if(pszVars) {
      *pszVars = '?';
    }
  }

  /* Does the URL passed have any file extension?  If not, we assume it
     is a special-case URL used for control state notification and we do
     not send any HTTP headers with the response. */
  if(!pszExt) {
  } else {
    /* Did we find a matching extension? */
    if(iLoop == NUM_HTTP_HEADERS) {
      /* No - use the default, plain text file type. */
      pState->hdrs[2] = g_psHTTPHeaderStrings[HTTP_HDR_DEFAULT_TYPE];
    }
  }
  memset(pState->txbuf,0,MAX_TX_BUFFER_LEN);
  memcpy(pState->txbuf,pState->hdrs[0],strlen(pState->hdrs[0]));
  pState->txbuf_len = strlen(pState->hdrs[0]);
  memcpy(&pState->txbuf[pState->txbuf_len ],pState->hdrs[1],strlen(pState->hdrs[1]));
  pState->txbuf_len += strlen(pState->hdrs[1]);
  //如果是.gz 在http head中添加encoding info
  if((pState->handle)&&(pState->handle->gz)){
	  memcpy(&pState->txbuf[pState->txbuf_len ],g_psHTTPHeaderStrings[HTTP_HDR_ENCODING],strlen(g_psHTTPHeaderStrings[HTTP_HDR_ENCODING]));
 	  pState->txbuf_len = strlen(pState->txbuf);
  }
  memcpy(&pState->txbuf[pState->txbuf_len ],pState->hdrs[2],strlen(pState->hdrs[2]));
  pState->txbuf_len += strlen(pState->hdrs[2]);
  if((pState->send_left)&&(!pState->tag_check)){
  	sprintf(&pState->txbuf[pState->txbuf_len],"%s%d\r\n",g_psHTTPHeaderStrings[HTTP_HDR_CONTENT_LENGTH],pState->send_left);
  	pState->txbuf_len = strlen(pState->txbuf);
  }
  
  if(pszURI){
  	  //iot_printf("strlen(pState->txbuf) %d\n",strlen(pState->txbuf),g_psHTTPHeaderStrings[HTTP_HDR_CLOSE_REFRESH]);
	  memcpy(&pState->txbuf[pState->txbuf_len ],g_psHTTPHeaderStrings[HTTP_HDR_CONN_CLOSE],strlen(g_psHTTPHeaderStrings[HTTP_HDR_CONN_CLOSE]));
	  //memcpy(&pState->txbuf[pState->txbuf_len ],g_psHTTPHeaderStrings[HTTP_HDR_CLOSE_REFRESH],strlen(g_psHTTPHeaderStrings[HTTP_HDR_CLOSE_REFRESH]));
  	  pState->txbuf_len = strlen(pState->txbuf);
	  memcpy(&pState->txbuf[pState->txbuf_len ], CRLF,2);
	  pState->txbuf_len = strlen(pState->txbuf);
	  //iot_printf(" pState->txbuf_len!!!!\n");
  }
  
  if(pState->txbuf_len > MAX_TX_BUFFER_LEN)
  	iot_printf("http head too long err!!!!\n");
  //if(pState->send_left > 10000)
  //  iot_printf("http send_left too long err!!!!\n");
  // if (pszURI == NULL){
  //  iot_printf("pState->txbuf %s\n",pState->txbuf);
  //}

}
#endif /* LWIP_HTTPD_DYNAMIC_HEADERS */




FLASH_FUNC static int do_send_tcp(int s,char *buffer,int len){
	int txlen =len;
	/* ·￠?í??±? */
	if(txlen > TCP_MSS){

		txlen = TCP_MSS;
	}
	send(s, buffer, txlen, 0);

	return  txlen ;
}

FLASH_FUNC int http_send_packet(int s, const char *data, int len)
{
	int remain = len;
	char *p_data = (char*)data;

	int ret;
	if(s == 0xff)
		return ERR_ARG;
again:
	ret = do_send_tcp(s, p_data, remain);

	if(ret < 0){
		HTTPD_PRINTF("http_send_packet err:%d \n", ret);
		ret= ERR_TIMEOUT;
	}else{
		p_data += ret;
		remain -= ret;
		if(remain > 0){
			//HTTPD_PRINTF("http_send_packet remain:%d\n", remain);
			goto again;
		}
		ret= ERR_OK;
	}
	return ret;
}

/**
 * Try to send more data on this pcb.
 *
 * @param pcb the pcb to send data
 * @param hs connection state
 */
SEC_TEXT_L0_FUNC static u8_t
http_send_data(struct http_state *hs)
{
	int err;
	int len;
	int data_to_send =0;
	char * pfilebuffer;
	int readfile_left=0;
	HTTPD_PRINTF("http_send_data: hs=%p send_left=%d\n",(void*)hs, hs != NULL ? hs->send_left : 0);


	/* If we were passed a NULL state structure pointer, ignore the call. */
	if ((hs == NULL)||(hs->txbuf_len==0)) {
		return 0;
	}
	err = http_send_packet(hs->socketid, hs->txbuf, hs->txbuf_len);
	if (err != ERR_OK) {
		/* special case: http_write does not try to send 1 byte */
		HTTPD_PRINTF("http send,http_send_packet fail\n");
		goto  __fail;
	}
	if(hs->buf == NULL){
		hs->buf = (char*)hal_malloc(1500);
		if(hs->buf==NULL){
			goto  __fail;
		}
	}
	if(hs->send_left==0){
		goto __end;
	}
#if LWIP_HTTPD_SSI
	if(!hs->tag_check) {
#endif /* LWIP_HTTPD_SSI */

		do {

			len = hs->send_left;
			if(hs->send_left > 1024){
				len= 1024;
			}
			len = httpd_file_read(hs->handle,hs->buf,len);
			if(len>0){
				hs->send_left -= len;
			}
			else {
				HTTPD_PRINTF("http send,httpd_file_read fail\n");
				goto  __fail;
				
			}
			err = http_send_packet(hs->socketid, hs->buf, len);
			if (err != ERR_OK) {
				HTTPD_PRINTF("http send,http_send_packet fail\n");
				goto  __fail;			
			}
		}while(hs->send_left);
		data_to_send = 1;
#if LWIP_HTTPD_SSI
	} else {			
		len = hs->send_left;
		readfile_left = hs->send_left;
		if(hs->send_left > 1500){
			len= 1500;
		}
		len = httpd_file_read(hs->handle,hs->buf,len);
		if(len<=0){
			goto  __fail;
		}
		readfile_left -= len;
		pfilebuffer = hs->buf;
		hs->parsed = hs->buf;
		//readfile_left = hs->send_left;
		//HTTPD_PRINTF("State %d, %d send_left\n", hs->tag_state, hs->parse_left);
	    hs->parse_left = len;
		/* We have sent all the data that was already parsed so continue parsing
		 * the buffer contents looking for SSI tags. */
		while((hs->parse_left) && (err == ERR_OK)) {
		  switch(hs->tag_state) {
			case TAG_NONE:
			  /* We are not currently processing an SSI tag so scan for the
			   * start of the lead-in marker. */
			  if(*hs->parsed == g_pcTagLeadIn[0]) {
				/* We found what could be the lead-in for a new tag so change
				 * state appropriately. */
				hs->tag_state = TAG_LEADIN;
				hs->tag_index = 1;
#if !LWIP_HTTPD_SSI_INCLUDE_TAG
				hs->tag_started = (char *)hs->parsed;
#endif /* !LWIP_HTTPD_SSI_INCLUDE_TAG */ 		 
			  }
			  else {
				  if(hs->parse_left < LWIP_HTTPD_MAX_TAG_NAME_LEN+LEN_TAG_LEAD_IN+LEN_TAG_LEAD_OUT+1){
			 			if(readfile_left >0) {
							len = (hs->parsed  -  pfilebuffer);
							if(len >0){
								err = http_send_packet(hs->socketid,pfilebuffer, len);
							    pfilebuffer += len;
							    hs->send_left -= len;
							}
			 				memcpy(hs->buf,hs->parsed,hs->parse_left);
							if(readfile_left > 1400){
								len= 1400;							
							}
							else {
								len= readfile_left;
							}
							readfile_left -= len;
							len = httpd_file_read(hs->handle,&hs->buf[hs->parse_left],len);
							if(len<=0){
								iot_printf("[%s:%d]http file read err\n", __func__, __LINE__);
								goto  __fail;
							}
							hs->parse_left += len;
							hs->parsed = hs->buf;
							pfilebuffer = hs->buf;
			 			}
			 	  }
			  }
	
			  /* Move on to the next character in the buffer */
			  hs->parse_left--;
			  hs->parsed++;
			  break;
	
			case TAG_LEADIN:
			  /* We are processing the lead-in marker, looking for the start of
			   * the tag name. */
	
			  /* Have we reached the end of the leadin? */
			  if(hs->tag_index == LEN_TAG_LEAD_IN) {
				hs->tag_index = 0;
				hs->tag_state = TAG_FOUND;
			  } else {
				/* Have we found the next character we expect for the tag leadin? */
				if(*hs->parsed == g_pcTagLeadIn[hs->tag_index]) {
				  /* Yes - move to the next one unless we have found the complete
				   * leadin, in which case we start looking for the tag itself */
				  hs->tag_index++;
				} else {
				  /* We found an unexpected character so this is not a tag. Move
				   * back to idle state. */
				  hs->tag_state = TAG_NONE;
				}
	
				/* Move on to the next character in the buffer */
				hs->parse_left--;
				hs->parsed++;
			  }
			  break;
	
			case TAG_FOUND:
			  /* We are reading the tag name, looking for the start of the
			   * lead-out marker and removing any whitespace found. */
	
			  /* Remove leading whitespace between the tag leading and the first
			   * tag name character. */
			  if((hs->tag_index == 0) && ((*hs->parsed == ' ') ||
				 (*hs->parsed == '\t') || (*hs->parsed == '\n') ||
				 (*hs->parsed == '\r'))) {
				/* Move on to the next character in the buffer */
				hs->parse_left--;
				hs->parsed++;
				break;
			  }
	
			  /* Have we found the end of the tag name? This is signalled by
			   * us finding the first leadout character or whitespace */
			  if((*hs->parsed == g_pcTagLeadOut[0]) ||
				 (*hs->parsed == ' ') || (*hs->parsed == '\t') ||
				 (*hs->parsed == '\n')	|| (*hs->parsed == '\r')) {
	
				if(hs->tag_index == 0) {
				  /* We read a zero length tag so ignore it. */
				  hs->tag_state = TAG_NONE;
				} else {
				  /* We read a non-empty tag so go ahead and look for the
				   * leadout string. */
				  hs->tag_state = TAG_LEADOUT;
				  LWIP_ASSERT("hs->tag_index <= 0xff", hs->tag_index <= 0xff);
				  hs->tag_name_len = (u8_t)hs->tag_index;
				  hs->tag_name[hs->tag_index] = '\0';
				  if(*hs->parsed == g_pcTagLeadOut[0]) {
					hs->tag_index = 1;
				  } else {
					hs->tag_index = 0;
				  }
				}
			  } else {
				/* This character is part of the tag name so save it */
				if(hs->tag_index < LWIP_HTTPD_MAX_TAG_NAME_LEN) {
				  hs->tag_name[hs->tag_index++] = *hs->parsed;
				} else {
				  /* The tag was too long so ignore it. */
				  hs->tag_state = TAG_NONE;
				}
			  }
	
			  /* Move on to the next character in the buffer */
			  hs->parse_left--;
			  hs->parsed++;
	
			  break;
	
			/* We are looking for the end of the lead-out marker. */
			case TAG_LEADOUT:
			  /* Remove leading whitespace between the tag leading and the first
			   * tag leadout character. */
			  if((hs->tag_index == 0) && ((*hs->parsed == ' ') ||
				 (*hs->parsed == '\t') || (*hs->parsed == '\n') ||
				 (*hs->parsed == '\r'))) {
				/* Move on to the next character in the buffer */
				hs->parse_left--;
				hs->parsed++;
				break;
			  }
	
			  /* Have we found the next character we expect for the tag leadout? */
			  if(*hs->parsed == g_pcTagLeadOut[hs->tag_index]) {
				/* Yes - move to the next one unless we have found the complete
				 * leadout, in which case we need to call the client to process
				 * the tag. */
	
				/* Move on to the next character in the buffer */
				hs->parse_left--;
				hs->parsed++;
	
				if(hs->tag_index == (LEN_TAG_LEAD_OUT - 1)) {
				  /* Call the client to ask for the insert string for the
				   * tag we just found. */
				  get_tag_insert(hs);
	
				  /* Next time through, we are going to be sending data
				   * immediately, either the end of the block we start
				   * sending here or the insert string. */
				  hs->tag_index = 0;
				  hs->tag_state = TAG_SENDING;
				  hs->tag_end = hs->parsed;
#if !LWIP_HTTPD_SSI_INCLUDE_TAG
				  hs->parsed = hs->tag_started;
#endif /* !LWIP_HTTPD_SSI_INCLUDE_TAG*/
	
				  /* If there is any unsent data in the buffer prior to the
				   * tag, we need to send it now. */
				  if (hs->tag_end > pfilebuffer) {
					/* How much of the data can we send? */
#if LWIP_HTTPD_SSI_INCLUDE_TAG
					if(len > hs->tag_end - pfilebuffer) {
					  len = (u16_t)(hs->tag_end - pfilebuffer);
					}
#else /* LWIP_HTTPD_SSI_INCLUDE_TAG*/
					if(len > hs->tag_started - pfilebuffer) {
					  /* we would include the tag in sending */
					  len = (u16_t)(hs->tag_started - pfilebuffer);
					}
#endif /* LWIP_HTTPD_SSI_INCLUDE_TAG*/
	
					
					err = http_send_packet(hs->socketid,pfilebuffer, len);
					if (err == ERR_OK) {
					  data_to_send = true;
#if !LWIP_HTTPD_SSI_INCLUDE_TAG
					  if(hs->tag_started <= pfilebuffer) {
						/* pretend to have sent the tag, too */
						len += hs->tag_end - hs->tag_started;
					  }
#endif /* !LWIP_HTTPD_SSI_INCLUDE_TAG*/
					  pfilebuffer += len;
					  hs->send_left -= len;
					}
					else {
						HTTPD_PRINTF("http send,http_send_packet fail\n");
						goto  __fail;			
					}
				  }
				} else {
				  hs->tag_index++;
				}
			  } else {
				/* We found an unexpected character so this is not a tag. Move
				 * back to idle state. */
				hs->parse_left--;
				hs->parsed++;
				hs->tag_state = TAG_NONE;
			  }
			  break;
	
			/*
			 * We have found a valid tag and are in the process of sending
			 * data as a result of that discovery. We send either remaining data
			 * from the file prior to the insert point or the insert string itself.
			 */
			case TAG_SENDING:
			  /* Do we have any remaining file data to send from the buffer prior
			   * to the tag? */
			  if(hs->tag_end > pfilebuffer) {
				/* How much of the data can we send? */
#if LWIP_HTTPD_SSI_INCLUDE_TAG
				if(len > hs->tag_end - pfilebuffer) {
				  len = (u16_t)(hs->tag_end - pfilebuffer);
				}
#else /* LWIP_HTTPD_SSI_INCLUDE_TAG*/
				LWIP_ASSERT("hs->started >= pfilebuffer", hs->tag_started >= pfilebuffer);
				if (len > hs->tag_started - pfilebuffer) {
				  /* we would include the tag in sending */
				  len = (u16_t)(hs->tag_started - pfilebuffer);
				}
#endif /* LWIP_HTTPD_SSI_INCLUDE_TAG*/
				if (len != 0) {
				 // err = http_write(pcb, pfilebuffer, &len, HTTP_IS_DATA_VOLATILE(hs));
				  err = http_send_packet(hs->socketid,pfilebuffer, len);
				} else {
				  err = ERR_OK;
				}
				if (err == ERR_OK) {
				  data_to_send = true;
#if !LWIP_HTTPD_SSI_INCLUDE_TAG
				  if(hs->tag_started <= pfilebuffer) {
					/* pretend to have sent the tag, too */
					len += hs->tag_end - hs->tag_started;
				  }
#endif /* !LWIP_HTTPD_SSI_INCLUDE_TAG*/
				  pfilebuffer += len;
				  hs->send_left -= len;
				}
				else {
					HTTPD_PRINTF("http send,http_send_packet fail\n");
					goto  __fail;			
				}
			  } else {
	
				/* Do we still have insert data send_left to send? */
				if(hs->tag_index < hs->tag_insert_len) {
				  /* We are sending the insert string itself. How much of the
				   * insert can we send? */
				 // if(len > (hs->tag_insert_len - hs->tag_index)) {
					len = (hs->tag_insert_len - hs->tag_index);
				 // }
	
				  /* Note that we set the copy flag here since we only have a
				   * single tag insert buffer per connection. If we don't do
				   * this, insert corruption can occur if more than one insert
				   * is processed before we call tcp_output. */
				  err = http_send_packet(hs->socketid,&(hs->tag_insert[hs->tag_index]), len);
				  if (err == ERR_OK) {
					data_to_send = true;
					hs->tag_index += len;
					/* Don't return here: keep on sending data */
				  }
				  else {
						HTTPD_PRINTF("http send,http_send_packet fail\n");
						goto  __fail;			
				  }
				} else {
				  /* We have sent all the insert data so go back to looking for
				   * a new tag. */
				  //HTTPD_PRINTF("Everything sent.\n");
				  hs->tag_index = 0;
				  hs->tag_state = TAG_NONE;
#if !LWIP_HTTPD_SSI_INCLUDE_TAG
				  hs->parsed = hs->tag_end;
#endif /* !LWIP_HTTPD_SSI_INCLUDE_TAG*/
				}
				break;
			}
		  }
		}
		  
		  err = http_send_packet(hs->socketid,pfilebuffer, hs->send_left);
	
		  if (err == ERR_OK) {
			data_to_send = true;
			pfilebuffer += len;
			hs->send_left -= len;
		  }
		  else {
			HTTPD_PRINTF("http send,http_send_packet fail\n");
			goto  __fail;			
		  }
		
	  }
#endif /* LWIP_HTTPD_SSI */

__end:
	httpd_file_close(hs->handle);
	hs->handle = NULL;
	hal_free(hs->buf);
	hs->buf =NULL;
//	http_close_conn(hs);

	return data_to_send;
__fail:
	iot_printf("http_send_data err!!!\n");
    httpd_file_close(hs->handle);
    hs->handle = NULL;
	hal_free(hs->buf);
	hs->buf =NULL;
	http_close_conn(hs);

	return 0;
}

/** Initialize a http connection with a file to send for an error message
 *
 * @param hs http connection state
 * @param error_nr HTTP error number
 * @return ERR_OK if file was found and hs has been initialized correctly
 *         another int otherwise
 */
FLASH_FUNC static int
http_find_error_file(struct http_state *hs, u16_t error_nr)
{
  const char *uri1, *uri2, *uri3;
  struct httpd_file *file;
  
  hs->tag_check = 0;

  if (error_nr == 501) {
    uri1 = "/501.html";
    uri2 = "/501.htm";
    uri3 = "/501.shtml";
  } else {
    /* 400 (bad request is the default) */
    uri1 = "/400.html";
    uri2 = "/400.htm";
    uri3 = "/400.shtml";
  }
  file = httpd_file_open((char *)uri1,1,0);
  if (file == NULL) {
    file = httpd_file_open((char *)uri2,1,0);
    if (file == NULL) {
      file = httpd_file_open((char *)uri3,1,0);
      if (file == NULL) {
        HTTPD_PRINTF("Error page for error %"U16_F" not found\n",
          error_nr);
        return ERR_ARG;
      }
	  hs->tag_check = 1;
    }
  }
  return http_init_file(hs, file, 0, NULL);
}

/**
 * Get the file struct for a 404 error page.
 * Tries some file names and returns NULL if none found.
 *
 * @param uri pointer that receives the actual file name URI
 * @return file struct for the error page or NULL no matching file was found
 */
FLASH_FUNC static struct httpd_file *
http_get_404_file(const char **uri)
{
  struct httpd_file *file;

  *uri = "/404.html";
  file = httpd_file_open((char *)*uri,1,0);
  if(file == NULL) {
    /* 404.html doesn't exist. Try 404.htm instead. */
    *uri = "/404.htm";
    file = httpd_file_open((char *)*uri,1,0);
    if(file == NULL) {
      /* 404.htm doesn't exist either. Try 404.shtml instead. */
      *uri = "/404.shtml";
      file = httpd_file_open((char *)*uri,1,0);
      if(file == NULL) 	  {
        /* 404.htm doesn't exist either. Indicate to the caller that it should
        		 * send back a default 404 page.
        		 */
        *uri = NULL;
      }
    }
  }

  return file;
}

#if LWIP_HTTPD_SUPPORT_POST
static int
http_handle_post_finished(struct http_state *hs)
{
  /* application error or POST finished */
  /* NULL-terminate the buffer */
  //http_post_response_filename[0] = 0;
 // httpd_post_finished(hs, http_post_response_filename, LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN);
  return http_find_file(hs, http_post_response_filename, 0);
}

/** Pass received POST body data to the application and correctly handle
 * returning a response document or closing the connection.
 * ATTENTION: The application is responsible for the pbuf now, so don't free it!
 *
 * @param hs http connection state
 * @param p pbuf to pass to the application
 * @return ERR_OK if passed successfully, another int if the response file
 *         hasn't been found (after POST finished)
 */
static int
http_post_rxpbuf(struct http_state *hs, u8 *pdata, unsigned short tot_len)
{
  int err;

  err = httpd_post_receive_data(hs, pdata,tot_len);
  if ((err != ERR_OK) || (hs->post_content_len_left == 0)) {
    /* application error or POST finished */
    return http_handle_post_finished(hs);
  }

  return ERR_OK;
}

/** Handle a post request. Called from http_parse_request when method 'POST'
 * is found.
 *
 * @param hs The http connection state.
 * @param data HTTP request (header and part of body) from input pbuf(s).
 * @param data_len Size of 'data'.
 * @param uri The HTTP URI parsed from input pbuf(s).
 * @param uri_end Pointer to the end of 'uri' (here, the rest of the HTTP
 *                header starts).
 * @return ERR_OK: POST correctly parsed and accepted by the application.
 *         ERR_INPROGRESS: POST not completely parsed (no error yet)
 *         another int: Error parsing POST or denied by the application
 */
FLASH_FUNC static int
http_post_request(struct http_state *hs,char *data, u16_t data_len, char *uri, char *uri_end)
{
  int err;
  /* search for end-of-header (first double-CRLF) */
  char* crlfcrlf = strnstr(uri_end + 1, CRLF CRLF, data_len - (uri_end + 1 - data));


  if (crlfcrlf != NULL) {
    /* search for "Content-Length: " */
#define HTTP_HDR_CONTENT_LEN                "Content-Length: "
#define HTTP_HDR_CONTENT_LEN_LEN            16
#define HTTP_HDR_CONTENT_LEN_DIGIT_MAX_LEN  10
    char *scontent_len = strnstr(uri_end + 1, HTTP_HDR_CONTENT_LEN, crlfcrlf - (uri_end + 1));
    if (scontent_len != NULL) {
      char *scontent_len_end = strnstr(scontent_len + HTTP_HDR_CONTENT_LEN_LEN, CRLF, HTTP_HDR_CONTENT_LEN_DIGIT_MAX_LEN);
      if (scontent_len_end != NULL) {
        int content_len;
        char *conten_len_num = scontent_len + HTTP_HDR_CONTENT_LEN_LEN;
        *scontent_len_end = 0;
        content_len = atoi(conten_len_num);
        *scontent_len_end = ' ';
        if (content_len > 0) {
          /* adjust length of HTTP header passed to application */
          const char *hdr_start_after_uri = uri_end + 1;
          u16_t hdr_len = MIN(data_len, crlfcrlf + 4 - data);
          u16_t hdr_data_len = MIN(data_len, crlfcrlf + 4 - hdr_start_after_uri);
          http_post_response_filename[0] = 0;
          err = httpd_post_begin(hs, uri, hdr_start_after_uri, hdr_data_len, content_len,
            http_post_response_filename, LWIP_HTTPD_POST_MAX_RESPONSE_URI_LEN);
          if (err == ERR_OK) {
            u16_t start_offset = hdr_len;
            /* set the Content-Length to be received for this POST */
            hs->post_content_len_left = (u32_t)content_len;
			//if pfnPostCallBack ,send pdata have head
			if(g_pCGIs[hs->pfnCGIHandler_id].pfnPostCallBack){
				hs->post_content_len_left += start_offset;
				start_offset= 0;
			}
			if(data_len > start_offset)
				return http_post_rxpbuf(hs,(u8 *) data+start_offset,data_len-start_offset);
			else
            	return ERR_OK;
            
          } else {
            /* return file passed from application */
            return http_find_file(hs, http_post_response_filename, 0);
          }
        } else {
          HTTPD_PRINTF("POST received invalid Content-Length: %s\n",
            conten_len_num);
          return ERR_ARG;
        }
      }
    }
  }
  /* if we come here, the POST is incomplete */
  return ERR_ARG;
}


#endif /* LWIP_HTTPD_SUPPORT_POST */

/**
 * When data has been received in the correct state, try to parse it
 * as a HTTP request.
 *
 * @param p the received pbuf
 * @param hs the connection state
 * @param pcb the tcp_pcb which received this packet
 * @return ERR_OK if request was OK and hs has been initialized correctly
 *         ERR_INPROGRESS if request was OK so far but not fully received
 *         another int otherwise
 */
FLASH_FUNC static int
http_parse_request(struct http_state *hs, u8 *pdata,u16 len)
{
  char *data;
  char *crlf;
  u16_t data_len;

#if LWIP_HTTPD_SUPPORT_POST
  int err;
#endif /* LWIP_HTTPD_SUPPORT_POST */

  LWIP_ASSERT("hs != NULL", hs != NULL);

  if ((hs->handle != NULL) || (hs->handle != NULL)) {
    HTTPD_PRINTF("Received data while sending a file\n");
    /* already sending a file */
    /* @todo: abort? */
    return ERR_USE;
  }
  
   data = (char *)pdata;
   data_len = len;
  

  /* received enough data for minimal request? */
  if (data_len >= MIN_REQ_LEN) {
    /* wait for CRLF before parsing anything */
    crlf = strnstr(data, CRLF, data_len);
    if (crlf != NULL) {
#if LWIP_HTTPD_SUPPORT_POST
      int is_post = 0;
#endif /* LWIP_HTTPD_SUPPORT_POST */
      int is_09 = 0;
      char *sp1, *sp2;
      u16_t left_len, uri_len;
      HTTPD_PRINTF("CRLF received, parsing request\n");
      /* parse method */
      if (!strncmp(data, "GET ", 4)) {
        sp1 = data + 3;
        /* received GET request */
       HTTPD_PRINTF("Received GET request\"\n");
#if LWIP_HTTPD_SUPPORT_POST
      } else if (!strncmp(data, "POST ", 5)) {
        /* store request type */
        is_post = 1;
        sp1 = data + 4;
        /* received GET request */
        HTTPD_PRINTF("Received POST request\n");
#endif /* LWIP_HTTPD_SUPPORT_POST */
      } else {
        /* null-terminate the METHOD (pbuf is freed anyway wen returning) */
        data[4] = 0;
        /* unsupported method! */
        HTTPD_PRINTF("Unsupported request method (not implemented): \"%s\"\n",data);
        return http_find_error_file(hs, 501);
      }
      /* if we come here, method is OK, parse URI */
      left_len = data_len - ((sp1 +1) - data);
      sp2 = strnstr(sp1 + 1, " ", left_len);
#if LWIP_HTTPD_SUPPORT_V09
      if (sp2 == NULL) {
        /* HTTP 0.9: respond with correct protocol version */
        sp2 = strnstr(sp1 + 1, CRLF, left_len);
        is_09 = 1;
#if LWIP_HTTPD_SUPPORT_POST
        if (is_post) {
          /* HTTP/0.9 does not support POST */
          goto badrequest;
        }
#endif /* LWIP_HTTPD_SUPPORT_POST */
      }
#endif /* LWIP_HTTPD_SUPPORT_V09 */
      uri_len = sp2 - (sp1 + 1);
      if ((sp2 != 0) && (sp2 > sp1)) {
        char *uri = sp1 + 1;
        /* null-terminate the METHOD (pbuf is freed anyway wen returning) */
        *sp1 = 0;
        uri[uri_len] = 0;
        HTTPD_PRINTF("Received \"%s\" request for URI: \"%s\"\n",
                    data, uri);
#if LWIP_HTTPD_SUPPORT_POST
        if (is_post) {
          err = http_post_request(hs, data, data_len, uri, sp2);
          if (err != ERR_OK) {
            /* restore header for next try */
            *sp1 = ' ';
            *sp2 = ' ';
            uri[uri_len] = ' ';
          }
          if (err == ERR_ARG) {
            goto badrequest;
          }
          return err;
        } else
#endif /* LWIP_HTTPD_SUPPORT_POST */
        {
          return http_find_file(hs, uri, is_09);
        }
      } else {
        HTTPD_PRINTF( "invalid URI\n");
      }
    }
  }

  {
#if LWIP_HTTPD_SUPPORT_POST
badrequest:
#endif /* LWIP_HTTPD_SUPPORT_POST */
    HTTPD_PRINTF( ("bad request\n"));
    /* could not parse request */
    return http_find_error_file(hs, 400);
  }
}


/** Try to find the file specified by uri and, if found, initialize hs
 * accordingly.
 *
 * @param hs the connection state
 * @param uri the HTTP header URI
 * @param is_09 1 if the request is HTTP/0.9 (no HTTP headers in response)
 * @return ERR_OK if file was found and hs has been initialized correctly
 *         another int otherwise
 */
FLASH_FUNC static int
http_find_file(struct http_state *hs, const char *uri, int is_09)
{
  size_t loop;
  struct httpd_file *file = NULL;
  char *params;

#if LWIP_HTTPD_SSI
  /*
   * By default, assume we will not be processing server-side-includes
   * tags
   */
  hs->tag_check = false;
#endif /* LWIP_HTTPD_SSI */

  /* Have we been asked for the default root file? */
  if((uri[0] == '/') &&  (uri[1] == 0)) {
    /* Try each of the configured default filenames until we find one
       that exists. */
    for (loop = 0; loop < NUM_DEFAULT_FILENAMES; loop++) {
      HTTPD_PRINTF("Looking for %s...\n", g_psDefaultFilenames[loop].name);
      file = httpd_file_open((char *)g_psDefaultFilenames[loop].name,1,0);
      uri = (char *)g_psDefaultFilenames[loop].name;
      if(file != NULL) {
        HTTPD_PRINTF("Opened.\n");
#if LWIP_HTTPD_SSI
#if LWIP_HTTPD_SSI_EX
		http_ssi_check_tag(hs,(char *)uri);
#else //SSI_EX
        hs->tag_check = g_psDefaultFilenames[loop].shtml;
#endif //SSI_EX
#endif /* LWIP_HTTPD_SSI */
        break;
      }
    }
    if (file == NULL) {
      /* None of the default filenames exist so send back a 404 page */
      file = http_get_404_file(&uri);
#if LWIP_HTTPD_SSI
      hs->tag_check = false;
#endif /* LWIP_HTTPD_SSI */
    }
  } else {
    /* No - we've been asked for a specific file. */
    /* First, isolate the base URI (without any parameters) */
    params = (char *)strchr(uri, '?');
    if (params != NULL) {
      /* URI contains parameters. NULL-terminate the base URI */
      *params = '\0';
      params++;
    }

    HTTPD_PRINTF("Opening %s\n", uri);

    file = httpd_file_open((char *)uri,1,0);
    HTTPD_PRINTF("Opening %s file %x\n", uri,file);
    if (file == NULL) {
      file = http_get_404_file(&uri);
    }
#if LWIP_HTTPD_SSI
    if (file != NULL) {
      /*
       * See if we have been asked for an shtml file and, if so,
       * enable tag checking.
       */
#if LWIP_HTTPD_SSI_EX
		http_ssi_check_tag(hs,(char *)uri);
#else //SSI_EX
      hs->tag_check = false;
      for (loop = 0; loop < NUM_SHTML_EXTENSIONS; loop++) {
        if (strstr(uri, g_pcSSIExtensions[loop])) {
          hs->tag_check = true;
          break;
        }
      }

#endif //SSI_EX

    }
#endif /* LWIP_HTTPD_SSI */
  }
  return http_init_file(hs, file, is_09, uri);
}

/** Initialize a http connection with a file to send (if found).
 * Called by http_find_file and http_find_error_file.
 *
 * @param hs http connection state
 * @param file file structure to send (or NULL if not found)
 * @param is_09 1 if the request is HTTP/0.9 (no HTTP headers in response)
 * @param uri the HTTP header URI
 * @return ERR_OK if file was found and hs has been initialized correctly
 *         another int otherwise
 */
FLASH_FUNC static int
http_init_file(struct http_state *hs, struct httpd_file *file, int is_09, const char *uri)
{
  if (file != NULL) {
	hs->send_left = httpd_file_len((struct ssfs_info *)file);
    /* file opened, initialise struct http_state */
#if LWIP_HTTPD_SSI
    hs->tag_index = 0;
    hs->tag_state = TAG_NONE;
    hs->parsed = hs->buf;
    hs->parse_left = hs->send_left;
    hs->tag_end = hs->buf;
#endif /* LWIP_HTTPD_SSI */
    hs->handle = file;
    hs->retries = 0;
  } else {
    hs->handle = NULL;
    hs->send_left = 0;
    hs->retries = 0;
	hs->tag_check = 0;
	/*send 404*/
	uri = NULL;
	//printf("http_init_file NULL may err \n");
  }
  HTTPD_PRINTF( "http_init_file is_09 %d\n",is_09);

  /* Determine the HTTP headers to send based on the file extension of
   * the requested URI. */
   /* HTTP/0.9 responses are sent without HTTP header,    search for the end of the header. */
  if (!is_09) {
    http_set_headers(hs, (char*)uri);
  }
  return ERR_OK;
}



/**
 * Data has been received on this pcb.
 * For HTTP 1.0, this should normally only happen once (if the request fits in one packet).
 */
FLASH_FUNC static int
http_recv(struct http_state *hs, char *pdata, unsigned short len)
{
  int parsed = ERR_ABRT;

  if ((hs == NULL) || (pdata == NULL) || (hs == NULL)) {

	if (hs == NULL) {
	  /* this should not happen, only to be robust */
	  HTTPD_PRINTF("Error, http_recv: hs is NULL, close\n");
	}
	http_close_conn(hs);
	return ERR_OK;
  }
  //HTTPD_PRINTF("http_recv: linkTemp(%p) linkId=%d \n",hs, (void*)hs->socketid);


#if LWIP_HTTPD_SUPPORT_POST
  if (hs->post_content_len_left > 0) {
    /* reset idle counter when POST data is received */
    hs->retries = 0;
    /* this is data for a POST, pass the complete pbuf to the application */
    http_post_rxpbuf(hs, (u8 *)pdata,len);
    /* pbuf is passed to the application, don't free it! */
    if (hs->post_content_len_left == 0) {
      /* all data received, send response or close connection */
      http_send_data(hs);
    }
    return ERR_OK;
  } 
  else
#endif /* LWIP_HTTPD_SUPPORT_POST */
  {
    if (hs->handle == NULL) {
      parsed = http_parse_request(hs, (u8 *)pdata,len);
    } else {
      HTTPD_PRINTF("http_recv: already sending data\n");
    }
    if (parsed == ERR_OK) {
#if LWIP_HTTPD_SUPPORT_POST
      if (hs->post_content_len_left == 0)
#endif /* LWIP_HTTPD_SUPPORT_POST */
      {
        HTTPD_PRINTF("http_recv: data  len %"S32_F"\n",  hs->send_left);
        http_send_data(hs);
      }
    } else if (parsed == ERR_ARG) {
      /* @todo: close on ERR_USE? */
      http_close_conn(hs);
    }
  }
  return ERR_OK;
}




#if LWIP_HTTPD_SSI
/**
 * Set the SSI handler function.
 *
 * @param ssi_handler the SSI handler function
 * @param tags an array of SSI tag strings to search for in SSI-enabled files
 * @param num_tags number of tags in the 'tags' array
 */
void
httpd_set_ssi_handler(const tSSI *ssis, int num_handlers)
{
  HTTPD_PRINTF("httpd_set_ssi_handler\n");
  LWIP_ASSERT("no ssi_handler given", ssis != NULL);
  LWIP_ASSERT("invalid number of tags", num_handlers > 0);

  g_SSI_Table = ssis;
  g_iNumTags = num_handlers;
}
#endif /* LWIP_HTTPD_SSI */

#if LWIP_HTTPD_CGI
/**
 * Set an array of CGI filenames/handler functions
 *
 * @param cgis an array of CGI filenames/handler functions
 * @param num_handlers number of elements in the 'cgis' array
 */
void httpd_set_cgi_handlers(const tCGI *cgis, int num_handlers)
{
  HTTPD_PRINTF("httpd_set_cgi_handlers\n");
  LWIP_ASSERT("no cgis given", cgis != NULL);
  LWIP_ASSERT("invalid number of handlers", num_handlers > 0);
  
  g_pCGIs = cgis;
  g_iNumCGIs = num_handlers;
}
#endif /* LWIP_HTTPD_CGI */


/**
  * @brief  Tcp server disconnect success callback function.
  * @param  arg: contain the ip link information
  * @retval None
  */
FLASH_FUNC void http_client_close(void *arg, int needfree)
{
	struct atbmlink *patbmlink = (struct atbmlink *)arg;
	struct http_state *hs;
	
	if (patbmlink == NULL)	{
	   return;
	}
	
	hs = (struct http_state  *)patbmlink->reverse;

	// tcpserver can't free here
	//if(needfree){
	//}
    http_close_conn(hs);
	
	HTTPD_PRINTF("client ID: %d close",patbmlink->socket_num);
}


static struct atbmconn HttpTcpServer;
/**
  *  Client received callback function.
  * param  arg: contain the ip link information
  * param  pdata: received data
  * param  len: the lenght of received data
  */
FLASH_FUNC void http_recv_cb(void *arg, char *pdata, unsigned short len)
{
	struct atbmlink *patbmlink = (struct atbmlink *)arg;
	struct http_state *hs = (struct http_state *)patbmlink->reverse;

	http_recv(hs,pdata,len);
}


/**
  * @brief  Tcp server listend callback function.
  * @param  arg: contain the ip link information
  * @retval None
  */
FLASH_FUNC void http_accept(void *arg)
{
	struct atbmlink *patbmlink = (struct atbmlink *)arg;
	uint8_t socketid;
	int i;
	struct http_state *hs;
	int hs_oldest_id=-1;
    socketid = patbmlink->socket_num;
		
	HTTPD_PRINTF("http_accept linkid %d\n",socketid);

	/* Allocate memory for the structure that holds the state of the
	 connection - initialized by that function. */
	hs = http_state_alloc();
	if (hs == NULL) {
		HTTPD_PRINTF("http_accept: Out of memory, RST\n");
		return ;
	}
	  
	//find oldest hs, set the hs to the empty table
    for(i=0;i<MAX_HS_CLIENT_ACTIVE;i++){
		 if(hs_table[i]){
			if(hs_oldest_id==-1){
				hs_oldest_id=i;
			}
			else {
				//time ??D?ê±??????
				if(hs_table[hs_oldest_id]->time > hs_table[i]->time){
					hs_oldest_id=i;
				}
			}
			continue;
		 }
 	     hs_table[i]=hs;
		 break;
   	}
	
	//if not have empty table, free the  oldest
	if(i==MAX_HS_CLIENT_ACTIVE){		
		//free oldest hs		
	    if(hs_oldest_id != -1){
			hs_table[hs_oldest_id] = hs;
	    }
		else {
			iot_printf("free oldest hs error!!!\n");
		}
	}	
	
	hs->time = hal_get_os_second_time();	
	hs->socketid = socketid;
	patbmlink->reverse = hs;
}

/**
 * @ingroup httpd
 * Initialize the httpd: set up a listening PCB and bind it to the defined port
 */
void httpd_init_socket(void)
{
	int i;
	struct atbmconn *patbmconn;

	for(i=0;i<MAX_HS_CLIENT_ACTIVE;i++){
		hs_table[i]=NULL;
	} 

	HTTPD_PRINTF("httpd_init\n");  

	patbmconn = atbmconn_create_server(ATBMCONN_TCP, HTTPD_SERVER_PORT, -1, 0, 0);
	if(patbmconn == NULL){
		iot_printf("httpd server creat err\n");  
		return;
	}
	
	atbmconn_regist_connect_cb(patbmconn, http_accept);
 	atbmconn_regist_recv_cb(patbmconn, http_recv_cb);
  	atbmconn_regist_disconnect_cb(patbmconn, http_client_close);

  //http_set_cgi_handlers
}
