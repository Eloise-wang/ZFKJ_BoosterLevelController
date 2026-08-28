/*
 * app_tank_param.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 气瓶参数配置应用层 —— 上电读 flash，运行时改参数写 flash
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 始终以 flash 为准，flash 无效则用默认值并写回
 */

#ifndef APP_APP_TANK_PARAM_H_
#define APP_APP_TANK_PARAM_H_

#include <stdbool.h>
#include <stdint.h>
#include "algo_level_table.h"

/*******************************************************************************
 * API
 ******************************************************************************/

/* 上电初始化：读 flash（无效则用默认值）→ 匹配 profile */
bool APP_TankParam_Init(void);

/* 运行时改气瓶参数（CAN/BLE 下发调用）：匹配 profile + 写 flash */
bool APP_TankParam_Config(uint16_t cylinderVol_L, uint16_t sensorLength_mm);

/* 获取当前匹配的 profile 指针（未配置返回 NULL） */
const LngCylinderProfile_t * APP_TankParam_GetProfile(void);

/* 是否已完成配置 */
bool APP_TankParam_IsConfigured(void);

#endif /* APP_APP_TANK_PARAM_H_ */
