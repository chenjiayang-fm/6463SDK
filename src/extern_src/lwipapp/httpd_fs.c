
#include "hal.h"
#include "lwip/inet.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/sockets.h"
#include "httpd_socket.h"
#include "httpd_structs_socket.h"
#ifdef CONFIG_SSFS
#include "../super_simple_fs/ssfs.h"
#endif
#include "httpd_fs.h"


struct httpd_file g_httpfile;
GetUserFileHandler gHttpFileFunc;

#ifndef CONFIG_SSFS
struct ssfs_info * ssfs_file_open(char * path_name,bool b_file,bool b_add)
{
	return 0;
}
int ssfs_file_close(struct ssfs_info * sfile)
{
	return 0;
}
int ssfs_file_read(struct ssfs_info * sfile,char* buf, size_t size)
{
	return 0;
}
int ssfs_file_len(struct ssfs_info * sfile)
{
	return 0;
}
#endif

struct httpd_file * __httpd_file_open(char * path_name,bool b_file,bool b_add)
{
	int filename_len ;
	g_httpfile.gz = 0;
	if(gHttpFileFunc){
		filename_len = strlen(path_name);
		if(filename_len > 63){
			filename_len = 63;
		}
		memcpy(g_httpfile.filename,path_name,filename_len);
		g_httpfile.filename[filename_len]=0;
		g_httpfile.filelen = gHttpFileFunc((char *)g_httpfile.filename,NULL,0);
		if(g_httpfile.filelen>0){			
			return &g_httpfile;
		}
	}
	g_httpfile.sfile = ssfs_file_open(path_name, b_file, b_add);
	if(g_httpfile.sfile== NULL){
		return NULL;
	}
		
	return &g_httpfile;
}
struct httpd_file * httpd_file_open(char * path_name,bool b_file,bool b_add)
{
	struct httpd_file * pfile;
	char filename_ex[64];

	//iot_printf("open %s\n",path_name);
	if(strlen(path_name)<60){
		sprintf(filename_ex,"%s.gz",path_name);
		pfile =__httpd_file_open(filename_ex,b_file,b_add);
		if(pfile){
			pfile->gz = 1;
			//iot_printf("open gz ok\n");
			return pfile;
		}
	}
	pfile = __httpd_file_open(path_name,b_file,b_add);
	return pfile;
	
}

int httpd_file_close(struct httpd_file * sfile)
{
	if(g_httpfile.sfile){
		ssfs_file_close(g_httpfile.sfile);
	}
	return 0;
}


int httpd_file_read(struct httpd_file * sfile,char * buf, size_t size)
{
	if(sfile->sfile== NULL){
		if(gHttpFileFunc){
			return gHttpFileFunc((char *)g_httpfile.filename,buf, size);
		}
		else 
			return -1;
	}
	else {
		return ssfs_file_read(sfile->sfile, buf, size);
	}
		
}


int httpd_file_len(struct ssfs_info * sfile)
{
	if(g_httpfile.sfile== NULL){
		return	g_httpfile.filelen;	
	}
	else {
		return ssfs_file_len(sfile);
	}
}


void httpd_set_GetFile_handlers(const GetUserFileHandler pGF)
{
	gHttpFileFunc = pGF;
}

