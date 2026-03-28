#include "pressure_sensor.h"

static int32_t Sensor_Raw24ToSigned(const uint8_t raw[3])
{
    int32_t code;

    code = ((int32_t)raw[0] << 16) |
           ((int32_t)raw[1] << 8)  |
           ((int32_t)raw[2]);

    /* 原代码使用的是 > (1<<23) 的判定，我这里改成更标准的 24bit 补码符号扩展 */
    if ((code & 0x00800000L) != 0)
    {
        code |= (int32_t)0xFF000000L;
    }

    return code;
}

float Sensor_ConvertPressureKPa(const uint8_t raw[3])
{
    int32_t code;
    float norm_p;

    code = Sensor_Raw24ToSigned(raw);
    norm_p = (float)code / 8388608.0f;   /* 2^23 */

    return (SENSOR_K * norm_p + SENSOR_B);
}

float Sensor_ConvertTemperatureC(const uint8_t raw[3])
{
    int32_t code;

    code = Sensor_Raw24ToSigned(raw);
    return ((float)code / 65536.0f) + 25.0f;  /* 2^16 */
}

uint8_t Sensor_TriggerSingleConversion(void)
{
    if (I2C_Write_Register(SENSOR_REG_CMD, SENSOR_CMD_SINGLE_CONVERT) != 0U)
    {
        return SENSOR_ERR_CMD_WRITE;
    }

    return SENSOR_OK;
}

uint8_t Sensor_WaitReady(uint8_t *status_reg)
{
    uint8_t reg_val = 0;
    uint8_t i;
    uint8_t ret;

    if (status_reg == NULL)
    {
        return SENSOR_ERR_NULL;
    }

    for (i = 0; i < SENSOR_READY_TIMEOUT_MS; i++)
    {
        ret = I2C_Read_Register(SENSOR_REG_STATUS, &reg_val);
        if (ret != 0U)
        {
            return SENSOR_ERR_READY_READ;
        }

        if ((reg_val & 0x01U) != 0U)
        {
            *status_reg = reg_val;
            return SENSOR_OK;
        }

        FL_DelayMs(1);
    }

    *status_reg = reg_val;
    return SENSOR_ERR_READY_TIMEOUT;
}

uint8_t Sensor_ReadOnce(SensorSample_t *sample)
{
    uint8_t ret;

    if (sample == NULL)
    {
        return SENSOR_ERR_NULL;
    }

    memset(sample, 0, sizeof(SensorSample_t));

    /* 1. 上电后保护延时 */
    FL_DelayMs(SENSOR_POWER_ON_DELAY_MS);

    /* 2. 触发单次转换 */
    ret = Sensor_TriggerSingleConversion();
    if (ret != SENSOR_OK)
    {
        return ret;
    }

    /* 3. 等待转换完成 */
    FL_DelayMs(SENSOR_CONVERT_DELAY_MS);

    /* 4. 轮询 ready */
    ret = Sensor_WaitReady(&sample->status_reg);
    if (ret != SENSOR_OK)
    {
        return ret;
    }

		/* 5. 读压力 3 字节 */
		if (I2C_Read_Multi_Bytes(SENSOR_REG_PRESSURE_MSB, sample->pressure_raw, 3) != 0U){
				return SENSOR_ERR_PRESSURE_READ;
		}
		/* 6. 读温度 3 字节 */
		if (I2C_Read_Multi_Bytes(SENSOR_REG_TEMPERATURE_MSB, sample->temperature_raw, 3) != 0U){
				return SENSOR_ERR_TEMPERATURE_READ;
		}

    /* 7. 换算 */
    sample->pressure_code = Sensor_Raw24ToSigned(sample->pressure_raw);
    sample->temperature_code = Sensor_Raw24ToSigned(sample->temperature_raw);
    sample->pressure_kpa = Sensor_ConvertPressureKPa(sample->pressure_raw);
    sample->temperature_c = Sensor_ConvertTemperatureC(sample->temperature_raw);

    return SENSOR_OK;
}

/* 旧接口保留：兼容你现有工程里对 I2C_Master 的调用 */
uint8_t I2C_Master(void)
{
    SensorSample_t sample;
    uint8_t ret;

    ret = Sensor_ReadOnce(&sample);
    if (ret != SENSOR_OK)
    {
        return ret;
    }

    dev.data.pressure = sample.pressure_kpa;
    dev.data.temperature = sample.temperature_c;

    return SENSOR_OK;
}

/**
 * @brief 获取压力传感器数据
 */
void GetPressure(void)
{
    uint8_t result;
    static uint32_t last_time = 0;
    static uint8_t fail_count = 0;

    /* 原代码这里按 collection_interval * 100 做节流 */
    if ((sys.time.run_timer - last_time) < (dev.realtime_data.collection_interval * 100U))
    {
        return;
    }

    last_time = sys.time.run_timer;

    result = I2C_Master();

    if (result == SENSOR_OK)
    {
        fail_count = 0;

        if (sys.debug.sensor_log_sw != 0U)
        {
            my_printf("[SENSOR] Pressure: %.2f kPa, Temp: %.2f C\r\n",
                      dev.data.pressure,
                      dev.data.temperature);
        }
    }
    else
    {
        if (fail_count < 255U)
        {
            fail_count++;
        }

        if (sys.debug.sensor_log_sw != 0U)
        {
            my_printf("[SENSOR] read fail, code=%u, fail_count=%u\r\n",
                      result,
                      fail_count);
        }

        /* 给后续诊断留钩子：
           连续 10 次失败可在这里做
           1) BSP_Sensor_Init();
           2) ScanI2C();
           3) 记录设备离线状态
        */
        if (fail_count >= 10U)
        {
            /* 先保守处理：仅重新初始化一次 I2C/供电层 */
            BSP_Sensor_Init();
            fail_count = 0;

            if (sys.debug.sensor_log_sw != 0U)
            {
                my_printf("[SENSOR] re-init sensor bus done\r\n");
            }
        }
    }
}
