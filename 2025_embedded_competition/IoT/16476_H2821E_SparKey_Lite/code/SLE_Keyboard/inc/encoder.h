
#ifndef ENCODER_H
#define ENCODER_H

//==============================================================================
// 系统头文件
//==============================================================================
#include "gpio.h"
#include "soc_osal.h"
#include <stdbool.h>

//==============================================================================
// 项目头文件
//==============================================================================
#include "main.h"

//==============================================================================
// 宏定义
//==============================================================================
// 无特殊宏定义

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief GPIO中断触发类型枚举
 */
typedef enum {
    GPIO_IRQ_TRIGGER_RISING,                            // 上升沿触发
    GPIO_IRQ_TRIGGER_FALLING,                           // 下降沿触发
    GPIO_IRQ_TRIGGER_BOTH                               // 双边沿触发
} gpio_irq_type_t;

/**
 * @brief EC11编码器状态枚举
 */
typedef enum {
    EC11_ROTATE_NONE = 0,                               // 无旋转
    EC11_ROTATE_CW,                                     // 顺时针旋转
    EC11_ROTATE_CCW,                                    // 逆时针旋转
    EC11_BUTTON_PRESS,                                  // 按键按下
    EC11_BUTTON_RELEASE                                 // 按键释放
} ec11_state_t;

/**
 * @brief EC11编码器回调函数类型
 * @param state 编码器状态
 * @param arg 用户参数
 */
typedef void (*ec11_callback_t)(ec11_state_t state, void *arg);

/**
 * @brief EC11编码器配置结构体
 */
typedef struct {
    pin_t pin_a;                                        // A相引脚
    pin_t pin_b;                                        // B相引脚
    pin_t pin_button;                                   // 按键引脚
    bool has_button;                                    // 是否使用按键功能
    uint32_t debounce_ms;                               // 消抖延时(毫秒)
    ec11_callback_t callback;                           // 状态变化回调函数
    void *user_data;                                    // 用户数据指针
} ec11_config_t;

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 初始化EC11编码器
 * @param config 编码器配置结构体指针
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t ec11_init(const ec11_config_t *config);

/**
 * @brief 反初始化EC11编码器
 */
void ec11_deinit(void);

/**
 * @brief 获取当前编码器状态(非阻塞)
 * @return 当前编码器状态
 */
ec11_state_t ec11_get_state(void);

#endif // ENCODER_H