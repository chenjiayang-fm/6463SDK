/**************************************************************************************************************
 * WiFi statistics AT commands (wraps atbm_wifi_mcu_stats.h APIs).
 *
 * Commands
 * --------
 *  AT+WSTATS_START [window_ms]
 *      Start short-window averaging.  window_ms defaults to 1000 when omitted or 0.
 *
 *  AT+WSTATS_STOP
 *      Stop short-window averaging.
 *
 *  AT+WSTATS_GET
 *      Read and print all WiFi statistics (Class 1-4 fields).
 *
 *  AT+WSTATE
 *      Lightweight connection/channel state (subset of AT+WSTATS_GET).
 *
 *  AT+WSTATS_CLR [bitmask]
 *      Clear selected statistics counters.
 *      bitmask bits (may be OR-ed):
 *          1 (WIFI_STATS_CLEAR_MIB_TXRX)  - LMAC MIB TX/RX counters
 *          2 (WIFI_STATS_CLEAR_MAC_TX)     - MAC TX success/fail counters
 *          4 (WIFI_STATS_CLEAR_MCU_SNAP)   - MCU Phase-B diff baselines only
 *      Default (0 or omitted): clears all (bitmask = 7).
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 *************************************************************************************************************/

#include "app_AT_cmd.h"
#include "atbm_wifi_mcu_stats.h"

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

static const char *wstats_state_str(u8 s)
{
	switch ((enum wifi_stats_mcu_state)s) {
	case WIFI_STATS_STATE_CONNECTED:    return "CONNECTED";
	case WIFI_STATS_STATE_DISCONNECTED: return "DISCONNECTED";
	case WIFI_STATS_STATE_IDLE:
	default:                            return "IDLE";
	}
}

/* ------------------------------------------------------------------ */
/* AT+WSTATS_START [window_ms]                                        */
/*   Start short-window averaging.  window_ms=0 ¡ú default 1000 ms.   */
/* ------------------------------------------------------------------ */
FLASH_FUNC void AT_WStatsStart(char *Args)
{
	uint32 window_ms = 0;

	CmdLine_GetInteger(&Args, &window_ms);
	/* Clamp here to match start_avg_stats() internal clamping so the
	 * reported value equals the actual window used. */
	if (window_ms == 0)
		window_ms = 1000;
	if (window_ms < 2)
		window_ms = 2;
	start_avg_stats(window_ms);
	UART_SendString("+WSTATS_START:window_ms=%u\r\n", (unsigned)window_ms);
	UART_Send_status(0);
}

/* ------------------------------------------------------------------ */
/* AT+WSTATS_STOP                                                     */
/* ------------------------------------------------------------------ */
FLASH_FUNC void AT_WStatsStop(char *Args)
{
	UN_USED_PARAMS(*Args);
	stop_avg_stats();
	UART_SendString("+WSTATS_STOP\r\n");
	UART_Send_status(0);
}

/* ------------------------------------------------------------------ */
/* AT+WSTATS_GET                                                      */
/*   Print all WiFi statistics fields.                                */
/* ------------------------------------------------------------------ */
FLASH_FUNC void AT_WStatsGet(char *Args)
{
	struct wifi_stats_mcu st;

	UN_USED_PARAMS(*Args);

	if (get_wifi_stats(&st) != 0) {
		UART_Send_status(-1);
		return;
	}

	Console_SetPolling(1);

	UART_SendString("+WSTATS:\r\n");

	/* --- Class 4: connection state --- */
	UART_SendString("  state             = %s\r\n", wstats_state_str(st.wifi_state));
   	UART_SendString("  last_disconn_reason    = %u(0xffff:InternalDisc else reason code\r\n", (unsigned)st.wifi_disconnect_reason);
    UART_SendString("  last_conn_ok      = %u\r\n", (unsigned)st.wifi_last_connect_result);
    UART_SendString("  current_ts_ms     = %u \r\n", hal_get_os_ms_time());
	UART_SendString("  disconn_ts_ms     = %u\r\n", (unsigned)st.wifi_disconnect_timestamp);
	UART_SendString("  last_conn_ts_ms   = %u \r\n", (unsigned)st.wifi_last_connect_timestamp);
	UART_SendString("  channel           = %u\r\n", (unsigned)st.sta_channel);
	UART_SendString("  bandwidth_mhz     = %u\r\n", (unsigned)st.sta_bandwidth_mhz);

	/* --- Class 1: RSSI/SNR/noise --- */
	UART_SendString("  rssi_avg       = %d dBm\r\n", (int)st.sta_rssi_avg);
	UART_SendString("  snr_avg        = %d dB\r\n",  (int)st.sta_snr_avg);
	UART_SendString("  noise_floor    = %d dBm\r\n", (int)st.sta_noise_floor_avg);

	/* --- Class 2: short-window stats --- */
	UART_SendString("  avg_window_ms  = %u  timer_active=%u  window_valid=%u\r\n",
			(unsigned)st.avg_window_ms,
			(unsigned)st.avg_timer_active,
			(unsigned)st.short_window_stats_valid);
	//UART_SendString("  tx_ppdu_per    = %u %%\r\n", (unsigned)st.sta_tx_ppdu_per);
	UART_SendString("  rx_ppdu_per    = %u %%\r\n", (unsigned)st.sta_rx_ppdu_per);
	//UART_SendString("  tx_mpdu_per    = %u %%\r\n", (unsigned)st.sta_tx_mpdu_per);
	//UART_SendString("  rx_mpdu_per    = %u %%\r\n", (unsigned)st.sta_rx_mpdu_per);	
	UART_SendString("  rx_ppdu_count  = %u\r\n",    (unsigned)st.sta_rx_ppdu_count);
   // UART_SendString("  tx_ppdu_count  = %u\r\n",    (unsigned)st.sta_tx_ppdu_count);
	UART_SendString("  tx_retry_rate  = %u %%\r\n", (unsigned)st.sta_tx_retry_rate);
	UART_SendString("  tx_rate_avg    = %u.%u Mbps\r\n",
			(unsigned)(st.sta_tx_rate_avg / 10),
			(unsigned)(st.sta_tx_rate_avg % 10));
	UART_SendString("  rx_rate_avg    = %u.%u Mbps\r\n",
			(unsigned)(st.sta_rx_rate_avg / 10),
			(unsigned)(st.sta_rx_rate_avg % 10));
	UART_SendString("  ch_busy        = %u %%\r\n", (unsigned)st.channel_busy_ratio);
	//UART_SendString("  nonwifi_energy = %d dBm \r\n", (int)st.sta_nonwifi_energy);
	UART_SendString("  tx_mpdu_len_avg   = %u \r\n", (unsigned)st.sta_tx_ampdu_len_avg);
	UART_SendString("  rx_mpdu_len_avg   = %u \r\n", (unsigned)st.sta_rx_ampdu_len_avg);
	//UART_SendString("  tx_amsdu_len   = %u  [NOT_IMPLEMENTED]\r\n", (unsigned)st.sta_tx_amsdu_len_avg);
	//UART_SendString("  rx_amsdu_len   = %u  [NOT_IMPLEMENTED]\r\n", (unsigned)st.sta_rx_amsdu_len_avg);

	/* --- Class 3: cumulative --- */
	UART_SendString("  tx_packets     = %u \r\n", (unsigned)st.sta_tx_packets);
	UART_SendString("  rx_packets     = %u \r\n", (unsigned)st.sta_rx_packets);
	UART_SendString("  tx_fail_count  = %u \r\n", (unsigned)st.sta_tx_fail_count);
	UART_SendString("  rx_error_count = %u \r\n", (unsigned)st.sta_rx_error_count);
	UART_SendString("  tx_bytes       = %u \r\n", (unsigned)st.sta_tx_bytes);
	UART_SendString("  rx_bytes       = %u \r\n", (unsigned)st.sta_rx_bytes);
	UART_SendString("  tx_retry_count = %u \r\n", (unsigned)st.sta_tx_retry_count);
	UART_SendString("  beacon_miss    = %u \r\n", (unsigned)st.sta_beacon_miss_count);

	Console_SetPolling(0);
	UART_Send_status(0);
}

/* ------------------------------------------------------------------ */
/* AT+WSTATE                                                          */
/*   Lightweight connection/channel snapshot.                         */
/* ------------------------------------------------------------------ */
FLASH_FUNC void AT_WState(char *Args)
{
	struct wifi_state_mcu st= {0};

	UN_USED_PARAMS(*Args);

	if (get_wifi_state(&st) != 0) {
		UART_Send_status(-1);
		return;
	}

	UART_SendString("+WSTATE:\r\n");
	UART_SendString("  state           = %s\r\n", wstats_state_str(st.wifi_state));
	UART_SendString("  disconn_reason  = %u\r\n", (unsigned)st.wifi_disconnect_reason);
	UART_SendString("  disconn_ts_ms   = %u\r\n", (unsigned)st.wifi_disconnect_timestamp);
	UART_SendString("  last_conn_ok    = %u\r\n", (unsigned)st.wifi_last_connect_result);
	UART_SendString("  channel         = %u\r\n", (unsigned)st.sta_channel);
	UART_SendString("  bandwidth_mhz   = %u\r\n", (unsigned)st.sta_bandwidth_mhz);
	UART_Send_status(0);
}

/* ------------------------------------------------------------------ */
/* AT+WSTATS_CLR [bitmask]                                            */
/*   Clear selected statistics.  bitmask=0 or omitted ¡ú clear all.   */
/* ------------------------------------------------------------------ */
FLASH_FUNC void AT_WStatsClear(char *Args)
{
	uint32 bitmask = 0;
	int ret;

	CmdLine_GetInteger(&Args, &bitmask);
	if (bitmask == 0)
		bitmask = WIFI_STATS_CLEAR_ALL;

	ret = clear_wifi_stats(bitmask);
	UART_SendString("+WSTATS_CLR:bitmask=0x%x ret=%d\r\n", (unsigned)bitmask, ret);
	UART_Send_status(ret);
}

/* ------------------------------------------------------------------ */
/* Command table registration                                          */
/* ------------------------------------------------------------------ */
static struct cli_cmd_struct ATCommands_custom[] = {
	{ .cmd = "AT+WSTATS_START", .fn = AT_WStatsStart, .next = (void *)0 },
	{ .cmd = "AT+WSTATS_STOP",  .fn = AT_WStatsStop,  .next = (void *)0 },
	{ .cmd = "AT+WSTATS_GET",   .fn = AT_WStatsGet,   .next = (void *)0 },
	{ .cmd = "AT+WSTATE",       .fn = AT_WState,       .next = (void *)0 },
	{ .cmd = "AT+WSTATS_CLR",   .fn = AT_WStatsClear,  .next = (void *)0 },
};

FLASH_FUNC void ATCmd_init_custom(void)
{
	cli_add_cmds(ATCommands_custom,
		     sizeof(ATCommands_custom) / sizeof(ATCommands_custom[0]));
}
