#ifndef _BSP_H
#define _BSP_H

#include "fm33lg0xx_fl.h"

#include  "glb.h"

#include "bsp_fm33_flash.h"
#include "bsp_i2c.h"
#include "bsp_uart.h"
#include "bsp_lcd.h"
#include "bsp_timer.h"
#include "bsp_net4g.h"
#include "bsp_btn.h"
#include "bsp_bluetooth.h"
#include "bsp_w25qxx.h"



/**
 * @brief 4G通信板资源
 *
 *
*/
#define NET4G_UART        UART0
#define NET4G_UART_PORT   GPIOA
#define NET4G_UART_RX_PIN FL_GPIO_PIN_13
#define NET4G_UART_TX_PIN FL_GPIO_PIN_14
#define NET4G_UART_BAUDRATE 115200

#define NET4G_PWR_PORT GPIOA
#define NET4G_PWR_PIN  FL_GPIO_PIN_5








/*
* @brief Debug UART4
* @note Debug UART4_TX_PIN  PB2
* @note Debug UART4_RX_PIN  PB3
*/
#define DB_UART        UART4
#define DB_UART_PORT   GPIOB
#define DB_UART_RX_PIN FL_GPIO_PIN_2
#define DB_UART_TX_PIN FL_GPIO_PIN_3
#define DB_UART_BAUDRATE 115200


/*
* @brief LED
* @note LEDR_PIN  PD5
* @note LEDG_PIN  PD6
*/
#define LED_PORT	GPIOD
#define LEDR_PIN    FL_GPIO_PIN_5
#define LEDG_PIN    FL_GPIO_PIN_6

#define LED_ON(port,pin)   FL_GPIO_ResetOutputPin(port,pin)
#define LED_OFF(port,pin)  FL_GPIO_SetOutputPin(port,pin)
#define LED_TOG(port,pin)  FL_GPIO_ToggleOutputPin(port,pin)

/*
* @brief BTN
* @note BTN_UP_PIN  PA10
* @note BTN_DOWN_PIN  PA11
* @note BTN_LEFT_PIN  PA12
* @note BTN_RIGHT_PIN  PD9
*/
#define BTN_UP_PORT GPIOA
#define BTN_UP      FL_GPIO_PIN_10

#define BTN_DOWN_PORT GPIOA
#define BTN_DOWN      FL_GPIO_PIN_11

#define BTN_LEFT_PORT GPIOA
#define BTN_LEFT      FL_GPIO_PIN_12

#define BTN_RIGHT_PORT GPIOD
#define BTN_RIGHT      FL_GPIO_PIN_9

/*
* @brief Voltage Detection
* @note AI_BAT_PIN  PD4
* @note AI_EV_PIN   PD3
*/
#define ADC_BAT_PORT GPIOD
#define ADC_BAT_PIN      FL_GPIO_PIN_4
#define ADC_BAT_CH9  FL_ADC_CHANNEL_9

#define ADC_EV_PORT GPIOD
#define ADC_EV_PIN      FL_GPIO_PIN_3
#define ADC_EV_CH2  FL_ADC_CHANNEL_2


/*
* @brief BT_CV
* @note BT_CV_PIN  PD11
* @brief BT_UART   UART5
* @note BT_UART_RX_PIN  PD0
* @note BT_UART_TX_PIN  PD1
*/
#define BT_CV_PORT GPIOD
#define BT_CV_PIN  FL_GPIO_PIN_11

#define BT_UART         UART5
#define BT_UART_PORT    GPIOD
#define BT_UART_TX_PIN  FL_GPIO_PIN_1
#define BT_UART_RX_PIN  FL_GPIO_PIN_0
#define BT_UART_BAUDRATE 9600


/*
* @brief Sensor Interface
* @note Sensor Ctrl V  PE5
* @note Sensor IIC SCL PB15
* @note Sensor IIC SDA PD12
*/
#define SENSOR_CV_PORT GPIOC
#define SENSOR_CV_PIN  FL_GPIO_PIN_0

#define SENSOR_SCL_PORT GPIOB
#define SENSOR_SCL_PIN  FL_GPIO_PIN_15

#define SENSOR_SDA_PORT GPIOD
#define SENSOR_SDA_PIN  FL_GPIO_PIN_12

/*
*@brief Segment LCD
* @note GPIO Define
*/

#define SEG_PC          GPIOC
#define SEG1_PIN        FL_GPIO_PIN_13  //PC13
#define SEG18_PIN       FL_GPIO_PIN_6   //PC6
#define SEG19_PIN       FL_GPIO_PIN_9   //PC9
#define SEG20_PIN       FL_GPIO_PIN_10  //PC10
#define SEG21_PIN       FL_GPIO_PIN_11  //PC11
#define SEG22_PIN       FL_GPIO_PIN_14  //PB12


#define SEG_PB          GPIOB
#define SEG2_PIN        FL_GPIO_PIN_14  //PB14
#define SEG3_PIN        FL_GPIO_PIN_13  //PB13
#define SEG4_PIN        FL_GPIO_PIN_11  //PB11
#define SEG5_PIN        FL_GPIO_PIN_10  //PB10
#define SEG6_PIN        FL_GPIO_PIN_9  //PB9
#define SEG7_PIN        FL_GPIO_PIN_8  //PB8
#define SEG8_PIN        FL_GPIO_PIN_7  //PB7
#define SEG9_PIN        FL_GPIO_PIN_6  //PB6
#define SEG10_PIN       FL_GPIO_PIN_5  //PB5
#define SEG11_PIN       FL_GPIO_PIN_4  //PB4
#define SEG12_PIN       FL_GPIO_PIN_1  //PB1
#define SEG13_PIN       FL_GPIO_PIN_0  //PB0


#define COM_PROT        GPIOA
#define COM1_PIN        FL_GPIO_PIN_0  //PA0
#define COM2_PIN        FL_GPIO_PIN_1  //PA1
#define COM3_PIN        FL_GPIO_PIN_2  //PA2
#define COM4_PIN        FL_GPIO_PIN_3  //PA3


#define LCD_BL_PORT     GPIOC
#define LCD_BL_PIN      FL_GPIO_PIN_14  //PC14

// @brief LCD Backlight Control
#define LCD_BL_OFF()   FL_GPIO_ResetOutputPin(LCD_BL_PORT,LCD_BL_PIN)
#define LCD_BL_ON()  FL_GPIO_SetOutputPin(LCD_BL_PORT,LCD_BL_PIN)



//LCD Define
//This corresponds to the COM port defined in the circuit and the COM port defined in the software.
#define LCD_COM1        FL_LCD_COMEN_COM0  //COM1
#define LCD_COM2        FL_LCD_COMEN_COM1  //COM2
#define LCD_COM3        FL_LCD_COMEN_COM2  //COM3
#define LCD_COM4        FL_LCD_COMEN_COM3  //COM4

#define LCD_SEG1        FL_LCD_SEGEN1_SEG8  //SEG1
#define LCD_SEG2        FL_LCD_SEGEN0_SEG12  //SEG2
#define LCD_SEG3        FL_LCD_SEGEN0_SEG11  //SEG3
#define LCD_SEG4        FL_LCD_SEGEN0_SEG10  //SEG4
#define LCD_SEG5        FL_LCD_SEGEN0_SEG9  //SEG5
#define LCD_SEG6        FL_LCD_SEGEN0_SEG8  //SEG6
#define LCD_SEG7        FL_LCD_SEGEN0_SEG7  //SEG7
#define LCD_SEG8        FL_LCD_SEGEN0_SEG6  //SEG8
#define LCD_SEG9        FL_LCD_SEGEN0_SEG5  //SEG9
#define LCD_SEG10       FL_LCD_SEGEN0_SEG4  //SEG10
#define LCD_SEG11       FL_LCD_SEGEN0_SEG3  //SEG11
#define LCD_SEG12       FL_LCD_SEGEN1_SEG3  //SEG12
#define LCD_SEG13       FL_LCD_SEGEN1_SEG2  //SEG13
#define LCD_SEG14       FL_LCD_SEGEN1_SEG5  //SEG14
#define LCD_SEG15       FL_LCD_SEGEN1_SEG6  //SEG15
#define LCD_SEG16       FL_LCD_SEGEN1_SEG7  //SEG16
#define LCD_SEG17       FL_LCD_SEGEN1_SEG8  //SEG17
#define LCD_SEG18       FL_LCD_SEGEN0_SEG15  //SEG18
#define LCD_SEG19       FL_LCD_SEGEN0_SEG18  //SEG19
#define LCD_SEG20       FL_LCD_SEGEN0_SEG19  //SEG20
#define LCD_SEG21       FL_LCD_SEGEN0_SEG20  //SEG21
#define LCD_SEG22       FL_LCD_SEGEN0_SEG21  //SEG22


/*
* @brief FLASH
* @note FLASH_PROT      GPIOE
* @note FLASH_CS_PIN    FL_GPIO_PIN_0
* @note FLASH_SCK_PIN   FL_GPIO_PIN_1
* @note FLASH_MISO_PIN  FL_GPIO_PIN_2
* @note FLASH_MOSI_PIN  FL_GPIO_PIN_3
*/
#define FLASH_PROT      GPIOE
#define FLASH_CS_PIN    FL_GPIO_PIN_0
#define FLASH_SCK_PIN   FL_GPIO_PIN_1
#define FLASH_MISO_PIN  FL_GPIO_PIN_2
#define FLASH_MOSI_PIN  FL_GPIO_PIN_3

#define FLASH_SPI0      SPI0







// Function definition
void Sys_LedInit(void);

/* Sleep 相关函数声明 */
void DeepSleep(void);                    // 新增
void System_Sleep(void);                 // 新增（推荐）
void System_Wakeup_Init(void);           // 新增（推荐）


#endif


