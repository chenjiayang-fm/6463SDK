#ifndef ATBM_SSFS_H
#define ATBM_SSFS_H


#define SSFS_SEEK_END    1
#define SSFS_SEEK_SET    0

int ssfs_file_feek(char * filename, size_t offset, int flag);
int ssfs_alloc_init();
struct ssfs_info * ssfs_file_open(char * path_name,bool b_file,bool b_add);
int ssfs_file_close(struct ssfs_info * sfile);
int ssfs_file_delete(char * path_name,bool b_force);
int ssfs_cd(char * folder);
int ssfs_file_read(struct ssfs_info * sfile,char * buf, size_t size);
int ssfs_file_write(struct ssfs_info * sfile,char *buf, size_t size);
int ssfs_file_len(struct ssfs_info * sfile);

#endif  //ATBM_SSFS_H
