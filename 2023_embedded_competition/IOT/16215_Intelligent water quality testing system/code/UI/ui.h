/*
 * ui.h
 *
 * created: 2023/4/11
 *  author:
 */

#ifndef _UI_H
#define _UI_H

#ifdef __cplusplus
extern "C"
{
#endif
#include "../lvgl-v8.3/lvgl.h"

    typedef enum
    {
        LV_BORDER_PART_NONE = 0,
        LV_BORDER_PART_TOP = (1 << 0),
        LV_BORDER_PART_BOTTOM = (1 << 1),
        LV_BORDER_PART_LEFT = (1 << 2),
        LV_BORDER_PART_RIGHT = (1 << 3),
        LV_BORDER_PART_FULL = LV_BORDER_PART_TOP | LV_BORDER_PART_BOTTOM | LV_BORDER_PART_LEFT | LV_BORDER_PART_RIGHT,
    } lv_border_part_t;

    // ��Ļһ
    extern lv_obj_t *calculator_Screen;
    extern lv_obj_t *calculator_btnm;
    extern lv_obj_t *calculator_Button;
    extern lv_obj_t *calculator_textarea;
    extern lv_obj_t *calculator_Panel;

    extern lv_obj_t *password_Screen;
    extern lv_obj_t *password_btnm;
    extern lv_obj_t *password_Button1;
    extern lv_obj_t *password_Button2;
    extern lv_obj_t *password_clear;
    extern lv_obj_t *password_textarea;
    extern lv_obj_t *password_Panel;

    extern lv_obj_t *task_Screen1;
    extern lv_obj_t *task_Panel1;
    extern lv_obj_t *task_Button1;
    extern lv_obj_t *task_Label1;
    extern lv_obj_t *task_Button2;
    extern lv_obj_t *task_Label2;
    extern lv_obj_t *task_Button3;
    extern lv_obj_t *task_Label3;
    extern lv_obj_t *task_Button4;
    extern lv_obj_t *task_Label4;
    extern lv_obj_t *task_Button5;
    extern lv_obj_t *task_Label5;
    extern lv_obj_t *task_Button6;
    extern lv_obj_t *task_Label6;
    extern lv_obj_t *task_Label7;
    extern lv_obj_t *task_Label8;
    extern lv_obj_t *task_Label9;
    extern lv_obj_t *task_Label10;
    extern lv_obj_t *task_Img;

    extern lv_obj_t *draw_Screen;
    extern lv_obj_t *canvas;

    extern lv_obj_t *Chart;
    extern lv_obj_t *chart_Panel;
    extern lv_chart_series_t *Chart_series_1;
    extern lv_chart_series_t *Chart_series_2;

    extern lv_obj_t *slider_panel;
    extern lv_obj_t *draw_Slider1;
    extern lv_obj_t *draw_Slider2;
    extern lv_obj_t *draw_Slider3;
    extern lv_obj_t *draw_Label1;
    extern lv_obj_t *draw_Label2;
    extern lv_obj_t *draw_Label3;

    extern lv_obj_t *Keyboard_panel;
    extern lv_obj_t *Keyboard;
    extern lv_obj_t *Keyboard_TextArea;

    void ui_init(void);
    void draw_Screen_init(void);
    void lv_gui_calculator(lv_obj_t *Screen, lv_coord_t x, lv_coord_t y);
    void lv_gui_password(lv_obj_t *Screen, lv_coord_t x, lv_coord_t y);
    void task_screen_init(void);

    void draw_trapezoid(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t W, lv_coord_t H, lv_color_t color, lv_color_t outline_color);
    void draw_polygon(lv_obj_t *parent, lv_coord_t x_center, lv_coord_t y_center, lv_coord_t r, uint8_t n, lv_color_t color, lv_color_t outline_color);
    void draw_triangle(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t W, lv_coord_t H, lv_color_t color, lv_color_t outline_color);
    void draw_rectangle(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t W, lv_coord_t H, lv_color_t color, lv_color_t outline_color);
    void Draw_polygonal_star(lv_obj_t *parent, lv_coord_t x_center, lv_coord_t y_center, lv_coord_t r, uint8_t n, lv_color_t color, lv_color_t outline_color);
    void draw_diamond(lv_obj_t *parent, lv_coord_t x_center, lv_coord_t y_center, lv_coord_t diag_l, lv_color_t color, lv_color_t outline_color);
    void draw_circular(lv_obj_t *parent, lv_coord_t x_center, lv_coord_t y_center, lv_coord_t r, lv_color_t color, lv_color_t outline_color);
    void draw_Chart(lv_obj_t *Screen, lv_coord_t x, lv_coord_t y);
#ifdef __cplusplus
}
#endif

#endif // _UI_H
