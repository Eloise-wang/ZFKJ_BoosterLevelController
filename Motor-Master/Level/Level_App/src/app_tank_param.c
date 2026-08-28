/*
 * app_tank_param.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 气瓶参数配置应用层实现
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. flash 读写委托 app_flash_storage
 */

#include "app_tank_param.h"
#include "app_flash_storage.h"
#include "level_config.h"

static const LngCylinderProfile_t *s_pProfile = 0;

bool APP_TankParam_Init(void)
{
    uint16_t vol = LEVEL_DEFAULT_CYLINDER_VOL_L;
    uint16_t len = LEVEL_DEFAULT_SENSOR_LENGTH_MM;
    uint32_t flashValue;

    if (APP_FlashStorage_Read(LEVEL_PARAM_CYLINDER_VOL, &flashValue))
    {
        vol = (uint16_t)flashValue;
    }
    if (APP_FlashStorage_Read(LEVEL_PARAM_SENSOR_LENGTH, &flashValue))
    {
        len = (uint16_t)flashValue;
    }

    s_pProfile = AutoMatch_Cylinder_Profile(vol, len);

    return (s_pProfile != 0);
}

bool APP_TankParam_Config(uint16_t cylinderVol_L, uint16_t sensorLength_mm)
{
    const LngCylinderProfile_t *p = AutoMatch_Cylinder_Profile(cylinderVol_L, sensorLength_mm);

    if (p == 0)
    {
        return false;
    }

    s_pProfile = p;

    /* 改了就存 flash，下次开机优先读 flash */
    APP_FlashStorage_Write(LEVEL_PARAM_CYLINDER_VOL, cylinderVol_L);
    APP_FlashStorage_Write(LEVEL_PARAM_SENSOR_LENGTH, sensorLength_mm);

    return true;
}

const LngCylinderProfile_t * APP_TankParam_GetProfile(void)
{
    return s_pProfile;
}

bool APP_TankParam_IsConfigured(void)
{
    return (s_pProfile != 0);
}
