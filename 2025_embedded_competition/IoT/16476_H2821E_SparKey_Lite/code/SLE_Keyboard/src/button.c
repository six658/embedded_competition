
//==============================================================================
// 系统头文件
//==============================================================================
#include "pinctrl.h"
#include "platform_core.h"
#include "gpio.h"
#include "gpio_porting.h"
#include "debug_print.h"
#include "rtc.h"
#include "timer.h"
#include "systick.h"
#include "chip_core_irq.h"
#include "watchdog.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "button_porting.h"
#include "button.h"

//==============================================================================
// SLE相关头文件
//==============================================================================
#include "sle_uart_server.h"
#include "sle_device_discovery.h"
#include "sle_uart_server_adv.h"

//==============================================================================
// 宏定义
//==============================================================================
// 按键状态宏定义
#define copy_state                  0           // 复制状态
#define paste_state                 1           // 粘贴状态
#define lock_state                  0           // 锁定状态
#define unlock_state                1           // 解锁状态
//#define led_close_state             1           // LED关闭状态
//#define led_open_state              0           // LED打开状态

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief 按键去抖动结构体定义
 */
typedef struct {
    uint8_t debounced;                          // 记录产生抖动的按键组
    uint32_t debounced_time;                    // 抖动计时
} button_debounced_t;

/**
 * @brief 按键信息结构体定义
 */
typedef struct {
    uint8_t pressed_group;                      // 记录被按下的按键组
    uint8_t which_pressed;                      // 被按下的按键置1
    uint8_t which_released;                     // 被松开的按键置1
} button_info_t;

//==============================================================================
// 静态变量定义
//==============================================================================
// 按键相关变量
static button_dfx_info g_button_dfx = { 0 };
static button_debounced_t g_button_debounced = { 0 };
static button_map_t g_button_pin_map[BUTTON_PIN_MAP_MAX] = { 0 };
static timer_handle_t g_button_timer = { 0 };
static button_info_t g_button_info = { 0 };
static bool g_timer_is_running = false;
static msg_send_callback_t g_msg_send_cb = NULL;
static volatile uint32_t g_timer_cb_times = 0;

// 自定义按键相关变量
static volatile pin_t n_button_pin = 0;        // 记录最新按下的引脚
static volatile int button_flag = 0;           // 记录是否按下按键
static work_pin_state_t g_work_pin_state = {   // 工作模式下的按键状态
    .pin1_state = PIN_STATE_LOW,
    .pin2_state = PIN_STATE_LOW,
    .pin3_state = PIN_STATE_LOW,
    .pin4_state = PIN_STATE_LOW
};

//==============================================================================
// 静态常量定义
//==============================================================================
// 按键状态字符串
static const char* g_state_str[PRESSED_MAX] = {
    "BUTTON_PRESSED",
    "BUTTON_RESLASED",
};
static int led_state_count = 1;
//==============================================================================
// 静态函数声明
//==============================================================================
// 原有按键处理函数
static void button_debounced_timer_callback(uint32_t data);
static void button_check_released_timer_callback(uint32_t data);
static void button_debounced_handler(void);
static void button_timer_start(void);
static void button_timer_start_check_released(void);
static int button_irq_callback(int pin, const void *param);
static void button_gpio_callback(pin_t pin, uintptr_t param);
static button_press_state_t button_get_press_state(pin_t pin);
static bool button_group_find_bit(uint8_t group, uint8_t* bit);
static void button_group_clear_bit(uint8_t* group, uint8_t bit);
static void button_send_msg(uint8_t pin_group, button_press_state_t state);

// 自定义按键处理函数
static void Mode_Work_button(void);
static void Mode_Home_button(void);
static void Mode_Relax_button(void);
static void Mode_check(void);
static void set_pin_state(pin_state_t state);

//==============================================================================
// 工具函数实现
//==============================================================================
/**
 * @brief 按键组设置位
 * @param group 按键组指针
 * @param bit 要设置的位
 */
void button_group_set_bit(uint8_t* group, uint8_t bit)
{
    (*group) |= (1 << bit);
}

/**
 * @brief 按键组清除位
 * @param group 按键组指针
 * @param bit 要清除的位
 */
static void button_group_clear_bit(uint8_t* group, uint8_t bit)
{
    (*group) &= ~(1 << bit);
}

/**
 * @brief 获取按键按压状态
 * @param pin 引脚号
 * @return 按键状态
 */
static button_press_state_t button_get_press_state(pin_t pin)
{
    button_peripheral_api *button_api = button_port_get_api();
    return button_api->button_get_state(pin);
}

/**
 * @brief 在按键组中查找设置的位
 * @param group 按键组
 * @param bit 找到的位号指针
 * @return true找到，false未找到
 */
static bool button_group_find_bit(uint8_t group, uint8_t* bit)
{
    if (bit == NULL) {
        return false;
    }
    for (uint8_t i = 0; i < BUTTON_PIN_MAP_MAX; i++) {
        if ((group & (1 << i)) != 0) {
            *bit = i;
            return true;
        }
    }
    return false;
}

//==============================================================================
// 按键消息处理函数
//==============================================================================
/**
 * @brief 发送按键消息
 * @param pin_group 按键组
 * @param state 按键状态
 */
static void button_send_msg(uint8_t pin_group, button_press_state_t state)
{
    if (g_msg_send_cb == NULL) {
        PRINT("button %d is %s\r\n", pin_group, g_state_str[state]);
    } else {
        g_msg_send_cb(pin_group, state);
    }
}

//==============================================================================
// 定时器相关函数
//==============================================================================
/**
 * @brief 启动按键定时器
 */
static void button_timer_start(void)
{
    bool start = false;
    if (!g_timer_is_running) {
        g_timer_is_running = true;
        start = true;
    }

    if (start) {
#ifdef DEBOUNCED_USING_TIMER
        uapi_timer_stop(g_button_timer);
        uapi_timer_start(g_button_timer, BUTTON_TIMER_INTERVAL_US, button_debounced_timer_callback, 0);
#else
        uapi_rtc_stop(g_button_timer);
        uapi_rtc_start(g_button_timer, BUTTON_TIMER_INTERVAL_MS, button_debounced_timer_callback, 0);
#endif
    }
}

/**
 * @brief 启动检查释放状态的定时器
 */
static void button_timer_start_check_released(void)
{
    bool start = false;
    if (!g_timer_is_running) {
        g_timer_is_running = true;
        start = true;
    }

    if (start) {
#ifdef DEBOUNCED_USING_TIMER
        uapi_timer_stop(g_button_timer);
        uapi_timer_start(g_button_timer, BUTTON_CHECK_RELEASED_US, button_check_released_timer_callback, 0);
#else
        uapi_rtc_stop(g_button_timer);
        uapi_rtc_start(g_button_timer, BUTTON_CHECK_RELEASED_MS, button_check_released_timer_callback, 0);
#endif
    }
}

//==============================================================================
// 中断处理函数
//==============================================================================
/**
 * @brief 按键中断回调函数
 * @param pin 引脚号
 * @param param 参数
 * @return 中断处理结果
 */
static int button_irq_callback(int pin, const void *param)
{
    unused(pin);
    unused(param);
    button_peripheral_api *button_api = button_port_get_api();
    if (button_api->button_check_interrupt(PIN_NONE) == false) {
        button_api->button_clear_interrupt(PIN_NONE);
        return -1;
    }
    button_api->button_clear_interrupt(PIN_NONE);
    button_press_state_t press_state = button_get_press_state(PIN_NONE);

    button_send_msg(1, press_state);

#ifdef DEBOUNCED_USING_TIMER
    button_api->button_add_veto();
#endif
    button_timer_start_check_released();
    return 0;
}

/**
 * @brief GPIO按键回调函数
 * @param pin 引脚号
 * @param param 参数
 */
static void button_gpio_callback(pin_t pin, uintptr_t param)
{
    osal_printk("gpio:%u\r\n", pin);
    unused(param);
    
    uint8_t bit = 0;
    for (uint8_t index = 0; index < BUTTON_PIN_MAP_MAX; index++) {
        if (pin == g_button_pin_map[index].pin) {
            bit = index;
            break;
        }
    }

    uapi_gpio_clear_interrupt(pin);
    button_press_state_t press_state = button_get_press_state(pin);
    unsigned int irq_sts = osal_irq_lock();
    
    if (press_state == PRESSED) {
        g_button_dfx.gpio_press_cnt++;
        button_group_set_bit(&g_button_debounced.debounced, bit);
        g_button_debounced.debounced_time = (uint32_t)uapi_systick_get_ms();
    } else {
        g_button_dfx.gpio_release_cnt++;
        /* release happened when debounced press */
        if (button_group_find_bit(g_button_debounced.debounced, &bit)) {
            button_group_clear_bit(&g_button_debounced.debounced, bit);
        }
    }
    
    // 记录按键状态
    if (press_state == 1) {
        n_button_pin = pin;     // 最新一次按下的pin
        button_flag = 1;        // 表示触发按键
    }
    
    osal_irq_restore(irq_sts);

#ifdef DEBOUNCED_USING_TIMER
    button_peripheral_api *button_api = button_port_get_api();
    button_api->button_add_veto();
#endif
    button_timer_start();
}

//==============================================================================
// 按键去抖动处理函数
//==============================================================================
/**
 * @brief 按键去抖动处理
 */
static void button_debounced_handler(void)
{
    pin_t pin = 0;
    uint32_t time = (uint32_t)uapi_systick_get_ms();
    uint8_t pressed_group = 0;
    uint8_t bit = 0;
    uint8_t debounced = g_button_debounced.debounced;

    while (debounced > 0) {
        if (button_group_find_bit(debounced, &bit)) {
            button_group_clear_bit(&debounced, bit);
            pin = g_button_pin_map[bit].pin;
            if ((button_get_press_state(pin) == PRESSED) &&
                (time - g_button_debounced.debounced_time >= DEBOUNCED_INTERVAL_MS)) {
                /* Debounce */
                button_group_set_bit(&pressed_group, bit);
                button_group_clear_bit(&g_button_debounced.debounced, bit);
            }
        }
    }

    /* Comparing with the old pressed state to figure out which buttons are pressed or released */
    g_button_info.which_pressed = pressed_group & ~g_button_info.pressed_group;
    g_button_info.which_released = ~pressed_group & g_button_info.pressed_group;

    /* Recording pressed_group */
    g_button_info.pressed_group = pressed_group;
}

/**
 * @brief 按键去抖动定时器回调函数
 * @param data 定时器数据
 */
static void button_debounced_timer_callback(uint32_t data)
{
    unused(data);
    g_timer_is_running = false;

    button_debounced_handler();

    if (g_button_info.which_pressed != 0) {
        g_button_dfx.actual_press_cnt++;
        button_send_msg(g_button_info.which_pressed, PRESSED);
    } else if (g_button_info.which_released != 0) {
        g_button_dfx.actual_release_cnt++;
        button_send_msg(g_button_info.which_released, RELEASED);
    }
    
    if (g_button_debounced.debounced != 0 && g_timer_cb_times < BUTTON_TIMER_MAX_CB_TIMES) {
        button_timer_start();
    } else {
#ifdef DEBOUNCED_USING_TIMER
        button_peripheral_api *button_api = button_port_get_api();
        button_api->button_remove_veto();
#endif
        g_timer_cb_times = 0;
    }
}

/**
 * @brief 检查释放状态定时器回调函数
 * @param data 定时器数据
 */
static void button_check_released_timer_callback(uint32_t data)
{
    unused(data);

    g_timer_is_running = false;

    button_press_state_t press_state;
    press_state = button_get_press_state(PIN_NONE);
    if (press_state == 1) {
        button_send_msg(1, RELEASED);
#ifdef DEBOUNCED_USING_TIMER
        button_port_get_api()->button_remove_veto();
#endif
    } else {
        button_timer_start_check_released();
    }
}

//==============================================================================
// 自定义按键处理函数
//==============================================================================
/**
 * @brief 设置引脚状态
 * @param state 要设置的状态
 */
static void set_pin_state(pin_state_t state)
{
    switch(n_button_pin) {
        case CONFIG_SAMPLE_BUTTON_PIN1:
            g_work_pin_state.pin1_state = state;
            break;
        case CONFIG_SAMPLE_BUTTON_PIN2:
            g_work_pin_state.pin2_state = state;
            break;   
        case CONFIG_SAMPLE_BUTTON_PIN3:
            g_work_pin_state.pin3_state = state;
            break;
        case CONFIG_SAMPLE_BUTTON_PIN4:
            g_work_pin_state.pin4_state = state;
            break;
        default:
            return;
    }
}

/**
 * @brief 工作模式按键处理
 */
static void Mode_Work_button(void)
{
    switch(n_button_pin) {
        case CONFIG_SAMPLE_BUTTON_PIN1:
        {
            if(g_work_pin_state.pin1_state == PIN_STATE_LOW) {
                osal_printk("lock\r\n");
                 button_press_feedback(1);
                uint8_t lock_msg[5] = {0x01,0x01,0x02,0x00,0xFF};
                sle_uart_server_send_report_by_handle(lock_msg, 5);
                set_pin_state(PIN_STATE_HIGH);
                screen_work_button_a_change(unlock_state);
                
            } else {
                osal_printk("unlock\r\n");
                button_press_feedback(1);
                uint8_t unlock_msg[5] = {0x01,0x01,0x01,0x00,0xFF};
                sle_uart_server_send_report_by_handle(unlock_msg, 5);
                set_pin_state(PIN_STATE_LOW);
                screen_work_button_a_change(lock_state);
                
            }
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN2:
        { 
            if(g_work_pin_state.pin2_state == PIN_STATE_LOW) {
                osal_printk("copy\r\n");
                button_press_feedback(2);
                uint8_t copy_msg[5] = {0x01,0x02,0x01,0x00,0xFF};
                sle_uart_server_send_report_by_handle(copy_msg, 5);
                set_pin_state(PIN_STATE_HIGH);
                screen_work_button_b_change(paste_state);
            } else {
                osal_printk("paste\r\n");
                uint8_t paste_msg[5] = {0x01,0x02,0x02,0x00,0xFF};
                sle_uart_server_send_report_by_handle(paste_msg, 5);
                set_pin_state(PIN_STATE_LOW);
                screen_work_button_b_change(copy_state);
                button_press_feedback(2);
            }
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN3:
        { 
            osal_printk("screenshot\r\n");
            button_press_feedback(3);
            uint8_t shot_msg[5] = {0x01,0x03,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(shot_msg, 5);
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN4:
        { 
            if(g_work_pin_state.pin4_state == PIN_STATE_LOW) {
                osal_printk("cut_right\r\n");
                button_press_feedback(4);
                uint8_t cut_right_msg[5] = {0x01,0x04,0x01,0x00,0xFF};
                sle_uart_server_send_report_by_handle(cut_right_msg, 5);
                set_pin_state(PIN_STATE_HIGH);
            } else {
                osal_printk("cut_left\r\n");
                button_press_feedback(4);
                uint8_t cut_left_msg[5] = {0x01,0x04,0x02,0x00,0xFF};
                sle_uart_server_send_report_by_handle(cut_left_msg, 5);
                set_pin_state(PIN_STATE_LOW);
            }
            break;
        }   
        default:
            break;
    }
}

/**
 * @brief 居家模式按键处理
 */
static void Mode_Home_button(void)
{
    switch(n_button_pin) {
        case CONFIG_SAMPLE_BUTTON_PIN1:
        {
            osal_printk("shot\r\n");
            button_press_feedback(1);
            uint8_t shot_msg[5] = {0x02,0x01,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(shot_msg, 5);
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN2:
        { 
            if(led_state_count == 1) {
            osal_printk("led_turn_on\r\n");
            button_press_feedback(2);
            sle_set_button_open_announce_data();
            sle_start_announce(SLE_ADV_HANDLE_BUTTON);
            osal_msleep(300);
            sle_stop_announce(SLE_ADV_HANDLE_BUTTON);
            led_state_count = 2;
            } else if(led_state_count == 2) {
            osal_printk("led_turn_off\r\n");
            button_press_feedback(2);
            sle_set_button_close_announce_data();
            sle_start_announce(SLE_ADV_HANDLE_BUTTON);
            osal_msleep(300);
            sle_stop_announce(SLE_ADV_HANDLE_BUTTON);
            led_state_count = 1;
            }
                  break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN3:
        { 
            button_press_feedback(3);
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN4:
        { 
            button_press_feedback(4);
            osal_printk("none\r\n");
            break;
        }   
        default:
            break;
    }
}

/**
 * @brief 追剧模式按键处理
 */
static void Mode_Relax_button(void)
{
    switch(n_button_pin) {
        case CONFIG_SAMPLE_BUTTON_PIN1:
        {
            osal_printk("Up\r\n");
            uint8_t up_msg[5] = {0x03,0x01,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(up_msg, 5);
            button_press_feedback(1);
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN2:
        { 
            osal_printk("Down\r\n");
            uint8_t down_msg[5] = {0x03,0x02,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(down_msg, 5);
            button_press_feedback(2);
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN3:
        { 
            osal_printk("Left\r\n");
            uint8_t left_msg[5] = {0x03,0x03,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(left_msg, 5);
            button_press_feedback(3);
            break;
        }   
        case CONFIG_SAMPLE_BUTTON_PIN4:
        { 
            osal_printk("Right\r\n");
            uint8_t right_msg[5] = {0x03,0x04,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(right_msg, 5);
            button_press_feedback(4);
            break;
        }   
        default: 
            break;
    }
}

/**
 * @brief 模式检查函数
 */
static void Mode_check(void)
{
    osal_printk("Mode_check current_mode:%d\r\n", Current_Mode);
    
    if(n_button_pin == CONFIG_SAMPLE_BUTTON_PIN5) {
        // 模式切换
        Current_Mode++;
        if (Current_Mode > 3) {
            Current_Mode = 1;
        }
        
        switch(Current_Mode) {
            case MODE_WORK:
                screen_work();
                break;
            case MODE_HOME:
                screen_home();
                break;
            case MODE_RELAX:
                screen_relax();
                break;
            default:
                break;
        }
        osal_printk("New Mode turn to be: %d\r\n", Current_Mode);
    } else {
        // 功能按键处理
        switch(Current_Mode) {
            case MODE_WORK:
                Mode_Work_button();
                break;
            case MODE_HOME:
                Mode_Home_button();
                break;
            case MODE_RELAX:
                Mode_Relax_button();
                break;
            default:
                break;
        }
    }
}

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 获取按键维测信息指针
 * @return 按键维测信息指针
 */
button_dfx_info* get_button_dfx_ptr(void)
{
    return &g_button_dfx;
}

/**
 * @brief 按键GPIO注册函数
 * @param pin 要注册的GPIO编号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_gpio_register(pin_t pin)
{
    errcode_t ret;
    ret = uapi_gpio_unregister_isr_func(pin);
    if (ret != ERRCODE_SUCC) {
        return ret;
    }
    
    /* GPIO set input and pull up */
#if defined(CONFIG_PINCTRL_SUPPORT_IE)
    uapi_pin_set_ie(pin, 1);
#endif /* CONFIG_PINCTRL_SUPPORT_IE */
    
    if ((uapi_pin_set_mode(pin, (pin_mode_t)HAL_PIO_FUNC_GPIO) != ERRCODE_SUCC) ||
        (uapi_pin_set_pull(pin, (pin_pull_t)HAL_PIO_PULL_DOWN) != ERRCODE_SUCC) ||
        (uapi_gpio_set_dir(pin, GPIO_DIRECTION_INPUT) != ERRCODE_SUCC)) {
        PRINT("gpio config failed\r\n");
#if defined(CONFIG_PINCTRL_SUPPORT_IE)
        uapi_pin_set_ie(pin, 0);
#endif /* CONFIG_PINCTRL_SUPPORT_IE */
        return ERRCODE_FAIL;
    }
    
    ret = uapi_gpio_register_isr_func(pin, GPIO_INTERRUPT_DEDGE, button_gpio_callback);
    if (ret != ERRCODE_SUCC) {
        PRINT("button gpio register failed\r\n");
        return ret;
    }
    return ERRCODE_SUCC;
}

/**
 * @brief 按键去注册函数
 * @param pin 要去注册的GPIO编号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_deregister(pin_t pin)
{
    errcode_t ret;
    button_peripheral_api *button_api = button_port_get_api();
    ret = button_api->button_unregister_callback(pin);
    if (ret != ERRCODE_SUCC) {
        PRINT("button deregister failed\r\n");
        return ret;
    }
    return ERRCODE_SUCC;
}

/**
 * @brief 按键注册函数
 * @param button_map 来自board的按键映射表
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_register(button_map_t* button_map)
{
    errcode_t ret = 0;
    if (button_map == NULL) {
        return ERRCODE_FAIL;
    }

    button_peripheral_api *button_api = button_port_get_api();
    for (uint8_t i = 0; i < BUTTON_PIN_MAP_MAX; i++) {
        g_button_pin_map[i].pin = button_map[i].pin;
        g_button_pin_map[i].button = button_map[i].button;
        if (button_map[i].pin != PIN_NONE && button_map[i].button != BUTTON_MAX) {
            if (button_map[i].button == BUTTON_PWR) {
                button_api->button_pmu_pwr_cfg(true);
            }
            ret |= uapi_button_gpio_register(g_button_pin_map[i].pin);
        } else if (button_map[i].pin == PIN_NONE && button_map[i].button == BUTTON_PWR) {
            ret = button_api->button_register_callback(g_button_pin_map[i].pin, (osal_irq_handler)button_irq_callback);
            if (ret != ERRCODE_SUCC) {
                PRINT("button register failed\r\n");
                return ret;
            }
            continue;
        }
    }
    return ret;
}

/**
 * @brief 按键去初始化函数
 */
void uapi_button_deinit(void)
{
    /* Stop the timer and clear the pin map */
#ifdef DEBOUNCED_USING_TIMER
    uapi_timer_stop(g_button_timer);
    uapi_timer_delete(g_button_timer);
#else
    uapi_rtc_stop(g_button_timer);
    uapi_rtc_delete(g_button_timer);
#endif
    g_button_timer = NULL;
    for (uint8_t i = 0; i < BUTTON_PIN_MAP_MAX; i++) {
        g_button_pin_map[i].pin = PIN_NONE;
        g_button_pin_map[i].button = BUTTON_MAX;
    }
}

/**
 * @brief 按键初始化函数
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_init(void)
{
    errcode_t ret = 0;
    
#ifdef DEBOUNCED_USING_TIMER
    ret = (uint32_t)uapi_timer_init();
    ret |= (uint32_t)uapi_timer_adapter(TIMER_INDEX_1, TIMER_1_IRQN, irq_prio(TIMER_1_IRQN));
    if (ret != ERRCODE_SUCC) {
        PRINT("uapi_rtc_create FAILED 0x%x", ret);
        return ret;
    }
    ret = (uint32_t)uapi_timer_create(TIMER_INDEX_1, &g_button_timer);
#else
    ret = (uint32_t)uapi_rtc_init();
    ret |= (uint32_t)uapi_rtc_adapter(0, RTC_0_IRQN, irq_prio(RTC_0_IRQN));
    if (ret != ERRCODE_SUCC) {
        PRINT("uapi_timer_init FAILED 0x%x", ret);
        return ret;
    }
    ret = (uint32_t)uapi_rtc_create(0, &g_button_timer);
#endif

    // 注册所有按键引脚
    uapi_button_gpio_register(CONFIG_SAMPLE_BUTTON_PIN1);
    uapi_button_gpio_register(CONFIG_SAMPLE_BUTTON_PIN2);
    uapi_button_gpio_register(CONFIG_SAMPLE_BUTTON_PIN3);
    uapi_button_gpio_register(CONFIG_SAMPLE_BUTTON_PIN4);
    uapi_button_gpio_register(CONFIG_SAMPLE_BUTTON_PIN5);

    return ERRCODE_SUCC;
}

/**
 * @brief 发送函数注册接口
 * @param cb APP注册的回调函数
 */
void uapi_button_send_msg_register(msg_send_callback_t cb)
{
    if (cb != NULL) {
        g_msg_send_cb = cb;
    }
}

/**
 * @brief 按键任务函数
 */
void Button_task(void)
{
    while(1) {
        if(button_flag) {
            osal_printk("button press!\r\n");
            Mode_check();
            button_flag = 0;    // 清空按键状态
            n_button_pin = 0; // 清空最新按下的引脚
        }
        osal_msleep(50);
        uapi_watchdog_kick();
    }
    return;
}