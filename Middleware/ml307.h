#ifndef __ML307_H__
#define __ML307_H__

#include <stdint.h>
#include <stdbool.h>

#define ML307_MAX_SOCKET    6
#define ML307_RX_BUF_SIZE   2048

// ml307连接状态
typedef enum {
    ML307_STATE_IDLE = 0,
    ML307_STATE_READY,
    ML307_STATE_MQTT_CONNECTING,
    ML307_STATE_MQTT_CONNECTED,
    ML307_STATE_DISCONNECTED,
} ML307_State_t;

// 接收回调（TCP/UDP 数据到达）
typedef void (*ML307_RecvCb)(uint8_t socket_id, const uint8_t *data, uint16_t len);

// MQTT 接收回调
typedef void (*ML307_MQTT_PubCb)(uint8_t socket_id, const char *topic, const uint8_t *payload, uint16_t len);

extern ML307_State_t ML307_CurrentState;

// 基础
void ML307_Init(void);
bool ML307_CheckReady(uint32_t timeout_ms);
bool ML307_GetSignal(int8_t *rssi);

// TCP/UDP（保留，不作为主链路）
bool ML307_TCP_Open(uint8_t id, const char *type, const char *addr, uint16_t port);
bool ML307_TCP_Close(uint8_t id);
bool ML307_TCP_Send(uint8_t id, const uint8_t *data, uint16_t len);
bool ML307_GetState(uint8_t id, char *state_buf);

// MQTT（AT模式）
bool ML307_MQTT_SetPingReq(uint8_t id, uint16_t keepalive_s);
bool ML307_MQTT_Conn(uint8_t id, const char *server, uint16_t port,
                     const char *clientid, const char *user, const char *pass);
bool ML307_MQTT_Disconnect(uint8_t id);
bool ML307_MQTT_Sub(uint8_t id, const char *topic, uint8_t qos);
bool ML307_MQTT_Pub(uint8_t id, const char *topic, const uint8_t *payload,
                    uint16_t len, uint8_t qos, uint8_t retain);
bool ML307_MQTT_GetState(uint8_t id);

// 任务处理（必须在主循环调用）
void ML307_Task(void);

// 设置回调
void ML307_SetRecvCallback(ML307_RecvCb cb);
void ML307_SetMQTTPubCallback(ML307_MQTT_PubCb cb);

// 串口收到数据后必须调用
void ML307_ReceiveData(uint8_t *pdata, uint16_t len);

#endif
