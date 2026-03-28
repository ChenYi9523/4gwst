#include "bsp.h"

/**
 * @brief  初始化指示灯 R & G
*/
void Sys_LedInit(void)
{
    FL_GPIO_InitTypeDef    GPIO_InitStruct;

    GPIO_InitStruct.pin = LEDR_PIN | LEDG_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(LED_PORT, &GPIO_InitStruct);


		FL_GPIO_SetOutputPin(LED_PORT,LEDR_PIN | LEDG_PIN);
}





