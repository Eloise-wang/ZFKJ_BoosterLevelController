/*
 * app_flash_storage.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 液位参数 Flash 存储管理（16B 帧 + 校验和，直接使用 FLASH_DRV）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. FLASH_DRV 已由 BLDC 模块初始化（flashConfig 全局可用）
 */

#ifndef APP_APP_FLASH_STORAGE_H_
#define APP_APP_FLASH_STORAGE_H_

#include <stdbool.h>
#include <stdint.h>

/*******************************************************************************
 * 参数 ID
 ******************************************************************************/

typedef enum
{
    LEVEL_PARAM_PARASITIC_CAP = 0U,   /* 寄生电容 (uint32, pF*1000) */
    LEVEL_PARAM_CYLINDER_VOL,         /* 气瓶容积 (uint16, L)        */
    LEVEL_PARAM_SENSOR_LENGTH,        /* 传感器长度 (uint16, mm)     */
    LEVEL_PARAM_COUNT
} LevelParamId_t;

/*******************************************************************************
 * 帧定义
 ******************************************************************************/

#define LEVEL_FLASH_MAGIC           0xCA11B901U
#define LEVEL_FLASH_SECTOR_SIZE     0x800U   /* 2KB */
#define LEVEL_FLASH_FRAME_SIZE      16U

/*******************************************************************************
 * API
 ******************************************************************************/

/* 初始化：flash 帧无效时写入默认值（首次上电） */
bool APP_FlashStorage_Init(void);

/* 整帧是否有效（magic + 校验和通过） */
bool APP_FlashStorage_IsValid(void);

/* 读取指定参数，成功返回 true */
bool APP_FlashStorage_Read(LevelParamId_t id, uint32_t *outValue);

/* 写入指定参数（保留其他参数），成功返回 true */
bool APP_FlashStorage_Write(LevelParamId_t id, uint32_t value);

#endif /* APP_APP_FLASH_STORAGE_H_ */
