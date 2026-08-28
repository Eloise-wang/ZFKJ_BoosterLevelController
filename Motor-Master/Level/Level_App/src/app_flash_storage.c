/*
 * app_flash_storage.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 液位参数 Flash 存储管理实现（16B 帧 + 校验和）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 直接使用 FLASH_DRV（flashConfig 由 BLDC 模块初始化）
 *           3. 帧布局：[0:3]magic [4:7]寄生电容 [8:9]容积 [10:11]长度 [12:13]校验和 [14:15]填充
 */

#include "app_flash_storage.h"
#include "level_config.h"
#include "flash_drv.h"

/* flashConfig 定义在 bldc_data_access_eflash.c，由 BLDC 模块初始化 */
extern flash_config_t flashConfig;

/*******************************************************************************
 * 帧结构（与 Flash 布局一一对应）
 ******************************************************************************/

typedef struct
{
    uint32_t magic;                    /* 帧头标识 */
    uint32_t parasitic_cap_pF_x1000;   /* 寄生电容 */
    uint16_t cylinderVol_L;            /* 气瓶容积 */
    uint16_t sensorLength_mm;          /* 传感器长度 */
    uint16_t checksum;                 /* 校验和，覆盖前 12 字节 */
    uint16_t padding;                  /* 对齐填充 */
} LevelFlashFrame_t;

static LevelFlashFrame_t s_frame;

/*******************************************************************************
 * Static Helpers
 ******************************************************************************/

/* 简单累加校验和（覆盖前 12 字节），与 BLDC 的 DataCheckSum 风格一致 */
static uint16_t FlashStorage_ComputeChecksum(const uint8_t *pData)
{
    uint16_t sum = 0U;
    uint32_t i;

    for (i = 0U; i < 12U; i++)
    {
        sum = (uint16_t)(sum + pData[i]);
    }

    return sum;
}

/* 从 Flash 读整帧到 s_frame，返回 true 表示 magic + 校验和有效 */
static bool FlashStorage_ReadFrame(void)
{
    (void)FLASH_DRV_Read(&flashConfig, LEVEL_FLASH_STORAGE_ADDR,
                         (uint8_t *)&s_frame, LEVEL_FLASH_FRAME_SIZE);

    if (s_frame.magic != LEVEL_FLASH_MAGIC)
    {
        return false;
    }

    return (FlashStorage_ComputeChecksum((const uint8_t *)&s_frame) == s_frame.checksum);
}

/* 将 s_frame 写入 Flash（填充校验和 → 擦除 → 编程） */
static bool FlashStorage_WriteFrame(void)
{
    status_t status;

    s_frame.checksum = FlashStorage_ComputeChecksum((const uint8_t *)&s_frame);
    s_frame.padding  = 0U;

    FLASH_DRV_UnlockCtrl();
    status = FLASH_DRV_EraseSector(&flashConfig, LEVEL_FLASH_STORAGE_ADDR, LEVEL_FLASH_SECTOR_SIZE);
    if (status == STATUS_SUCCESS)
    {
        status = FLASH_DRV_Program(&flashConfig, LEVEL_FLASH_STORAGE_ADDR,
                                   LEVEL_FLASH_FRAME_SIZE, (const uint8_t *)&s_frame);
    }
    FLASH_DRV_LockCtrl();

    return (status == STATUS_SUCCESS);
}

/*******************************************************************************
 * API
 ******************************************************************************/

bool APP_FlashStorage_Init(void)
{
    if (FlashStorage_ReadFrame())
    {
        return true;
    }

    /* 首次上电（或 flash 损坏）：写入默认值 */
    s_frame.magic                  = LEVEL_FLASH_MAGIC;
    s_frame.parasitic_cap_pF_x1000 = LEVEL_DEFAULT_PARASITIC_CAP_PF_X1000;
    s_frame.cylinderVol_L          = LEVEL_DEFAULT_CYLINDER_VOL_L;
    s_frame.sensorLength_mm        = LEVEL_DEFAULT_SENSOR_LENGTH_MM;

    return FlashStorage_WriteFrame();
}

bool APP_FlashStorage_IsValid(void)
{
    return FlashStorage_ReadFrame();
}

bool APP_FlashStorage_Read(LevelParamId_t id, uint32_t *outValue)
{
    if (!FlashStorage_ReadFrame())
    {
        return false;
    }

    switch (id)
    {
    case LEVEL_PARAM_PARASITIC_CAP:
        *outValue = s_frame.parasitic_cap_pF_x1000;
        return true;

    case LEVEL_PARAM_CYLINDER_VOL:
        *outValue = (uint32_t)s_frame.cylinderVol_L;
        return true;

    case LEVEL_PARAM_SENSOR_LENGTH:
        *outValue = (uint32_t)s_frame.sensorLength_mm;
        return true;

    default:
        return false;
    }
}

bool APP_FlashStorage_Write(LevelParamId_t id, uint32_t value)
{
    /* 先读现帧；无效则用默认值初始化 */
    (void)FlashStorage_ReadFrame();

    if (s_frame.magic != LEVEL_FLASH_MAGIC)
    {
        s_frame.magic                  = LEVEL_FLASH_MAGIC;
        s_frame.parasitic_cap_pF_x1000 = LEVEL_DEFAULT_PARASITIC_CAP_PF_X1000;
        s_frame.cylinderVol_L          = LEVEL_DEFAULT_CYLINDER_VOL_L;
        s_frame.sensorLength_mm        = LEVEL_DEFAULT_SENSOR_LENGTH_MM;
    }

    switch (id)
    {
    case LEVEL_PARAM_PARASITIC_CAP:
        s_frame.parasitic_cap_pF_x1000 = value;
        break;

    case LEVEL_PARAM_CYLINDER_VOL:
        s_frame.cylinderVol_L = (uint16_t)value;
        break;

    case LEVEL_PARAM_SENSOR_LENGTH:
        s_frame.sensorLength_mm = (uint16_t)value;
        break;

    default:
        return false;
    }

    return FlashStorage_WriteFrame();
}
