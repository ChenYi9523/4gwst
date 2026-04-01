#include "bsp_net4g.h"
#include "ml307.h"

DMA_STRUCT dma_rx_data;

uint8_t DMARxData[256];
uint8_t CHANNEL_1_TransferComplete = 0;
uint8_t CHANNEL_2_TransferComplete = 0;

void (*Net4G_ReceiveIRQCALLBACK)(void) = 0;

static uint16_t net4g_safe_rx_len(void)
{
    uint32_t start_addr;
    uint32_t end_addr;
    uint32_t len;

    start_addr = (uint32_t)dma_rx_data.buffer;
    end_addr   = FL_DMA_ReadMemoryAddress(DMA, FL_DMA_CHANNEL_1);

    dma_rx_data.start_addr = start_addr;
    dma_rx_data.end_addr   = end_addr;

    if (end_addr < start_addr)
    {
        return 0;
    }

    len = end_addr - start_addr;
    if (len > DMA_Rx_BUFFER_SIZE)
    {
        return 0;
    }

    return (uint16_t)len;
}

void Net4G_Receive_Handler(void)
{
    uint16_t rx_len;
    uint32_t remain;

    rx_len = net4g_safe_rx_len();
    dma_rx_data.counter = rx_len;

    if (rx_len == 0U)
    {
        memset(dma_rx_data.buffer, 0, DMA_Rx_BUFFER_SIZE);
        return;
    }

    /* 仅用于调试打印，补一个结尾 0，避免把原始 DMA 缓冲区当无限长字符串 */
    if (rx_len < DMA_Rx_BUFFER_SIZE)
    {
        dma_rx_data.buffer[rx_len] = 0;
    }
    else
    {
        dma_rx_data.buffer[DMA_Rx_BUFFER_SIZE - 1] = 0;
    }

    my_printf("\r\n[4G RX][%u]: %s\r\n", rx_len, (char *)dma_rx_data.buffer);

    ML307_ReceiveData(dma_rx_data.buffer, dma_rx_data.counter);

    remain = NET4G_UART_RX_BUFF_SIZE - net4g_rx.counter;
    if (rx_len > remain)
    {
        my_printf("[4G RX WARN] queue overflow, need=%u remain=%lu, reset queue\r\n",
                  rx_len, (unsigned long)remain);

        net4g_rx.counter = 0;
        net4g_rx.ptr_in = &net4g_rx.ptr_se_arr[0];
        net4g_rx.ptr_out = &net4g_rx.ptr_se_arr[0];
        net4g_rx.ptr_in->start = &net4g_rx_buff[0];
        remain = NET4G_UART_RX_BUFF_SIZE;
    }

    if (rx_len <= remain)
    {
        memcpy(&net4g_rx_buff[net4g_rx.counter],
               dma_rx_data.buffer,
               rx_len);

        net4g_rx.counter += rx_len;
        net4g_rx.ptr_in->end = &net4g_rx_buff[net4g_rx.counter - 1];
        net4g_rx.ptr_in++;

        if (net4g_rx.ptr_in == net4g_rx.ptr_end)
        {
            net4g_rx.ptr_in = &net4g_rx.ptr_se_arr[0];
        }

        if (NET4G_UART_RX_BUFF_SIZE - net4g_rx.counter >= NET4G_UART_RXMAXSIZE)
        {
            net4g_rx.ptr_in->start = &net4g_rx_buff[net4g_rx.counter];
        }
        else
        {
            net4g_rx.ptr_in->start = &net4g_rx_buff[0];
            net4g_rx.counter = 0;
        }
    }
    else
    {
        my_printf("[4G RX ERROR] frame dropped, rx_len=%u remain=%lu\r\n",
                  rx_len, (unsigned long)remain);
    }

    memset(dma_rx_data.buffer, 0, DMA_Rx_BUFFER_SIZE);
}

/* 配置DMA接收（通道1） */
void Uart0DMA_RX_Config(uint8_t *buffer, uint32_t length)
{
    FL_DMA_ConfigTypeDef DMA_ConfigStruct = {0};

    DMA_ConfigStruct.memoryAddress = (uint32_t)buffer;
    DMA_ConfigStruct.transmissionCount = length - 1;
    FL_DMA_StartTransmission(DMA, &DMA_ConfigStruct, FL_DMA_CHANNEL_1);
}

void dma_uart0_rx(void)
{
    Uart0DMA_RX_Config(dma_rx_data.buffer, DMA_Rx_BUFFER_SIZE);
    FL_UART_EnableRX(UART0);
}

/* 配置DMA发送（通道2） */
void Uart0DMA_TX_Config(uint8_t *buffer, uint32_t length)
{
    FL_DMA_ConfigTypeDef DMA_ConfigStruct = {0};

    DMA_ConfigStruct.memoryAddress = (uint32_t)buffer;
    DMA_ConfigStruct.transmissionCount = length - 1;
    FL_DMA_StartTransmission(DMA, &DMA_ConfigStruct, FL_DMA_CHANNEL_2);
}

/* DMA串口发送：增加超时，避免永久卡死 */
void dma_uart0_tx(uint8_t *buffer, uint32_t length)
{
	my_printf("\r\n>>>rxrxr<<<\r\n");
    FL_DMA_ConfigTypeDef DMA_ConfigStruct = {0};
    uint32_t timeout = 0;

    if (buffer == 0 || length == 0U)
    {
        return;
    }

    DMA_CHL2_TransferComplete_Flag = 0;

    DMA_ConfigStruct.memoryAddress = (uint32_t)buffer;
    DMA_ConfigStruct.transmissionCount = length - 1;
    FL_DMA_StartTransmission(DMA, &DMA_ConfigStruct, FL_DMA_CHANNEL_2);

    while (DMA_CHL2_TransferComplete_Flag == 0U)
    {
        timeout++;
        if (timeout > 0x3FFFFFU)
        {
            my_printf("[4G TX ERROR] DMA tx timeout\r\n");
            break;
        }
    }

    FL_DMA_DisableChannel(DMA, FL_DMA_CHANNEL_2);
}

/**
 * @brief 初始化4G的供电控制引脚
 */
void bsp_ncv_init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.pin = NET4G_PWR_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(NET4G_PWR_PORT, &GPIO_InitStruct);
}

/**
 * @brief DMA_Channel1 Initialization function (RX)
 */
void bsp_dma_channel1_init(void)
{
    FL_DMA_InitTypeDef DMA_InitStruct = {0};

    DMA_InitStruct.circMode = FL_DISABLE;
    DMA_InitStruct.dataSize = FL_DMA_BANDWIDTH_8B;
    DMA_InitStruct.direction = FL_DMA_DIR_PERIPHERAL_TO_RAM;
    DMA_InitStruct.periphAddress = FL_DMA_PERIPHERAL_FUNCTION2;
    DMA_InitStruct.priority = FL_DMA_PRIORITY_HIGH;
    DMA_InitStruct.memoryAddressIncMode = FL_DMA_MEMORY_INC_MODE_INCREASE;
    DMA_InitStruct.flashAddressIncMode = FL_DMA_CH7_FLASH_INC_MODE_INCREASE;

    FL_DMA_Init(DMA, &DMA_InitStruct, FL_DMA_CHANNEL_1);
}

/**
 * @brief DMA_Channel2 Initialization function (TX)
 */
void bsp_dma_channel2_init(void)
{
    FL_DMA_InitTypeDef DMA_InitStruct = {0};

    DMA_InitStruct.circMode = FL_DISABLE;
    DMA_InitStruct.dataSize = FL_DMA_BANDWIDTH_8B;
    DMA_InitStruct.direction = FL_DMA_DIR_RAM_TO_PERIPHERAL;
    DMA_InitStruct.periphAddress = FL_DMA_PERIPHERAL_FUNCTION3;
    DMA_InitStruct.priority = FL_DMA_PRIORITY_HIGH;
    DMA_InitStruct.memoryAddressIncMode = FL_DMA_MEMORY_INC_MODE_INCREASE;
    DMA_InitStruct.flashAddressIncMode = FL_DMA_CH7_FLASH_INC_MODE_INCREASE;

    FL_DMA_Init(DMA, &DMA_InitStruct, FL_DMA_CHANNEL_2);
}

/**
 * @brief UART0 Initialization function (TX and RX)
 */
void bsp_uart0_init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    FL_UART_InitTypeDef UART0_InitStruct = {0};

    GPIO_InitStruct.pin = NET4G_UART_RX_PIN | NET4G_UART_TX_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_DIGITAL;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(NET4G_UART_PORT, &GPIO_InitStruct);

    UART0_InitStruct.clockSrc = FL_CMU_UART0_CLK_SOURCE_APBCLK;
    UART0_InitStruct.baudRate = NET4G_UART_BAUDRATE;
    UART0_InitStruct.transferDirection = FL_UART_DIRECTION_TX_RX;
    UART0_InitStruct.dataWidth = FL_UART_DATA_WIDTH_8B;
    UART0_InitStruct.stopBits = FL_UART_STOP_BIT_WIDTH_1B;
    UART0_InitStruct.parity = FL_UART_PARITY_NONE;

    FL_UART_Init(NET4G_UART, &UART0_InitStruct);
    FL_UART_EnableRX(NET4G_UART);
}

/**
 * @brief NVIC Initialization function
 */
void bsp_dma_nvic_init(void)
{
    FL_NVIC_ConfigTypeDef InterruptConfigStruct = {0};

    InterruptConfigStruct.preemptPriority = 0x01;
    FL_NVIC_Init(&InterruptConfigStruct, DMA_IRQn);

    FL_UART_WriteRXTimeout(NET4G_UART, 30);
    FL_UART_EnableRXTimeout(NET4G_UART);

    FL_NVIC_Init(&InterruptConfigStruct, UART0_IRQn);

    FL_UART_ClearFlag_RXBuffTimeout(NET4G_UART);
    FL_UART_EnableIT_RXTimeout(NET4G_UART);

    FL_UART_SetTXIFMode(NET4G_UART, FL_UART_TXIF_MODE_AFTER_DMA);

    FL_UART_ClearFlag_TXShiftBuffEmpty(NET4G_UART);
    FL_UART_EnableIT_TXShiftBuffEmpty(NET4G_UART);
}

uint8_t DMA_CHL2_TransferComplete_Flag = 0;

void UART0_IRQHandler(void)
{
    if ((0x01UL == FL_UART_IsEnabledIT_RXTimeout(NET4G_UART)) &&
        (0x01UL == FL_UART_IsActiveFlag_RXBuffTimeout(NET4G_UART)))
    {
        FL_UART_ClearFlag_RXBuffTimeout(NET4G_UART);
        FL_DMA_DisableChannel(DMA, FL_DMA_CHANNEL_1);

        if (Net4G_ReceiveIRQCALLBACK != (void *)0)
        {
            Net4G_ReceiveIRQCALLBACK();
        }

        FL_DMA_WriteMemoryAddress(DMA, (uint32_t)dma_rx_data.buffer, FL_DMA_CHANNEL_1);
        FL_DMA_EnableChannel(DMA, FL_DMA_CHANNEL_1);
    }

    if ((FL_ENABLE == FL_UART_IsEnabledIT_TXShiftBuffEmpty(UART0)) &&
        (FL_SET == FL_UART_IsActiveFlag_TXShiftBuffEmpty(UART0)))
    {
        FL_UART_ClearFlag_TXShiftBuffEmpty(UART0);
        DMA_CHL2_TransferComplete_Flag = 1;
    }
}

void bsp_net4g_init(void)
{
    memset(&dma_rx_data, 0, sizeof(dma_rx_data));

    bsp_ncv_init();
    bsp_uart0_init();
    bsp_dma_channel2_init();
    bsp_dma_channel1_init();
    dma_uart0_rx();
    bsp_dma_nvic_init();

    Net4G_ReceiveIRQCALLBACK = Net4G_Receive_Handler;
}

/* 测试 */
void test_uart0_init(void)
{
    bsp_dma_channel1_init();
    bsp_dma_channel2_init();
    bsp_uart0_init();
    bsp_dma_nvic_init();
    FL_DMA_Enable(DMA);
}
