#ifndef ATBMCONN_H_
#define ATBMCONN_H_


#define ATBM_CONN_MAX_TIME			10
#ifdef CONFIG_8266_AT_CMD
#define ATBM_CONN_MAX_CNT			5
#else
#define ATBM_CONN_MAX_CNT			4
#endif
#define ATBM_SERVER_MAX_CNT			4
#ifdef CONFIG_SPI_SLAVE_FUNC
#define ATBM_CONN_RCV_SIZE  		2500 //125 * 4 = 500  * 5
#else
#define ATBM_CONN_RCV_SIZE  		2048
#endif

#define ATBM_CONN_SEND_SIZE 		2048



typedef void (* atbmconn_connect_callback)(void *arg);
typedef void (* atbmconn_disconnect_callback)(void *arg, int needfree);
typedef void (* atbmconn_reconnect_callback)(void *arg, int err);
typedef void (* atbmconn_recv_callback)(void *arg, char *pdata, unsigned short len);
typedef void (* atbmconn_sent_callback)(int sendok);


/** Protocol family and type of the atbmconn */
enum atbmconn_type {
    ATBMCONN_INVALID    = 0,
    /* ATBMCONN_TCP Group */
    ATBMCONN_TCP        = 0x10,
    /* ATBMCONN_UDP Group */
    ATBMCONN_UDP        = 0x20,
    ATBMCONN_SSL		= 0x40,
};
enum cip_mode_type{
	CIP_MODE_NORMAL = 0,
	CIP_MODE_PASSTHROUGH = 1,
	CIP_MODE_PASSTHROUGH_PRE = 2,
};
struct atbmlink_ATCmdInfo {
	enum atbmconn_type type;
	int linkId;
	int remote_port;
	uint32 remote_ip;
    int local_port;	
};

struct atbmlink {
	enum atbmconn_type type;
	int remote_port;
	uint32 remote_ip;
	int socket_num;
    int local_port;	
	int client_server_flag;
	void *reverse;
};

struct atbmconn {
    /** type of the atbmconn (TCP, UDP) */
    enum atbmconn_type type;
    int socket_num;
	int client_cnt;
    int local_port;	
	int server_conn;
    uint32 local_ip;
	atbmconn_connect_callback connect_callback;
	atbmconn_disconnect_callback disconnect_callback;
    atbmconn_recv_callback recv_callback;
};

void atbmconn_regist_recv_cb(struct atbmconn *atbmconn, atbmconn_recv_callback recv_cb);
void atbmconn_regist_connect_cb(struct atbmconn *atbmconn, atbmconn_connect_callback connect_cb);
void atbmconn_regist_disconnect_cb(struct atbmconn *atbmconn, atbmconn_disconnect_callback disconnect_cb);
int atbmconn_max_conn_set(int max_conn);
int atbmconn_max_conn_get(void);
int atbmconn_through_mode_set(bool on);
struct atbmconn *atbmconn_create_server(enum atbmconn_type type, int port, int linkId, u32 remote_ip, int remote_port);
int atbmconn_close_server(struct atbmconn *atbmconn, int port);
void atbmconn_close_all_server(void);
struct atbmconn *atbmconn_connect(u32 addr, int port, int linkId, int *result);
void atbmconn_disconnect(struct atbmconn *atbmconn, int linkId);
void atbmconn_disconnect_pre(struct atbmconn *atbmconn, int linkId);
int atbmconn_send(int linkId, char *pdata, u16 len);
struct atbmlink *atbmconn_link_status(int linkId);
int atbmconn_get_link_id(struct atbmlink *atbmlink);
void atbmconn_wait_recv_thread_exit(void);
int atbmconn_select_send(int linkId,char *pdata, u16 len);

struct TCP_RECV_BUFFER_S{
	u32_t  recvMode;
	uint8  *recv_buffer[ATBM_CONN_MAX_CNT];	
	uint16 putLen[ATBM_CONN_MAX_CNT];
	hal_mutex_t  recv_buf_mutex;
};

#endif

