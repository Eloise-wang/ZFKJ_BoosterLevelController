/*
 * app_calibration.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 寄生电容校准 —— 上电加载基线 + 统一触发（串口/BLE/CAN）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 触发统一走 APP_Calibration_Request（非阻塞），执行在 Poll 里延迟完成
 */

#ifndef APP_APP_CALIBRATION_H_
#define APP_APP_CALIBRATION_H_

#include <stdbool.h>

/*******************************************************************************
 * API
 ******************************************************************************/

/* 上电初始化：读 flash 基线（无效则用默认值）→ 设置算法基线 */
void APP_Calibration_Init(void);

/*
 * 执行一次校准（阻塞）：
 *   1. 采集 10 次电容取均值（传感器需悬空 / 在空气中）
 *   2. 更新运行时基线
 *   3. 写入 flash
 *   返回 true 表示校准成功
 */
bool APP_Calibration_Trigger(void);

/* 【统一入口】请求校准：BLE / 串口 / CAN 收到校准指令后调用，非阻塞只置标志 */
void APP_Calibration_Request(void);

/* 【周期调用】检测校准请求（含串口调试命令 'c'）+ 执行校准 */
void APP_Calibration_Poll(void);

#endif /* APP_APP_CALIBRATION_H_ */
