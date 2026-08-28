/*
 * app_ble.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: BLE 应用层 —— 命令处理 + 数据上报
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 与液位交互走统一入口（APP_TankParam_Config / APP_Calibration_Request / g_levelData）
 */

#ifndef APP_APP_BLE_H_
#define APP_APP_BLE_H_

/*******************************************************************************
 * API
 ******************************************************************************/

/* BLE 初始化（上电调用一次） */
void APP_BLE_Init(void);

/* BLE 周期任务（主循环 / 任务里周期调用） */
void APP_BLE_Task(void);

#endif /* APP_APP_BLE_H_ */
