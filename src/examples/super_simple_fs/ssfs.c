/*
altobeam.inc  copy right
super simple fs
auther : wuping
*/
/********************************************************************************************
极简文件系统
1. 最多支持 MAX_FILE_INFO_NUM（30）个文件或者文件夹
2. 每层文件夹最多支持 MAX_FILE_LIST（22） 个文件或者文件夹
3. 新添加文件只能最大支持 SSFS_FILE_DATA_SECTION_SIZE （4K）,使用make_ssfs打包的文件大小不受限制
4. 写入一个文件ssfs_file_write只能一次性写入，一个文件不能调用函数分段写入
5. 每次同时只能打开一个文件，
||++++++++++++++++++++++++++++++++++++++++++++++++++++++++++||
||			   BOOT section（ssfs_boot）					||
||++++++++++++++++++++++++++++++++++++++++++++++++++++++++++||
||	  INFO section （ssfs_info*MAX_FILE_INFO_NUM）			||
||				  ssfs_info 								||
||				  ssfs_info 								||
||					......									||
||++++++++++++++++++++++++++++++++++++++++++++++++++++++++++||
||	  DATA section（4K*MAX_FILE_SYSTEM_DATA_SECTION_NUM）	||
||					......									||
||++++++++++++++++++++++++++++++++++++++++++++++++++++++++++||

********************************************************************************************/


#include "hal.h"
#include "app_flash_param.h"
#include "ssfs.h"
#include "app_AT_cmd.h"
#define NDSVFS_LOOKUP_DIR BIT(0)

/*整个文件系统大小*/
#define MAX_FILE_SYSTEM_SIZE (256*1024)
/*flash 擦除section 最小size*/
//#define DEVICE_SECTOR_SIZE			(4*1024)
/*这个文件系统中 BOOT section + INFO section 大小*/
#define SSFS_BOOT_INFO_SECTON_SIZE  (DEVICE_SECTOR_SIZE*2)//8K
/*文件系统数据section 每个size*/
#define SSFS_FILE_DATA_SECTION_SIZE (DEVICE_SECTOR_SIZE)//4K
/*整个文件系统数据section数目*/
#define MAX_FILE_SYSTEM_DATA_SECTION_NUM ((MAX_FILE_SYSTEM_SIZE-SSFS_BOOT_INFO_SECTON_SIZE)/SSFS_FILE_DATA_SECTION_SIZE)
/*路径最大size*/
#define MAX_FILE_PATH_SIZE 			256
/*文件名称最大size*/
#define MAX_FILE_NAME_SIZE 			64
/*文件系统 文件info 每个size*/
#define MAX_FILE_INFO_SIZE 			256 // sizeof(struct ssfs_info)
/*文件系统 BOOT section 总共size*/
#define MAX_FILE_BOOT_SIZE 			(256) // sizeof(struct ssfs_boot)
/*文件系统 INFO section 总共数目*/
#define MAX_FILE_INFO_NUM  			(SSFS_BOOT_INFO_SECTON_SIZE-MAX_FILE_BOOT_SIZE) / MAX_FILE_INFO_SIZE
/*文件系统 每个INFO section 能够保存的文件数目，也就是每一级文件夹中文件最多数目，改数目还包含了子文件夹（子文件夹中的文件不包含在内）*/
#define MAX_FILE_LIST      			((MAX_FILE_INFO_SIZE-MAX_FILE_NAME_SIZE -16)/8) 
/*文件系统 能够保存的free data section 信息 总共条目数量*/
#define MAX_FILE_FREE_INFO_NUM 		((MAX_FILE_BOOT_SIZE-4)/sizeof(struct ssfs_free_section))


#define HAL_DIR_FIND_SUCCESS		(HAL_SUCCESS+1)

#define VFSD_TRACE(...) //{printf("<SSFS>>>");printf(__VA_ARGS__);}

#ifdef BULID_TOOL
#define SSFS_BASE_ADDR 0
#else //BULID_TOOL
#define SSFS_BASE_ADDR  FLASH_CODE2_UPDATA_SECTION_END_ADDR
#endif //BULID_TOOL
//ssfs_flags
#define  SSFS_FLAG_FILE_FOLDER BIT(0) //0 file , 1 folder
#define  SSFS_FLAG_VALID	   BIT(1) // 1 valid 表示该条目有效
#define  SSFS_FLAG_ROOT_DIR	   BIT(2) // 1 valid 表示该条目是根目录

#define  SSFS_FLAG_FILE_FOLDER_VALID_MASK 	(SSFS_FLAG_FILE_FOLDER|SSFS_FLAG_VALID)
#define  SSFS_FLAG_FILE_FOLDER_VALID 	   	(SSFS_FLAG_FILE_FOLDER|SSFS_FLAG_VALID)
#define  SSFS_FLAG_FILE_FILE_VALID 	       	(SSFS_FLAG_VALID)
#define  SSFS_READ_FILEDATA_LEN  			128
#define  SSFS_FILE_MAX_SIZE		 			(SSFS_FILE_DATA_SECTION_SIZE-MAX_FILE_INFO_SIZE)
#define  SSFS_ROOT_INFO_SECTION_ID 			0//(MAX_FILE_INFO_NUM+1)

struct ssfs_free_section{
	u16 start_section;
	u16 end_section;//end section is not include free section
}__packed;


struct ssfs_chlidfile{
	u32 chlidfile_section;//子文件info 所在的info section 
	u16 ssfs_flags;// 
	u16 checksum; //文件名称的checksum，主要是为了减少到子文件info中去读取文件内容的时间
}__packed;
/*文件系统的 file info 信息头*/
struct ssfs_info{
  u16 valid;//BOOT_VALID_FLAG
  u16 file_data_section;//the real file data section
  u16 ssfs_flags;
  u16 checksum;			//文件名称的checksum，
  u16 self_section;		//该ssfs_info 的id
  u16 parent_section;	//父目录的ssfs_info id
  u32 file_len;			//the file data len
  u8 filename[MAX_FILE_NAME_SIZE];
  struct ssfs_chlidfile chlidfile_list[MAX_FILE_LIST];//子文件信息list
}__packed;

struct ssfs_file_data{
	u8 data[SSFS_FILE_MAX_SIZE];
};

/*文件系统的boot info*/
struct ssfs_boot{
  u16 valid;//BOOT_VALID_FLAG
  u16 reserved;
  struct ssfs_free_section free_section_list[MAX_FILE_FREE_INFO_NUM];//free data section的信息list
  //struct ssfs_info root_path;//根目录的 ssfs_info
}__packed;

/*整个文件系统的结构信息*/
struct ssfs_map {
	struct ssfs_boot boot;
	struct ssfs_info info[MAX_FILE_INFO_NUM];
	struct ssfs_file_data file_data[0];
};

/*用于保存文件系统根目录信息*/
struct ssfs_boot * g_ssfs_boot=NULL;
/*用于保存当前的文件夹*/
struct ssfs_info * g_current_sect_folder_fs;
/*用于保存当前的文件*/
struct ssfs_info * g_current_sect_file_fs;
/*用于保存临时的父文件夹信息*/
struct ssfs_info * g_parent_sect_dir_fs;

u32 g_currect_file_offset;//current read file data offset
bool g_currect_file_info_change_flag;//current write file data offset has been change need write to flash
bool g_boot_change_flag=0;
/*标示是否有文件被打开，当前文件系统每次只能打开一个文件*/
int g_currect_file_open=1;

static int ssfs_read_fs_boot_section(struct ssfs_boot * sect_fs);
static int ssfs_read_fs_info_section(struct ssfs_info * sect_fs,u32 info_id);
static int ssfs_write_fs_info_section(struct ssfs_info * sect_fs,u32 info_id);
static int ssfs_read_fs_data_section(u8 * sect_fs,u32 section,u32 section_offset,int len);
static int ssfs_write_fs_data_section(u8 * sect_fs,u32 section,u32 section_offset,int len);
int ssfs_file_cd(char * path_name);
static int ssfs_file_find(char * path_name,char *file_name);
extern FILE *fp;
#ifdef BULID_TOOL
/*use in BULID_TOOL*/
int ssfs_alloc_init()
{
	char readdata=0;
	int i;
	//initial file struct ssfs_map->( boot + info) == 0
	for( i=0;i<sizeof(struct ssfs_map);i++)
	{
		fwrite(&readdata, 1, 1, fp);
	}
	g_ssfs_boot = (struct ssfs_boot *)hal_malloc(sizeof(struct ssfs_boot));
	if(g_ssfs_boot == NULL)
		return HAL_FAILURE;	
	
	g_current_sect_folder_fs =  (struct ssfs_info *) hal_malloc(sizeof(struct ssfs_info));
	if(g_current_sect_folder_fs == NULL){
		hal_free(g_ssfs_boot);
		g_ssfs_boot = NULL;
		return HAL_FAILURE;
	}
	
	memset(g_ssfs_boot,0,sizeof(*g_ssfs_boot));
	memset(g_current_sect_folder_fs,0,sizeof(*g_current_sect_folder_fs));
	
	//initial root path
	g_ssfs_boot->valid =BOOT_VALID_FLAG;
	g_ssfs_boot->free_section_list[0].start_section = 1;
	g_ssfs_boot->free_section_list[0].end_section = MAX_FILE_SYSTEM_DATA_SECTION_NUM;
	g_current_sect_folder_fs->valid=BOOT_VALID_FLAG;
	g_current_sect_folder_fs->filename[0]='\\';
	g_current_sect_folder_fs->file_data_section =0;
	g_current_sect_folder_fs->ssfs_flags =SSFS_FLAG_FILE_FOLDER_VALID|SSFS_FLAG_ROOT_DIR;
	g_current_sect_folder_fs->self_section = SSFS_ROOT_INFO_SECTION_ID;

	//os_memcpy(g_current_path ,"\\",2);
	g_currect_file_offset=0;
	g_currect_file_open=0;
	g_parent_sect_dir_fs = NULL;
	//os_memcpy(g_current_sect_folder_fs,&g_ssfs_boot->root_path,sizeof(struct ssfs_info));
	return 0;
}
#endif //BULID_TOOL
/*use in fs*/
int ssfs_init()
{	

	g_ssfs_boot = (struct ssfs_boot *)hal_malloc(sizeof(struct ssfs_boot));
	if(g_ssfs_boot == NULL){
		iot_printf("malloc g_ssfs_boot fail\n");
		return HAL_FAILURE;
	}
	
	g_current_sect_folder_fs =  (struct ssfs_info *) hal_malloc(sizeof(struct ssfs_info));
	if(g_current_sect_folder_fs == NULL){
		iot_printf("malloc sect_folder_fs fail\n");
		hal_free(g_ssfs_boot);
		g_ssfs_boot = NULL;
		return HAL_FAILURE;
	}
	//读取根文件系统信息
	ssfs_read_fs_boot_section(g_ssfs_boot);

	//get the "\" path info
	ssfs_read_fs_info_section(g_current_sect_folder_fs,0);
	if(g_ssfs_boot->valid == BOOT_VALID_FLAG)	{
		//return HAL_SUCCESS;
	}
	else {
		iot_printf("ssfs_init fail valid %x\n",g_ssfs_boot->valid);
		return HAL_FAILURE;
	}
	
	if(g_current_sect_folder_fs->valid == BOOT_VALID_FLAG)	{
		//return HAL_SUCCESS;
	}
	else {
		iot_printf("ssfs_init folder fail %x\n",g_current_sect_folder_fs->valid);
		return HAL_FAILURE;
	}
	//os_memcpy(g_current_path ,"\\",2);
	g_currect_file_offset=0;
	g_currect_file_open=0;
	g_parent_sect_dir_fs = NULL;
	//os_memcpy(g_current_sect_folder_fs,&g_ssfs_boot->root_path,sizeof(struct ssfs_info));
	return HAL_SUCCESS;
}

static int ssfs_flash_write(u32 addr, char * data,int len)
{
	int ret;
	char *flash_cache = (char *)hal_malloc(DEVICE_SECTOR_SIZE);
	
	if(flash_cache==NULL){
		iot_printf("write_fs_info_section malloc flash_cache err\n");
		return HAL_FAILURE;
	}		
	
	//iot_printf("ssfs_flash_write flash_read %x\n",addr&(~(DEVICE_SECTOR_SIZE-1)));
	flash_param_read(addr&(~(DEVICE_SECTOR_SIZE-1)),(u8 *)flash_cache,DEVICE_SECTOR_SIZE);
	memcpy(flash_cache+(addr&(DEVICE_SECTOR_SIZE-1)),data,len);
	
	//iot_printf("ssfs_flash_write flash_param_write %x\n",addr&(~(DEVICE_SECTOR_SIZE-1)));
	ret= flash_param_write(addr&(~(DEVICE_SECTOR_SIZE-1)),(u8 *)flash_cache,DEVICE_SECTOR_SIZE);
	hal_free(flash_cache);

	return ret;
}

static int ssfs_read_fs_boot_section(struct ssfs_boot * sect_fs)
{	
	return flash_param_read(SSFS_BASE_ADDR,(u8 *)sect_fs,MAX_FILE_BOOT_SIZE);
}
static int ssfs_write_fs_boot_section(struct ssfs_boot * sect_fs)
{	
	g_boot_change_flag=0;
	return ssfs_flash_write(SSFS_BASE_ADDR,(char *)sect_fs,MAX_FILE_BOOT_SIZE);
}

static int ssfs_read_fs_info_section(struct ssfs_info * sect_fs,u32 info_id)
{		
	return flash_param_read(SSFS_BASE_ADDR+info_id*MAX_FILE_INFO_SIZE+MAX_FILE_BOOT_SIZE,(u8 *)sect_fs,MAX_FILE_INFO_SIZE);
}
static int ssfs_write_fs_info_section(struct ssfs_info * sect_fs,u32 info_id)
{	
	return ssfs_flash_write(SSFS_BASE_ADDR+info_id*MAX_FILE_INFO_SIZE+MAX_FILE_BOOT_SIZE,(char *)sect_fs,MAX_FILE_INFO_SIZE);
}

static int ssfs_read_fs_data_section(u8 * dbuf,u32 section,u32 section_offset,int len)
{	
	return flash_param_read(SSFS_BASE_ADDR+SSFS_BOOT_INFO_SECTON_SIZE+section*SSFS_FILE_DATA_SECTION_SIZE+section_offset,(u8 *)dbuf,len);
}
static int ssfs_write_fs_data_section(u8 * sbuf,u32 section,u32 section_offset,int len)
{	
	//not need ssfs_flash_write
	return flash_param_write(SSFS_BASE_ADDR+SSFS_BOOT_INFO_SECTON_SIZE+section*SSFS_FILE_DATA_SECTION_SIZE+section_offset,(u8 *)sbuf,len);
}

int ssfs_ls(struct ssfs_info * sect_fs)
{
	int i=0;
	struct ssfs_info * sect_fs_ch;
	sect_fs_ch = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
	if(sect_fs_ch == NULL)
		return HAL_FAILURE;
	
	for(i=0;i<MAX_FILE_LIST;i++){
		if(sect_fs->chlidfile_list[i].ssfs_flags & SSFS_FLAG_VALID){
			//flash_read(SSFS_BASE_ADDR,(char *)sect_fs_ch,MAX_FILE_INFO_SIZE);//FLASH_SUCCESS
			ssfs_read_fs_info_section(sect_fs_ch,sect_fs->chlidfile_list[i].chlidfile_section);//FLASH_SUCCESS
			if(sect_fs_ch->valid == BOOT_VALID_FLAG){
				iot_printf("%s		|%04x|%s|\n",sect_fs_ch->filename,sect_fs_ch->ssfs_flags,((sect_fs_ch->ssfs_flags&SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FOLDER_VALID)?"dir":"file");
			}
		}
	}
	hal_free(sect_fs_ch);
	return HAL_SUCCESS;
}
/*计算文件名称的checksum*/
u16 ssfs_checksum(char * name,int len)
{
	//int len = strlen(name);
	int i;
	u16 csum=0;
	if(len==0)
		len = strlen(name);
	if(len > MAX_FILE_NAME_SIZE)
		len =MAX_FILE_NAME_SIZE;
	for(i=0;i<len;i++){
		csum += (u8)name[i];
	}
	return csum;
}

/*只支持单步进入文件夹*/
int ssfs_cd(char * folder)
{
	return ssfs_file_cd(folder);

}

int ssfs_cat(char * filename)
{
	int ret = HAL_FAILURE;
#if 0
	int i=0;
	struct ssfs_info * sect_fs_ch;
	struct ssfs_info * sect_fs = g_current_sect_folder_fs;
	u16 csum;
	sect_fs_ch = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
	if(sect_fs_ch == NULL)
		return HAL_FAILURE;
	csum = ssfs_checksum(filename,0);
	
	for(i=0;i<MAX_FILE_LIST;i++){
		//is file flag
		if((sect_fs->chlidfile_list[i].ssfs_flags & SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FILE_VALID) {		
			// check sum == 
			if(sect_fs->chlidfile_list[i].checksum == csum){
				ssfs_read_fs_info_section(sect_fs_ch,sect_fs->chlidfile_list[i].chlidfile_section);//FLASH_SUCCESS
				if(sect_fs_ch->valid == BOOT_VALID_FLAG){
					if((memcmp(sect_fs_ch->filename ,filename,strlen(filename))==0) 
						&&(strlen(filename) == strlen((char *)sect_fs_ch->filename))){
						u8 *filedata = (u8 *)hal_malloc(SSFS_READ_FILEDATA_LEN);
						int len = sect_fs_ch->file_len;

						for(len =0;len<sect_fs_ch->file_len; ){
							ssfs_read_fs_data_section(filedata,sect_fs_ch->file_data_section,len,SSFS_READ_FILEDATA_LEN);//FLASH_SUCCESS
							if(len+SSFS_READ_FILEDATA_LEN > sect_fs_ch->file_len){
								filedata[sect_fs_ch->file_len-len]=0;
							}
							iot_printf("%s",filedata);
							len+=SSFS_READ_FILEDATA_LEN;
						}
						//iot_printf("%s\n",sect_fs_ch->filename);
						hal_free(filedata);
						ret = HAL_SUCCESS;
						break;
					}
				}
			}
		}
	}
	
	//checksum
	hal_free(sect_fs_ch);
#else
	char data[33];
	struct ssfs_info * sect_fs ;
	sect_fs = ssfs_file_open(filename,1,0);
	if(sect_fs){
		ret=ssfs_file_read(sect_fs,data,32);
		if(ret>0){
			data[ret]=0;
			iot_printf("%s \n",data);
			ret = HAL_SUCCESS;
		}
		ssfs_file_close(sect_fs);
	}
#endif //
	return ret;
}
int ssfs_alloc_filedata_section()
{
	int i;
	for(i=0;i<MAX_FILE_FREE_INFO_NUM;i++){		
		if(g_ssfs_boot->free_section_list[i].start_section != g_ssfs_boot->free_section_list[i].end_section){
			g_ssfs_boot->free_section_list[i].start_section++;
			g_boot_change_flag = 1;
			return g_ssfs_boot->free_section_list[i].start_section-1;
		}
	}
	return -1;
}
int ssfs_find_new_filelist()
{
	int file_list_id=0;
	for(file_list_id=0;file_list_id<MAX_FILE_LIST;file_list_id++){
		if((g_current_sect_folder_fs->chlidfile_list[file_list_id].ssfs_flags & SSFS_FLAG_VALID)==0){			
			return file_list_id;
		}
	}
	return -1;
}

int ssfs_file_alloc(char * filename,bool file)
{
	int i;
	int new_filedata_sect=0;
	int file_list_id;
	VFSD_TRACE("ssfs_file_alloc %s <%s>\n",filename,file?"file":"dir");
	for(i=1;i<MAX_FILE_INFO_NUM;i++) {
		ssfs_read_fs_info_section(g_current_sect_file_fs,i);//FLASH_SUCCESS
		//find free fs_info
		if(g_current_sect_file_fs->valid != BOOT_VALID_FLAG){
			memset(g_current_sect_file_fs,0,sizeof(struct ssfs_info));
			memcpy(g_current_sect_file_fs->filename,filename,MIN(strlen(filename),MAX_FILE_NAME_SIZE));
			g_current_sect_file_fs->valid=BOOT_VALID_FLAG;
			g_current_sect_file_fs->file_len=0;
			g_current_sect_file_fs->self_section =i;
			g_current_sect_file_fs->checksum=ssfs_checksum(filename,0);
			g_current_sect_file_fs->parent_section = g_current_sect_folder_fs->self_section;
			file_list_id = ssfs_find_new_filelist();
			if(file_list_id == -1)
				return HAL_FAILURE;
			//g_current_sect_file_fs->now_section = i;
			if(file){
				g_current_sect_file_fs->ssfs_flags = SSFS_FLAG_FILE_FILE_VALID;
				//new data section
				new_filedata_sect=ssfs_alloc_filedata_section();
				if(new_filedata_sect == -1)
					return HAL_FAILURE;
				g_current_sect_file_fs->file_data_section = new_filedata_sect;
				g_current_sect_file_fs->file_len = 0;
			}
			else { 
				g_current_sect_file_fs->ssfs_flags = SSFS_FLAG_FILE_FOLDER_VALID;
			}
			VFSD_TRACE("ssfs_file_alloc file_list_id %d new_filedata_sect %d self_section %d\n",file_list_id,new_filedata_sect,i);
			
			//build parent folder info
			g_current_sect_folder_fs->chlidfile_list[file_list_id].ssfs_flags = g_current_sect_file_fs->ssfs_flags;
			g_current_sect_folder_fs->chlidfile_list[file_list_id].checksum = g_current_sect_file_fs->checksum;
			g_current_sect_folder_fs->chlidfile_list[file_list_id].chlidfile_section = i;
			//save change when file_close
			//ssfs_write_fs_info_section(g_current_sect_file_fs,g_current_sect_file_fs->self_section);
			g_currect_file_info_change_flag = 1;
			//save now
			ssfs_write_fs_info_section(g_current_sect_folder_fs,g_current_sect_folder_fs->self_section);
			return HAL_SUCCESS;
		}
	}
	return HAL_FAILURE;
}

void ssfs_file_free_filedata(int data_section,int num)
{
	int i;
	int free_section_id;
	struct ssfs_free_section  * free_section=NULL;
	//g_ssfs_boot
	for(i=0;i<MAX_FILE_FREE_INFO_NUM;i++){
		if(g_ssfs_boot->free_section_list[i].start_section != g_ssfs_boot->free_section_list[i].end_section){
			if(g_ssfs_boot->free_section_list[i].start_section - num == data_section){
				g_ssfs_boot->free_section_list[i].start_section -= num;
				return;
			}
			else {
				if(g_ssfs_boot->free_section_list[i].end_section  == data_section){
					g_ssfs_boot->free_section_list[i].end_section += num;
					return;
				}
			}
		}
		else {
			if(free_section==NULL){
				free_section = &g_ssfs_boot->free_section_list[i];
			}
		}
	}
	//如果释放的section 是一段独立的memory 那么分配一块free_section
	if(free_section){
		free_section->start_section = data_section;
		free_section->end_section = data_section+num;
	}
	else {
		//如果已经没有free section 了，那尝试合并free section
		for(i=0;i<MAX_FILE_FREE_INFO_NUM;i++){
			//
			for(free_section_id=i;free_section_id<MAX_FILE_FREE_INFO_NUM;free_section_id++){
				if(g_ssfs_boot->free_section_list[i].start_section  == g_ssfs_boot->free_section_list[free_section_id].end_section){
					//如果free section 为[ section[free_section_id]->start : section[free_section_id]->end ][ section[i]->start : section[i]->end ]
					g_ssfs_boot->free_section_list[i].start_section = g_ssfs_boot->free_section_list[free_section_id].start_section;
					//释放 free_section_id
					g_ssfs_boot->free_section_list[free_section_id].start_section = g_ssfs_boot->free_section_list[free_section_id].end_section;
					if(free_section==NULL)
						free_section = &g_ssfs_boot->free_section_list[free_section_id];
					goto has_free;
				}
				else {
					if(g_ssfs_boot->free_section_list[free_section_id].start_section  == g_ssfs_boot->free_section_list[i].end_section){
						//如果free section 为[ section[i]->start : section[i]->end ][ section[free_section_id]->start : section[free_section_id]->end ]
						g_ssfs_boot->free_section_list[i].end_section = g_ssfs_boot->free_section_list[free_section_id].end_section;
						//释放 free_section_id
						g_ssfs_boot->free_section_list[free_section_id].start_section = g_ssfs_boot->free_section_list[free_section_id].end_section;
						if(free_section==NULL)
							free_section = &g_ssfs_boot->free_section_list[free_section_id];
						goto has_free;
					}
				}
			}
		}
has_free:
		//分配一块free_section
		if(free_section){
			free_section->start_section = data_section;
			free_section->end_section = data_section+num;
		}
		else {
			//如果还是free_section 不够，MAX_FILE_FREE_INFO_NUM 宏定义的太小，必须增大MAX_FILE_FREE_INFO_NUM
			iot_printf("must add more  MAX_FILE_FREE_INFO_NUM !!!!!!!\n");
		}
	}
	g_boot_change_flag = 1;
}
/*
使用递归方式，如果文件层数太多的时消耗太多memory，
*/
int ssfs_file_subdir(int section)
{
	int file_list_id;
	struct ssfs_info * sect_file_fs = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info ));

	if(sect_file_fs==NULL)
		return HAL_FAILURE;

    // read from flash
	ssfs_read_fs_info_section(sect_file_fs,section);

	//如果是文件夹必须删除文件夹下内容否则不能删除
	if((sect_file_fs->ssfs_flags &SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FOLDER_VALID){		
		for(file_list_id=0;file_list_id<MAX_FILE_LIST;file_list_id++){
			if((sect_file_fs->chlidfile_list[file_list_id].ssfs_flags & SSFS_FLAG_VALID)){
				 ssfs_file_subdir(sect_file_fs->chlidfile_list[file_list_id].chlidfile_section);
			}
		}
	}
	//回收数据section
	if((sect_file_fs->ssfs_flags &SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FILE_VALID)
		ssfs_file_free_filedata(sect_file_fs->file_data_section,1);
	//
	//删除文件
	memset(sect_file_fs,0,MAX_FILE_INFO_SIZE);
	//写入flash
	ssfs_write_fs_info_section(sect_file_fs,section);//FLASH_SUCCESS

	hal_free(sect_file_fs);

	return HAL_SUCCESS;
}
/*删除文件*/
int ssfs_file_free(int force/*if delete dir*/)
{
	int self_section=g_current_sect_file_fs->self_section;
	int file_list_id;
	//struct ssfs_info * sect_file_fs = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info ));

	//如果是文件夹必须删除文件夹下内容否则不能删除
	if((g_current_sect_file_fs->ssfs_flags &SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FOLDER_VALID){		
		for(file_list_id=0;file_list_id<MAX_FILE_LIST;file_list_id++){
			if((g_current_sect_file_fs->chlidfile_list[file_list_id].ssfs_flags & SSFS_FLAG_VALID)){
				if(force){					
				    ssfs_file_subdir(g_current_sect_file_fs->chlidfile_list[file_list_id].chlidfile_section);
				}
				else {
					return HAL_FAILURE;
				}
			}
		}
	}
	//删除父文件夹chlidfile_list 下的内容
	for(file_list_id=0;file_list_id<MAX_FILE_LIST;file_list_id++){
		if((g_current_sect_folder_fs->chlidfile_list[file_list_id].ssfs_flags & SSFS_FLAG_VALID)){
			if( g_current_sect_folder_fs->chlidfile_list[file_list_id].chlidfile_section == self_section){
			 g_current_sect_folder_fs->chlidfile_list[file_list_id].ssfs_flags=0;
			 g_current_sect_folder_fs->chlidfile_list[file_list_id].chlidfile_section=0;
			 g_current_sect_folder_fs->chlidfile_list[file_list_id].checksum=0;
			 break;
			}
		}
	}
	//回收数据section
	if((g_current_sect_file_fs->ssfs_flags &SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FILE_VALID){
		ssfs_file_free_filedata(g_current_sect_file_fs->file_data_section,1);
	}

	//删除文件
	memset(g_current_sect_file_fs,0,MAX_FILE_INFO_SIZE);
	//写入flash
	ssfs_write_fs_info_section(g_current_sect_file_fs,self_section);//FLASH_SUCCESS
	ssfs_write_fs_info_section(g_current_sect_folder_fs,g_current_sect_folder_fs->self_section);
	ssfs_write_fs_boot_section(g_ssfs_boot);//FLASH_SUCCESS

	return HAL_SUCCESS;
}


struct ssfs_info * ssfs_file_find_list(char * filename, u32 name_len)
{
	struct ssfs_info * sect_fs = g_current_sect_file_fs;
	struct ssfs_info * sect_fs_ch;
	int i=0;
	u16 csum;
	/*
	if((memcmp(sect_fs->filename,filename,strlen(filename))==0) 
						&&(name_len == strlen(sect_fs->filename))){
		return sect_fs;
	}*/
	sect_fs_ch = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
	if(sect_fs_ch == NULL)
		return NULL;
	
	csum = ssfs_checksum(filename,name_len);

	for(i=0;i<MAX_FILE_LIST;i++){
		//is file flag
		/*if((sect_fs->chlidfile_list[i].ssfs_flags & SSFS_FLAG_FILE_FOLDER_VALID_MASK)==SSFS_FLAG_FILE_FILE_VALID) */{		
			// check sum == 
			if(sect_fs->chlidfile_list[i].checksum == csum){
				ssfs_read_fs_info_section(sect_fs_ch,sect_fs->chlidfile_list[i].chlidfile_section);//FLASH_SUCCESS
				if(sect_fs_ch->valid == BOOT_VALID_FLAG){
					if((memcmp(sect_fs_ch->filename ,filename,name_len)==0) 
						&&(name_len == strlen((char *)sect_fs_ch->filename))){
						return sect_fs_ch;
					}
				}
			}
		}
	}
	hal_free(sect_fs_ch);

	return NULL;
}

//根据路径查找文件
static int ssfs_file_find(char * path_name,char *file_name)
{
    char   *name;                           // current component name base address
    char   *name_iter = (char *)path_name;  // path name iterator
    u32 name_len;
	struct ssfs_info * sect_fs_ch=NULL;
	void * vde =NULL;
    UINT32 lookup_flags = 0;
    UINT32 lookup_last  = 0;
	
     // get parent dir
    if (*name_iter == '/')  // todo: unicode string proc
    {
        ++name_iter;
        if (*name_iter == 0)
        {
            // looking the root itself
            iot_printf(("looking the root itself \r\n"));

        }
        // start from root
		ssfs_read_fs_info_section(g_current_sect_file_fs,SSFS_ROOT_INFO_SECTION_ID);

        //VFSD_TRACE(("start from root (0x%08lx)\r\n", (UINT32)vde_parent));
    }
    else
    {
        // start from current working dir
		//g_current_sect_file_fs
		memcpy(g_current_sect_file_fs,g_current_sect_folder_fs,MAX_FILE_INFO_SIZE);
       // VFSD_TRACE(("start from pwd (0x%08lx)\r\n", (UINT32)vde_parent));
    }

    if (g_current_sect_file_fs->valid != BOOT_VALID_FLAG)
        return HAL_FAILURE;

    // skip preceding slashes
    while (*name_iter == '/')  // todo: unicode string proc
        ++name_iter;

    if (*name_iter == 0)  // case of "/"
    {
    	return HAL_SUCCESS;
    }
	
	
	// iterate through each component in the specified path string
	while (1)
	{
		// prepare next component name
		name = name_iter;
		while ((*name_iter) && (*name_iter != '/'))  // todo: unicode string proc
			++name_iter;
		name_len = (UINT32)(name_iter - name);

		// now we stop for either encounting null-sz or '/'
		//	- if it's a null-sz, the name is either empty or a name without trailing slash
		//	- if it's '/' + non-sz, the name is not empty
		//	- if it's '/' + sz, the name is with trailing slash which denotes to lookup a folder
		if (*name_iter == 0x00)  // todo: unicode string proc
		{
			lookup_last = 1;
		}
		else
		{
			while (*name_iter == '/')  // todo: unicode string proc
				++name_iter;

			if (*name_iter == 0x00)  // todo: unicode string proc
			{
				lookup_last = 1;
				lookup_flags |= NDSVFS_LOOKUP_DIR;
			}
		}

		if (name_len > 0)
		{
			if (name[0] == '.')
			{
				// root dir is special that it might not have '.' and '..' enries
				if (name_len == 1)
				{
					// current dir
					vde = g_current_sect_file_fs;
					goto _pass_over;
				}
				else if (name_len == 2)
				{
						//返回上一级目录命令
						if ((name[1] == '.') && ((g_current_sect_file_fs->ssfs_flags & SSFS_FLAG_ROOT_DIR) != SSFS_FLAG_ROOT_DIR))
						{
							//如果当前目录不是 root 目录
							if((g_current_sect_file_fs->ssfs_flags & SSFS_FLAG_ROOT_DIR) != SSFS_FLAG_ROOT_DIR){
								//如果当前g_parent_sect_dir_fs 有效，那直接使用
								if(g_parent_sect_dir_fs &&(g_parent_sect_dir_fs->self_section == g_current_sect_file_fs->parent_section)){
									//修改上层目录为当前目录，
									sect_fs_ch = g_current_sect_file_fs;
									g_current_sect_file_fs = g_parent_sect_dir_fs;
									g_parent_sect_dir_fs = sect_fs_ch;
								}
								else {
									//如果当前g_parent_sect_dir_fs 无效 读取上层目录，到当前目录，
									ssfs_read_fs_info_section(g_current_sect_file_fs,g_current_sect_file_fs->parent_section);
									//如果父目录是无效目录，那文件系统已经出错
									if(g_current_sect_file_fs->valid != BOOT_VALID_FLAG){
										vde = NULL;
										goto _pass_over;
									}
								}

								//如果更新之后的当前目录不是顶层目录
								if(!lookup_last){
									if((g_current_sect_file_fs->ssfs_flags & SSFS_FLAG_ROOT_DIR) != SSFS_FLAG_ROOT_DIR){
										//为父目录分配内存
										if(g_parent_sect_dir_fs == NULL)
											g_parent_sect_dir_fs=(struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
										if(g_parent_sect_dir_fs == NULL)
											return HAL_FAILURE;
										//读取父目录信息
										ssfs_read_fs_info_section(g_parent_sect_dir_fs,g_current_sect_file_fs->parent_section);
							
									}
									else {
										//如果已经是root 目录，没有父目录
										hal_free(g_parent_sect_dir_fs);
										g_parent_sect_dir_fs=NULL;
									}									
								}
								//表示已经找到目录
								vde = g_current_sect_file_fs;
								goto _pass_over;
							}
							else {
								//如果当前目录是 root 目录直接报错
								vde = NULL;
								goto _pass_over;
							}
						}
					}
			}
            

			// convert name to fs-specific file name for path lookup
			sect_fs_ch = ssfs_file_find_list(name,name_len);
			// lookup the name from file system layer
			if(sect_fs_ch){
				if(g_parent_sect_dir_fs){
					hal_free(g_parent_sect_dir_fs);
					g_parent_sect_dir_fs = NULL;
				}
				g_parent_sect_dir_fs= g_current_sect_file_fs;
				g_current_sect_file_fs = sect_fs_ch;
				sect_fs_ch = NULL;
				// current dir
				vde = g_current_sect_file_fs;
				goto _pass_over;
			}
			else {
				//if not find, check if we just not find file , we find dir						
				//while ((*name_iter) && (*name_iter != '/'))  {// todo: unicode string proc
				//	++name_iter;
				//}
			    if (*name_iter == 0x00)  // todo: unicode string proc
			    {
			    	//
					sect_fs_ch = g_parent_sect_dir_fs;
					g_parent_sect_dir_fs= g_current_sect_file_fs;
					//if file is in the root g_parent_sect_dir_fs not malloc ,g_current_sect_file_fs will == NULL
					g_current_sect_file_fs = sect_fs_ch;
					memcpy(file_name,name,name_len);
					file_name[name_len]=0;
					VFSD_TRACE(("we find last dir!\r\n"));
			    	//if we find last dir
			    	return HAL_DIR_FIND_SUCCESS;
			    }
				else {
					//dir fail
				}
			}
		}

_pass_over:
		if (vde != HAL_NULL)
		{
			if (lookup_last)
			{
				memcpy(file_name,name,name_len);
				file_name[name_len]=0;
				//VFSD_TRACE("path lookup last component )\r\n");
				return HAL_SUCCESS;
			}
			else
			{
				//VFSD_TRACE(("path lookup component vde \r\n"));
				vde = HAL_NULL;
			}
		}
		else
		{
			// subdir not found
			VFSD_TRACE(("path component not found!\r\n"));
			break;
		}
	}

	if(g_parent_sect_dir_fs){
		hal_free(g_parent_sect_dir_fs);
		g_parent_sect_dir_fs = NULL;
	}
	return HAL_FAILURE;
}
/*进入文件夹命令*/
int ssfs_file_cd(char * path_name)
{
	int ret ;
	char  file_name[MAX_FILE_NAME_SIZE];
	
	if(g_current_sect_file_fs==NULL)
	g_current_sect_file_fs = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
	if(g_current_sect_file_fs == NULL)
		return HAL_FAILURE;

	ret = ssfs_file_find(path_name,file_name);
	if(ret == HAL_SUCCESS)
	{
		//如果查找到的是文件而不是文件夹，返回错误
		if((g_current_sect_file_fs->ssfs_flags & SSFS_FLAG_FILE_FOLDER_VALID_MASK ) ==SSFS_FLAG_FILE_FOLDER_VALID){
			if(g_current_sect_folder_fs){
				hal_free(g_current_sect_folder_fs);
				g_current_sect_folder_fs = NULL;
			}
			g_current_sect_folder_fs = g_current_sect_file_fs;
			g_current_sect_file_fs = NULL;
		}
		else {
			ret = HAL_FAILURE;
		}
	}
	return ret;
}
//just can open one file the same time;
struct ssfs_info * ssfs_file_open(char * path_name,bool b_file,bool b_add)
{
	int ret ;
	char  file_name[MAX_FILE_NAME_SIZE];
	
	//if ssfs not initlial
	if((g_ssfs_boot==NULL)||(g_ssfs_boot->valid != BOOT_VALID_FLAG)) {
		return HAL_NULL;
	}
	
	VFSD_TRACE("ssfs_file_open  %s b_file %d\n",path_name,b_file);
	if(g_currect_file_open){
		iot_printf("have one file opened\n");
		return HAL_NULL;
	}
	if(g_current_sect_file_fs==NULL){
		g_current_sect_file_fs = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
		if(g_current_sect_file_fs == NULL)
			return HAL_NULL;
	}
	//根据路径查找文件
	ret = ssfs_file_find(path_name,file_name);
	if(g_parent_sect_dir_fs==NULL){
		iot_printf("ssfs_file_open error parent=NULL!!(%s)\n",path_name);
		hal_free(g_current_sect_file_fs);
		return HAL_NULL;
	}
	//will set 1, at ssfs_file_alloc/ssfs_file_write
	g_currect_file_info_change_flag = 0;

	if(ret == HAL_DIR_FIND_SUCCESS){
		
		VFSD_TRACE("ssfs_file_open find sub dir ,not find file,need alloc file %s,parent dir %s\n",file_name,g_parent_sect_dir_fs->filename);
		memcpy(g_current_sect_folder_fs,g_parent_sect_dir_fs,MAX_FILE_INFO_SIZE);
		//if file is in the root path current == NULL
		if(g_current_sect_file_fs==NULL)	{				
			g_current_sect_file_fs = g_parent_sect_dir_fs;
		}
		else {
			hal_free(g_parent_sect_dir_fs);
		}		
		g_parent_sect_dir_fs = NULL;
		//if not have file_name add new  
		if(b_add){
			//为文件分配 info section，及data section
			if(ssfs_file_alloc(file_name,b_file)==HAL_FAILURE){
				iot_printf("ssfs_file_alloc error !\n");
				return HAL_NULL;
			}
		}
		else {
			return HAL_NULL;
		}
	}
	//if we find last dir
	else if(ret == HAL_SUCCESS){
		VFSD_TRACE("ssfs_file_open find file %s\n",file_name);
		//将父目录做为当前目录
		memcpy(g_current_sect_folder_fs,g_parent_sect_dir_fs,MAX_FILE_INFO_SIZE);
		hal_free(g_parent_sect_dir_fs);
		g_parent_sect_dir_fs = NULL;				
	}
	else {
		VFSD_TRACE("ssfs_file_open can not find file %s err\n",file_name);
		return HAL_NULL;
	}
	g_currect_file_open++;
	g_currect_file_offset = 0;
	return g_current_sect_file_fs;
}

/*关闭文件命令*/
int ssfs_file_close(struct ssfs_info * sfile)
{
	if(sfile==NULL)
		return HAL_FAILURE;
	VFSD_TRACE("ssfs_file_close  %s\n",sfile->filename);
	if(g_currect_file_open==0)
		return HAL_FAILURE;
	if(g_current_sect_file_fs != sfile)
		return HAL_FAILURE;

	if(g_currect_file_info_change_flag){
		ssfs_write_fs_info_section(g_current_sect_file_fs,g_current_sect_file_fs->self_section);
	}
	if(g_boot_change_flag){
		g_boot_change_flag = 0;
		ssfs_write_fs_boot_section(g_ssfs_boot);
	}
	g_currect_file_open--;
	g_currect_file_offset = 0;
	if(g_current_sect_file_fs)
		hal_free(g_current_sect_file_fs);
	
	if(g_parent_sect_dir_fs){
		hal_free(g_parent_sect_dir_fs);
		g_parent_sect_dir_fs = NULL;
	}
	g_current_sect_file_fs = NULL;

	return HAL_SUCCESS;
}
/*
delete file
b_force: if folder, set b_force =1 ,will delete file end folder
		 if folder, set b_force =0 && have file in folder, return HAL_FAILURE
		 if file b_force not used
		 文件每层删除需要消耗256byte memory；所以最好不要使用整个删除文件夹
*/
int ssfs_file_delete(char * path_name,bool b_force)
{	
	int ret ;
	char file_name[MAX_FILE_NAME_SIZE];
	
	VFSD_TRACE("ssfs_file_delete  %s\n",path_name);
	//如果已经有文件打开禁止删除
	if(g_currect_file_open){
		iot_printf("have one file opened\n");
		return HAL_FAILURE;
	}
	//分配内存
	if(g_current_sect_file_fs==NULL){
		g_current_sect_file_fs = (struct ssfs_info *)hal_malloc(sizeof(struct ssfs_info));
		if(g_current_sect_file_fs == NULL)
			return HAL_FAILURE;
	}
	//查找文件
	ret = ssfs_file_find(path_name,file_name);
	if(g_parent_sect_dir_fs==NULL){
		iot_printf("ssfs_file_open error parent=NULL!!\n");
		hal_free(g_current_sect_file_fs);
		return HAL_FAILURE;
	}
	if(ret == HAL_SUCCESS){
		memcpy(g_current_sect_folder_fs,g_parent_sect_dir_fs,MAX_FILE_INFO_SIZE);
		ret = ssfs_file_free(b_force);
		if(ret != HAL_SUCCESS){
			iot_printf("ssfs_file_free error!!\n");
			goto __ret; 
		}
	}
	else {
		ret= HAL_FAILURE;
	}
	VFSD_TRACE("ssfs_file_delete  %s successful \n",path_name);

__ret:
	if(g_current_sect_file_fs)
		hal_free(g_current_sect_file_fs);
	
	if(g_parent_sect_dir_fs){
		hal_free(g_parent_sect_dir_fs);
		g_parent_sect_dir_fs = NULL;
	}
	g_current_sect_file_fs = NULL;
	return ret;
}

/*读文件命令*/
int ssfs_file_read(struct ssfs_info * sfile,char* buf, size_t size)
{
	if(sfile != g_current_sect_file_fs){
		return -1;
	}
	
	if(g_currect_file_offset+size > g_current_sect_file_fs->file_len){
		size =  g_current_sect_file_fs->file_len - g_currect_file_offset;
	}
	
	if(ssfs_read_fs_data_section((u8 *)buf,g_current_sect_file_fs->file_data_section,g_currect_file_offset,size)!= FLASH_SUCCESS)		
		return -1;
	
	g_currect_file_offset+=size;

	return size;
}

/*设置file 内容指针到指定位置*/
int ssfs_file_feek(char * filename, size_t offset, int flag)
{	
	if(strcmp((char *)g_current_sect_file_fs->filename,filename)){
		return -1;
	}

	if(flag == SSFS_SEEK_END){
		g_currect_file_offset = g_current_sect_file_fs->file_len;
	}
	else if(flag == SSFS_SEEK_SET){
		g_currect_file_offset = offset;
	}
	return g_currect_file_offset;
}

/*截断文件大小到指定大小*/
int ssfs_file_cut(char * filename, size_t len)
{	
	if(strcmp((char *)g_current_sect_file_fs->filename,filename)){
		return -1;
	}
	g_current_sect_file_fs->file_len = len;
	return len;
}

/*截断文件大小到指定大小*/
int ssfs_file_len(struct ssfs_info * sfile)
{	
    UNUSED_ARG(sfile);
	return g_current_sect_file_fs->file_len;
}

/*
the max new file size is 4K byte SSFS_FILE_MAX_SIZE , 
the initial fs build by atbm_fs_tool  not limit to 4k,
not support data change,just support add
文件只能重写，不能修改
写的时候只能从文件0地址开始写，而且必须一次写入
如果需要添加和需要改功能，请将ssfs_write_fs_data_section中的函数改成ssfs_flash_write
*/
int ssfs_file_write(struct ssfs_info * sfile,char *buf, size_t size)
{	
	//VFSD_TRACE("ssfs_file_write  %s size %d file_data_section %d g_currect_file_offset %d\n",filename,size,g_current_sect_file_fs->file_data_section,g_currect_file_offset);
	if(g_current_sect_file_fs!=sfile){
		return -1;
	}
#ifndef BULID_TOOL
	if(size+g_currect_file_offset > SSFS_FILE_MAX_SIZE){
		return -2;
	}
#endif //BULID_TOOL
	if(ssfs_write_fs_data_section((u8 *)buf,g_current_sect_file_fs->file_data_section,g_currect_file_offset,size)!= FLASH_SUCCESS)		
		return -3;
	g_currect_file_offset += size;
	//如果大于长度是添加，小于是修改长度不变
	if(g_currect_file_offset > g_current_sect_file_fs->file_len){
		g_currect_file_info_change_flag = 1;
#ifdef BULID_TOOL
#define SSFS_ALIGN(a) (((a)+SSFS_FILE_MAX_SIZE-1)/SSFS_FILE_MAX_SIZE)
		//如果data需要使用另一块section，那分配一块section
		//只能在 atbm_fs_tool 下使用，因为atbm_fs_tool时file 的写入时顺序的，
		//file_len == 0 时因为已经分配一块memory，所以不需要重复分配
		if(g_current_sect_file_fs->file_len){
			if(SSFS_ALIGN(g_currect_file_offset) > SSFS_ALIGN(g_current_sect_file_fs->file_len) ){
				ssfs_alloc_filedata_section();
			}
		}
#endif //BULID_TOOL
		g_current_sect_file_fs->file_len = g_currect_file_offset;
	}
	return HAL_SUCCESS;
}

#ifdef BULID_TOOL
 void AT_SSFS_ECHO(char *pLine);
void ssfs_test()
{	
		char * buf[128];
	    struct ssfs_info * s_file;
		{
			iot_printf("**************************start*************************************\n");
			ssfs_cd("/");
			iot_printf("=============================>cd \\ \n ls \n");
			ssfs_ls(g_current_sect_folder_fs);
			//AT_SSFS_ECHO("add.txt aaaaaa");
			ssfs_cat("aaaa.txt");
			ssfs_ls(g_current_sect_folder_fs);
			iot_printf("=============================>cd \\test2 \n ls \n");
			ssfs_cd("test2");
			ssfs_ls(g_current_sect_folder_fs);
			iot_printf("=============================>cd \\test2\\test3 \n ls \n");
			ssfs_cd("test3");
			ssfs_ls(g_current_sect_folder_fs);
			iot_printf("=============================>cd \\test2\\test4 \n ls \n");
			ssfs_cd("test4");
			ssfs_ls(g_current_sect_folder_fs);
			iot_printf("=============================>cd ../../test3-2 \n ls \n");
			ssfs_cd("../../test3-2");
			ssfs_ls(g_current_sect_folder_fs);
			
			//添加目录
			iot_printf("=============================>添加目录 \n");
			s_file = ssfs_file_open("/test2/test3-2/new1",0,1);
			ssfs_file_close(s_file);
			//添加文件
			iot_printf("=============================>添加文件 \n");
			s_file=ssfs_file_open("/test2/test3-2/new1/new1.txt",1,1);
			ssfs_file_write(s_file,"test1+++test2+++", 16);
			ssfs_file_close(s_file);
			iot_printf("=============================>添加文件 \n");
			s_file=ssfs_file_open("/test2/test3-2/new1/new2.txt",1,1);
			ssfs_file_write(s_file,"test1+++new2+++", 16);
			ssfs_file_close(s_file);
			iot_printf("=============================>添加文件 \n");
			s_file=ssfs_file_open("/test2/test3-2/new1-1.txt",1,1);
			ssfs_file_write(s_file,"test1+++new1-1+++", 16);
			ssfs_file_close(s_file);
			iot_printf("=============================>添加文件 \n");
			s_file=ssfs_file_open("/test2/test3-2/new1-2.txt",1,1);
			ssfs_file_write(s_file,"test1+++new1-1+++", 16);
			ssfs_file_close(s_file);
			//测试
			iot_printf("=============================>测试添加文件 \n");
			ssfs_cd("/test2/test3-2/");
			iot_printf("=============================>ls /test2/test3-2/ \n");
			ssfs_ls(g_current_sect_folder_fs);
			iot_printf("=============================>ls /test2/test3-2/new1/ \n");
			ssfs_cd("/test2/test3-2/new1/");
			ssfs_ls(g_current_sect_folder_fs);
			iot_printf("=============================>cat /test2/test3-2/new1/new1.txt \n");
			ssfs_cat("new1.txt");
			//删除目录
			ssfs_file_delete("/test2/test3-2/new1-2.txt",0);
			ssfs_file_delete("/test2/test3-2/new1-1.txt",0);
			ssfs_cd("/test2/test3-2/");
			ssfs_ls(g_current_sect_folder_fs);

			//删除文件
			ssfs_file_delete("/test2/test3-2/",0);
			ssfs_cd("/test2/");
			ssfs_ls(g_current_sect_folder_fs);
			ssfs_file_delete("/test2/test3-2/",1);
			ssfs_cd("/test2/");
			ssfs_ls(g_current_sect_folder_fs);

			//添加目录
			iot_printf("=============================>添加目录 \n");
			s_file = ssfs_file_open("/test2/test3-2/",0,1);
			ssfs_file_close(s_file);
			s_file = ssfs_file_open("/test2/test3-2/new1",0,1);
			ssfs_file_close(s_file);
			//添加文件
			iot_printf("=============================>添加文件 \n");
			s_file=ssfs_file_open("/test2/test3-2/3-2-a.txt",1,1);
			ssfs_file_write(s_file,"test1+++3-2-a+++", 16);
			ssfs_file_close(s_file);
		}
}
#endif //BULID_TOOL


FLASH_FUNC void AT_SSFS_LS(char *pLine)
{	
    UNUSED_ARG(pLine);
	if(ssfs_ls(g_current_sect_folder_fs)==HAL_FAILURE){
		iot_printf("+error\n");
	}
	iot_printf("\n");
}

FLASH_FUNC void AT_SSFS_CD(char *pLine)
{		
	char *str = CmdLine_GetToken(&pLine);
	if(ssfs_cd(str)!=HAL_SUCCESS){
		iot_printf("+error\n");
	}	
	iot_printf("\n");
}

FLASH_FUNC void AT_SSFS_CAT(char *pLine)
{		
	char *str = CmdLine_GetToken(&pLine);
	if(ssfs_cat(str)!=HAL_SUCCESS){
		iot_printf("+error\n");
	}	
	iot_printf("\n");
}

FLASH_FUNC void AT_SSFS_ECHO(char *pLine)
{		
	char *file_name = CmdLine_GetToken(&pLine);
	char *file_data = CmdLine_GetToken_String(&pLine);
	if((file_name)&&file_data){
	    struct ssfs_info * s_file;
		s_file=ssfs_file_open(file_name,1,1);
		if(s_file==NULL){
			iot_printf("+error\n");
			return;
		}
		iot_printf("open file %s ok\n",file_name);
		if(ssfs_file_write(s_file,file_data, strlen(file_data))==HAL_FAILURE){
			iot_printf("+error\n");
			return;
		}
		iot_printf("write file  ok\n");
		ssfs_file_close(s_file);
	}
	iot_printf("\n");
}

FLASH_FUNC void AT_SSFS_RM(char *pLine)
{		
	char *file_name = CmdLine_GetToken(&pLine);
	if(file_name){
		if(ssfs_file_delete(file_name,0)!=HAL_SUCCESS){
			iot_printf("+error\n");
		}
	}
	iot_printf("\n");
}

struct cli_cmd_struct ATCommands_filesystem[] =
{
	{.cmd ="ls",			.fn = AT_SSFS_LS,			 .next = (void*)0},
	{.cmd ="cd",			.fn = AT_SSFS_CD,			 .next = (void*)0},
	{.cmd ="cat",			.fn = AT_SSFS_CAT,			 .next = (void*)0},
	{.cmd ="echo",			.fn = AT_SSFS_ECHO,			 .next = (void*)0},
	{.cmd ="rm",			.fn = AT_SSFS_RM, 		 .next = (void*)0},
	
};
FLASH_FUNC void ATCmd_init_ssfs(void)
{
	ssfs_init();
	cli_add_cmds(ATCommands_filesystem,sizeof(ATCommands_filesystem)/sizeof(ATCommands_filesystem[0])); 
}
