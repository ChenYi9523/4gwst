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

    /* 初始化长按检测字段 */
    btn->PressedStartTime = 0;
    btn->LongPressDetected = 0;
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
/**
 * @brief 检测按钮长按（持续按下）
 * @param btn 按钮结构体指针
 * @param hold_time_ticks 需要持续按下的时长（单位：10ms tick）
 *        例如：300 表示 3 秒（300 * 10ms）
 * @return 1: 当前按钮已被按住超过指定时间（单次），0: 未达到
 *
 * @note 使用 PressedStartTime 来跟踪按键的按下时刻，不依赖 TimerCounter
 */
uint8_t BTN_IsHolding(BTN_STRUCT *btn, uint32_t hold_time_ticks)
{
    uint32_t hold_duration;

    if (btn == NULL || btn->p_SYS_TimeCounter == NULL)
    {
        return 0;
    }

    /* 按键必须处于被按下状态（Status == 0） */
    if (btn->Status != 0U)  /* 0 = 按下，1 = 松开（上拉输入） */
    {
        /* 按键被释放，重置长按检测标志 */
        btn->LongPressDetected = 0;
        btn->PressedStartTime = 0;
        return 0;
    }

    /* 按键处于按下状态，检查是否刚按下 */
    if (btn->Status_Last != 0U)
    {
        /* 按键从松开变为按下，记录按下时刻 */
        btn->PressedStartTime = *btn->p_SYS_TimeCounter;
        btn->LongPressDetected = 0;  /* 重置长按检测标志 */
        return 0;
    }

    /* 按键持续被按着（Status == 0 && Status_Last == 0） */
    if (btn->PressedStartTime == 0U)
    {
        /* 异常情况，没有记录按下时刻 */
        return 0;
    }

    /* 计算从按下到现在的时长 */
    hold_duration = *btn->p_SYS_TimeCounter - btn->PressedStartTime;

    /* 检查是否达到长按时长，且还没有被检测过（防止重复触发） */
    if ((hold_duration >= hold_time_ticks) && (btn->LongPressDetected == 0U))
    {
        /* 标记长按已被检测，防止后续重复触发 */
        btn->LongPressDetected = 1;
        return 1;  /* 返回 1，表示检测到长按 */
    }

    return 0;
}


void BTN_UP_EXTI_Init_ForWakeup(void)
{
    FL_GPIO_InitTypeDef gpio_init = {0};
    FL_EXTI_InitTypeDef exti_init = {0};
    FL_EXTI_CommonInitTypeDef exti_common = {0};
    FL_NVIC_ConfigTypeDef nvic_config = {0};

    /* GPIO 配置：PA10 输入 + 上拉 */
    gpio_init.pin        = FL_GPIO_PIN_10;
    gpio_init.mode       = FL_GPIO_MODE_INPUT;
    gpio_init.pull       = FL_ENABLE;
    gpio_init.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    gpio_init.remapPin   = FL_DISABLE;
    FL_GPIO_Init(GPIOA, &gpio_init);

    /* EXTI 公共配置 */
    exti_common.clockSource = FL_CMU_EXTI_CLK_SOURCE_HCLK;
    FL_EXTI_CommonInit(&exti_common);

    /* EXTI 配置：PA10 → Line 10，下降沿 */
    exti_init.input       = FL_GPIO_EXTI_INPUT_GROUP0;
    exti_init.triggerEdge = FL_GPIO_EXTI_TRIGGER_EDGE_FALLING;
    exti_init.filter      = FL_ENABLE;

    FL_EXTI_Init(FL_GPIO_EXTI_LINE_10, &exti_init);

    /* 重要：清除可能残留的中断标志 */
    FL_GPIO_ClearFlag_EXTI(GPIO, FL_GPIO_EXTI_LINE_10);

    /* NVIC 配置 */
    nvic_config.preemptPriority = 0x02;
    FL_NVIC_Init(&nvic_config, GPIO_IRQn);

    my_printf("[BTN] PA10 EXTI10 wakeup re-initialized (Falling Edge)\r\n");
}

