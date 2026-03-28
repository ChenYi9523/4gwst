#include "pressure_sensor.h"
#include "bsp_i2c.h"

#define I2CREAD     1U
#define I2CWRITE    0U

#define STARTBIT    0U
#define RESTARTBIT  1U
#define STOPBIT     2U

static uint8_t I2C_Send_Bit(uint8_t bit_def);
static uint8_t I2C_Send_Byte(uint8_t x_byte);
static uint8_t I2C_Receive_Byte(uint8_t *x_byte);
static void    I2C_Bus_ResetFlags(void);
static uint8_t I2C_Write_RegAddr(uint8_t reg);
static uint8_t I2C_Start_Read(uint8_t reg);
static uint8_t I2C_Stop_Safe(void);

/**
 * @brief 初始化传感器供电控制引脚
 */
static void BSP_SCV_Init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.pin = SENSOR_CV_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(SENSOR_CV_PORT, &GPIO_InitStruct);

    FL_GPIO_ResetOutputPin(SENSOR_CV_PORT, SENSOR_CV_PIN);
}

/**
 * @brief 初始化 I2C 接口
 */
static void BSP_I2C_Init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    FL_I2C_MasterMode_InitTypeDef I2C_InitStruct = {0};

    /* SCL */
    GPIO_InitStruct.pin = SENSOR_SCL_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_DIGITAL;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(SENSOR_SCL_PORT, &GPIO_InitStruct);

    /* SDA */
    GPIO_InitStruct.pin = SENSOR_SDA_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_DIGITAL;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(SENSOR_SDA_PORT, &GPIO_InitStruct);

    I2C_InitStruct.clockSource = FL_CMU_I2C_CLK_SOURCE_RCHF;
    I2C_InitStruct.baudRate = 100000;

    FL_I2C_MasterMode_Init(I2C, &I2C_InitStruct);
    I2C_Bus_ResetFlags();
}

/**
 * @brief I2C 初始化
 */
void BSP_Sensor_Init(void)
{
    BSP_SCV_Init();
    BSP_I2C_Init();
}

static void I2C_Bus_ResetFlags(void)
{
    FL_I2C_Master_ClearFlag_TXComplete(I2C);
    FL_I2C_Master_ClearFlag_RXComplete(I2C);
    FL_I2C_Master_ClearFlag_NACK(I2C);
}


static uint8_t I2C_Stop_Safe(void)
{
    (void)I2C_Send_Bit(STOPBIT);
    return 0;
}

/**
 * @brief 发送起始/重启/停止位
 */
static uint8_t I2C_Send_Bit(uint8_t bit_def)
{
    uint32_t counter = 0;
    uint32_t flag = 0;

    switch (bit_def)
    {
        case STARTBIT:
            FL_I2C_Master_EnableI2CStart(I2C);
            do
            {
                flag = FL_I2C_Master_IsActiveFlag_Start(I2C);
                counter++;
            } while ((flag != 0x01U) && (counter < I2C_TIMEOUT));
            break;

        case RESTARTBIT:
            FL_I2C_Master_EnableI2CRestart(I2C);
            do
            {
                flag = FL_I2C_Master_IsActiveFlag_Start(I2C);
                counter++;
            } while ((flag != 0x01U) && (counter < I2C_TIMEOUT));
            break;

        case STOPBIT:
            FL_I2C_Master_EnableI2CStop(I2C);
            do
            {
                flag = FL_I2C_Master_IsActiveFlag_Stop(I2C);
                counter++;
            } while ((flag != 0x01U) && (counter < I2C_TIMEOUT));
            break;

        default:
            return 1U;
    }

    return (counter >= I2C_TIMEOUT) ? 1U : 0U;
}

/**
 * @brief 发送一个字节
 */
static uint8_t I2C_Send_Byte(uint8_t x_byte)
{
    uint32_t tx_flag = 0;
    uint32_t counter = 0;

    FL_I2C_Master_WriteTXBuff(I2C, x_byte);

    do
    {
        tx_flag = FL_I2C_Master_IsActiveFlag_TXComplete(I2C);
        counter++;
    } while ((counter < I2C_TIMEOUT) && (tx_flag == 0U));

    if (tx_flag != 0x01U)
    {
        return 1U;
    }

    FL_I2C_Master_ClearFlag_TXComplete(I2C);

    if (FL_I2C_Master_IsActiveFlag_NACK(I2C) != 0U)
    {
        FL_I2C_Master_ClearFlag_NACK(I2C);
        return 1U;
    }

    return 0U;
}

/**
 * @brief 接收一个字节
 */
static uint8_t I2C_Receive_Byte(uint8_t *x_byte)
{
    uint32_t rx_flag = 0;
    uint32_t counter = 0;

    if (x_byte == NULL)
    {
        return 1U;
    }

    FL_I2C_Master_EnableRX(I2C);

    do
    {
        rx_flag = FL_I2C_Master_IsActiveFlag_RXComplete(I2C);
        counter++;
    } while ((counter < I2C_TIMEOUT) && (rx_flag == 0U));

    if (rx_flag != 0x01U)
    {
        return 1U;
    }

    FL_I2C_Master_ClearFlag_RXComplete(I2C);
    *x_byte = (uint8_t)(FL_I2C_Master_ReadRXBuff(I2C) & 0xFFU);
    return 0U;
}

/**
 * @brief 起始并写入寄存器地址
 */
static uint8_t I2C_Write_RegAddr(uint8_t reg)
{
    if (I2C_Send_Bit(STARTBIT) != 0U)
    {
        return 1U;
    }

    FL_I2C_Master_DisableRX(I2C);

    if (I2C_Send_Byte((uint8_t)((DEVICE_ADDR << 1) | I2CWRITE)) != 0U)
    {
        I2C_Stop_Safe();
        return 2U;
    }

    if (I2C_Send_Byte(reg) != 0U)
    {
        I2C_Stop_Safe();
        return 3U;
    }

    return 0U;
}

/**
 * @brief 起始寄存器读流程
 */
static uint8_t I2C_Start_Read(uint8_t reg)
{
    uint8_t result;

    result = I2C_Write_RegAddr(reg);
    if (result != 0U)
    {
        return result;
    }

    if (I2C_Send_Bit(RESTARTBIT) != 0U)
    {
        I2C_Stop_Safe();
        return 4U;
    }

    if (I2C_Send_Byte((uint8_t)((DEVICE_ADDR << 1) | I2CREAD)) != 0U)
    {
        I2C_Stop_Safe();
        return 5U;
    }

    return 0U;
}

/**
 * @brief 写寄存器
 */
uint8_t I2C_Write_Register(uint8_t reg, uint8_t value)
{
    uint8_t result;

    result = I2C_Write_RegAddr(reg);
    if (result != 0U)
    {
        return result;
    }

    if (I2C_Send_Byte(value) != 0U)
    {
        I2C_Stop_Safe();
        return 4U;
    }

    if (I2C_Send_Bit(STOPBIT) != 0U)
    {
        return 5U;
    }

    return 0U;
}

/**
 * @brief 读单字节寄存器
 */
uint8_t I2C_Read_Register(uint8_t reg, uint8_t *value)
{
    uint8_t result;

    if (value == NULL)
    {
        return 1U;
    }

    result = I2C_Start_Read(reg);
    if (result != 0U)
    {
        return result;
    }

    /* 单字节读取：直接 NACK */
    FL_I2C_Master_SetRespond(I2C, FL_I2C_MASTER_RESPOND_NACK);

    if (I2C_Receive_Byte(value) != 0U)
    {
        I2C_Stop_Safe();
        return 6U;
    }

    if (I2C_Send_Bit(STOPBIT) != 0U)
    {
        return 7U;
    }

    return 0U;
}

/**
 * @brief 连续读多个字节（真正 burst）
 */
uint8_t I2C_Read_Multi_Bytes_Burst(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;
    uint8_t result;

    if (buf == NULL || len == 0U)
    {
        return 1U;
    }

    result = I2C_Start_Read(reg);
    if (result != 0U)
    {
        return result;
    }

    for (i = 0; i < len; i++)
    {
        if (i < (uint8_t)(len - 1U))
        {
            FL_I2C_Master_SetRespond(I2C, FL_I2C_MASTER_RESPOND_ACK);
        }
        else
        {
            FL_I2C_Master_SetRespond(I2C, FL_I2C_MASTER_RESPOND_NACK);
        }

        if (I2C_Receive_Byte(&buf[i]) != 0U)
        {
            I2C_Stop_Safe();
            return (uint8_t)(6U + i);
        }
    }

    if (I2C_Send_Bit(STOPBIT) != 0U)
    {
        return (uint8_t)(6U + len);
    }

    return 0U;
}

/**
 * @brief 兼容旧接口：读多字节
 * @note  现在内部改为 burst 读，不再逐字节重复起停
 */
uint8_t I2C_Read_Multi_Bytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    return I2C_Read_Multi_Bytes_Burst(reg, buf, len);
}

/**
 * @brief 扫描 I2C 总线上的设备地址
 * @return 找到的设备地址，0 表示未找到
 */
uint8_t ScanI2C(void)
{
    uint8_t addr;
    uint8_t result;

    for (addr = 0x01U; addr < 0x7FU; addr++)
    {
        I2C_Bus_ResetFlags();

        result = I2C_Send_Bit(STARTBIT);
        if (result != 0U)
        {
            continue;
        }

        FL_I2C_Master_DisableRX(I2C);
        result = I2C_Send_Byte((uint8_t)(addr << 1));

        I2C_Stop_Safe();

        if (result == 0U)
        {
            return addr;
        }
    }

    return 0U;
}
