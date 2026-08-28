/*
 * ble_hal.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: BLE UART 驱动封装（UART3）
 *    Note : 1. 适配芯片：AC78406HGLA
 */

#ifndef HAL_BLE_HAL_H_
#define HAL_BLE_HAL_H_

#include <stdint.h>

/*******************************************************************************
 * API
 ******************************************************************************/

/* 初始化 UART3（引脚复用 + 波特率 + RX/TX 使能） */
void BLE_HAL_Init(void);

/* 发送数据 */
void BLE_HAL_Send(const uint8_t *data, uint32_t len);

/* RX 可用字节数 */
uint32_t BLE_HAL_Available(void);

/* 读一个字节（无数据返回 0，需配合 Available 判断） */
uint8_t BLE_HAL_ReadByte(void);

#endif /* HAL_BLE_HAL_H_ */
