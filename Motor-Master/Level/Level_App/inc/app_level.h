/*
 * app_level.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 液位测量应用层 —— 采集电容 + 转液位，编排 flash/气瓶/校准
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. INTN 中断优先，DRDY 状态位轮询兜底
 */

#ifndef APP_APP_LEVEL_H_
#define APP_APP_LEVEL_H_

#include <stdint.h>

/*******************************************************************************
 * 采集状态
 ******************************************************************************/

typedef enum
{
    LEVEL_STATE_NOT_INIT = 0x00U,  /* 未初始化            */
    LEVEL_STATE_IDLE      = 0x01U,  /* 初始化完成，空闲     */
    LEVEL_STATE_READING   = 0x02U,  /* 正在采集            */
    LEVEL_STATE_VALID     = 0x03U,  /* 采集成功，数据可信   */
    LEVEL_STATE_TIMEOUT   = 0x04U,  /* 等待超时            */
    LEVEL_STATE_FAULT     = 0x05U   /* 连续失败，芯片故障   */
} LevelState_t;

/* 液位测量结果（供任务调度 / 未来 UART / CAN 读取） */
typedef struct
{
    uint32_t rawCap_pF_x1000;  /* 原始电容 (pF*1000) */
    uint16_t volume_L;         /* 容积，单位 L */
    uint16_t height_mm;        /* 液位高度，单位 mm */
    uint8_t  valid;            /* 0: 无效, 1: 有效 */
} LEVEL_DATA;

/*******************************************************************************
 * API
 ******************************************************************************/

/* 完整初始化：PCAP01 + Flash 存储 + 气瓶参数 + 校准 */
void APP_Level_Init(void);

/* 获取当前采集状态 */
LevelState_t APP_Level_GetState(void);

/* 读一次电容（pF*1000），0 = 成功，非 0 = 失败 */
uint8_t APP_Level_ReadCapacitance_pF_x1000(uint32_t *out_pF_x1000);

/* 读电容并转液位，0 = 成功，非 0 = 失败（rawCap 输出原始电容 pF*1000） */
uint8_t APP_Level_ReadOnce(uint32_t *out_rawCap_pF_x1000, uint16_t *out_volume_L, uint16_t *out_height_mm);

/* 100ms 周期液位采集任务（挂在任务调度器 100ms 槽位） */
void APP_Level_Task100ms(void);

/* 打印液位调试信息（C_raw/C_eff/V/H），供任务调度器周期调用 */
void APP_Level_PrintDebug(void);

/* 最近一次液位测量结果，供 UART / CAN 读取 */
extern LEVEL_DATA g_levelData;

#endif /* APP_APP_LEVEL_H_ */
