
#ifndef TFT_H
#define TFT_H

//==============================================================================
// 系统头文件
//==============================================================================
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "boards.h"
#include "pinctrl.h"
#include "gpio.h"
#include <stdbool.h>

//==============================================================================
// 项目头文件
//==============================================================================
#include "ui.h"

//==============================================================================
// 宏定义
//==============================================================================
// SPI引脚定义
#define SPI_CS_PIN                      13              // SPI片选引脚
#define SPI_RST_MASTER_PIN              12              // SPI复位引脚
#define SPI_SDA_MASTER_PIN              11              // SPI数据引脚
#define SPI_CLK_MASTER_PIN              14              // SPI时钟引脚
#define SPI_DC_MASTER_PIN               15              // SPI数据/命令引脚
#define SPI_MASTER_BUS_ID               0               // SPI总线ID

// ST7735S 160x128横屏显示配置
#define LCD_WIDTH                       160             // LCD宽度
#define LCD_HEIGHT                      128             // LCD高度

// TFT屏幕SPI引脚控制宏定义
#define LCD_SCL_HIGH                    uapi_gpio_set_val(SPI_CLK_MASTER_PIN, GPIO_LEVEL_HIGH)
#define LCD_SCL_LOW                     uapi_gpio_set_val(SPI_CLK_MASTER_PIN, GPIO_LEVEL_LOW)
#define LCD_SDA_HIGH                    uapi_gpio_set_val(SPI_SDA_MASTER_PIN, GPIO_LEVEL_HIGH)
#define LCD_SDA_LOW                     uapi_gpio_set_val(SPI_SDA_MASTER_PIN, GPIO_LEVEL_LOW)
#define LCD_CS_HIGH                     uapi_gpio_set_val(SPI_CS_PIN, GPIO_LEVEL_HIGH)
#define LCD_CS_LOW                      uapi_gpio_set_val(SPI_CS_PIN, GPIO_LEVEL_LOW)
#define LCD_DC_HIGH                     uapi_gpio_set_val(SPI_DC_MASTER_PIN, GPIO_LEVEL_HIGH)
#define LCD_DC_LOW                      uapi_gpio_set_val(SPI_DC_MASTER_PIN, GPIO_LEVEL_LOW)
#define LCD_RESET_HIGH                  uapi_gpio_set_val(SPI_RST_MASTER_PIN, GPIO_LEVEL_HIGH)
#define LCD_RESET_LOW                   uapi_gpio_set_val(SPI_RST_MASTER_PIN, GPIO_LEVEL_LOW)

// SPI配置参数
#define SPI_SLAVE_NUM                   1               // SPI从设备数量
#define SPI_CLK_POLARITY                0               // SPI时钟极性
#define SPI_CLK_PHASE                   0               // SPI时钟相位
#define SPI_FRAME_FORMAT                0               // SPI帧格式
#define SPI_FRAME_FORMAT_STANDARD       0               // SPI标准帧格式
#define SPI_TMOD                        0               // SPI传输模式
#define SPI_WAIT_CYCLES                 0x10            // SPI等待周期
#define SPI_BUS_0                       0               // SPI总线0

// 常用颜色定义 (RGB565格式)
#define COLOR_BLACK                     0x0000          // 黑色
#define COLOR_WHITE                     0xFFFF          // 白色
#define COLOR_RED                       0xF800          // 红色
#define COLOR_GREEN                     0x07E0          // 绿色
#define COLOR_BLUE                      0x001F          // 蓝色
#define COLOR_YELLOW                    0xFFE0          // 黄色
#define COLOR_CYAN                      0x07FF          // 青色
#define COLOR_MAGENTA                   0xF81F          // 洋红色
#define COLOR_GRAY                      0x7BEF          // 灰色

// 字体大小定义
#define FONT_SIZE_16                    16              // 16x16像素汉字
#define FONT_SIZE_12                    12              // 12x12像素汉字
#define FONT_SIZE_8                     8               // 8x16像素ASCII字符

// 兼容性定义（保持向后兼容）
#define WHITE                           COLOR_WHITE     // 白色兼容定义

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief SPI初始化引脚配置
 */
void app_spi_init_pin(void);

/**
 * @brief SPI主机初始化配置
 */
void app_spi_master_init_config(void);

/**
 * @brief LCD复位函数
 */
void lcd_reset(void);

/**
 * @brief ST7735S写入8位数据
 * @param dat 要写入的数据
 */
void ST7735S_write_data8(uint8_t dat);

/**
 * @brief ST7735S写入16位颜色数据
 * @param color 要写入的颜色
 */
void ST7735S_write_data16(uint16_t color);

/**
 * @brief ST7735S写入命令
 * @param cmd 要写入的命令
 */
void ST7735S_write_cmd(uint8_t cmd);

/**
 * @brief LCD初始化
 */
void LCD_init(void);

/**
 * @brief LCD设置显示区域地址
 * @param x1 起始X坐标
 * @param y1 起始Y坐标
 * @param x2 结束X坐标
 * @param y2 结束Y坐标
 */
void LCD_set_address(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);

/**
 * @brief LCD画点
 * @param x X坐标
 * @param y Y坐标
 * @param color 颜色
 */
void LCD_draw_pixel(uint8_t x, uint8_t y, uint16_t color);

/**
 * @brief LCD全屏显示颜色
 * @param color 要显示的颜色
 */
void LCD_display_full(uint16_t color);

/**
 * @brief LCD区域显示颜色
 * @param x1 起始X坐标
 * @param y1 起始Y坐标
 * @param x2 结束X坐标
 * @param y2 结束Y坐标
 * @param color 要显示的颜色
 */
void LCD_display(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint16_t color);

/**
 * @brief 显示图像
 * @param p 图像数据指针
 * @param x X坐标
 * @param y Y坐标
 * @param width 图像宽度
 * @param height 图像高度
 */
void showimage(const unsigned char *p, uint8_t x, uint8_t y, uint8_t width, uint8_t height);

/**
 * @brief LCD显示中文字符
 * @param x X坐标
 * @param y Y坐标
 * @param chinese_char 中文字符
 * @param color 前景色
 * @param bg_color 背景色
 */
void LCD_show_chinese_char(uint8_t x, uint8_t y, const char *chinese_char, uint16_t color, uint16_t bg_color);

/**
 * @brief LCD显示中文字符串
 * @param x X坐标
 * @param y Y坐标
 * @param chinese_string 中文字符串
 * @param color 前景色
 * @param bg_color 背景色
 */
void LCD_show_chinese_string(uint8_t x, uint8_t y, const char *chinese_string, uint16_t color, uint16_t bg_color);

/**
 * @brief LCD显示ASCII字符
 * @param x X坐标
 * @param y Y坐标
 * @param ascii_char ASCII字符
 * @param color 前景色
 * @param bg_color 背景色
 */
void LCD_show_ascii_char(uint8_t x, uint8_t y, char ascii_char, uint16_t color, uint16_t bg_color);

/**
 * @brief LCD显示字符串
 * @param x X坐标
 * @param y Y坐标
 * @param string 字符串
 * @param color 前景色
 * @param bg_color 背景色
 */
void LCD_show_string(uint8_t x, uint8_t y, const char *string, uint16_t color, uint16_t bg_color);

/**
 * @brief 查找ASCII字符索引
 * @param ch 要查找的字符
 * @return 字符索引
 */
int find_ascii_index(char ch);

/**
 * @brief LCD绘制圆角矩形按钮
 * @param x X坐标
 * @param y Y坐标
 * @param width 宽度
 * @param height 高度
 * @param radius 圆角半径
 * @param color 填充颜色
 * @param border_color 边框颜色
 * @param border_width 边框宽度
 */
void LCD_draw_rounded_rect_button(uint8_t x, uint8_t y, uint8_t width, uint8_t height,
                                  uint8_t radius, uint16_t color, uint16_t border_color,
                                  uint8_t border_width);

/**
 * @brief LCD显示缩放中文字符
 * @param x X坐标
 * @param y Y坐标
 * @param chinese_char 中文字符
 * @param color 前景色
 * @param bg_color 背景色
 * @param scale 缩放倍数
 */
void LCD_show_chinese_char_scaled(uint8_t x, uint8_t y, const char *chinese_char,
                                  uint16_t color, uint16_t bg_color, uint8_t scale);

/**
 * @brief 绘制垂直英文单词
 * @param word 英文单词
 * @param start_y 起始Y坐标
 */
void draw_vertical_english_word(const char *word, uint8_t start_y);

/**
 * @brief LCD设置初始化
 */
void LCD_setup_init(void);

#endif // TFT_H