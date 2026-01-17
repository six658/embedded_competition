/*
* Copyright 2025 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef GUI_GUIDER_H
#define GUI_GUIDER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

typedef struct
{
  
	lv_obj_t *screen;
	bool screen_del;
	lv_obj_t *screen_cont_1;
	lv_obj_t *screen_imgbtn_6;
	lv_obj_t *screen_imgbtn_6_label;
	lv_obj_t *screen_imgbtn_7;
	lv_obj_t *screen_imgbtn_7_label;
	lv_obj_t *screen_Light_butn;
	lv_obj_t *screen_Light_butn_label;
	lv_obj_t *screen_Light_Flag;
	lv_obj_t *screen_imgbtn_9;
	lv_obj_t *screen_imgbtn_9_label;
	lv_obj_t *screen_img_1;
	lv_obj_t *screen_imgbtn_10;
	lv_obj_t *screen_imgbtn_10_label;
	lv_obj_t *screen_digital_clock_1;
	lv_obj_t *screen_as_butn;
	lv_obj_t *screen_as_butn_label;
	lv_obj_t *screen_as_flag;
	lv_obj_t *screen_imgbtn_12;
	lv_obj_t *screen_imgbtn_12_label;
	lv_obj_t *screen_imgbtn_11;
	lv_obj_t *screen_imgbtn_11_label;
	lv_obj_t *screen_cold_Flag;
	lv_obj_t *screen_label_1;
	lv_obj_t *screen_1;
	bool screen_1_del;
	lv_obj_t *screen_1_cont_1;
	lv_obj_t *screen_1_imgbtn_1;
	lv_obj_t *screen_1_imgbtn_1_label;
	lv_obj_t *screen_1_btn_1;
	lv_obj_t *screen_1_btn_1_label;
	lv_obj_t *screen_2;
	bool screen_2_del;
	lv_obj_t *screen_2_imgbtn_1;
	lv_obj_t *screen_2_imgbtn_1_label;
	lv_obj_t *screen_2_btn_1;
	lv_obj_t *screen_2_btn_1_label;
	lv_obj_t *screen_4;
	bool screen_4_del;
	lv_obj_t *screen_4_imgbtn_1;
	lv_obj_t *screen_4_imgbtn_1_label;
	lv_obj_t *screen_4_btn_1;
	lv_obj_t *screen_4_btn_1_label;
	lv_obj_t *screen_4_time_flag;
}lv_ui;

typedef void (*ui_setup_scr_t)(lv_ui * ui);

void ui_init_style(lv_style_t * style);

void ui_load_scr_animation(lv_ui *ui, lv_obj_t ** new_scr, bool new_scr_del, bool * old_scr_del, ui_setup_scr_t setup_scr,
                           lv_scr_load_anim_t anim_type, uint32_t time, uint32_t delay, bool is_clean, bool auto_del);

void ui_animation(void * var, int32_t duration, int32_t delay, int32_t start_value, int32_t end_value, lv_anim_path_cb_t path_cb,
                       uint16_t repeat_cnt, uint32_t repeat_delay, uint32_t playback_time, uint32_t playback_delay,
                       lv_anim_exec_xcb_t exec_cb, lv_anim_start_cb_t start_cb, lv_anim_ready_cb_t ready_cb, lv_anim_deleted_cb_t deleted_cb);


void init_scr_del_flag(lv_ui *ui);

void setup_ui(lv_ui *ui);

void init_keyboard(lv_ui *ui);

extern lv_ui guider_ui;


void setup_scr_screen(lv_ui *ui);
void setup_scr_screen_1(lv_ui *ui);
void setup_scr_screen_2(lv_ui *ui);
void setup_scr_screen_4(lv_ui *ui);
LV_IMG_DECLARE(_wen_alpha_74x68);
LV_IMG_DECLARE(_d10f78562d7df96b286ea314535843af__alpha_74x68);
LV_IMG_DECLARE(_f26e6c58aac5bba0bec2ba22aad5587_alpha_31x27);
LV_IMG_DECLARE(_46df23180f05b8e07a74442a7b923720__alpha_74x68);
LV_IMG_DECLARE(_d92d2358871488e3f9a7f4da3cb17bb_alpha_85x11);
LV_IMG_DECLARE(_2d945560e463a01da1a8a2e8cb465d3c__alpha_74x68);
LV_IMG_DECLARE(_078c1c33cda31fc16d0aed2aa0382fad_alpha_32x31);
LV_IMG_DECLARE(_28560b12d226fb67e82685ee060ed1c_alpha_28x27);
LV_IMG_DECLARE(_11111_alpha_33x32);
LV_IMG_DECLARE(_6baf31a3e7c6b0514c40c799b0bcd38_alpha_320x240);
LV_IMG_DECLARE(_03eabb6c257922ad92b76b73a9e0f382_alpha_320x240);
LV_IMG_DECLARE(_0f2a215d35fff5dc61eea43f308d4409_alpha_320x240);

LV_FONT_DECLARE(lv_font_montserratMedium_12)
LV_FONT_DECLARE(lv_font_Alatsi_Regular_25)
LV_FONT_DECLARE(lv_font_montserratMedium_16)
LV_FONT_DECLARE(lv_font_montserratMedium_15)
LV_FONT_DECLARE(lv_font_montserratMedium_18)
LV_FONT_DECLARE(lv_font_montserratMedium_24)


#ifdef __cplusplus
}
#endif
#endif
