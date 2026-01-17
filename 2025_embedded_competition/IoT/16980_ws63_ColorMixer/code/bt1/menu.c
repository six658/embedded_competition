/**
 * @file menu.c
 * @version 4.2 (User-modified)
 * @brief Core engine for the menu system. Handles rendering and input.
 */
#include "menu.h"
#include "oled_driver.h"
#include "key_test.h"
#include "cmsis_os2.h"
#include <string.h>
#include <stdio.h>

// --- 内部函数声明 ---
static int Menu_ReadKey(void);
static void Menu_ShowCursor(float Target_X, float Target_Y, float Target_W, float Target_H);
static uint8_t Menu_GetStringWidth(const char *str);

// --- 全局菜单属性变量 (已修改) ---
struct MenuProperty Menu_Global = {
    .Cursor_Actual_X = 0,
    .Cursor_Actual_Y = 0,
    .Cursor_Actual_W = 0,
    .Cursor_Actual_H = 0,
    .CursorStyle = REVERSE,
    .Cursor_ActSpeed = 0.2f,
    .Slide_ActSpeed = 0.2f,
    .Font = &Font_7x10,
    .Line_Height = 12,
    // FIX: 顶部边距改为 1，使菜单从 Y=1 像素行开始
    .Layout_Margin = 1,
    .Window_X = 0,
    .Window_Y = 0,
    .Window_W = 128,
    .Window_H = 64,
};

// --- 输入处理 ---
static int Menu_ReadKey(void) {
    for (int i = 0; i < KT_ID_MAX; i++) {
        if (key_get_event((KT_ID_t)i) == KT_EVENT_CLICK) {
            const char* key_name = key_get_name((KT_ID_t)i);
            if (strcmp(key_name, "UP") == 0) return 1;
            if (strcmp(key_name, "DOWN") == 0) return 2;
            if (strcmp(key_name, "OK") == 0) return 3;
            if (strcmp(key_name, "BACK") == 0) return 4;
        }
    }
    return 0;
}

// --- 动画与渲染 ---

static uint8_t Menu_GetStringWidth(const char *str) {
    return strlen(str) * Menu_Global.Font->FontWidth;
}

static void Menu_ShowCursor(float Target_X, float Target_Y, float Target_W, float Target_H) {
    Menu_Global.Cursor_Actual_X = Target_X;
    Menu_Global.Cursor_Actual_Y = Target_Y;
    Menu_Global.Cursor_Actual_W = Target_W;
    Menu_Global.Cursor_Actual_H = Target_H;

    for (int y = (int)Menu_Global.Cursor_Actual_Y; y < (int)(Menu_Global.Cursor_Actual_Y + Menu_Global.Cursor_Actual_H); ++y) {
        for (int x = (int)Menu_Global.Cursor_Actual_X; x < (int)(Menu_Global.Cursor_Actual_X + Menu_Global.Cursor_Actual_W); ++x) {
            if (x >= OLED_WIDTH || y >= OLED_HEIGHT) continue;
            uint8_t page = y / 8;
            uint8_t bit_pos = y % 8;
            g_oled_gram[x][page] ^= (1 << bit_pos);
        }
    }
}

/**
 * @brief 核心菜单引擎 (已修改)
 */
void Menu_RunMenu(Option_Class_t *Option_List) {
    int8_t roll_event = 0;
    int8_t selected_index = 0; 
    int8_t cursor_line = 0;
    float scroll_offset = 0; 

    int8_t option_max_num = 0;
    for (option_max_num = 0; Option_List[option_max_num].String[0] != '.'; option_max_num++);
    
    for (int i = 0; i < option_max_num; i++) {
        Option_List[i].StrLen = Menu_GetStringWidth(Option_List[i].String);
    }

    int8_t visible_lines = (Menu_Global.Window_H - Menu_Global.Layout_Margin * 2) / Menu_Global.Line_Height;

    Menu_Global.Cursor_Actual_Y = Menu_Global.Window_Y + Menu_Global.Layout_Margin;
    Menu_Global.Cursor_Actual_H = Menu_Global.Line_Height;

    while (1) {
        roll_event = Menu_ReadKey();
        
        if (roll_event == 1) { // UP
            if (selected_index > 0) selected_index--;
        } else if (roll_event == 2) { // DOWN
            if (selected_index < (option_max_num - 1)) selected_index++;
        } else if (roll_event == 3) { // OK
            if (Option_List[selected_index].func) {
                Option_List[selected_index].func();
            }
        } else if (roll_event == 4) { // BACK
            if (strcmp(Option_List[0].String, "[back]") == 0) {
                return;
            }
        }

        cursor_line = selected_index - (int)(scroll_offset / Menu_Global.Line_Height);
        
        if (cursor_line < 0) {
            scroll_offset = selected_index * Menu_Global.Line_Height;
            cursor_line = 0;
        }
        else if (cursor_line >= visible_lines) {
            scroll_offset = (selected_index - visible_lines + 1) * Menu_Global.Line_Height;
            cursor_line = visible_lines - 1;
        }
        
        OLED_Clear();

        // FIX: 计算文本垂直居中的偏移量
        uint8_t text_y_offset = (Menu_Global.Line_Height - Menu_Global.Font->FontHeight) / 2;

        for (int i = 0; i < option_max_num; i++) {
            // 计算每一行选项的顶部Y坐标
            int16_t line_top_y = Menu_Global.Window_Y + Menu_Global.Layout_Margin + (i * Menu_Global.Line_Height) - (int16_t)scroll_offset;
            
            // 只绘制在屏幕范围内的项
            if (line_top_y > -Menu_Global.Line_Height && line_top_y < Menu_Global.Window_H) {
                // 将文本绘制在行区域的中间
                OLED_ShowString(Menu_Global.Window_X + Menu_Global.Layout_Margin, 
                                line_top_y + text_y_offset, 
                                Option_List[i].String, 
                                *Menu_Global.Font, 
                                1);
            }
        }
        
        // 绘制光标 (光标位置不变，覆盖整行)
        Menu_ShowCursor(
            Menu_Global.Window_X,
            Menu_Global.Window_Y + Menu_Global.Layout_Margin + cursor_line * Menu_Global.Line_Height,
            Menu_Global.Window_W,
            Menu_Global.Line_Height
        );

        OLED_Refresh();
        osDelay(5); 
    }
} 