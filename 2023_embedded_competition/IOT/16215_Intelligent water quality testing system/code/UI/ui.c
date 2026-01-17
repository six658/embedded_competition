/*
 * ui.c
 *
 * created: 2023/4/11
 *  author:
 */
#include "main.h"
#include "../lvgl-v8.3/lvgl.h"
#include "ui.h"
#include "./function/function.h"
// #include "led.h"
// 任务切换界面控件
lv_obj_t *task_Screen1;
lv_obj_t *task_Panel1;
lv_obj_t *task_Button1;
lv_obj_t *task_Label1;
lv_obj_t *task_Button2;
lv_obj_t *task_Label2;
lv_obj_t *task_Button3;
lv_obj_t *task_Label3;
lv_obj_t *task_Button4;
lv_obj_t *task_Label4;
lv_obj_t *task_Button5;
lv_obj_t *task_Label5;
lv_obj_t *task_Button6;
lv_obj_t *task_Label6;
lv_obj_t *task_Label7;
lv_obj_t *task_Label8;
lv_obj_t *task_Label9;
lv_obj_t *task_Label10;
lv_obj_t *task_Img;
static void task_event_callback(lv_event_t *event);

// 显示图形界面控件
lv_obj_t *draw_Screen;
lv_obj_t *canvas;


// 图表控件（曲线图）
lv_obj_t *Chart;
lv_obj_t *chart_Panel;
lv_chart_series_t *Chart_series_1;
lv_chart_series_t *Chart_series_2;

lv_obj_t *Keyboard_panel;
lv_obj_t *Keyboard;
lv_obj_t *Keyboard_TextArea;
static void Keyboard_event_callback(lv_event_t *event);

lv_obj_t *Screen1;

void ui_init(void)
{
    task_screen_init();
    lv_gui_calculator(task_Screen1, 20, 0);
    lv_gui_password(task_Screen1, 400, 0);
    draw_Slider(task_Screen1, 300, 0);
    draw_Chart(task_Screen1, 100, 0);
    draw_Screen_init();
}


/************************
 * 名称：draw_Screen_init
 * 功能：绘制图形或显示图片专用界面
 * 参数：无
 * 返回：无
 * **********************/
void draw_Screen_init(void)
{
    draw_Screen = lv_obj_create(NULL);                                                               // 屏幕大小
    lv_obj_align(draw_Screen, LV_ALIGN_TOP_LEFT, 0, 0);                                              // 对齐方式几起始坐标
    lv_obj_set_style_bg_color(draw_Screen, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT); // 背景颜色黑色
    // 新建画布
    canvas = lv_canvas_create(draw_Screen);
    // 对齐及位置
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);
    // 下面两行表示画布大小为200*210
    static lv_color_t canvasBuf[(32 * 800) / 8 * 480];
    lv_canvas_set_buffer(canvas, canvasBuf, 800, 480, LV_IMG_CF_TRUE_COLOR);
    // 设置背景色为黑色
    lv_canvas_fill_bg(canvas, lv_color_hex(0x000000), LV_OPA_TRANSP);

    lv_obj_add_flag(canvas, LV_OBJ_FLAG_HIDDEN);
}


/************************
 * 名称：draw_Chart
 * 功能：绘制图表（曲线图）
 * 参数：Screen:需要显示该控件的窗口 x,y--位置
 * 返回：无
 * **********************/
void draw_Chart(lv_obj_t *Screen, lv_coord_t x, lv_coord_t y)
{
    chart_Panel = lv_obj_create(Screen);
    lv_obj_set_size(chart_Panel, 400, 350);             // 设置控件大小
    lv_obj_align(chart_Panel, LV_ALIGN_TOP_LEFT, x, y); // 设置位置及对齐方式
    lv_obj_add_flag(chart_Panel, LV_OBJ_FLAG_HIDDEN);   /// Flags
    lv_obj_set_style_bg_color(chart_Panel, lv_color_hex(0xFFE8E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(chart_Panel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // // 图例
    // lv_obj_t *line1 = lv_line_create(chart_Panel);
    // lv_obj_set_style_line_width(line1, 10, LV_PART_MAIN);
    // lv_obj_set_style_line_color(line1, lv_color_hex(0xFCF703), LV_PART_MAIN);
    // static lv_point_t line_points1[] = {{205, 5}, {225, 5}};
    // lv_line_set_points(line1, line_points1, 2);

    // lv_obj_t *Label1 = lv_label_create(chart_Panel);
    // lv_obj_set_size(Label1, 64, 16);                           // 设置控件大小
    // lv_obj_align_to(Label1, line1, LV_ALIGN_TOP_LEFT, 230, 5); // 设置位置及对齐方式
    // lv_label_set_text(Label1, "解锁");
    // lv_obj_set_style_text_font(Label1, &lv_font_Chinese_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 图例
    lv_obj_t *line2 = lv_line_create(chart_Panel);
    lv_obj_set_style_line_width(line2, 10, LV_PART_MAIN);
    lv_obj_set_style_line_color(line2, lv_color_hex(0xFA0000), LV_PART_MAIN);
    static lv_point_t line_points2[] = {{290, 5}, {310, 5}};
    lv_line_set_points(line2, line_points2, 2);

    lv_obj_t *Label2 = lv_label_create(chart_Panel);
    lv_obj_set_size(Label2, 64, 16);                 // 设置控件大小
    lv_obj_align(Label2, LV_ALIGN_TOP_LEFT, 315, 5); // 设置位置及对齐方式
    lv_label_set_text(Label2, "");//水质
    lv_obj_set_style_text_font(Label2, &lv_font_Chinese_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 表头
    lv_obj_t *Label3 = lv_label_create(chart_Panel);
    lv_obj_set_size(Label3, 64, 16);                // 设置控件大小
    lv_obj_align(Label3, LV_ALIGN_TOP_LEFT, 50, 5); // 设置位置及对齐方式
    lv_label_set_text(Label3, "Current environment");//光照
    lv_obj_set_style_text_font(Label3, &lv_font_Chinese_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 曲线图
    Chart = lv_chart_create(chart_Panel);
    lv_obj_set_size(Chart, 300, 250);                            // 设置控件大小
    lv_obj_align(Chart, LV_ALIGN_TOP_LEFT, 25, 40);              // 位置
    lv_chart_set_type(Chart, LV_CHART_TYPE_LINE);                // 用于设置图表的类型,通过该函数可以将图表分为曲线图、柱状图等多种类型。
    lv_chart_set_range(Chart, LV_CHART_AXIS_SECONDARY_Y, 0, 50); // 右边轴刻度数值范围
    lv_chart_set_range(Chart, LV_CHART_AXIS_PRIMARY_Y, 0, 200);  // 左边轴刻度数值范围
    lv_chart_set_div_line_count(Chart, 10, 10);                  // 设置X，Y轴上的分割线数量为10
    // 设置右边坐标轴上刻度线的长度和数值
    lv_chart_set_axis_tick(Chart, LV_CHART_AXIS_SECONDARY_Y, 7, 5, 10, 2, true, 50);
    // 设置左边坐标轴上刻度线的长度和数值
    lv_chart_set_axis_tick(Chart, LV_CHART_AXIS_PRIMARY_X, 7, 5, 10, 2, true, 50);
    // 设置下面边坐标轴上刻度线的长度和数值
    lv_chart_set_axis_tick(Chart, LV_CHART_AXIS_PRIMARY_Y, 10, 5, 10, 2, true, 50);
    // 设置线条颜色
    // Chart_series_1 = lv_chart_add_series(Chart, lv_color_hex(0xFCF703), LV_CHART_AXIS_SECONDARY_Y);
    // static lv_coord_t Chart_series_1_array[10] = {0};
    // lv_chart_set_ext_y_array(Chart, Chart_series_1, Chart_series_1_array);
    // 设置线条颜色
    Chart_series_2 = lv_chart_add_series(Chart, lv_color_hex(0xFA0000), LV_CHART_AXIS_PRIMARY_Y);
    static lv_coord_t Chart_series_2_array[10] = {0};
    lv_chart_set_ext_y_array(Chart, Chart_series_2, Chart_series_2_array);

    // 背景颜色
    lv_obj_set_style_bg_color(Chart, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(Chart, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    // 分割线颜色
    lv_obj_set_style_line_color(Chart, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_line_opa(Chart, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_radius(Chart, 44, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(Chart, lv_color_hex(0xFF1414), LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(Chart, 255, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(Chart, lv_color_hex(0xFF2121), LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(Chart, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(Chart, 255, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    // 设置图表刷新模式
    lv_chart_set_update_mode(Chart, LV_CHART_UPDATE_MODE_CIRCULAR);
}
