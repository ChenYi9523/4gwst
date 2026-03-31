#ifndef __BSP_LCD_H__
#define __BSP_LCD_H__

#include "bsp.h"

#define LCD_BufSize 6   //LCD_DATA[0]~[5]

#define Get_LCD_BL_Status() FL_GPIO_GetInputPin(LCD_BL_PORT, LCD_BL_PIN)


// //LCD 字模定义
// #define DIGIT1_A    LCD_SEG3    //COM4      //LCD_DATA3_BIT11
// #define DIGIT1_B    LCD_SEG3    //COM3      //LCD_DATA2_BIT11
// #define DIGIT1_C    LCD_SEG3    //COM2      //LCD_DATA1_BIT11
// #define DIGIT1_D    LCD_SEG3    //COM1      //LCD_DATA0_BIT11
// #define DIGIT1_E    LCD_SEG2    //COM2      //LCD_DATA1_BIT12
// #define DIGIT1_F    LCD_SEG2    //COM4      //LCD_DATA3_BIT12
// #define DIGIT1_G    LCD_SEG2    //COM3      //LCD_DATA2_BIT12
// #define DIGIT1_DOT  LCD_SEG4    //COM1      //LCD_DATA0_BIT10

// #define DIGIT2_A    LCD_SEG5    //COM4      //LCD_DATA3_BIT9
// #define DIGIT2_B    LCD_SEG5    //COM3      //LCD_DATA2_BIT9
// #define DIGIT2_C    LCD_SEG5    //COM2      //LCD_DATA1_BIT9
// #define DIGIT2_D    LCD_SEG5    //COM1      //LCD_DATA0_BIT9
// #define DIGIT2_E    LCD_SEG4    //COM2      //LCD_DATA1_BIT10
// #define DIGIT2_F    LCD_SEG4    //COM4      //LCD_DATA3_BIT10
// #define DIGIT2_G    LCD_SEG4    //COM3      //LCD_DATA2_BIT10
// #define DIGIT2_DOT  LCD_SEG6    //COM1      //LCD_DATA0_BIT8

// #define DIGIT3_A    LCD_SEG7    //COM4      //LCD_DATA3_BIT7
// #define DIGIT3_B    LCD_SEG7    //COM3      //LCD_DATA2_BIT7
// #define DIGIT3_C    LCD_SEG7    //COM2      //LCD_DATA1_BIT7
// #define DIGIT3_D    LCD_SEG7    //COM1      //LCD_DATA0_BIT7
// #define DIGIT3_E    LCD_SEG6    //COM2      //LCD_DATA1_BIT8
// #define DIGIT3_F    LCD_SEG6    //COM4      //LCD_DATA3_BIT8
// #define DIGIT3_G    LCD_SEG6    //COM3      //LCD_DATA2_BIT8
// #define DIGIT3_DOT  LCD_SEG8    //COM1      //LCD_DATA0_BIT6

// #define DIGIT4_A    LCD_SEG9    //COM4      //LCD_DATA3_BIT5
// #define DIGIT4_B    LCD_SEG9    //COM3      //LCD_DATA2_BIT5
// #define DIGIT4_C    LCD_SEG9    //COM2      //LCD_DATA1_BIT5
// #define DIGIT4_D    LCD_SEG9    //COM1      //LCD_DATA0_BIT5
// #define DIGIT4_E    LCD_SEG8    //COM2      //LCD_DATA1_BIT6
// #define DIGIT4_F    LCD_SEG8    //COM4      //LCD_DATA3_BIT6
// #define DIGIT4_G    LCD_SEG8    //COM3      //LCD_DATA2_BIT6
// #define DIGIT4_DOT  LCD_SEG10    //COM1      //LCD_DATA0_BIT4

// #define DIGIT5_A    LCD_SEG11    //COM4      //LCD_DATA3_BIT3
// #define DIGIT5_B    LCD_SEG11    //COM3      //LCD_DATA2_BIT3
// #define DIGIT5_C    LCD_SEG11    //COM2      //LCD_DATA1_BIT3
// #define DIGIT5_D    LCD_SEG11    //COM1      //LCD_DATA0_BIT3
// #define DIGIT5_E    LCD_SEG10    //COM2      //LCD_DATA1_BIT4
// #define DIGIT5_F    LCD_SEG10    //COM4      //LCD_DATA3_BIT4
// #define DIGIT5_G    LCD_SEG10    //COM3      //LCD_DATA2_BIT4

//SYM 符号
// #define SYM_MAX     LCD_SEG20   //COM4      //LCD_DATA3_BIT19
// #define SYM_kPa     LCD_SEG20   //COM3      //LCD_DATA2_BIT19
// #define SYM_PSI     LCD_SEG20   //COM2      //LCD_DATA2_BIT19
// #define SYM_kgf_cm2 LCD_SEG20   //COM1      //LCD_DATA0_BIT19
// #define SYM_m       LCD_SEG19   //COM1      //LCD_DATA0_BIT18
// #define SYM_Bar     LCD_SEG19   //COM2      //LCD_DATA1_BIT18
// #define SYM_M       LCD_SEG19   //COM3      //LCD_DATA2_BIT18
// #define SYM_Pa      LCD_SEG19   //COM4      //LCD_DATA3_BIT18
// #define SYM_USB     LCD_SEG22   //COM1      //LCD_DATA0_BIT21
// #define SYM_MIN     LCD_SEG22   //COM2      //LCD_DATA1_BIT21
// #define SYM_m_S32   LCD_SEG22   //COM3      //LCD_DATA2_BIT21
// #define SYM_mH2O    LCD_SEG22   //COM4      //LCD_DATA3_BIT21
// #define SYM_mmHg    LCD_SEG18   //COM1      //LCD_DATA0_BIT15
// #define SYM_inH2O   LCD_SEG18   //COM2      //LCD_DATA1_BIT15
// #define SYM_inHg    LCD_SEG18   //COM3      //LCD_DATA2_BIT15
// #define SYM_Torr    LCD_SEG18   //COM4      //LCD_DATA3_BIT15

// //Battry
// #define SYM_BTAW1    LCD_SEG21  //COM1      //LCD_DATA0_BIT20
// #define SYM_BATW2    LCD_SEG21  //COM2      //LCD_DATA1_BIT20
// #define SYM_BATW3    LCD_SEG21  //COM3      //LCD_DATA2_BIT20
// #define SYM_BATW4    LCD_SEG21  //COM4      //LCD_DATA3_BIT20

// //%
// #define SYM_PERCENTW0   LCD_SEG16   //COM4      //LCD_DATA5_BIT11
// #define SYM_PERCENT10   LCD_SEG16   //COM3      //LCD_DATA4_BIT31
// #define SYM_PERCENT20   LCD_SEG16   //COM2      //LCD_DATA4_BIT19
// #define SYM_PERCENT30   LCD_SEG16   //COM1      //LCD_DATA4_BIT7
// #define SYM_PERCENT40   LCD_SEG1    //COM1      //LCD_DATA4_BIT4
// #define SYM_PERCENT50   LCD_SEG1    //COM2      //LCD_DATA4_BIT14
// #define SYM_PERCENT60   LCD_SEG1    //COM3      //LCD_DATA4_BIT24
// #define SYM_PERCENT70   LCD_SEG1    //COM4      //LCD_DATA5_BIT2
// #define SYM_PERCENT80   LCD_SEG12   //COM4      //LCD_DATA5_BIT7
// #define SYM_PERCENT90   LCD_SEG12   //COM3      //LCD_DATA2_BIT27
// #define SYM_PERCENT100  LCD_SEG12   //COM2      //LCD_DATA1_BIT15
// #define SYM_PERCENTW100 LCD_SEG12   //COM1      //LCD_DATA0_BIT3



// 先定义符号的枚举（方便调用时用名字而不是魔法数字）
// typedef enum {
//     SYM_MAX = 0,
//     SYM_kPa,
//     SYM_PSI,
//     SYM_kgf_cm2,
//     SYM_m,
//     SYM_Bar,
//     SYM_M,
//     SYM_Pa,
//     SYM_USB,
//     SYM_MIN,
//     SYM_m_S32,      // 可能是 m³/s² 或类似
//     SYM_mH2O,
//     SYM_mmHg,
//     SYM_inH2O,
//     SYM_inHg,
//     SYM_Torr,

//     SYM_COUNT       // 自动得到总数 = 16
// } LcdSymbol_t;


/*
 * @brief 每个符号的COM和SEG定义
*/
typedef struct {
    uint8_t com;  // COM (0-3)
    uint8_t seg;  // SEG (0-43)
} LcdSeg_t;

// 每个数字位的段定义（a=顶部横，b=右上竖，c=右下竖，d=底部横，e=左下竖，f=左上竖，g=中横，dp=小数点）
typedef struct {
    LcdSeg_t a, b, c, d, e, f, g, dp;
} LcdDigitSegs_t;

extern LcdDigitSegs_t lcd_digits[5];





void BSP_LCD_Init(void);
void LcdDisplayAll(bool state);
void LcdDisplayRefresh(void);
void LcdDisplayBIT(uint32_t x, uint32_t y, bool value);
void LcdDisplayDigit(uint8_t digit, uint8_t num, bool dp);
void LcdShowNumber(uint32_t value, int8_t dp_position);
void LcdShowBatterySimple(uint8_t percent);
void LcdSetSymbols(uint16_t symbols_mask);
void LcdShowSucc(void);
void LcdClear(void);


void Test_Show_0_009(void);
void Test_Digit1_Number1(void);
void test_dp(void);

#endif

