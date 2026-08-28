/*
 * algo_cap_to_level.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 电容值 -> 液位（容积 + 高度）转换算法（含线性插值 + 寄生电容扣除）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 纯算法，无芯片依赖
 *           3. 依赖 algo_level_table 的查表数据
 *           4. pF 的小数部分（千分位）通过相邻两点线性插值，输出更平滑
 */

#ifndef ALGORITHM_ALGO_CAPTOLEVEL_H_
#define ALGORITHM_ALGO_CAPTOLEVEL_H_

#include <stdint.h>
#include "algo_level_table.h"

/*******************************************************************************
 * API
 ******************************************************************************/

/* 运行时设置寄生电容基线（未来 CAN / BLE 校准指令调用，单位 pF*1000） */
void ALGO_CapToLevel_SetBaseline(uint32_t baseline_pF_x1000);

/* 查询当前基线值 */
uint32_t ALGO_CapToLevel_GetBaseline(void);

/*
 * 电容值 -> 液位转换（固定点线性插值）：
 *
 *   流程：
 *     1. C_effective = max(cap_pF_x1000 - baseline, 0)     <- 扣除寄生电容
 *     2. 分离整数部分 N 和小数部分 f（千分位）
 *     3. 钳位 N 到 [0, MaxTableIndex_pF]
 *     4. 查表取 table[N] 和 table[N+1]，线性插值
 *     5. N 在表尾时直接取 table[N]，不插值
 *
 * 返回值：0 = 正常, 1 = 电容超限已钳位, 2 = 配置无效 (profile 为空)
 */
uint8_t ALGO_CapToLevel_Convert(const LngCylinderProfile_t *pProfile,
                                uint32_t cap_pF_x1000,
                                uint16_t *out_volume_L,
                                uint16_t *out_height_mm);

#endif /* ALGORITHM_ALGO_CAPTOLEVEL_H_ */
