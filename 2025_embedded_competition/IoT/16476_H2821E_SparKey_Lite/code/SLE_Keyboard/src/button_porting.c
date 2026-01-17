
//==============================================================================
// 系统头文件
//==============================================================================
#include "chip_core_irq.h"
#include "chip_io.h"
#include "gpio.h"
#include "pm_veto.h"
#include "debug_print.h"
#include "tcxo.h"
#include "clock_calibration.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "button_porting.h"

//==============================================================================
// 静态函数声明
//==============================================================================
static button_press_state_t porting_button_get_state(pin_t pin);
static errcode_t porting_button_irq_register(pin_t pin, osal_irq_handler thread_handler);
static errcode_t porting_button_unregister(pin_t pin);
static bool porting_button_check_int(pin_t pin);
static errcode_t porting_button_clear_int(pin_t pin);
static errcode_t porting_button_pmu_pwr_cfg(pin_t pin);
static void porting_button_add_veto(void);
static void porting_button_remove_veto(void);

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief 获取按键状态
 * @param pin 引脚号
 * @return 按键状态
 */
static button_press_state_t porting_button_get_state(pin_t pin)
{
    if (uapi_gpio_get_val(pin) == GPIO_LEVEL_HIGH) {
        osal_msleep(10);
        if (uapi_gpio_get_val(pin) == GPIO_LEVEL_HIGH) {
            return PRESSED;
        }
        return RELEASED;
    } else {
        return RELEASED;
    }
}

/**
 * @brief 注册按键中断
 * @param pin 引脚号
 * @param thread_handler 中断处理函数
 * @return ERRCODE_SUCC 成功，其他值失败
 */
static errcode_t porting_button_irq_register(pin_t pin, osal_irq_handler thread_handler)
{
    unused(pin);
    unused(thread_handler);
    return ERRCODE_SUCC;
}

/**
 * @brief 注销按键中断
 * @param pin 引脚号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
static errcode_t porting_button_unregister(pin_t pin)
{
    uapi_gpio_unregister_isr_func(pin);
    return ERRCODE_SUCC;
}

/**
 * @brief 检查按键中断状态
 * @param pin 引脚号
 * @return true 有中断，false 无中断
 */
static bool porting_button_check_int(pin_t pin)
{
    unused(pin);
    return false;
}

/**
 * @brief 清除按键中断
 * @param pin 引脚号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
static errcode_t porting_button_clear_int(pin_t pin)
{
    unused(pin);
    osal_irq_clear(ULP_GPIO_IRQN);
    return ERRCODE_SUCC;
}

/**
 * @brief 按键电源配置
 * @param pin 引脚号
 * @return ERRCODE_SUCC 成功，其他值失败
 */
static errcode_t porting_button_pmu_pwr_cfg(pin_t pin)
{
    unused(pin);
    return ERRCODE_SUCC;
}

/**
 * @brief 添加否决（防止进入低功耗）
 */
static void porting_button_add_veto(void)
{
    // 添加电源管理否决
}

/**
 * @brief 移除否决（允许进入低功耗）
 */
static void porting_button_remove_veto(void)
{
    // 移除电源管理否决
}

//==============================================================================
// 全局变量定义
//==============================================================================
/**
 * @brief 按键外设API接口结构体
 * @note 提供按键硬件抽象层接口
 */
button_peripheral_api g_button_api = {
    .button_pmu_pwr_cfg = porting_button_pmu_pwr_cfg,
    .button_check_interrupt = porting_button_check_int,
    .button_clear_interrupt = porting_button_clear_int,
    .button_get_state = porting_button_get_state,
    .button_register_callback = porting_button_irq_register,
    .button_unregister_callback = porting_button_unregister,
    .button_add_veto = porting_button_add_veto,
    .button_remove_veto = porting_button_remove_veto,
};

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 获取按键外设API接口
 * @return 按键外设API结构体指针
 */
button_peripheral_api *button_port_get_api(void)
{
    return &g_button_api;
}