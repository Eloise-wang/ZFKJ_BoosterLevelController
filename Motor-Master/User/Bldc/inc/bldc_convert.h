#ifndef __BLDC_CONVERT_H
#define __BLDC_CONVERT_H

#include "stdint.h"

float ADC_RawToPressure(uint16_t raw_value);
float ADC_VoltageToPressure(float voltage);

// ADC通道定义（根据实际硬件配置）
#define TEMP_ADC_CHANNEL         9U      // 温度传感器通道 (ADC0_CH_9, PC1引脚) - ADC0_RSEQ_0
#define PRESSURE_ADC_CHANNEL     8U      // 压力传感器通道 (ADC0_CH_8, PC0引脚) - ADC0_RSEQ_1

// ADC基本参数（根据实际测量修正）
#define ADC_REFERENCE_VOLTAGE   5.000f  // ADC参考电压

// PT1000温度传感器参数（基于实测标定数据）
// 标定范围：-40°C到90°C（130°C量程）
// 电阻范围：待标定
// 电压范围：待标定
#define PT1000_TEMP_MIN_CALIB      -40.0f  // 实测标定最低温度(°C)
#define PT1000_TEMP_MAX_CALIB       90.0f  // 实测标定最高温度(°C)
#define PT1000_RESISTANCE_MIN_CALIB 842.7f   // 实测标定最小电阻(Ω)
#define PT1000_RESISTANCE_MAX_CALIB 1347.1f   // 实测标定最大电阻(Ω)
#define PT1000_VOLTAGE_MIN_CALIB    0.205f   // 实测标定最小电压(V)
#define PT1000_VOLTAGE_MAX_CALIB    2.993f   // 实测标定最大电压(V)

// PT1000分度表节点数（查找表覆盖-200°C到+100°C，间隔1°C）
#define PT1000_TABLE_SIZE_TOTAL     301      // (-200到+100，共301个点)
#define PT1000_TABLE_MIN_TEMP       -200     // 分度表最低温度
#define PT1000_TABLE_MAX_TEMP       100      // 分度表最高温度
#define PT1000_RESISTANCE_OUT_OF_RANGE_F (-999.0f)

// 函数声明
float ADC_RawToVoltage(uint16_t raw_value);//电压转换
float ADC_RawToVoltage_Temperature(uint16_t raw_value);//温度转换
float ADC_VoltageToResistance_PT1000(float voltage);     // 电压转电阻（基于实测标定数据）
float PT1000_ResistanceToTemperature_Precise(float resistance);  // 电阻转温度（基于PT1000标准分度表）
float ADC_VoltageToTemperature(float voltage);           // 电压转温度（主函数，两步转换）

#endif

