
#include "bldc_convert.h"
#include "pt1000_float.h"
// 压力传感器参数（4mA~20mA电流型，线性）
#define PRESSURE_VOLTAGE_MIN    0.88f    // 对应0MPa的电压(V)
#define PRESSURE_VOLTAGE_MAX    4.4f     // 对应2.5MPa的电压(V)
#define PRESSURE_RANGE_MAX      2.5f     // 压力传感器量程(MPa)
#define PRESSURE_VOLTAGE_RANGE  (PRESSURE_VOLTAGE_MAX - PRESSURE_VOLTAGE_MIN)  // 3.52V
#define PRESSURE_LINEAR_SLOPE   (PRESSURE_RANGE_MAX / PRESSURE_VOLTAGE_RANGE)  // 0.7102 MPa/V
// ADC基本参数
#define ADC_REFERENCE_VOLTAGE   5.000f  // ADC参考电压
const uint32_t g_LpadcFullRange   = 4096U;

/**
 * @brief 1.压力传感器原始值转换为压力(MPa)
 */
float ADC_RawToPressure(uint16_t raw_value)
{
    float voltage = ADC_RawToVoltage(raw_value);
    return ADC_VoltageToPressure(voltage);
}


/**
 * @brief 2.电压转换为压力(MPa) - 4mA~20mA线性传感器
 */
float ADC_VoltageToPressure(float voltage)
{
    // 4mA~20mA电流型压力传感器线性转换
    // 0.6V对应0MPa，3.0V对应2.5MPa
    if (voltage < PRESSURE_VOLTAGE_MIN)
    {
        return 0.0f; // 低于最小电压返回0
    }
    if (voltage > PRESSURE_VOLTAGE_MAX)
    {
        voltage = PRESSURE_VOLTAGE_MAX; // 限制最大电压
    }
    
    // 线性公式：P = (V - V_min) * 斜率
    return (voltage - PRESSURE_VOLTAGE_MIN) * PRESSURE_LINEAR_SLOPE;
}

/**
 * @brief 原始ADC值转换为电压
 */
float ADC_RawToVoltage(uint16_t raw_value)
{
    // 使用board_utility.h中的全局分辨率配置
    // extern const uint32_t g_LpadcFullRange;
    return ((float)raw_value / (float)g_LpadcFullRange) * ADC_REFERENCE_VOLTAGE;
}

/**
 * @brief 温度传感器ADC值转换为电压
 */
float ADC_RawToVoltage_Temperature(uint16_t raw_value)
{
    return ADC_RawToVoltage(raw_value);
}

/**
 * @brief 电压转PT1000电阻值（基于实测标定数据）
 * 使用15个实测标定点进行分段线性插值
 */
float ADC_VoltageToResistance_PT1000(float voltage)
{
    // 实测电压-电阻标定数据表（基于电阻箱实测，15个标定点）
    typedef struct {
        float voltage;    // 测得的电压值 (V)
        float resistance; // 对应的电阻值 (Ω)
        float temperature; // 对应的温度值 (°C) - 仅用于注释
    } voltage_resistance_point_t;

    // 基于电阻箱实测的标定点（电压从小到大排序）- -40°C到90°C量程
    const voltage_resistance_point_t calib_points[] = {
        {0.205f,  842.7f,  -40.0f}, // ✅实测
        {0.533f,  882.2f,  -30.0f}, // ✅实测
        {0.871f,  921.6f,  -20.0f}, // ✅实测
        {1.161f,  956.9f,  -10.0f}, // ✅实测
        {1.505f,  1000.0f,   0.0f}, // ✅实测
        {1.826f,  1039.0f,  10.0f}, // ✅实测
        {2.144f,  1077.9f,  20.0f}, // ✅实测
        {2.394f,  1116.7f,  30.0f}, // ✅实测
        {2.477f,  1155.4f,  40.0f}, // ✅实测
        {2.564f,  1194.0f,  50.0f}, // ✅实测
        {2.666f,  1232.4f,  60.0f}, // ✅实测
        {2.773f,  1270.8f,  70.0f}, // ✅实测
        {2.883f,  1309.0f,  80.0f}, // ✅实测
        {2.993f,  1347.1f,  90.0f}, // ✅实测
    };

    const int num_points = sizeof(calib_points) / sizeof(calib_points[0]);

    // 边界处理 - 低于最低标定点
    if (voltage <= calib_points[0].voltage) {
        // 用第一段斜率外推
        float slope = (calib_points[1].resistance - calib_points[0].resistance) /
                     (calib_points[1].voltage - calib_points[0].voltage);
        float resistance = calib_points[0].resistance + slope * (voltage - calib_points[0].voltage);
        return (resistance < 100.0f) ? 100.0f : resistance; // 最小电阻限制
    }
    
    // 边界处理 - 高于最高标定点  
    if (voltage >= calib_points[num_points-1].voltage) {
        // 用最后一段斜率外推
        float slope = (calib_points[num_points-1].resistance - calib_points[num_points-2].resistance) /
                     (calib_points[num_points-1].voltage - calib_points[num_points-2].voltage);
        float resistance = calib_points[num_points-1].resistance + slope * (voltage - calib_points[num_points-1].voltage);
        return (resistance > 2000.0f) ? 2000.0f : resistance; // 最大电阻限制
    }
    
    // 在标定范围内，找到对应的区间进行线性插值
    for (int i = 0; i < num_points - 1; i++) {
        if (voltage >= calib_points[i].voltage && voltage <= calib_points[i+1].voltage) {
            // 线性插值计算电阻值
            float slope = (calib_points[i+1].resistance - calib_points[i].resistance) /
                         (calib_points[i+1].voltage - calib_points[i].voltage);
            return calib_points[i].resistance + slope * (voltage - calib_points[i].voltage);
        }
    }
    
    // 理论上不应该到达这里，返回默认值
    return 1000.0f; // 0°C对应的标准电阻值
}

/**
 * @brief PT1000电阻转温度（-200°C到+100°C范围）
 * 使用高精度查找表，超出范围返回错误值
 */
float PT1000_ResistanceToTemperature_Precise(float resistance)
{
    return pt1000_get_temp_float(resistance);
}


/**
 * @brief 电压转换为温度(°C) - 电压→电阻→温度两步转换法
 * 基于实测标定数据，避免电路参数误差影响
 */
float ADC_VoltageToTemperature(float voltage)
{
    // 第一步：电压转电阻（基于实测标定数据）
    float resistance = ADC_VoltageToResistance_PT1000(voltage);
    
    // 第二步：电阻转温度（基于PT1000标准分度表）
    float temperature = PT1000_ResistanceToTemperature_Precise(resistance);
    
    // 检查是否超出有效范围
    if (temperature == PT1000_RESISTANCE_OUT_OF_RANGE_F) {
        return -999.0f; // 返回错误值
    }
    
    return temperature;
}




