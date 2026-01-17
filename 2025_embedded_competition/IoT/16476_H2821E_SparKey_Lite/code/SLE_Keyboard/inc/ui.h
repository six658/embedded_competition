
#ifndef UI_H
#define UI_H

//==============================================================================
// 系统头文件
//==============================================================================
#include <stdint.h>
#include <stdbool.h>

//==============================================================================
// 宏定义
//==============================================================================
// 按钮颜色定义
#define BUTTON_NORMAL_COLOR             0x064F          // 按钮正常颜色
#define BUTTON_PRESSED_COLOR            0xF800          // 按钮按下颜色(红色) - 现在主要用于边框
#define BUTTON_BORDER_COLOR             0xFFFF          // 按钮正常边框颜色(白色)
#define BUTTON_PRESSED_BORDER           0xF800          // 按钮按下边框颜色(红色)

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief 按钮信息结构体
 */
typedef struct {
    uint8_t x;                                          // 按钮X坐标
    uint8_t y;                                          // 按钮Y坐标
    uint8_t width;                                      // 按钮宽度
    uint8_t height;                                     // 按钮高度
    uint8_t radius;                                     // 按钮圆角半径
} ui_button_info_t;

/**
 * @brief 按钮位置枚举
 */
typedef enum {
    BUTTON_TOP_LEFT = 1,                                // 左上按钮
    BUTTON_TOP_RIGHT,                                   // 右上按钮
    BUTTON_BOTTOM_LEFT,                                 // 左下按钮
    BUTTON_BOTTOM_RIGHT,                                // 右下按钮
} button_position_t;

//==============================================================================
// 静态变量定义
//==============================================================================
/**
 * @brief 按钮位置信息表
 */
static const ui_button_info_t button_positions[4] = {
    {50, 10, 45, 45, 8},                               // 左上按钮
    {105, 10, 45, 45, 8},                              // 右上按钮
    {50, 65, 45, 45, 8},                               // 左下按钮
    {105, 65, 45, 45, 8}                               // 右下按钮
};

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 绘制背景
 */
void draw_background(void);

/**
 * @brief 显示工作模式界面
 */
void screen_work(void);

/**
 * @brief 显示居家模式界面
 */
void screen_home(void);

/**
 * @brief 显示追剧模式界面
 */
void screen_relax(void);

/**
 * @brief 工作模式按钮A状态变化
 * @param state 状态（0或1）
 */
void screen_work_button_a_change(int state);

/**
 * @brief 工作模式按钮B状态变化
 * @param state 状态（0或1）
 */
void screen_work_button_b_change(int state);

/**
 * @brief 居家模式LED状态显示
 * @param state 状态（0或1）
 */
void screen_home_led(int state);

/**
 * @brief 绘制按钮圆角边框
 * @param button_id 按钮ID
 * @param border_color 边框颜色
 * @param border_width 边框宽度
 */
void draw_button_rounded_border(button_position_t button_id, uint16_t border_color, uint8_t border_width);

/**
 * @brief 按钮按下反馈效果
 * @param button_id 按钮ID
 */
void button_press_feedback(button_position_t button_id);

#endif // UI_H