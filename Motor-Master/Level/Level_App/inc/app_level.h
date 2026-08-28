/*
 * app_level.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: PCAP01 液位采集应用层 —— 编排 HAL + 滤波 + 电容转液位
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
    uint16_t volume_L;     /* 容积，单位 L */
    uint16_t height_mm;    /* 液位高度，单位 mm */
    uint8_t  valid;        /* 0: 无效, 1: 有效 */
} LEVEL_DATA;

/*******************************************************************************
 * API
 ******************************************************************************/

/* 初始化 PCAP01 + 匹配默认气瓶型号 + 复位状态机 */
void APP_Level_Init(void);

/* 获取当前采集状态 */
LevelState_t APP_Level_GetState(void);

/* 执行一次完整采集并转换为液位
 * 成功返回 0，*out_volume_L / *out_height_mm 为容积(L)与高度(mm)
 * 失败返回非 0 */
uint8_t APP_Level_ReadOnce(uint16_t *out_volume_L, uint16_t *out_height_mm);

/* 100ms 周期液位采集任务（挂在任务调度器 100ms 槽位） */
void APP_Level_Task100ms(void);

/* 最近一次液位测量结果，供 UART / CAN 读取 */
extern LEVEL_DATA g_levelData;

#endif /* APP_APP_LEVEL_H_ */
