/*
 * app_ble.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: BLE 应用层实现
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. TODO: 命令处理 ——
 *              下发气瓶参数 → APP_TankParam_Config()
 *              触发校准     → APP_Calibration_Request()
 *              上报液位     → 发送 g_levelData
 */

#include "app_ble.h"
#include "ch9141.h"
#include "app_tank_param.h"
#include "app_calibration.h"
#include "app_level.h"

void APP_BLE_Init(void)
{
    CH9141_Init();
}

void APP_BLE_Task(void)
{
    CH9141_Poll();
    /* TODO: 周期性上报 g_levelData */
}
