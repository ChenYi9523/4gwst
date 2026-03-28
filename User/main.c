/**
  ****************************************************************************************************
  * @file    main.c
  * @author  FMSH Application Team
  * @brief   Header file of FL Module
  ****************************************************************************************************
  * @attention
  *
  * Copyright (c) [2021] [Fudan Microelectronics]
  * THIS SOFTWARE is licensed under Mulan PSL v2.
  * can use this software according to the terms and conditions of the Mulan PSL v2.
  * You may obtain a copy of Mulan PSL v2 at:
  *          http://license.coscl.org.cn/MulanPSL2
  * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
  * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
  * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
  * See the Mulan PSL v2 for more details.
  *
  ****************************************************************************************************
  */
#include "main.h"
#include "glb.h"
#include "bsp.h"
#include "bsp_lcd.h"
#include "bsp_i2c.h"
#include "fm33_assert.h"



/**
* Chip Series: FM33LG0xx;
* FL Version: v2.2;
* Project Name: WWDT;
* Project Version: v2.2.1.0;
* Create Date: 2022-03-04;
*/


#if 1
int main(void)
{

    /* Initialize FL Driver Library */
    FL_Init();

    /* Configure the system clock */
    MF_Clock_Init();

    /* Initialize all configured peripherals */
		BSP_SysTickTimer_Init();
    BSP_SYSTIM_IRQCALLBACK = SysBaseTimerFun;
    FL_CDIF_EnableVAOToCPU(CDIF);//32768信号从VAO传输到CPU

    variable_init();
    bsp_init();

		LCD_BL_ON();
    LcdDisplayAll(true);
    FL_DelayMs(1000);
    NET4G_PWR_ON();
    SENSOR_PWR_OFF();
    FL_DelayMs(3000);
    my_printf("<<<<<<<<<<<<<<<<<<<<<< TEST >>>>>>>>>>>>>>>>>>\r\n");
    // 同时显示 kPa + Bar + USB
		FL_DelayMs(1000);
		LCD_BL_OFF();
    SENSOR_PWR_ON();
		sys.flag.init_comple = 1; // 初始化完成
    W25Qxx_PrintChipInfo();

    // 不要在这里阻塞联网
    net4g_state = NET4G_STATE_POWER_OFF;

    while(1)
    {
        Sys_RunLedFlicker();
        TaskRoll();
        Net4G_Task();
    }

}





#else

const char *test_str = "TEST_BT_UART5\r\n";
uint32_t i,timeout;

int main(void)
{
  /* Initialize FL Driver Library */

  FL_Init();

	/* Configure the system clock */
	MF_Clock_Init();
	/* Initialize all configured peripherals */
	BSP_SysTickTimer_Init();
	BSP_SYSTIM_IRQCALLBACK = SysBaseTimerFun;

  variable_init();
  debug_bsp_init();
  BT_PWR_ON();

  /* Initialize all configured peripherals */
  MF_Config_Init();
  FL_DelayMs(1000);
  my_printf("################ DEBUG ###############");

  sys.flag.init_comple = 1; // 初始化完成

  while(1)
  {
			Sys_RunLedFlicker();
      DetectionDataUpload();
      event_bt_uart5_txdata_handle();  // 处理发送（假设有此函数，原代码类似event_uart0_txdata_handle）
      // 检查RX（如果有数据）
      event_bt_uart5_rxdata_handle();  // 假设有RX处理函数
  }


}




#endif


