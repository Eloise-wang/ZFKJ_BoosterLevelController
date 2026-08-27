/* Copyright Statement:
 *
 * This software/firmware and related documentation ("AutoChips Software") are
 * protected under relevant copyright laws. The information contained herein is
 * confidential and proprietary to AutoChips Inc. and/or its licensors. Without
 * the prior written permission of AutoChips inc. and/or its licensors, any
 * reproduction, modification, use or disclosure of AutoChips Software, and
 * information contained herein, in whole or in part, shall be strictly
 * prohibited.
 *
 * AutoChips Inc. (C) 2024. All rights reserved.
 *
 * BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
 * THAT THE SOFTWARE/FIRMWARE AND ITS DOCUMENTATIONS ("AUTOCHIPS SOFTWARE")
 * RECEIVED FROM AUTOCHIPS AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER
 * ON AN "AS-IS" BASIS ONLY. AUTOCHIPS EXPRESSLY DISCLAIMS ANY AND ALL
 * WARRANTIES, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR
 * NONINFRINGEMENT. NEITHER DOES AUTOCHIPS PROVIDE ANY WARRANTY WHATSOEVER WITH
 * RESPECT TO THE SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY,
 * INCORPORATED IN, OR SUPPLIED WITH THE AUTOCHIPS SOFTWARE, AND RECEIVER AGREES
 * TO LOOK ONLY TO SUCH THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO.
 * RECEIVER EXPRESSLY ACKNOWLEDGES THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO
 * OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES CONTAINED IN AUTOCHIPS
 * SOFTWARE. AUTOCHIPS SHALL ALSO NOT BE RESPONSIBLE FOR ANY AUTOCHIPS SOFTWARE
 * RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
 * STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND AUTOCHIPS'S
 * ENTIRE AND CUMULATIVE LIABILITY WITH RESPECT TO THE AUTOCHIPS SOFTWARE
 * RELEASED HEREUNDER WILL BE, AT AUTOCHIPS'S OPTION, TO REVISE OR REPLACE THE
 * AUTOCHIPS SOFTWARE AT ISSUE, OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE
 * CHARGE PAID BY RECEIVER TO AUTOCHIPS FOR SUCH AUTOCHIPS SOFTWARE AT ISSUE.
 */
/******************************************************************************
 * @version: V3.1.0  AC7840x  Demo
 ******************************************************************************/

 
#include "debugout_ac7840x.h"
#include "gpio_drv.h"
#include "can_drv.h"
#include "clock_config.h"
#include "CAN_Sample.h"
#include "bldc_mcu_config.h"

/* ============================================  Define  ============================================ */
#define CAN_SOURCE_CLOCK             (60UL)         /* ʱ��Դѡ��60M */
#define CAN_MSG_HANDLE_DIRECT        (1UL)          /* �Ƿ�����Ϣ�� 1 �ǣ� 0 �� */
#define CAN_TIME_STAMP_ENABLE        (0UL)          /* ʹ��/ʧ��CANʱ����� 1 ʹ�ܣ� 0 ʧ�� */

/* ===========================================  Typedef  ============================================ */
typedef struct
{
    uint32_t recvCount;                              /* ������Ϣ���� */
    uint32_t sendCount;                              /* ������Ϣ����*/
} can_cur_node_t;

can_tx_data_t tx_data = {0};
/* ==========================================  Variables  =========================================== */
/*  
 *  �����ʺͲ�������㹫ʽ��
 *  tSeg1 = (S_SEG_1 + 2); tSeg2 = (S_SEG_2 + 1).
 *  BandRate = (SRC_CLK / (S_PRESC + 1) / ((S_SEG_1 + 2) + (S_SEG_2 + 1))), SRC_CLK ΪCANģ��ʱ��Դ
 *  SamplePoint = (tSeg1 / (tSeg1 + tSeg2)).
 */
#if (CAN_SOURCE_CLOCK == 60UL) /*ʱ��ԴΪ60M*/
static const can_time_segment_t s_canBitrate[CAN_BITRATE_NUM] =
{
    {0x0D, 0x04, 0x04, 0x02},  /*   1M, 75% */
    {0x12, 0x04, 0x04, 0x02},  /* 800K, 80% */
    {0x1C, 0x09, 0x09, 0x02},  /* 500K, 75% */
    {0x1C, 0x09, 0x09, 0x05},  /* 250K, 75% */
    {0x1C, 0x09, 0x09, 0x0B},  /* 125K, 75% */
    {0x1C, 0x09, 0x09, 0x0E},  /* 100K, 75% */
    {0x1C, 0x09, 0x09, 0x1D},  /*  50K, 75% */
};

#endif

static const can_filter_config_t s_canFilterList[16] =  /* ����������*/
{
    {0x00000001, 0x00000000, CAN_MSG_ID_BOTH},         /* ֻ����ID 0x0000_0001��0x001������ */
    {0x00000002, 0x00000000, CAN_MSG_ID_STD},          /* ֻ����ID 0x002�ı�׼֡���� */
    {0x00000013, 0x00000000, CAN_MSG_ID_EXT},          /* ֻ����ID 0x0000_0013����չ֡���� */
    {0x00000124, 0x00000000, CAN_MSG_ID_BOTH},         /* ֻ����ID 0x0000_0124��0x124������ */
    {0x00000050, 0x1FFFFF0F, CAN_MSG_ID_BOTH},         /* �ɽ���ID 0xXXXX_XX5X �� 0xX5X�����ݣ�XΪ����ֵ */
    {0x00000060, 0x1FFFFF0F, CAN_MSG_ID_BOTH},         /* �ɽ���ID 0xXXXX_XX6X �� 0xX6X�����ݣ�XΪ����ֵ */
    {0x00000007, 0x1FFFFFF0, CAN_MSG_ID_BOTH},         /* �ɽ���ID 0xXXXX_XXX7 �� 0xXX7�����ݣ�XΪ����ֵ */
    {0x00000008, 0x1FFFFFF0, CAN_MSG_ID_BOTH},         /* �ɽ���ID 0xXXXX_XXX8 �� 0xXX8�����ݣ�XΪ����ֵ */

    {0x00000009, 0x1FFFFFF0, CAN_MSG_ID_STD},          /* �ɽ���ID 0xXX9�ı�׼֡���ݣ�XΪ����ֵ */
    {0x0000000a, 0x1FFFFFF0, CAN_MSG_ID_EXT},          /* �ɽ���ID 0xXXXX_XXXa����չ֡���ݣ�XΪ����ֵ */
    {0x00000700, 0x1FFFF0FF, CAN_MSG_ID_BOTH},         /* �ɽ���ID 0xXXXX_X7XX �� 0x7XX�����ݣ�XΪ����ֵ */
    {0x0000c000, 0x1FFF0FFF, CAN_MSG_ID_EXT},          /* �ɽ���ID 0xXXXX_CXXX ����չ֡���ݣ�XΪ����ֵ */
    {0x000d0000, 0x1FF0FFFF, CAN_MSG_ID_EXT},          /* �ɽ���ID 0xXXXX_DXXX ����չ֡���ݣ�XΪ����ֵ */
    {0x00e00000, 0x1F0FFFFF, CAN_MSG_ID_EXT},          /* �ɽ���ID 0xXXEX_XXXX ����չ֡���ݣ�XΪ����ֵ */
    {0x0f000000, 0x10FFFFFF, CAN_MSG_ID_EXT},          /* �ɽ���ID 0xXXXX_XXXX ����չ֡���ݣ�XΪ����ֵ */
    {0x10000000, 0x0FFFFFFF, CAN_MSG_ID_EXT},          /* �ɽ���ID 0xXXXX_XXXX ����չ֡���ݣ�XΪ����ֵ */
};

static can_cur_node_t s_canCurNode[CAN_INSTANCE_MAX] = {0}; /* ������Ϣ*/


/*!
 * @brief GPIO ��ʼ��
 *
 * @param[in] instance: CAN ģ��ͨ��
 * @return none
 */
void CAN_InitGPIO(uint8_t instance)
{
    if (0U == instance)
    {
        GPIO_DRV_SetMuxModeSel(PORTE, 4U, PORT_MUX_ALT5);           /* CAN0_RX */
        GPIO_DRV_SetMuxModeSel(PORTE, 5U, PORT_MUX_ALT5);           /* CAN0_TX */
        GPIO_DRV_SetMuxModeSel(PORTE, 10U, PORT_MUX_ALT5);          /* �����շ���standby����*/
    }
}

/*!
 * @brief CAN_GetNormalBitrate ��ȡ������
 *
 * @param[in] index: ����������
 * @return ����������
 */
static can_time_segment_t CAN_GetNormalBitrate(can_bitrate_t index)
{
    can_time_segment_t bitrate = {0};

    if (index < CAN_BITRATE_NUM)
    {
        bitrate = s_canBitrate[index];
    }

    return bitrate;
}

/*!
 * @brief CAN_HandleMsg �������ݴ���
 *
 * @param[in] instance: CAN ģ��ͨ��
 * @param[in] msgInfo: ��������
 * @return none
 */
static void CAN_HandleMsg(uint8_t instance, const can_msg_info_t *msgInfo)
{
    uint8_t i = 0;

    s_canCurNode[instance].recvCount++;             /* �ڵ���Ϣ���� */
#if CAN_MSG_HANDLE_DIRECT                           /* ��������*/
    if (msgInfo->IDE)
    {
        printf("CAN[%d] RecvCount:%06d ID:%08x DLC:%d", instance, s_canCurNode[instance].recvCount, msgInfo->ID, msgInfo->DLC);
    }
    else
    {
        printf("CAN[%d] RecvCount:%06d  ID:%03x DLC:%d", instance, s_canCurNode[instance].recvCount, msgInfo->ID, msgInfo->DLC);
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

/*!
 * @brief CAN_EventCallback �жϻص������� ��ͨ��CAN_IRQHandler�˽�������庬��
 *
 * @param[in] instance: CAN ģ��ͨ��
 * @param[in] event: �ж��¼�
 * @param[in] koer: ��������
 * @return 0: none
 */
void CAN_EventCallback(uint8_t instance, uint32_t event, uint32_t koer)
{
    can_msg_info_t recvMsg = {0};
    uint8_t recvData[8] = {0};

    if (event & (uint32_t)CAN_EVENT_BUS_ERROR)         /* ��������󣬴�ӡ������Ϣ�������ڵ��� */
    {
        // printf("CAN[%d]e: EVEN: %x  KOER: %x\r\n", instance, event, koer);
    }

    if (event & (uint32_t)CAN_EVENT_RECEIVE_DONE)      /* ��������*/
    {
        while (CAN_DRV_GetRbufStatus(instance))
        {
            recvMsg.DATA = recvData;                   /* Ϊ�������������е����������ռ䣬 ���δ�������������������������ռ䣬ֱ�����ᴥ��Haltfault */
            if (!CAN_DRV_Receive(instance, &recvMsg))
            {
                CAN_HandleMsg(instance, &recvMsg);
            }
        }
    }
}

/*!
 * @brief CAN_SendTest �������ݲ���
 *
 * @param[in] instance: CAN ģ��ͨ��
 * @param[in] type: CAN ���ͻ�����ѡ��
 *              - CAN_TRANSMIT_PRIMARY
 *              - CAN_TRANSMIT_SECONDARY
 * @return 0: ���ͳɹ�   1�� ����ʧ��
*/
int32_t CAN_SendTest(uint8_t instance, can_transmit_buff_t type)
{
    int32_t ret = 1;
    static can_msg_info_t s_sendMsg = {0};
    static uint8_t sendData[8] = {0};

    if (!CAN_DRV_IsTransmitBusy(instance, type))
    {
        s_sendMsg.ID = 0x18FFAF7F;                        /* CAN ID*/
        s_sendMsg.IDE = 1;                           /* ��׼֡*/
        s_sendMsg.RTR = 0;                           /* ��Զ��֡*/
        s_sendMsg.DLC = 8;                           /* ���ݳ���*/
        s_sendMsg.DATA = sendData;                   /* ����ռ�*/

			   *((uint64_t*)sendData) = (
            ((uint64_t)tx_data.temperature & 0x0FFF) << 0  |  // bit0~11
            ((uint64_t)tx_data.pressure & 0x01FF) << 12   |  // bit12~20
            ((uint64_t)tx_data.current & 0x01FF) << 21    |  // bit21~29
            ((uint64_t)tx_data.voltage & 0x01FF) << 30    |  // bit30~38
            ((uint64_t)tx_data.working_time & 0xFFFFFF) << 39 |  // bit39~62
            ((uint64_t)tx_data.pump_status & 0x01) << 63     // bit63
        );
				
        if (STATUS_SUCCESS == CAN_DRV_Send(instance, &s_sendMsg, type))
        {
            s_canCurNode[instance].sendCount++;      /* �ڵ���Ϣ���� */
            ret = 0;
        }
    }

    return ret;
}

/*!
 * @brief  CAN_Test, ���ڲ��Է��ͽ�������
 *
 * @param[in] none
 * @return none
 */
void CAN_Init(void)
{
    uint8_t instance = 0U;
    can_user_config_t canCfg = {0};
    can_bitrate_t bitrateIndex = CAN_BITRATE_500K;                 /* ���ٲ��������� */

    canCfg.filterNum = 0U;                                         /* ���������� */
    canCfg.canMode = CAN_NORMAL_MODE;                              /* ����ģʽ */
    canCfg.interruptEn = true;                                     /* ʹ���ж�*/
    canCfg.tsMode = CAN_TSMODE_FIFO;                               /* ѡ��FIFOģʽ*/
    canCfg.tsAmount = CAN_TRANSMIT_SEC_ALL;                        /* TSALL*/
    canCfg.tpss = false;                                           /* ʧ��PTB���η��� */
    canCfg.tsss = false;                                           /* ʧ��STB���η��� */
    canCfg.rom = CAN_ROM_OVER_WRITE;                               /* ����������������ݻḲ�Ǿ�����*/
    canCfg.errorWarningLimit = 0x0BU;                              /* ���󾯸����ƣ��� TECNT|RECTN ����������ƣ��ᴥ��EIF�����ж� */
#if CAN_TIME_STAMP_ENABLE
    canCfg.timeStampEn = true;                                     /* ʱ���ʹ�� */
    canCfg.timeStampClkSrc = CAN_TIME_STAMP_CLK_SRC_EXT;           /* ʱ���ʱ��Դѡ�� */
    canCfg.timeStampClkDiv = CAN_TIME_STAMP_CLK_DIV_8;             /* ʱ���ʱ��Դ��Ƶ */
    canCfg.timeStampPos = CAN_TIME_STAMP_SOF;                      /* ʱ��������λ��ѡ�� */
#endif
    canCfg.dmaRecvEn = false;                                      /* ��ʹ��DMA */
    canCfg.memEccEn = false;                                       /* ʧ��ECC */
    canCfg.wakeupIntEn = false;                                    /* ʧ�ܻ��ѹ��� */
    canCfg.busOffRecDisable = false;                               /* ʧ���Զ����߹رջָ��� busoff������ ����ѭISO 11898-�淶 */
    canCfg.interruptMask = CAN_IRQ_ALL_ENABLE_MSK;                 /* ʹ�������ж�*/
    canCfg.bitrate = CAN_GetNormalBitrate(bitrateIndex);           /* ���ٲ���������*/
    canCfg.filterList = (can_filter_config_t *)s_canFilterList;    /* ����������*/
    canCfg.callback = (can_callback_t)CAN_EventCallback;

    CAN_InitGPIO(instance);                                        /* CANģ��IO�ڳ�ʼ�� */ 
    (void)CAN_DRV_Init(instance, &canCfg);                         /* CANģ���ʼ�� */

}

