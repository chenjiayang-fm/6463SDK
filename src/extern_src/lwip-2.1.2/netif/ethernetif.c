/*
 * ethernetif.c
 *
 *  Created on: 2019-8-10
 *      Author: NANXIAOFENG
 */
 
#include "lwip/opt.h"
#include "lwip/lwipopts.h"
 //#include <net/hmac_com.h>
#if 1 /* don't build, this is only a skeleton, see previous comment */
#include "netif.h"
#include "lwip/def.h"
#include "lwip/mem.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/tcpip.h"
#include <lwip/stats.h>
#include <lwip/snmp.h>
#if LWIP_IPV6
#include <lwip/ethip6.h>
#endif
#include "netif/etharp.h"
#include "netif/ppp/pppoe.h"
#include "lwip/ip_addr.h"
#include "lwip/tcpip.h"
#include "lwip/inet.h"
//#include "hmac_main.h"
#include "apidebug.h"
#include "app_flash_param.h"
#include "skbuf.h"
#include "atbm_wifi_driver_api_export.h"
 
 //#include "cfg80211.h"
 //#include "wpa.h"
 /* Define those to better describe your network interface. */
#define IFNAME0 'e'
#define IFNAME1 't'
 
 /**
  * Helper struct to hold private data used to operate your ethernet interface.
  * Keeping the ethernet address of the MAC in this struct is not necessary
  * as it is already kept in the struct netif.
  * But this is only an example, anyway...
  */
 struct ethernetif {
   struct eth_addr *ethaddr;
   /* Add whatever per-interface state that is needed here. */
 };
 
 /* Forward declarations. */
 void ethernetif_input(struct netif *netif,struct pbuf *p);
 int atbmwifi_event_indicate(int vid, enum WIFI_EVENT_ID event);
 void atbm_clear_wifi_powerbusy_event();
 err_t dhcp_start(struct netif *netif);
 //add by wp 
 hal_mutex_t lwip_mutex;
 int lwip_queue_enable = 0;
 int lwip_enable = 0;
 extern hal_bh_t hmac_bh;
 extern struct netif * g_wifinetif[MAX_VMAC_NUM];
 /**
  * In this function, the hardware should be initialized.
  * Called from ethernetif_init().
  *
  * @param netif the already initialized lwip network interface structure
  * 	   for this ethernetif
  */
 
 //extern OS_EVENT	*pool_alloc_sem;
 
 void low_level_init(struct netif *netif)
 {
   //iot_printf("low_level_init\n");
   /* set MAC hardware address length */
   netif->hwaddr_len = ETHARP_HWADDR_LEN;
 
   
   /* maximum transfer unit */
   netif->mtu = 1500;
   
   /* device capabilities */
   /* don't set NETIF_FLAG_ETHARP if this device is not an ethernet one */
   netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_IGMP |NETIF_FLAG_LINK_UP | NETIF_FLAG_MLD6;
  
   /* Do whatever else is needed to initialize interface. */  
 }
 
 /**
  * This function should do the actual transmission of the packet. The packet is
  * contained in the pbuf that is passed to the function. This pbuf
  * might be chained.
  *
  * @param netif the lwip network interface structure for this ethernetif
  * @param p the MAC packet to send (e.g. IP packet including MAC addresses and type)
  * @return ERR_OK if the packet could be sent
  * 		an err_t value if the packet couldn't be sent
  *
  * @note Returning ERR_MEM here if a DMA queue of your MAC is full can lead to
  * 	  strange results. You might consider waiting for space in the DMA queue
  * 	  to become availale since the stack doesn't retry to send a packet
  * 	  dropped because of memory failure (except for the TCP timers).
  */
 
#if CONFIG_DOUBLE_IP
extern struct netif double_wifinetif;
#endif  //#if CONFIG_DOUBLE_IP

 SEC_TEXT_LWIP_FUNC static err_t
 low_level_output(struct netif *netif, struct pbuf *p)
 {
   //iot_printf("low_level_output\n");
   struct eth_hdr *ethhdr;
   struct pbuf *skb = p;
 
#if ETH_PAD_SIZE
   pbuf_header(skb, -ETH_PAD_SIZE); /* drop the padding word */
#endif
   if(skb->tot_len< 14){
	 iot_printf("<lwip>:low_tx short %d\n",skb->tot_len);
	 return ERR_BUF;
   }
   
#if CONFIG_APSTA_NAPT
   if(atbm_wifi_is_iftype_station_vif(atbmwifi_netdev2index(netif))
   		&& !atbm_wifi_is_connect_ok_vif(atbmwifi_netdev2index(netif))){	 
		 //iot_printf("ERR_CONN\n");
		 return ERR_CONN;
   }
#else
 #if CONFIG_DOUBLE_IP
	netif = g_wifinetif[0];
#endif  // #if CONFIG_DOUBLE_IP
   if(atbm_wifi_is_iftype_station()
   		&& !atbm_wifi_is_connect_ok()){	 
		 //iot_printf("ERR_CONN\n");
		 return ERR_CONN;
   }
#endif
 
   /*if have more than one skb link, copy it to one skb*/
//#if CONFIG_APSTA_NAPT
//	 if(skb->pkt_type != NAPT_PKT_TYPE)//((skb->next != NULL)||(skb_headroom(skb)<PBUF_WIFI_HEADROOM))
//#else 
	if(1)
//#endif
	 {
		int len = 0;
		struct pbuf *tmpskb = p;
		skb = dev_alloc_skb(p->tot_len);
		if(skb == NULL){
			int loop=10;
		   iot_printf("<lwip>low_tx no mem ERROR!! %d\n",p->tot_len);
		   // wait skb buffer
		   while(--loop>0){
		   		hal_sleep(20);
		   		skb = dev_alloc_skb(p->tot_len);
		   		if(skb) break;
		   }

		   if(skb == NULL)
		   		return ERR_MEM;
		}

		// flags and if_idx are used for tx processing
		skb->flags = tmpskb->flags;
		skb->if_idx = tmpskb->if_idx;

		do {
		   memcpy((u8 *)OS_SKB_DATA(skb)+len,OS_SKB_DATA(tmpskb) ,tmpskb->len);
		   len += tmpskb->len;
		   tmpskb = tmpskb->next;
		}	while(tmpskb != NULL);
		
	 }
	 else {  
	   pbuf_ref(skb);  
	 }
 
   ethhdr = (struct eth_hdr *)OS_SKB_DATA(skb);
   skb->protocol = htons(ethhdr->type);
   
   KASSERT(skb->next == NULL);
   KASSERT(skb_headroom(skb)>=PBUF_WIFI_HEADROOM);
 
   
   skb->tail = OS_SKB_DATA(skb);
   OS_SKB_LEN(skb) = 0;
   skb_put(skb,skb->len);
   
   //wifi_printk_time(WIFI_TX, "low_level_output\n");
   //if(WIFI_TX&wifi_debug_mask){
 //  dump_mem(skb->payload,skb->len);
  // }
 
   
   //if the low wifi stop the queue, wait mutex 2 second
   if(!lwip_queue_enable && lwip_enable){
       if (xTaskGetCurrentTaskHandle() != hmac_bh.th.task){
	   	hal_sleep(100);	
	   	iot_printf("<lwip>:wait_mutex stop tx\n");
       }
   }
   
   //hal_wait_for_mutex(&lwip_mutex,100);  
   netif->netdev_ops->ndo_start_xmit(netif, skb); 
  // hal_release_mutex(&lwip_mutex);
 
 
//#if ETH_PAD_SIZE
//   pbuf_header(skb, ETH_PAD_SIZE); /* reclaim the padding word */
//#endif
   
   LINK_STATS_INC(link.xmit);
 
   return ERR_OK;
 }
 
 /**
  * Should allocate a pbuf and transfer the bytes of the incoming
  * packet from the interface into the pbuf.
  *
  * @param netif the lwip network interface structure for this ethernetif
  * @return a pbuf filled with the received packet (including MAC header)
  * 		NULL on memory error
  */
 SEC_TEXT_L0_FUNC static inline void
 low_level_input(struct netif *netif)
 {
   LINK_STATS_INC(link.recv);
 }
 
 /**
  * This function should be called when a packet is ready to be read
  * from the interface. It uses the function low_level_input() that
  * should handle the actual reception of bytes from the network
  * interface. Then the type of the received packet is determined and
  * the appropriate input function is called.
  *
  * @param netif the lwip network interface structure for this ethernetif
  */
#define ETH_FRAME_LEN	1514
#if CONFIG_DOUBLE_IP
static struct netif *get_active_netif(struct pbuf *p)
{
	struct eth_hdr *ethhdr;
	struct ip_hdr *iphdr;
	struct etharp_hdr *arphdr;
	struct netif * temp_netif = NULL;
	ip_addr_t dipaddr;
	u16 type;

	ethhdr = (struct eth_hdr *)OS_SKB_DATA(p);
	type = htons(ethhdr->type);

	if(type == ETHTYPE_ARP){
		arphdr =(struct etharp_hdr *)(ethhdr+1);
#if LWIP_IPV6 && LWIP_IPV4
		memcpy(&dipaddr.u_addr.ip4,&arphdr->dipaddr,sizeof(ip4_addr_t));
		//iot_printf("arp ip:%s\n", inet_ntoa(dipaddr.u_addr.ip4));
		if(ip4_addr_cmp(&dipaddr.u_addr.ip4,&g_wifinetif[1]->ip_addr.u_addr.ip4)){
#else
		memcpy(&dipaddr,&arphdr->dipaddr,sizeof(ip_addr_t));
		//iot_printf("arp ip:%s\n", inet_ntoa(dipaddr.addr));
		if(ip_addr_cmp(&dipaddr,&g_wifinetif[1]->ip_addr)){
#endif
			//iot_printf("used arp netif[1]\n");
			return g_wifinetif[1];
		}
	}
	else if(type == ETHTYPE_IP){	
		iphdr =(struct ip_hdr *)(ethhdr+1);			
		//iot_printf("ip: %s\n", inet_ntoa(iphdr->src));
#if LWIP_IPV6 && LWIP_IPV4
		if(ip4_addr_netcmp(&iphdr->src,&g_wifinetif[1]->ip_addr.u_addr.ip4,&g_wifinetif[1]->netmask.u_addr.ip4)){	
#else 
		if(ip_addr_netcmp(&iphdr->src,&g_wifinetif[1]->ip_addr,&g_wifinetif[1]->netmask)){
#endif
			//iot_printf("used  netif[1]\n");
			return g_wifinetif[1];
		}
	}
	return g_wifinetif[0];
}
#endif  // #if CONFIG_DOUBLE_IP

SEC_TEXT_LWIP_FUNC void ethernetif_input(struct netif *netif,struct pbuf *p)
{
 //  struct ethernetif *ethernetif;
   struct eth_hdr *ethhdr;
   //struct pbuf *p;
   
  /// wifi_printk(WIFI_RX, "ethernetif_input\n");
#if CONFIG_DOUBLE_IP
	netif = get_active_netif(p);
#endif  // #if CONFIG_DOUBLE_IP


   if(OS_SKB_LEN(p) > ETH_FRAME_LEN)
   {	 
	 p_err("ethernetif_input to long:%d\n",OS_SKB_LEN(p));
	 pbuf_free(p);
	 return;
   }
   low_level_input(netif);
   //
   //set pbuf len to real data len
   p->tot_len = OS_SKB_LEN(p);
   p->len = p->tot_len;   
   /* points to packet payload, which starts with an Ethernet header */
   ethhdr = (struct eth_hdr *)OS_SKB_DATA(p);
   switch (htons(ethhdr->type)) {
   /* IP or ARP packet? */
   case ETHTYPE_IP:
   case ETHTYPE_ARP:
   case ETHTYPE_EAPOL:
	 
#if LWIP_IPV6
		 case ETHTYPE_IPV6:    
#endif	//LWIP_IPV6
 
#if PPPOE_SUPPORT
   /* PPPoE packet? */
   case ETHTYPE_PPPOEDISC:
   case ETHTYPE_PPPOE:
#endif /* PPPOE_SUPPORT */
	 /* full packet send to tcpip_thread to process */
	 //INC_MONITOR_ITEM_VALUE(recv_packets_cnt);
	 if (netif->input(p, netif)!=ERR_OK)
	  { LWIP_DEBUGF(NETIF_DEBUG, ("ethernetif_input: IP input error\n"));
		pbuf_free(p);
		p = NULL;
	  }
	 break;
 
   default:
	 pbuf_free(p);
	 p = NULL;
	 break;
   }
 }
 
 /**
  * Should be called at the beginning of the program to set up the
  * network interface. It calls the function low_level_init() to do the
  * actual setup of the hardware.
  *
  * This function should be passed as a parameter to netif_add().
  *
  * @param netif the lwip network interface structure for this ethernetif
  * @return ERR_OK if the loopif is initialized
  * 		ERR_MEM if private data couldn't be allocated
  * 		any other err_t on error
  */
 FLASH_FUNC err_t
 ethernetif_init(struct netif *netif)
 { 
   //iot_printf("ethernetif_init\n");
   struct ethernetif *ethernetif;
 
   LWIP_ASSERT("netif != NULL", (netif != NULL));
	 
   ethernetif = (struct ethernetif *)mem_malloc(sizeof(struct ethernetif));
   if (ethernetif == NULL) {
	 LWIP_DEBUGF(NETIF_DEBUG, ("ethernetif_init: out of memory\n"));
	 return ERR_MEM;
   }
 
#if LWIP_NETIF_HOSTNAME
   /* Initialize interface hostname */
   netif->hostname = "lwip";
#endif /* LWIP_NETIF_HOSTNAME */
 
   /*
	* Initialize the snmp variables and counters inside the struct netif.
	* The last argument should be replaced with your link speed, in units
	* of bits per second.
	*/
   NETIF_INIT_SNMP(netif, snmp_ifType_ethernet_csmacd, LINK_SPEED_OF_YOUR_NETIF_IN_BPS);
 
   netif->state = ethernetif;
   //netif->name[0] = IFNAME0;
   //netif->name[1] = IFNAME1;
   /* We directly use etharp_output() here to save a function call.
	* You can instead declare your own function an call etharp_output()
	* from it if you have to do some checks before sending (e.g. if link
	* is available...) */
   netif->output = etharp_output;
#if LWIP_IPV6
   netif->output_ip6 = ethip6_output;
#endif
   netif->linkoutput = low_level_output;
   
   ethernetif->ethaddr = (struct eth_addr *)&(netif->hwaddr[0]);
   
   /* initialize the hardware */
   low_level_init(netif);
 
   return ERR_OK;
 }
 
 FLASH_FUNC void atbm_lwip_init(struct net_device *dev)
 {
	 hal_create_mutex(&lwip_mutex);
 }
 extern  struct flash_boot_volatile_section iot_boot_volatile_sect;
 extern void sys_check_timeouts(void);
 extern void atbm_clear_wifi_powerbusy_event_call_task();
 extern u8 atbm_wifi_is_iftype_ap_vif(int if_id);
 extern int atbmwifi_netdev2index(struct netif * netdev);
 void lwip_callback_dhcp(void *ctx)
 {
  	sys_check_timeouts();
 }
 FLASH_FUNC void atbm_lwip_enable(struct net_device *dev)
 {
	 int b_dhcp_start = 0;
	 struct atbmwifi_vif *priv = netdev_drv_priv(dev);
	 int static_ipaddr = 0;	
	 
	 lwip_queue_enable = 1;
	 lwip_enable = 1;

	 if(atbm_wifi_is_iftype_ap_vif(atbmwifi_netdev2index(dev))/*&& 
			 !iot_boot_volatile_sect.AP_tcpip_param.static_ip*/){
			 //APmode not start dhcp client
			 b_dhcp_start = 0;		 
	 }
	 else if(atbm_wifi_is_iftype_station_vif(atbmwifi_netdev2index(dev))){
			 if(!iot_boot_volatile_sect.STA_tcpip_param.static_ip){
				 b_dhcp_start = 1;	 
				 //clear ip addr
				 static_ipaddr = 0;
				 LOCK_TCPIP_CORE();
				 netif_set_addr(dev, ( const ip4_addr_t *)&static_ipaddr,( const ip4_addr_t *)&static_ipaddr,( const ip4_addr_t *)&static_ipaddr);
				 UNLOCK_TCPIP_CORE();
			 }else{
				 b_dhcp_start = 0;
				 LOCK_TCPIP_CORE();
				 netif_set_addr(dev,
					(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_ipaddr,
					(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_ipmask,
					(ip4_addr_t *)iot_boot_volatile_sect.STA_tcpip_param.static_gwaddr);
				 UNLOCK_TCPIP_CORE();
			 }
	 }

	 LOCK_TCPIP_CORE();
	 low_level_init(dev);
	 netif_set_up(dev);
	 UNLOCK_TCPIP_CORE();
 
	 if(b_dhcp_start){
		 LOCK_TCPIP_CORE();
		 if(dhcp_start(dev) != ERR_OK)
		 {
			 iot_printf("dhcp start error\n");
		 }
		 else
		 {
			 tcpip_try_callback(lwip_callback_dhcp,NULL);
			 iot_printf("dhcp start success\n");
		 }
		 UNLOCK_TCPIP_CORE();
	 }
	 else { 	 
		 //let lmac can sleep
		 atbm_clear_wifi_powerbusy_event_call_task();				 
		 //sta_set_ps_mode(g_vmac,iot_boot_volatile_sect.wifi_param.system_sleep_mode,ATBM_FAST_SLEEP_TIME);
		 //
		 atbmwifi_event_indicate(0,WIFI_CONNECT_GOT_IP);
	 }
 }
 
 void atbm_lwip_disable(struct net_device *dev)
 {
	 LOCK_TCPIP_CORE();
	 netif_set_down(dev);
	 //lwip_queue_enable = 0;
	 lwip_enable = 0;
	 lwip_queue_enable = 0;
	 UNLOCK_TCPIP_CORE();
 }
 
 SEC_TEXT_L0_FUNC void atbm_lwip_txdone(struct net_device *dev)
 {
 }
 
 void atbm_lwip_wake_queue(struct net_device *dev,int num)
 {
	 if(!lwip_queue_enable && lwip_enable){
		 //hal_release_mutex(&lwip_mutex);
		 lwip_queue_enable = 1;
		 LWIP_DEBUGF(NETIF_DEBUG, ("<lwip>:wake queue \n"));
	 }
 }
 
 void atbm_lwip_stop_queue(struct net_device *dev,int num)
 {
	 if(lwip_queue_enable && lwip_enable){
		 //hal_wait_for_mutex(&lwip_mutex,2000);
		 lwip_queue_enable = 0;
		 LWIP_DEBUGF(NETIF_DEBUG, ("<lwip>:STOP queue \n"));
	 }
 }
 
 void atbm_lwip_task_event(struct net_device *dev)
 {
 }
 
 extern struct net_device_ops wifi_net_ops;
 struct netif * alloc_netdev(int size)
 {
	 struct netif *  netdev =malloc(size + sizeof(struct netif));
	 
	 KASSERT((netdev != NULL));
	 if(netdev)
		 memset(netdev,0,(size + sizeof(struct netif)));
	 
	 memcpy(netdev->name,"AB",2);	 
	 
	 netdev->netdev_ops =(struct net_device_ops *) &wifi_net_ops;
	 return  netdev;
 }
 
 void free_netdev(struct netif * netdev)
 {
	 if(netdev != NULL)
		 os_free(netdev);
 }
 
 
 void netdev_attach_ops (struct netif * netdev,const struct net_device_ops * net_ops)
 {
	 netdev->netdev_ops = (struct net_device_ops *)net_ops;
 }
 
 
 void *netdev_drv_priv(struct netif * netdev)
 {
	 return netdev->drv_priv;
 }
 
 void netdev_set_macaddr (struct netif * netdev,u8 *mac)
 {
	 memcpy(netdev->hwaddr,mac,6);
 }
 u8 *netdev_get_macaddr (struct netif * netdev)
 {
	 return(netdev->hwaddr);
 }
 struct tcpip_opt lwip_tcp_opt ={
	 .net_init = atbm_lwip_init,
	 .net_enable = atbm_lwip_enable,//
	 .net_disable = atbm_lwip_disable,//
	 .net_rx = ethernetif_input,
	 .net_tx_done =  atbm_lwip_txdone,
	 .net_start_queue =  atbm_lwip_wake_queue,
	 .net_stop_queue =	 atbm_lwip_stop_queue,
	 .net_task_event =	 atbm_lwip_task_event,//
 };
 
 
 
#endif /* 0 */



