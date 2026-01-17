
#ifndef BUTTON_H
#define BUTTON_H

//==============================================================================
// 系统头文件
//==============================================================================
#include "hal_gpio.h"
#include "soc_osal.h"
#include "platform_core.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "main.h"
#include "ui.h"

//==============================================================================
// C++兼容性声明
//==============================================================================
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /* __cplusplus */
#endif /* __cplusplus */

//==============================================================================
// 宏定义
//==============================================================================
/**
 * @defgroup drivers_driver_button BUTTON
 * @ingroup  drivers_driver
 * @{
 */

#define BUTTON_PIN_MAP_MAX              8               // 按键映射表最大数量
#define BUTTON_CLICK_INTERVAL_MS        10              // 按键点击间隔时间
#define DEBOUNCED_INTERVAL_MS           (BUTTON_CLICK_INTERVAL_MS * 2)  // 消抖间隔时间
#define BUTTON_TIMER_INTERVAL_MS        (BUTTON_CLICK_INTERVAL_MS)      // 按键定时器间隔
#define BUTTON_TIMER_INTERVAL_US        (BUTTON_CLICK_INTERVAL_MS * 1000) // 按键定时器间隔（微秒）
#define BUTTON_CHECK_RELEASED_MS        50              // 检查释放时间
#define BUTTON_CHECK_RELEASED_US        (BUTTON_CHECK_RELEASED_MS * 1000) // 检查释放时间（微秒）
#define BUTTON_TIMER_MAX_CB_TIMES       20              // 定时器最大回调次数

// 按键引脚配置
#define CONFIG_SAMPLE_BUTTON_PIN1       27              // 按键1引脚
#define CONFIG_SAMPLE_BUTTON_PIN2       28              // 按键2引脚
#define CONFIG_SAMPLE_BUTTON_PIN3       29              // 按键3引脚
#define CONFIG_SAMPLE_BUTTON_PIN4       30              // 按键4引脚
#define CONFIG_SAMPLE_BUTTON_PIN5       31              // 按键5引脚

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief 按键按压状态枚举
 */
typedef enum {
    PRESSED = 0,                                        // 按下状态
    RELEASED = 1,                                       // 释放状态
    PRESSED_MAX,                                        // 状态最大值
} button_press_state_t;

/**
 * @brief 按键序号枚举
 */
typedef enum {
    BUTTON_PWR,                                         // 电源按键
    BUTTON_1,                                           // 按键1
    BUTTON_2,                                           // 按键2
    BUTTON_3,                                           // 按键3
    BUTTON_4,                                           // 按键4
    BUTTON_5,                                           // 按键5
    BUTTON_6,                                           // 按键6
    BUTTON_7,                                           // 按键7
    BUTTON_MAX                                          // 按键最大数量
} button_id_t;

/**
 * @brief 引脚状态枚举
 */
typedef enum {
    PIN_STATE_LOW = 0,                                  // 低电平
    PIN_STATE_HIGH = 1                                  // 高电平
} pin_state_t;

/**
 * @brief 按键映射结构体
 */
typedef struct {
    pin_t pin;                                          // 引脚号
    button_id_t button;                                 // 按键ID
} button_map_t;

/**
 * @brief 工作引脚状态结构体
 */
typedef struct {
    pin_state_t pin1_state;                             // 引脚1状态
    pin_state_t pin2_state;                             // 引脚2状态
    pin_state_t pin3_state;                             // 引脚3状态
    pin_state_t pin4_state;                             // 引脚4状态
} work_pin_state_t;

/**
 * @brief 按键维测信息结构体
 */
typedef struct {
    uint32_t gpio_press_cnt;                            // GPIO按压计数
    uint32_t gpio_release_cnt;                          // GPIO释放计数
    uint32_t actual_press_cnt;                          // 实际按压计数
    uint32_t actual_release_cnt;                        // 实际释放计数
} button_dfx_info;

/**
 * @brief 按键消息发送回调函数类型
 * @param pin_group 按键组，每一个比特对应一个按键
 * @param state 按键状态是按压还是松开
 */
typedef void (*msg_send_callback_t)(uint8_t pin_group, button_press_state_t state);

/**
 * @brief 按键外设API结构体
 */
typedef struct {
    errcode_t (*button_pmu_pwr_cfg)(pin_t ap_cfg);                      // 电源配置
    bool (*button_check_interrupt)(pin_t pin);                          // 检查中断
    errcode_t (*button_clear_interrupt)(pin_t pin);                     // 清除中断
    button_press_state_t (*button_get_state)(pin_t pin);                // 获取状态
    errcode_t (*button_register_callback)(pin_t pin, osal_irq_handler thread_handler); // 注册回调
    errcode_t (*button_unregister_callback)(pin_t pin);                 // 注销回调
    void (*button_add_veto)(void);                                      // 添加否决
    void (*button_remove_veto)(void);                                   // 移除否决
} button_peripheral_api;

//==============================================================================
// 全局变量声明
//==============================================================================
extern uint32_t index_button;                          // 按键索引

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 按键初始化函数
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_init(void);

/**
 * @brief 按键去初始化函数
 */
void uapi_button_deinit(void);

/**
 * @brief 按键注册函数
 * @param button_map 来自board的按键映射表
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_register(button_map_t* button_map);

/**
 * @brief 按键去注册函数
 * @param pin 要去注册的GPIO编号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_deregister(pin_t pin);

/**
 * @brief 按键GPIO注册函数
 * @param pin 要注册的GPIO编号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t uapi_button_gpio_register(pin_t pin);

/**
 * @brief 发送函数注册接口
 * @param cb APP注册的回调函数
 */
void uapi_button_send_msg_register(msg_send_callback_t cb);

/**
 * @brief 获取按键维测信息指针
 * @return 按键维测信息指针
 */
button_dfx_info* get_button_dfx_ptr(void);

/**
 * @brief 按键组设置位
 * @param group 按键组指针
 * @param bit 要设置的位
 */
void button_group_set_bit(uint8_t* group, uint8_t bit);

/**
 * @brief 按键任务函数
 */
void Button_task(void);

/**
 * @}
 */

//==============================================================================
// C++兼容性声明结束
//==============================================================================
#ifdef __cplusplus
#if __cplusplus
}
#endif /* __cplusplus */
#endif /* __cplusplus */

#endif