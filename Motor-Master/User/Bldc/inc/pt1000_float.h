/**
 * @file pt1000_float.h
 * @brief PT1000 Temperature Sensor - Floating Point Implementation
 * 
 * 针对MCX W71 Cortex-M33 FPU优化的浮点数版本实现
 * 温度范围：-200°C 到 +100°C
 * 基于IEC 60751标准
 */

#ifndef PT1000_FLOAT_H
#define PT1000_FLOAT_H

#include <stdint.h>

// 定义错误码，用于表示输入电阻超出范围
#define PT1000_RESISTANCE_OUT_OF_RANGE_F (-999.0f)

/**
 * @brief 【浮点版本】根据测量的电阻值计算温度
 * @param resistance 测得的PT1000电阻值 (单位: Ohm)
 * @return float     计算出的温度值 (单位: °C)
 *                   如果电阻值超出查找表范围，返回 PT1000_RESISTANCE_OUT_OF_RANGE_F
 */
float pt1000_get_temp_float(float resistance);

/**
 * @brief 【浮点版本】根据ADC原始值计算温度（适配放大倍数=10的电路）
 * @param adc_raw    ADC原始采样值
 * @param adc_ref_mv ADC参考电压 (单位: mV)
 * @param adc_bits   ADC分辨率位数 (如12位ADC则为12)
 * @return float     计算出的温度值 (单位: °C)
 *                   如果计算出的电阻值超出查找表范围，返回 PT1000_RESISTANCE_OUT_OF_RANGE_F
 */
float pt1000_adc_to_temp_float(uint32_t adc_raw, float adc_ref_mv, uint8_t adc_bits);

/**
 * @brief 【浮点版本】根据电压直接计算温度
 * @param voltage_v  输入电压 (单位: V)
 * @return float     计算出的温度值 (单位: °C)
 */
float pt1000_voltage_to_temp_float(float voltage_v);

#endif // PT1000_FLOAT_H 
