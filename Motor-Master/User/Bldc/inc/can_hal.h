/*
 * can_hal.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: CAN 驱动配置层接口（初始化）
 *    Note : 1. 适配芯片：AC78406HGLA
 */

#ifndef __CAN_HAL_H__
#define __CAN_HAL_H__

#include "ac7840x.h"
#include "can_drv.h"

#ifdef __cplusplus
extern "C" {
#endif

/* CAN 初始化（波特率、GPIO、滤波器、中断回调） */
void CAN_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_HAL_H__ */
