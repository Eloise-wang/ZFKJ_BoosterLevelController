/*
 * app_level.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: PCAP01 液位采集应用层实现（INTN 中断优先 + DRDY 兜底 + 中值滤波 + 电容转液位）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. INTN 中断优先，DRDY 状态位轮询兜底
 */

#include "app_level.h"
#include "pcap01_hal.h"
#include "pcap01_intn_hal.h"
#include "algo_filter.h"
#include "algo_cap_to_level.h"
#include "algo_level_table.h"
#include "pcap01_parameters_define.h"
#include "bldc_mcu_config.h"   /* mdelay */

/*******************************************************************************
 * Local Defines
 ******************************************************************************/

#define LEVEL_DRDY_BIT          0x00100000UL  /* 状态寄存器 Bit20 */
#define LEVEL_WAIT_TIMEOUT_MS   200U          /* DRDY 等待超时 */
#define LEVEL_SAMPLE_NUM        5U            /* 采样次数 */
#define LEVEL_FAULT_THRESHOLD   5U            /* 连续失败判定为芯片故障 */

/*******************************************************************************
 * Local Variables
 ******************************************************************************/

static LevelState_t s_state = LEVEL_STATE_NOT_INIT;
static uint32_t s_errorCount = 0U;
static const LngCylinderProfile_t *s_pProfile = 0U;

LEVEL_DATA g_levelData = {0U, 0U, 0U};

/*******************************************************************************
 * API
 ******************************************************************************/

void APP_Level_Init(void)
{
    PCAP01_Init();
    PCAP01_INTN_HAL_Init();

    /* 上电默认匹配气瓶型号（1000L / 850mm） */
    s_pProfile = AutoMatch_Cylinder_Profile(LEVEL_DEFAULT_CYL_VOL_L, LEVEL_DEFAULT_SENSOR_MM);

    ALGO_CapToLevel_SetBaseline(0U);
    s_errorCount = 0U;
    s_state = LEVEL_STATE_IDLE;
}

LevelState_t APP_Level_GetState(void)
{
    return s_state;
}

uint8_t APP_Level_ReadOnce(uint16_t *out_volume_L, uint16_t *out_height_mm)
{
    uint32_t i;
    uint32_t status;
    uint32_t ready = 0U;
    uint32_t ratioRaw;
    uint32_t cap_pF_x1000;
    uint32_t samples[LEVEL_SAMPLE_NUM];
    uint8_t  err;

    if (s_pProfile == 0U)
    {
        if (out_volume_L  != 0U) { *out_volume_L  = 0U; }
        if (out_height_mm != 0U) { *out_height_mm = 0U; }
        s_state = LEVEL_STATE_FAULT;
        return 2U;
    }

    s_state = LEVEL_STATE_READING;

    /* 1. 优先等 INTN 中断（PE9 数据就绪） */
    PCAP01_INTN_HAL_ClearEvent();
    for (i = 0U; i < LEVEL_WAIT_TIMEOUT_MS; i++)
    {
        if (PCAP01_INTN_HAL_TakeEvent())
        {
            ready = 1U;
            break;
        }
        mdelay(1U);
    }

    /* 2. INTN 超时，降级为 DRDY 状态位轮询 */
    if (ready == 0U)
    {
        for (i = 0U; i < LEVEL_WAIT_TIMEOUT_MS; i++)
        {
            status = PCAP01_ReadData(8U);
            if ((status & LEVEL_DRDY_BIT) != 0U)
            {
                ready = 1U;
                break;
            }
            mdelay(1U);
        }

        if (ready == 0U)
        {
            s_errorCount++;
            if (s_errorCount >= LEVEL_FAULT_THRESHOLD)
            {
                s_state = LEVEL_STATE_FAULT;
            }
            else
            {
                s_state = LEVEL_STATE_TIMEOUT;
            }
            return 1U;
        }
    }

    /* 3. 二次确认状态寄存器 DRDY 位 */
    status = PCAP01_ReadData(8U);
    if ((status & LEVEL_DRDY_BIT) == 0U)
    {
        s_errorCount++;
        if (s_errorCount >= LEVEL_FAULT_THRESHOLD)
        {
            s_state = LEVEL_STATE_FAULT;
        }
        else
        {
            s_state = LEVEL_STATE_TIMEOUT;
        }
        return 1U;
    }

    /* 4. 多采样 + 中值滤波 */
    for (i = 0U; i < LEVEL_SAMPLE_NUM; i++)
    {
        samples[i] = PCAP01_ReadData(1U);
    }
    ratioRaw = ALGO_FILTER_Median5(samples);

    /* 5. 原始值 -> 电容 (pF*1000) */
    cap_pF_x1000 = PCAP01_RawToCapacitance_pF(ratioRaw);

    /* 6. 电容 -> 液位（容积 + 高度） */
    err = ALGO_CapToLevel_Convert(s_pProfile, cap_pF_x1000, out_volume_L, out_height_mm);

    s_errorCount = 0U;
    s_state = LEVEL_STATE_VALID;

    return err;
}

void APP_Level_Task100ms(void)
{
    uint16_t volume_L  = 0U;
    uint16_t height_mm = 0U;
    uint8_t  err;

    err = APP_Level_ReadOnce(&volume_L, &height_mm);

    /* err: 0=正常, 1=超限已钳位(仍有效), >=2=失败 */
    if (err < 2U)
    {
        g_levelData.volume_L  = volume_L;
        g_levelData.height_mm = height_mm;
        g_levelData.valid     = 1U;
    }
    else
    {
        g_levelData.valid = 0U;
    }
}
