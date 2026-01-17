#include "DC_motor.h"

extern volatile int home_window_value;

/**
 * @file PWM控制模块
 * @brief 包含PWM初始化和电机速度控制函数
 */

/**
 * @brief 初始化PWM通道
 * @details 配置并启动两个PWM通道，分别用于控制不同的电机
 */
void PWM_Init(void)
{
    // 配置PWM参数：频率10000Hz，周期30000，初始占空比0%，使能输出
    pwm_config_t PWM_level = {10000, 30000, 0, 0, true};
    // 设置PWM通道对应的GPIO引脚模式
    uapi_pin_set_mode(PWM_GPIO_0, PWM_PIN_MODE);
    uapi_pin_set_mode(PWM_GPIO_1, PIN_MODE_1);

    // 初始化PWM驱动
    uapi_pwm_init();
    // 打开并配置两个PWM通道
    uapi_pwm_open(PWM_CHANNEL0, &PWM_level);
    uapi_pwm_open(PWM_CHANNEL1, &PWM_level);

    // 将PWM通道0加入组1并启动
    uint8_t channel_id = PWM_CHANNEL0;
    uapi_pwm_set_group(1, &channel_id, 1);
    uapi_pwm_start(PWM_CHANNEL0);

    // 将PWM通道1加入组2并启动
    channel_id = PWM_CHANNEL1;
    uapi_pwm_set_group(2, &channel_id, 1);
    uapi_pwm_start(PWM_CHANNEL1);
}

/**
 * @brief 控制电机0的转速
 * @details 通过PWM信号控制电机0的转速，转速范围0-100%
 * @param speed 电机转速(0-100)
 */
void Motor_Speed_Run0(uint8_t speed)
{
    // 将0-100的速度值映射到PWM占空比值(0-40000)
    uint32_t l_pwm = speed * 400;
    uint32_t l_temp = 40000 - l_pwm;
    // 配置PWM参数：占空比=l_pwm/(l_pwm+l_temp)
    pwm_config_t PWM_level = {l_pwm, l_temp, 0, 0, true};
        
    // 初始化PWM驱动
    uapi_pwm_init();
    // 打开并配置PWM通道0
    uapi_pwm_open(PWM_CHANNEL0, &PWM_level);

    // 将PWM通道0加入组1并启动
    uint8_t channel_id = PWM_CHANNEL0;
    uapi_pwm_set_group(1, &channel_id, 1);
    uapi_pwm_start(PWM_CHANNEL0);
}

/**
 * @brief 控制电机1的转速
 * @details 通过PWM信号控制电机1的转速，转速范围0-100%
 * @param speed 电机转速(0-100)
 */
void Motor_Speed_Run1(uint8_t speed)
{
    // 将0-100的速度值映射到PWM占空比值(0-40000)
    uint32_t l_pwm = speed * 400;
    uint32_t l_temp = 40000 - l_pwm;
    // 配置PWM参数：占空比=l_pwm/(l_pwm+l_temp)
    pwm_config_t PWM_level = {l_pwm, l_temp, 0, 0, true};
        
    // 初始化PWM驱动
    uapi_pwm_init();
    // 打开并配置PWM通道1
    uapi_pwm_open(PWM_CHANNEL1, &PWM_level);

    // 将PWM通道1加入组2并启动
    uint8_t channel_id = PWM_CHANNEL1;
    uapi_pwm_set_group(2, &channel_id, 1);
    uapi_pwm_start(PWM_CHANNEL1);
}



