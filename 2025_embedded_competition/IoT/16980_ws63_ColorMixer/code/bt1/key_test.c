/**
 * @file key_test.c
 * @version 1.6 (Final, function order corrected)
 */
#include "key_test.h"
#include <stdio.h>

static key_info_t g_keys[KT_ID_MAX];
static const char* g_key_names[KT_ID_MAX] = {"UP", "DOWN", "OK", "BACK"};
static osThreadId_t g_key_scan_task_handle = NULL;
static const osThreadAttr_t g_key_scan_task_attr = {
    .name = "KeyScanTask", .stack_size = 1024, .priority = osPriorityNormal,
};

void key_scan_task(void *argument);
static void key_scan(void);

static bool key_read_raw(KT_ID_t key_id) {
    if (key_id >= KT_ID_MAX) return false;
    gpio_level_t level = uapi_gpio_get_val(g_keys[key_id].pin);
    return (level == GPIO_LEVEL_LOW);
}

static void key_scan(void) {
    uint32_t current_time = osKernelGetTickCount();
    for (int i = 0; i < KT_ID_MAX; i++) {
        key_info_t *key = &g_keys[i];
        bool raw_state = key_read_raw((KT_ID_t)i);
        if (raw_state != key->is_pressed) {
            if (current_time - key->debounce_time >= KEY_DEBOUNCE_TIME_MS) {
                key->is_pressed = raw_state;
                key->debounce_time = current_time;
                if (key->is_pressed) {
                    key->last_state = key->current_state;
                    key->current_state = KT_STATE_PRESSED;
                    key->press_time = current_time;
                    key->is_long_pressed = false;
                } else {
                    key->last_state = key->current_state;
                    key->current_state = KT_STATE_RELEASED;
                }
            }
        }
        if (key->is_pressed && !key->is_long_pressed &&
            (current_time - key->press_time >= KEY_LONG_PRESS_TIME_MS)) {
            key->last_state = key->current_state;
            key->current_state = KT_STATE_LONG_PRESSED;
            key->is_long_pressed = true;
        }
    }
}

void key_scan_task(void *argument) {
    (void)argument;
    while (1) {
        key_scan();
        osDelay(KEY_SCAN_INTERVAL_MS);
    }
}

errcode_t key_test_init(void) {
    osal_printk("Key Module: Initializing...\n");
    g_keys[KT_ID_UP].pin = KEY_UP_PIN;
    g_keys[KT_ID_DOWN].pin = KEY_DOWN_PIN;
    g_keys[KT_ID_OK].pin = KEY_OK_PIN;
    g_keys[KT_ID_BACK].pin = KEY_BACK_PIN;
    
    for (int i = 0; i < KT_ID_MAX; i++) {
        pin_t pin = g_keys[i].pin;
        uapi_pin_set_mode(pin, HAL_PIO_FUNC_GPIO);
        uapi_gpio_set_dir(pin, GPIO_DIRECTION_INPUT);
        uapi_pin_set_pull(pin, PIN_PULL_TYPE_UP);
        memset(&g_keys[i], 0, sizeof(key_info_t));
        g_keys[i].pin = pin;
    }
    
    g_key_scan_task_handle = osThreadNew(key_scan_task, NULL, &g_key_scan_task_attr);
    if (g_key_scan_task_handle == NULL) {
        osal_printk("Key Module: Create scan task failed\n");
        return ERRCODE_FAIL;
    }
    return ERRCODE_SUCC;
}

errcode_t key_test_deinit(void) {
    if (g_key_scan_task_handle != NULL) {
        osThreadTerminate(g_key_scan_task_handle);
        g_key_scan_task_handle = NULL;
    }
    for (int i = 0; i < KT_ID_MAX; i++) {
        uapi_pin_set_pull(g_keys[i].pin, PIN_PULL_TYPE_DISABLE);
    }
    return ERRCODE_SUCC;
}

KT_Event_t key_get_event(KT_ID_t key_id) {
    if (key_id >= KT_ID_MAX) return KT_EVENT_NONE;
    key_info_t *key = &g_keys[key_id];
    KT_Event_t event = KT_EVENT_NONE;
    
    // 检查状态变化并生成事件
    if (key->current_state != key->last_state) {
        if (key->current_state == KT_STATE_PRESSED && key->last_state == KT_STATE_RELEASED) {
            event = KT_EVENT_PRESS;
        } else if (key->current_state == KT_STATE_RELEASED && key->last_state == KT_STATE_PRESSED) {
            event = KT_EVENT_CLICK;
        } else if (key->current_state == KT_STATE_RELEASED && key->last_state == KT_STATE_LONG_PRESSED) {
            event = KT_EVENT_RELEASE;
        } else if (key->current_state == KT_STATE_LONG_PRESSED && key->last_state == KT_STATE_PRESSED) {
            event = KT_EVENT_LONG_PRESS;
        }
        
        // 不在这里更新last_state，让调用者决定何时清除事件
    }
    
    return event;
}

const char* key_get_name(KT_ID_t key_id) {
    if (key_id >= KT_ID_MAX) return "UNKNOWN";
    return g_key_names[key_id];
}

void key_clear_events(void) {
    for (int i = 0; i < KT_ID_MAX; i++) {
        g_keys[i].last_state = g_keys[i].current_state;
    }
}

void key_clear_single_event(KT_ID_t key_id) {
    if (key_id < KT_ID_MAX) {
        g_keys[key_id].last_state = g_keys[key_id].current_state;
    }
}

bool key_is_pressed(KT_ID_t key_id) {
    if (key_id >= KT_ID_MAX) return false;
    return g_keys[key_id].is_pressed;
} 