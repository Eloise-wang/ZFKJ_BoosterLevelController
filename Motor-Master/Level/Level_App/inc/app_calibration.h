/*
 * app_calibration.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 寄生电容校准 —— 上电加载基线 + 外部触发校准
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 触发源（CAN/BLE）暂未设计，APP_Calibration_Trigger 留作入口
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
 * 执行一次校准（供未来 CAN/BLE 触发调用）：
 *   1. 采集 10 次电容取均值
 *   2. 更新运行时基线
 *   3. 写入 flash
 *   返回 true 表示校准成功
 */
bool APP_Calibration_Trigger(void);

#endif /* APP_APP_CALIBRATION_H_ */
