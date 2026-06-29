/***************************************************************************************************************
 * WiFi 统计信息聚合接口头文件
 *
 * Phase A: 通过现有驱动 API 获取实时快照（RSSI、信道、MIB 计数器等）。
 * Phase B: 基于可配置时间窗口的短期均值统计，由 HMAC System_timer 定时驱动。
 *          若定时器申请失败则退化为懒惰关窗模式（下次调用 get_wifi_stats 时关窗）。
 *          统计项：PER、重传率、信道忙比、RSSI/SNR/噪声均值、吞吐量估算。
 * Phase C: 按 bitmask 选择性清零计数器；断开时间戳在 sta.c 各断开路径中记录。
 *
 * 并发说明：
 *   - get_wifi_stats() / get_wifi_state() 可在任意任务中调用。
 *   - start_avg_stats() / stop_avg_stats() 应在 APP 任务中调用；Phase B 计算在
 *     HMAC 任务的 System_timer 回调中执行。
 *   - clear_wifi_stats() 不是原子的读后清零操作；如需清零前快照请先调用 get_wifi_stats()。
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 ***************************************************************************************************************/
#ifndef ATBM_WIFI_MCU_STATS_H
#define ATBM_WIFI_MCU_STATS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "stdbool.h"   /* atbm_wifi_mac_statistics_enable(bool) 需要 bool 类型 */

/*
 * 驱动 API 依赖声明
 * 统一放在此处，避免 atbm_wifi_mcu_stats.c 直接引用 atbm_wifi_driver_api_export.h
 * （该头文件为 SDK 外部接口，存在与内部 HMAC 编译冲突的重复类型定义）。
 */

/* atbmwifi_txrx_stat 完整定义在 atbm_wifi_driver_api.h，此处仅做前向声明供函数原型使用 */
struct atbmwifi_txrx_stat;

/* MAC 层 TX 统计（计数开关与清零） */
void atbm_wifi_mac_statistics_enable(bool enable);
void atbm_wifi_mac_statistics_clear(void);

/* 瞬时 RF 指标 */
int  atbm_wifi_get_rssi(void);                        /* 单位 dBm */
void atbm_wifi_get_noise_snr(s8 *noise, s8 *snr);    /* 单位 dBm / dB */
int  atbm_wifi_get_cca_idle_ratio(void);              /* 0-1024 比例，越大越空闲 */

/* TX/RX 计数器 */
int  atbm_wifi_get_txrx_stat(struct atbmwifi_txrx_stat *stat);
int  atbm_wifi_clear_mib_counters(void);              /* 通过 WSM 清零 LMAC MIB，成功返回 0 */

/* 连接状态 */
u8   atbm_wifi_is_connect_ok(void);                  /* 1=已关联 */
u8   atbm_wifi_get_channel(void);                    /* 当前信道号 */
void atbm_wifi_get_connected_max_rate(uint32 *max_rate, uint32 *bw); /* bw: 0=20M 1=40M */
u16  atbm_wifi_get_disconn_reason_code(void);        /* 802.11 reason code，0xffff=内部断开 */
u32  atbm_wifi_get_disconn_timestamp_ms(void);       /* 最后一次断开时的 HAL_TIME_MS()，0=未断开 */

/* WiFi 连接状态枚举（wifi_state 字段使用） */
enum wifi_stats_mcu_state {
	WIFI_STATS_STATE_IDLE = 0,        /* 未连接且未扫描（默认状态） */
	WIFI_STATS_STATE_CONNECTED,       /* 已关联并认证 */
	WIFI_STATS_STATE_DISCONNECTED,    /* 曾连接，现已断开 */
};

/* clear_wifi_stats() 的 bitmask 标志位，可按位 OR 组合 */
#define WIFI_STATS_CLEAR_MIB_TXRX    (1u << 0)  /* 清零 LMAC MIB TX/RX 计数器 */
#define WIFI_STATS_CLEAR_MAC_TX      (1u << 1)  /* 清零 MAC 层 TX 成功/失败计数器 */
#define WIFI_STATS_CLEAR_MCU_SNAP    (1u << 2)  /* 重置 MCU 侧基线（Phase B 差分基线 + beacon miss 基线） */
#define WIFI_STATS_CLEAR_ALL         (WIFI_STATS_CLEAR_MIB_TXRX | WIFI_STATS_CLEAR_MAC_TX | WIFI_STATS_CLEAR_MCU_SNAP)

/**
 * get_wifi_state() 返回的轻量级连接/信道快照，是 wifi_stats_mcu Class-4 字段的子集。
 * wifi_last_connect_fail_reason / wifi_last_connect_timestamp 未实现，恒为 0。
 */
struct wifi_state_mcu {
	u8  wifi_state;                    /* enum wifi_stats_mcu_state */
	u16 wifi_disconnect_reason;        /* 802.11 reason code；0xffff=内部断开 */
	u32 wifi_disconnect_timestamp;     /* 最后断开时刻 HAL_TIME_MS()；0=未断开 */
	u8  wifi_last_connect_result;      /* 1=当前已连接；0=未连接 */
	u8  wifi_last_connect_fail_reason; /* 未实现，恒为 0 */
	u32 wifi_last_connect_timestamp;   /* 未实现，恒为 0 */
	u8  sta_channel;                   /* 当前 2.4GHz 信道号；未连接时为 0 */
	u8  sta_bandwidth_mhz;             /* 20 或 40 MHz */
};

/**
 * get_wifi_stats() 返回的完整 WiFi 统计结构体。
 *
 * Class 1  RSSI / SNR / 噪声底
 *   Phase A：实时读取；Phase B 有效时替换为窗口内均值。
 *
 * Class 2  短窗口统计（short_window_stats_valid == 1 时有效）
 *   基于最近一个窗口内的计数器差分计算。
 *   PER 由软件从 LMAC MIB/硬件寄存器近似计算，非硬件 PPDU/MPDU 精确计数。
 *   速率字段为估算值：pkt_delta * avg_pkt_len * 8 / window_ms，单位 0.1 Mbps。
 *
 * Class 3  累计计数器
 *   LMAC MIB 快照，可通过 clear_wifi_stats(WIFI_STATS_CLEAR_MIB_TXRX) 清零。
 *
 * Class 4  连接状态与事件
 *   状态仅区分 CONNECTED / DISCONNECTED，细粒度状态未实现。
 *   wifi_disconnect_timestamp 由 sta.c 各断开事件处记录。
 */
struct wifi_stats_mcu {
	/* ---- Class 1: RSSI / SNR / 噪声 ---- */
	s8 sta_rssi_avg;          /* dBm；Phase B 有效时为窗口均值，否则为实时值 */
	s8 sta_snr_avg;           /* dB；同上 */
	s8 sta_noise_floor_avg;   /* dBm；同上 */

	/* ---- Class 2: 短窗口统计（short_window_stats_valid == 1 时有效） ---- */
	u8  sta_rx_ppdu_per;       /* RX PPDU 丢包率 0-100%，由硬件寄存器计算 */
	u32 sta_tx_byte_count;     /* 上一窗口 TX 字节数（差分） */
	u32 sta_tx_pkt_count;      /* 上一窗口 TX 包数（差分） */
	u32 sta_rx_ppdu_count;     /* 上一窗口 RX PPDU 总数（差分） */
	u8  sta_tx_retry_rate;     /* TX 重传率 0-100%，TxRtryCount/(TxRtryCount+TxCount) 累计比 */
	u16 sta_tx_rate_avg;       /* TX 速率估算，0.1 Mbps；基于实际平均包长 */
	u16 sta_rx_rate_avg;       /* RX 速率估算，0.1 Mbps；基于实际平均包长 */
	u8  channel_busy_ratio;    /* 信道忙比 0-100%，窗口关闭时单次 CCA 采样 */
	s8  sta_nonwifi_energy;    /* 未实现，恒为 0 */
	u16 sta_tx_ampdu_len_avg;  /* 窗口内 TX 平均包长（含头部，字节）；sta_tx_pkt_count > 0 时有效 */
	u16 sta_rx_ampdu_len_avg;  /* 累计 RX 平均包长（含头部，字节）；sta_rx_packets > 0 时有效 */
	u16 sta_tx_amsdu_len_avg;  /* 未实现，恒为 0 */
	u16 sta_rx_amsdu_len_avg;  /* 未实现，恒为 0 */

	/* Phase B 控制/状态字段 */
	u8  short_window_stats_valid; /* 首个窗口关闭后置 1；停止统计不清零 */
	u32 avg_window_ms;            /* 配置的窗口时长（ms）；停止统计时为 0 */
	u8  avg_timer_active;         /* 1=HMAC System_timer 驱动；0=懒惰关窗模式 */

	/* ---- Class 3: 累计计数器（LMAC MIB 快照） ---- */
	u32 sta_tx_bytes;         /* TX 累计字节数 */
	u32 sta_rx_bytes;         /* RX 累计字节数 */
	u32 sta_tx_packets;       /* TX 累计包数（atbmwifi_txrx_stat.TxCount） */
	u32 sta_rx_packets;       /* RX 累计包数（atbmwifi_txrx_stat.RxCount） */
	u32 sta_tx_retry_count;   /* TX 重传次数（atbmwifi_txrx_stat.TxRtryCount） */
	u32 sta_tx_fail_count;    /* TX 失败次数（atbmwifi_txrx_stat.TxErrCount） */
	u32 sta_rx_error_count;   /* RX 错误帧数（来自硬件寄存器） */
	u32 sta_beacon_miss_count;/* 自上次 clear_wifi_stats(MCU_SNAP) 以来的 beacon 丢失计数 */

	/* ---- Class 4: 连接状态与事件 ---- */
	u8  wifi_state;                    /* enum wifi_stats_mcu_state（CONNECTED 或 DISCONNECTED） */
	u16 wifi_disconnect_reason;        /* 802.11 reason code；0xffff=内部断开（beacon 丢失等） */
	u32 wifi_disconnect_timestamp;     /* 最后断开时刻 HAL_TIME_MS()；0=未断开 */
	u8  wifi_last_connect_result;      /* 1=当前已连接；0=未连接 */
	u8  wifi_last_connect_fail_reason; /* 未实现，恒为 0 */
	u32 wifi_last_connect_timestamp;   /* 未实现，恒为 0 */
	u8  sta_channel;                   /* 当前信道号；未连接时为 0 */
	u8  sta_bandwidth_mhz;             /* 20 或 40 MHz */
};

/**
 * get_wifi_stats() - 填充当前 WiFi 统计信息到 @out。
 * Phase A 字段始终填充；Phase B 字段仅在 short_window_stats_valid == 1 时有效。
 * @param out  调用方分配的缓冲区，不得为 NULL。
 * @return 0=成功，-1=out 为 NULL。
 */
int get_wifi_stats(struct wifi_stats_mcu *out);

/**
 * start_avg_stats() - 启动短窗口均值统计（Phase B）。
 * 若 HMAC System_timer 申请失败则退化为懒惰关窗模式。
 * 重复调用会以新窗口大小重启统计。
 * @param window_ms  窗口时长（ms）。0→默认 1000ms；< 2→截断为 2ms。
 */
void start_avg_stats(u32 window_ms);

/**
 * stop_avg_stats() - 停止短窗口均值统计。
 * 取消定时器，清零 Phase B 输出字段，关闭 MAC 统计采样。Phase A 字段仍可读取。
 */
void stop_avg_stats(void);

/**
 * clear_wifi_stats() - 按 bitmask 选择性清零统计计数器。
 * 不是原子的读后清零操作；如需清零前快照请先调用 get_wifi_stats()。
 * Phase B 运行时清零 MIB 或 MAC 计数器会同步重置差分基线，避免下一窗口数据突变。
 * @param bitmask  WIFI_STATS_CLEAR_* 标志位的 OR 组合。0→不操作。
 * @return 0=成功；若设置了 WIFI_STATS_CLEAR_MIB_TXRX 且 WSM 命令失败则返回负值。
 */
int clear_wifi_stats(u32 bitmask);

/**
 * get_wifi_state() - 轻量级连接/信道快照。
 * 等价于 get_wifi_stats() 仅读取 Class-4 字段，无 MIB 计数器和 Phase B 开销。
 * @param out  调用方分配的缓冲区，不得为 NULL。
 * @return 0=成功，-1=out 为 NULL。
 */
int get_wifi_state(struct wifi_state_mcu *out);

#ifdef __cplusplus
}
#endif

#endif /* ATBM_WIFI_MCU_STATS_H */
