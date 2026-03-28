#include "bt_work.h"

/**
 * @brief 初始化bt 收发队列
 *
*/
void bt_txrx_queue_init(void)
{
    bt_rx.ptr_in = &bt_rx.ptr_se_arr[0];
    bt_rx.ptr_out = &bt_rx.ptr_se_arr[0];
    bt_rx.ptr_end = &bt_rx.ptr_se_arr[ARR_SE_SIZE - 1];

    bt_rx.ptr_in->start = bt_rx_buff;
    bt_rx.counter = 0;   // 初始化计数器为0

    bt_tx.ptr_in = &bt_tx.ptr_se_arr[0];
    bt_tx.ptr_out = &bt_tx.ptr_se_arr[0];
    bt_tx.ptr_end = &bt_tx.ptr_se_arr[ARR_SE_SIZE - 1];

    bt_tx.ptr_in->start = bt_tx_buff;
    bt_tx.counter = 0;   // 初始化计数器为0

}



/**
 * @brief BT TX 数据入链
 * @note 从应用层取到数据后，将其放到队列缓存区中
 *
*/
void bt_tx_queue_inputdata(uint8_t *pdata, uint16_t len)
{
    if(BT_UART_TX_BUFF_SIZE - bt_tx.counter >= len)
    {
        bt_tx.ptr_in->start = &bt_tx_buff[bt_tx.counter];
    }
    else
    {
        bt_tx.counter = 0;
        bt_tx.ptr_in->start = &bt_tx_buff[0];
    }

    memcpy(bt_tx.ptr_in->start, pdata, len);
    bt_tx.counter += len;
    bt_tx.ptr_in->end = &bt_tx_buff[bt_tx.counter - 1];
    bt_tx.ptr_in ++;
    if(bt_tx.ptr_in == bt_tx.ptr_end)
    {
        bt_tx.ptr_in = &bt_tx.ptr_se_arr[0];
    }
}



/**
 * @brief BT RX(DMA) 数据入链
 * @note 从DMA中取到数据后，将其放到队列缓存区中
 *
*/
void bt_rx_Queue_InputData(uint8_t *pdata, uint16_t len)
{
    dma_bt_rx_data.start_addr = (uint32_t)dma_bt_rx_data.buffer;
    dma_bt_rx_data.end_addr = FL_DMA_ReadMemoryAddress(DMA,FL_DMA_CHANNEL_4);
    dma_bt_rx_data.counter = (uint16_t)(dma_bt_rx_data.end_addr - dma_bt_rx_data.start_addr);
    // 从DMA缓存区中复制数据到接收队列缓存区
    memcpy(&bt_rx_buff[bt_rx.counter], &dma_bt_rx_data.buffer, dma_bt_rx_data.counter);
    memset(dma_bt_rx_data.buffer, 0 , DMA_Rx_BUFFER_SIZE);

    bt_rx.counter += dma_bt_rx_data.counter;

    bt_rx.ptr_in->end = &bt_rx_buff[bt_rx.counter - 1];
    bt_rx.ptr_in ++;

    if(bt_rx.ptr_in == bt_rx.ptr_end)
    {
        bt_rx.ptr_in = &bt_rx.ptr_se_arr[0];
    }

    if(BT_UART_RX_BUFF_SIZE - bt_rx.counter >= BT_UART_RXMAXSIZE)
    {
        bt_rx.ptr_in->start = &bt_rx_buff[bt_rx.counter];
    }
    else
    {
        bt_rx.counter = 0;
        bt_rx.ptr_in->start = &bt_rx_buff[0];
    }
}



/* Business Function ***************************************/
/**
 * @brief bt uart5 串口发送数据函数
 * @brief 有数据就发送数据
*/
void event_bt_uart5_txdata_handle(void)
{
    if((bt_tx.ptr_out != bt_tx.ptr_in) && (bt_tx.state == 0))
    {
        bt_tx.state = 1;    // 标记为正在发送
        uart5_dma_tx_config(bt_tx.ptr_out->start, (bt_tx.ptr_out->end - bt_tx.ptr_out->start + 1));

        while(FL_UART_IsActiveFlag_TXShiftBuffEmpty(BT_UART) == FL_RESET) {};
        FL_UART_ClearFlag_TXShiftBuffEmpty(BT_UART);

        FL_DMA_DisableChannel(DMA,FL_DMA_CHANNEL_6);
        bt_tx.state = 0;     // 标记为发送完成
        bt_tx.ptr_out ++;
        if(bt_tx.ptr_out == bt_tx.ptr_end)
        {
            bt_tx.ptr_out = &bt_tx.ptr_se_arr[0];
        }
    }
}


/**
 * @brief bt uart5 串口接收数据函数解析函数
 * @note 从队列中取到数据后，将其解析并发送到应用层
*/
void subevent_bt_uart5_rxdata_analysis(uint8_t *data, uint16_t datalen)
{
    uint16_t i;
    for(i=0; i< datalen; i++)
    {
        my_printf("%c",data[i]);
    }
    my_printf("\r\n");
    FL_DelayMs(10);
}


/**
 * @brief bt uart5 串口接收函数
 * @note 从队列中取到数据后，将其解析并发送到应用层
*/
void event_bt_uart5_rxdata_handle(void)
{
    if(bt_rx.ptr_out != bt_rx.ptr_in) // 有数据
    {
        subevent_bt_uart5_rxdata_analysis(bt_rx.ptr_out->start, (bt_rx.ptr_out->end - bt_rx.ptr_out->start + 1));
        bt_rx.ptr_out ++;
        if(bt_rx.ptr_out == bt_rx.ptr_end)  // 循环到队头
        {
            bt_rx.ptr_out = &bt_rx.ptr_se_arr[0];
        }
    }
}










