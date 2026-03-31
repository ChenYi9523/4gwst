#ifndef __NET4G_WORK_H__
#define __NET4G_WORK_H__

#include "glb.h"

typedef enum
{
    NET4G_STATE_POWER_OFF = 0,
    NET4G_STATE_POWER_ON,
    NET4G_STATE_SIM_READY,
    NET4G_STATE_NET_ATTACHED,
    NET4G_STATE_NET_REGISTERED,
    NET4G_STATE_SERVER_CONNECTED,
    NET4G_STATE_TCP_CONNECTED,
    NET4G_STATE_MQTT_CONNECTING,
    NET4G_STATE_MQTT_CONNECTED,
    NET4G_STATE_ERROR,
    NET4G_STATE_RESETTING
} Net4G_State_t;

extern Net4G_State_t net4g_state;

extern uint32_t net4g_last_heartbeat;
extern uint32_t net4g_heartbeat_interval;
extern uint32_t net4g_last_rx_time;

// MQTT配置
typedef struct
{
    char server_addr[128];
    uint16_t server_port;

    char client_id[160];
    char username[64];
    char password[128];

    char topic_prop_set[128];
    char topic_ota_download[128];
    char topic_ota_download_reply[128];
    char topic_ota_inform[128];
    char topic_ota_upgrade[128];
    char topic_prop_post[128];
    char topic_prop_post_reply[128];   // 新增：属性上报回复topic
} ML307_MQTT_Config_t;

extern ML307_MQTT_Config_t g_mqtt_cfg;

/* 兼容旧工程接口 */
void Net4G_TxRx_queue_Init(void);
void Net4G_Tx_StringgToDma(const char *format, ...);
void Net4G_Rx_Queue_InputData(uint8_t *pdata, uint16_t len);
void Net4G_Tx_Queue_InputData(uint8_t *pdata, uint16_t len);
void event_uart0_txdata_handle(void);
void event_uart0_rxdata_handle(void);

uint8_t Net4G_Init(void);
uint8_t Net4G_Reset(void);

void Net4G_Init_MQTT_Config(void);
uint8_t EstablishNetConnection(void);
void Net4G_Task(void);

// 业务发布
uint8_t Net4G_OTA_UpgradeFile(int size, int offset);
uint8_t Net4G_Publish_OTA_Version(const char *version);
uint8_t Net4G_Publish_Property(float pressure, float temperature);
uint8_t Net4G_Publish_Pressure(float pressure);

// 新增：网络测试
uint8_t Net4G_Publish_TestPacket(void);
uint8_t Net4G_IsNetTestSucc(void);
void Net4G_ClearNetTestSucc(void);

void Net4G_MQTT_PublishCallback(uint8_t id, const char *topic,
                                const uint8_t *payload, uint16_t len);

#endif
