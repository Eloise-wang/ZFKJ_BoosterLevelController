/**
 * @file pt1000_float.c
 * @brief PT1000 Temperature Sensor - Floating Point Implementation
 * 
 * 针对MCX W71 Cortex-M33 FPU优化的浮点数版本实现
 * 电路放大倍数：10倍
 * 温度范围：-40°C 到 +85°C
 */

#include "pt1000_float.h"
#include "pt1000_lut.h"

/**
 * @brief 【浮点版本】根据测量的电阻值计算温度，使用二分查找+线性插值
 * @param resistance 测得的PT1000电阻值 (单位: Ohm)
 * @return float     计算出的温度值 (单位: °C)
 */
float pt1000_get_temp_float(float resistance) {
    // 1. 边界检查
    if (resistance < PT1000_LUT_FLOAT[0] || 
        resistance > PT1000_LUT_FLOAT[LUT_TABLE_SIZE - 1]) {
        return PT1000_RESISTANCE_OUT_OF_RANGE_F;
    }

    // 2. 二分法查找电阻所在的区间索引
    uint16_t low = 0;
    uint16_t high = LUT_TABLE_SIZE - 1;
    uint16_t mid;

    while (low <= high) {
        mid = low + (high - low) / 2;
        if (resistance < PT1000_LUT_FLOAT[mid]) {
            high = mid - 1;
        } else if (resistance > PT1000_LUT_FLOAT[mid]) {
            low = mid + 1;
        } else {
            // 精确匹配
            return (float)(LUT_TEMP_START_C + mid * LUT_TEMP_STEP_C);
        }
    }
    
    uint16_t index_low = high;
    
    // 防止数组越界
    if (index_low >= LUT_TABLE_SIZE - 1) {
        index_low = LUT_TABLE_SIZE - 2;
    }

    // 3. 分段线性插值
    float r1 = PT1000_LUT_FLOAT[index_low];
    float r2 = PT1000_LUT_FLOAT[index_low + 1];
    
    float t1 = (float)(LUT_TEMP_START_C + index_low * LUT_TEMP_STEP_C);
    float t2 = (float)(LUT_TEMP_START_C + (index_low + 1) * LUT_TEMP_STEP_C);

    // 线性插值公式: T = T1 + (R-R1)/(R2-R1) * (T2-T1)
    float temperature = t1 + (t2 - t1) * (resistance - r1) / (r2 - r1);

    return temperature;
}

/**
 * @brief 【浮点版本】根据电压直接计算温度
 * 适配现有的ADC_VoltageToTemperature函数调用
 */
float pt1000_voltage_to_temp_float(float voltage_v) {
    // 根据INA826电路特性反推PT1000电阻值
    // INA826增益公式：G = 1 + R_INT/R_G = 1 + 50kΩ/5.49kΩ ≈ 10.16
    const float CIRCUIT_GAIN = 10.16f;     // 基于INA826公式和R72=5.49kΩ的精确增益
    const float WORK_CURRENT_A = 0.0002f;  // 工作电流 0.2mA
    
    // 计算PT1000电阻值
    float pt1000_resistance = voltage_v / (CIRCUIT_GAIN * WORK_CURRENT_A);
    
    // 调用电阻转温度函数
    float temperature = pt1000_get_temp_float(pt1000_resistance);
    
    // 注意：校准偏移在adc_collector.c中统一处理，这里不再应用
    
    return temperature;
}

/**
 * @brief 【浮点版本】根据ADC原始值计算温度（适配放大倍数=10的INA826电路）
 * 
 * 电路分析（基于电路图）：
 * - INA826仪表放大器，增益由外接电阻R72设定
 * - INA826增益公式：G = 1 + R_INT/R_G
 *   其中：R_INT = 50kΩ（芯片内部反馈电阻，典型值）
 *         R_G = R72 = 5.49kΩ（外接增益电阻）
 * - 计算得：G = 1 + 50kΩ/5.49kΩ ≈ 10.16倍
 * - PT1000作为差分输入，工作电流约0.2mA
 * - 输出电压 = 增益 × PT1000电压降
 * 
 * @param adc_raw    ADC原始采样值 (0 ~ 2^adc_bits - 1)
 * @param adc_ref_mv ADC参考电压 (单位: mV)，通常为3300mV
 * @param adc_bits   ADC分辨率位数 (如12位ADC则为12)
 * @return float     计算出的温度值 (单位: °C)
 */
float pt1000_adc_to_temp_float(uint32_t adc_raw, float adc_ref_mv, uint8_t adc_bits) {
    // 1. 将ADC原始值转换为电压 (V)
    float adc_voltage_v = ((float)adc_raw * adc_ref_mv / 1000.0f) / (float)((1UL << adc_bits) - 1);
    
    // 2. 根据INA826电路特性反推PT1000电阻值
    // 基于实际测量标定：室温时ADC=2.144V，对应约25-30°C
    // INA826增益公式：G = 1 + R_INT/R_G = 1 + 50kΩ/5.49kΩ ≈ 10.16
    // 电阻计算：R = V_adc / (增益 × 工作电流)
    const float CIRCUIT_GAIN = 10.16f;     // 基于INA826公式和R72=5.49kΩ的精确增益
    const float WORK_CURRENT_A = 0.0002f;  // 工作电流 0.2mA
    
    // 计算PT1000电阻值
    float pt1000_resistance = adc_voltage_v / (CIRCUIT_GAIN * WORK_CURRENT_A);
    
    // 3. 应用校准修正
    // 原校准基于20倍放大，现在改为10.16倍，需要调整校准参数
    // 原校准：10.8°C偏移（基于20倍放大）
    // 新校准：按比例调整 = 10.8°C × (10.16/20) ≈ 5.49°C
//    const float CALIBRATION_OFFSET_C = 10.8f * (10.16f / 20.0f);  // 按比例调整校准偏移量
    
    // 4. 调用电阻转温度函数
    float temperature = pt1000_get_temp_float(pt1000_resistance);
    
    
    return temperature;
} 
