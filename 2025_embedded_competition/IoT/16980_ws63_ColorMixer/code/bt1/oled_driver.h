#ifndef __OLED_DRIVER_H
#define __OLED_DRIVER_H

#include <stdint.h>
#include "oledfont.h" // 包含 FontDef 结构体定义

// ----------------- OLED屏幕尺寸配置 -----------------
#define OLED_WIDTH  128
#define OLED_HEIGHT 64
extern uint8_t g_oled_gram[OLED_WIDTH][OLED_HEIGHT / 8];
// ----------------- 公共函数声明 -----------------

/**
 * @brief 初始化OLED屏幕
 */
void OLED_Init(void);

/**
 * @brief 清空整个屏幕
 */
void OLED_Clear(void);

/**
 * @brief 将显存缓冲区的内容更新到OLED屏幕上
 */
void OLED_Refresh(void);

/**
 * @brief 打开OLED显示
 */
void OLED_DisPlay_On(void);

/**
 * @brief 关闭OLED显示 (进入休眠)
 */
void OLED_DisPlay_Off(void);

/**
 * @brief 在指定坐标画一个点
 * @param x - X坐标 (0 ~ 127)
 * @param y - Y坐标 (0 ~ 63)
 * @param mode - 模式 (1: 点亮; 0: 熄灭)
 */
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t mode);

/**
 * @brief 在指定位置显示一个ASCII字符
 * @param x - 起始X坐标
 * @param y - 起始Y坐标
 * @param chr - 要显示的字符
 * @param font - 字体结构体 (例如 Font_7x10, Font_11x18)
 * @param mode - 模式 (1: 正常显示; 0: 反白显示)
 */
void OLED_ShowChar(uint8_t x, uint8_t y, char chr, FontDef font, uint8_t mode);

/**
 * @brief 在指定位置显示字符串
 * @param x - 起始X坐标
 * @param y - 起始Y坐标
 * @param str - 要显示的字符串指针
 * @param font - 字体结构体
 * @param mode - 模式 (1: 正常; 0: 反白)
 */
void OLED_ShowString(uint8_t x, uint8_t y, const char *str, FontDef font, uint8_t mode);

/**
 * @brief 在指定位置显示数字
 * @param x - 起始X坐标
 * @param y - 起始Y坐标
 * @param num - 要显示的数字 (无符号32位)
 * @param len - 数字的长度
 * @param font - 字体结构体
 * @param mode - 模式 (1: 正常; 0: 反白)
 */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, FontDef font, uint8_t mode);


/**
 * @brief 在指定位置显示一个16x16的汉字
 * @param x - 起始X坐标
 * @param y - 起始Y坐标
 * @param char_index - 汉字在 g_chineseFont16x16 字库中的索引号
 * @param mode - 模式 (1: 正常; 0: 反白)
 */
// In oled_driver.h
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t char_index, uint8_t mode);
void OLED_ShowChineseString(uint8_t x, uint8_t y, const uint8_t *p_str_idx, uint8_t count, uint8_t mode);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);

#endif // __OLED_DRIVER_H
