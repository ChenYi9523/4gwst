#include "bsp_lcd.h"

void BSP_LCD_BL_Init(void)
{
    FL_GPIO_InitTypeDef    GPIO_InitStruct;

    GPIO_InitStruct.pin = LCD_BL_PIN;
    GPIO_InitStruct.mode = FL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.remapPin = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;
    FL_GPIO_Init(LCD_BL_PORT, &GPIO_InitStruct);


    FL_GPIO_ResetOutputPin(LCD_BL_PORT, LCD_BL_PIN);
}


void BSP_LCD_SEG_Init(void)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    FL_LCD_InitTypeDef LCD_InitStruc;

    GPIO_InitStruct.mode = FL_GPIO_MODE_ANALOG;
    GPIO_InitStruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull = FL_DISABLE;
    GPIO_InitStruct.analogSwitch = FL_DISABLE;

    GPIO_InitStruct.pin =   SEG1_PIN    |
                            SEG18_PIN   |
                            SEG19_PIN   |
                            SEG20_PIN   |
                            SEG21_PIN   |
                            SEG22_PIN;
    FL_GPIO_Init(SEG_PC, &GPIO_InitStruct);


    GPIO_InitStruct.pin =   SEG2_PIN    |
                            SEG3_PIN    |
                            SEG4_PIN    |
                            SEG5_PIN    |
                            SEG6_PIN    |
                            SEG7_PIN    |
                            SEG8_PIN    |
                            SEG9_PIN    |
                            SEG10_PIN   |
                            SEG11_PIN   |
                            SEG12_PIN   |
                            SEG13_PIN;
    FL_GPIO_Init(SEG_PB, &GPIO_InitStruct);

    GPIO_InitStruct.pin =   COM1_PIN    |
                            COM2_PIN    |
                            COM3_PIN    |
                            COM4_PIN;
    FL_GPIO_Init(COM_PROT, &GPIO_InitStruct);



//LCD Init
    LCD_InitStruc.biasCurrent = FL_LCD_BIAS_CURRENT_HIGH;
    LCD_InitStruc.biasMode = FL_LCD_BIAS_MODE_3BIAS;
    LCD_InitStruc.biasVoltage = FL_LCD_BIAS_VOLTAGE_LEVEL15;
    LCD_InitStruc.COMxNum = FL_LCD_COM_NUM_4COM;
    LCD_InitStruc.waveform = FL_LCD_WAVEFORM_TYPEB;
    LCD_InitStruc.displayFreq = 64;
    LCD_InitStruc.mode = FL_LCD_DRIVER_MODE_INNER_RESISTER;
    FL_LCD_Init(LCD, &LCD_InitStruc);

//COM and SEG Init
    FL_LCD_EnableCOMEN(LCD, LCD_COM1);      //FL_LCD_COMEN_COM0
    FL_LCD_EnableCOMEN(LCD, LCD_COM2);      //FL_LCD_COMEN_COM1
    FL_LCD_EnableCOMEN(LCD, LCD_COM3);      //FL_LCD_COMEN_COM2
    FL_LCD_EnableCOMEN(LCD, LCD_COM4);      //FL_LCD_COMEN_COM3

    FL_LCD_EnableSEGEN1(LCD, LCD_SEG1);     //FL_LCD_SEGEN1_SEG4
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG2);     //FL_LCD_SEGEN0_SEG12
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG3);     //FL_LCD_SEGEN0_SEG11
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG4);     //FL_LCD_SEGEN0_SEG10
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG5);     //FL_LCD_SEGEN0_SEG9
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG6);     //FL_LCD_SEGEN0_SEG8
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG7);     //FL_LCD_SEGEN0_SEG7
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG8);     //FL_LCD_SEGEN0_SEG6
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG9);     //FL_LCD_SEGEN0_SEG5
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG10);    //FL_LCD_SEGEN0_SEG4
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG11);    //FL_LCD_SEGEN0_SEG3
    FL_LCD_EnableSEGEN1(LCD, LCD_SEG12);    //FL_LCD_SEGEN1_SEG35
    FL_LCD_EnableSEGEN1(LCD, LCD_SEG13);    //FL_LCD_SEGEN1_SEG34
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG18);    //FL_LCD_SEGEN0_SEG15
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG19);    //FL_LCD_SEGEN0_SEG18
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG20);    //FL_LCD_SEGEN0_SEG19
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG21);    //FL_LCD_SEGEN0_SEG20
    FL_LCD_EnableSEGEN0(LCD, LCD_SEG22);    //FL_LCD_SEGEN0_SEG21

    FL_LCD_Enable(LCD);
}


/* Public Functions */
void BSP_LCD_Init()
{
    BSP_LCD_SEG_Init();
    BSP_LCD_BL_Init();
}



/*
* @brief  点亮或熄灭所有LED
* @param  state: true 点亮; false 熄灭
* @retval None
*/
void LcdDisplayAll(bool state)
{
    if(state == true)
    {
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG0, 0xffffffff);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG1, 0xffffffff);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG2, 0xffffffff);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG3, 0xffffffff);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG4, 0xffffffff);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG5, 0xffffffff);
    }
    else
    {
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG0, 0x00000000);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG1, 0x00000000);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG2, 0x00000000);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG3, 0x00000000);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG4, 0x00000000);
        FL_LCD_WriteData(LCD, FL_LCD_DATA_REG5, 0x00000000);
    }
}



LcdDigitSegs_t lcd_digits[5] = {
    // Digit 0 (假设COM0-3, SEG0-7)
    {{3,11}, {2,11}, {1,11}, {0,11}, {1,12},  {3,12},  {2,12},  {0,10}},
    // Digit 1
    {{3,9},  {2,9},  {1,9},  {0,9},  {1,10},  {3,10},  {2,10},  {0,8}},
    // Digit 2
    {{3,7},  {2,7},  {1,7},  {0,7},  {1,8},  {3,8},  {2,8},  {0,6}},
    // Digit 3
    {{3,5},  {2,5},  {1,5},  {0,5},  {1,6},  {3,6},  {2,6},  {0,4}},
    // Digit 4 (seg>31，需要重映射)
    {{3,3},  {2,3},  {1,3},  {0,3},  {1,4},  {3,4},  {2,4},  {0,0}}
};

// 数字0-9的段掩码（bit0=a, bit1=b, ..., bit6=g, bit7=dp）
const uint8_t lcd_num_patterns[10] = {
    0x3F,  // 0: abcdef
    0x06,  // 1: bc
    0x5B,  // 2: abdeg
    0x4F,  // 3: abcdg
    0x66,  // 4: bcfg
    0x6D,  // 5: afcdg
    0x7D,  // 6: afcdeg
    0x07,  // 7: abc
    0x7F,  // 8: abcdefg
    0x6F   // 9: abcdfg
};


// 符号位置表（保持你原来的坐标）
static const LcdSeg_t lcd_symbol_pos[16] = {
    {3,19},  // SYM_MAX
    {2,19},  // SYM_kPa
    {1,19},  // SYM_PSI
    {0,19},  // SYM_kgf_cm2
    {0,18},  // SYM_m
    {1,18},  // SYM_Bar
    {2,18},  // SYM_M
    {3,18},  // SYM_Pa
    {0,21},  // SYM_USB
    {1,21},  // SYM_MIN
    {2,21},  // SYM_m_S32
    {3,21},  // SYM_mH2O
    {0,15},  // SYM_mmHg
    {1,15},  // SYM_inH2O
    {2,15},  // SYM_inHg
    {3,15}   // SYM_Torr
};

// 电池状态位置表
static const LcdSeg_t lcd_bat_pos[4] = {
    {0,20}, // BAT25
    {1,20}, // BAT50
    {2,20}, // BAT75
    {3,20}  // BAT100
};



/*
* @brief 更新LCD显示缓冲区，刷新显示
*/
void LcdDisplayRefresh(void)
{
    FL_LCD_WriteData(LCD, FL_LCD_DATA_REG0, lcd_disp_buf[0]);
    FL_LCD_WriteData(LCD, FL_LCD_DATA_REG1, lcd_disp_buf[1]);
    FL_LCD_WriteData(LCD, FL_LCD_DATA_REG2, lcd_disp_buf[2]);
    FL_LCD_WriteData(LCD, FL_LCD_DATA_REG3, lcd_disp_buf[3]);
    FL_LCD_WriteData(LCD, FL_LCD_DATA_REG4, lcd_disp_buf[4]);
    FL_LCD_WriteData(LCD, FL_LCD_DATA_REG5, lcd_disp_buf[5]);
}

/**
 * @brief 清除LCD显示缓冲区，刷新显示
 *
*/
void LcdClear(void)
{
		int i;
    for (i = 0; i < 6; i++) {
        lcd_disp_buf[i] = 0;
    }
    LcdDisplayRefresh();
}



void LcdDisplayDigit(uint8_t digit, uint8_t num, bool dp)
{
		uint8_t pattern = lcd_num_patterns[num];
		LcdDigitSegs_t *segs = &lcd_digits[digit];
		if (digit > 4 || num > 9) return; // 错误检查
		// 设置a-g
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->a.com, segs->a.seg, (pattern & (1<<0)) ? 1 : 0);
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->b.com, segs->b.seg, (pattern & (1<<1)) ? 1 : 0);
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->c.com, segs->c.seg, (pattern & (1<<2)) ? 1 : 0);
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->d.com, segs->d.seg, (pattern & (1<<3)) ? 1 : 0);
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->e.com, segs->e.seg, (pattern & (1<<4)) ? 1 : 0);
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->f.com, segs->f.seg, (pattern & (1<<5)) ? 1 : 0);
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->g.com, segs->g.seg, (pattern & (1<<6)) ? 1 : 0);
		// 设置dp
		FL_LCD_4COMDisplay(lcd_disp_buf, segs->dp.com, segs->dp.seg, dp ? 1 : 0);
		LcdDisplayRefresh();
}



/*
* @brief 显示一个32位无符号整数，带可选小数点位置
* @param value 要显示的数值
* @param dp_position 小数点位置，-1表示无小数点，0~4表示在第几位后
*/
void LcdShowNumber(uint32_t value, int8_t dp_position)  // dp_position = -1 无点，0~4 表示在哪位后
{
    int8_t i, j;
    uint8_t digits[5] = {0};
		bool show_dp;

    for (i = 4; i >= 0; i--) {
        digits[i] = value % 10;
        value /= 10;
    }

    // 清所有 dp
    for (j = 0; j < 5; j++) {
        FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[j].dp.com, lcd_digits[j].dp.seg, 0);
    }

    for (j = 0; j < 5; j++) {
        show_dp = (dp_position == j);
        LcdDisplayDigit(j, digits[j], show_dp);
    }

    LcdDisplayRefresh();
}



/*
* @brief 设置多个符号的显示状态
* @param symbols_mask 符号位掩码，每个位对应一个符号
*/
void LcdSetSymbols(uint16_t symbols_mask)
{
    int i;
    bool show;
    const LcdSeg_t *pos;
    for (i = 0; i < 16; i++) {
        show = (symbols_mask & (1U << i)) != 0;
        pos = &lcd_symbol_pos[i];
        FL_LCD_4COMDisplay(lcd_disp_buf, pos->com, pos->seg, show ? 1 : 0);
    }
    LcdDisplayRefresh();
}

/**
 * @brief 显示电池状态（简单模式）
 * @param percent 电池电量百分比（0~100）
 *
*/
void LcdShowBatterySimple(uint8_t percent)
{
    // 阈值表：每个档次需要点亮的段数（包含外框）
    int i;
//    static const uint8_t level_segments[] = {1, 2, 3, 4};  // 25%,50%,75%,100%
    uint8_t seg_count = 1;  // 至少外框

    static uint8_t last_value = 0;

    if(last_value == percent)
    {
        return;
    }
    last_value = percent;

    if      (percent >= 76) seg_count = 4;
    else if (percent >= 51) seg_count = 3;
    else if (percent >= 26) seg_count = 2;
    else if (percent >= 1)  seg_count = 1;

    // 清空
    for (i = 0; i < 4; i++) {
        FL_LCD_4COMDisplay(lcd_disp_buf, lcd_bat_pos[i].com, lcd_bat_pos[i].seg, 0);
    }

    // 点亮前 N 段（从0开始）
    for (i = 0; i < seg_count; i++) {
        FL_LCD_4COMDisplay(lcd_disp_buf, lcd_bat_pos[i].com, lcd_bat_pos[i].seg, 1);
    }

    LcdDisplayRefresh();
}



/**
 * @brief 显示电池状态（闪烁模式）
 * @param percent 电池电量百分比小于10%时闪烁
 *
*/
#define BLINK_INTERVAL_MS 1000  // 闪烁间隔1秒
void LcdShowBatteryBlink(uint8_t percent)
{
    bool is_low_battery = (percent < 10);
    uint32_t current_time;
    static uint32_t last_time = 0;

    if( is_low_battery)
    {
        current_time = 0;  //get current time

        if( current_time - last_time >= BLINK_INTERVAL_MS )
        {
            last_time = current_time;
            // 切换显示状态
            FL_LCD_4COMDisplay(lcd_disp_buf, lcd_bat_pos[0].com, lcd_bat_pos[0].seg, 1);
        }

    }

}


/**
 * @brief 显示 SUCC （用 Digit1~Digit4）
 * @note  7段码近似显示：
 *        S = 5 的段码
 *        U = b c d e f
 *        C = a d e f
 *        C = a d e f
 */
void LcdShowSucc(void)
{
    LcdDigitSegs_t *d1 = &lcd_digits[1];
    LcdDigitSegs_t *d2 = &lcd_digits[2];
    LcdDigitSegs_t *d3 = &lcd_digits[3];
    LcdDigitSegs_t *d4 = &lcd_digits[4];

    /* 先清屏 */
    LcdClear();

    /* 清掉所有小数点 */
    FL_LCD_4COMDisplay(lcd_disp_buf, d1->dp.com, d1->dp.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, d2->dp.com, d2->dp.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, d3->dp.com, d3->dp.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, d4->dp.com, d4->dp.seg, 0);

    /* ========== Digit1 : S (近似5) ========== */
    FL_LCD_4COMDisplay(lcd_disp_buf, d1->a.com, d1->a.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d1->f.com, d1->f.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d1->g.com, d1->g.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d1->c.com, d1->c.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d1->d.com, d1->d.seg, 1);

    /* ========== Digit2 : U ========== */
    FL_LCD_4COMDisplay(lcd_disp_buf, d2->b.com, d2->b.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d2->c.com, d2->c.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d2->d.com, d2->d.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d2->e.com, d2->e.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d2->f.com, d2->f.seg, 1);

    /* ========== Digit3 : C ========== */
    FL_LCD_4COMDisplay(lcd_disp_buf, d3->a.com, d3->a.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d3->d.com, d3->d.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d3->e.com, d3->e.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d3->f.com, d3->f.seg, 1);

    /* ========== Digit4 : C ========== */
    FL_LCD_4COMDisplay(lcd_disp_buf, d4->a.com, d4->a.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d4->d.com, d4->d.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d4->e.com, d4->e.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, d4->f.com, d4->f.seg, 1);

    LcdDisplayRefresh();
}




//测试
void Test_Digit1_Number1(void)
{
    uint8_t digit = 0;           // 只测（Digit 0）
    LcdClear();  // 先彻底清屏

    // 手动只点 b 和 c 段（数字1应该只亮这两个段）
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].b.com, lcd_digits[digit].b.seg, 1);
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].c.com, lcd_digits[digit].c.seg, 1);

    // 强制把其他段清0（虽然 clear 过了，但再确认一次）
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].a.com, lcd_digits[digit].a.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].d.com, lcd_digits[digit].d.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].e.com, lcd_digits[digit].e.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].f.com, lcd_digits[digit].f.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].g.com, lcd_digits[digit].g.seg, 0);
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].dp.com, lcd_digits[digit].dp.seg, 0);

    LcdDisplayRefresh();

    // 可以加延时或死循环观察
    while(1) {
        FL_DelayMs(500);
    }
}

//测试
void test_dp(void)
{
    uint8_t digit = 2;
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[digit].dp.com, lcd_digits[digit].dp.seg, 1);
    LcdDisplayRefresh();
}


void Test_Show_0_009(void)
{
    // 模拟 8.701263 kPa → 0.008701263 MPa → 四舍五入 0.009
    uint8_t test_digits[3] = {0, 0, 9};   // 0.009 的小数部分

    // 清屏
    LcdClear();

    // 符号位空白
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[0].g.com, lcd_digits[0].g.seg, 0);

    // Digit1: 0
    LcdDisplayDigit(1, 0, false);

    // Digit2: 0
    LcdDisplayDigit(2, test_digits[0], false);

    // Digit3: 0
    LcdDisplayDigit(3, test_digits[1], false);

    // Digit4: 9
    LcdDisplayDigit(4, test_digits[2], false);

    // 小数点在 Digit1 后面（0.009 的 . 位置）
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[1].dp.com, lcd_digits[1].dp.seg, 1);

    LcdDisplayRefresh();
}





