#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "systick.h"
#include "watchdog.h"
#include "app_init.h"
#include "motor_control.h"
#include "pwm.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "tcxo.h"
pwm_config_t Motor4_pwm = {
        1000,     //低电平
        0,    //高电平
        0,
        0,
        true
    };
pwm_config_t Motor5_pwm = {
        1000,     //低电平
        0,    //高电平
        0,
        0,
        true
    };
pwm_config_t Motor6_pwm = {
        1000,     //低电平
        0,    //高电平
        0,
        0,
        true
    };    

static errcode_t pwm4_callback(uint8_t channel){
    osal_printk("PWM0's channel %d, cycle done. \r\n", channel);
    return ERRCODE_SUCC;
}
static errcode_t pwm5_callback(uint8_t channel)
{
    osal_printk("PWM0's channel %d, cycle done. \r\n", channel);
    return ERRCODE_SUCC;
}
static errcode_t pwm6_callback(uint8_t channel)
{
    osal_printk("PWM0's channel %d, cycle done. \r\n", channel);
    return ERRCODE_SUCC;
}
void Motor4_Init()//喂球电机的初始化配置
{
    uapi_pin_set_mode(11, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(11, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(11, GPIO_LEVEL_HIGH);
    uapi_pin_set_mode(12, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(12, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(12, GPIO_LEVEL_LOW);
    uapi_pin_set_mode(Motor4, PWM_PIN_MODE);
    uapi_pwm_open(PWM4_CHANNEL, &Motor4_pwm);
    uapi_pwm_unregister_interrupt(PWM4_CHANNEL);
    uapi_pwm_register_interrupt(PWM4_CHANNEL, pwm4_callback);
    uint8_t channel_id = PWM4_CHANNEL;
    uapi_pwm_set_group(PWM4_GROUP_ID, &channel_id, 1);
    errcode_t ret = uapi_pwm_start_group(PWM4_GROUP_ID);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Motor4 Init fail, err=%d\r\n", ret);
    }
    else {
        osal_printk("Motor4 Init SUCC!\n");
    }
}
void Motor5_Init()//喂球电机的初始化配置
{
    uapi_pin_set_mode(7, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(7, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(7, GPIO_LEVEL_HIGH);
    uapi_pin_set_mode(8, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(8, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(8, GPIO_LEVEL_LOW);
    uapi_pin_set_mode(Motor5, PWM_PIN_MODE);
    uapi_pwm_open(PWM5_CHANNEL, &Motor5_pwm);
    uapi_pwm_unregister_interrupt(PWM5_CHANNEL);
    uapi_pwm_register_interrupt(PWM5_CHANNEL, pwm5_callback);
    uint8_t channel_id = PWM5_CHANNEL;
    uapi_pwm_set_group(PWM5_GROUP_ID, &channel_id, 1);
    errcode_t ret = uapi_pwm_start_group(PWM5_GROUP_ID);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Motor5 Init fail, err=%d\r\n", ret);
    }
    else {
        osal_printk("Motor5 Init SUCC!\n");
    }
}
void Motor6_Init()//喂球电机的初始化配置
{
    uapi_pin_set_mode(9, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(9, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(9, GPIO_LEVEL_HIGH);
    uapi_pin_set_mode(10, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(10, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
    uapi_pin_set_mode(Motor6, PWM_PIN_MODE);
    uapi_pwm_open(PWM6_CHANNEL, &Motor6_pwm);
    uapi_pwm_unregister_interrupt(PWM6_CHANNEL);
    uapi_pwm_register_interrupt(PWM6_CHANNEL, pwm6_callback);
    uint8_t channel_id = PWM6_CHANNEL;
    uapi_pwm_set_group(PWM6_GROUP_ID, &channel_id, 1);
    errcode_t ret = uapi_pwm_start_group(PWM6_GROUP_ID);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Motor6 Init fail, err=%d\r\n", ret);
    }
    else {
        osal_printk("Motor6 Init SUCC!\n");
    }
}

errcode_t MotorSetSpeed(uint8_t channel, unsigned int speed)
{
    errcode_t ret = 0;
    if(channel == 4){
        Motor4_pwm.high_time = speed ;
        Motor5_pwm.low_time = routine -speed ;
        uapi_pwm_close(channel);
        uapi_pwm_open(PWM4_CHANNEL, &Motor4_pwm);
        uapi_pwm_unregister_interrupt(PWM4_CHANNEL);
        uapi_pwm_register_interrupt(PWM4_CHANNEL, pwm4_callback);
        uint8_t channel_id = PWM4_CHANNEL;
        uapi_pwm_set_group(PWM4_GROUP_ID, &channel_id, 1);
        ret = uapi_pwm_start_group(PWM4_GROUP_ID);
        if (ret != ERRCODE_SUCC) {
            osal_printk("MotorSetSpeed: ch%d update fail, err=%d\r\n", channel, ret);
            }
         else {
         osal_printk("MotorSetSpeed: ch%d update  SUCC! \nSpeed is :%d\r\n", channel,speed);
    }
    }
    if(channel == 5){
        Motor4_pwm.high_time = speed ;
        Motor5_pwm.low_time = routine -speed ;
        uapi_pwm_close(channel);
        uapi_pwm_open(PWM5_CHANNEL, &Motor5_pwm);
        uapi_pwm_unregister_interrupt(PWM5_CHANNEL);
        uapi_pwm_register_interrupt(PWM5_CHANNEL, pwm5_callback);
        uint8_t channel_id = PWM5_CHANNEL;
        uapi_pwm_set_group(PWM5_GROUP_ID, &channel_id, 1);
        ret = uapi_pwm_start_group(PWM5_GROUP_ID);
        if (ret != ERRCODE_SUCC) {
            osal_printk("MotorSetSpeed: ch%d update fail, err=%d\r\n", channel, ret);
            }
         else {
         osal_printk("MotorSetSpeed: ch%d update  SUCC! \nSpeed is :%d\r\n", channel,speed);
    }
    }
    if(channel == 6){
        Motor4_pwm.high_time = speed ;
        Motor5_pwm.low_time = routine -speed ;
        uapi_pwm_close(channel);
        uapi_pwm_open(PWM6_CHANNEL, &Motor6_pwm);
        uapi_pwm_unregister_interrupt(PWM6_CHANNEL);
        uapi_pwm_register_interrupt(PWM6_CHANNEL, pwm6_callback);
        uint8_t channel_id = PWM6_CHANNEL;
        uapi_pwm_set_group(PWM6_GROUP_ID, &channel_id, 1);
        ret = uapi_pwm_start_group(PWM6_GROUP_ID);
        if (ret != ERRCODE_SUCC) {
            osal_printk("MotorSetSpeed: ch%d update fail, err=%d\r\n", channel, ret);
            }
         else {
         osal_printk("MotorSetSpeed: ch%d update  SUCC! \nSpeed is :%d\r\n", channel,speed);
    }
    }
    return ret;
}

// errcode_t EngineTurnMid(uint8_t channel)
// {
//     errcode_t ret = uapi_pwm_update_duty_ratio(channel, 740000 , 60000);
//     if (ret != ERRCODE_SUCC) {
//         osal_printk("ServoSetMiddle: ch%d update fail, err=%d\r\n", channel, ret);
//     }
//     else {
//         osal_printk("ServoSetMiddle: ch%d update  SUCC!\r\n", channel);
//     }
    
//     return ret;
// }

// /* Turn 90 degrees to the right of the steering gear
//  * 1、依据角度与脉冲的关系，设置高电平时间为500微秒
//  * 2、不断地发送信号，控制舵机向右旋转90度
//  */
// /*  Steering gear turn right */
// errcode_t EngineTurnRight(uint8_t channel)
// {
//     errcode_t ret = uapi_pwm_update_duty_ratio(channel, SERVO_PERIOD_US-SERVO_MAX_US, SERVO_MAX_US );
//     if (ret != ERRCODE_SUCC) {
//         osal_printk("ServoSetRight: ch%d update fail, err=%d\r\n", channel, ret);
//     }
//     else {
//         osal_printk("ServoSetRight: ch%d update  SUCC!\r\n", channel);
//     }
    
//     return ret;
// }

// /* Turn 90 degrees to the left of the steering gear
//  * 1、依据角度与脉冲的关系，设置高电平时间为2500微秒
//  * 2、不断地发送信号，控制舵机向左旋转90度
//  */
// /* Steering gear turn left */
// errcode_t EngineTurnLeft(uint8_t channel)
// {
//     errcode_t ret = uapi_pwm_update_duty_ratio(channel, SERVO_PERIOD_US-SERVO_MIN_US , SERVO_MIN_US );
//     if (ret != ERRCODE_SUCC) {
//         osal_printk("ServoSetLeft: ch%d update fail, err=%d\r\n", channel, ret);
//     }
//     else {
//         osal_printk("ServoSetLeft: ch%d update  SUCC!\r\n", channel);
//     }
    
//     return ret;
// }
