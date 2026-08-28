/*
 * pcap01_hal.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: PCAP01 电容传感器 HAL 层（基于 SPI0 硬件 SPI）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. SPI 模式：Mode 1 (CPOL=0, CPHA=1), CS0 低有效
 *           3. 连续 CS 模式，多字节传输期间 SSN 保持低电平
 */

#ifndef HAL_PCAP01_H_
#define HAL_PCAP01_H_

#include <stdint.h>

/*******************************************************************************
 * API
 ******************************************************************************/

/* 初始化 SPI0 + 复位 PCAP01 + 下载 DSP 固件 + 写配置寄存器 + 启动转换 */
void PCAP01_Init(void);

/* 读取结果寄存器，index 为结果/状态寄存器索引 */
uint32_t PCAP01_ReadData(uint32_t index);

/* 24bit 原始值 -> 电容值（pF * 1000，千分位定点） */
uint32_t PCAP01_RawToCapacitance_pF(uint32_t rawValue);

#endif /* HAL_PCAP01_H_ */
