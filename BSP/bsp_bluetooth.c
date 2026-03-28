#include "bsp_bluetooth.h"

BT_Rx_Idle_t bt_rx_idle = {0, 3, 0, 0};

/* 蓝牙 UART DMA 接收数据结构 */
DMA_STRUCT dma_bt_rx_data;

uint8_t CHANNEL_6_TransferComplete = 0; // UART5 TX通道完成标志
uint8_t CHANNEL_4_TransferComplete = 0; // UART5 RX通道完成标志

void (*bt_receiveIRQCALLBACK)(void) = 0;

/* 仅在本文件内部使用 */
static uint32_t last_bt_dma_pos = 0;
static uint32_t bt_last_observed_pos = 0;

static uint32_t bt_dma_buffer_start(void)
{
    return (uint32_t)dma_bt_rx_data.buffer;
}

static uint32_t bt_dma_buffer_end(void)
{
    return (uint32_t)dma_bt_rx_data.buffer + DMA_Rx_BUFFER_SIZE;
}

static uint32_t bt_dma_distance(uint32_t from, uint32_t to)
{
    uint32_t start = bt_dma_buffer_start();
    uint32_t end   = bt_dma_buffer_end();

    if (from < start || from > end || to < start || to > end)
    {
        return 0;
    }

    if (to >= from)
    {
        return (to - from);
    }

    return (end - from) + (to - start);
}

void bt_receive_handler(void)
{
    uint32_t copy_len;
    uint32_t offset;
    uint32_t first_len;
    uint32_t second_len;
    uint32_t target_remaining;
    uint32_t buffer_start;
    uint32_t buffer_end;

    copy_len = dma_bt_rx_data.counter;
    if (copy_len == 0U)
    {
        return;
    }

    buffer_start = bt_dma_buffer_start();
    buffer_end   = bt_dma_buffer_end();

    if (last_bt_dma_pos < buffer_start || last_bt_dma_pos > buffer_end ||
        dma_bt_rx_data.end_addr < buffer_start || dma_bt_rx_data.end_addr > buffer_end)
    {
        my_printf("[BT RX ERROR] invalid dma range: last=0x%08X curr=0x%08X\r\n",
                  last_bt_dma_pos, dma_bt_rx_data.end_addr);
        last_bt_dma_pos = buffer_start;
        dma_bt_rx_data.counter = 0;
        return;
    }

    offset = last_bt_dma_pos - buffer_start;

    /* 这里仍沿用你现有工程里的接收大缓冲区宏和队列结构 */
    target_remaining = NET4G_UART_RX_BUFF_SIZE - bt_rx.counter;
    if (copy_len > target_remaining)
    {
        my_printf("[BT RX WARN] target overflow, need=%lu remain=%lu, reset queue\r\n",
                  (unsigned long)copy_len,
                  (unsigned long)target_remaining);

        bt_rx.counter = 0;
        bt_rx.ptr_in = &bt_rx.ptr_se_arr[0];
        bt_rx.ptr_out = &bt_rx.ptr_se_arr[0];
        bt_rx.ptr_in->start = &bt_rx_buff[0];
        target_remaining = NET4G_UART_RX_BUFF_SIZE;
    }

    if (copy_len > target_remaining)
    {
        /* 仍放不下则直接丢弃本帧，防止越界 */
        my_printf("[BT RX ERROR] frame too large for target queue: %lu\r\n",
                  (unsigned long)copy_len);
        dma_bt_rx_data.counter = 0;
        last_bt_dma_pos = dma_bt_rx_data.end_addr;
        return;
    }

    if (dma_bt_rx_data.end_addr >= last_bt_dma_pos)
    {
        memcpy(&bt_rx_buff[bt_rx.counter],
               &dma_bt_rx_data.buffer[offset],
               copy_len);
    }
    else
    {
        first_len = DMA_Rx_BUFFER_SIZE - offset;
        if (first_len > copy_len)
        {
            first_len = copy_len;
        }
        second_len = copy_len - first_len;

        memcpy(&bt_rx_buff[bt_rx.counter],
               &dma_bt_rx_data.buffer[offset],
               first_len);

        if (second_len > 0U)
        {
            memcpy(&bt_rx_buff[bt_rx.counter + first_len],
                   &dma_bt_rx_data.buffer[0],
                   second_len);
        }
    }

    bt_rx.counter += copy_len;
    bt_rx.ptr_in->end = &bt_rx_buff[bt_rx.counter - 1];
    bt_rx.ptr_in++;

    if (bt_rx.ptr_in == bt_rx.ptr_end)
    {
        bt_rx.ptr_in = &bt_rx.ptr_se_arr[0];
    }

    if (NET4G_UART_RX_BUFF_SIZE - bt_rx.counter >= NET4G_UART_RXMAXSIZE)
    {
        bt_rx.ptr_in->start = &bt_rx_buff[bt_rx.counter];
    }
    else
    {
        bt_rx.ptr_in->start = &bt_rx_buff[0];
        bt_rx.counter = 0;
    }

    dma_bt_rx_data.counter = 0;
    last_bt_dma_pos = dma_bt_rx_data.end_addr;
}

void bt_check_rx_idle(void)
{
    uint32_t curr_dma_pos;
    uint32_t buffer_start;
    uint32_t buffer_end;
    uint32_t delta_since_last_observe;
    static uint32_t pending_frame_len = 0;

    curr_dma_pos  = FL_DMA_ReadMemoryAddress(DMA, FL_DMA_CHANNEL_4);
    buffer_start  = bt_dma_buffer_start();
    buffer_end    = bt_dma_buffer_end();

    if (curr_dma_pos < buffer_start || curr_dma_pos > buffer_end)
    {
        my_printf("[BT RX ERROR] DMA pos invalid: 0x%08X (valid: 0x%08X ~ 0x%08X)\r\n",
                  curr_dma_pos, buffer_start, buffer_end);
        return;
    }

    if (last_bt_dma_pos == 0U)
    {
        last_bt_dma_pos = curr_dma_pos;
        bt_last_observed_pos = curr_dma_pos;
        return;
    }

    if (bt_last_observed_pos == 0U)
    {
        bt_last_observed_pos = curr_dma_pos;
    }

    delta_since_last_observe = bt_dma_distance(bt_last_observed_pos, curr_dma_pos);

    /* 有新增字节，刷新 idle 计时 */
    if (delta_since_last_observe > 0U)
    {
        pending_frame_len = bt_dma_distance(last_bt_dma_pos, curr_dma_pos);
        bt_last_observed_pos = curr_dma_pos;
        bt_rx_idle.last_rx_tick = sys.time.run_timer;
        bt_rx_idle.frame_detected = 0;
        return;
    }

    /* 没有新增字节，但之前已经开始收一帧，且到达 idle 超时 */
    if ((pending_frame_len > 0U) &&
        (bt_rx_idle.last_rx_tick != 0U) &&
        ((sys.time.run_timer - bt_rx_idle.last_rx_tick) >= bt_rx_idle.idle_timeout_ticks))
    {
        bt_rx_idle.frame_detected = 1;
        bt_rx_idle.last_rx_tick = 0;

        if (pending_frame_len <= DMA_Rx_BUFFER_SIZE)
        {
            dma_bt_rx_data.end_addr = curr_dma_pos;
            dma_bt_rx_data.counter  = (uint16_t)pending_frame_len;

            if (bt_receiveIRQCALLBACK != (void *)0)
            {
                bt_receiveIRQCALLBACK();
            }
        }
        else
        {
            my_printf("[BT RX WARN] frame overflow: %lu > %u\r\n",
                      (unsigned long)pending_frame_len,
                      DMA_Rx_BUFFER_SIZE);
            last_bt_dma_pos = curr_dma_pos;
        }

        pending_frame_len = 0;
        bt_last_observed_pos = curr_dma_pos;
    }
}

/* 配置DMA接收（通道4） */
void uart5_dma_rx_config(uint8_t *buffer, uint32_t length)
{
    FL_DMA_ConfigTypeDef DMA_ConfigStruct = {0};

    DMA_ConfigStruct.memoryAddress = (uint32_t)buffer;
    DMA_ConfigStruct.transmissionCount = length - 1;
    FL_DMA_StartTransmission(DMA, &DMA_ConfigStruct, FL_DMA_CHANNEL_4);
}

/* 开启UART5 DMA接收 */
void dma_uart5_rx(void)
{
    uart5_dma_rx_config(dma_bt_rx_data.buffer, DMA_Rx_BUFFER_SIZE);
    FL_UART_EnableRX(BT_UART);
}

/* 配置DMA发送（通道6） */
void uart5_dma_tx_config(uint8_t *buffer, uint32_t length)
{
    FL_DMA_ConfigTypeDef DMA_ConfigStruct = {0};

    DMA_ConfigStruct.memoryAddress = (uint32_t)buffer;
    DMA_ConfigStruct.transmissionCount = length - 1;
    FL_DMA_StartTransmission(DMA, &DMA_ConfigStruct, FL_DMA_CHANNEL_6);
}

/**
 * @brief 初始化蓝牙供电控制引脚
 */
void bsp_bt_cv_init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.pin = BT_CV_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(BT_CV_PORT, &GPIO_InitStruct);

    FL_GPIO_SetOutputPin(BT_CV_PORT, BT_CV_PIN);
}

/**
 * @brief 初始化蓝牙 UART 引脚
 */
void bsp_bt_uart_init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    FL_UART_InitTypeDef UART5_InitStruct = {0};

    GPIO_InitStruct.pin = BT_UART_TX_PIN | BT_UART_RX_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_DIGITAL;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(BT_UART_PORT, &GPIO_InitStruct);

    UART5_InitStruct.clockSrc = NULL;
    UART5_InitStruct.baudRate = BT_UART_BAUDRATE;
    UART5_InitStruct.transferDirection = FL_UART_DIRECTION_TX_RX;
    UART5_InitStruct.dataWidth = FL_UART_DATA_WIDTH_8B;
    UART5_InitStruct.stopBits = FL_UART_STOP_BIT_WIDTH_1B;
    UART5_InitStruct.parity = FL_UART_PARITY_NONE;

    FL_UART_Init(BT_UART, &UART5_InitStruct);
    FL_UART_EnableTX(BT_UART);
}

/**
 * @brief DMA_Channel4 Initialization function (RX)
 */
void MF_DMA_Channel4_Init(void)
{
    FL_DMA_InitTypeDef DMA_InitStruct = {0};

    DMA_InitStruct.circMode = FL_ENABLE;
    DMA_InitStruct.dataSize = FL_DMA_BANDWIDTH_8B;
    DMA_InitStruct.direction = FL_DMA_DIR_PERIPHERAL_TO_RAM;
    DMA_InitStruct.periphAddress = FL_DMA_PERIPHERAL_FUNCTION6;
    DMA_InitStruct.priority = FL_DMA_PRIORITY_HIGH;
    DMA_InitStruct.memoryAddressIncMode = FL_DMA_MEMORY_INC_MODE_INCREASE;
    DMA_InitStruct.flashAddressIncMode = FL_DMA_CH7_FLASH_INC_MODE_INCREASE;

    FL_DMA_Init(DMA, &DMA_InitStruct, FL_DMA_CHANNEL_4);
}

/**
 * @brief DMA_Channel6 Initialization function (TX)
 */
void MF_DMA_Channel6_Init(void)
{
    FL_DMA_InitTypeDef DMA_InitStruct = {0};

    DMA_InitStruct.circMode = FL_DISABLE;
    DMA_InitStruct.dataSize = FL_DMA_BANDWIDTH_8B;
    DMA_InitStruct.direction = FL_DMA_DIR_RAM_TO_PERIPHERAL;
    DMA_InitStruct.periphAddress = FL_DMA_PERIPHERAL_FUNCTION5;
    DMA_InitStruct.priority = FL_DMA_PRIORITY_HIGH;
    DMA_InitStruct.memoryAddressIncMode = FL_DMA_MEMORY_INC_MODE_INCREASE;
    DMA_InitStruct.flashAddressIncMode = FL_DMA_CH7_FLASH_INC_MODE_INCREASE;

    FL_DMA_Init(DMA, &DMA_InitStruct, FL_DMA_CHANNEL_6);
    FL_DMA_ClearFlag_TransferComplete(DMA, FL_DMA_CHANNEL_6);
    FL_DMA_EnableIT_TransferComplete(DMA, FL_DMA_CHANNEL_6);
}

/**
 * @brief NVIC Initialization function
 */
void bsp_bt_nvic_init(void)
{
    FL_NVIC_ConfigTypeDef InterruptConfigStruct = {0};

    InterruptConfigStruct.preemptPriority = 0x02;
    FL_NVIC_Init(&InterruptConfigStruct, UART5_IRQn);

    FL_UART_ClearFlag_RXBuffTimeout(BT_UART);
    FL_UART_EnableIT_RXTimeout(BT_UART);
    FL_UART_WriteRXTimeout(BT_UART, 30);
    FL_UART_EnableRXTimeout(BT_UART);
}

/**
 * @brief UART5 中断服务函数
 */
void UART5_IRQHandler(void)
{
    if ((0x01UL == FL_UART_IsEnabledIT_RXTimeout(BT_UART)) &&
        (0x01UL == FL_UART_IsActiveFlag_RXBuffTimeout(BT_UART)))
    {
        FL_UART_ClearFlag_RXBuffTimeout(BT_UART);
        FL_DMA_DisableChannel(DMA, FL_DMA_CHANNEL_4);

        if (bt_receiveIRQCALLBACK != (void *)0)
        {
            bt_receiveIRQCALLBACK();
        }

        FL_DMA_WriteMemoryAddress(DMA, (uint32_t)dma_bt_rx_data.buffer, FL_DMA_CHANNEL_4);
        FL_DMA_EnableChannel(DMA, FL_DMA_CHANNEL_4);
    }
}

/**
 * @brief 初始化蓝牙模块
 */
void bsp_bt_init(void)
{
    memset(&dma_bt_rx_data, 0, sizeof(dma_bt_rx_data));

    bsp_bt_cv_init();
    bsp_bt_uart_init();
    MF_DMA_Channel4_Init();
    dma_uart5_rx();
    MF_DMA_Channel6_Init();
    bsp_bt_nvic_init();

    bt_receiveIRQCALLBACK = bt_receive_handler;

    last_bt_dma_pos = FL_DMA_ReadMemoryAddress(DMA, FL_DMA_CHANNEL_4);
    bt_last_observed_pos = last_bt_dma_pos;
    bt_rx_idle.last_rx_tick = 0;
    bt_rx_idle.frame_detected = 0;
}
