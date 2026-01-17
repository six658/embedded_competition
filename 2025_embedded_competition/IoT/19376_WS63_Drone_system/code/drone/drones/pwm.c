#include "pinctrl.h"
#include "pwm.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "user_drone.h"

#define PWM_PIN_MODE               1
#define PWM_TASK_STACK_SIZE        0x1000
#define PWM_TASK_PRIO              (osPriority_t)(17)

// 新增PWM时钟相关定义
#define PWM_CLK_FREQ_HZ            80000000  // 假设PWM时钟源为80MHz
#define DESIRED_PWM_FREQ_HZ        10000     // 目标频率2kHz

// 计算周期计数值
#define PWM_PERIOD_COUNTS          (PWM_CLK_FREQ_HZ / DESIRED_PWM_FREQ_HZ)

static errcode_t pwm_sample_callback(uint8_t channel)
{
    osal_printk("PWM %d, cycle done. \r\n", channel);
    return ERRCODE_SUCC;
}

/*
 * PWM初始化函数 - 修正版
 * 参数说明：
 *   gpio: PWM通道号(0-3)
 *   duty: 占空比百分比(0-100)
 */
static void GPIO_PWM_INIT(int8_t gpio, int8_t duty)
{
    // 计算高低电平计数值
    uint32_t high_counts = (PWM_PERIOD_COUNTS * duty) / 100;
    uint32_t low_counts = PWM_PERIOD_COUNTS - high_counts;
    
    pwm_config_t cfg = {
        .low_time = low_counts,     // 低电平时钟周期数
        .high_time = high_counts,   // 高电平时钟周期数
        .offset_time = 0,           // 相位偏移
        .cycles = 0,                // 无限循环
        .repeat = true              // 重复模式
    };
    
    uapi_pwm_open(gpio, &cfg);
}

/*
 * PWM占空比更新函数 - 修正版
 * 参数说明：
 *   channel_update: 要更新的PWM通道(0-3)
 *   duty: 新占空比百分比(0-100)
 * 返回值：
 *   错误码(参考errcode.h)
 */
errcode_t DUTY_update(int8_t channel_update, int8_t duty)
{
    // 计算新的高低电平计数值
    uint32_t high_counts = (PWM_PERIOD_COUNTS * duty) / 100;
    uint32_t low_counts = PWM_PERIOD_COUNTS - high_counts;
    
    // 优先使用专用API
    #if defined(CONFIG_PWM_USING_V150)
    return uapi_pwm_update_duty_ratio(channel_update, low_counts, high_counts);
    #else
    // 备用方案：关闭后重新配置
    uapi_pwm_close(channel_update);
    
    pwm_config_t cfg = {
        .low_time = low_counts,
        .high_time = high_counts,
        .offset_time = 0,
        .cycles = 0,
        .repeat = true
    };
    
    errcode_t ret = uapi_pwm_open(channel_update, &cfg);
    if(ret != ERRCODE_SUCC) {
        return ret;
    }
    return uapi_pwm_start(channel_update);
    #endif
}

void pwm_start(void)
{
    // 批量初始化0-3的PWM配置
    for(int8_t channel_init = 0; channel_init < 4; channel_init++) {
        uapi_pin_set_mode(channel_init, PWM_PIN_MODE);
    }
    
    uapi_pwm_init();
    
    // 初始化PWM通道，初始占空比10%
    for(int8_t channel_init = 0; channel_init < 4; channel_init++) {
        GPIO_PWM_INIT(channel_init, 10);
    }
    
    uint8_t channel_id[4] = {0, 1, 2, 3};
    uapi_pwm_set_group(0, channel_id, 4);
    uapi_pwm_start_group(0);
}

void  pwm_stop(void)
{
    uapi_pwm_close(0);
    uapi_pwm_close(1);
    uapi_pwm_close(2);
    uapi_pwm_close(3);
}

void *pwm_task(const char *arg)
{
    UNUSED(arg);
    
    // 批量初始化0-3的PWM配置
    for(int8_t channel_init = 0; channel_init < 4; channel_init++) {
        uapi_pin_set_mode(channel_init, PWM_PIN_MODE);
    }
    
    uapi_pwm_init();
    
    // 初始化PWM通道，初始占空比10%
    for(int8_t channel_init = 0; channel_init < 4; channel_init++) {
        GPIO_PWM_INIT(channel_init, 100);
    }
    
    uint8_t channel_id[4] = {0, 1, 2, 3};
    uapi_pwm_set_group(0, channel_id, 4);
    uapi_pwm_start_group(0);
    
    int8_t i = 10;
    /*while(1) {
        osal_msleep(1000);
        DUTY_update(2, i);  // 更新通道2的占空比
        i += 10;
        if(i == 100) i = 10;
    }*/
    return NULL;
}
