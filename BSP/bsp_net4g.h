#ifndef __BSP_NET4G_H__
#define __BSP_NET4G_H__

#include "bsp.h"

#define NET4G_PWR_ON()     FL_GPIO_SetOutputPin(NET4G_PWR_PORT, NET4G_PWR_PIN)
#define NET4G_PWR_OFF()    FL_GPIO_ResetOutputPin(NET4G_PWR_PORT, NET4G_PWR_PIN)

extern uint8_t CHANNEL_1_TransferComplete;  // DMA通道1（RX）完成标志
extern uint8_t CHANNEL_2_TransferComplete;  // DMA通道2（TX）完成标志
extern uint8_t DMA_CHL2_TransferComplete_Flag;  // DMA发送完成标志位

/*Public Function*****************************************/
/**
 * @brief 初始化4G通信板
*/
void bsp_net4g_init(void);

void Uart0DMA_TX_Config(uint8_t *buffer, uint32_t length);
void Uart0DMA_RX_Config(uint8_t *buffer, uint32_t length);

extern void (*Net4G_ReceiveIRQCALLBACK)(void);

void test_uart0_init(void);
void dma_uart0_rx(void);
void dma_uart0_tx(uint8_t *buffer, uint32_t length);//DMA串口发送



#endif
