#ifndef __BSP_SENSOR_H__
#define __BSP_SENSOR_H__

#include "bsp.h"

#define I2C_TIMEOUT 0x2FFFFU

#define SENSOR_PWR_ON()  FL_GPIO_SetOutputPin(SENSOR_CV_PORT, SENSOR_CV_PIN)
#define SENSOR_PWR_OFF() FL_GPIO_ResetOutputPin(SENSOR_CV_PORT, SENSOR_CV_PIN)

/* 初始化 */
void BSP_Sensor_Init(void);

/* 兼容旧接口 */
uint8_t I2C_Master(void);

/* 寄存器操作 */
uint8_t I2C_Write_Register(uint8_t reg, uint8_t value);
uint8_t I2C_Read_Register(uint8_t reg, uint8_t *value);
uint8_t I2C_Read_Multi_Bytes(uint8_t reg, uint8_t *buf, uint8_t len);

/* 新增：真正连续读 */
uint8_t I2C_Read_Multi_Bytes_Burst(uint8_t reg, uint8_t *buf, uint8_t len);

/* TEST */
uint8_t ScanI2C(void);

#endif
