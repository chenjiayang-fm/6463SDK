/*****************************************************************************
 *
 *            Copyright Andes Technology Corporation 2007-2008
 *                         All Rights Reserved.
 *
 *  Revision History:
 *
 *    Apr.03.2008     Created.
 ****************************************************************************/

#ifndef __MACD_H__
#define __MACD_H__

#include <hal.h>

/* non-zero to bypass OS intervention for I/O requests as long as possible */
#define MACD_OOS_RESET_THRESHOLD	3

/* Tx/Rx Ring */
#define MACD_DESCRIPTOR_SLOTS		16

/* HISR definitions */
#define MACD_HISR_PRIORITY		2	/* 0: highest, 2: lowest */
#define MACD_HISR_STACK_SIZE		8192	/* Please align to 32-bit */

#define MACD_TX_INTS_MASK (			\
		MAC_IME_NOTXBUF_MASK |		\
		MAC_IME_XPKT_OK_MASK |		\
		MAC_IME_XPKT_LOST_MASK)

#define MACD_RX_INTS_MASK (			\
		MAC_IME_RPKT_FINISH_MASK |	\
		MAC_IME_NORXBUF_MASK |		\
		MAC_IME_RPKT_LOST_MASK)

#define MACD_TXB_SIZE			2028
#define MACD_RXB_SIZE			2028

#define MACD_TX_TIMEOUT			1200 /* 12 sec */
#define MACD_RX_TIMEOUT			0x3000

struct tx_desc
{
	uint32_t	desc0;
	uint32_t	desc1;
	unsigned char	*txb;
	struct tx_desc	*next;

} __attribute__((__packed__));

struct rx_desc
{
	uint32_t	desc0;
	uint32_t	desc1;
	unsigned char	*rxb;
	struct rx_desc	*next;

} __attribute__((__packed__));

/* tx descriptor supplemental macros */
#define MACD_TXD_PROBE_LATE_COL(txd)	((txd)->desc0 & MAC_TXDES0_LATECOL_MASK)
#define MACD_TXD_PROBE_EXS_COL(txd)	((txd)->desc0 & MAC_TXDES0_EXSCOL_MASK)
#define MACD_TXD_PROBE_DMA_OWN(txd)	((txd)->desc0 & MAC_TXDES0_TXDMA_OWN_MASK)
#define MACD_TXD_CLR_DMA_OWN(txd)	((txd)->desc0 &= ~MAC_TXDES0_TXDMA_OWN_MASK)
#define MACD_TXD_SET_DMA_OWN(txd)	((txd)->desc0 |= MAC_TXDES0_TXDMA_OWN_MASK)

#define MACD_TXD_CLR_TXB_SIZE(txd, sz)	((txd)->desc1 = ((txd)->desc1 & ~MAC_TXDES1_TXBUF_SIZE_MASK))
#define MACD_TXD_SET_TXB_SIZE(txd, sz)	((txd)->desc1 = ((txd)->desc1 & ~MAC_TXDES1_TXBUF_SIZE_MASK) | \
		((sz) & MAC_TXDES1_TXBUF_SIZE_MASK))

#define MACD_TXD_CLR_LTS(txd)		((txd)->desc1 &= ~MAC_TXDES1_LTS_MASK)
#define MACD_TXD_SET_LTS(txd)		((txd)->desc1 |= MAC_TXDES1_LTS_MASK)

#define MACD_TXD_CLR_FTS(txd)		((txd)->desc1 = (((txd)->desc1) & ~(MAC_TXDES1_FTS_MASK | \
				MAC_TXDES1_TX2FIC_MASK | MAC_TXDES1_TXIC_MASK)))

#define MACD_TXD_SET_FTS(txd, fi, ti)   ((txd)->desc1 = (((txd)->desc1) | (MAC_TXDES1_FTS_MASK | \
				(((fi) << MAC_TXDES1_TX2FIC_BIT) & MAC_TXDES1_TX2FIC_MASK) | \
				(((ti) << MAC_TXDES1_TXIC_BIT) & MAC_TXDES1_TXIC_MASK))))

#define MACD_TXD_CLR_EDOTR(txd)		((txd)->desc1 &= ~MAC_TXDES1_EDOTR_MASK)
#define MACD_TXD_SET_EDOTR(txd)		((txd)->desc1 |= MAC_TXDES1_EDOTR_MASK)

#define MACD_TXD_CLR_TXB(txd)		((txd)->txb = 0)
#define MACD_TXD_SET_TXB(txd, p)	((txd)->txb = (p))

/* rx descriptor supplemental macros */
#define MACD_RXD_GET_RFL(rxd)		((rxd)->desc0 & MAC_RXDES0_RFL_MASK)
#define MACD_RXD_PROBE_MULTICAST(rxd)	((rxd)->desc0 & MAC_RXDES0_MULTICAST_MASK)
#define MACD_RXD_PROBE_BROADCAST(rxd)	((rxd)->desc0 & MAC_RXDES0_BROADCAST_MASK)
#define MACD_RXD_PROBE_RX_ERR(rxd)	((rxd)->desc0 & MAC_RXDES0_RX_ERR_MASK)
#define MACD_RXD_PROBE_CRC_ERR(rxd)	((rxd)->desc0 & MAC_RXDES0_CRC_ERR_MASK)
#define MACD_RXD_PROBE_FTL(rxd)		((rxd)->desc0 & MAC_RXDES0_FTL_MASK)
#define MACD_RXD_PROBE_RUNT(rxd)	((rxd)->desc0 & MAC_RXDES0_RUNT_MASK)
#define MACD_RXD_PROBE_ODD_NB(rxd)	((rxd)->desc0 & MAC_RXDES0_RX_ODD_NB_MASK)
#define MACD_RXD_PROBE_LRS(rxd)		((rxd)->desc0 & MAC_RXDES0_LRS_MASK)
#define MACD_RXD_PROBE_FRS(rxd)		((rxd)->desc0 & MAC_RXDES0_FRS_MASK)
#define MACD_RXD_PROBE_DMA_OWN(rxd)	((rxd)->desc0 & MAC_RXDES0_RXDMA_OWN_MASK)
#define MACD_RXD_CLR_DMA_OWN(rxd)	((rxd)->desc0 &= ~MAC_RXDES0_RXDMA_OWN_MASK)
#define MACD_RXD_SET_DMA_OWN(rxd)	((rxd)->desc0 |= MAC_RXDES0_RXDMA_OWN_MASK)

#define MACD_RXD_SET_RXB_SIZE(rxd, sz)	((rxd)->desc1 = ((rxd)->desc1 & ~MAC_RXDES1_RXBUF_SIZE_MASK) |\
		((uint32_t)(sz) & MAC_RXDES1_RXBUF_SIZE_MASK))
#define MACD_RXD_CLR_EDORR(rxd)		((rxd)->desc1 &= ~MAC_RXDES1_EDORR_MASK)
#define MACD_RXD_SET_EDORR(rxd)		((rxd)->desc1 |= MAC_RXDES1_EDORR_MASK)
#define MACD_RXD_SET_CTRL(rxd, sz, eor)	((rxd)->desc1 = (((sz) & MAC_RXDES1_RXBUF_SIZE_MASK) |\
			(((uint32_t)(eor) << MAC_RXDES1_EDORR_BIT) & MAC_RXDES1_EDORR_MASK)))

#define MACD_RXD_CLR_RXB(rxd)		((rxd)->rxb = 0)
#define MACD_RXD_SET_RXB(rxd, p)	((rxd)->rxb = (uint32_t)(p))

enum MACD_HISR_AS
{
	MACD_HISR_AS_FRAME_IN	= 0x00000001, /* Input MAC frame is available */
	MACD_HISR_AS_FRAME_SENT	= 0x00000002, /* Output MAC frame is completed */
};

/* Driver data structure, one instance per driver life cycle */
struct ethernetif
{
	/* Packing of various short parameters */
	uint8_t		hisr_as;	/* HISR activation state */
	hal_bh_t	hcb;

	uint8_t		mac_addr[6];	/* MAC address, valid: mac_addr[0] ~ mac_addr[5] */
	uint8_t		init_rx_en;	/* enable tx/rx during initialization */
	int		mtu;

	/* Synchronization */
	hal_semaphore_t	tx_sync;	/* control tx access */

	/* TX buff */
	unsigned char	*tx_buf_pool;
	unsigned char	*txd_orig;	/* The first entry in the tx descriptor ring */
	struct tx_desc	*txd_base;	/* The base address of the entire tx buffer */
	struct tx_desc	*txd_iter;	/* The next descriptor entry to start tx operations */

	/* RX buff */
	unsigned char	*rx_buf_pool;
	unsigned char	*rxd_orig;	/* The first entry in the rx descriptor ring */
	struct rx_desc	*rxd_base;	/* The base address of the entire rx buffer */
	struct rx_desc	*rxd_iter;	/* The next descriptor entry to start reading when rx interrupt got triggered */
	struct rx_desc	*rxd_done_iter;	/* The next descriptor entry to start reading when rx interrupt got triggered */

};

static inline int tx_desc_idx(struct ethernetif *eth, struct tx_desc *desc)
{
	return desc - eth->txd_base;
}

static inline int rx_desc_idx(struct ethernetif *eth, struct rx_desc *desc)
{
	return desc - eth->rxd_base;
}

static inline void rx_desc_dump(struct ethernetif *eth)
{
	struct rx_desc *idx = eth->rxd_base;

	do {
		DEBUG(1, 1, "%s[%02d] desc0: 0x%08lx, desc1: 0x%08lx\n",
				(idx == eth->rxd_done_iter) ? "->":"  ", rx_desc_idx(eth, idx), idx->desc0, idx->desc1);
		idx = idx->next;
	} while (idx != eth->rxd_base);

}

static inline void tx_desc_dump(struct ethernetif *eth)
{
	struct tx_desc *idx = eth->txd_base;

	do {
		DEBUG(1, 1, "%s[%02d] desc0: 0x%08lx, desc1: 0x%08lx\n",
				(idx == eth->txd_iter) ? "->":"  ", tx_desc_idx(eth, idx), idx->desc0, idx->desc1);
		idx = idx->next;
	} while (idx != eth->txd_base);

}
#endif /* __MACD_H__ */
