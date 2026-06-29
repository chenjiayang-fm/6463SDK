#include "lwip/opt.h"
#include "lwip/def.h"
#include "lwip/mem.h"
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/stats.h"
#include "lwip/snmp.h"
#include "lwip/netif.h"
#include "netif/etharp.h"
#include "netif/ppp_oe.h"

#include "cache.h"
#include "ftmac010.h"

#include <string.h>

#define IFNAME0 'e'
#define IFNAME1 'n'
#if 0

#if defined(CONFIG_PLAT_AG101P_4GB)
	#define NTC1  (1<<30)            //non cache
#else					 // 16MB
	#define NTC1  (1<<22)
#endif

#define SET_NTC1_MAPPING(x) ((int)x | NTC1)

struct ethernetif *g_eth;

static void eth_reset_txd_ring(struct ethernetif *eth)
{
	unsigned char *buf = (unsigned char*)((uint32_t)(eth->tx_buf_pool + 3) &~ 3);
	int i;
	for (i = 0; i < MACD_DESCRIPTOR_SLOTS; ++i) {

		eth->txd_base[i].desc0	= 0;
		eth->txd_base[i].desc1	= 0;
		eth->txd_base[i].txb	= buf;
		eth->txd_base[i].next	= &eth->txd_base[i + 1];

		buf += 2048;
	}

	MACD_TXD_SET_EDOTR(&eth->txd_base[MACD_DESCRIPTOR_SLOTS - 1]);
	eth->txd_base[MACD_DESCRIPTOR_SLOTS - 1].next = &eth->txd_base[0];

	eth->txd_iter = eth->txd_base;

}

static void eth_reset_rxd_ring(struct ethernetif *eth)
{
	unsigned char *buf = (unsigned char*)((uint32_t)(eth->rx_buf_pool + 3) &~ 3);
	int i;
	for (i = 0; i < MACD_DESCRIPTOR_SLOTS; ++i) {

		eth->rxd_base[i].desc0	= 1 << MAC_RXDES0_RXDMA_OWN_BIT;
		eth->rxd_base[i].desc1	= (2028 << MAC_RXDES1_RXBUF_SIZE_SHIFT);
		eth->rxd_base[i].rxb	= buf;
		eth->rxd_base[i].next	= &eth->rxd_base[i + 1];

		buf += 2048;
	}
	MACD_RXD_SET_EDORR(&eth->rxd_base[MACD_DESCRIPTOR_SLOTS - 1]);
	eth->rxd_base[MACD_DESCRIPTOR_SLOTS - 1].next = &eth->rxd_base[0];

	eth->rxd_iter = eth->rxd_base;

}

void eth_prnt_hwaddr(uint8_t *hwaddr)
{
	DEBUG(1, 1, "hwaddr: %02x:%02x:%02x:%02x:%02x:%02x\n",
			hwaddr[0], hwaddr[1], hwaddr[2],
			hwaddr[3], hwaddr[4], hwaddr[5]);
}

int eth_get_hwaddr(uint8_t *hwaddr)
{
	uint32_t madr = IN32(MAC_MADR);
	uint32_t ladr = IN32(MAC_LADR);

	if (!madr && !ladr)
		return -1;

	hwaddr[0] = (madr >> 8) & 0xff;
	hwaddr[1] = (madr >> 0) & 0xff;
	hwaddr[2] = (ladr >> 24) & 0xff;
	hwaddr[3] = (ladr >> 16) & 0xff;
	hwaddr[4] = (ladr >> 8) & 0xff;
	hwaddr[5] = (ladr >> 0) & 0xff;

	return 0;
}
void eth_hw_reset(struct ethernetif *eth)
{
	uint32_t core_intl = 0;
	uint8_t *mac_addr = eth->mac_addr;
	volatile int i = 0;

	core_intl = hal_global_int_ctl(HAL_DISABLE_INTERRUPTS);

	/* SW-Reset MAC Controller (require 64 AHB cycles) */
	SETB32(MAC_MACCR, 0);
	SETB32(MAC_MACCR, MAC_MACCR_SW_RST_BIT);
	while (i++ < 100)
		;

	/* 32 IVIC */
#if ( NO_EXTERNAL_INT_CTL == 1 )
	SR_SETB32(NDS32_SR_INT_MASK2,IRQ_ENETMAC_VECTOR);
#else
	/* INTC */

	CLRB32(INTC_HW1_ER, INTC_MAC_BIT);	/* - Disable MAC interrupt */
	SETB32(INTC_HW1_CLR, INTC_MAC_BIT);	/* - Clear MAC interrupt status */
	CLRB32(INTC_HW1_TMR, INTC_MAC_BIT);	/* - Setup MAC interrupt trigger mode - level trigger */
	CLRB32(INTC_HW1_TLR, INTC_MAC_BIT);	/* - Setup MAC interrupt trigger level - assert high */
	SETB32(INTC_HW1_ER, INTC_MAC_BIT);	/* - Enable MAC interrupt */
#endif
	/* MAC - MAC Address */
	if (!IN32(MAC_LADR) && !IN32(MAC_MADR)) {

		uint8_t mac_buf[6];

		OUT32(MAC_MADR, (mac_addr[0] << 8) | mac_addr[1]);
		OUT32(MAC_LADR, (mac_addr[2] << 24) | (mac_addr[3] << 16) | (mac_addr[4] << 8) | mac_addr[5]);

		eth_get_hwaddr(mac_buf);
		eth_prnt_hwaddr(mac_buf);
	}

	/* MAC - Multicast Address Hash Table */
	OUT32(MAC_MAHT0, 0);
	OUT32(MAC_MAHT1, 0);

	/* MAC - IME (Interrupt Enable Register) */
	OUT32(MAC_IME, (1 << MAC_IME_RPKT_FINISH_BIT)
			| (0 << MAC_IME_NORXBUF_BIT)
			| (0 << MAC_IME_XPKT_FINISH_BIT)
			| (0 << MAC_IME_NOTXBUF_BIT)
			| (1 << MAC_IME_XPKT_OK_BIT)
			| (0 << MAC_IME_XPKT_LOST_BIT)
			| (0 << MAC_IME_RPKT_SAV_BIT)
			| (0 << MAC_IME_RPKT_LOST_BIT)
			| (0 << MAC_IME_AHB_ERR_BIT)
			| (1 << MAC_IME_PHYSTS_CHG_BIT));

	/*
	 * MAC - ITC (Interrupt Timer Control)
	 * Current Setting: 0x00001010 (spec suggested: 0x00001010)
	 *   rx - disabled wait time, 3 queued int, rx cycle 5.12/51.2us, 6 rx cycle timeout before int
	 *   tx - disabled wait time, 0 queued int, tx cycle 5.12/51.2us, 0 tx cycle timeout before int
	 */
	OUT32(MAC_ITC, (6 << MAC_ITC_RXINT_CNT_SHIFT)
			| (3 << MAC_ITC_RXINT_THR_SHIFT)
			| (0 << MAC_ITC_RXINT_TIME_SEL_BIT)
			| (0 << MAC_ITC_TXINT_CNT_SHIFT)
			| (0 << MAC_ITC_TXINT_THR_SHIFT)
			| (0 << MAC_ITC_TXINT_TIME_SEL_BIT));

	/*
	 * MAC - DBLAC (DMA Burst Length and Arbitration Control, 0x30)
	 * Current Setting: 0x00000390 (spec suggested: 0x00000390)
	 */
	OUT32(MAC_DBLAC, (0 << MAC_DBLAC_INCR4_EN_BIT)
			| (0 << MAC_DBLAC_INCR8_EN_BIT)
			| (0 << MAC_DBLAC_INCR16_EN_BIT)
			| (MAC_FIFO_512 << MAC_DBLAC_RXFIFO_LTHR_SHIFT)
			| (MAC_FIFO_1024 << MAC_DBLAC_RXFIFO_HTHR_SHIFT)
			| (1 << MAC_DBLAC_RX_THR_EN_BIT)
			| (0 << MAC_DBLAC_INCR_SEL_SHIFT));

	/* MAC - FCR (Flow Control Register) */
	OUT32(MAC_FCR, (4 << MAC_FCR_FC_HIGH_SHIFT)
			| (4 << MAC_FCR_FC_LOW_SHIFT)
			| (0 << MAC_FCR_PAUSE_TIME_SHIFT)
			| (0 << MAC_FCR_FCTHR_EN_BIT)
			| (0 << MAC_FCR_FC_EN_BIT));

	/* MAC - BPR (Back Pressure) */
	OUT32(MAC_BPR, (0 << MAC_BPR_BKJAM_LEN_SHIFT)
			| (4 << MAC_BPR_BK_LOW_SHIFT)
			| (0 << MAC_BPR_BK_MODE_BIT)
			| (0 << MAC_BPR_BK_EN_BIT));

	/* MAC - WOL (Wake On Lan) */
	OUT32(MAC_WOLCR, 0);

	/* MAC - Transmit Ring Base Address */
	OUT32(MAC_TXR_BADR, eth->txd_base);

	/* MAC - Receive Ring Base Address */
	OUT32(MAC_RXR_BADR, eth->rxd_base);

	/*
	 * MAC - APTC (Automatic-Polling Timer Control)
	 * Current Setting: 0x00000000 (spec suggested: 0x00000001)
	 *   rx - disable auto-polling, rx cycle 5.12/51.2us
	 *   tx - disable auto-polling, tx cycle 5.12/51.2us
	 */
	OUT32(MAC_APTC, (1 << MAC_ITC_RXINT_CNT_SHIFT)
			| (0 << MAC_APTC_RXPOLL_TIME_SEL_BIT)
			| (0 << MAC_APTC_TXPOLL_CNT_SHIFT)
			| (0 << MAC_APTC_TXPOLL_TIME_SEL_BIT));

	/* TODO: Query MAC-PHY to setup full- or half-duplex according to the physical media */

	/* MAC - MACCR (MAC Control Register) */
	OUT32(MAC_MACCR, (1 << MAC_MACCR_XDMA_EN_BIT)
			| (1 << MAC_MACCR_RDMA_EN_BIT)
			| (0 << MAC_MACCR_SW_RST_BIT)
			| (0 << MAC_MACCR_LOOP_EN_BIT)
			| (0 << MAC_MACCR_CRC_DIS_BIT)
			| (0 << MAC_MACCR_XMT_EN_BIT)
			| (0 << MAC_MACCR_ENRX_IN_HALFTX_BIT)
			| (1 << MAC_MACCR_RCV_EN_BIT)
			| (0 << MAC_MACCR_HT_MULTI_EN_BIT)
			| (1 << MAC_MACCR_RX_RUNT_BIT)
			| (1 << MAC_MACCR_RX_FLT_BIT)
			| (0 << MAC_MACCR_RCV_ALL_BIT)
			| (1 << MAC_MACCR_CRC_APD_BIT)
			| (1 << MAC_MACCR_FULLDUP_BIT)
			| (0 << MAC_MACCR_RX_MULTIPKT_BIT)
			| (1 << MAC_MACCR_RX_BROADPKT_BIT));

	/* MAC - Write RXPD to transfer ownership of rxds to MAC controller */
	if (eth->init_rx_en)
		OUT32(MAC_RXPD, 0);

	hal_global_int_ctl(core_intl);
}

static void eth_enable_tx(int enable)
{
	uint32_t core_intl;

	core_intl = hal_global_int_ctl(HAL_DISABLE_INTERRUPTS);

	if (enable) {

		SETB32(MAC_MACCR, MAC_MACCR_XMT_EN_BIT);
		SETR32(MAC_IME, MACD_TX_INTS_MASK);
		OUT32(MAC_TXPD, 0);
	}
	else {
		CLRB32(MAC_MACCR, MAC_MACCR_XMT_EN_BIT);
		CLRR32(MAC_IME, MACD_TX_INTS_MASK);
	}

	hal_global_int_ctl(core_intl);
}

static void eth_enable_rx(int enable)
{
	uint32_t core_intl;

	core_intl = hal_global_int_ctl(HAL_DISABLE_INTERRUPTS);

	if (enable) {

		SETB32(MAC_MACCR, MAC_MACCR_RCV_EN_BIT);
		SETR32(MAC_IME, MACD_RX_INTS_MASK);
		OUT32(MAC_RXPD, 0);
	}
	else {
		CLRB32(MAC_MACCR, MAC_MACCR_RCV_EN_BIT);
		CLRR32(MAC_IME, MACD_RX_INTS_MASK);
	}

	hal_global_int_ctl(core_intl);
}

static void eth_lisr(int vector)
{
	static int err_cnt = 0;
	uint32_t mac_isr;

	if (vector != INTC_MAC_BIT)
		hal_system_error(HAL_ERR_UNHANDLED_INTERRUPT);

	mac_isr = IN32(MAC_ISR); /* read & clear the mac int status */
	DEBUG(0, 1, "MAC_ISR: 0x%08lx\n", mac_isr);

	/*
	 * RX status
	 *  [6] RPKT_SAV         rx -> fifo -> ok
	 *  [0] RPKT_FINISH      rx -> rxb -> ok
	 *  [1] NORXBUF          rxb unavailable
	 *  [7] RPKT_LOST        rx lost - rx fifo full
	 * TX status
	 *  [2] XPKT_FINISH      tx -> fifo -> ok
	 *  [3] NOTXBUF          txb unavailable
	 *  [4] XPKT_OK          tx -> phy -> ok
	 *  [5] XPKT_LOST        tx -> phy -> collision
	 * misc
	 *  [8] AHB_ERR          ahb error
	 *  [9] PHYSTS_CHG       link status change
	 */
	if (mac_isr & MAC_ISR_RPKT_FINISH_MASK) {
		/* Disable RX-int before upper layers completed the processing of incoming frame */
		CLRR32(MAC_IME, MACD_RX_INTS_MASK);
		g_eth->hisr_as |= MACD_HISR_AS_FRAME_IN;
	}

	if (mac_isr & MAC_IME_XPKT_OK_MASK) {

		static int g_frame_sent = 0;

		DEBUG(0, 1, "Frame sent count: %d\n", ++g_frame_sent);
		eth_enable_tx(0);
		g_eth->hisr_as |= MACD_HISR_AS_FRAME_SENT;
	}

	if (mac_isr & MAC_IME_PHYSTS_CHG_MASK)
		DEBUG(0, 1, "Physical Link Stat Changed\n");

	if (mac_isr & MAC_ISR_NOTXBUF_MASK)
		DEBUG(0, 1, "MAC_ISR_NOTXBUF_MASK\n");

	if ((mac_isr & MAC_ISR_NORXBUF_MASK)
			|| (mac_isr & MAC_ISR_XPKT_LOST_MASK)
			|| (mac_isr & MAC_ISR_RPKT_LOST_MASK)
			|| (mac_isr & MAC_ISR_AHB_ERR_MASK)) {

		if (mac_isr & MAC_ISR_NORXBUF_MASK)
			DEBUG(1, 1, "MAC_ISR_NORXBUF_MASK\n");

		if (mac_isr & MAC_ISR_XPKT_LOST_MASK)
			DEBUG(1, 1, "MAC_ISR_XPKT_LOST_MASK\n");

		if (mac_isr & MAC_ISR_RPKT_LOST_MASK)
			DEBUG(1, 1, "MAC_ISR_RPKT_LOST_MASK\n");

		if (mac_isr & MAC_ISR_AHB_ERR_MASK)
			DEBUG(1, 1, "MAC_ISR_AHB_ERR_MASK\n");

		rx_desc_dump(g_eth);

		if (err_cnt++ >= 10) {

			DEBUG(1, 1, "Too many errors\n");
			
			hal_global_int_ctl(HAL_DISABLE_INTERRUPTS);

			while (1)
				;
		}
	}

	if (g_eth->hisr_as)
		if(hal_raise_bh(&g_eth->hcb) == HAL_FAILURE)
			KASSERT(0);
	DEBUG(0,1,"Leave\n");
}

extern struct netif g_netif;
static int ethernetif_input(struct netif *netif);

static void eth_hisr(void *param)
{
	uint32_t core_intl;
	uint32_t hisr_as; /* HISR activation state */
	hal_bh_t *bh = param;

	while (1) {

		/* let timeout is infinite go through */
		if(hal_pend_semaphore(&bh->sem, HAL_SUSPEND) == HAL_FAILURE)
			continue;

		core_intl = hal_global_int_ctl(HAL_DISABLE_INTERRUPTS);

		hisr_as = g_eth->hisr_as;
		g_eth->hisr_as = 0;

		hal_global_int_ctl(core_intl);

		if (hisr_as & MACD_HISR_AS_FRAME_SENT) {

#if 0
			/* Signal output function that the data has been sent */
			hal_post_semaphore(&g_eth->tx_sync);
#endif
		}

		if (hisr_as & MACD_HISR_AS_FRAME_IN) {

			static int g_frame_recved = 0;

			/* Send data to registered upper layer interface */
			while (ethernetif_input(&g_netif))
				DEBUG(0, 1, "Frame recieved count: %d\n", ++g_frame_recved);

			/* Re-enable RX-int */
			SETR32(MAC_IME, MACD_RX_INTS_MASK);
			/* MAC - Write TXPD to transfer ownership of txds to MAC controller */
			OUT32(MAC_TXPD, 0);
		}
	}
}

static void eth_reset(struct ethernetif *eth)
{
	eth_enable_tx(0);
	eth_enable_rx(0);
	eth->hisr_as = 0;

	eth_reset_txd_ring(eth);
	eth_reset_rxd_ring(eth);

	eth_hw_reset(eth);
}

static void low_level_output(struct ethernetif *eth, struct pbuf *p)
{
	uint32_t core_intl;
	struct tx_desc *first_txd, *cur_txd, *last_txd;

	int buf_len = 0;
	int tx_len = 0;

#if 0
	hal_pend_semaphore(&eth->tx_sync, 0);
#endif
	DEBUG(0, 1, "packet->tot_len: %d\n", p->tot_len);

	core_intl = hal_global_int_ctl(HAL_DISABLE_INTERRUPTS);

	first_txd = eth->txd_iter;
	cur_txd = first_txd;
	last_txd = first_txd;

	buf_len = eth->mtu;

	while (buf_len < p->tot_len) {

		buf_len += eth->mtu;
		last_txd = last_txd->next;
	}

	eth->txd_iter = last_txd->next;

	hal_global_int_ctl(core_intl);

	for (cur_txd = first_txd; cur_txd != last_txd->next; cur_txd = cur_txd->next){

		/* TXDSE2: TXB */
		int len = pbuf_copy_partial(p, cur_txd->txb, eth->mtu, tx_len);

		DEBUG(0, 1, "tot_len: %d, tx_len: %d, len: %d, mtu: %d\n", p->tot_len, tx_len, len, eth->mtu);

		/* TXDES1: BUF_SZ, LTS, FTS, TX2FIC, TXIC, EDOTR */
		MACD_TXD_SET_TXB_SIZE(cur_txd, len);
		MACD_TXD_CLR_FTS(cur_txd);
		MACD_TXD_CLR_LTS(cur_txd);

		tx_len += len;

	}

	if (tx_len < 60) {

		memset(last_txd->txb + tx_len, '\0', 60 - tx_len);
		MACD_TXD_SET_TXB_SIZE(last_txd, 60);
	}

	MACD_TXD_SET_FTS(first_txd, 0, 1);
	MACD_TXD_SET_LTS(last_txd);

	/*
	 * When the frame contains more than one txd, accroding to the spec,
	 * the first txd needs to be set last. So we begin with the second txd,
	 * and after all other txd are prepared, then back to the first one.
	 */
	if (first_txd != last_txd) {

		/* TXDES0: TXPKT_LATECOL, TXPKT_EXCOL, TXDMA_OWN */
		for (cur_txd = first_txd->next; cur_txd != last_txd; cur_txd = cur_txd->next)
			MACD_TXD_SET_DMA_OWN(cur_txd);
	}

	/* TXDES0: TXPKT_LATECOL, TXPKT_EXCOL, TXDMA_OWN */
	MACD_TXD_SET_DMA_OWN(first_txd);

	eth_enable_tx(1);

	/* MAC - Write TXPD to transfer ownership of txds to MAC controller */
	OUT32(MAC_TXPD, 0);
}

static struct pbuf *low_level_input(struct ethernetif *eth)
{
	struct rx_desc *done_iter = eth->rxd_done_iter;

	struct pbuf *p, *q;
	int len;

	if (MACD_RXD_PROBE_DMA_OWN(done_iter) || !MACD_RXD_PROBE_FRS(done_iter))
		return NULL;

	len = MACD_RXD_GET_RFL(done_iter);

	MACD_RXD_SET_DMA_OWN(done_iter);
	p = pbuf_alloc(PBUF_RAW, len, PBUF_POOL);
	DEBUG(0, 1, "data len:%d, p->tot_lan:%d\n", len, p->tot_len);
	if (p) {

		unsigned char *src = done_iter->rxb;
		int left = len;
		q = p;

		while (left > 0) {

			int copied = q->len < left ? q->len : left;
			memcpy(q->payload, src, copied);
			src += copied;
			left -= copied;

			q = q->next;
		}
		LINK_STATS_INC(link.recv);
	}
	else {
		/* drop packet(); */
		LINK_STATS_INC(link.memerr);
		LINK_STATS_INC(link.drop);
	}


	eth->rxd_done_iter = done_iter->next;
	return p;
}

static void low_level_init(struct netif *netif)
{
	struct ethernetif *eth;
	uint8_t *eth_hisr_stack;

	eth = malloc(sizeof(struct ethernetif));
	KASSERT(eth);

	g_eth = eth;

	hal_register_isr(INTC_MAC_BIT, eth_lisr, (void*)0);

	eth_hisr_stack = malloc(MACD_HISR_STACK_SIZE);
	KASSERT(eth_hisr_stack);

	eth->hcb.th.fn     = eth_hisr;
	eth->hcb.th.arg    = &eth->hcb;
	eth->hcb.th.ptos   = &eth_hisr_stack[MACD_HISR_STACK_SIZE - 1];
	eth->hcb.th.stack_size = MACD_HISR_STACK_SIZE;
	eth->hcb.th.prio   = CONFIG_MACD_HISR_PRIORITY;
	eth->hcb.th.name   = "Ethif BH";

	if(hal_create_bh(&eth->hcb) == HAL_FAILURE)
		DEBUG(1,1,"failed\n");

	/* Add By Junior 2013.07.22*/
	/* Origianl set rxd 16byte aligned */
	/* Change to cache line aligned    */
#if defined(CONFIG_CACHE_SUPPORT)
	eth->txd_orig = malloc(sizeof(struct tx_desc) * MACD_DESCRIPTOR_SLOTS + CACHE_LINE_SIZE(DCACHE));
	KASSERT(eth->txd_orig);
	eth->txd_base = (struct tx_desc*)(((uint32_t)eth->txd_orig + CACHE_LINE_SIZE(DCACHE)-1) &~ (CACHE_LINE_SIZE(DCACHE)-1));

	eth->rxd_orig = malloc(sizeof(struct rx_desc) * MACD_DESCRIPTOR_SLOTS + CACHE_LINE_SIZE(DCACHE));
	KASSERT(eth->rxd_orig);
	eth->rxd_base = (struct rx_desc*)(((uint32_t)eth->rxd_orig + CACHE_LINE_SIZE(DCACHE)-1) &~(CACHE_LINE_SIZE(DCACHE)-1));
	eth->rxd_done_iter = eth->rxd_base;
#else
        eth->txd_orig = malloc(sizeof(struct tx_desc) * MACD_DESCRIPTOR_SLOTS + 16);
        KASSERT(eth->txd_orig);
        eth->txd_base = (struct tx_desc*)(((uint32_t)eth->txd_orig + 15) &~ 15);

        eth->rxd_orig = malloc(sizeof(struct rx_desc) * MACD_DESCRIPTOR_SLOTS + 16);
        KASSERT(eth->rxd_orig);
        eth->rxd_base = (struct rx_desc*)(((uint32_t)eth->rxd_orig + 15) &~ 15);
        eth->rxd_done_iter = eth->rxd_base;	
	
	
#endif
	eth->tx_buf_pool = malloc(2048 * MACD_DESCRIPTOR_SLOTS + 4);
	KASSERT(eth->tx_buf_pool);

	eth->rx_buf_pool = malloc(2048 * MACD_DESCRIPTOR_SLOTS + 4);
	KASSERT(eth->rx_buf_pool);
	
	/* Add by JUNIOR 
 	 * set non-cache */
#if defined(CONFIG_CACHE_SUPPORT)
	eth->txd_orig = (unsigned char *) SET_NTC1_MAPPING(eth->txd_orig);
	eth->txd_base = (struct tx_desc*) SET_NTC1_MAPPING(eth->txd_base);
	eth->rxd_orig = (unsigned char *) SET_NTC1_MAPPING(eth->rxd_orig);
	eth->rxd_base = (struct rx_desc*) SET_NTC1_MAPPING(eth->rxd_base);
	eth->tx_buf_pool = (unsigned char*) SET_NTC1_MAPPING(eth->tx_buf_pool);
	eth->rx_buf_pool = (unsigned char*) SET_NTC1_MAPPING(eth->rx_buf_pool);
	eth->rxd_done_iter = (struct rx_desc*) SET_NTC1_MAPPING(eth->rxd_done_iter);
#endif

#if 0
	hal_create_semaphore(&eth->tx_sync, 1, 0);
#endif
	memcpy(&eth->mac_addr, &netif->hwaddr, ETHARP_HWADDR_LEN);

	eth->init_rx_en = 1;
	eth->mtu = MACD_TXB_SIZE < 1500 ? MACD_TXB_SIZE : 1500;

	eth_reset(eth);

	netif->state = eth;
	netif->mtu = eth->mtu;
	netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_LINK_UP;
}

static err_t ethernetif_output(struct netif *netif, struct pbuf *p)
{
	low_level_output(netif->state, p);

	LINK_STATS_INC(link.xmit);

	return ERR_OK;
}

static int ethernetif_input(struct netif *netif)
{
	struct eth_hdr *ethhdr;
	struct pbuf *p;

	p = low_level_input(netif->state);
	if (!p)
		return 0;

	/* points to packet payload, which starts with an Ethernet header */
	ethhdr = p->payload;

	switch (htons(ethhdr->type)) {
		case ETHTYPE_IP:
		case ETHTYPE_ARP:
#if PPPOE_SUPPORT
		case ETHTYPE_PPPOEDISC:
		case ETHTYPE_PPPOE:
#endif
			/* full packet send to tcpip_thread to process */
			if (netif->input(p, netif) != ERR_OK) {

				DEBUG(1, 1, "ethernetif_input: IP input error\n");
				pbuf_free(p);
				p = NULL;
			}
			break;

		default:
			DEBUG(1, 1, "Unhandled Ethernet Frame\n");
			pbuf_free(p);
			p = NULL;
			break;
	}

	return 1;
}

err_t ethernetif_init(struct netif *netif)
{
	unsigned char hwaddr[6];
#if LWIP_NETIF_HOSTNAME
	netif->hostname = "lwip";
#endif
	NETIF_INIT_SNMP(netif, snmp_ifType_ethernet_cseth, 0);

	netif->name[0] = IFNAME0;
	netif->name[1] = IFNAME1;
	netif->hwaddr_len = ETHARP_HWADDR_LEN;

	/* provide an fake mac address in case bootcode didn't do so */
	if (eth_get_hwaddr(hwaddr) == -1 )
		memcpy(&netif->hwaddr, "\x00\x11\x22\x33\x44\x55", ETHARP_HWADDR_LEN);
	else
		memcpy(&netif->hwaddr, hwaddr, ETHARP_HWADDR_LEN);

	netif->output = etharp_output;
	netif->linkoutput = ethernetif_output;
	netif->input = ethernet_input;

	low_level_init(netif);

	return ERR_OK;
}
#endif 
