
#ifndef _BSP_UART_H
#define _BSP_UART_H

#include "fm33lg0xx_fl.h"
#include <string.h>
#include "glb.h"
#include "bsp.h"

#include "stdio.h"
#include <stdarg.h>

void Debug_ReceiveData_Handler(void);
void debug_uart_init(void);
void event_debug_rx_handle(void);
void subEvent_debug_rx_analysis(uint8_t *data , uint16_t len);
void my_printf(char *format, ...);
void debug_rx_queue_init(void);

void Debug_UART_WriteMultipleTXBuff(uint8_t *data,uint16_t len);


/**
  * @brief  DMA_Channel3 Buffer Object Array and struct
  */
#define DMA_Rx_BUFFER_SIZE 256    // 定义dma缓存大小
typedef enum
{
  RX_DONE = 0,    // 接收完成
  RX_UNDONE = 1,  // 接收未完成
	NEW_DATA_EXIST = 0,  // 存在新数据
	NEW_DATA_NONE = 1    // 无新数据
}DoneState;

typedef struct
{
  uint32_t  last_time;    // 上次接收数据时间
  DoneState  flag;         // 接收数据标志位 0：未接收完成 1：接收完成
  DoneState  meg_flag;     // 接收新数据标志位 0：存在新数据 1：无新数据
  uint16_t  counter;      // 接收数据计数
  uint32_t  start_addr;  //  dma接受数据开始地址
  uint32_t  end_addr;    //  dma接受数据结束地址
  uint8_t buffer[DMA_Rx_BUFFER_SIZE];// DMA接收数据缓存区

}DMA_STRUCT;

extern DMA_STRUCT dma_rx_data ;
extern DMA_STRUCT dma_uart4_rx_data;
extern DMA_STRUCT dma_bt_rx_data;







#endif


