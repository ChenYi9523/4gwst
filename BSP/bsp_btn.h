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
} BTN_STRUCT;

void BTN_Init(void);
void btn_get_scan(void);

uint8_t BTN_IsPressed(BTN_STRUCT *btn);
uint8_t BTN_IsReleased(BTN_STRUCT *btn);

extern BTN_STRUCT btn_up;
extern BTN_STRUCT btn_down;
extern BTN_STRUCT btn_left;
extern BTN_STRUCT btn_right;

#endif
