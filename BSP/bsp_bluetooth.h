#ifndef __BSP_BLUETOOTH_H__
#define __BSP_BLUETOOTH_H__

#include "bsp.h"

#define BT_PWR_ON()     FL_GPIO_SetOutputPin(BT_CV_PORT, BT_CV_PIN)
#define BT_PWR_OFF()    FL_GPIO_ResetOutputPin(BT_CV_PORT, BT_CV_PIN)

extern uint8_t CHANNEL_6_TransferComplete; // UART5 TX通道完成标志
extern uint8_t CHANNEL_4_TransferComplete; // UART5 RX通道完成标志

void bsp_bt_init(void);
extern void (*bt_receiveIRQCALLBACK)(void);

void uart5_dma_tx_config(uint8_t *buffer, uint32_t length);
void uart5_dma_rx_config(uint8_t *buffer, uint32_t length);
void dma_uart5_rx(void);

typedef struct {
    uint32_t last_rx_tick;          // 最后收到新数据的 tick（单位：10ms）
    uint32_t idle_timeout_ticks;    // 超时阈值，例如 3（30ms）
    uint8_t  frame_detected;        // 1 = 检测到一帧结束
    uint32_t last_read_pos;         // 预留
} BT_Rx_Idle_t;

extern BT_Rx_Idle_t bt_rx_idle;

void bt_check_rx_idle(void);
void bt_receive_handler(void);

#endif

