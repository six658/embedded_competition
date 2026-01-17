

//==============================================================================
// 项目头文件
//==============================================================================
#include "chinese_font.h"
#include "tft.h"
#include "ui.h"
#include "font.h"

//==============================================================================
// 宏定义
//==============================================================================
#define UI_LOG                          "[UI]"          // UI日志标签

// 按钮位置和尺寸定义
#define BUTTON_WIDTH                    45              // 按钮宽度
#define BUTTON_HEIGHT                   45              // 按钮高度
#define BUTTON_RADIUS                   8               // 按钮圆角半径
#define BUTTON_BORDER_WIDTH             2               // 按钮边框宽度

// 按钮位置定义
#define BUTTON_TOP_LEFT_X               50              // 左上按钮X坐标
#define BUTTON_TOP_LEFT_Y               10              // 左上按钮Y坐标
#define BUTTON_TOP_RIGHT_X              105             // 右上按钮X坐标
#define BUTTON_TOP_RIGHT_Y              10              // 右上按钮Y坐标
#define BUTTON_BOTTOM_LEFT_X            50              // 左下按钮X坐标
#define BUTTON_BOTTOM_LEFT_Y            65              // 左下按钮Y坐标
#define BUTTON_BOTTOM_RIGHT_X           105             // 右下按钮X坐标
#define BUTTON_BOTTOM_RIGHT_Y           65              // 右下按钮Y坐标

// 颜色定义
#define BUTTON_FILL_COLOR               0x064F          // 按钮填充颜色
#define BUTTON_BORDER_COLOR             0xFFFF          // 按钮边框颜色(白色)
#define BUTTON_PRESSED_BORDER           0xF800          // 按钮按下边框颜色(红色)
#define TEXT_COLOR                      0xFFFF          // 文字颜色(白色)
#define BACKGROUND_COLOR                0x064F          // 背景颜色

// 文字位置偏移
#define TEXT_OFFSET_X                   7               // 文字X偏移
#define TEXT_OFFSET_Y                   15              // 文字Y偏移

// 大字符显示位置
#define LARGE_CHAR_X                    4               // 大字符X坐标
#define LARGE_CHAR_Y1                   60              // 第一个大字符Y坐标
#define LARGE_CHAR_Y2                   94              // 第二个大字符Y坐标
#define LARGE_CHAR_SCALE                2               // 大字符放大倍数

// 左侧面板尺寸
#define LEFT_PANEL_WIDTH                39              // 左侧面板宽度
#define LEFT_PANEL_HEIGHT               127             // 左侧面板高度
#define SEPARATOR_LINE_X                38              // 分隔线X坐标

// 英文文字位置
#define ENGLISH_WORD_Y                  8               // 英文文字Y坐标

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 绘制背景界面
 * @note 绘制基础的背景图片和四个圆角矩形按钮
 */
void draw_background(void)
{
    // 显示背景图片
    showimage(font, 0, 0, 160, 128);
    
    // 绘制左侧面板背景
    LCD_display(0, 0, LEFT_PANEL_WIDTH, LEFT_PANEL_HEIGHT, BACKGROUND_COLOR);

    // 绘制四个圆角矩形按钮
    // 左上角按钮
    LCD_draw_rounded_rect_button(BUTTON_TOP_LEFT_X, BUTTON_TOP_LEFT_Y, 
                                 BUTTON_WIDTH, BUTTON_HEIGHT,
                                 BUTTON_RADIUS, BUTTON_FILL_COLOR, 
                                 BUTTON_BORDER_COLOR, BUTTON_BORDER_WIDTH);

    // 右上角按钮
    LCD_draw_rounded_rect_button(BUTTON_TOP_RIGHT_X, BUTTON_TOP_RIGHT_Y, 
                                 BUTTON_WIDTH, BUTTON_HEIGHT,
                                 BUTTON_RADIUS, BUTTON_FILL_COLOR, 
                                 BUTTON_BORDER_COLOR, BUTTON_BORDER_WIDTH);

    // 左下角按钮
    LCD_draw_rounded_rect_button(BUTTON_BOTTOM_LEFT_X, BUTTON_BOTTOM_LEFT_Y, 
                                 BUTTON_WIDTH, BUTTON_HEIGHT,
                                 BUTTON_RADIUS, BUTTON_FILL_COLOR, 
                                 BUTTON_BORDER_COLOR, BUTTON_BORDER_WIDTH);

    // 右下角按钮
    LCD_draw_rounded_rect_button(BUTTON_BOTTOM_RIGHT_X, BUTTON_BOTTOM_RIGHT_Y, 
                                 BUTTON_WIDTH, BUTTON_HEIGHT,
                                 BUTTON_RADIUS, BUTTON_FILL_COLOR, 
                                 BUTTON_BORDER_COLOR, BUTTON_BORDER_WIDTH);

    // 绘制右边界分隔线
    LCD_display(SEPARATOR_LINE_X, 0, LEFT_PANEL_WIDTH, LEFT_PANEL_HEIGHT, BUTTON_BORDER_COLOR);
}

/**
 * @brief 显示工作模式界面
 * @note 显示"WORK"英文标题、"办公"中文标题和四个功能按钮
 */
void screen_work(void)
{
    // 绘制垂直英文标题"WORK"
    draw_vertical_english_word("WORK", ENGLISH_WORD_Y);
    
    // 显示两个放大的汉字作为模式标识
    LCD_show_chinese_char_scaled(LARGE_CHAR_X, LARGE_CHAR_Y1, "办", 
                                 TEXT_COLOR, BACKGROUND_COLOR, LARGE_CHAR_SCALE);
    LCD_show_chinese_char_scaled(LARGE_CHAR_X, LARGE_CHAR_Y2, "公", 
                                 TEXT_COLOR, BACKGROUND_COLOR, LARGE_CHAR_SCALE);

    // 显示四个按钮的功能标签
    LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
                           "锁屏", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_TOP_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_RIGHT_Y + TEXT_OFFSET_Y, 
                           "复制", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_BOTTOM_LEFT_X + TEXT_OFFSET_X, 
                           BUTTON_BOTTOM_LEFT_Y + TEXT_OFFSET_Y, 
                           "截屏", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_BOTTOM_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_BOTTOM_RIGHT_Y + TEXT_OFFSET_Y, 
                           "切屏", TEXT_COLOR, BUTTON_FILL_COLOR);
}

/**
 * @brief 工作模式按钮A状态变化处理
 * @param state 按钮状态：1-按下(解锁)，0-释放(锁屏)
 */
void screen_work_button_a_change(int state)
{
    if(state) {
        // 按钮按下状态，显示"解锁"
        LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
                               BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
                               "解锁", TEXT_COLOR, BUTTON_FILL_COLOR);
    } else {
        // 按钮释放状态，显示"锁屏"
        LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
                               BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
                               "锁屏", TEXT_COLOR, BUTTON_FILL_COLOR);
    }
}

/**
 * @brief 工作模式按钮B状态变化处理
 * @param state 按钮状态：1-按下(粘贴)，0-释放(复制)
 */
void screen_work_button_b_change(int state)
{
    if(state) {
        // 按钮按下状态，显示"粘贴"
 LCD_show_chinese_string(BUTTON_TOP_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_RIGHT_Y + TEXT_OFFSET_Y, 
                           "粘贴", TEXT_COLOR, BUTTON_FILL_COLOR);
    } else {
        // 按钮释放状态，显示"复制"
 LCD_show_chinese_string(BUTTON_TOP_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_RIGHT_Y + TEXT_OFFSET_Y, 
                           "复制", TEXT_COLOR, BUTTON_FILL_COLOR);
    }
}

/**
 * @brief 显示居家模式界面
 * @note 显示"HOME"英文标题、"家居"中文标题和四个智能家居控制按钮
 */
void screen_home(void)
{
    // 绘制垂直英文标题"HOME"
    draw_vertical_english_word("HOME", ENGLISH_WORD_Y);
    
    // 显示两个放大的汉字作为模式标识
    LCD_show_chinese_char_scaled(LARGE_CHAR_X, LARGE_CHAR_Y1, "家", 
                                 TEXT_COLOR, BACKGROUND_COLOR, LARGE_CHAR_SCALE);
    LCD_show_chinese_char_scaled(LARGE_CHAR_X, LARGE_CHAR_Y2, "居", 
                                 TEXT_COLOR, BACKGROUND_COLOR, LARGE_CHAR_SCALE);

    // 显示四个智能家居控制按钮的功能标签
    LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
                           "门禁", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_TOP_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_RIGHT_Y + TEXT_OFFSET_Y, 
                           "灯具", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_BOTTOM_LEFT_X + TEXT_OFFSET_X, 
                           BUTTON_BOTTOM_LEFT_Y + TEXT_OFFSET_Y, 
                           "空调", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_BOTTOM_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_BOTTOM_RIGHT_Y + TEXT_OFFSET_Y, 
                           "风扇", TEXT_COLOR, BUTTON_FILL_COLOR);
}

// /**
//  * @brief 居家模式LED状态变化处理
//  * @param state LED状态：1-开启(关灯)，0-关闭(开灯)
//  */
// void screen_home_led(int state)
// {
//     if(state) {
//         // LED开启状态，显示"关灯"
//         LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
//                                BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
//                                "关灯", TEXT_COLOR, BUTTON_FILL_COLOR);
//     } else {
//         // LED关闭状态，显示"开灯"
//         LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
//                                BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
//                                "开灯", TEXT_COLOR, BUTTON_FILL_COLOR);
//     }
// }

/**
 * @brief 显示追剧模式界面
 * @note 显示"PLAY"英文标题、"娱乐"中文标题和四个方向控制按钮
 */
void screen_relax(void)
{
    // 绘制垂直英文标题"PLAY"
    draw_vertical_english_word("PLAY", ENGLISH_WORD_Y);
    
    // 显示两个放大的汉字作为模式标识
    LCD_show_chinese_char_scaled(LARGE_CHAR_X, LARGE_CHAR_Y1, "娱", 
                                 TEXT_COLOR, BACKGROUND_COLOR, LARGE_CHAR_SCALE);
    LCD_show_chinese_char_scaled(LARGE_CHAR_X, LARGE_CHAR_Y2, "乐", 
                                 TEXT_COLOR, BACKGROUND_COLOR, LARGE_CHAR_SCALE);

    // 显示四个方向控制按钮的功能标签
    LCD_show_chinese_string(BUTTON_TOP_LEFT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_LEFT_Y + TEXT_OFFSET_Y, 
                           "上键", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_TOP_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_TOP_RIGHT_Y + TEXT_OFFSET_Y, 
                           "下键", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_BOTTOM_LEFT_X + TEXT_OFFSET_X, 
                           BUTTON_BOTTOM_LEFT_Y + TEXT_OFFSET_Y, 
                           "左键", TEXT_COLOR, BUTTON_FILL_COLOR);
    LCD_show_chinese_string(BUTTON_BOTTOM_RIGHT_X + TEXT_OFFSET_X, 
                           BUTTON_BOTTOM_RIGHT_Y + TEXT_OFFSET_Y, 
                           "右键", TEXT_COLOR, BUTTON_FILL_COLOR);
}

/**
 * @brief 绘制按钮圆角边框
 * @param button_id 按钮ID (1-4对应四个按钮位置)
 * @param border_color 边框颜色
 * @param border_width 边框宽度
 * @note 使用像素级算法绘制圆角边框，支持不同的边框宽度和颜色
 */
void draw_button_rounded_border(button_position_t button_id, uint16_t border_color, uint8_t border_width)
{
    // 参数有效性检查
    if (button_id < BUTTON_TOP_LEFT || button_id > BUTTON_BOTTOM_RIGHT) {
        osal_printk("Invalid button_id: %d\n", button_id);
        return;
    }

    // 获取按钮信息(修正数组索引：button_id从1开始，数组从0开始)
    const ui_button_info_t *btn = &button_positions[button_id - 1];
    uint8_t radius = btn->radius;
    uint8_t x = btn->x;
    uint8_t y = btn->y;
    uint8_t width = btn->width;
    uint8_t height = btn->height;

    // 圆角边框绘制算法变量
    uint8_t i, j;
    int16_t dx, dy, distance_sq, radius_sq;
    int16_t inner_radius_sq = (radius - border_width) * (radius - border_width);

    // 计算半径的平方，避免开方运算提高性能
    radius_sq = radius * radius;

    // 遍历按钮区域内的每个像素
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            uint8_t pixel_x = x + j;
            uint8_t pixel_y = y + i;
            bool is_border_pixel = false;
            bool is_inside = true;

            // 判断当前像素是否在四个圆角区域内
            if ((i < radius && j < radius) ||                   // 左上角
                (i < radius && j >= width - radius) ||          // 右上角
                (i >= height - radius && j < radius) ||         // 左下角
                (i >= height - radius && j >= width - radius))  // 右下角
            {
                // 计算到对应圆心的距离
                if (i < radius && j < radius) {
                    // 左上角圆心位置
                    dx = j - radius;
                    dy = i - radius;
                } else if (i < radius && j >= width - radius) {
                    // 右上角圆心位置
                    dx = j - (width - radius - 1);
                    dy = i - radius;
                } else if (i >= height - radius && j < radius) {
                    // 左下角圆心位置
                    dx = j - radius;
                    dy = i - (height - radius - 1);
                } else {
                    // 右下角圆心位置
                    dx = j - (width - radius - 1);
                    dy = i - (height - radius - 1);
                }

                // 计算距离的平方
                distance_sq = dx * dx + dy * dy;

                // 如果距离大于圆角半径，则不是有效像素
                if (distance_sq > radius_sq) {
                    is_inside = false;
                } else if (distance_sq > inner_radius_sq) {
                    // 如果在边框范围内（圆角区域）
                    is_border_pixel = true;
                }
            } else {
                // 非圆角区域，判断是否为边框
                if (i < border_width || i >= height - border_width ||
                    j < border_width || j >= width - border_width) {
                    is_border_pixel = true;
                }
            }

            // 只绘制边框像素
            if (is_inside && is_border_pixel) {
                LCD_draw_pixel(pixel_x, pixel_y, border_color);
            }
        }
    }
}

/**
 * @brief 按钮按下反馈效果
 * @param button_id 按钮ID (1-4对应四个按钮位置)
 * @note 快速改变按钮边框颜色以提供视觉反馈
 */
void button_press_feedback(button_position_t button_id)
{
    // 1. 立即改变边框为红色并加粗，提供按下反馈
    draw_button_rounded_border(button_id, BUTTON_PRESSED_BORDER, 2);
    
    // 2. 恢复正常边框颜色和宽度
    draw_button_rounded_border(button_id, BUTTON_BORDER_COLOR, 2);
}