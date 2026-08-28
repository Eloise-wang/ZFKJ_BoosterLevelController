/*
 * level_config.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 液位功能统一配置（引脚复用 + SPI + 任务 + 默认参数 + Flash 地址）
 *    Note : 1. 适配芯片：AC78406HGLA
 */

#ifndef __LEVEL_CONFIG_H__
#define __LEVEL_CONFIG_H__

#include "gpio_drv.h"   /* PORTD/PORTB/PORTE 与 PORT_MUX_ALTx 定义 */

/* ========================================================================
 * 引脚复用配置（ALT 值已对照 AC7840x 数据手册「引脚复用表」填入）
 *
 *   PCAP01 引脚        主芯片引脚            配置宏            ALT
 *   ----------------   ------------------   ---------------   ----
 *   MISO_PG1           PD16  SPI0-SIN        PCAP01_PIN_SIN_*  ALT4
 *   MOSI_SDA           PB4   SPI0-SOUT       PCAP01_PIN_SOUT_* ALT3
 *   SSN_PG0            PB5   SPI0-CS0        PCAP01_PIN_PCS_*  ALT4
 *   SCK_SCL            PD15  SPI0-SCK        PCAP01_PIN_SCK_*  ALT4
 *   INTN               PTE9                  PCAP01_PIN_INTN_* GPIO
 * ======================================================================== */

/* SCK —— PD15 选 SPI0_SCK = ALT4 */
#define PCAP01_PIN_SCK_PORT      PORTD
#define PCAP01_PIN_SCK_PIN       15U
#define PCAP01_PIN_SCK_MUX       PORT_MUX_ALT4

/* SIN (MISO) —— PD16 选 SPI0_SIN = ALT4 */
#define PCAP01_PIN_SIN_PORT      PORTD
#define PCAP01_PIN_SIN_PIN       16U
#define PCAP01_PIN_SIN_MUX       PORT_MUX_ALT4

/* SOUT (MOSI) —— PB4 选 SPI0_SOUT = ALT3 */
#define PCAP01_PIN_SOUT_PORT     PORTB
#define PCAP01_PIN_SOUT_PIN      4U
#define PCAP01_PIN_SOUT_MUX      PORT_MUX_ALT3

/* PCS (SSN) —— PB5 选 SPI0_CS0 = ALT4 */
#define PCAP01_PIN_PCS_PORT      PORTB
#define PCAP01_PIN_PCS_PIN       5U
#define PCAP01_PIN_PCS_MUX       PORT_MUX_ALT4

/* INTN —— PE9，下降沿中断 */
#define PCAP01_PIN_INTN_PORT     PORTE
#define PCAP01_PIN_INTN_PIN      9U

/* ========================================================================
 * SPI 接口参数（PCAP01 挂在 SPI0 / CS0）
 * ======================================================================== */
#define PCAP01_SPI_INSTANCE      0U
#define PCAP01_SPI_BAUDRATE      1000000U        /* 1 Mbps */

/* ========================================================================
 * 液位采集任务周期
 * ======================================================================== */
#define LEVEL_TASK_PERIOD_MS     100U            /* 100ms 采集一次 */

/* ========================================================================
 * 液位参数默认值（flash 为空/无效时的兜底值，首次上电会写入 flash）
 * ======================================================================== */
#define LEVEL_DEFAULT_CYLINDER_VOL_L          1000U   /* 气瓶总容积 (L)   */
#define LEVEL_DEFAULT_SENSOR_LENGTH_MM        850U    /* 传感器长度 (mm)  */
#define LEVEL_DEFAULT_PARASITIC_CAP_PF_X1000  8751U   /* 悬空实测 8.751 pF，可改 0 */

/* ========================================================================
 * Flash 参数存储地址（P-Flash 顶部空闲 2KB 页）
 * ======================================================================== */
#define LEVEL_FLASH_STORAGE_ADDR       0x000FF000U

#endif /* __LEVEL_CONFIG_H__ */
