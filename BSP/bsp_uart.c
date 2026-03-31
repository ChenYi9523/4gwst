#include "bsp_uart.h"
#include "net4g_work.h"

DMA_STRUCT dma_uart4_rx_data;

/* Public *****************************************/

void debug_rx_queue_init(void)
{
    debug_rx.ptr_in = &debug_rx.ptr_se_arr[0];
    debug_rx.ptr_out = &debug_rx.ptr_se_arr[0];
    debug_rx.ptr_end = &debug_rx.ptr_se_arr[ARR_SE_SIZE - 1];

    debug_rx.ptr_in->start = debug_rxbuff;
    debug_rx.counter = 0;
}

void UART4_Init(uint32_t baudrate)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    FL_UART_InitTypeDef UART_InitStruct = {0};

    GPIO_InitStruct.pin          = DB_UART_RX_PIN | DB_UART_TX_PIN;
    GPIO_InitStruct.mode         = FL_GPIO_MODE_DIGITAL;
    GPIO_InitStruct.outputType   = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull         = FL_ENABLE;
    GPIO_InitStruct.remapPin     = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(DB_UART_PORT, &GPIO_InitStruct);

    UART_InitStruct.clockSrc          = FL_CMU_UART0_CLK_SOURCE_APBCLK;
    UART_InitStruct.baudRate          = baudrate;
    UART_InitStruct.transferDirection = FL_UART_DIRECTION_TX_RX;
    UART_InitStruct.dataWidth         = FL_UART_DATA_WIDTH_8B;
    UART_InitStruct.stopBits          = FL_UART_STOP_BIT_WIDTH_1B;
    UART_InitStruct.parity            = FL_UART_PARITY_NONE;

    FL_UART_Init(DB_UART, &UART_InitStruct);
}

void UART4_Interrupt(void)
{
    FL_UART_ClearFlag_RXBuffFull(DB_UART);
    FL_UART_EnableIT_RXBuffFull(DB_UART);
}

void Debug_ReceiveData_Handler(void)
{
    if ((dma_uart4_rx_data.flag == RX_DONE) && (dma_uart4_rx_data.meg_flag == NEW_DATA_EXIST))
    {
        dma_uart4_rx_data.meg_flag = NEW_DATA_NONE;

        memcpy(&debug_rxbuff[debug_rx.counter],
               &dma_uart4_rx_data.buffer,
               dma_uart4_rx_data.counter);

        debug_rx.counter += dma_uart4_rx_data.counter;
        memset(dma_uart4_rx_data.buffer, 0, DMA_Rx_BUFFER_SIZE);
        dma_uart4_rx_data.counter = 0;

        debug_rx.ptr_in->end = &debug_rxbuff[debug_rx.counter - 1];
        debug_rx.ptr_in++;

        if (debug_rx.ptr_in == debug_rx.ptr_end)
        {
            debug_rx.ptr_in = &debug_rx.ptr_se_arr[0];
        }

        if (debug_rxbuf_size - debug_rx.counter >= debug_rx_maxsize)
        {
            debug_rx.ptr_in->start = &debug_rxbuff[debug_rx.counter];
        }
        else
        {
            debug_rx.ptr_in->start = &debug_rxbuff[0];
            debug_rx.counter = 0;
        }
    }
}

void UART4_IRQHandler(void)
{
    dma_uart4_rx_data.last_time = sys.time.run_timer;
    dma_uart4_rx_data.flag = RX_UNDONE;
    dma_uart4_rx_data.meg_flag = NEW_DATA_EXIST;

    if ((0x01UL == FL_UART_IsEnabledIT_RXBuffFull(DB_UART)) &&
        (0x01UL == FL_UART_IsActiveFlag_RXBuffFull(DB_UART)))
    {
        dma_uart4_rx_data.buffer[dma_uart4_rx_data.counter] = FL_UART_ReadRXBuff(DB_UART);
        dma_uart4_rx_data.counter++;
    }
}

void Debug_NVIC_Init(void)
{
    FL_NVIC_ConfigTypeDef InterruptConfigStruct = {0};

    InterruptConfigStruct.preemptPriority = 0x02;
    FL_NVIC_Init(&InterruptConfigStruct, UART4_IRQn);
}

void debug_uart_init(void)
{
    UART4_Init(DB_UART_BAUDRATE);
    UART4_Interrupt();
    Debug_NVIC_Init();
}

void event_debug_rx_handle(void)
{
    if (debug_rx.ptr_out != debug_rx.ptr_in)
    {
        subEvent_debug_rx_analysis(debug_rx.ptr_out->start,
                                   (debug_rx.ptr_out->end - debug_rx.ptr_out->start + 1));

        debug_rx.ptr_out++;
        if (debug_rx.ptr_out == debug_rx.ptr_end)
        {
            debug_rx.ptr_out = &debug_rx.ptr_se_arr[0];
        }
    }
}

void subEvent_debug_rx_analysis(uint8_t *data , uint16_t len)
{
    static bool sw_4g_debug_flag = 0;
    static bool sw_bt_debug_flag = 0;

    if (findStr((const char*)data, "HELLO", 1) != 0)
    {
        my_printf("[debug]:RECEIVE HELLO.\r\n");
    }
    else if (findStr((const char*)data, "OPEN 4G DEBUG", 1) != 0)
    {
        sw_4g_debug_flag = 1;
        my_printf("[debug]:4G debug enable.\r\n");
    }
    else if (findStr((const char*)data, "CLOSE 4G DEBUG", 1) != 0)
    {
        sw_4g_debug_flag = 0;
        my_printf("[debug]:4G debug closed.\r\n");
    }
    else if (sw_4g_debug_flag == true)
    {
        Net4G_Tx_Queue_InputData(data, len);
    }
    else if (findStr((const char*)data, "OPEN BT DEBUG", 1) != 0)
    {
        sw_bt_debug_flag = 1;
        my_printf("[debug]:BT debug enable.\r\n");
    }
    else if (findStr((const char*)data, "CLOSE BT DEBUG", 1) != 0)
    {
        sw_bt_debug_flag = 0;
        my_printf("[debug]:BT debug closed.\r\n");
    }
    else if (sw_bt_debug_flag == true)
    {
        bt_tx_queue_inputdata(data, len);
    }
    else if (findStr((const char*)data, "BT ON", 1) != 0)
    {
        my_printf("[debug]:BT ON.\r\n");
        BT_PWR_ON();
    }
    else if (findStr((const char*)data, "BT OFF", 1) != 0)
    {
        my_printf("[debug]:BT OFF.\r\n");
        BT_PWR_OFF();
    }
    else if (findStr((const char*)data, "SENSOR OFF", 1) != 0)
    {
        my_printf("[debug]:SENSOR OFF.\r\n");
        SENSOR_PWR_OFF();
    }
    else if (findStr((const char*)data, "SENSOR ON", 1) != 0)
    {
        my_printf("[debug]:SENSOR ON.\r\n");
        SENSOR_PWR_ON();
    }
    else if (findStr((const char*)data, "4G OFF", 1) != 0)
    {
        my_printf("[debug]:4G OFF.\r\n");
        NET4G_PWR_OFF();
    }
    else if (findStr((const char*)data, "4G ON", 1) != 0)
    {
        my_printf("[debug]:4G ON.\r\n");
        NET4G_PWR_ON();
    }
		else if ((findStr((const char*)data, "restart", 1) != 0) || (findStr((const char*)data, "RESTART", 1) != 0))
    {
        my_printf("[debug]:RESTART!!!\r\n");
				FL_DelayMs(200);
				NVIC_SystemReset();  // µ¥Æ¬»ú¸´Î»
    }
}

#if 1
void DMA_IRQHandler(void)
{
    if ((FL_ENABLE == FL_DMA_IsEnabledIT_TransferComplete(DMA, FL_DMA_CHANNEL_2)) &&
        (FL_SET == FL_DMA_IsActiveFlag_TransferComplete(DMA, FL_DMA_CHANNEL_2)))
    {
        FL_DMA_ClearFlag_TransferComplete(DMA, FL_DMA_CHANNEL_2);
        CHANNEL_2_TransferComplete = 1;
    }

    if ((FL_ENABLE == FL_DMA_IsEnabledIT_TransferComplete(DMA, FL_DMA_CHANNEL_6)) &&
        (FL_SET == FL_DMA_IsActiveFlag_TransferComplete(DMA, FL_DMA_CHANNEL_6)))
    {
        FL_DMA_ClearFlag_TransferComplete(DMA, FL_DMA_CHANNEL_6);
        CHANNEL_6_TransferComplete = 1;
    }
}
#endif

void Debug_UART_WriteMultipleTXBuff(uint8_t *data, uint16_t len)
{
    uint16_t i;
    for (i = 0; i < len; i++)
    {
        FL_UART_WriteTXBuff(DB_UART, data[i]);
    }
}

#if 1
#pragma import(__use_no_semihosting)

struct __FILE
{
    int handle;
};

FILE __stdout;

void _sys_exit(int x)
{
    x = x;
}

int fputc(int ch, FILE *f)
{
    DB_UART->TXBUF = (uint8_t)ch;
    while (FL_UART_IsActiveFlag_TXShiftBuffEmpty(DB_UART) == FL_RESET) {};
    return ch;
}
#endif

void my_printf(char *format, ...)
{
    va_list args;
    va_list args_copy;

    if (sys.debug.sw != 1)
    {
        return;
    }

    if (format == NULL)
    {
        return;
    }

    va_start(args, format);
    va_copy(args_copy, args);

    vprintf(format, args);

#if LOGGING_ENABLED
    if (logFile != NULL)
    {
        vfprintf(logFile, format, args_copy);
    }
#endif

    va_end(args_copy);
    va_end(args);

    FL_DelayMs(5);
}
