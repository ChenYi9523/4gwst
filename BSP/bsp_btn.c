#include "bsp_btn.h"

/* 按钮定义 */
BTN_STRUCT btn_up;
BTN_STRUCT btn_down;
BTN_STRUCT btn_left;
BTN_STRUCT btn_right;

static void BSP_BTN_Init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.pin = BTN_UP | BTN_DOWN | BTN_LEFT;
    GPIO_InitStruct.mode = FL_GPIO_MODE_INPUT;
    GPIO_InitStruct.pull = FL_ENABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(BTN_UP_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.pin = BTN_RIGHT;
    FL_GPIO_Init(BTN_RIGHT_PORT, &GPIO_InitStruct);
}

static void BTN_StructInit(BTN_STRUCT *btn, GPIO_Type *port, uint32_t pin, uint32_t delay_ticks)
{
    uint8_t init_level;

    if (btn == NULL)
    {
        return;
    }

    btn->TimerCounter = 0;
    btn->p_SYS_TimeCounter = &sys.time.run_timer;
    btn->Delay = delay_ticks;
    btn->GPIO_Port = port;
    btn->GPIO_Pin = pin;

    init_level = (uint8_t)FL_GPIO_GetInputPin(port, pin);
    btn->Status = init_level;
    btn->Status_Last = init_level;
}

static void BSP_BTNStatusCheck(BTN_STRUCT *btn)
{
    uint8_t temp;

    if (btn == NULL || btn->p_SYS_TimeCounter == NULL)
    {
        return;
    }

    temp = (uint8_t)FL_GPIO_GetInputPin(btn->GPIO_Port, btn->GPIO_Pin);

    /* 电平未变化：清掉本轮计时 */
    if (temp == btn->Status)
    {
        btn->Status_Last = btn->Status;
        btn->TimerCounter = 0;
        return;
    }

    /* 第一次检测到变化：启动消抖计时 */
    if (btn->TimerCounter == 0U)
    {
        btn->TimerCounter = *btn->p_SYS_TimeCounter;
        return;
    }

    /* 消抖时间未到：继续等待 */
    if ((*btn->p_SYS_TimeCounter - btn->TimerCounter) < btn->Delay)
    {
        return;
    }

    /* 消抖完成，确认状态变化 */
    btn->Status_Last = btn->Status;
    btn->Status = temp;
    btn->TimerCounter = 0;
}

/**
 * @brief 按钮初始化
 */
void BTN_Init(void)
{
    BSP_BTN_Init();

    BTN_StructInit(&btn_up,    BTN_UP_PORT,    BTN_UP,    5);
    BTN_StructInit(&btn_down,  BTN_DOWN_PORT,  BTN_DOWN,  5);
    BTN_StructInit(&btn_left,  BTN_LEFT_PORT,  BTN_LEFT,  5);
    BTN_StructInit(&btn_right, BTN_RIGHT_PORT, BTN_RIGHT, 5);
}

/**
 * @brief 按钮状态扫描
 */
void btn_get_scan(void)
{
    BSP_BTNStatusCheck(&btn_up);
    BSP_BTNStatusCheck(&btn_down);
    BSP_BTNStatusCheck(&btn_left);
    BSP_BTNStatusCheck(&btn_right);
}

/**
 * @brief 是否产生“按下”边沿
 * @note  默认按键为上拉输入：松开=1，按下=0
 */
uint8_t BTN_IsPressed(BTN_STRUCT *btn)
{
    if (btn == NULL)
    {
        return 0;
    }

    return (btn->Status_Last == 1U && btn->Status == 0U) ? 1U : 0U;
}

/**
 * @brief 是否产生“释放”边沿
 * @note  默认按键为上拉输入：松开=1，按下=0
 */
uint8_t BTN_IsReleased(BTN_STRUCT *btn)
{
    if (btn == NULL)
    {
        return 0;
    }

    return (btn->Status_Last == 0U && btn->Status == 1U) ? 1U : 0U;
}
