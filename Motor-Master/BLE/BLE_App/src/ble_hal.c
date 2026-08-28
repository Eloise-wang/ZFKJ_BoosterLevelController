/*
 * ble_hal.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: BLE UART 驱动实现（UART3）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. TODO: 参考 debugout_ac7840x.c 的 InitDebug 实现 UART3
 */

#include "ble_hal.h"
#include "ble_config.h"

void BLE_HAL_Init(void)
{
    /* TODO: 引脚复用 + CKGEN 使能 + UART_DRV_SetBaudRate + RX/TX 使能 */
}

void BLE_HAL_Send(const uint8_t *data, uint32_t len)
{
    (void)data;
    (void)len;
    /* TODO: UART3 发送 */
}

uint32_t BLE_HAL_Available(void)
{
    /* TODO: 返回 RX 可用字节数 */
    return 0U;
}

uint8_t BLE_HAL_ReadByte(void)
{
    /* TODO: 读一个字节 */
    return 0U;
}
