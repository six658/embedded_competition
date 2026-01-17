/**
 * @file menu_app.h
 * @version 5.0 (Final Architecture)
 * @brief Public interface for the generic, data-driven menu engine.
 */

#ifndef MENU_APP_H
#define MENU_APP_H

#include <stdint.h>
#include "oledfont.h" // For FontDef

// --- 枚举和结构体定义 ---

// 光标样式枚举
typedef enum {
    CURSOR_STYLE_REVERSE,      // 反相矩形
    CURSOR_STYLE_RECTANGLE,    // 空心矩形
} CursorStyle_t;

// 菜单选项结构体
typedef struct Option_Class {
    const char* String;     // 选项显示的字符串
    void (*func)(void);     // 关联的功能函数指针
    uint8_t StrLenPixels;   // (内部使用) 字符串的像素宽度
} Option_Class_t;

// 菜单全局属性结构体
typedef struct MenuProperty {
    float Cursor_Actual_Y;      // 光标实时的Y轴坐标
    float Cursor_Actual_W;      // 光标实时的宽度
    CursorStyle_t CursorStyle;  // 光标风格
    float AnimSpeed;            // 动画速度系数 (0.0 to 1.0)
    FontDef* Font;              // 当前使用的字体
    uint8_t Line_Height;        // 行高
    uint8_t Margin;             // 页边距
    uint8_t Window_X;           // 菜单窗口坐标
    uint8_t Window_Y;
    uint8_t Window_W;           // 菜单窗口尺寸
    uint8_t Window_H;
} MenuProperty_t;


// --- 公共函数声明 ---

/**
 * @brief 运行一个菜单列表（核心引擎）
 * @param Option_List 指向一个菜单选项数组的指针.
 */
void Menu_Run(Option_Class_t *Option_List);

// 主菜单函数
void Menu_RunMainMenu(void);

#endif // MENU_APP_H 