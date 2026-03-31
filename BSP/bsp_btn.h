#ifndef __BSP_BTN_H__
#define __BSP_BTN_H__

#include "bsp.h"

typedef struct
{
    uint32_t TimerCounter;
    uint32_t *p_SYS_TimeCounter;
    uint32_t Delay;
    GPIO_Type *GPIO_Port;
    uint32_t GPIO_Pin;
    uint8_t Status;
    uint8_t Status_Last;

    /* ===== 新增字段用于长按检测 ===== */
    uint32_t PressedStartTime;      /* 记录按键被按下的时刻 */
    uint8_t LongPressDetected;      /* 长按是否已被检测过（防止重复触发） */
} BTN_STRUCT;

void BTN_Init(void);
void btn_get_scan(void);

uint8_t BTN_IsPressed(BTN_STRUCT *btn);
uint8_t BTN_IsReleased(BTN_STRUCT *btn);
/**
 * @brief 检测按钮是否长按（持续按下）
 * @param btn 按钮结构体指针
 * @param hold_time_ticks 按下时长（10ms tick为单位）
 * @return 1: 长按达到指定时间，0: 未达到
 */
uint8_t BTN_IsHolding(BTN_STRUCT *btn, uint32_t hold_time_ticks);

/**
 * @brief 初始化 btn_up 的 EXTI 唤醒功能（在睡眠中唤醒MCU）
 */
void BTN_UP_EXTI_Init_ForWakeup(void);


extern BTN_STRUCT btn_up;
extern BTN_STRUCT btn_down;
extern BTN_STRUCT btn_left;
extern BTN_STRUCT btn_right;

#endif
