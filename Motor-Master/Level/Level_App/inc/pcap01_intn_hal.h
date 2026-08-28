/*
 * pcap01_intn_hal.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: PCAP01 INTN 引脚中断 HAL 层
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 引脚：PE9，下降沿中断（INTN 低有效），INTN 优先 + DRDY 轮询兜底
 */

#ifndef HAL_PCAP01_INTN_HAL_H_
#define HAL_PCAP01_INTN_HAL_H_

#include <stdbool.h>
#include <stdint.h>

/*******************************************************************************
 * API
 ******************************************************************************/

/* 初始化 INTN 引脚（GPIO 输入 + 双边沿中断） */
void PCAP01_INTN_HAL_Init(void);

/* 清除事件标志 */
void PCAP01_INTN_HAL_ClearEvent(void);

/* 查询并取走事件（有事件返回 true 并清除） */
bool PCAP01_INTN_HAL_TakeEvent(void);

#endif /* HAL_PCAP01_INTN_HAL_H_ */
