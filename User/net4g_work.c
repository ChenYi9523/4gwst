#include "ml307.h"
#include "net4g_work.h"
#include "bt_work.h"
#include "pressure_sensor.h"
#include "mqtt.h"
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>


volatile uint8_t g_net_test_wait_reply = 0;
volatile uint8_t g_lcd_succ_showing = 0;
volatile uint32_t g_lcd_succ_tick = 0;

/* ===================== 外部全局变量（来自 glb.c / 其它模块） ===================== */
extern pSE_Linked_Struct net4g_tx;
extern pSE_Linked_Struct net4g_rx;
extern uint8_t net4g_tx_buff[NET4G_UART_TX_BUFF_SIZE];
extern uint8_t net4g_rx_buff[NET4G_UART_RX_BUFF_SIZE];

/* ===================== 4G 状态变量 ===================== */
Net4G_State_t net4g_state = NET4G_STATE_POWER_OFF;
uint32_t net4g_last_heartbeat = 0;
uint32_t net4g_heartbeat_interval = 40000;   // ms，仅记录用途
uint32_t net4g_last_rx_time = 0;             // run_timer(10ms tick)

ML307_MQTT_Config_t g_mqtt_cfg;

/* ===================== 本地静态变量 ===================== */
static uint32_t s_reconnect_tick = 0;
static uint32_t s_signal_tick = 0;
static uint32_t s_sensor_tick = 0;
static uint32_t s_mqtt_state_tick = 0;

/* 网络测试相关 */
static volatile uint8_t s_net_test_wait_reply = 0;   // 已发送测试包，等待回复
static volatile uint8_t s_net_test_succ = 0;         // 收到成功回复

/* ===================== 内部函数声明 ===================== */
static uint8_t Net4G_MQTT_SubscribeAll(void);
static void Net4G_UpdateStateConnected(void);

/* ========================================================================== */
/*                             兼容旧工程接口                                  */
/* ========================================================================== */


/**
 * @brief 短按下键后发送一次网络测试报文
 */
void NetTest_SendOnce(void)
{
    const char *payload = "{\"id\":\"null\",\"version\":\"1.0\",\"params\":{\"test_net\":1}}";

    /* 只在MQTT连接成功后发送 */
    if (net4g_state != NET4G_STATE_MQTT_CONNECTED)
    {
        my_printf("[NET TEST] MQTT not connected\r\n");
        return;
    }

    if (g_net_test_wait_reply)
    {
        my_printf("[NET TEST] waiting last reply, ignore\r\n");
        return;
    }

    if (ML307_MQTT_Pub(0,
                       g_mqtt_cfg.topic_prop_post,
                       (const uint8_t *)payload,
                       strlen(payload),
                       1,
                       0))
    {
        g_net_test_wait_reply = 1;
        my_printf("[NET TEST] send ok, wait reply...\r\n");
    }
    else
    {
        my_printf("[NET TEST] send fail\r\n");
    }
}


/**
 * @brief 收到成功回复，显示SUCC
 */
void NetTest_ShowSucc(void)
{
    g_net_test_wait_reply = 0;
    g_lcd_succ_showing = 1;
    g_lcd_succ_tick = sys.time.run_timer;

    LcdShowSucc();
    my_printf("[NET TEST] show SUCC\r\n");
}

/**
 * @brief SUCC显示维持2秒，之后恢复正常显示
 */
void NetTest_DisplayTask(void)
{
    if (g_lcd_succ_showing)
    {
        if ((sys.time.run_timer - g_lcd_succ_tick) >= 200)   // 200 * 10ms = 2s
        {
            g_lcd_succ_showing = 0;
        }
    }
}



/**
 * @brief 初始化4G Net 收发队列
 */
void Net4G_TxRx_queue_Init(void)
{
    net4g_rx.ptr_in  = &net4g_rx.ptr_se_arr[0];
    net4g_rx.ptr_out = &net4g_rx.ptr_se_arr[0];
    net4g_rx.ptr_end = &net4g_rx.ptr_se_arr[ARR_SE_SIZE - 1];
    net4g_rx.ptr_in->start = net4g_rx_buff;
    net4g_rx.counter = 0;
    net4g_rx.state = 0;

    net4g_tx.ptr_in  = &net4g_tx.ptr_se_arr[0];
    net4g_tx.ptr_out = &net4g_tx.ptr_se_arr[0];
    net4g_tx.ptr_end = &net4g_tx.ptr_se_arr[ARR_SE_SIZE - 1];
    net4g_tx.ptr_in->start = net4g_tx_buff;
    net4g_tx.counter = 0;
    net4g_tx.state = 0;
}

/**
 * @brief 4G Net TX 数据入链（兼容旧 mqtt.c）
 */
void Net4G_Tx_Queue_InputData(uint8_t *pdata, uint16_t len)
{
    if (pdata == NULL || len == 0) return;

    if (NET4G_UART_TX_BUFF_SIZE - net4g_tx.counter >= len)
    {
        net4g_tx.ptr_in->start = &net4g_tx_buff[net4g_tx.counter];
    }
    else
    {
        net4g_tx.counter = 0;
        net4g_tx.ptr_in->start = &net4g_tx_buff[0];
    }

    memcpy(net4g_tx.ptr_in->start, pdata, len);
    net4g_tx.counter += len;
    net4g_tx.ptr_in->end = &net4g_tx_buff[net4g_tx.counter - 1];

    if (net4g_tx.ptr_in == net4g_tx.ptr_end)
        net4g_tx.ptr_in = &net4g_tx.ptr_se_arr[0];
    else
        net4g_tx.ptr_in++;
}

/**
 * @brief 4G Net RX 数据入链
 */
void Net4G_Rx_Queue_InputData(uint8_t *pdata, uint16_t len)
{
    if (pdata == NULL || len == 0) return;

    if (NET4G_UART_RX_BUFF_SIZE - net4g_rx.counter >= len)
    {
        net4g_rx.ptr_in->start = &net4g_rx_buff[net4g_rx.counter];
    }
    else
    {
        net4g_rx.counter = 0;
        net4g_rx.ptr_in->start = &net4g_rx_buff[0];
    }

    memcpy(net4g_rx.ptr_in->start, pdata, len);
    net4g_rx.counter += len;
    net4g_rx.ptr_in->end = &net4g_rx_buff[net4g_rx.counter - 1];

    if (net4g_rx.ptr_in == net4g_rx.ptr_end)
        net4g_rx.ptr_in = &net4g_rx.ptr_se_arr[0];
    else
        net4g_rx.ptr_in++;
}

/**
 * @brief 兼容旧接口：格式化字符串发到DMA（直接透传）
 */
void Net4G_Tx_StringgToDma(const char *format, ...)
{
    char txbuf[256];
    va_list args;

    memset(txbuf, 0, sizeof(txbuf));
    va_start(args, format);
    vsnprintf(txbuf, sizeof(txbuf) - 1, format, args);
    va_end(args);

    dma_uart0_tx((uint8_t *)txbuf, strlen(txbuf));
}

/**
 * @brief 兼容旧接口：UART0 TX队列处理
 * @note 旧工程里 TaskRoll 会调用，这里保留空壳，避免重复发AT
 */
void event_uart0_txdata_handle(void)
{
    /*
       旧版是把 net4g_tx 队列送入串口DMA。
       现在 ML307 底层 send_at()/ML307_xxx() 已直接调用 dma_uart0_tx，
       所以这里保留空实现，避免和AT流程冲突。
    */
}

/**
 * @brief 兼容旧接口：UART0 RX处理
 * @note 旧工程里 TaskRoll 会调用，这里仅更新时间戳
 */
void event_uart0_rxdata_handle(void)
{
    /*
       如果你后续有“串口0 DMA空闲中断 -> 缓存收包”的逻辑，
       可以在中断回调里调用 Net4G_Rx_Queue_InputData()。
       这里保留空壳即可，防止链接错误。
    */
}

/**
 * @brief 兼容旧接口：状态上报（旧UI/按键业务）
 * @note 先保留空壳，避免 glb.c 链接失败
 */
void DetectionDataUpload(void)
{
    /* 如你原来这里有 LCD / 按键 / 状态灯逻辑，可再挪回来 */
}

/* ========================================================================== */
/*                             MQTT配置与业务                                  */
/* ========================================================================== */

/**
 * @brief 初始化MQTT配置
 * @note 直接使用 dev.comm_config
 */
void Net4G_Init_MQTT_Config(void)
{
    memset(&g_mqtt_cfg, 0, sizeof(g_mqtt_cfg));

    strcpy(g_mqtt_cfg.server_addr, (const char *)dev.comm_config.server_addr);
    g_mqtt_cfg.server_port = dev.comm_config.server_port;

    strcpy(g_mqtt_cfg.client_id, (const char *)dev.comm_config.client_id);
    strcpy(g_mqtt_cfg.username, (const char *)dev.comm_config.username);
    strcpy(g_mqtt_cfg.password, (const char *)dev.comm_config.password);

    //设备属性 topic
    snprintf(g_mqtt_cfg.topic_prop_set, sizeof(g_mqtt_cfg.topic_prop_set),
             "/sys/%s/%s/thing/service/property/set",
             dev.comm_config.product_key, dev.comm_config.device_name);

    //OTA下载 topic
    snprintf(g_mqtt_cfg.topic_ota_download, sizeof(g_mqtt_cfg.topic_ota_download),
             "/sys/%s/%s/thing/file/download",
             dev.comm_config.product_key, dev.comm_config.device_name);

    // OTA 升级文件分片下载的响应 Topic
    snprintf(g_mqtt_cfg.topic_ota_download_reply, sizeof(g_mqtt_cfg.topic_ota_download_reply),
             "/sys/%s/%s/thing/file/download_reply",
             dev.comm_config.product_key, dev.comm_config.device_name);

    //设备OTA 版本号上报 topic
    snprintf(g_mqtt_cfg.topic_ota_inform, sizeof(g_mqtt_cfg.topic_ota_inform),
             "/ota/device/inform/%s/%s",
             dev.comm_config.product_key, dev.comm_config.device_name);

    //数据上报Topic
    snprintf(g_mqtt_cfg.topic_prop_post, sizeof(g_mqtt_cfg.topic_prop_post),
             "/sys/%s/%s/thing/event/property/post",
             dev.comm_config.product_key, dev.comm_config.device_name);

    //数据上报回复Topic
    snprintf(g_mqtt_cfg.topic_prop_post_reply, sizeof(g_mqtt_cfg.topic_prop_post_reply),
            "/sys/%s/%s/thing/event/property/post_reply",
            dev.comm_config.product_key, dev.comm_config.device_name);

    //设备OTA升级Topic
    snprintf(g_mqtt_cfg.topic_ota_upgrade, sizeof(g_mqtt_cfg.topic_ota_upgrade),
             "/ota/device/upgrade/%s/%s",
             dev.comm_config.product_key, dev.comm_config.device_name);


}

/**
 * @brief 订阅全部业务topic
 */
static uint8_t Net4G_MQTT_SubscribeAll(void)
{
    if (!ML307_MQTT_Sub(0, g_mqtt_cfg.topic_prop_set, 1))
    {
        my_printf("[MQTT] sub property/set fail\r\n");
        return 0;
    }

    FL_DelayMs(300);

    if (!ML307_MQTT_Sub(0, g_mqtt_cfg.topic_prop_post_reply, 1))
    {
        my_printf("[MQTT] sub property/post_reply fail\r\n");
        return 0;
    }

    FL_DelayMs(300);

    if (!ML307_MQTT_Sub(0, g_mqtt_cfg.topic_ota_upgrade, 1))
    {
        my_printf("[MQTT] sub ota upgrade fail\r\n");
        return 0;
    }

    FL_DelayMs(300);

    if (!ML307_MQTT_Sub(0, g_mqtt_cfg.topic_ota_download_reply, 1))
    {
        my_printf("[MQTT] sub ota download_reply fail\r\n");
        return 0;
    }

    my_printf("[MQTT] subscribe all ok\r\n");
    return 1;
}

/**
 * @brief 发布OTA版本
 */
uint8_t Net4G_Publish_OTA_Version(const char *version)
{
    char payload[128];

    snprintf(payload, sizeof(payload),
             "{\"id\":\"1\",\"params\":{\"version\":\"%s\"}}", version);

    if (!ML307_MQTT_Pub(0, g_mqtt_cfg.topic_ota_inform,
                        (uint8_t *)payload, strlen(payload), 1, 1))
    {
        my_printf("[MQTT] ota version pub fail\r\n");
        return 0;
    }

    my_printf("[MQTT] ota version pub ok\r\n");
    return 1;
}

/**
 * @brief 发布压力+温度
 */
uint8_t Net4G_Publish_Property(float pressure, float temperature)
{
    char payload[256];

    snprintf(payload, sizeof(payload),
             "{\"params\":{\"pressure\":%.3f,\"temperature\":%.1f}}",
             pressure, temperature);

    if (!ML307_MQTT_Pub(0, g_mqtt_cfg.topic_prop_post,
                        (uint8_t *)payload, strlen(payload), 1, 1))
    {
        my_printf("[MQTT] property post fail\r\n");
        return 0;
    }

    my_printf("[MQTT] property post ok\r\n");
    return 1;
}

/**
 * @brief 发布仅压力
 */
uint8_t Net4G_Publish_Pressure(float pressure)
{
    char payload[128];

    snprintf(payload, sizeof(payload),
             "{\"params\":{\"pressure\":%.3f}}", pressure);

    if (!ML307_MQTT_Pub(0, g_mqtt_cfg.topic_prop_post,
                        (uint8_t *)payload, strlen(payload), 1, 1))
    {
        my_printf("[MQTT] pressure post fail\r\n");
        return 0;
    }

    my_printf("[MQTT] pressure post ok\r\n");
    return 1;
}

/**
 * @brief 发布网络测试报文（复用属性上报）
 * @note 这里仍走 thing/event/property/post，服务端会回 property/post_reply
 */
uint8_t Net4G_Publish_TestPacket(void)
{
    char payload[128];

    if (net4g_state != NET4G_STATE_MQTT_CONNECTED)
    {
        my_printf("[NETTEST] MQTT not connected\r\n");
        return 0;
    }

    /* 这里发一个简单测试字段，OneNET会回复 property/post_reply */
    snprintf(payload, sizeof(payload),
             "{\"params\":{\"net_test\":1}}");

    if (!ML307_MQTT_Pub(0, g_mqtt_cfg.topic_prop_post,
                        (uint8_t *)payload, strlen(payload), 1, 1))
    {
        my_printf("[NETTEST] publish fail\r\n");
        return 0;
    }

    s_net_test_wait_reply = 1;
    s_net_test_succ = 0;

    my_printf("[NETTEST] publish ok, wait reply...\r\n");
    return 1;
}

/**
 * @brief Net4G_OTA_UpgradeFile
 * @param size 下载文件大小
 * @param offset 下载文件偏移量
 * @note 这里走 thing/file/download
 */
uint8_t Net4G_OTA_UpgradeFile(int size, int offset)
{
    char payload[128];

    if (net4g_state != NET4G_STATE_MQTT_CONNECTED)
    {
        my_printf("[NETTEST] MQTT not connected\r\n");
        return 0;
    }
    memset(payload, 0, sizeof(payload));
    snprintf(payload, sizeof(payload),
            "{\"id\": \"1\",\"params\": {\"fileInfo\":{\"streamId\":%d,\"fileId\":1},\"fileBlock\":{\"size\":%d,\"offset\":%d}}}",
            dev.ota.streamId, size, offset);
    if (!ML307_MQTT_Pub(0, g_mqtt_cfg.topic_ota_download,
                        (uint8_t *)payload, strlen(payload), 1, 1))
    {
        my_printf("[NETTEST] publish fail\r\n");
        return 0;
    }
    my_printf("[NETTEST] publish ok\r\n");
    return 1;

}



/**
 * @brief 是否收到网络测试成功回复
 */
uint8_t Net4G_IsNetTestSucc(void)
{
    return s_net_test_succ;
}

/**
 * @brief 清除网络测试成功标志
 */
void Net4G_ClearNetTestSucc(void)
{
    s_net_test_succ = 0;
}



/**
 * @brief 兼容旧接口：OneNET/阿里云属性上报
 */
void OneNET_Thing_Property_Post(void)
{
    /* 这里按你当前工程实际变量改 */
    Net4G_Publish_Pressure(dev.data.pressure);
}

/**
 * @brief 兼容旧接口：MQTT 心跳
 * @note ML307已配置 pingreq 自动心跳，此处仅做保底检查
 */
void MQTT_Send_Pingreq(void)
{
    /* ML307 已经 AT+MQTTCFG="pingreq",0,120 自动心跳，通常不需要手工发 */
    my_printf("[MQTT] pingreq handled by ML307 keepalive\r\n");
}

/* ========================================================================== */
/*                              联网主流程                                     */
/* ========================================================================== */

/**
 * @brief 建立4G网络+MQTT连接
 * @return 1成功 0失败
 */
uint8_t EstablishNetConnection(void)
{
    int8_t rssi = 0;

    my_printf("[NET4G] start connect...\r\n");

    /* 1. 初始化ML307 */
		ML307_Init();
		FL_DelayMs(200);

    /* 2. 检查SIM/附着/注册 */
    if (!ML307_CheckReady(30000))
    {
        my_printf("[NET4G] network not ready\r\n");
        return 0;
    }

    my_printf("[NET4G] NET READY\r\n");

    /* 3. 查询信号 */
    if (ML307_GetSignal(&rssi))
    {
        my_printf("[NET4G] RSSI = %d dBm\r\n", rssi);
    }

    /* 4. 初始化MQTT配置 */
    Net4G_Init_MQTT_Config();

		/* MQTTCFG 参数 */
		ML307_MQTT_SetPingReq( 0, sys.time.heartbeatInterval );

    /* 5. 连接MQTT */
    if (!ML307_MQTT_Conn(0,
                         g_mqtt_cfg.server_addr,
                         g_mqtt_cfg.server_port,
                         g_mqtt_cfg.client_id,
                         g_mqtt_cfg.username,
                         g_mqtt_cfg.password))
    {
        my_printf("[NET4G] MQTT connect fail\r\n");
        return 0;
    }

    my_printf("[NET4G] MQTT connect success\r\n");

    FL_DelayMs(1000);

    /* 6. 订阅业务Topic */
    if (!Net4G_MQTT_SubscribeAll())
    {
        my_printf("[NET4G] MQTT subscribe fail\r\n");
        return 0;
    }

    FL_DelayMs(300);
    // 设置发布回调
    ML307_SetMQTTPubCallback(Net4G_MQTT_PublishCallback);

    /* 7. 上报OTA版本 */
    Net4G_Publish_OTA_Version("VER_1.0.0");

    Net4G_UpdateStateConnected();

    return 1;
}

/**
 * @brief 4G复位
 */
uint8_t Net4G_Reset(void)
{
    my_printf("[NET4G] reset...\r\n");

    /* 先断MQTT（失败也无所谓） */
    ML307_MQTT_Disconnect(0);
    FL_DelayMs(500);

    /* 硬件电源重启 */
    NET4G_PWR_OFF();
    FL_DelayMs(2000);
    NET4G_PWR_ON();
    FL_DelayMs(5000);

    net4g_state = NET4G_STATE_POWER_OFF;
    return 1;
}

/**
 * @brief 连接成功后状态刷新
 */
static void Net4G_UpdateStateConnected(void)
{
    net4g_state = NET4G_STATE_MQTT_CONNECTED;
    net4g_last_rx_time = sys.time.run_timer;     // 10ms tick
    net4g_last_heartbeat = get_sys_timer();      // ms
    s_signal_tick = sys.time.run_timer;
    s_sensor_tick = sys.time.run_timer;
    s_mqtt_state_tick = sys.time.run_timer;
}

/**
 * @brief 4G任务状态机（主循环里调用）
 */
void Net4G_Task(void)
{
    uint32_t now = sys.time.run_timer;   // 10ms tick
    int8_t rssi = 0;

    /* 先处理ML307 URC */
    ML307_Task();

    switch (net4g_state)
    {
        case NET4G_STATE_POWER_OFF:
        {
            if (now - s_reconnect_tick >= 300)   // 3s
            {
                s_reconnect_tick = now;

                my_printf("[NET4G] POWER_OFF -> try connect\r\n");

                if (EstablishNetConnection())
                {
                    net4g_state = NET4G_STATE_MQTT_CONNECTED;
                }
                else
                {
                    net4g_state = NET4G_STATE_RESETTING;
                }
            }
            break;
        }

        case NET4G_STATE_ERROR:
        case NET4G_STATE_RESETTING:
        {
            if (now - s_reconnect_tick >= 500)   // 5s
            {
                s_reconnect_tick = now;

                my_printf("[NET4G] reconnecting...\r\n");
                Net4G_Reset();

                if (EstablishNetConnection())
                {
                    net4g_state = NET4G_STATE_MQTT_CONNECTED;
                }
                else
                {
                    net4g_state = NET4G_STATE_RESETTING;
                }
            }
            break;
        }

        case NET4G_STATE_MQTT_CONNECTED:
        {
            if (sys.flag.ota_status == OTA_STATUS_DOWNLOADING)
            {
                return;
            }

            /* 1. 定时查询MQTT状态（30秒） */
            if (now - s_mqtt_state_tick >= 3000)   // 3000 * 10ms = 30s
            {
                s_mqtt_state_tick = now;

                if (!ML307_MQTT_GetState(0))
                {
                    my_printf("[NET4G] MQTT disconnected\r\n");
                    net4g_state = NET4G_STATE_RESETTING;
                    break;
                }
            }

            /* 2. 定时查询信号（60秒） */
            if (now - s_signal_tick >= 6000)       // 60s
            {
                s_signal_tick = now;

                if (ML307_GetSignal(&rssi))
                {
                    my_printf("[NET4G] RSSI=%d dBm\r\n", rssi);

                    if (rssi < -105)
                    {
                        my_printf("[NET4G] weak signal\r\n");
                    }
                }
            }

            /* 3. 周期上报传感器 */
            if (now - s_sensor_tick >= (sys.time.sensorInterval * 100))
            {
                /* run_timer 10ms 基准，1秒 = 100 tick */
                s_sensor_tick = now;

                GetPressure();
                FL_DelayMs(50);

                OneNET_Thing_Property_Post();
            }

            /* 4. 掉线检测：3分钟无接收 */
//            if (now - net4g_last_rx_time > 18000)  // 180s = 18000 tick
//            {
//                my_printf("[NET4G] no rx for 3min, resetting...\r\n");
//                net4g_state = NET4G_STATE_RESETTING;
//            }

            break;
        }

        default:
            break;
    }
}

/* ========================================================================== */
/*                         兼容旧接口（空壳/保留）                              */
/* ========================================================================== */

/**
 * @brief 兼容旧接口，保留不使用
 */
uint8_t Net4G_Init(void)
{
    return 1;
}

/**
 * @brief 兼容旧接口，保留不使用
 */
void SwitchSta_Post(char num, char sta)
{
    (void)num;
    (void)sta;
}

/**
 * @brief MQTT下行消息回调（业务层）
 * @note ML307_Task() 只做协议拆包，这里只做业务处理
 */
void Net4G_MQTT_PublishCallback(uint8_t id, const char *topic,
                                const uint8_t *payload, uint16_t len)
{
    (void)id;

    net4g_last_rx_time = sys.time.run_timer;

    if (topic == NULL || payload == NULL || len == 0)
    {
        my_printf("[MQTT] callback received empty data\r\n");
        return;
    }

    my_printf("[MQTT] topic : %s\r\n", topic);
    my_printf("[MQTT] payload len = %d\r\n", len);

    /* =========================================================
     * 1) 属性上报回复：网络测试成功判定
     * ========================================================= */
    if (strcmp(topic, g_mqtt_cfg.topic_prop_post_reply) == 0)
    {
        /* 注意：这里 payload 是纯JSON字符串，可直接做字符串搜索 */
        if (strstr((const char *)payload, "\"code\":200") != NULL)
        {
            my_printf("[NETTEST] property post reply success\r\n");
        }
        return;
    }

    /* =========================================================
     * 2) 属性设置下发
     * ========================================================= */
    if (strcmp(topic, g_mqtt_cfg.topic_prop_set) == 0)
    {
        my_printf("[MQTT] property/set received\r\n");
        return;
    }

    /* =========================================================
     * 3) OTA升级通知
     * Topic: /ota/device/upgrade/{pk}/{dn}
     *
     * payload 示例：
     * {"code":"1000","data":{"size":32916,"streamId":27212,"sign":"...","dProtocol":"mqtt",
     * "version":"VER_1.0.1","signMethod":"Md5","streamFileId":1,"md5":"..."},"id":...,"message":"success"}
     * ========================================================= */
    if (strcmp(topic, g_mqtt_cfg.topic_ota_upgrade) == 0)
    {
        char json_buf[512] = {0};

        sys.flag.ota_status = OTA_STATUS_DOWNLOADING ; //更新：OTA升级状态 正在下载

        my_printf("[MQTT] ota upgrade received\r\n");

        /* 这里是纯JSON，先拷贝成可打印字符串 */
        {
            uint16_t copy_len = len;
            if (copy_len >= sizeof(json_buf))
                copy_len = sizeof(json_buf) - 1;

            memcpy(json_buf, payload, copy_len);
            json_buf[copy_len] = '\0';
        }

        my_printf("[OTA] upgrade json:\r\n%s\r\n", json_buf);

        /*
         * 注意：
         * 你的旧 sscanf 太“死板”，字段顺序一变就失败。
         * 这里改成“关键字段分别查找”的方式，更稳。
         */

        {
            char *p;
            int size = 0;
            int streamId = 0;
            int streamFileId = 0;

            /* 解析 size */
            p = strstr(json_buf, "\"size\":");
            if (p)
            {
                sscanf(p, "\"size\":%d", &size);
                dev.ota.streamSize = size;
            }

            /* 解析 streamId */
            p = strstr(json_buf, "\"streamId\":");
            if (p)
            {
                sscanf(p, "\"streamId\":%d", &streamId);
                dev.ota.streamId = streamId;
            }

            /* 解析 streamFileId（建议保存） */
            p = strstr(json_buf, "\"streamFileId\":");
            if (p)
            {
                sscanf(p, "\"streamFileId\":%d", &streamFileId);
                /* 如果你结构体里有这个字段就保存，没有就忽略 */
                /* dev.ota.streamFileId = streamFileId; */
            }

            /* 解析 version */
            p = strstr(json_buf, "\"version\":\"");
            if (p)
            {
                p += strlen("\"version\":\"");
                memset(dev.ota.NewVer, 0, sizeof(dev.ota.NewVer));

                {
                    uint16_t i = 0;
                    while (*p && *p != '\"' && i < (sizeof(dev.ota.NewVer) - 1))
                    {
                        dev.ota.NewVer[i++] = *p++;
                    }
                    dev.ota.NewVer[i] = '\0';
                }
            }

            if (dev.ota.streamSize <= 0 || dev.ota.streamId <= 0)
            {
                my_printf("[OTA] parse upgrade info failed\r\n");
                return;
            }

            my_printf("[OTA] OTA firmware size : %d\r\n", dev.ota.streamSize);
            my_printf("[OTA] OTA streamId      : %d\r\n", dev.ota.streamId);
            my_printf("[OTA] OTA streamFileId  : %d\r\n", streamFileId);
            my_printf("[OTA] OTA version       : %s\r\n", dev.ota.NewVer);

            /* 设置OTA状态 */
            dev.status.comm_status |= OTA_UPGRADEING;

            /* 擦除OTA区 */
            W25Qxx_BlockErase_Multiple_64K(ADDR_OTA, SIZE_OTA);

            /* 计算总包数 */
            if (dev.ota.streamSize % 256 == 0)
            {
                dev.ota.streamCounter = dev.ota.streamSize / 256;
            }
            else
            {
                dev.ota.streamCounter = (dev.ota.streamSize / 256) + 1;
            }

            dev.ota.down_num = 1;       /* 当前下载第1包 */
            dev.ota.cur_downlen = 256;  /* 默认先请求256字节 */

            my_printf("[OTA] total blocks = %d\r\n", dev.ota.streamCounter);
            my_printf("[OTA] request block #%d, len=%d, offset=%d\r\n",
                      dev.ota.down_num,
                      dev.ota.cur_downlen,
                      (dev.ota.down_num - 1) * 256);

            /* 请求第一包 */
            Net4G_OTA_UpgradeFile(dev.ota.cur_downlen, (dev.ota.down_num - 1) * 256);
        }

        return;
    }

    /* =========================================================
     * 4) OTA下载回复
     * Topic: /sys/{pk}/{dn}/thing/file/download_reply
     *
     * payload格式：
     *   JSON头 + 二进制分片
     *   {"code":200,"data":{"bOffset":0,"fileLength":32916,"bSize":256},"id":"1","message":"success"} + 256字节bin
     * ========================================================= */
    if (strcmp(topic, g_mqtt_cfg.topic_ota_download_reply) == 0)
    {
        uint16_t json_len = 0;
        int bOffset = 0;
        int fileLength = 0;
        int bSize = 0;

        const uint8_t *ota_bin = NULL;
        uint16_t ota_bin_len = 0;

        my_printf("[OTA] >>> receive OTA download reply\r\n");

        /* 4.1 找 JSON 结束位置（外层JSON完整闭合） */
        {
            int brace = 0;
            uint16_t i;

            for (i = 0; i < len; i++)
            {
                if (payload[i] == '{')
                {
                    brace++;
                }
                else if (payload[i] == '}')
                {
                    brace--;
                    if (brace == 0)
                    {
                        json_len = i + 1; /* 包含最后一个 '}' */
                        break;
                    }
                }
            }
        }

        if (json_len == 0)
        {
            my_printf("[OTA] ERROR: JSON header not found\r\n");
            sys.flag.ota_status = OTA_STATUS_IDLE; //更新：OTA升级状态 空闲
            dev.status.comm_status &= ~OTA_UPGRADEING; // 清除升级中标志

            return;
        }

        /* 4.2 解析 JSON 头 */
        {
            char json_buf[256] = {0};
            uint16_t copy_len = json_len;

            if (copy_len >= sizeof(json_buf))
                copy_len = sizeof(json_buf) - 1;

            memcpy(json_buf, payload, copy_len);
            json_buf[copy_len] = '\0';//最后一个字符为0

            my_printf("[OTA] JSON Header:\r\n%s\r\n", json_buf);

            /* 推荐用关键字段搜索，避免字段顺序变化导致失败 */
            {
                char *p;

                p = strstr(json_buf, "\"bOffset\":");
                if (p) sscanf(p, "\"bOffset\":%d", &bOffset);

                p = strstr(json_buf, "\"fileLength\":");
                if (p) sscanf(p, "\"fileLength\":%d", &fileLength);

                p = strstr(json_buf, "\"bSize\":");
                if (p) sscanf(p, "\"bSize\":%d", &bSize);
            }

            my_printf("[OTA] bOffset=%d, fileLength=%d, bSize=%d\r\n",
                      bOffset, fileLength, bSize);
        }

        /* 4.3 JSON后面就是二进制
        * 注意：
        * ML307串口URC末尾可能带 \r\n (0D 0A)，不能直接用 (len - json_len) 作为最终写入长度
        * OTA固件真实长度必须优先以云端返回的 bSize 为准
        */
        ota_bin = payload + json_len;

        /* 先算“原始剩余长度”——仅用于调试 */
        ota_bin_len = len - json_len;

        my_printf("[OTA] raw ota_bin_len = %d\r\n", ota_bin_len);

        /* 优先使用 bSize 作为真正固件长度 */
        if (bSize > 0)
        {
            if (ota_bin_len < (uint16_t)bSize)
            {
                my_printf("[OTA] ERROR: raw ota_bin_len(%d) < bSize(%d)\r\n",
                        ota_bin_len, bSize);
                return;
            }

            /* 真正用于写Flash的长度，必须等于 bSize */
            ota_bin_len = (uint16_t)bSize;
        }
        else
        {
            /* 理论上不应进入，保险处理 */
            my_printf("[OTA] WARN: bSize invalid, fallback use raw len\r\n");

            /* 如果末尾是 \r\n，则去掉 */
            if (ota_bin_len >= 2 &&
                ota_bin[ota_bin_len - 2] == 0x0D &&
                ota_bin[ota_bin_len - 1] == 0x0A)
            {
                ota_bin_len -= 2;
                my_printf("[OTA] trim tail CRLF, final ota_bin_len = %d\r\n", ota_bin_len);
            }
        }

        my_printf("[OTA] final ota_bin_len = %d\r\n", ota_bin_len);

        /* 4.4 打印前64字节调试 */
        {
            uint16_t i;
            uint16_t print_len = ota_bin_len ;//(ota_bin_len > 64) ? 64 : ota_bin_len;

            my_printf("[OTA] BIN HEX first %d bytes:\r\n", print_len);

            for (i = 0; i < print_len; i++)
            {
                my_printf("%02X ", ota_bin[i]);
                if ((i + 1) % 16 == 0 || i == print_len - 1)
                {
                    my_printf("\r\n");
                }
            }
        }
        sys.flag.ota_status = OTA_STATUS_DOWNLOADING ; //更新：OTA升级状态 正在下载
        /* 4.5 写入外部Flash（按偏移写，最规范） */
        if (ota_bin_len > 0)
        {
            W25Qxx_Write( ADDR_OTA + W25QXX_PAGE_SIZE * (dev.ota.down_num - 1) ,  (uint8_t *)ota_bin , ota_bin_len);//写入数据长度错误
            my_printf("[OTA] flash write ok, addr=0x%08X, len=%d\r\n",
                      (unsigned int)(ADDR_OTA + bOffset), ota_bin_len);
        }
        else
        {
            my_printf("[OTA] ERROR: ota_bin_len = 0\r\n");
            return;
        }

        /* 4.6 继续请求下一包 / 或完成 */
        dev.ota.down_num++;

        if (dev.ota.down_num < dev.ota.streamCounter)
        {
            /* 中间包：固定256字节 */
            dev.ota.cur_downlen = 256;

            my_printf("[OTA] request next block #%d, len=%d, offset=%d\r\n",
                      dev.ota.down_num,
                      dev.ota.cur_downlen,
                      (dev.ota.down_num - 1) * 256);

            Net4G_OTA_UpgradeFile(dev.ota.cur_downlen, (dev.ota.down_num - 1) * 256);
        }
        else if (dev.ota.down_num == dev.ota.streamCounter)
        {
            /* 最后一包 */
            if (dev.ota.streamSize % 256 == 0)
            {
                dev.ota.cur_downlen = 256;
            }
            else
            {
                dev.ota.cur_downlen = dev.ota.streamSize % 256;
            }

            my_printf("[OTA] request last block #%d, len=%d, offset=%d\r\n",
                      dev.ota.down_num,
                      dev.ota.cur_downlen,
                      (dev.ota.down_num - 1) * 256);

            Net4G_OTA_UpgradeFile(dev.ota.cur_downlen, (dev.ota.down_num - 1) * 256);
        }
        else
        {
            /* 全部下载完成 */
            my_printf("[OTA] download finished\r\n");
            sys.flag.ota_status = OTA_STATUS_IDLE ; //更新：OTA升级状态 空闲
            memset(flash_factory_info.ota_info.version , 0 , sizeof( flash_factory_info.ota_info.version ));//清空FLASH存储的版本号
            memcpy(flash_factory_info.ota_info.version, dev.ota.NewVer , strlen(dev.ota.NewVer));//存储新版本号
            flash_factory_info.ota_info.ota_magic = OTA_SET_MAGIC;      //设置OTA升级设置魔数
            flash_factory_info.ota_info.data_len = dev.ota.streamSize;  //数据长度

            // 使用 Update 函数写入（安全原地更新）
            W25Qxx_Update(
                ADDR_FACTORY_INFO,
                (const uint8_t *)&flash_factory_info,
                sizeof(FlashFactoryInfoStruct)
            );

            FL_DelayMs(500);
            NVIC_SystemReset();
        }

        return;
    }

    /* =========================================================
     * 5) 其他topic
     * ========================================================= */
    my_printf("[MQTT] unhandled topic\r\n");
}



/*

		if(strstr((char *)AliyunMQTT.cmdbuff,SUBTOPIC5))
		{
			my_printf(">>>OTA Upgrade!!!\r\n");
			if(sscanf((char *)AliyunMQTT.cmdbuff,"/ota/device/upgrade/a1iJnTeDRmd/D001{\"code\":\"1000\",\"data\":{\"size\":%d,\"streamId\":%d,\"sign\":\"%*32s\",\"dProtocol\":\"mqtt\",\"version\":\"%26s\",\"signMethod\":\"Md5\",\"streamFileId\":1,\"md5\":\"%*32s\"},\"id\":%*d,\"message\":\"success\"}",
						&AliyunMQTT.streamSize , &AliyunMQTT.streamId , AliyunMQTT.OTA_NewVer )==3)
			{
				my_printf(">>>OTA firmware size:%d\r\n",AliyunMQTT.streamSize);
				my_printf(">>>OTA firmware ID:%d\r\n",AliyunMQTT.streamId);
				my_printf(">>>OTA firmware ver num:%s\r\n",AliyunMQTT.OTA_NewVer);
				FlagSta_MQTT_COMMUNT |= OTA_EVENT_FLAG;	//Mark the current status bit: OTA_EVENT_FLAG
				BSP_FM25Q64_BlockErase64KB(SPI_FLASH_64KB_NUM10);	//Erase the 10th block; This is APP0

				if(AliyunMQTT.streamSize%256 == 0)
				{
					AliyunMQTT.streamCounter = AliyunMQTT.streamSize/256;
				}
				else
				{
					AliyunMQTT.streamCounter = (AliyunMQTT.streamSize/256) + 1;
				}
				AliyunMQTT.OTA_num = 1;	// 标记当前下载的是第几次数据了
				AliyunMQTT.downlen = 256;// 每次下载的字节数
				Down_OTA_UpgradeFile(AliyunMQTT.downlen , (AliyunMQTT.OTA_num -1)*256 );
			}else{
				my_printf("提取OTA下载命令错误\r\n");
			}
		}

		if(strstr((char *)AliyunMQTT.cmdbuff,"/sys/a1iJnTeDRmd/D001/thing/file/download_reply"))
			{
				BSP_FM25Q64_FlashWrite((SPI_FLASH_64KB_NUM10 * SPI_FLASH_BLOCKSIZE + SPI_FLASH_PAGESIZE*(AliyunMQTT.OTA_num-1)) , &data[datalen-AliyunMQTT.downlen-2], SPI_FLASH_PAGESIZE );    //保存本次下载的256字节到NORFLASH
				AliyunMQTT.OTA_num ++;                                                        //当前下载次数+1
				if(AliyunMQTT.OTA_num < AliyunMQTT.streamCounter){                            //如果小于总下载次数，进入if
					AliyunMQTT.downlen = 256;                                               //记录本次下载量
					Down_OTA_UpgradeFile(AliyunMQTT.downlen,(AliyunMQTT.OTA_num - 1)*256);  //发送下载数据
				}else if(AliyunMQTT.OTA_num == AliyunMQTT.streamCounter)					//如果等于总下载次数，进入if，说明是最后一次下载
				{
					if(AliyunMQTT.streamSize%256 == 0){                                     //判断固件大小是否是256的整数倍，是的话进入if
						AliyunMQTT.downlen = 256;                                           //记录本次下载量
						Down_OTA_UpgradeFile(AliyunMQTT.downlen,(AliyunMQTT.OTA_num - 1)*256);      //发送下载数据
					}else{                                                                  //判断固件大小是否是256的整数倍，不是的话进入else
						AliyunMQTT.downlen = AliyunMQTT.streamSize % 256;                   //记录本次下载量
						Down_OTA_UpgradeFile(AliyunMQTT.downlen,(AliyunMQTT.OTA_num - 1)*256);          //发送下载数据
					}
				}else{                                                                       //如果大于总下载次数，进入else，说明下载完毕
					my_printf("OTA下载完毕\r\n");                                            //串口发送数据
					memset(OTA_Info.OTA_Ver,0,32);                                           //清除版本号缓冲区
					memcpy(OTA_Info.OTA_Ver,AliyunMQTT.OTA_NewVer,26);                     //拷贝版本号数据
					OTA_Info.file_Size[0] = AliyunMQTT.streamSize;                           //记录固件大小
					OTA_Info.ota_flag = OTA_SET_FLAG;                                        //设置标志位变量
					OTA_Write_Info();                                                   	 //保存到NOR FLASH
					BSP_DelayMs(500);
					NVIC_SystemReset();                                                      //重启回B区更新
				}
		}



*/
