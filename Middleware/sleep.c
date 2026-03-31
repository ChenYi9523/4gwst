#include "sleep.h"
#include "bsp.h"
#include "main.h"

/**
 * @brief 核心 DeepSleep 函数（加强版，针对 PA10 唤醒优化）
 */
void DeepSleep(void)
{
    my_printf("[SYSTEM] Entering DeepSleep... PA10 to wakeup\r\n");

    /* 关闭外设电源 */
    NET4G_PWR_OFF();
    BT_PWR_OFF();
    SENSOR_PWR_OFF();
    LCD_BL_OFF();

    /* 电源域优化 */
    FL_RMU_PDR_Enable(RMU);
    FL_RMU_BOR_Disable(RMU);
    FL_VREF_Disable(VREF);
    FL_CDIF_DisableCPUToVAO(CDIF);

    /* 必须使能 EXTI 在 DeepSleep 下的采样 */
    FL_CMU_EnableEXTIOnSleep();

    /* 重要：在进入睡眠前最后一次清除标志 + 重新初始化 EXTI */
    FL_GPIO_ClearFlag_EXTI(GPIO, FL_GPIO_EXTI_LINE_10);
    BTN_UP_EXTI_Init_ForWakeup();

    /* 设置 DeepSleep */
    FL_PMU_SetLowPowerMode(PMU, FL_PMU_POWER_MODE_SLEEP_OR_DEEPSLEEP);

    /* 执行休眠 */
    __WFI();

    /* 唤醒后恢复 */
    FL_VREF_Enable(VREF);
    my_printf("[SYSTEM] Wakeup from DeepSleep by PA10\r\n");
}
