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
            if (now - net4g_last_rx_time > 18000)  // 180s = 18000 tick
            {
                my_printf("[NET4G] no rx for 3min, resetting...\r\n");
                net4g_state = NET4G_STATE_RESETTING;
            }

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
 * @brief MQTT消息回调（如 ml307.c 有解析到 topic/payload，可转发到这里）
 */
void Net4G_MQTT_PublishCallback(uint8_t id, const char *topic,
                                const uint8_t *payload, uint16_t len)
{
		(void)id;

		net4g_last_rx_time = sys.time.run_timer;

		if (topic == NULL || payload == NULL || len == 0) {
			my_printf("[MQTT] callback received empty data\r\n");
			return;
		}

		my_printf("[MQTT] topic : %s\r\n", topic);
		my_printf("[MQTT] payload[%d]: %.*s\r\n\r\n", len, len, (const char*)payload);


    /* 1) 属性上报回复：网络测试成功判定 */
    if (strcmp(topic, g_mqtt_cfg.topic_prop_post_reply) == 0)
    {
        /* 你的串口助手实测回复里包含 "code":200 */
        if (strstr((const char *)payload, "\"code\":200") != NULL)
        {
            if (s_net_test_wait_reply)
            {
                s_net_test_wait_reply = 0;
                s_net_test_succ = 1;
                my_printf("[NETTEST] reply success\r\n");
            }
        }
        return;
    }

    /* 2) 属性设置下发 */
    if (strcmp(topic, g_mqtt_cfg.topic_prop_set) == 0)
    {
        my_printf("[MQTT] property/set received\r\n");
        return;
    }

    /* 3) OTA下载回复 */
    if(strcmp(topic, g_mqtt_cfg.topic_ota_upgrade) == 0)
    {
        my_printf("[MQTT] ota upgrade received\r\n");
        if(sscanf((char *)payload ,"{\"code\":\"1000\",\"data\":{\"size\":%d,\"streamId\":%d,\"sign\":\"%*32s\",\"dProtocol\":\"mqtt\",\"version\":\"%9s\",\"signMethod\":\"Md5\",\"streamFileId\":1,\"md5\":\"%*32s\"},\"id\":%*d,\"message\":\"success\"}",
					&dev.ota.streamSize, &dev.ota.streamId, dev.ota.NewVer ) == 3 )
        {
            my_printf("[OTA] OTA firmware size:%d\r\n",dev.ota.streamSize);
            my_printf("[OTA] OTA firmware ID:%d\r\n",dev.ota.streamId);
            my_printf("[OTA] OTA firmware ver num:%s\r\n",dev.ota.NewVer);
            dev.status.comm_status |= OTA_UPGRADEING;   //OTA升级中
            W25Qxx_BlockErase_Multiple_64K(ADDR_OTA,SIZE_OTA);//擦除OTA区域
            if( dev.ota.streamSize%256 == 0 )
            {
                dev.ota.streamCounter = dev.ota.streamSize/256;
            }
            else
            {
                dev.ota.streamCounter = (dev.ota.streamSize/256) + 1;
            }
            dev.ota.down_num = 1;	// 标记当前下载的是第几次数据了
            dev.ota.cur_downlen = 256;// 每次下载的字节数
            Net4G_OTA_UpgradeFile(dev.ota.cur_downlen , (dev.ota.down_num -1)*256 );//要下载的数据和大小
        }
        else
        {
            my_printf("[OTA] OTA cmd failed\r\n");
        }
        return;
    }
    // 4) OTA下载
    if(strcmp(topic, g_mqtt_cfg.topic_ota_download_reply) == 0)
    {
        //将下载的数据写入到外部FLASH
       // W25Qxx_Write(ADDR_OTA + W25QXX_PAGE_SIZE * (dev.ota.down_num - 1), payload, W25QXX_PAGE_SIZE );
       // BSP_FM25Q64_FlashWrite((SPI_FLASH_64KB_NUM10 * SPI_FLASH_BLOCKSIZE + SPI_FLASH_PAGESIZE*(AliyunMQTT.OTA_num-1)) , &data[datalen-AliyunMQTT.downlen-2], SPI_FLASH_PAGESIZE );    //保存本次下载的256字节到NORFLASH
			uint16_t payload_len = len;   // 本次收到的 payload 长度（即当前分片大小）

			my_printf("[OTA Download] payload_len = %d\r\n", payload_len);

			if (payload == NULL || payload_len == 0) {
					my_printf("[OTA] payload empty!\r\n");
					return;
			}

			my_printf("[OTA] Full payload HEX (%d bytes):\r\n", payload_len);

			for (uint16_t i = 0; i < payload_len; i++) 
			{
					my_printf("%02X ", payload[i]);

					if ((i + 1) % 16 == 0 || i == payload_len - 1) {   // 最后一行也换行
							my_printf("\r\n");
					}
			}
    }
}

//void Net4G_MQTT_PublishCallback(uint8_t id, const char *topic,
//                                const uint8_t *payload, uint16_t len)
//{
//    (void)id;

//    net4g_last_rx_time = sys.time.run_timer;

//    my_printf("[MQTT] topic: %s\r\n", topic ? topic : "NULL");
//    my_printf("[MQTT] payload[%d]: %.*s\r\n", len, len, payload ? (const char *)payload : "");

//    if (topic == NULL || payload == NULL)
//    {
//        return;
//    }

//    /* 1) 属性上报回复：网络测试成功判定 */
//    if (strcmp(topic, g_mqtt_cfg.topic_prop_post_reply) == 0)
//    {
//        /* 你的串口助手实测回复里包含 "code":200 */
//        if (strstr((const char *)payload, "\"code\":200") != NULL)
//        {
//            if (s_net_test_wait_reply)
//            {
//                s_net_test_wait_reply = 0;
//                s_net_test_succ = 1;
//                my_printf("[NETTEST] reply success\r\n");
//            }
//        }
//        return;
//    }

//    /* 2) 属性设置下发 */
//    if (strcmp(topic, g_mqtt_cfg.topic_prop_set) == 0)
//    {
//        my_printf("[MQTT] property/set received\r\n");
//        return;
//    }

//    /* 3) OTA下载回复 */
//    if(strcmp(topic, g_mqtt_cfg.topic_ota_upgrade) == 0)
//    {
//        my_printf("[MQTT] ota upgrade received\r\n");
//        if(sscanf((char *)payload ,"{\"code\":\"1000\",\"data\":{\"size\":%d,\"streamId\":%d,\"sign\":\"%*32s\",\"dProtocol\":\"mqtt\",\"version\":\"%26s\",\"signMethod\":\"Md5\",\"streamFileId\":1,\"md5\":\"%*32s\"},\"id\":%*d,\"message\":\"success\"}",
//					&dev.ota.streamSize, &dev.ota.streamId, dev.ota.NewVer ) == 3 )
//        {
//            my_printf("[OTA] OTA firmware size:%d\r\n",dev.ota.streamSize);
//            my_printf("[OTA] OTA firmware ID:%d\r\n",dev.ota.streamId);
//            my_printf("[OTA] OTA firmware ver num:%s\r\n",dev.ota.NewVer);
//            dev.status.comm_status |= OTA_UPGRADEING;   //OTA升级中
//            W25Qxx_BlockErase_Multiple_64K(ADDR_OTA,SIZE_OTA);//擦除OTA区域
//            if( dev.ota.streamSize%256 == 0 )
//            {
//                dev.ota.streamCounter = dev.ota.streamSize/256;
//            }
//            else
//            {
//                dev.ota.streamCounter = (dev.ota.streamSize/256) + 1;
//            }
//            dev.ota.down_num = 1;	// 标记当前下载的是第几次数据了
//            dev.ota.cur_downlen = 256;// 每次下载的字节数
//            Net4G_OTA_UpgradeFile(dev.ota.cur_downlen , (dev.ota.down_num -1)*256 );//要下载的数据和大小
//        }
//        else
//        {
//            my_printf("[OTA] OTA cmd failed\r\n");
//        }
//        return;
//    }
//    // 4) OTA下载
//    if(strcmp(topic, g_mqtt_cfg.topic_ota_download_reply) == 0)
//    {
//        //将下载的数据写入到外部FLASH
//       // W25Qxx_Write(ADDR_OTA + W25QXX_PAGE_SIZE * (dev.ota.down_num - 1), payload, W25QXX_PAGE_SIZE );
//       // BSP_FM25Q64_FlashWrite((SPI_FLASH_64KB_NUM10 * SPI_FLASH_BLOCKSIZE + SPI_FLASH_PAGESIZE*(AliyunMQTT.OTA_num-1)) , &data[datalen-AliyunMQTT.downlen-2], SPI_FLASH_PAGESIZE );    //保存本次下载的256字节到NORFLASH
//    uint16_t payload_len = len;   // 本次收到的 payload 长度（即当前分片大小）

//    my_printf("[OTA Download] payload_len = %d\r\n", payload_len);

//    if (payload == NULL || payload_len == 0) {
//        my_printf("[OTA] payload empty!\r\n");
//        return;
//    }

//    my_printf("[OTA] Full payload HEX (%d bytes):\r\n", payload_len);

//    for (uint16_t i = 0; i < payload_len; i++) 
//		{
//        my_printf("%02X ", payload[i]);

//        if ((i + 1) % 16 == 0 || i == payload_len - 1) {   // 最后一行也换行
//            my_printf("\r\n");
//        }
//    }
//    }
//}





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
