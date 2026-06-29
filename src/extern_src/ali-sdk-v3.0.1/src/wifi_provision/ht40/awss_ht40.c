/*
 * Copyright (C) 2015-2018 Alibaba Group Holding Limited
 */

#include "wifi_provision_internal.h"
#ifdef  AWSS_SUPPORT_HT40
 
#if defined(__cplusplus)  /* If this is a C++ compiler, use C linkage */
extern "C"
{
#endif
extern int more_scan_time_flag; 


/**************************************************
addition code for score statics, may improve the smartconfig.
it is pure extend code without imairment., can be  commnet
**************************************************/
//max 128 data, will sort and find the maximum score.
struct ht40_smt_data
{
   unsigned short rdata[4];
   unsigned short rdata_score[4];
};
static struct ht40_smt_data ht40_data[128];   

static unsigned short ht40_data_back[128];   

static int debug_counter = 0;

void ht40_dump_data(void)
{
	uint8_t tods = 0;
	unsigned char u8idx = 0;
	for(u8idx = 0; u8idx< 32; u8idx++)
	{
		iot_printf("%02x ", 	(0x7f&pkg_len(u8idx)));
	}
	iot_printf("\n");
	tods = 1;
	for(u8idx = 0; u8idx< 32; u8idx++)
	{
			iot_printf("%02x ",	(0x7f&pkg_len(u8idx)));
	}
	iot_printf("\n");

}

void ht40_set_backed_data(void)
{
	uint8_t tods = 1;
	unsigned char u8idx = 0;
		for(u8idx = 0; u8idx< 128; u8idx++)
		{
		pkg_len(u8idx) =  ht40_data_back[u8idx];
		}

}

void sort_and_set_data(unsigned char high_score)
{
	unsigned char u8idx = 0;
	unsigned short u8iter = 0;
	unsigned short tmp_data = 0;
	unsigned short tmp_score = 0;
	uint8_t tods = 1;

	for(u8idx = 0; u8idx< 128; u8idx++)
	{
		for(u8iter = 1; u8iter < 4; u8iter++)
		{
			if(ht40_data[u8idx].rdata_score[0] < ht40_data[u8idx].rdata_score[u8iter])  //swap for the max score data
			{
				tmp_data = ht40_data[u8idx].rdata[0];
				tmp_score = ht40_data[u8idx].rdata_score[0];
				ht40_data[u8idx].rdata[0] =ht40_data[u8idx].rdata[u8iter];
				ht40_data[u8idx].rdata_score[0] = ht40_data[u8idx].rdata_score[u8iter];
				ht40_data[u8idx].rdata[u8iter] = tmp_data;
				ht40_data[u8idx].rdata_score[u8iter] = tmp_score;
			}
		}
		if((ht40_data[u8idx].rdata[0] == 0)&&(u8idx >10))  //no data any more.
			break;
	}
	
	//try find the best length.
	for(u8idx = 0; u8idx< 128; u8idx++)
	{
		if((ht40_data[u8idx].rdata[0] == 0)&&(u8idx >10))  //no data any more.
			break;	 	
		
		 ht40_data_back[u8idx] = pkg_len(u8idx);
   if(high_score)  //find score higher obviously length
   	{
          if(ht40_data[u8idx].rdata_score[0] > (ht40_data[u8idx].rdata_score[1] * 2 ))
          {		 
		 		 pkg_len(u8idx) = ht40_data[u8idx].rdata[0];
          }
   	}else
   		{
   		pkg_len(u8idx) = ht40_data[u8idx].rdata[0];
   		}

	#if 0  //debug info
		printf("index:%d ",u8idx);
		for(u8iter =0; u8iter < 4; u8iter++)
		{
			printf("%02x_%d ",ht40_data[u8idx].rdata[u8iter], 	ht40_data[u8idx].rdata_score[u8iter]);		
		}
		printf("\n");
	#endif
	}

}

void put_data_for_sort(unsigned char index, unsigned char len, unsigned char socore)
{
	unsigned char u8iter = 0;
	//printf("index:%d\n", index);
	//try find the same length.
	if(index >127)
		return;
	for(u8iter =0; u8iter < 4; u8iter++)
	{
		if(len == ht40_data[index].rdata[u8iter])
		{
			ht40_data[index].rdata_score[u8iter] += socore;
			return;
		}
		//if data zero, try set data.
		if(ht40_data[index].rdata[u8iter] == 0)
		{
			ht40_data[index].rdata[u8iter]= len;
			ht40_data[index].rdata_score[u8iter] += socore;
			return;
		}
	}
}


//end of additional code 
/*******************************************************/


void HAL_Awss_Rx_handerHT40(short len, int channel,  char rssi,unsigned char * machdr);
/*  Variable
 *  Qos: 2Byte
 *  auth offset: 36 44 52 56
 *  group frame: 4e0 3e1~3e7
 */
uint8_t ht40_hint_frame_cnt[64];
uint16_t ht40_filter;
signed char ht40_rssi_low, ht40_rssi_high;
#define ht40_rssi_range         (15)    /* suggested by Fuzhibo */
/* for ios: start frame interval is 20/100 ms */
#define HIT_FRAME_PER_CHANNEL   (3)

#define IEEE80211_MIN_HDRLEN    (24)
int ht40_hint_frame_done = 0;
uint32_t ht40_timestamp;
uint8_t ht40_channel[ZC_MAX_CHANNEL + 1];
uint16_t ht40_channel_filter[ZC_MAX_CHANNEL + 1];
uint8_t ht40_state;
int  hint_total_counter = 0;

static uint16_t ht40_filter_ops[2];
static int filter_check_done = 0;
FLASH_FUNC int ht40_init(void)
{
    ht40_state = 0;
    ht40_filter = 0;
    ht40_rssi_low = 0;
    ht40_rssi_high = 0;
    ht40_timestamp = 0;
    memset(ht40_channel, 0, sizeof(ht40_channel));
    memset(ht40_channel_filter, 0, sizeof(ht40_channel_filter));
    memset(ht40_hint_frame_cnt, 0, sizeof(ht40_hint_frame_cnt));
	 memset(ht40_filter_ops, 0, sizeof(ht40_filter_ops));
	 filter_check_done = 0;
	  memset(ht40_data, 0, sizeof(ht40_data));

	hint_total_counter = 0;

	 
	iot_printf("ht40_init\n");
	IOT_SetLogLevel(IOT_LOG_DEBUG);
	ht40_smartconfig_set_rx_cb(HAL_Awss_Rx_handerHT40);

    return 0;
}

FLASH_FUNC int ht40_lock_channel(uint8_t channel, uint16_t filter)
{
    if (channel < 1 || channel > 14)
        return 0;

    if (!ht40_channel[channel]) {  // replace when 0
        ht40_channel[channel] ++;
        ht40_channel_filter[channel] = filter;
    } else if (filter == ht40_channel_filter[channel]) {
        ht40_channel[channel] ++;  /* increase */
    } else {
        ht40_channel[channel] --;  /* decrease */
    }

    if (ht40_channel[channel] >= HIT_FRAME_PER_CHANNEL)
        return 1;

    return 0;
}

int ht40_scanning_hint_frame(uint16_t filter, signed char rssi, uint32_t length, uint8_t channel)
{
    uint8_t channel_locked = 0, next_loop = 0;
    int hint_pos = -1;
    int tods = 1;
    int i, j, k;
	int sync_thresh = 1;

    if (ht40_state != STATE_CHN_SCANNING)
        return -1;	
 
   // iot_printf("ht40_state :%d length %d\n", ht40_state,length);
    /* range check, max: 0x4e0 + tkip + qos, min: 0x3e0 + open */
    if (length > START_FRAME + zconfig_fixed_offset[2][0] + 2 ||
        length <= GROUP_FRAME + zconfig_fixed_offset[0][0]) {
        return -1;
    }

    for (i = 1; i >= 0; i--) //Qos or not
        for (j = 3; j >= 0; j--) //auth type, without open
            for (k = 0; k < 8; k++) {//group frame
                if (zconfig_hint_frame[k] + zconfig_fixed_offset[j][0] + i * 2 == length) {
                    hint_pos = i * 32 + j * 8 + k;
					more_scan_time_flag = 1; //add more scan time
#if 1
                   // iot_printf("\r\nfilter:%x, rssi:%d, len:%d, Qos:%d, auth:%d, group:%d, %s\r\n",
                   //           filter, rssi, length, i, j, k,
                   //           next_loop ? "DUP" : "");
#endif
				  if(k == 0)
                  hint_total_counter = hint_total_counter + 1;

                    if (!next_loop) {
                        channel_locked = ht40_lock_channel(channel, filter);
                        if (channel_locked) {							
                    		ht40_hint_frame_done = 1;
							iot_printf("lock channel:%d rssi:%d\n", channel, rssi);
                        	zconfig_set_state(STATE_CHN_LOCKED_BY_BR, tods, channel);
                        }

                   if(((length - zconfig_hint_frame[k]) >= 52)&&((length - zconfig_hint_frame[k]) <= 58))
                   	{
                   		sync_thresh = 1;
                   	}
				   else
                   	{
                   	 	sync_thresh = 2;
                   	}						

					if((k == 0)&&(hint_total_counter > sync_thresh))  //is start frame
                  	{
                  		 channel_locked = 1;
					 	 zc_frame_offset = length - zconfig_hint_frame[k];						 
						 iot_printf("length:%d zc_frame_offset:%d\n", length, zc_frame_offset);
						 ht40_hint_frame_done = 1;
						 zconfig_set_state(STATE_CHN_LOCKED_BY_BR, tods, channel);
                  	}
                        next_loop = 1;/* don't enter this loop again */
                    }

                   if(ht40_hint_frame_done)   //if not locked, fiter is not fixed, may hint info selected is not from  this filter.
                    ht40_hint_frame_cnt[hint_pos]++;
					
					iot_printf("ht40_hint_frame_cnt[%d]:%d length:%d \n",hint_pos, ht40_hint_frame_cnt[hint_pos], length);
                }
            }//end of for

    if (channel_locked) {
        ht40_rssi_high = rssi + ht40_rssi_range;
        if (ht40_rssi_high > -1)
            ht40_rssi_high = -1;
        ht40_rssi_low = rssi - ht40_rssi_range;
        if (ht40_rssi_low < -128)
            ht40_rssi_low = -128;


		//add filter flag,
        if(ht40_filter_ops[0] == 0)   //set the first filter.
        {
        	ht40_filter_ops[0] = filter;
        }
		else
        {
          if(ht40_filter_ops[0] != filter);  //set the second filter.
		  	{
				ht40_filter_ops[1] = filter;
          	}		  
        }		
        ht40_filter = filter;
		
        iot_printf("filter:%x, rssi range:[%d, %d] length:%d hint_pos:%d\r\n",
                  filter, ht40_rssi_low, ht40_rssi_high, length, hint_pos);
    }
	
    return hint_pos;
}

int ht40_get_qos_auth_group_info(uint32_t length)
{
    int count = 0, max_count = 0, max_count_pos = 0;
    int continues = 0, max_continues = 0, max_continues_pos = 0, second_continues = 0;
    int tods = 1;
    int i, j, k;
	//iot_printf("zc_state:%d ht40_state:%d\n", zc_state, ht40_state);

    if (zc_state != STATE_CHN_LOCKED_BY_BR ||
        ht40_state != STATE_CHN_SCANNING) {
        return 0;
    }
   iot_printf("zc_state:%d ht40_state:%d\n", zc_state, ht40_state);
    for (i = 1; i >= 0; i--) //Qos or not
        for (j = 3; j >= 0; j--) //auth type
            for (count = 0, continues = 0, k = 0; k < 8; k++) {//group frame
                int pos = i * 32 + j * 8 + k;

                if (ht40_hint_frame_cnt[pos]) {
                    count += ht40_hint_frame_cnt[pos];
                    if (count > max_count) {//NOTE: not >=, see continues
                        max_count = count;
                        max_count_pos = pos;
						iot_printf("count:%d max_count:%d pos:%d\n", count, max_count,pos);
                    }

                    continues += 1;
                    if (continues >= max_continues) {
						iot_printf("continues:%d max_continues:%d pos:%d\n", continues,max_continues, pos);
                        second_continues = max_continues;
                        max_continues = continues;
                        max_continues_pos = pos;
                    }
                }
            }

    iot_printf("max_continues:%d, second_continues:%d, max_count:%d, max_cont_pos:%d, max_continues_pos:%d\r\n",
               max_continues, second_continues, max_count, max_count_pos, max_continues_pos);


   //test show sometimes max_continues aways equals second_continues, so will never enter STATE_RCV_IN_PROGRESS.
    if((max_count > 10))  //just a patch for the following code.  [ // not >=  ]
   	{
   		 max_continues = max_continues + 1;
   	}

	
	length -= zc_frame_offset;
	 iot_printf("frame len:%d, offset:%d\r\n", length, zc_frame_offset);
	if (is_start_frame(length))   //start frame, no limit.
		{

		  uint8_t group = get_group_index(length);

            zc_group_pos = group;
            zc_cur_pos = group;
            zc_score_uplimit = score_mid;
            ht40_timestamp = hal_os_get_time_ms();
		//	Smart_config_rssi_thresh(ht40_rssi_low);

            ht40_state = STATE_RCV_IN_PROGRESS;
            iot_printf("Start frame len:%d, group:%d, offset:%d\r\n",
                       length, group, zc_frame_offset);
		}


#if 0
    if (max_continues > second_continues // not >=
        && max_count_pos == max_continues_pos && max_count > 5) {
        uint8_t qos = max_count_pos / 32;
        uint8_t auth = (max_count_pos % 32) / 8;

		//if(qos >0)
		//	return 0;

        zc_frame_offset = zconfig_fixed_offset[auth][0] + qos * 2;
        length -= zc_frame_offset;
        if (is_start_frame(length) || is_group_frame(length)) {
            uint8_t group = get_group_index(length);

            zc_group_pos = group;
            zc_cur_pos = group;
            zc_score_uplimit = score_mid;
            ht40_timestamp = hal_os_get_time_ms();
		//	Smart_config_rssi_thresh(ht40_rssi_low);

            ht40_state = STATE_RCV_IN_PROGRESS;
            iot_printf("len:%d, qos:%d, auth:%d, group:%d, offset:%d\r\n",
                       length, qos, auth, group, zc_frame_offset);
        }
    }

#endif




    return 0;
}

int awss_ieee80211_ht_ctrl_process(uint8_t *ht_ctrl, int len, int link_type, struct parser_res *res, signed char rssi)
{
    struct ht40_ctrl *ctrl = NULL;
    /*
     * when device try to connect current router (include adha and aha)
     * skip the new packet.
     */
     //iot_printf("ht40_ctrl len:%d \n", len);
    if (ht_ctrl == NULL || zconfig_finished)
        return ALINK_INVALID;
    /*
     * we don't process smartconfig until user press configure button
     */
    if (awss_get_config_press() == 0)
        return ALINK_INVALID;

    /*
     * just process ht ctrl
     */
    if (link_type != AWSS_LINK_TYPE_HT40_CTRL)
       return ALINK_INVALID;

    ctrl = (struct ht40_ctrl *)ht_ctrl;
    res->u.ht_ctrl.rssi = rssi;
    res->u.ht_ctrl.filter = ctrl->filter;
    res->u.ht_ctrl.data_len = len;
	//iot_printf("ht40_ctrl ret ALINK_HT_CTRL len:%d\n", res->u.ht_ctrl.data_len);

    return ALINK_HT_CTRL;
}

//check the right fiter, then use the filter to reduce CPU time.
void check_final_filter(uint16_t length,  uint16_t filter)
{
	static unsigned char  counter0 = 0, counter1 = 0;
	uint8_t tods = 1;
   if(filter_check_done)
   	{
   		return;
   	}
    if(length == (1248 + zc_frame_offset))
    {
       if(filter == ht40_filter_ops[0])
      	{
      	 	counter0 = counter0 + 1;
       	}
	  if(filter == ht40_filter_ops[1])
       	{
         	counter1 = counter1 + 1;
       	}    	
    }
	
	if(counter0 > 0)
	{		
		filter_check_done = 1;
		ht40_filter = ht40_filter_ops[0];	  
	}
	if(counter1 > 0)
	{	
		filter_check_done = 1;
		ht40_filter = ht40_filter_ops[1];		
	}
	iot_printf(" counter0:%d  counter1:%d length:%d f:%d htf:%d  %d_%d\n", counter0, counter1,length, filter, ht40_filter, ht40_filter_ops[0], ht40_filter_ops[1]);
}

int awss_recv_callback_ht_ctrl(struct parser_res *res)
{
    uint8_t tods = 1, equal = 0, score = 0;
    uint16_t pos = 0, index = 0, len = 0;
    uint32_t now = hal_os_get_time_ms();
    int pkg_type = PKG_INVALID;
    int hint_pos = -1;
    signed char rssi;
    uint16_t length;
    uint8_t channel;
    uint16_t filter;
	
   static  int counterdebug = 0;

    rssi = res->u.ht_ctrl.rssi;
    length = res->u.ht_ctrl.data_len;
    filter = res->u.ht_ctrl.filter;
    channel = res->channel;
	counterdebug++;




	//goto drop;
    if (length > IEEE80211_MIN_HDRLEN) {
        length -= IEEE80211_MIN_HDRLEN;
        len = length;
    } else {
        goto drop;
    }

    hint_pos = ht40_scanning_hint_frame(filter, rssi, length, channel);

    if (hint_pos >= 0) {
        ht40_get_qos_auth_group_info(length);
        return PKG_GROUP_FRAME;
    }

    if (ht40_state == STATE_RCV_IN_PROGRESS) {
		
		 check_final_filter(length,  filter);
		 
        if (rssi <= ht40_rssi_low || rssi >= ht40_rssi_high)
            goto drop;

	
		if(filter_check_done == 0)
			goto drop;
		
        if ((filter != ht40_filter)&&(filter_check_done == 1))
          goto drop;
   
       //  if(filter_check_done == 1)

		
        if (len <= zc_frame_offset)  /* length invalid */
            goto drop;

        len -= zc_frame_offset;

        if (is_data_frame(len)) {
            pkg_type = PKG_DATA_FRAME;
            index = get_data_index(len);
            pos = zc_group_pos + index;

            if (now - ht40_timestamp > time_interval) {
                awss_debug("\t\t\t\t\ttimestamp = %d, pos:%d, len:%x\r\n",
                           now - ht40_timestamp, pos, len);
                goto drop;
            }

            /*
             * pos_unsync: 杩涘叆鏉′欢,浠讳竴鏉�             *     case1: index rollback
             *     case2: index equal but len not equal
             *     case3: data frame & timeout
             * 閫�嚭鏉′欢锛�             *     case1: 杩涘叆鏉′欢鍚屾椂涔熸槸閫�嚭鏉′欢
             *     case2: 鏀跺埌鍚屾甯�             */
            if (pos < zc_cur_pos) {
                awss_debug("drop: index rollback. prev:%d, cur:%d\n", zc_cur_pos, pos);
                goto drop;
            }

            if (pos == zc_cur_pos && len != pkg_len(zc_cur_pos)) {
                awss_debug("drop: index equal, but len not. prev:%x, cur:%x\n",
                           pkg_len(pos), len);
                pkg_score(pos)--;
                goto drop;
            }

            if (pos > zc_cur_pos + 4) {
                awss_debug("drop: over range too much, prev:%d, cur:%d\n",
                           zc_cur_pos, pos);
                goto drop;
            }

            score = zc_score_uplimit - (pos - zc_cur_pos - 1);
            zc_score_uplimit = score;

            //iot_printf("                       atbmd ht40 %d+%d [%d] -- T %-3x rssi:%d  pksco:%d pklen:%d\r\n", zc_group_pos, index, score, len, rssi, pkg_score(pos), pkg_len(pos));
			iot_printf("       %d, %d, %d,               \n",  zc_group_pos+index,  (len&0x7f), score);
			put_data_for_sort(zc_group_pos+index,(len&0x7f), score);
            /*
               score now > last:
               1) data equal:    pkg_score = now
               2) not equal:    pkg_score = now, data replace
               score now == last:
               1) data equal:    pkg_score++    and ???
               2) not equal:    pkg_score cut down & give warning & try_to_replace
               score now < last:
               1) data equal:    score_uplimit up???
               2) not equal:    goto pos_unsync
               */
            equal = !package_cmp((uint8_t *)pkg(pos), NULL, NULL, tods, len);

            if (score > pkg_score(pos)) {
                pkg_score(pos) = score;    //update score first
                if (!equal) {
                    zc_replace = 1;
                    package_save((uint8_t *)pkg(pos), NULL, NULL, tods, len);
                }
            } else if (score == pkg_score(pos)) {/* range check ? */
                if (equal) {
                    pkg_score(pos)++;
                } else {
                    pkg_score(pos)--;
                }
            } else {//pkg_score(pos) > score
                /* do nothing */
            }
			
			//zc_replace = 0;
			/*
			debug_counter = debug_counter + 1;
 	 		 if(debug_counter%50 == 0)
 	  		{
 				ht40_dump_data();
  	 		}*/

            zc_cur_pos = pos;
            zc_max_pos = (zc_max_pos < zc_cur_pos) ? zc_cur_pos : zc_max_pos;
            if (zc_replace && zconfig_recv_completed(tods)) {
                zc_replace = 0;
				iot_printf("ht40_get pwd and ssid\n");
                if (!zconfig_get_ssid_passwd(tods)) {
						
					iot_printf("ht40_get pwd and ssid done\n");
                    /* we got it! */
                    zconfig_set_state(STATE_RCV_DONE, tods, channel);
                    return PKG_END;
                }

                iot_printf("ht40_get pwd and ssid try sort data\n"); 
				sort_and_set_data(0);
                if (!zconfig_get_ssid_passwd(tods)) {

						
					iot_printf(" ht40_get pwd and ssid  try sort  done\n");
                    /* we got it! */
                    zconfig_set_state(STATE_RCV_DONE, tods, channel);
                    return PKG_END;
                }
				ht40_set_backed_data();

				iot_printf("ht40_get pwd and ssid try sort high score data\n"); 
				sort_and_set_data(1);
                if (!zconfig_get_ssid_passwd(tods)) {

						
					iot_printf(" ht40_get pwd and ssid  try sort  done\n");
                    /* we got it! */
                    zconfig_set_state(STATE_RCV_DONE, tods, channel);
                    return PKG_END;
                }
				ht40_set_backed_data();


				
            }

            ht40_timestamp = now;
            return pkg_type;

        } else {
            if (is_start_frame(len) || is_group_frame(len)) {
                uint8_t group = get_group_index(len);

                if (!group || group == zc_group_pos + 8) {
                    zc_group_pos = group;
                    zc_score_uplimit = score_mid;

                    if (zc_cur_pos + 1 == group)
                        pkg_score(zc_cur_pos) += 1;

                    zc_cur_pos = group;

                  //  iot_printf("%d+%d [%d] -- T %-3x\r\n", group, 0, zc_score_uplimit, len);

                    //ignore PKG_GROUP_FRAME here
                    pkg_type = PKG_START_FRAME;
                    ht40_timestamp = now;
                    return pkg_type;
                }
            }
        }
    }

drop:
    return PKG_INVALID;
}
#if defined(__cplusplus)  /* If this is a C++ compiler, use C linkage */
}
#endif
#endif
