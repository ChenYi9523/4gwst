#include "display.h"
#include <math.h>


void RefrashDisplay(void)
{
	float mpa_value = dev.data.pressure / 1000.0f;
	// 2. 四舍五入到3位小数（乘1000取整）
	uint32_t scaled = (uint32_t)(mpa_value * 1000.0f + 0.5f);  // +0.5 用于四舍五入
	uint32_t display_value = scaled % 1000;

	my_printf("[DISPLAY] display_value = %d\r\n", display_value);
	LcdShowNumber(display_value, 1);
}


/**
 * @brief 显示压力值（MPa，保留3位小数，4位数字 + 符号位）
 * @param kpa_value 输入的 kPa 值（可正可负）
 * @note
 *   - ≥ 1 MPa：显示 x.xxx（如 1.235）
 *   - < 1 MPa：显示 0.xxx（如 0.009）
 *   - 超出 9.999 MPa 显示 9.999（可自定义溢出处理）
 */
void LcdShowPressureMPaWithSign(float kpa_value)
{

    float mpa_value, abs_mpa;
    uint32_t scaled, int_part, frac_part;
    uint8_t display_digits[4] = {0};
    bool is_negative;
    uint8_t j;  // 循环变量统一提前定义

    static float last_value = 0.0f;

    if(last_value == kpa_value)
    {
        return;
    }
    last_value = kpa_value;

    // 1. 转换为 MPa 并取绝对值
    mpa_value = kpa_value / 1000.0f;
    abs_mpa = (mpa_value >= 0) ? mpa_value : -mpa_value;

    // 2. 四舍五入到三位小数（乘1000取整）
    scaled = (uint32_t)(abs_mpa * 1000.0f + 0.5f);

    // 3. 限制最大显示范围（防止溢出到5位以上）
    if (scaled > 9999) {
        scaled = 9999;  // 显示 9.999（或自定义 OL）
    }

    // 4. 分离整数部分和小数部分
    int_part = scaled / 1000;      // 整数部分（0~9）
    frac_part = scaled % 1000;     // 小数部分（000~999）

    // 5. 提取要显示的四位数字
    if (int_part >= 1) {
        // ≥1 MPa：显示 x.xxx
        // 第1位：整数部分（1~9）
        display_digits[0] = int_part;           // 符号位不用，改用作整数
        display_digits[1] = (frac_part / 100) % 10;
        display_digits[2] = (frac_part / 10)  % 10;
        display_digits[3] = frac_part         % 10;
    } else {
        // <1 MPa：显示 0.xxx
        display_digits[0] = 0;                  // 整数部分 0
        display_digits[1] = (frac_part / 100) % 10;
        display_digits[2] = (frac_part / 10)  % 10;
        display_digits[3] = frac_part         % 10;
    }

    // 6. 清所有小数点
    for (j = 0; j < 5; j++) {
        FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[j].dp.com, lcd_digits[j].dp.seg, 0);
    }

    // 7. 符号位（Digit 0）：负号或空白
    is_negative = (kpa_value < 0);
    // 假设用 Digit0 的 g 段显示负号（请替换成实际负号段）
    FL_LCD_4COMDisplay(lcd_disp_buf, lcd_digits[0].g.com, lcd_digits[0].g.seg, is_negative ? 1 : 0);

    // 8. 显示四位数字（从 Digit1 开始）
    for (j = 1; j <= 4; j++) {
        uint8_t num = display_digits[j-1];
        LcdDisplayDigit(j, num, false);
    }

    // 9. 设置小数点（x.xxx 或 0.xxx 统一在 Digit1 后面）
    //    注意：这里 dp_position = 0 表示 Digit1 后的小数点
    FL_LCD_4COMDisplay(lcd_disp_buf,
                      lcd_digits[1].dp.com,
                      lcd_digits[1].dp.seg,
                      1);  // 固定在 0.xxx / x.xxx 的 . 位置

    // 10. 刷新 + 单位
    LcdDisplayRefresh();
    LcdSetSymbols( SYM_BIT_M | SYM_BIT_Pa);   // MPa 符号
}
