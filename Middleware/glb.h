#ifndef _GLB_H
#define _GLB_H

#include "bsp.h"
#include "bt_work.h"
#include "net4g_work.h"
#include "linked_list.h"
#include "display.h"
#include "mqtt.h"
#include "sleep.h"          // 新增
// #include "cJSON.h"
// #include "dev_token.h"
// #include "dev_cardmgr.h"

// 调试打印开关
# define DEBUG 1


#define ARR_SE_SIZE 10  // 定义数组se结构体的大小

// 定义链表se结构体
typedef struct
{
    uint8_t *start;
    uint8_t *end;
}pSE_Struct;


typedef struct
{
uint16_t    counter;                       //计数
uint8_t     state;                          //状态
pSE_Struct  ptr_se_arr[ARR_SE_SIZE];     //se指针对
pSE_Struct  *ptr_in;                     //入队指针
pSE_Struct  *ptr_out;                    //出队指针
pSE_Struct  *ptr_end;                    //指向队列尾指针
}pSE_Linked_Struct;






/************PUBLIC FUNCTION************/
void SysData_Init(void);
void SysBaseTimerFun(void);
void Sys_RunLedFlicker(void);
void TaskRoll(void);

void bsp_init(void);
void debug_bsp_init(void);
void variable_init(void);


uint8_t findStr(const char* dest, const char* src, uint16_t retry_cn);

extern uint32_t get_sys_timer(void);


/************debug*************/

#define debug_rxbuf_size    1024 * 2
#define debug_txbuf_size    1024
#define debug_rx_maxsize    256
#define debug_tx_ptrNum     10
#define debug_rx_ptrNum     10

extern pSE_Linked_Struct debug_tx;
extern pSE_Linked_Struct debug_rx;
extern uint8_t debug_rxbuff[debug_rxbuf_size];
extern uint8_t debug_txbuff[debug_txbuf_size];


/* LCD *****************************************/
// 显示缓冲区
extern uint32_t lcd_disp_buf[6];




// 符号位定义（低16位对应 0~15）
#define SYM_BIT_MAX      (1U << 0)
#define SYM_BIT_kPa      (1U << 1)
#define SYM_BIT_PSI      (1U << 2)
#define SYM_BIT_kgf_cm2  (1U << 3)
#define SYM_BIT_m        (1U << 4)
#define SYM_BIT_Bar      (1U << 5)
#define SYM_BIT_M        (1U << 6)
#define SYM_BIT_Pa       (1U << 7)
#define SYM_BIT_USB      (1U << 8)
#define SYM_BIT_MIN      (1U << 9)
#define SYM_BIT_m_S32    (1U << 10)
#define SYM_BIT_mH2O     (1U << 11)
#define SYM_BIT_mmHg     (1U << 12)
#define SYM_BIT_inH2O    (1U << 13)
#define SYM_BIT_inHg     (1U << 14)
#define SYM_BIT_Torr     (1U << 15)








/* DEV STRUCT ***************************************/

/**
 * @brief ALIYUN物联网平台信息
*/

//MQTT连接  AT+MQTTCONN=0,"iot-06z00jo9nm0qmqp.mqtt.iothub.aliyuncs.com",1883,"k1y95eQaJBn.D001|securemode=2,signmethod=hmacsha256,timestamp=1773996455894|","D001&k1y95eQaJBn","fad0a2eb970bdabe8fd636cca631a9b86fb5e738b937712665edfc0fc99398cb"\r\n
//分片下载topic      /sys/k1y95eQaJBn/D001/thing/file/download_reply
//                   /ota/device/inform/k1y95eQaJBn/D001
//数据上报post        "/sys/k1y95eQaJBn/D001/thing/event/property/post"

/*
{"clientId":"k1y95eQaJBn.D001|securemode=2,signmethod=hmacsha256,timestamp=1774001484475|",
"username":"D001&k1y95eQaJBn",
"mqttHostUrl":"iot-06z00jo9nm0qmqp.mqtt.iothub.aliyuncs.com",
"passwd":"c01e235b56eb34686390b86d3eca7ed129960301cffda3705de8e70d0182b35f",
"port":1883}



*/



//测试用
#define ALIYUN_IP      "iot-06z00jo9nm0qmqp.mqtt.iothub.aliyuncs.com\0"        // IP地址
#define ALIYUN_PORT    1883                      // 端口号
//设备证书(三元信息)
#define PRODUCT_KEY     "k1y95eQaJBn"                       //产品ID
#define DEVICE_SECRET   "fff8c50752829aae574c59a0ef97b676"  //设备密钥
#define DEVICE_NAME     "D001"                               //设备名称
//mqtt连接参数
#define CLIENT_ID       "k1y95eQaJBn.D001|securemode=2,signmethod=hmacsha256,timestamp=1773996455894|"          // 客户端ID
#define USER_NAME       "D001&k1y95eQaJBn"                                                                      // 用户名
#define PASSWORD        "fad0a2eb970bdabe8fd636cca631a9b86fb5e738b937712665edfc0fc99398cb"                      // 密码




#define FLASH_MAGIC 0x55AA55AA  //Flash魔数固定值
/* OTA param  */
#define OTA_OVER_MAGIC 0x0A0A00AA    //OTA 升级完成魔数
#define OTA_SET_MAGIC 0xCBCBCBCB     //OTA 升级设置魔数


//4KB
typedef struct
{
    uint32_t ota_magic;       //OTA魔数
    char version[32];         //版本号
    uint16_t data_len;        //数据长度

}OtaInfoStruct;
//
typedef struct
{
    uint32_t flash_magic;     //Flash魔数
    uint32_t hardware_version; //硬件版本号
    uint32_t software_version; //软件版本号

}BoardInfoStruct;


typedef struct
{
    OtaInfoStruct ota_info;   //OTA信息
    BoardInfoStruct board_info; //板级信息

}FlashFactoryInfoStruct;

extern FlashFactoryInfoStruct flash_factory_info;




/**
 * @brief 设备状态结构体
 *
*/
typedef enum {
    SENSOR_INTERFACE_I2C = 0,
    SENSOR_INTERFACE_VOLTAGE,
    SENSOR_INTERFACE_CURRENT,
    SENSOR_INTERFACE_RS485,
    SENSOR_INTERFACE_NONE
} SensorInterfaceType;

typedef enum {
    POWER_SUPPLY_INTERNAL = 0,  // 内部供电（电池）
    POWER_SUPPLY_EXTERNAL       // 外部供电
} PowerSupplyType;

typedef enum {
    ALARM_RISK_NONE = 0,        // 无风险
    ALARM_RISK_LOW,             // 低报警
    ALARM_RISK_HIGH             // 高报警
} AlarmRiskLevel;

typedef enum {
    ALARM_SWITCH_OFF = 0,       // 关闭
    ALARM_SWITCH_ON             // 打开
} AlarmSwitch;

typedef enum {
		OFF = 0 ,
    NOT_OFF
}ONOFF_STATE;

typedef enum {
    MQTT_DISCONNECT = 1<<0,     // MQTT断开连接
    MQTT_CONNECT = 1<<1,         // MQTT连接
    OTA_UPGRADEING = 1<<2,      // OTA升级中
    OTA_UPGRADE = 1<<3          // OTA升级完成


}Connect_STATE;


typedef struct {
    //接入状态
    ONOFF_STATE internal_bat;      // 电池接入：1-接入，0-未接入
    ONOFF_STATE external_pwr;      // 外部供电接入：1-接入，0-未接入
    ONOFF_STATE pressure_sensor;   // 压力传感器接入：1-接入，0-未接入
    ONOFF_STATE level_sensor;      // 液位传感器接入：1-接入，0-未接入
    // 可以扩展其他传感器的接入状态
    ONOFF_STATE temperature_sensor; // 温度传感器接入：1-接入，0-未接入

    //供电状态
    ONOFF_STATE bt_pwr;               // 蓝牙供电状态：1-供电，0-未供电
    ONOFF_STATE net4G_pwr;               // 4G网络供电状态：1-供电，0-未供电
    ONOFF_STATE sensor_pwr;           // 传感器供电状态：1-供电，0-未供电
    ONOFF_STATE lcd_bl_pwr;               // LCD背光供电状态：1-供电，0-未供电

    //设备通信状态
    uint8_t comm_status;            //Connect_STATE


} StatusStruct;  // STA: 状态


typedef struct {
    float pressure;                 // 压力值 (MPa)
    float temperature;              // 温度值 (°C)
    uint8_t battery_level;            // 电量百分比 (0-100)
    // 可以扩展其他数据，如湿度、电压等
} DataStruct;  // DATA: 数据

typedef struct {
    uint8_t low_battery_alarm;      // 低电量报警：1-触发，0-未触发
    uint8_t signal_quality_alarm;   // 信号质量差报警：1-触发，0-未触发
    uint8_t upload_error_alarm;     // 上传数据问题报警：1-触发，0-未触发
    uint8_t comm_fault_alarm;       // 4G通讯故障报警：1-触发，0-未触发
    AlarmRiskLevel range_alarm;     // 量程报警：无/低/高
    AlarmSwitch battery_alarm_switch; // 电量报警开关：开/关
    AlarmSwitch sensor_alarm_switch; // 传感器报警开关：开/关
    // 可以扩展其他报警类型
} AlarmStruct;  // 报警

typedef struct {
    int signal_strength;            // 4G网络信号强度 (dBm)
    float current_battery;          // 当前电量百分比 (0-100)
    uint8_t platform_connected;     // 客户平台连接状态：1-连接，0-断开
    uint8_t alarm_status;           // 报警状态：1-异常，0-正常
    uint8_t bluetooth_status;       // 蓝牙状态：1-正常，0-异常
    uint32_t bluetooth_connections; // 蓝牙连接次数
    uint32_t runtime_days;          // 运行时长（天）
    uint32_t upload_count;          // 上发总数
    PowerSupplyType power_supply;   // 供电方式：内部/外部
} RealTimeStatusStruct;

typedef struct {
    float pressure_value;           // 实时压力值 (MPa)
    float fluctuation_alarm;        // 波动报警值
    float alarm_lower_limit;        // 报警下限
    float alarm_upper_limit;        // 报警上限
    uint32_t collection_interval;   // 传感器采集间隔（秒）
    float calibration_offset;       // 传感器校准线性偏移量
} RealTimeDataStruct;

typedef struct {
    char device_id[11];             // 设备编号：10位（字母+数字）+ \0
    char device_category[11];       // 设备品类：10位（文字+字母+数字）+ \0
    char message_type[20];          // 报文类型（字符串）
    char latitude_longitude[50];    // 经纬度字符串，如 "34.0522, -118.2437"
} SimulationStruct;

typedef struct {
    int streamId;               // 流ID
    char NewVer[32];            // 新版本号
    int streamSize;             // 固件总大小
    uint16_t streamCounter;     //需要下载的总次数
	uint16_t  cur_downlen;		//OTA升级时，每次下载的大小
	uint16_t  down_num;         //OTA升级时，保存当前下载到第几次数据了
} OTAUpgradeStruct;

typedef struct {
    //设备三元信息
    char product_key[32];       // 产品ID
    char device_name[32];       // 设备名称
    char device_secret[128];    // 设备密钥

    //MQTT连接参数
    char client_id[128];        // 客户端ID
    char username[128];         // 用户名
    char password[128];         // 密码

    uint32_t unix_timestamp;    // UNIX时间戳

    uint8_t server_addr[64];    //服务器地址
    uint16_t  server_port;	//服务器端口号

    char imei[16];              // IMEI：15位数字 + \0
    char iccid[21];             // ICCID：20位 + \0
} CommConfigStruct;

typedef struct {
    uint32_t record_interval;       // 记录间隔（秒）：1-600
    uint32_t upload_interval;       // 上发间隔（分）：10-1440
    SensorInterfaceType sensor_interface; // 传感器接口类型
    float sensor_range_min;         // 传感器量程最小值 (e.g., 0 MPa)
    float sensor_range_max;         // 传感器量程最大值 (e.g., 5 MPa or 10 MPa)
} BasicConfigStruct;

typedef struct {
    char software_version[32];      // 软件版本号
    char hardware_version[32];      // 硬件版本号
    char comm_method[20];           // 通讯方式，如 "4G"
    uint32_t update_time;           // 更新时间（Unix timestamp）
} ReadOnlyAttributesStruct;

typedef struct {
    StatusStruct status;            // 设备状态
    DataStruct data;                // 传感器数据
    AlarmStruct alarm;              // 报警信息
    RealTimeStatusStruct realtime_status; // 实时状态
    RealTimeDataStruct realtime_data; // 实时数据
    SimulationStruct simulation;    // 仿真相关
    CommConfigStruct comm_config;   // 通讯配置
    OTAUpgradeStruct ota;           // OTA升级相关
    BasicConfigStruct basic_config; // 基本配置
    ReadOnlyAttributesStruct attributes; // 只读属性

    // 诊断功能相关（可以扩展为位标志或字符串描述）
    uint8_t battery_low_diag;       // 电池供电不足诊断：1-有问题，0-正常
    uint8_t signal_poor_diag;       // 信号质量差诊断
    uint8_t upload_issue_diag;      // 上传数据问题诊断
    uint8_t comm_fault_diag;        // 4G通讯故障诊断

    // 配置操作标志（用于触发操作，如复位、自检等）
    uint8_t battery_reset_flag;     // 电池更换复位：1-触发，0-无
    uint8_t self_check_flag;        // 自检：1-触发，0-无
    uint8_t clear_zero_flag;        // 清零：1-触发，0-无

    // 其他扩展字段
    uint8_t high_permission;        // 高级权限标志：1-有权限配置接口类型等，0-无
}DevStruct;  // DEV_STRUCT: 整体设备结构

extern DevStruct dev;


#define OTA_STATUS_IDLE        0   // 空闲
#define OTA_STATUS_DOWNLOADING 1   // 正在下载


/* System Struct ***************************************/
/**
 * @brief Parameter
*/
#define SECONDUNIT 100  // 秒单位(100ms->1s)


typedef struct
{
    uint8_t sw;   // 调试开关
    uint8_t sensor_log_sw;   // 传感器数据日志开关


}DebugStruct;

typedef struct
{
    uint32_t run_timer;      // 系统时间计数器
    uint32_t exVoltageInterval; // 外部电压采集间隔（秒）
    uint32_t batVoltageInterval; // 电池电压采集间隔（秒
    uint32_t sensorInterval; // 传感器数据采集间隔（秒）
    uint32_t heartbeatInterval; // 心跳包发送间隔（秒）范围60-65535
    uint32_t last_heartbeat; // 上次心跳时间（秒）
    uint32_t last_rx_data; // 上次接收数据时间（用于检测掉线）

}SysTimeStruct;

typedef struct
{
		uint8_t init_comple;
        uint8_t ota_status; //OTA升级状态
}FlagStruct;

typedef struct
{
    DebugStruct debug;
    SysTimeStruct time;
	FlagStruct flag;

}SystemStruct;

extern SystemStruct sys;





/* 4G Net Variable definition **************************************************/
#define NET4G_UART_TX_BUFF_SIZE 1024*2
#define NET4G_UART_RX_BUFF_SIZE 1024*2
#define NET4G_UART_RXMAXSIZE    512


extern uint8_t net4g_tx_buff[NET4G_UART_TX_BUFF_SIZE];
extern uint8_t net4g_rx_buff[NET4G_UART_RX_BUFF_SIZE];

extern pSE_Linked_Struct net4g_rx;
extern pSE_Linked_Struct net4g_tx;


/* bt uart Variable definition **************************************************/
#define BT_UART_RX_BUFF_SIZE 1024       // bt uart 接收缓存区大小
#define BT_UART_TX_BUFF_SIZE 1024       // bt uart 发送缓存区大小
#define BT_UART_RXMAXSIZE    128

extern uint8_t bt_rx_buff[BT_UART_RX_BUFF_SIZE];
extern uint8_t bt_tx_buff[BT_UART_TX_BUFF_SIZE];

extern pSE_Linked_Struct bt_rx;
extern pSE_Linked_Struct bt_tx;


/**
 * @brief 系统进入深度睡眠模式
 * @note 配置 PMU 进入深度睡眠，btn_up EXTI 唤醒
 */
void System_Sleep(void);

/**
 * @brief 系统从睡眠唤醒后的初始化（可选，根据需要调用）
 */
void System_Wakeup_Init(void);




#endif
