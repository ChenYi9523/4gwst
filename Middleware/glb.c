#include "glb.h"
#include "pressure_sensor.h"
#include "net4g_work.h"





// 调试相关定义
uint8_t debug_rxbuff[debug_rxbuf_size] = {0};
uint8_t debug_txbuff[debug_txbuf_size] = {0};

pSE_Linked_Struct debug_rx = {0};
pSE_Linked_Struct debug_tx = {0};


/* 4G Net 相关定义 ************************************************/
// 4G Net 缓存区
uint8_t net4g_tx_buff[NET4G_UART_TX_BUFF_SIZE];	// 4G Net 发送缓存区
uint8_t net4g_rx_buff[NET4G_UART_RX_BUFF_SIZE];	// 4G Net 接收缓存区

// 4G Net 收发队列
pSE_Linked_Struct net4g_rx = {0};
pSE_Linked_Struct net4g_tx = {0};



/* bt uart 相关定义 ************************************************/
// bt uart 缓存区
uint8_t bt_rx_buff[BT_UART_RX_BUFF_SIZE];	// bt uart 接收缓存区
uint8_t bt_tx_buff[BT_UART_TX_BUFF_SIZE];	// bt uart 发送缓存区

// bt uart 收发队列
pSE_Linked_Struct bt_rx = {0};
pSE_Linked_Struct bt_tx = {0};

//关键参数存储
FlashFactoryInfoStruct flash_factory_info = {0};





// 设备状态结构体
DevStruct dev;

// 系统状态结构体
SystemStruct sys = {0};


// 显示缓冲区
uint32_t lcd_disp_buf[6] = {0};




/**
 * @brief 查找字符串
 * @param dest 目标字符串（以'\0'结尾的合法C字符串）
 * @param src  源字符串（以'\0'结尾的合法C字符串）
 * @param retry_cn 重试次数（大于0有效，0表示不重试，直接查找1次）
 * @return 查找结果，非0：成功；0：失败
*/
uint8_t findStr(const char* dest, const char* src, uint16_t retry_cn)
{
    uint8_t result = 0;
    uint16_t remaining_retry = retry_cn;  // 剩余重试次数，保留原始传入值

    // 1. 先做指针空值判断，提高健壮性
    if (dest == NULL || src == NULL)
    {
        return 0;
    }

    // 2. 调整循环逻辑：先查找，失败后再重试，避免前置自减的计数偏差
    do
    {
        // 3. 类型转换+规范判断NULL，解决类型不匹配问题
        if (strstr((char*)dest, (char*)src) != NULL)
        {
            result = 1;
            break;  // 查找成功，直接跳出循环
        }

        // 4. 未找到且还有重试次数，才延时并减少重试次数
        if (remaining_retry > 0)
        {
            FL_DelayMs(10);
            remaining_retry--;
        }
    } while (remaining_retry > 0);  // 剩余重试次数大于0，继续循环

    return result;
}



void SysData_Init(void)
{
    // 初始化压力值为 0.0MPa
    dev.data.pressure = 0.0f;

    sys.flag.ota_status = OTA_STATUS_IDLE; //更新：OTA升级状态 下载完成
		sys.time.heartbeatInterval = 60;

    sys.debug.sw = 1;   // 调试开关，0：关闭，1：开启

    //获取电池电压
    dev.data.battery_level = 100;

	dev.realtime_data.collection_interval = 10;	//传感器采集间隔 10S 采集一次


	sys.debug.sensor_log_sw = true;
	sys.debug.sw = true;

	memcpy(dev.comm_config.server_addr ,ALIYUN_IP, sizeof(ALIYUN_IP));
	dev.comm_config.server_port = ALIYUN_PORT;
	memcpy(dev.comm_config.client_id, CLIENT_ID, sizeof(CLIENT_ID));
	memcpy(dev.comm_config.username, USER_NAME, sizeof(USER_NAME));
	memcpy(dev.comm_config.password, PASSWORD, sizeof(PASSWORD));
	memcpy(dev.comm_config.product_key, PRODUCT_KEY, sizeof(PRODUCT_KEY));
	memcpy(dev.comm_config.device_name, DEVICE_NAME, sizeof(DEVICE_NAME));
	memcpy(dev.comm_config.device_secret, DEVICE_SECRET, sizeof(DEVICE_SECRET));

	dma_uart4_rx_data.flag = RX_UNDONE;
	dma_uart4_rx_data.meg_flag = NEW_DATA_NONE;

	sys.time.sensorInterval = 10;   // 传感器采集间隔 10S 采集一次


}

//10ms 基础定时器
void SysBaseTimerFun(void)
{
    sys.time.run_timer ++;	// 10ms 基础定时器


	if(sys.flag.init_comple != 1)
    {
        return;
    }
    else
    {
        // 检查蓝牙接收是否超时
        bt_check_rx_idle();
        //串口4 接收数据超时处理
        if(sys.time.run_timer - dma_uart4_rx_data.last_time >= 5)//200ms
        {
            dma_uart4_rx_data.flag = RX_DONE;//接收完成
        }
    }
}



/**
 * @brief 获取系统时间
 * @return 系统时间，单位：ms
*/
uint32_t get_sys_timer(void)
{
    return sys.time.run_timer * 10;
}



void Sys_RunLedFlicker(void)
{
	static uint32_t ledtime = 0;

	if(sys.time.run_timer - ledtime >=100)	//1S
	{
		ledtime = sys.time.run_timer;
		if( true == sys.debug.sw)
			LED_TOG(LED_PORT, LEDR_PIN);
	}
}


/**
 * @brief 初始化板级支持包
 * @note 初始化板级支持包，包括初始化传感器、蓝牙、4G模块等
*/
void bsp_init(void)
{
    MQTT_Init();
    Sys_LedInit();
    BSP_Sensor_Init();
    bsp_bt_init();
    BSP_LCD_Init();
    BTN_Init();
    bsp_net4g_init();
    debug_uart_init();
    W25Qxx_Init();

	BTN_UP_EXTI_Init_ForWakeup();

    FL_DMA_Enable(DMA);//DMA全局使能
}



/**
 * @brief 初始化板级支持包
 * @note 初始化板级支持包，包括初始化传感器、蓝牙、4G模块等
*/
void debug_bsp_init(void)
{
    // MQTT_Init();
    // Sys_LedInit();
    // BSP_Sensor_Init();
    bsp_bt_init();
    // BSP_LCD_Init();
    // BTN_Init();
    // bsp_net4g_init();
    debug_uart_init();
}

/**
 * @brief 初始化全局变量
 * @note 初始化全局变量，包括系统状态、4G Net 收发队列、调试接收队列等
*/
void variable_init(void)
{
    SysData_Init();
    Net4G_TxRx_queue_Init();
    debug_rx_queue_init();
    bt_txrx_queue_init();
}

/**
 * @brief  任务轮询函数
*/
void TaskRoll(void)
{
static uint32_t succ_show_tick = 0;
    static uint8_t  succ_showing = 0;
    static uint8_t  shutdown_in_progress = 0;

    btn_get_scan();

    if (BTN_IsHolding(&btn_up, 300))   // 长按 3 秒
    {
        if (shutdown_in_progress == 0)
        {
            shutdown_in_progress = 1;
            my_printf("[KEY] PA10 long press 3s -> SHUTDOWN\r\n");

            LcdShowShutdown();      // 显示 shut
            FL_DelayMs(1500);       // 让用户看到 shut 界面

            System_Sleep();         // ← 调用我们封装的函数

            shutdown_in_progress = 0;
        }
        return;
    }

    /* === 短按下键一次 -> 发送网络测试报文 === */
    if (BTN_IsPressed(&btn_down))
    {
        my_printf("[KEY] DOWN pressed -> net test\r\n");
        Net4G_Publish_TestPacket();
    }

    Debug_ReceiveData_Handler();
    event_debug_rx_handle();
    event_uart0_txdata_handle();
    event_uart0_rxdata_handle();
    event_bt_uart5_txdata_handle();
    event_bt_uart5_rxdata_handle();

    /* 收到网络测试成功回复 -> 触发成功显示 */
    if (Net4G_IsNetTestSucc())
    {
        Net4G_ClearNetTestSucc();
        succ_showing = 1;
        succ_show_tick = sys.time.run_timer;
        my_printf("[LCD] show SUCC(placeholder)\r\n");
    }

    /* 成功显示持续2秒（200 * 10ms） */
    if (succ_showing)
    {
        if ((sys.time.run_timer - succ_show_tick) < 200)
        {
            LcdShowNumber(8888, -1);
            LcdShowBatterySimple(dev.data.battery_level);
            return;
        }
        else
        {
            succ_showing = 0;
        }
    }

    /* 正常显示压力值和电池电量 */
    LcdShowPressureMPaWithSign(dev.data.pressure);
    LcdShowBatterySimple(dev.data.battery_level);
}

/**
 * @brief 系统进入 DeepSleep（长按 PA10 3秒后调用）
 */
void System_Sleep(void)
{
    my_printf("[SYSTEM] Long press PA10 3s -> entering DeepSleep\r\n");

    LcdShowShutdown();
    FL_DelayMs(1500);           // 让用户看到 shut

    DeepSleep();                // 调用 sleep.c 中的核心函数

    System_Wakeup_Init();       // 唤醒后恢复
}

void System_Wakeup_Init(void)
{
    my_printf("[SYSTEM] Wakeup from DeepSleep! Restoring...\r\n");

    BSP_LCD_Init();
    LCD_BL_ON();

    /* 唤醒后必须重新初始化 EXTI */
    BTN_UP_EXTI_Init_ForWakeup();

    /* 可选恢复其他外设 */
    // SENSOR_PWR_ON();
}


