/*
 * ble_hal.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: BLE UART 驱动实现（UART3，轮询收发）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 发送用 UART_DRV_SendDataPolling（轮询，不依赖中断）
 *           3. 接收用轮询读状态寄存器 + RBR
 */

#include "ble_hal.h"
#include "ble_config.h"
#include "uart_drv.h"
#include "ckgen_drv.h"
#include "gpio_drv.h"

static uart_state_t s_bleUartState;

void BLE_HAL_Init(void)
{
    uart_user_config_t uartConfig;

    /* 引脚复用（TX/ALT 值见 ble_config.h） */
    GPIO_DRV_SetMuxModeSel(BLE_UART_TX_PORT, BLE_UART_TX_PIN, BLE_UART_TX_MUX);
    GPIO_DRV_SetMuxModeSel(BLE_UART_RX_PORT, BLE_UART_RX_PIN, BLE_UART_RX_MUX);

    /* 使能 UART3 时钟 + 释放复位（UART_DRV_Init 不会自己开时钟） */
    CKGEN_DRV_Enable(CLK_UART3, true);
    CKGEN_DRV_SoftReset(SRST_UART3, true);

    /* UART3 初始化（默认 8-N-1，波特率按 ble_config.h） */
    UART_DRV_GetDefaultConfig(&uartConfig);
    uartConfig.baudRate = BLE_UART_BAUDRATE;
    (void)UART_DRV_Init(BLE_UART_INSTANCE, &s_bleUartState, &uartConfig);
}

void BLE_HAL_Send(const uint8_t *data, uint32_t len)
{
    (void)UART_DRV_SendDataPolling(BLE_UART_INSTANCE, data, len);
}

uint32_t BLE_HAL_Available(void)
{
    /* RX 数据就绪位（bit0 DR），有数据返回 1，否则 0 */
    return ((UART3->LSR0 & UART_LSR0_DR_Msk) != 0U) ? 1U : 0U;
}

uint8_t BLE_HAL_ReadByte(void)
{
    return (uint8_t)((UART3->RBR) & UART_RBR_RBR_THR_Msk);
}
