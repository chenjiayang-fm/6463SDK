#ifndef __MAC80211_H__
#define __MAC80211_H__

enum nl80211_iftype {
	NL80211_IFTYPE_STATION,
	NL80211_IFTYPE_AP,
	NL80211_IFTYPE_APSTA,
	NL80211_IFTYPE_ADHOC,
	NL80211_IFTYPE_MONITOR,
	NL80211_IFTYPE_P2P_CLIENT,
	NL80211_IFTYPE_P2P_GO,

	/* keep last */
	NUM_NL80211_IFTYPES,
	NL80211_IFTYPE_MAX = NUM_NL80211_IFTYPES - 1
};

/**
 * enum nl80211_band - Frequency band
 * @NL80211_BAND_2GHZ: 2.4 GHz ISM band
 * @NL80211_BAND_5GHZ: around 5 GHz band (4.9 - 5.7 GHz)
 */
enum nl80211_band {
	NL80211_BAND_2GHZ,
	NL80211_BAND_5GHZ,
};

/**
 * enum atbmwifi_ieee80211_band - supported frequency bands
 *
 * The bands are assigned this way because the supported
 * bitrates differ in these bands.
 *
 * @IEEE80211_BAND_2GHZ: 2.4GHz ISM band
 * @IEEE80211_BAND_5GHZ: around 5GHz band (4.9-5.7)
 * @IEEE80211_NUM_BANDS: number of defined bands
 */
enum atbmwifi_ieee80211_band {
	IEEE80211_BAND_2GHZ = NL80211_BAND_2GHZ,
	IEEE80211_BAND_5GHZ = NL80211_BAND_5GHZ,
	/* keep last */
	IEEE80211_NUM_BANDS
};
/**
 * enum atbmwifi_ieee80211_ac_numbers - AC numbers as used in mac80211
 * @IEEE80211_AC_VO: voice
 * @IEEE80211_AC_VI: video
 * @IEEE80211_AC_BE: best effort
 * @IEEE80211_AC_BK: background
 */
enum atbmwifi_ieee80211_ac_numbers {
	IEEE80211_AC_VO		= 0,
	IEEE80211_AC_VI		= 1,
	IEEE80211_AC_BE		= 2,
	IEEE80211_AC_BK		= 3,
};
#define IEEE80211_NUM_ACS	4

struct atbmwifi_ieee80211_rx_status {
	//u64 mactime;
	enum atbmwifi_ieee80211_band band;
	u8 antenna;
	u16 freq;
	s8 signal;
	u8 rate_idx;
//	u8 reserve[2];
	u8 if_id;
	u8 link_id;
	int flag;
	//unsigned int rx_flags;
	u8 *arg_point;
};

enum mac80211_rx_flags {
	RX_FLAG_MMIC_ERROR	= 1<<0,
	RX_FLAG_DECRYPTED	= 1<<1,
	RX_FLAG_MMIC_STRIPPED	= 1<<3,
	RX_FLAG_IV_STRIPPED	= 1<<4,
	RX_FLAG_FAILED_FCS_CRC	= 1<<5,
	RX_FLAG_FAILED_PLCP_CRC = 1<<6,
	RX_FLAG_MACTIME_MPDU	= 1<<7,
	RX_FLAG_SHORTPRE	= 1<<8,
	RX_FLAG_HT		= 1<<9,
	RX_FLAG_40MHZ		= 1<<10,
	RX_FLAG_SHORT_GI	= 1<<11,
};



#define BASIC_RATE_MASK 0x80

enum rate_flags {
	IEEE80211_RT_11B		= BIT(0),
	IEEE80211_RT_11G		= BIT(1),
	IEEE80211_RT_11N		= BIT(2),
	IEEE80211_RT_BASIC		= BASIC_RATE_MASK,/*must be BIT7*/
};

/**
 * struct atbmwifi_ieee80211_rate - bitrate definition
 *
 * This structure describes a bitrate that an 802.11 PHY can
 * operate with. The two values @hw_value and @hw_value_short
 * are only for driver use when pointers to this structure are
 * passed around.
 *
 * @flags: rate-specific flags
 * @bitrate: bitrate in units of 100 Kbps
 * @hw_value: driver/hardware value for this rate
 * @hw_value_short: driver/hardware value for this rate when
 *	short preamble is used
 */
struct atbmwifi_ieee80211_rate {
	//u32 flags;
	u16 bitrate;
	u8 hw_value;
	u8 rate_flag;
}__packed;

/**
 * enum mac80211_tx_control_flags - flags to describe transmission information/status
 *
 * These flags are used with the @flags member of &ieee80211_tx_info.
 *
 * @IEEE80211_TX_CTL_REQ_TX_STATUS: require TX status callback for this frame.
 * @IEEE80211_TX_CTL_ASSIGN_SEQ: The driver has to assign a sequence
 *	number to this frame, taking care of not overwriting the fragment
 *	number and increasing the sequence number only when the
 *	IEEE80211_TX_CTL_FIRST_FRAGMENT flag is set. mac80211 will properly
 *	assign sequence numbers to QoS-data frames but cannot do so correctly
 *	for non-QoS-data and management frames because beacons need them from
 *	that counter as well and mac80211 cannot guarantee proper sequencing.
 *	If this flag is set, the driver should instruct the hardware to
 *	assign a sequence number to the frame or assign one itself. Cf. IEEE
 *	802.11-2007 7.1.3.4.1 paragraph 3. This flag will always be set for
 *	beacons and always be clear for frames without a sequence number field.
 * @IEEE80211_TX_CTL_NO_ACK: tell the low level not to wait for an ack
 * @IEEE80211_TX_CTL_CLEAR_PS_FILT: clear powersave filter for destination
 *	station
 * @IEEE80211_TX_CTL_FIRST_FRAGMENT: this is a first fragment of the frame
 * @IEEE80211_TX_CTL_SEND_AFTER_DTIM: send this frame after DTIM beacon
 * @IEEE80211_TX_CTL_AMPDU: this frame should be sent as part of an A-MPDU
 * @IEEE80211_TX_CTL_INJECTED: Frame was injected, internal to mac80211.
 * @IEEE80211_TX_STAT_TX_FILTERED: The frame was not transmitted
 *	because the destination STA was in powersave mode. Note that to
 *	avoid race conditions, the filter must be set by the hardware or
 *	firmware upon receiving a frame that indicates that the station
 *	went to sleep (must be done on device to filter frames already on
 *	the queue) and may only be unset after mac80211 gives the OK for
 *	that by setting the IEEE80211_TX_CTL_CLEAR_PS_FILT (see above),
 *	since only then is it guaranteed that no more frames are in the
 *	hardware queue.
 * @IEEE80211_TX_STAT_ACK: Frame was acknowledged
 * @IEEE80211_TX_STAT_AMPDU: The frame was aggregated, so status
 * 	is for the whole aggregation.
 * @IEEE80211_TX_STAT_AMPDU_NO_BACK: no block ack was returned,
 * 	so consider using block ack request (BAR).
 * @IEEE80211_TX_CTL_RATE_CTRL_PROBE: internal to mac80211, can be
 *	set by rate control algorithms to indicate probe rate, will
 *	be cleared for fragmented frames (except on the last fragment)
 * @IEEE80211_TX_INTFL_NEED_TXPROCESSING: completely internal to mac80211,
 *	used to indicate that a pending frame requires TX processing before
 *	it can be sent out.
 * @IEEE80211_TX_INTFL_RETRIED: completely internal to mac80211,
 *	used to indicate that a frame was already retried due to PS
 * @IEEE80211_TX_INTFL_DONT_ENCRYPT: completely internal to mac80211,
 *	used to indicate frame should not be encrypted
 * @IEEE80211_TX_CTL_POLL_RESPONSE: This frame is a response to a poll
 *	frame (PS-Poll or uAPSD) and should be sent although the station
 *	is in powersave mode.
 * @IEEE80211_TX_CTL_MORE_FRAMES: More frames will be passed to the
 *	transmit function after the current frame, this can be used
 *	by drivers to kick the DMA queue only if unset or when the
 *	queue gets full.
 * @IEEE80211_TX_INTFL_RETRANSMISSION: This frame is being retransmitted
 *	after TX status because the destination was asleep, it must not
 *	be modified again (no seqno assignment, crypto, etc.)
 * @IEEE80211_TX_INTFL_NL80211_FRAME_TX: Frame was requested through nl80211
 *	MLME command (internal to mac80211 to figure out whether to send TX
 *	status to user space)
 * @IEEE80211_TX_CTL_LDPC: tells the driver to use LDPC for this frame
 * @IEEE80211_TX_CTL_STBC: Enables Space-Time Block Coding (STBC) for this
 *	frame and selects the maximum number of streams that it can use.
 * @IEEE80211_TX_CTL_TX_OFFCHAN: Marks this packet to be transmitted on
 *	the off-channel channel when a remain-on-channel offload is done
 *	in hardware -- normal packets still flow and are expected to be
 *	handled properly by the device.
 * @IEEE80211_TX_INTFL_TKIP_MIC_FAILURE: Marks this packet to be used for TKIP
 *	testing. It will be sent out with incorrect Michael MIC key to allow
 *	TKIP countermeasures to be tested.
 * @IEEE80211_TX_CTL_NO_CCK_RATE: This frame will be sent at non CCK rate.
 *	This flag is actually used for management frame especially for P2P
 *	frames not being sent at CCK rate in 2GHz band.
 * @IEEE80211_TX_STATUS_EOSP: This packet marks the end of service period,
 *	when its status is reported the service period ends. For frames in
 *	an SP that mac80211 transmits, it is already set; for driver frames
 *	the driver may set this flag. It is also used to do the same for
 *	PS-Poll responses.
 * @IEEE80211_TX_CTL_USE_MINRATE: This frame will be sent at lowest rate.
 *	This flag is used to send nullfunc frame at minimum rate when
 *	the nullfunc is used for connection monitoring purpose.
 * @IEEE80211_TX_CTL_DONTFRAG: Don't fragment this packet even if it
 *	would be fragmented by size (this is optional, only used for
 *	monitor injection).
 *
 * Note: If you have to add new flags to the enumeration, then don't
 *	 forget to update %IEEE80211_TX_TEMPORARY_FLAGS when necessary.
 */
enum mac80211_tx_control_flags
{
	IEEE80211_TX_CTL_REQ_TX_STATUS = BIT(0),
	IEEE80211_TX_CTL_ASSIGN_SEQ = BIT(1),
	IEEE80211_TX_CTL_NO_ACK = BIT(2),
	IEEE80211_TX_CTL_CLEAR_PS_FILT = BIT(3),
	IEEE80211_TX_CTL_FIRST_FRAGMENT = BIT(4),
	IEEE80211_TX_CTL_SEND_AFTER_DTIM = BIT(5),
	IEEE80211_TX_CTL_AMPDU = BIT(6),
	IEEE80211_TX_CTL_INJECTED = BIT(7),
	IEEE80211_TX_CTL_QOS = BIT(8),
	IEEE80211_TX_STAT_ACK = BIT(9),
	IEEE80211_TX_CTL_8023 = BIT(10),
	IEEE80211_TX_UCAST    = BIT(11),
	IEEE80211_TX_CTL_MORE	  = BIT(12),
	IEEE80211_TX_2BYTTES_OFF             = BIT(13),
	IEEE80211_TX_INTFL_NEED_TXPROCESSING = BIT(14),
	IEEE80211_TX_CTL_EOSP				 = BIT(15),
	IEEE80211_TX_INTFL_DONT_ENCRYPT		= BIT(16),
	IEEE80211_TX_CTL_POLL_RESPONSE		= BIT(17),
	IEEE80211_TX_CTL_MORE_FRAMES		= BIT(18),
	IEEE80211_TX_INTFL_RETRANSMISSION	= BIT(19),
	IEEE80211_TX_HANDSHAKE			    = BIT(20),
	/* hole at 20, use later */
	IEEE80211_TX_INTFL_NL80211_FRAME_TX	= BIT(21),
	IEEE80211_TX_FIXED_RATE			= BIT(22),
	IEEE80211_TX_FIXED_CWM500		= BIT(23),
	IEEE80211_TX_CTL_TX_OFFCHAN		= BIT(25),
	IEEE80211_TX_CTL_NO_CCK_RATE		= BIT(27),
	IEEE80211_TX_STATUS_EOSP		= BIT(28),
	IEEE80211_TX_CTL_USE_MINRATE		= BIT(29),
	IEEE80211_TX_CTL_DONTFRAG		= BIT(30),
	IEEE80211_TX_AP_HANDLE_STATUS	= BIT(31),
};



#define HT_CAP_INFO_LDPC_CODING_CAP		((u16) BIT(0))
#define HT_CAP_INFO_SUPP_CHANNEL_WIDTH_SET	((u16) BIT(1))
#define HT_CAP_INFO_SMPS_MASK			((u16) (BIT(2) | BIT(3)))
#define HT_CAP_INFO_SMPS_STATIC			((u16) 0)
#define HT_CAP_INFO_SMPS_DYNAMIC		((u16) BIT(2))
#define HT_CAP_INFO_SMPS_DISABLED		((u16) (BIT(2) | BIT(3)))
#define HT_CAP_INFO_GREEN_FIELD			((u16) BIT(4))
#define HT_CAP_INFO_SHORT_GI20MHZ		((u16) BIT(5))
#define HT_CAP_INFO_SHORT_GI40MHZ		((u16) BIT(6))
#define HT_CAP_INFO_TX_STBC			((u16) BIT(7))
#define HT_CAP_INFO_RX_STBC_MASK		((u16) (BIT(8) | BIT(9)))
#define HT_CAP_INFO_RX_STBC_1			((u16) BIT(8))
#define HT_CAP_INFO_RX_STBC_12			((u16) BIT(9))
#define HT_CAP_INFO_RX_STBC_123			((u16) (BIT(8) | BIT(9)))
#define HT_CAP_INFO_DELAYED_BA			((u16) BIT(10))
#define HT_CAP_INFO_MAX_AMSDU_SIZE		((u16) BIT(11))
#define HT_CAP_INFO_DSSS_CCK40MHZ		((u16) BIT(12))
#define HT_CAP_INFO_PSMP_SUPP			((u16) BIT(13))
#define HT_CAP_INFO_40MHZ_INTOLERANT		((u16) BIT(14))
#define HT_CAP_INFO_LSIG_TXOP_PROTECT_SUPPORT	((u16) BIT(15))


#define EXT_HT_CAP_INFO_PCO			((u16) BIT(0))
#define EXT_HT_CAP_INFO_TRANS_TIME_OFFSET	1
#define EXT_HT_CAP_INFO_MCS_FEEDBACK_OFFSET	8
#define EXT_HT_CAP_INFO_HTC_SUPPORTED		((u16) BIT(10))
#define EXT_HT_CAP_INFO_RD_RESPONDER		((u16) BIT(11))




/* Rx MCS bitmask is in the first 77 bits of supported_mcs_set */
#define IEEE80211_HT_MCS_MASK_LEN 10

struct atbmwifi_ieee80211_ht_capabilities {
	le16 ht_capabilities_info;
	u8 a_mpdu_params;
	u8 supported_mcs_set[16];
	le16 ht_extended_capabilities;
	le32 tx_bf_capability_info;
	u8 asel_capabilities;
} __packed;


struct atbmwifi_ieee80211_ht_operation {
	u8 control_chan;
	u8 ht_param;
	le16 operation_mode;
	le16 stbc_param;
	u8 basic_set[16];
}__packed;

/**
 * struct atbmwifi_ieee80211_channel - channel definition
 *
 * This structure describes a single channel for use
 * with cfg80211.
 *
 * @center_freq: center frequency in MHz
 * @hw_value: hardware-specific value for the channel
 * @flags: channel flags from &enum atbmwifi_ieee80211_channel_flags.
 * @orig_flags: channel flags at registration time, used by regulatory
 *	code to support devices with additional restrictions
 * @band: band this channel belongs to.
 * @max_antenna_gain: maximum antenna gain in dBi
 * @max_power: maximum transmission power (in dBm)
 * @beacon_found: helper to regulatory code to indicate when a beacon
 *	has been found on this channel. Use regulatory_hint_found_beacon()
 *	to enable this, this is useful only on 5 GHz band.
 * @orig_mag: internal use
 * @orig_mpwr: internal use
 */
struct atbmwifi_ieee80211_channel {
	//enum atbmwifi_ieee80211_band band;
	s32 max_power;
	u16 hw_value;
	//bool beacon_found;
	u16 center_freq;
	u16 flags;
	//int max_antenna_gain;
	//u32 orig_flags;
	//int orig_mag, orig_mpwr;
};
/**
 * struct atbmwifi_ieee80211_sta_ht_cap - STA's HT capabilities
 *
 * This structure describes most essential parameters needed
 * to describe 802.11n HT capabilities for an STA.
 *
 * @ht_supported: is HT supported by the STA
 * @cap: HT capabilities map as described in 802.11n spec
 * @ampdu_factor: Maximum A-MPDU length factor
 * @ampdu_density: Minimum A-MPDU spacing
 * @mcs: Supported MCS rates
 */
struct atbmwifi_ieee80211_sta_ht_cap {
	u16 cap; /* use IEEE80211_HT_CAP_ */
	bool ht_supported;
	u8 ampdu_factor;
	u8 ampdu_density;
	struct atbmwifi_ieee80211_mcs_info mcs;
};

struct atbmwifi_ieee80211_sta_he_cap {
	bool has_he;
	struct ieee80211_he_cap_elem he_cap_elem;
	struct ieee80211_he_mcs_nss_supp he_mcs_nss_supp;
	u8 ppe_thres[IEEE80211_HE_PPE_THRES_MAX_LEN];
	struct ieee80211_he_operation he_operation;
};

struct atbmwifi_ieee80211_sta_he_obss_pd {
	bool enable;
	u8 sr_ctrl;
	u8 non_srg_max_offset;
	u8 min_offset;
	u8 max_offset;
	u8 bss_color_bitmap[8];
	u8 partial_bssid_bitmap[8];
	u8 reserved[3];
};

/* 802.11ac VHT Capabilities */
#define ATBM_IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_3895					0x00000000
#define ATBM_IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_7991					0x00000001
#define ATBM_IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_11454				0x00000002
#define ATBM_IEEE80211_VHT_CAP_MAX_MPDU_MASK						0x00000003
#define ATBM_IEEE80211_VHT_CAP_SUPP_CHAN_WIDTH_160MHZ				0x00000004
#define ATBM_IEEE80211_VHT_CAP_SUPP_CHAN_WIDTH_160_80PLUS80MHZ		0x00000008
#define ATBM_IEEE80211_VHT_CAP_SUPP_CHAN_WIDTH_MASK					0x0000000C
#define ATBM_IEEE80211_VHT_CAP_SUPP_CHAN_WIDTH_SHIFT				2
#define ATBM_IEEE80211_VHT_CAP_RXLDPC								0x00000010
#define ATBM_IEEE80211_VHT_CAP_SHORT_GI_80							0x00000020
#define ATBM_IEEE80211_VHT_CAP_SHORT_GI_160							0x00000040
#define ATBM_IEEE80211_VHT_CAP_TXSTBC								0x00000080
#define ATBM_IEEE80211_VHT_CAP_RXSTBC_1								0x00000100
#define ATBM_IEEE80211_VHT_CAP_RXSTBC_2								0x00000200
#define ATBM_IEEE80211_VHT_CAP_RXSTBC_3								0x00000300
#define ATBM_IEEE80211_VHT_CAP_RXSTBC_4								0x00000400
#define ATBM_IEEE80211_VHT_CAP_RXSTBC_MASK							0x00000700
#define ATBM_IEEE80211_VHT_CAP_RXSTBC_SHIFT							8
#define ATBM_IEEE80211_VHT_CAP_SU_BEAMFORMER_CAPABLE				0x00000800
#define ATBM_IEEE80211_VHT_CAP_SU_BEAMFORMEE_CAPABLE				0x00001000
#define ATBM_IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT					13
#define ATBM_IEEE80211_VHT_CAP_BEAMFORMEE_STS_MASK			\
		(7 << ATBM_IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT)
#define ATBM_IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_SHIFT			16
#define ATBM_IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_MASK		\
		(7 << ATBM_IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_SHIFT)
#define ATBM_IEEE80211_VHT_CAP_MU_BEAMFORMER_CAPABLE				0x00080000
#define ATBM_IEEE80211_VHT_CAP_MU_BEAMFORMEE_CAPABLE				0x00100000
#define ATBM_IEEE80211_VHT_CAP_VHT_TXOP_PS							0x00200000
#define ATBM_IEEE80211_VHT_CAP_HTC_VHT								0x00400000
#define ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT		23
#define ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_MASK	\
		(7 << ATBM_IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT)
#define ATBM_IEEE80211_VHT_CAP_VHT_LINK_ADAPTATION_VHT_UNSOL_MFB	0x08000000
#define ATBM_IEEE80211_VHT_CAP_VHT_LINK_ADAPTATION_VHT_MRQ_MFB		0x0c000000
#define ATBM_IEEE80211_VHT_CAP_RX_ANTENNA_PATTERN					0x10000000
#define ATBM_IEEE80211_VHT_CAP_TX_ANTENNA_PATTERN					0x20000000
#define ATBM_IEEE80211_VHT_CAP_EXT_NSS_BW_SHIFT						30
#define ATBM_IEEE80211_VHT_CAP_EXT_NSS_BW_MASK						0xc0000000
/* for rx_highest */
#define ATBM_IEEE80211_VHT_MAX_NSTS_TOTAL_SHIFT						13
#define ATBM_IEEE80211_VHT_MAX_NSTS_TOTAL_MASK						(7 << ATBM_IEEE80211_VHT_MAX_NSTS_TOTAL_SHIFT)
/* for tx_highest */
#define ATBM_IEEE80211_VHT_EXT_NSS_BW_CAPABLE						(1 << 13)

/**
 * struct atbm_ieee80211_vht_operation - VHT operation IE
 *
 * This structure is the "VHT operation element" as
 * described in 802.11ac D3.0 8.4.2.161
 * @chan_width: Operating channel width
 * @center_freq_seg0_idx: center freq segment 0 index
 * @center_freq_seg1_idx: center freq segment 1 index
 * @basic_mcs_set: VHT Basic MCS rate set
 */
struct atbm_ieee80211_vht_operation {
	u8 chan_width;
	u8 center_freq_seg0_idx;
	u8 center_freq_seg1_idx;
	__le16 basic_mcs_set;
} __packed;
/**
 * struct atbm_ieee80211_vht_mcs_info - VHT MCS information
 * @rx_mcs_map: RX MCS map 2 bits for each stream, total 8 streams
 * @rx_highest: Indicates highest long GI VHT PPDU data rate
 *	STA can receive. Rate expressed in units of 1 Mbps.
 *	If this field is 0 this value should not be used to
 *	consider the highest RX data rate supported.
 *	The top 3 bits of this field indicate the Maximum NSTS,total
 *	(a beamformee capability.)
 * @tx_mcs_map: TX MCS map 2 bits for each stream, total 8 streams
 * @tx_highest: Indicates highest long GI VHT PPDU data rate
 *	STA can transmit. Rate expressed in units of 1 Mbps.
 *	If this field is 0 this value should not be used to
 *	consider the highest TX data rate supported.
 *	The top 2 bits of this field are reserved, the
 *	3rd bit from the top indiciates VHT Extended NSS BW
 *	Capability.
 */
struct atbmwifi_ieee80211_vht_mcs_info {
	__le16 rx_mcs_map;
	__le16 rx_highest;
	__le16 tx_mcs_map;
	__le16 tx_highest;
} __packed;

/**
 * struct atbm_ieee80211_vht_cap - VHT capabilities
 *
 * This structure is the "VHT capabilities element" as
 * described in 802.11ac D3.0 8.4.2.160
 * @vht_cap_info: VHT capability info
 * @supp_mcs: VHT MCS supported rates
 */
struct atbmwifi_ieee80211_sta_vht_cap {
	bool vht_supported;
	u32 cap; /* use IEEE80211_VHT_CAP_ */
	struct atbmwifi_ieee80211_vht_mcs_info vht_mcs;
} __packed;

struct atbmwifi_ieee80211_vht_cap {
	__le32 vht_cap_info;
	struct atbmwifi_ieee80211_vht_mcs_info supp_mcs;
} __packed;


/**
 * enum atbm_ieee80211_vht_mcs_support - VHT MCS support definitions
 * @ATBM_IEEE80211_VHT_MCS_SUPPORT_0_7: MCSes 0-7 are supported for the
 *	number of streams
 * @ATBM_IEEE80211_VHT_MCS_SUPPORT_0_8: MCSes 0-8 are supported
 * @ATBM_IEEE80211_VHT_MCS_SUPPORT_0_9: MCSes 0-9 are supported
 * @ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED: This number of streams isn't supported
 *
 * These definitions are used in each 2-bit subfield of the @rx_mcs_map
 * and @tx_mcs_map fields of &struct ieee80211_vht_mcs_info, which are
 * both split into 8 subfields by number of streams. These values indicate
 * which MCSes are supported for the number of streams the value appears
 * for.
 */
enum atbm_ieee80211_vht_mcs_support {
	ATBM_IEEE80211_VHT_MCS_SUPPORT_0_7		= 0,
	ATBM_IEEE80211_VHT_MCS_SUPPORT_0_8		= 1,
	ATBM_IEEE80211_VHT_MCS_SUPPORT_0_9		= 2,
	ATBM_IEEE80211_VHT_MCS_NOT_SUPPORTED	= 3,
};

/**
 * struct atbmwifi_ieee80211_supported_band - frequency band definition
 *
 * This structure describes a frequency band a wiphy
 * is able to operate in.
 *
 * @channels: Array of channels the hardware can operate in
 *	in this band.
 * @band: the band this structure represents
 * @n_channels: Number of channels in @channels
 * @bitrates: Array of bitrates the hardware can operate with
 *	in this band. Must be sorted to give a valid "supported
 *	rates" IE, i.e. CCK rates first, then OFDM.
 * @n_bitrates: Number of bitrates in @bitrates
 * @ht_cap: HT capabilities in this band
 */
struct atbmwifi_ieee80211_supported_band {
	struct atbmwifi_ieee80211_channel *channels;
	const struct atbmwifi_ieee80211_rate *bitrates;
	enum atbmwifi_ieee80211_band band;
	int n_channels;
	int n_bitrates;
	struct atbmwifi_ieee80211_sta_ht_cap ht_cap;
	u16 n_iftype_data;
	const struct ieee80211_sband_iftype_data *iftype_data;
};

struct cfg80211_connect_params {
	u32 crypto_pairwise;
	u32 crypto_group;
#ifdef CONFIG_IEEE80211W
	u32 crypto_igtkgroup;
#endif //CONFIG_IEEE80211W
	u8 *bssid;
	u8 key[32];
	u8 key_len;
	u8 key_idx;
#ifdef CONFIG_IEEE80211W
	u8 key_idx_igtk;
#endif //CONFIG_IEEE80211W
	u8 encrype;
	u8 update;
	u8 ptk[32];//sta only for key reinstall attack
	u8 gtk[32];//sta only for key reinstall attack
	u8 ptk_pn[8/*MAX_TID*/][8];//sta only for key reinstall attack
	u8 ptk_pn_init[8];//if 1 force update PN, sta only for key reinstall attack
	u8 gtk_pn[8];//sta only for key reinstall attack
	u8 gtk_pn_init;//if 1 force update PN, sta only for key reinstall attack
	u8 ptk_noqos_pn[8];	//sta only for key reinstall attack
	u8 ptk_noqos_pn_init;//if 1 force update PN,sta only for key reinstall attack
};

#endif   /*__MAC80211_H__*/

