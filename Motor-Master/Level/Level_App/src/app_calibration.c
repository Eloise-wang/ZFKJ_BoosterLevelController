/*
 * app_calibration.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 寄生电容校准实现
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 触发源（CAN/BLE）留空，APP_Calibration_Trigger 供外部调用
 */

#include "app_calibration.h"
#include "app_flash_storage.h"
#include "app_level.h"
#include "algo_cap_to_level.h"
#include "level_config.h"

#define CALIB_SAMPLE_COUNT  10U   /* 校准时采样次数 */

void APP_Calibration_Init(void)
{
    uint32_t baseline = LEVEL_DEFAULT_PARASITIC_CAP_PF_X1000;
    uint32_t flashValue;

    if (APP_FlashStorage_Read(LEVEL_PARAM_PARASITIC_CAP, &flashValue))
    {
        baseline = flashValue;
    }

    ALGO_CapToLevel_SetBaseline(baseline);
}

bool APP_Calibration_Trigger(void)
{
    uint32_t sum = 0U;
    uint32_t cap;
    uint32_t newBaseline;
    uint32_t i;

    for (i = 0U; i < CALIB_SAMPLE_COUNT; i++)
    {
        if (APP_Level_ReadCapacitance_pF_x1000(&cap) != 0U)
        {
            return false;
        }
        sum += cap;
    }

    newBaseline = sum / CALIB_SAMPLE_COUNT;

    ALGO_CapToLevel_SetBaseline(newBaseline);
    APP_FlashStorage_Write(LEVEL_PARAM_PARASITIC_CAP, newBaseline);

    return true;
}
