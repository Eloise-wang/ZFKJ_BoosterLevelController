/*
 * ble_config.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: BLE（CH9141）配置 —— UART3 + 引脚
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 手机上位机走 UART3
 */

#ifndef __BLE_CONFIG_H__
#define __BLE_CONFIG_H__

#include "gpio_drv.h"   /* PORTC/PORTB 与 PORT_MUX_ALTx 定义 */

/* ========================================================================
 * UART3 接口（与手机 / BLE 通信）
 *   PC17 = UART3_TX（MCU 发送）
 *   PC16 = UART3_RX（MCU 接收）
 * ======================================================================== */
#define BLE_UART_INSTANCE       3U
#define BLE_UART_BAUDRATE       115200U         /* TODO: 按 CH9141 实际波特率改 */

#define BLE_UART_TX_PORT        PORTC
#define BLE_UART_TX_PIN         17U
#define BLE_UART_TX_MUX         PORT_MUX_ALT6   /* UART3_TX */

#define BLE_UART_RX_PORT        PORTC
#define BLE_UART_RX_PIN         16U
#define BLE_UART_RX_MUX         PORT_MUX_ALT6   /* UART3_RX */

/* CH9141 AT 模式脚（PB3） */
#define BLE_AT_PORT             PORTB
#define BLE_AT_PIN              3U

#endif /* __BLE_CONFIG_H__ */
