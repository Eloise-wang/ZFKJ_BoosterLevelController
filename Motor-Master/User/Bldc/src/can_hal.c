/*
 * can_hal.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: CAN 驱动配置层（初始化 + 接收回调）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. 波特率 / GPIO / 滤波器 / 中断回调 在此配置
 */

#include "debugout_ac7840x.h"
#include "gpio_drv.h"
#include "can_drv.h"
#include "can_hal.h"

/* ===================== 定义 ===================== */
#define CAN_SOURCE_CLOCK        (60UL)   /* 时钟源 60M */
#define CAN_MSG_HANDLE_DIRECT   (1UL)    /* 是否直接打印接收消息 */
#define CAN_TIME_STAMP_ENABLE   (0UL)    /* 时间戳使能 */

/* ===================== 类型 ===================== */
typedef struct
{
    uint32_t recvCount;   /* 接收消息计数 */
    uint32_t sendCount;   /* 发送消息计数 */
} can_cur_node_t;

/* ===================== 波特率表 ===================== */
#if (CAN_SOURCE_CLOCK == 60UL)
static const can_time_segment_t s_canBitrate[CAN_BITRATE_NUM] =
{
    {0x0D, 0x04, 0x04, 0x02},  /* 1M, 75% */
    {0x12, 0x04, 0x04, 0x02},  /* 800K, 80% */
    {0x1C, 0x09, 0x09, 0x02},  /* 500K, 75% */
    {0x1C, 0x09, 0x09, 0x05},  /* 250K, 75% */
    {0x1C, 0x09, 0x09, 0x0B},  /* 125K, 75% */
    {0x1C, 0x09, 0x09, 0x0E},  /* 100K, 75% */
    {0x1C, 0x09, 0x09, 0x1D},  /* 50K, 75% */
};
#endif

/* ===================== 接收滤波器（当前 filterNum=0 未启用） ===================== */
static const can_filter_config_t s_canFilterList[16] =
{
    {0x00000001, 0x00000000, CAN_MSG_ID_BOTH},   /* ID 0x001 */
    {0x00000002, 0x00000000, CAN_MSG_ID_STD},    /* ID 0x002 标准帧 */
    {0x00000013, 0x00000000, CAN_MSG_ID_EXT},    /* ID 0x013 扩展帧 */
    {0x00000124, 0x00000000, CAN_MSG_ID_BOTH},   /* ID 0x124 */
    {0x00000050, 0x1FFFFF0F, CAN_MSG_ID_BOTH},   /* ID 0x...X5X */
    {0x00000060, 0x1FFFFF0F, CAN_MSG_ID_BOTH},   /* ID 0x...X6X */
    {0x00000007, 0x1FFFFFF0, CAN_MSG_ID_BOTH},   /* ID 0x...XX7 */
    {0x00000008, 0x1FFFFFF0, CAN_MSG_ID_BOTH},   /* ID 0x...XX8 */
    {0x00000009, 0x1FFFFFF0, CAN_MSG_ID_STD},    /* ID 0xXX9 标准帧 */
    {0x0000000a, 0x1FFFFFF0, CAN_MSG_ID_EXT},    /* ID 0x...XXXa 扩展帧 */
    {0x00000700, 0x1FFFF0FF, CAN_MSG_ID_BOTH},   /* ID 0x...X7XX */
    {0x0000c000, 0x1FFF0FFF, CAN_MSG_ID_EXT},    /* ID 0x...XCXXX 扩展帧 */
    {0x000d0000, 0x1FF0FFFF, CAN_MSG_ID_EXT},    /* ID 0x...XDXXX 扩展帧 */
    {0x00e00000, 0x1F0FFFFF, CAN_MSG_ID_EXT},    /* ID 0x...XEX.XXXX 扩展帧 */
    {0x0f000000, 0x10FFFFFF, CAN_MSG_ID_EXT},    /* 扩展帧 */
    {0x10000000, 0x0FFFFFFF, CAN_MSG_ID_EXT},    /* 扩展帧 */
};

static can_cur_node_t s_canCurNode[CAN_INSTANCE_MAX] = {0};

/* ===================== 函数 ===================== */

/* CAN GPIO 初始化 */
static void CAN_InitGPIO(uint8_t instance)
{
    if (0U == instance)
    {
        GPIO_DRV_SetMuxModeSel(PORTE, 4U, PORT_MUX_ALT5);   /* CAN0_RX */
        GPIO_DRV_SetMuxModeSel(PORTE, 5U, PORT_MUX_ALT5);   /* CAN0_TX */
        GPIO_DRV_SetMuxModeSel(PORTE, 10U, PORT_MUX_ALT5);  /* 收发器 standby */
    }
}

/* 获取正常波特率 */
static can_time_segment_t CAN_GetNormalBitrate(can_bitrate_t index)
{
    can_time_segment_t bitrate = {0};

    if (index < CAN_BITRATE_NUM)
    {
        bitrate = s_canBitrate[index];
    }

    return bitrate;
}

/* 接收消息处理 */
static void CAN_HandleMsg(uint8_t instance, const can_msg_info_t *msgInfo)
{
    uint8_t i = 0;

    s_canCurNode[instance].recvCount++;
#if CAN_MSG_HANDLE_DIRECT
    if (msgInfo->IDE)
    {
        printf("CAN[%d] RecvCount:%06d ID:%08x DLC:%d", instance, s_canCurNode[instance].recvCount, msgInfo->ID, msgInfo->DLC);
    }
    else
    {
        printf("CAN[%d] RecvCount:%06d ID:%03x DLC:%d", instance, s_canCurNode[instance].recvCount, msgInfo->ID, msgInfo->DLC);
    }
    if ((0 == msgInfo->RTR) && msgInfo->DLC)
    {
        printf("\r\tData: ");
        for (i = 0; (i < msgInfo->DLC) && (i < 8); i++)
        {
            printf(" %02x", msgInfo->DATA[i]);
        }
    }
    printf("\r\n");
#endif
}

/* CAN 中断回调 */
static void CAN_EventCallback(uint8_t instance, uint32_t event, uint32_t koer)
{
    can_msg_info_t recvMsg = {0};
    uint8_t recvData[8] = {0};

    if (event & (uint32_t)CAN_EVENT_BUS_ERROR)
    {
        /* 总线错误 */
    }

    if (event & (uint32_t)CAN_EVENT_RECEIVE_DONE)
    {
        while (CAN_DRV_GetRbufStatus(instance))
        {
            recvMsg.DATA = recvData;
            if (!CAN_DRV_Receive(instance, &recvMsg))
            {
                CAN_HandleMsg(instance, &recvMsg);
            }
        }
    }
}

/* CAN 初始化 */
void CAN_Init(void)
{
    uint8_t instance = 0U;
    can_user_config_t canCfg = {0};
    can_bitrate_t bitrateIndex = CAN_BITRATE_250K;   /* 波特率 */

    canCfg.filterNum = 0U;                            /* 滤波器数量 */
    canCfg.canMode = CAN_NORMAL_MODE;                 /* 正常模式 */
    canCfg.interruptEn = true;                        /* 使能中断 */
    canCfg.tsMode = CAN_TSMODE_FIFO;                  /* FIFO 模式 */
    canCfg.tsAmount = CAN_TRANSMIT_SEC_ALL;           /* TSALL */
    canCfg.tpss = false;                              /* 禁用 PTB 单次发送 */
    canCfg.tsss = false;                              /* 禁用 STB 单次发送 */
    canCfg.rom = CAN_ROM_OVER_WRITE;                  /* 接收缓存满时覆盖最旧 */
    canCfg.errorWarningLimit = 0x0BU;                 /* 错误警告阈值 */
#if CAN_TIME_STAMP_ENABLE
    canCfg.timeStampEn = true;
    canCfg.timeStampClkSrc = CAN_TIME_STAMP_CLK_SRC_EXT;
    canCfg.timeStampClkDiv = CAN_TIME_STAMP_CLK_DIV_8;
    canCfg.timeStampPos = CAN_TIME_STAMP_SOF;
#endif
    canCfg.dmaRecvEn = false;                         /* 不用 DMA */
    canCfg.memEccEn = false;                          /* 关 ECC */
    canCfg.wakeupIntEn = false;                       /* 关唤醒中断 */
    canCfg.busOffRecDisable = false;                  /* 关自动 busoff 恢复 */
    canCfg.interruptMask = CAN_IRQ_ALL_ENABLE_MSK;    /* 使能所有中断 */
    canCfg.bitrate = CAN_GetNormalBitrate(bitrateIndex);
    canCfg.filterList = (can_filter_config_t *)s_canFilterList;
    canCfg.callback = (can_callback_t)CAN_EventCallback;

    CAN_InitGPIO(instance);
    (void)CAN_DRV_Init(instance, &canCfg);
}
