/*
 * can_app.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: CAN 报文发送层实现（3 条报文）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 报文定义见 doc/CAN资料/ZZL_ZFKJ_BoosterLevelController.dbc
 */

#include "can_app.h"

/* ===================== 变量 ===================== */

can_tx_data_t tx_data = {0};

/* ===================== 函数 ===================== */

/*
 * 发送 BLDC_Status 报文（0x18FFAF7F）
 * 打包顺序与 DBC 一致：温度/压力/电流/电压/工作时间/泵状态
 */
int32_t CAN_SendBLDCStatus(uint8_t instance, can_transmit_buff_t type)
{
    int32_t ret = 1;
    static can_msg_info_t s_sendMsg = {0};
    static uint8_t sendData[8] = {0};

    if (!CAN_DRV_IsTransmitBusy(instance, type))
    {
        s_sendMsg.ID  = 0x18FFAF7F;
        s_sendMsg.IDE = 1;               /* 扩展帧 */
        s_sendMsg.RTR = 0;
        s_sendMsg.DLC = 8;
        s_sendMsg.DATA = sendData;

        *((uint64_t*)sendData) = (
            ((uint64_t)tx_data.temperature  & 0x0FFF)   << 0  |   /* bit0~11  */
            ((uint64_t)tx_data.pressure     & 0x01FF)   << 12 |   /* bit12~20 */
            ((uint64_t)tx_data.current      & 0x01FF)   << 21 |   /* bit21~29 */
            ((uint64_t)tx_data.voltage      & 0x01FF)   << 30 |   /* bit30~38 */
            ((uint64_t)tx_data.working_time & 0xFFFFFF) << 39 |   /* bit39~62 */
            ((uint64_t)tx_data.pump_status  & 0x01)     << 63     /* bit63    */
        );

        if (STATUS_SUCCESS == CAN_DRV_Send(instance, &s_sendMsg, type))
        {
            ret = 0;
        }
    }

    return ret;
}

/*
 * 发送液位百分比报文（0x18FEFCC6）
 * 当前全部默认值占位，后续接真实液位百分比
 */
int32_t CAN_SendTotalliquidlevel(uint8_t instance, can_transmit_buff_t type)
{
    int32_t ret = 1;
    static can_msg_info_t s_sendMsg = {0};
    static uint8_t sendData[8] = {0};   /* 全部默认值占位 */

    if (!CAN_DRV_IsTransmitBusy(instance, type))
    {
        s_sendMsg.ID  = 0x18FEFCC6;
        s_sendMsg.IDE = 1;               /* 扩展帧 */
        s_sendMsg.RTR = 0;
        s_sendMsg.DLC = 8;
        s_sendMsg.DATA = sendData;

        if (STATUS_SUCCESS == CAN_DRV_Send(instance, &s_sendMsg, type))
        {
            ret = 0;
        }
    }

    return ret;
}

/*
 * 发送 GCU1 报文（0x18FFEBC6）
 * 剩余液量 + 气瓶有效容积为真实值，其余默认值占位
 */
int32_t CAN_SendGCU1Message(uint8_t instance, can_transmit_buff_t type, uint16_t residualVolume_L, uint16_t effectVolume_L)
{
    int32_t ret = 1;
    static can_msg_info_t s_sendMsg = {0};
    static uint8_t sendData[8];

    if (!CAN_DRV_IsTransmitBusy(instance, type))
    {
        /* 默认值占位（状态位等全为 0） */
        sendData[0] = 0U;
        sendData[1] = 0U;
        sendData[2] = 0U;
        sendData[3] = 0U;
        sendData[4] = 0U;

        /* ResidualFluidVolume (52|12): byte6[4:7] + byte7 */
        sendData[6] = (uint8_t)((residualVolume_L << 4) & 0xF0U);
        sendData[7] = (uint8_t)(residualVolume_L >> 4);

        /* GasCylinderEffectVolume (40|12): byte5 + byte6[0:3] */
        sendData[5]  = (uint8_t)(effectVolume_L & 0xFFU);
        sendData[6] |= (uint8_t)((effectVolume_L >> 8) & 0x0FU);

        s_sendMsg.ID  = 0x18FFEBC6;
        s_sendMsg.IDE = 1;               /* 扩展帧 */
        s_sendMsg.RTR = 0;
        s_sendMsg.DLC = 8;
        s_sendMsg.DATA = sendData;

        if (STATUS_SUCCESS == CAN_DRV_Send(instance, &s_sendMsg, type))
        {
            ret = 0;
        }
    }

    return ret;
}
