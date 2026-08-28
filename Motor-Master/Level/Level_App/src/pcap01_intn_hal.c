/*
 * pcap01_intn_hal.c
 *
 *  Project: ZFKJ_BoosterLevelController
 *    Brief: PCAP01 INTN 引脚中断 HAL 层实现（PE9）
 *    Note : 1. 适配芯片：AC78406HGLA
 *           2. INTN 为 PCAP01 的数据就绪输出，纯下降沿触发（低有效）
 *           3. 中断链：PORTE_IRQHandler -> GPIO_DRV_IRQHandler(4U) -> 本回调
 */

#include "pcap01_intn_hal.h"
#include "pcap01_parameters_define.h"
#include "gpio_drv.h"
#include "bldc_mcu_config.h"   /* GPIO_INPUT */

#define PCAP01_INTN_GPIO_INSTANCE   4U   /* PORTE 在 GPIO 驱动里的实例号 */

static volatile uint32_t s_pcap01IntnEvent = 0U;

/* PORTE 中断回调：status 的 bit9 即 PE9 触发 */
static void PCAP01_INTN_Callback(uint32_t instance, uint32_t status, void *userData)
{
    (void)instance;
    (void)userData;

    if ((status & (1UL << PCAP01_PIN_INTN_PIN)) != 0U)
    {
        s_pcap01IntnEvent = 1U;
    }
}

void PCAP01_INTN_HAL_Init(void)
{
    /* PE9：GPIO 输入 + 下降沿中断（INTN 数据就绪低有效） */
    GPIO_DRV_SetMuxModeSel(PCAP01_PIN_INTN_PORT, PCAP01_PIN_INTN_PIN, PORT_MUX_AS_GPIO);
    GPIO_DRV_SetPinDirection(GPIOE, PCAP01_PIN_INTN_PIN, GPIO_INPUT);
    GPIO_DRV_SetPinIntSel(PCAP01_PIN_INTN_PORT, PCAP01_PIN_INTN_PIN, PORT_INT_FALLING_EDGE);
    GPIO_DRV_ClearPinIntFlagCmd(PCAP01_PIN_INTN_PORT, PCAP01_PIN_INTN_PIN);

    GPIO_DRV_InstallCallback(PCAP01_INTN_GPIO_INSTANCE, PCAP01_INTN_Callback, 0U);

    NVIC_EnableIRQ(PORTE_IRQn);

    s_pcap01IntnEvent = 0U;
}

void PCAP01_INTN_HAL_ClearEvent(void)
{
    s_pcap01IntnEvent = 0U;
}

bool PCAP01_INTN_HAL_TakeEvent(void)
{
    if (s_pcap01IntnEvent != 0U)
    {
        s_pcap01IntnEvent = 0U;
        return true;
    }

    return false;
}
