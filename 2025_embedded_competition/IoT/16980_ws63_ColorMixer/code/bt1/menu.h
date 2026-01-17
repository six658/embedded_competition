/**
 * @file menu.h
 * @version 4.0 (Advanced Engine)
 * @brief Public interface for the advanced, data-driven menu system.
 */

#ifndef MENU_H
#define MENU_H

#include <stdint.h>
#include "oledfont.h" // For FontDef

// --- 枚举和结构体定义 ---

// 光标样式枚举
typedef enum {
    REVERSE,      // 反相矩形
    RECTANGLE,    // 空心矩形
    LINE          // 下划线
} CursorStyle_t;

// 菜单选项结构体
typedef struct Option_Class {
    const char* String;     // 选项显示的字符串
    void (*func)(void);     // 关联的功能函数指针
    uint8_t StrLen;         // (内部使用) 字符串的显示长度
} Option_Class_t;

// 菜单全局属性结构体
typedef struct MenuProperty {
    float Cursor_Actual_X, Cursor_Actual_Y; // 光标实时坐标
    float Cursor_Actual_W, Cursor_Actual_H; // 光标实时尺寸
    CursorStyle_t CursorStyle;              // 光标风格
    float Cursor_ActSpeed;                  // 光标动画速度系数
    float Slide_ActSpeed;                   // 菜单滚动动画速度系数
    FontDef *Font;                          // 当前使用的字体
    uint8_t Line_Height;                    // 行高
    uint8_t Layout_Margin;                  // 页边距
    uint8_t Window_X, Window_Y;             // 菜单窗口坐标
    uint8_t Window_W, Window_H;             // 菜单窗口尺寸
} MenuProperty_t;


// --- 公共函数声明 ---

// 运行一个菜单列表（核心引擎）
void Menu_RunMenu(Option_Class_t *Option_List);

// 运行主菜单（应用程序入口）
void Menu_RunMainMenu(void);

#endif // MENU_H 