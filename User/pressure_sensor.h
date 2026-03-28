#ifndef __PRESSURE_SENSOR_H__
#define __PRESSURE_SENSOR_H__

#include "bsp.h"

/* 压力传感器 I2C 7bit 地址 */
#define DEVICE_ADDR     0x6D

/* 采样寄存器定义 */
#define SENSOR_REG_STATUS          0x02
#define SENSOR_REG_PRESSURE_MSB    0x06
#define SENSOR_REG_TEMPERATURE_MSB 0x09
#define SENSOR_REG_CMD             0x30

#define SENSOR_CMD_SINGLE_CONVERT  0x01

/* 量程/标定参数 */
#define SENSOR_K                   3115.34f
#define SENSOR_B                   -310.13f

/* 时序参数 */
#define SENSOR_POWER_ON_DELAY_MS   3U
#define SENSOR_CONVERT_DELAY_MS    5U
#define SENSOR_READY_TIMEOUT_MS    50U

/* 错误码 */
typedef enum
{
    SENSOR_OK = 0,
    SENSOR_ERR_NULL = 1,
    SENSOR_ERR_CMD_WRITE = 2,
    SENSOR_ERR_READY_READ = 3,
    SENSOR_ERR_READY_TIMEOUT = 4,
    SENSOR_ERR_PRESSURE_READ = 5,
    SENSOR_ERR_TEMPERATURE_READ = 6
} SensorStatus_t;

typedef struct
{
    uint8_t  status_reg;
    uint8_t  pressure_raw[3];
    uint8_t  temperature_raw[3];
    int32_t  pressure_code;
    int32_t  temperature_code;
    float    pressure_kpa;
    float    temperature_c;
} SensorSample_t;

/* 旧接口保留 */
uint8_t I2C_Master(void);

/* 主接口 */
void GetPressure(void);

/* 新增辅助接口 */
uint8_t Sensor_ReadOnce(SensorSample_t *sample);
uint8_t Sensor_TriggerSingleConversion(void);
uint8_t Sensor_WaitReady(uint8_t *status_reg);
float Sensor_ConvertPressureKPa(const uint8_t raw[3]);
float Sensor_ConvertTemperatureC(const uint8_t raw[3]);

#endif
