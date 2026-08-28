/*
 * can_app.h
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: CAN 报文发送层接口
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 数据为 raw 值（已按 DBC 的 factor/offset 换算）
 */

#ifndef __CAN_APP_H__
#define __CAN_APP_H__

#include "ac7840x.h"
#include "can_drv.h"

#ifdef __cplusplus
extern "C" {
#endif

/* BLDC_Status 报文发送数据（raw 值） */
typedef struct {
    uint16_t temperature;   /* 温度 raw：12 bits = (T+200)*10 */
    uint16_t pressure;      /* 压力 raw：9 bits = P*100 */
    uint16_t current;       /* 电流 raw：9 bits = I*10 */
    uint16_t voltage;       /* 电压 raw：9 bits = V*10 */
    uint32_t working_time;  /* 工作时间 raw：24 bits = 秒 */
    uint8_t  pump_status;   /* 泵状态：1 bit */
} can_tx_data_t;

extern can_tx_data_t tx_data;

/* 发送 BLDC_Status 报文（0x18FFAF7F） */
int32_t CAN_SendBLDCStatus(uint8_t instance, can_transmit_buff_t type);

/* 发送液位百分比报文（0x18FEFCC6，当前默认值占位） */
int32_t CAN_SendTotalliquidlevel(uint8_t instance, can_transmit_buff_t type);

/* 发送 GCU1 报文（0x18FFEBC6，剩余液量 + 气瓶有效容积为真实值） */
int32_t CAN_SendGCU1Message(uint8_t instance, can_transmit_buff_t type, uint16_t residualVolume_L, uint16_t effectVolume_L);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_APP_H__ */
