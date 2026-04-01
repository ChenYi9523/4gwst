
#include "bsp_w25qxx.h"
#include "bsp_net4g.h"
#include "net4g_work.h"
#include "ml307.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static uint8_t rx_buf[ML307_RX_BUF_SIZE];
static uint16_t rx_idx = 0;

static ML307_RecvCb recv_cb = NULL;
static ML307_MQTT_PubCb mqtt_pub_cb = NULL;

ML307_State_t ML307_CurrentState = ML307_STATE_IDLE;

static void clear_rx_buf(void)
{
    rx_idx = 0;
    memset(rx_buf, 0, sizeof(rx_buf));
}

/**
 * @brief 等待指定字符串出现
 * @note  expect="" 或 NULL 时，默认等 OK
 */
static bool wait_response(const char *expect, uint32_t timeout_ms)
{
    uint32_t start = get_sys_timer();

    while ((get_sys_timer() - start) < timeout_ms)
    {
        if (rx_idx > 0)
        {
            // 先判断明确错误
            if (strstr((char *)rx_buf, "ERROR") || strstr((char *)rx_buf, "+CME ERROR"))
            {
                return false;
            }

            if (expect && expect[0] != '\0')
            {
                if (strstr((char *)rx_buf, expect))
                {
                    return true;
                }
            }
            else
            {
                if (strstr((char *)rx_buf, "OK"))
                {
                    return true;
                }
            }
        }

        FL_DelayMs(10);
    }

    return false;
}

// 只等OK（AT命令受理）
static bool send_at_ok_only(const char *cmd, uint32_t timeout)
{
    clear_rx_buf();
    my_printf("[4G TX]:cmd is\t%s\r\n len is %d.\r\n", (uint8_t *)cmd, strlen(cmd));
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));
    return wait_response("OK", timeout);
}

// 底层 AT 发送
static bool send_at(const char *cmd, const char *expect, uint32_t timeout)
{
    clear_rx_buf();
    my_printf("[4G TX]:cmd is\t%s\r\n len is %d.\r\n", (uint8_t *)cmd, strlen(cmd));
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));
    return wait_response(expect, timeout);
}

// 接收数据：串口DMA/中断收到后调用（追加式！）
void ML307_ReceiveData(uint8_t *pdata, uint16_t len)
{
    if (len == 0) return;

    // 缓冲区不足则清空重来（简单稳定）
    if ((uint32_t)rx_idx + len >= ML307_RX_BUF_SIZE)
    {
        rx_idx = 0;
        memset(rx_buf, 0, sizeof(rx_buf));
    }

    memcpy(&rx_buf[rx_idx], pdata, len);
    rx_idx += len;

    if (rx_idx >= ML307_RX_BUF_SIZE)
    {
        rx_idx = ML307_RX_BUF_SIZE - 1;
    }

    rx_buf[rx_idx] = '\0';

    my_printf("[4G RX][%d bytes]\r\n", rx_idx);
}

// ==================== 初始化 ====================
void ML307_Init(void)
{
    uint8_t ok = 0;
    int i;

    // 先尝试 AT
    for (i = 0; i < 10; i++)
    {
        if (send_at("AT\r\n", "OK", 1000))
        {
            my_printf("[ml307] AT OK\r\n");
            ok = 1;
            break;
        }
        FL_DelayMs(200);
    }

    if (!ok)
    {
        my_printf("[ml307] AT NO RESP\r\n");
    }

    // 关闭回显
    for (i = 0; i < 3; i++)
    {
        if (send_at("ATE0\r\n", "OK", 1000))
        {
            my_printf("[ml307] ATE0 OK\r\n");
            break;
        }
        FL_DelayMs(100);
    }
}

// ====================== 检查模组就绪 ======================
bool ML307_CheckReady(uint32_t timeout_ms)
{
    uint32_t start = get_sys_timer();

    while ((get_sys_timer() - start) < timeout_ms)
    {
        // SIM Ready
        if (!send_at("AT+CPIN?\r\n", "+CPIN: READY", 2000))
        {
            FL_DelayMs(500);
            continue;
        }

        // 数据附着
        if (!send_at("AT+CGATT?\r\n", "+CGATT: 1", 3000))
        {
            FL_DelayMs(500);
            continue;
        }

        // 注册状态（兼容 0,1 / 0,5）
        clear_rx_buf();
        dma_uart0_tx((uint8_t *)"AT+CEREG?\r\n", strlen("AT+CEREG?\r\n"));
        if (wait_response("+CEREG:", 3000))
        {
            if (strstr((char *)rx_buf, "+CEREG: 0,1") ||
                strstr((char *)rx_buf, "+CEREG: 0,5") ||
                strstr((char *)rx_buf, "+CEREG: 1,1") ||
                strstr((char *)rx_buf, "+CEREG: 1,5"))
            {
                ML307_CurrentState = ML307_STATE_READY;
                my_printf("[ml307] NET READY\r\n");
                return true;
            }
        }

        FL_DelayMs(500);
    }

    return false;
}

// ==================== 信号查询 ====================
bool ML307_GetSignal(int8_t *rssi)
{
    int csq = 99;
    char *p;

    if (rssi == NULL) return false;

    clear_rx_buf();
    dma_uart0_tx((uint8_t *)"AT+CSQ\r\n", strlen("AT+CSQ\r\n"));

    if (!wait_response("+CSQ:", 3000))
    {
        return false;
    }

    p = strstr((char *)rx_buf, "+CSQ:");
    if (!p) return false;

    if (sscanf(p, "+CSQ: %d", &csq) != 1)
    {
        return false;
    }

    if (csq == 99)
    {
        *rssi = -127;
        return true;
    }

    *rssi = (int8_t)(-113 + 2 * csq);
    return true;
}

// ==================== TCP/UDP（保留） ====================
bool ML307_TCP_Open(uint8_t id, const char *type, const char *addr, uint16_t port)
{
    char cmd[128];

    snprintf(cmd, sizeof(cmd), "AT+MIPCLOSE=%d\r\n", id);
    send_at(cmd, "", 1000);

    snprintf(cmd, sizeof(cmd), "AT+MIPOPEN=%d,\"%s\",\"%s\",%d\r\n", id, type, addr, port);
    return send_at(cmd, "OK", 15000);
}

bool ML307_TCP_Close(uint8_t id)
{
    char cmd[32];
    snprintf(cmd, sizeof(cmd), "AT+MIPCLOSE=%d\r\n", id);
    return send_at(cmd, "", 1000);
}

bool ML307_TCP_Send(uint8_t id, const uint8_t *data, uint16_t len)
{
    char cmd[32];
    uint32_t start;

    snprintf(cmd, sizeof(cmd), "AT+MIPSEND=%d,%d\r\n", id, len);

    clear_rx_buf();
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));

    start = get_sys_timer();
    while ((get_sys_timer() - start) < 2000)
    {
        if (strstr((char *)rx_buf, ">"))
        {
            dma_uart0_tx((uint8_t *)data, len);
            return true;
        }
        FL_DelayMs(10);
    }

    return false;
}

bool ML307_GetState(uint8_t id, char *state_buf)
{
    char cmd[32];

    (void)state_buf;

    snprintf(cmd, sizeof(cmd), "AT+MIPSTATE=%d\r\n", id);
    clear_rx_buf();
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));

    return wait_response("OK", 3000);
}

// ==================== MQTT ====================

bool ML307_MQTT_SetPingReq(uint8_t id, uint16_t keepalive_s)
{
    char cmd[64];

    snprintf(cmd, sizeof(cmd), "AT+MQTTCFG=\"pingreq\",%d,%d\r\n", id, keepalive_s);
    return send_at(cmd, "OK", 3000);
}

bool ML307_MQTT_Disconnect(uint8_t id)
{
    char cmd[32];

    snprintf(cmd, sizeof(cmd), "AT+MQTTDISC=%d\r\n", id);

    // 断开时如果本来就没连接，可能返回 +CME ERROR: 601，不算致命
    clear_rx_buf();
//    my_printf(">>>>>temp:cmd is\t%s\r\n len is %d.\r\n", (uint8_t *)cmd, strlen(cmd));
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));

    // 有 OK 则成功；没 OK 但有 601 也视为可接受
    if (wait_response("OK", 1000))
    {
        return true;
    }

    if (strstr((char *)rx_buf, "+CME ERROR: 601"))
    {
        return true;
    }

    return false;
}


/**
 * @brief MQTT连接
 * @note 必须：先等 OK，再等 +MQTTURC: "conn",0,0
 */
bool ML307_MQTT_Conn(uint8_t id, const char *server, uint16_t port,
                     const char *clientid, const char *user, const char *pass)
{
    char cmd[384];

    ML307_MQTT_Disconnect(id);
    FL_DelayMs(200);

    clear_rx_buf();

    snprintf(cmd, sizeof(cmd),
             "AT+MQTTCONN=%d,\"%s\",%d,\"%s\",\"%s\",\"%s\"\r\n",
             id, server, port, clientid, user, pass);

    // 1) AT 命令受理
    if (!send_at_ok_only(cmd, 5000))
    {
        my_printf("[MQTT] MQTTCONN no OK\r\n");
        return false;
    }

    my_printf("[MQTT] MQTTCONN AT OK, wait conn urc...\r\n");

    // 2) 真正连接成功：等 URC
    if (!wait_response("+MQTTURC: \"conn\",0,0", 15000))
    {
        my_printf("[MQTT] wait conn urc timeout/fail, rsp=%s\r\n", rx_buf);
        ML307_CurrentState = ML307_STATE_DISCONNECTED;
        return false;
    }

    ML307_CurrentState = ML307_STATE_MQTT_CONNECTED;
    my_printf("[MQTT] MQTT connected success\r\n");
    return true;
}

/**
 * @brief 订阅
 * @note 必须：先等 OK，再等 suback
 */
bool ML307_MQTT_Sub(uint8_t id, const char *topic, uint8_t qos)
{
    char cmd[256];

    clear_rx_buf();

    snprintf(cmd, sizeof(cmd), "AT+MQTTSUB=%d,\"%s\",%d\r\n", id, topic, qos);

    my_printf("[4G TX]:cmd is\t%s\r\n len is %d.\r\n", (uint8_t *)cmd, strlen(cmd));
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));

    // 1) 先等 OK
    if (!wait_response("OK", 5000))
    {
        my_printf("[MQTT] sub no OK, rsp=%s\r\n", rx_buf);
        return false;
    }

    // 2) 再等 suback
    if (!wait_response("+MQTTURC: \"suback\"", 5000))
    {
        my_printf("[MQTT] suback timeout, rsp=%s\r\n", rx_buf);
        return false;
    }

    my_printf("[MQTT] sub success: %s\r\n", topic);
    return true;
}

/**
 * @brief 发布（兼容你当前固件格式）
 * @note 格式：AT+MQTTPUB=0,"topic",1,1,0,0,"payload"
 */
bool ML307_MQTT_Pub(uint8_t id, const char *topic, const uint8_t *payload,
                    uint16_t len, uint8_t qos, uint8_t retain)
{
    char cmd[1024];

    clear_rx_buf();

    snprintf(cmd, sizeof(cmd),
             "AT+MQTTPUB=%d,\"%s\",%d,%d,0,0,\"%.*s\"\r\n",
             id, topic, qos, retain, len, (const char *)payload);

    my_printf("[4G TX]:cmd is\t%s\r\n len is %d.\r\n", (uint8_t *)cmd, strlen(cmd));
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));

    // 1) 先等 OK
    if (!wait_response("OK", 5000))
    {
        my_printf("[MQTT] pub no OK, rsp=%s\r\n", rx_buf);
        return false;
    }

    // 2) QoS1 等 puback
    if (qos == 1)
    {
        if (!wait_response("+MQTTURC: \"puback\"", 5000))
        {
            my_printf("[MQTT] puback timeout, rsp=%s\r\n", rx_buf);
            return false;
        }
    }

    my_printf("[MQTT] pub success: %s\r\n", topic);
    return true;
}

bool ML307_MQTT_GetState(uint8_t id)
{
    char cmd[32];

    snprintf(cmd, sizeof(cmd), "AT+MQTTSTATE=%d\r\n", id);

    clear_rx_buf();
//    my_printf(">>>>>temp:cmd is\t%s\r\n len is %d.\r\n", (uint8_t *)cmd, strlen(cmd));
    dma_uart0_tx((uint8_t *)cmd, strlen(cmd));

    if (!wait_response("OK", 3000))
    {
        return false;
    }

    my_printf("[MQTT] state rsp: %s\r\n", rx_buf);
    return true;
}

// ==================== URC处理 ====================
void ML307_Task(void)
{
    if (rx_idx == 0)
        return;

    /* 只处理 MQTT publish URC */
    char *urc = strstr((char *)rx_buf, "+MQTTURC: \"publish\"");
    if (urc)
    {
        int connect_id = 0;
        int qos = 0;
        int topic_len = 0;
        int payload_len = 0;
        int payload_total_len = 0;

        char *p = urc;
        char *topic_start;
        char *topic_end;
        uint8_t *payload = NULL;

        char topic[128] = {0};

        net4g_last_rx_time = sys.time.run_timer;

        my_printf("[ML307_Task] >>> MQTT PUBLISH URC detected\r\n");

        /*
         * URC格式（你实测）：
         * +MQTTURC: "publish",0,0,"/topic/xxx",353,353,<payload...>
         *
         * 解析思路：
         * 1) 找到 topic 起始双引号
         * 2) 找到 topic 结束双引号
         * 3) 解析 topic 后面的 ,payload_len,payload_total_len,
         * 4) 后面的原始字节就是 payload（可能包含0x00）
         */

        /* 1) 找第1个逗号后：connect_id */
        p = strchr(p, ',');
        if (p == NULL) goto parse_fail;
        p++;
        connect_id = atoi(p);

        /* 2) 找第2个逗号后：qos */
        p = strchr(p, ',');
        if (p == NULL) goto parse_fail;
        p++;
        qos = atoi(p);

        /* 3) 找 topic 起始双引号 */
        topic_start = strchr(p, '\"');
        if (topic_start == NULL) goto parse_fail;
        topic_start++;

        /* 4) 找 topic 结束双引号 */
        topic_end = strchr(topic_start, '\"');
        if (topic_end == NULL) goto parse_fail;

        topic_len = (int)(topic_end - topic_start);
        if (topic_len <= 0 || topic_len >= (int)sizeof(topic))
        {
            my_printf("[ML307_Task] topic len invalid: %d\r\n", topic_len);
            goto parse_fail;
        }

        memcpy(topic, topic_start, topic_len);
        topic[topic_len] = '\0';

        /* 5) 解析 topic 后面的 ,payload_len,payload_total_len, */
        p = topic_end + 1;   /* 此时应指向 ',' */

        if (*p != ',') goto parse_fail;
        p++;
        payload_len = atoi(p);

        /* 找到 payload_len 后面的逗号 */
        p = strchr(p, ',');
        if (p == NULL) goto parse_fail;
        p++;
        payload_total_len = atoi(p);

        /* 找到 payload_total_len 后面的逗号 */
        p = strchr(p, ',');
        if (p == NULL) goto parse_fail;
        p++;   /* 理论上 p 现在就是 payload 起始地址 */

        payload = (uint8_t *)p;

        /*
         * 关键修复：
         * ML307 的 publish URC 在某些场景下，payload 前可能会带 0x00 / \r / \n / 空格
         * 这里在协议层统一剥离，业务层永远收到干净payload
         */
        while (payload_len > 0)
        {
            if (*payload == 0x00 || *payload == '\r' || *payload == '\n' || *payload == ' ')
            {
                payload++;
                payload_len--;
            }
            else
            {
                break;
            }
        }

        if (payload_len <= 0)
        {
            my_printf("[ML307_Task] payload empty after trim\r\n");
            clear_rx_buf();
            return;
        }

        my_printf("[ML307_Task] connect_id=%d, qos=%d\r\n", connect_id, qos);
        my_printf("[ML307_Task] topic=%s\r\n", topic);
        my_printf("[ML307_Task] payload_len=%d, payload_total_len=%d\r\n",
                  payload_len, payload_total_len);
        my_printf("[ML307_Task] payload first byte = 0x%02X\r\n", payload[0]);

        /*
         * 重要：
         * rx_buf 里可能是二进制，不能打印成字符串
         * 这里直接按 payload_len 交给业务层
         */
        if (mqtt_pub_cb)
        {
            mqtt_pub_cb((uint8_t)connect_id, topic, payload, (uint16_t)payload_len);
        }

        clear_rx_buf();
        return;

parse_fail:
        my_printf("[ML307_Task] MQTT publish parse failed\r\n");
        clear_rx_buf();
        return;
    }

    // ==================== 其他URC保持不变 ====================
    if (strstr((char *)rx_buf, "+MQTTURC: \"disconnect\"") ||
        strstr((char *)rx_buf, "+MQTTURC: \"disc\"") ||
        strstr((char *)rx_buf, "MQTT CLOSED") ||
        strstr((char *)rx_buf, "+MIPURC: \"disconn\""))
    {
        ML307_CurrentState = ML307_STATE_DISCONNECTED;
        net4g_state = NET4G_STATE_RESETTING;
        my_printf("[ml307] MQTT disconnected URC\r\n");
        clear_rx_buf();
        return;
    }

    if (strstr((char *)rx_buf, "+MIPURC: \"rtcp\"") || strstr((char *)rx_buf, "+MIPURC: \"rudp\""))
    {
        net4g_last_rx_time = sys.time.run_timer;
        if (recv_cb) recv_cb(0, rx_buf, rx_idx);
        clear_rx_buf();
        return;
    }
}

void ML307_SetRecvCallback(ML307_RecvCb cb)
{
    recv_cb = cb;
}


void ML307_SetMQTTPubCallback(ML307_MQTT_PubCb cb)
{
    mqtt_pub_cb = cb;
}
