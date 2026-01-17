/**
 * @file key_test.h
 * @version 1.2 (修正了命名冲突和头文件保护)
 */

#ifndef KEY_TEST_H
#define KEY_TEST_H

#include "common_def.h"
#include "cmsis_os2.h"
#include "osal_debug.h"
#include "gpio.h"
#include "pinctrl.h"

#define KEY_UP_PIN      6
#define KEY_DOWN_PIN    7
#define KEY_OK_PIN      13
#define KEY_BACK_PIN    10

typedef enum { KT_STATE_RELEASED = 0, KT_STATE_PRESSED = 1, KT_STATE_LONG_PRESSED = 2 } KT_State_t;
typedef enum { KT_ID_UP = 0, KT_ID_DOWN = 1, KT_ID_OK = 2, KT_ID_BACK = 3, KT_ID_MAX = 4 } KT_ID_t;
typedef enum { KT_EVENT_NONE = 0, KT_EVENT_PRESS = 1, KT_EVENT_RELEASE = 2, KT_EVENT_CLICK = 3, KT_EVENT_LONG_PRESS = 4 } KT_Event_t;

#define KEY_DEBOUNCE_TIME_MS    5
#define KEY_LONG_PRESS_TIME_MS  1000
#define KEY_SCAN_INTERVAL_MS    2

typedef struct {
    uint8_t pin; KT_State_t current_state; KT_State_t last_state; uint32_t press_time;
    uint32_t debounce_time; bool is_pressed; bool is_long_pressed;
} key_info_t;

errcode_t key_test_init(void);
errcode_t key_test_deinit(void);
KT_Event_t key_get_event(KT_ID_t key_id);
const char* key_get_name(KT_ID_t key_id);
void key_clear_events(void); // 清除所有按键事件
void key_clear_single_event(KT_ID_t key_id); // 清除单个按键事件
bool key_is_pressed(KT_ID_t key_id); // 检查按键是否被按下

#endif // KEY_TEST_H 