/**************************************************************************************************************
 * altobeam iot user app file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6421 only,
 * in which case ,it is free to  modify it
 *
*****************************************************************************************************************/
#include "lwip/opt.h"
#include "lwip/stats.h"
#include "lwip/udp.h"
#include "lwip/ip_addr.h"
#include "lwip/netif.h"
#include "lwip/inet.h"
#include "lwip/sys.h"
#include "lwip/dhcp.h"
#include "lwip/autoip.h"
#include "lwip/dns.h"
#include "netif/etharp.h"
#include "wifi_api.h"
#include "lwip/inet.h"
#include "lwip/tcpip.h"
#if  (defined CONFIG_ALI_OS) || (defined LWIP_2_1_2)
#include "lwip/prot/dhcp.h"
#else//(#define CONFIG_ALI_OS) || (#define LWIP_2_1_2)
#include "lwip/dhcp.h"
#endif //CONFIG_ALI_OS

#include "hal.h"
#include "dhcpd.h"
#include "app_flash_param.h"
#include "atbm_wifi_driver_api_export.h"


#define DHCP_PRINT(...)	iot_printf(__VA_ARGS__)



#if LWIP_IPV4 && LWIP_IPV6
#define atbm_dhcpd_ipaddr_value (netif->ip_addr.u_addr.ip4.addr)
#define atbm_dhcpd_ipaddr (&netif->ip_addr.u_addr.ip4)
#define atbm_dhcpd_netmask  (&netif->netmask.u_addr.ip4)
#else
#define atbm_dhcpd_ipaddr_value (netif->ip_addr.addr)
#define atbm_dhcpd_ipaddr (&netif->ip_addr)
#define atbm_dhcpd_netmask  (&netif->netmask)
#endif
#define dhcps_ipaddr_move(dest, src) os_memcpy(dest, src, 4)

/**
 * Representation of dhcpd lease connection.
 */
struct atbm_dhcpd_table {
  u8_t chaddr[16];
  ip4_addr_t yiaddr;
  u32   usage;          /**check this whether IP usage for client or not, 0 means not usage,1 means usage* */
  u32   lease_time;	//lease timer.
};



struct server_config_t {
	u32 start;		/* Start address of leases, network order */
	u32 end;			/* End of leases, network order */
	bool inited;
	bool open;
	u8	reserved[2];
	u32 lease_time; //minutes
	struct dhcp_msg tx_packet;
	struct atbm_dhcpd_table atbm_dhcpd_tbl[DHCP_SERVER_SUPPORT_IP_TABLE_CNT];
};	


/* globals */
DTCM_ZI struct server_config_t *dhcpserver_config;
struct udp_pcb *dhcp_server_pcb;

/*---------------------------------------------------------------------------*/
FLASH_FUNC static u8_t * dhcpserver_add_opt(u8_t *optptr, u8_t type, u8_t len,u8_t *data)
{
  *optptr++ = type;
  *optptr++ = len;
  memcpy(optptr,data,len);
  optptr += len;
  return optptr;
}

FLASH_FUNC static u8_t *dhcpserver_add_msg_type(u8_t *optptr, u8_t type)
{
  return dhcpserver_add_opt(optptr,DHCP_OPTION_MESSAGE_TYPE,1,&type);
}

/* add in the bootp options */
FLASH_FUNC static void dhcpserver_add_bootp_opt(struct dhcp_msg *tx_packet)
{
	tx_packet->siaddr.addr = 0;
	strncpy((char*)tx_packet->sname, (char*)"atbm-iot", sizeof("atbm-iot") - 1);
	//	strncpy((char*)packet->file, (char*)server_config.boot_file, sizeof(packet->file) - 1);
}

FLASH_FUNC char *
_inet_ntoa(u32_t n)
{
  struct in_addr ia;
  ia.s_addr = n;
  return inet_ntoa(ia);
}



FLASH_FUNC void dhcpserver_lease_ip()
{
	int i=0;
	for(i=0; i<DHCP_SERVER_SUPPORT_IP_TABLE_CNT; i++)
	{
		if((dhcpserver_config->atbm_dhcpd_tbl[i].usage ==1) && 
			(dhcpserver_config->atbm_dhcpd_tbl[i].lease_time <= hal_get_os_second_time()))
		{
		    DHCP_PRINT("dhcpserver_lease_ip[%d]:usage %d \n",i,dhcpserver_config->atbm_dhcpd_tbl[i].usage);			
			dhcpserver_config->atbm_dhcpd_tbl[i].usage = 0;
		}
	}

}
FLASH_FUNC struct atbm_dhcpd_table * dhcpserver_find_ip(ip4_addr_t * addr,u8 * chaddr)
{
	int i;

	//find saved ip addr.
	for(i=0; i<DHCP_SERVER_SUPPORT_IP_TABLE_CNT; i++)
	{
		if(os_memcmp(dhcpserver_config->atbm_dhcpd_tbl[i].chaddr,chaddr,6)==0 )
		{
			dhcps_ipaddr_move(addr ,&dhcpserver_config->atbm_dhcpd_tbl[i].yiaddr);
			return &dhcpserver_config->atbm_dhcpd_tbl[i];
		}
	}
	//allocate new .	
	for(i=0; i<DHCP_SERVER_SUPPORT_IP_TABLE_CNT; i++)
	{
		if(dhcpserver_config->atbm_dhcpd_tbl[i].usage == 0 )
		{
			addr->addr = htonl(ntohl(dhcpserver_config->start) + i);
			//DHCP_PRINT("dhcpserver_alloc_ip[%d]:usage %d %s\n",i,dhcpserver_config->atbm_dhcpd_tbl[i].usage,_inet_ntoa(addr->addr));
			//dhcpserver_config->atbm_dhcpd_tbl[i].usage = 1;
			return &dhcpserver_config->atbm_dhcpd_tbl[i];
		}
	}
	return NULL;
}
FLASH_FUNC int dhcpserver_find_mac(u32 addr, u8 *chaddr)
{
	int i;

	if(chaddr == NULL){
		return -1;
	}

	if((addr == 0) || (addr == 0xFFFFFFFF)){
		return -1;
	}

	for(i=0; i<DHCP_SERVER_SUPPORT_IP_TABLE_CNT; i++){
		if(dhcpserver_config->atbm_dhcpd_tbl[i].yiaddr.addr == addr){
			memcpy(chaddr, dhcpserver_config->atbm_dhcpd_tbl[i].chaddr, 6);
			return 0;
		}
	}
	return -1;
}
FLASH_FUNC struct atbm_dhcpd_table * dhcpserver_alloc_ip(ip4_addr_t * addr,u8 * chaddr)
{
	struct atbm_dhcpd_table * table;
	table =dhcpserver_find_ip(addr,chaddr);
	if(table){
		table->usage = 1;
	}
	return table;
}
/**
 * Find the offset of a DHCP option inside the DHCP message.
 *
 * @param dhcp DHCP client
 * @param option_type
 *
 * @return a byte offset into the UDP message where the option was found, or
 * zero if the given option was not found.
 */
FLASH_FUNC static u8_t *dhcp_get_option_ptr(struct dhcp_msg *dhcp, u8_t option_type)
{
  u8_t overload = DHCP_OVERLOAD_NONE;

  /* options available? */
  if (dhcp != NULL) {
    /* start with options field */
    u8_t *options = (u8_t *)dhcp->options;
    u16_t offset = 0;
    /* at least 1 byte to read and no end marker, then at least 3 bytes to read? */
    while ((offset < DHCP_OPTIONS_LEN) && (options[offset] != DHCP_OPTION_END)) {
      /* LWIP_DEBUGF(DHCP_DEBUG, ("msg_offset=%"U16_F", q->len=%"U16_F, msg_offset, q->len)); */
      /* are the sname and/or file field overloaded with options? */
      if (options[offset] == DHCP_OPTION_OVERLOAD) {
        LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE | 2, ("overloaded message detected\n"));
        /* skip option type and length */
        offset += 2;
        overload = options[offset++];
      }
      /* requested option found */
      else if (options[offset] == option_type) {
        LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE, ("option found at offset %"U16_F" in options\n", offset));
        return &options[offset];
      /* skip option */
      } else {
         LWIP_DEBUGF(DHCP_DEBUG, ("skipping option %"U16_F" in options\n", options[offset]));
        /* skip option type */
        offset++;
        /* skip option length, and then length bytes */
        offset += 1 + options[offset];
      }
    }
    /* is this an overloaded message? */
    if (overload != DHCP_OVERLOAD_NONE) {
      u16_t field_len;
      if (overload == DHCP_OVERLOAD_FILE) {
        LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE | 1, ("overloaded file field\n"));
        options = (u8_t *)&dhcp->file;
        field_len = DHCP_FILE_LEN;
      } else if (overload == DHCP_OVERLOAD_SNAME) {
        LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE | 1, ("overloaded sname field\n"));
        options = (u8_t *)&dhcp->sname;
        field_len = DHCP_SNAME_LEN;
      /* TODO: check if else if () is necessary */
      } else {
        LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE | 1, ("overloaded sname and file field\n"));
        options = (u8_t *)&dhcp->sname;
        field_len = DHCP_FILE_LEN + DHCP_SNAME_LEN;
      }
      offset = 0;

      /* at least 1 byte to read and no end marker */
      while ((offset < field_len) && (options[offset] != DHCP_OPTION_END)) {
        if (options[offset] == option_type) {
           LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE, ("option found at offset=%"U16_F"\n", offset));
          return &options[offset];
        /* skip option */
        } else {
          LWIP_DEBUGF(DHCP_DEBUG | LWIP_DBG_TRACE, ("skipping option %"U16_F"\n", options[offset]));
          /* skip option type */
          offset++;
          offset += 1 + options[offset];
        }
      }
    }
  }
  return NULL;
}



/* send a tx_packet to a specific arp address and ip address by creating our own ip tx_packet */
FLASH_FUNC static int dhcpserver_send_packet(struct dhcp_msg *payload, int force_broadcast, struct netif *netif)
{
	//unsigned char *chaddr;
	u32 ciaddr;
	struct pbuf *p_out = 0;      
	//struct ip_addr *dst_ip = 

	if (force_broadcast) {
		DHCP_PRINT("broadcasting tx_packet to client (NAK)");
		ciaddr = INADDR_BROADCAST;
		//chaddr = MAC_BCAST_ADDR;
	} else if (payload->ciaddr.addr) {
		DHCP_PRINT("unicasting tx_packet to client ciaddr");
		ciaddr = payload->ciaddr.addr;
		//chaddr = payload->chaddr;
	} else if (ntohs(payload->flags) & DHCP_BROADCAST_MASK) {
		DHCP_PRINT("broadcasting tx_packet to client (requested)");
		ciaddr = INADDR_BROADCAST;
		//chaddr = MAC_BCAST_ADDR;
	} else {
		DHCP_PRINT("txdhcp, %x,[%x:%x:%x:%x:%x:%x]\n", 
			payload->yiaddr,
			payload->chaddr[0],payload->chaddr[1],payload->chaddr[2],
			payload->chaddr[3],payload->chaddr[4],payload->chaddr[5]);
		
		ciaddr = payload->yiaddr.addr;
		//chaddr = payload->chaddr;
	}
	
	p_out = dev_alloc_skb(sizeof(struct dhcp_msg));
	if(!p_out || p_out->len < sizeof(struct dhcp_msg)) {
		DHCP_PRINT("send_packet_to_client: could not allocate pbuf\n");
		goto err;
	}
	
	DHCP_PRINT("send_packet1\n");
	memcpy((char*)p_out->payload, (char*)payload, sizeof(struct dhcp_msg));

	p_out->flags = PBUF_TX_FLAG_DHCP;
	p_out->if_idx = atbm_wifi_get_sta_link_id(payload->chaddr);

    udp_sendto_if(dhcp_server_pcb, p_out, (ip4_addr_t *)&ciaddr, DHCP_CLIENT_PORT, netif);
	DHCP_PRINT("send_packet2\n");

err:
	if(p_out)
		dev_kfree_skb(p_out);

	return 0;
}

FLASH_FUNC static int dhcpserver_request(struct netif *netif ,struct dhcp_msg *rx_packet)
{
	struct dhcp_msg *tx_packet=&dhcpserver_config->tx_packet;
	struct atbm_dhcpd_table * ip_table;
	ip4_addr_t requeset_ip={0};
	ip4_addr_t server_id={0};
	ip4_addr_t addr;
	u8* optptr = NULL;
	u32 temp;
	
	DHCP_PRINT("Recive REQUEST\n");
	
	os_memset(tx_packet,0,sizeof(struct dhcp_msg));

	optptr = dhcp_get_option_ptr(rx_packet, DHCP_OPTION_REQUESTED_IP);
	if(optptr)
		dhcps_ipaddr_move(&requeset_ip,&optptr[2]);
	else
		requeset_ip.addr = 0;
	optptr = dhcp_get_option_ptr(rx_packet, DHCP_OPTION_SERVER_ID);
	if(optptr)
		dhcps_ipaddr_move(&server_id,&optptr[2]);
	else
		server_id.addr = 0;

	if (server_id.addr && (!ip4_addr_cmp(&server_id ,atbm_dhcpd_ipaddr)))
	{
		//iot_printf("serverID err %s:%s\n",_inet_ntoa(server_id.addr),_inet_ntoa(atbm_dhcpd_ipaddr->addr));
		return -1;
	}

 	os_memcpy(tx_packet,rx_packet,DHCPD_HDR_LEN);
	
	tx_packet->op=DHCP_REPLY;

	ip_table = dhcpserver_alloc_ip(&addr,rx_packet->chaddr);
	//alloc ipaddr
	if(ip_table == NULL)
	{
		iot_printf("<err>dhcpserver full.\n");
		return -1;
	}

	optptr = tx_packet->options;
	DHCP_PRINT("dhcpserver_request:%s\n",_inet_ntoa(addr.addr));

	if(!ip4_addr_cmp(&requeset_ip,&addr) && ((requeset_ip.addr==0)&&memcmp(&tx_packet->ciaddr,&addr,sizeof(addr))))
	{
		//send ack
		//add msg type
		optptr=dhcpserver_add_msg_type(optptr,DHCP_NAK);
		//add server id
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_SERVER_ID,4,(u8 *)atbm_dhcpd_ipaddr);
		//yiaddr
		dhcpserver_add_bootp_opt(tx_packet);
		//os_memset(&tx_packet->yiaddr, 0, 4);
		os_memcpy(&tx_packet->yiaddr,&addr,sizeof(addr));
		//add end
		*optptr++ = DHCP_OPTION_END;
	}
	else
	{
		//send nak
		//add msg type
		optptr=dhcpserver_add_msg_type(optptr,DHCP_ACK);

		//add server id
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_SERVER_ID,4,(u8 *)atbm_dhcpd_ipaddr);
		//add lease time
		temp=ntohl((dhcpserver_config->lease_time * 60));
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_LEASE_TIME,4,(u8 *)&temp);
		
		//add DHCP_SUBNET
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_SUBNET_MASK,4,(u8 *)atbm_dhcpd_netmask);
		
		//add default router
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_ROUTER,4,(u8 *)atbm_dhcpd_ipaddr);
	
		//add dns server
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_DNS_SERVER,4,(u8 *)atbm_dhcpd_ipaddr);
		
		//add domain name
		optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_HOSTNAME,8,(u8 *)"atbm-iot");

		//save ip table
		dhcps_ipaddr_move(&ip_table->yiaddr,&addr);
		os_memcpy(&tx_packet->yiaddr,&addr,sizeof(addr));
		os_memcpy(ip_table->chaddr,rx_packet->chaddr,sizeof(ip_table->chaddr));		
		ip_table->lease_time = hal_get_os_second_time()+ (dhcpserver_config->lease_time * 60)+30;
		
		dhcpserver_add_bootp_opt(tx_packet);
		
		//add end
		*optptr++ = DHCP_OPTION_END;
		DHCP_PRINT("dhcpserver_request:%d %s enable usage\n",__LINE__,_inet_ntoa(ip_table->yiaddr.addr));
	}




	//send NAK or ACK
	dhcpserver_send_packet(tx_packet,1,netif);
	
	return 1;
}

FLASH_FUNC static int dhcpserver_discover(struct netif *netif ,struct dhcp_msg *rx_packet)
{
	struct dhcp_msg *tx_packet=&dhcpserver_config->tx_packet;
	ip4_addr_t addr;
	struct atbm_dhcpd_table * ip_table;
	u32_t temp;
	unsigned char* optptr = NULL;

	DHCP_PRINT("recive dhcpserver_discover.n");
	/* block all 0 and all 0xff mac address */
	if (is_zero_ether_addr(rx_packet->chaddr) ||
		is_broadcast_ether_addr(rx_packet->chaddr) )
	{
		iot_printf("chaddr err!\n");
		return -1;
	}
	
 	os_memcpy(tx_packet,rx_packet,DHCPD_HDR_LEN);
	memset(tx_packet->options,0,DHCP_OPTIONS_LEN);
	
	tx_packet->op = DHCP_REPLY;

	//alloc ipaddr
	ip_table = dhcpserver_find_ip(&addr,rx_packet->chaddr);
	if(ip_table == NULL)
	{
		DHCP_PRINT("<err>Can't find offer IP.\n");
		return -1;
	}
	
	dhcps_ipaddr_move(&tx_packet->yiaddr,&addr);
	
	DHCP_PRINT("dhcpserver_discover:%s\n",_inet_ntoa(addr.addr));
	optptr = tx_packet->options;
	//add msg type
	optptr=dhcpserver_add_msg_type(optptr,DHCP_OFFER);

	//add server id
	optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_SERVER_ID,4,(u8 *)atbm_dhcpd_ipaddr);
	
	//add lease time
	temp=ntohl((dhcpserver_config->lease_time * 60));
	optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_LEASE_TIME,4,(u8 *)&temp);
	
	//add DHCP_SUBNET
	optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_SUBNET_MASK,4,(u8 *)atbm_dhcpd_netmask);
	
	//add default router
	optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_ROUTER,4,(u8 *)atbm_dhcpd_ipaddr);

	//add dns server
	optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_DNS_SERVER,4,(u8 *)atbm_dhcpd_ipaddr);
	
	//add domain name
	optptr= dhcpserver_add_opt(optptr,DHCP_OPTION_HOSTNAME,8,(u8_t *)"atbm-iot");
	//add end
	*optptr++ = DHCP_OPTION_END;
	dhcpserver_add_bootp_opt(tx_packet);
	
	dhcpserver_send_packet(tx_packet,1,netif);

	return 1;
	
}



FLASH_FUNC static void handle_dhcp_rcv(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *addr, u16_t port)
{
	struct netif *netif = (struct netif *)arg;
	struct dhcp_msg *rx_packet = (struct dhcp_msg *) p->payload;
	unsigned char *msg_type;
	unsigned char type;
	/* prevent warnings about unused arguments */
	LWIP_UNUSED_ARG(pcb);
	LWIP_UNUSED_ARG(addr);
	LWIP_UNUSED_ARG(port);
	
	if(!dhcpserver_config->open)
		goto __free;
	
	dhcpserver_lease_ip();

		
	if (ntohl(rx_packet->cookie) != DHCP_MAGIC) {
		iot_printf("rx cookie err :%x\n", rx_packet->cookie);
		goto __free;
	}

	//dump_mem(rx_packet,32);
	msg_type = dhcp_get_option_ptr(rx_packet, DHCP_OPTION_MESSAGE_TYPE);

	if (msg_type)
	{
		type = msg_type[2];
		DHCP_PRINT("rx==========dhcpd : msg_type %x,state %d\n",msg_type,type);
		switch (type)
		{
		case DHCP_DISCOVER:
			dhcpserver_discover(netif,rx_packet);
			break;
		case DHCP_REQUEST:
			dhcpserver_request(netif,rx_packet);
			break;
		default:
			break;
		}
	}


__free:
	pbuf_free(p);
}

FLASH_FUNC int atbmwifi_init_dhcp_server(struct netif *netif)
{
	err_t result = ERR_OK;
	int ip_addr_start;
	int ip_addr_last;
	
	if(dhcpserver_config){
		DBG_Printf("DHCP Server have been start,not again\n");
		return ERR_OK;
	}

	dhcpserver_config = os_zalloc(sizeof(struct server_config_t));
	
	ip_addr_last = (atbm_dhcpd_ipaddr_value>>24) &0xff;
	if(ip_addr_last < 200){
		ip_addr_start = 200;
		ip_addr_last = 240;
	}
	else {
		ip_addr_start =100;
		ip_addr_last = 199;
	}
	dhcpserver_config->start = (atbm_dhcpd_ipaddr_value&0xffffff)|(ip_addr_start<<24);
	dhcpserver_config->end =   (atbm_dhcpd_ipaddr_value&0xffffff)|(ip_addr_last<<24);

	/* allocate UDP PCB */
	LOCK_TCPIP_CORE();
	dhcp_server_pcb = udp_new();
	if (dhcp_server_pcb == NULL) {
		UNLOCK_TCPIP_CORE();
		iot_printf("dhcp_start(): could not obtain pcb\n");
		return ERR_MEM;
	}
	dhcp_server_pcb->so_options|=SOF_BROADCAST;
	/* set up local and remote port for the pcb */
	udp_bind(dhcp_server_pcb, IP_ADDR_ANY, DHCP_SERVER_PORT);
	
	/* set up the recv callback and argument */
	udp_recv(dhcp_server_pcb, handle_dhcp_rcv, netif);
	UNLOCK_TCPIP_CORE();

	DBG_Printf("starting DHCP Server\n");
	dhcpserver_config->inited = 1;

	return result;
}
FLASH_FUNC int atbmwifi_free_dhcp_server(struct netif *netif)
{
	if(dhcp_server_pcb != NULL){
		udp_remove(dhcp_server_pcb);
	}
	if(dhcpserver_config != NULL){
		os_free(dhcpserver_config);
		dhcpserver_config=NULL;
	}
	dhcp_server_pcb = NULL; 	
	return 0;
}

FLASH_FUNC void atbmwifi_enable_dhcp_server()
{
	if(dhcpserver_config && dhcpserver_config->inited)
	{
		u32_t ip_addr_start;
		u32_t ip_addr_last;
		struct netif *netif;
		
		netif = (struct netif *)atbm_wifi_get_ap_netdev();
		if (BOOT_VALID_FLAG == iot_boot_volatile_sect.valid_dhcpd_param)
		{
			dhcpserver_config->start = iot_boot_volatile_sect.dhcpd_param.start;
			dhcpserver_config->end =   iot_boot_volatile_sect.dhcpd_param.end;
			dhcpserver_config->lease_time = iot_boot_volatile_sect.dhcpd_param.lease_time;
			//DBG_Printf("DHCP Server Init,from flash start:%d,%x end:%d,%x,lease time:%d\n", ip_addr_start,dhcpserver_config->start, ip_addr_last, dhcpserver_config->end,dhcpserver_config->lease_time);
		}else
		{
			ip_addr_last = (atbm_dhcpd_ipaddr_value>>24) &0xff;
			if(ip_addr_last < 200){
				ip_addr_start = 200;
				ip_addr_last = 240;
			}
			else {
				ip_addr_start =100;
				ip_addr_last = 199;
			}
			dhcpserver_config->start = (atbm_dhcpd_ipaddr_value&0xffffff)|(ip_addr_start<<24);
			dhcpserver_config->end =   (atbm_dhcpd_ipaddr_value&0xffffff)|(ip_addr_last<<24);
			dhcpserver_config->lease_time = DHCP_SERVER_LEASETIME/60;
			//DBG_Printf("DHCP Server Init,default start:%d,%x end:%d,%x,lease time:%d\n", ip_addr_start,dhcpserver_config->start, ip_addr_last, dhcpserver_config->end,dhcpserver_config->lease_time);
		}
		dhcpserver_config->open = 1;
	}
}


//借用socket_mutex来保护dhcp_packet和leases
FLASH_FUNC void atbmwifi_disable_dhcp_server()
{
	if(dhcpserver_config)
		dhcpserver_config->open = 0;
}

FLASH_FUNC int atbmwifi_is_dhcp_server_enable()
{
	int ret = 0;
	if(dhcpserver_config && dhcpserver_config->open)
	{
		ret = 1;
	}
	return ret;
}
FLASH_FUNC int atbmwifi_dhcpserver_find_ip_byMac(u32 *addr,u8 * chaddr)
{
	int i;

	//find saved ip addr.
	for(i=0; i<DHCP_SERVER_SUPPORT_IP_TABLE_CNT; i++)
	{
		if(os_memcmp(dhcpserver_config->atbm_dhcpd_tbl[i].chaddr,chaddr,6)==0 )
		{
			dhcps_ipaddr_move(addr ,&dhcpserver_config->atbm_dhcpd_tbl[i].yiaddr);
			return 0;
		}
	}
	return -1;
}

FLASH_FUNC void atbmwifi_dhcpserver_config(struct netif *netif, u32 enable, u32 save_flash, u32 start,u32 end, u32 lease_time)
{
	if (enable)
	{
		dhcpserver_config->start 	= start;
		dhcpserver_config->end		= end;
		dhcpserver_config->lease_time = lease_time;
	}else
	{
		int ip_addr_start;
		int ip_addr_last;
		
		if (NULL == netif)
		{
			return ;
		}
		ip_addr_last = (atbm_dhcpd_ipaddr_value>>24) &0xff;
		if(ip_addr_last < 200){
			ip_addr_start = 200;
			ip_addr_last = 240;
		}
		else {
			ip_addr_start =100;
			ip_addr_last = 199;
		}
		dhcpserver_config->start = (atbm_dhcpd_ipaddr_value&0xffffff)|(ip_addr_start<<24);
		dhcpserver_config->end =   (atbm_dhcpd_ipaddr_value&0xffffff)|(ip_addr_last<<24);
		dhcpserver_config->lease_time = DHCP_SERVER_LEASETIME/60;
	}
	
	if (save_flash)
	{
		iot_boot_volatile_sect.dhcpd_param.start 		= dhcpserver_config->start;
		iot_boot_volatile_sect.dhcpd_param.end 			= dhcpserver_config->end;
		iot_boot_volatile_sect.dhcpd_param.lease_time 	= dhcpserver_config->lease_time;
		atbmwifi_flash_param_dhcpdconfig_change();
	}
	return;
}

FLASH_FUNC void atbmwifi_dhcpserver_get_config(u32 *start,u32 *end, u32 *lease_time)
{
	*start = dhcpserver_config->start;
	*end = dhcpserver_config->end;
	*lease_time = dhcpserver_config->lease_time;
}
