/*
 * ch9141.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: CH9141 蓝牙模块协议层
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. CH9141 支持 AT 指令模式 + 透传模式
 */

#ifndef CH9141_H_
#define CH9141_H_

#include <stdint.h>

/*******************************************************************************
 * API
 ******************************************************************************/

/* 初始化 CH9141（含 AT 模式脚） */
void CH9141_Init(void);

/* 周期轮询（处理接收到的数据） */
void CH9141_Poll(void);

/* 发送数据 */
void CH9141_Send(const uint8_t *data, uint32_t len);

#endif /* CH9141_H_ */
