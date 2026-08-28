/*
 * ch9141.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: CH9141 蓝牙模块协议实现
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. TODO: 实现 CH9141 协议（AT 指令 / 透传）
 */

#include "ch9141.h"
#include "ble_hal.h"

void CH9141_Init(void)
{
    /* TODO: 初始化 AT 模式脚 + 模块复位 */
}

void CH9141_Poll(void)
{
    /* TODO: 读取并解析接收数据 */
}

void CH9141_Send(const uint8_t *data, uint32_t len)
{
    (void)data;
    (void)len;
    /* TODO: 透传发送 */
}
