#ifndef __BT_WORK_H__
#define __BT_WORK_H__

#include "bsp.h"

void bt_txrx_queue_init(void);
void bt_tx_queue_inputdata(uint8_t *pdata, uint16_t len);
void event_bt_uart5_txdata_handle(void);
void event_bt_uart5_rxdata_handle(void);



#endif
