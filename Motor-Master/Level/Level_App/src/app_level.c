/*
 * app_level.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: 液位测量应用层实现（采集电容 + 转液位）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. INTN 中断优先，DRDY 状态位轮询兜底
 */

#include "app_level.h"
#include "pcap01_hal.h"
#include "pcap01_intn_hal.h"
#include "algo_filter.h"
#include "algo_cap_to_level.h"
#include "app_flash_storage.h"
#include "app_tank_param.h"
#include "app_calibration.h"
#include "bldc_mcu_config.h"   /* mdelay */
#include <stdio.h>            /* printf */

/*******************************************************************************
 * Local Defines
 ******************************************************************************/

#define LEVEL_DRDY_BIT          0x00100000UL  /* 状态寄存器 Bit20 */
#define LEVEL_WAIT_TIMEOUT_MS   20U           /* DRDY 等待超时 */
#define LEVEL_SAMPLE_NUM        5U            /* 采样次数 */
#define LEVEL_FAULT_THRESHOLD   5U            /* 连续失败判定为芯片故障 */

/*******************************************************************************
 * Local Variables
 ******************************************************************************/

static LevelState_t s_state = LEVEL_STATE_NOT_INIT;
static uint32_t s_errorCount = 0U;

LEVEL_DATA g_levelData = {0U, 0U, 0U, 0U};

/*******************************************************************************
 * Static Helpers
 ******************************************************************************/

static uint8_t RecordFail(LevelState_t failState)
{
    s_errorCount++;
    if (s_errorCount >= LEVEL_FAULT_THRESHOLD)
    {
        s_state = LEVEL_STATE_FAULT;
    }
    else
    {
        s_state = failState;
    }
    return 1U;
}

/*******************************************************************************
 * API
 ******************************************************************************/

void APP_Level_Init(void)
{
    const LngCylinderProfile_t *pProfile;
    uint32_t baseline;

    PCAP01_Init();
    PCAP01_INTN_HAL_Init();

    APP_FlashStorage_Init();   /* 首次上电写默认值到 flash */
    APP_TankParam_Init();      /* 读 flash → 匹配气瓶 profile */
    APP_Calibration_Init();    /* 读 flash → 设置寄生电容基线 */

    s_errorCount = 0U;
    s_state = LEVEL_STATE_IDLE;

    /* 打印初始化信息（对齐 LNG 的 init 打印） */
    baseline = ALGO_CapToLevel_GetBaseline();
    pProfile = APP_TankParam_GetProfile();
    printf("Level Init: baseline=%u.%03upF, tank=%uL/%umm\r\n",
           baseline / 1000U, baseline % 1000U,
           (pProfile != 0U) ? pProfile->CylinderVol_L : 0U,
           (pProfile != 0U) ? pProfile->SensorLength_mm : 0U);
}

LevelState_t APP_Level_GetState(void)
{
    return s_state;
}

uint8_t APP_Level_ReadCapacitance_pF_x1000(uint32_t *out_pF_x1000)
{
    uint32_t i;
    uint32_t status;
    uint32_t ready = 0U;
    uint32_t ratioRaw;
    uint32_t samples[LEVEL_SAMPLE_NUM];

    s_state = LEVEL_STATE_READING;

    /* 1. 优先等 INTN 中断（PE9 下降沿 = 数据就绪） */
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
            return RecordFail(LEVEL_STATE_TIMEOUT);
        }
    }

    /* 3. 二次确认状态寄存器 DRDY 位 */
    status = PCAP01_ReadData(8U);
    if ((status & LEVEL_DRDY_BIT) == 0U)
    {
        return RecordFail(LEVEL_STATE_TIMEOUT);
    }

    /* 4. 多采样 + 中值滤波 */
    for (i = 0U; i < LEVEL_SAMPLE_NUM; i++)
    {
        samples[i] = PCAP01_ReadData(1U);
    }
    ratioRaw = ALGO_FILTER_Median5(samples);

    /* 5. 原始值 -> 电容 (pF*1000) */
    *out_pF_x1000 = PCAP01_RawToCapacitance_pF(ratioRaw);

    s_errorCount = 0U;
    s_state = LEVEL_STATE_VALID;

    return 0U;
}

uint8_t APP_Level_ReadOnce(uint32_t *out_rawCap_pF_x1000, uint16_t *out_volume_L, uint16_t *out_height_mm)
{
    uint32_t cap;
    uint8_t  err;
    const LngCylinderProfile_t *pProfile = APP_TankParam_GetProfile();

    if (pProfile == 0U)
    {
        if (out_volume_L  != 0U) { *out_volume_L  = 0U; }
        if (out_height_mm != 0U) { *out_height_mm = 0U; }
        s_state = LEVEL_STATE_FAULT;
        return 1U;
    }

    if (APP_Level_ReadCapacitance_pF_x1000(&cap) != 0U)
    {
        return 1U;
    }

    if (out_rawCap_pF_x1000 != 0U)
    {
        *out_rawCap_pF_x1000 = cap;
    }

    /* 电容 -> 液位（容积 + 高度） */
    err = ALGO_CapToLevel_Convert(pProfile, cap, out_volume_L, out_height_mm);
    /* err: 0=正常, 1=超限已钳位(仍有效), 2=无效 */
    return (err == 2U) ? 1U : 0U;
}

void APP_Level_Task500ms(void)
{
    uint32_t rawCap = 0U;
    uint16_t volume_L  = 0U;
    uint16_t height_mm = 0U;

    if (APP_Level_ReadOnce(&rawCap, &volume_L, &height_mm) == 0U)
    {
        g_levelData.rawCap_pF_x1000 = rawCap;
        g_levelData.volume_L  = volume_L;
        g_levelData.height_mm = height_mm;
        g_levelData.valid     = 1U;
    }
    else
    {
        g_levelData.valid = 0U;
    }

    APP_Calibration_Poll();   /* 检测校准请求（串口/BLE/CAN）并执行 */
}

void APP_Level_PrintDebug(void)
{
    uint32_t raw;
    uint32_t eff;
    uint32_t baseline;

    if (g_levelData.valid == 0U)
    {
        printf("Level: fail\r\n");
        return;
    }

    raw      = g_levelData.rawCap_pF_x1000;
    baseline = ALGO_CapToLevel_GetBaseline();
    eff      = (raw > baseline) ? (raw - baseline) : 0U;

    printf("C_raw=%u.%03upF C_eff=%u.%03upF -> V:%uL H:%umm\r\n",
           raw / 1000U, raw % 1000U,
           eff / 1000U, eff % 1000U,
           (unsigned)g_levelData.volume_L,
           (unsigned)g_levelData.height_mm);
}
