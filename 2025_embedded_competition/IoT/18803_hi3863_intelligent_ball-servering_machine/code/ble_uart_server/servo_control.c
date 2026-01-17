#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "systick.h"
#include "watchdog.h"
#include "app_init.h"
#include "servo_control.h"
#include "pwm.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "tcxo.h"

void SetDuty(unsigned int Servo,unsigned int duty)
{
    unsigned int time = FREQ_TIME;
    uapi_gpio_set_val(Servo, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(Servo, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

void SetAngle(unsigned int Servo,unsigned int angle)
{       
    
    unsigned int duty = (unsigned int)(500 + (angle*2000)/180);
    for (int i = 0; i < COUNT; i++) {
        SetDuty(Servo,duty);
    }
    osal_printk("Servo%d is %d` \n",Servo,angle);
}

void Servo0_Init(void)//底座舵机的初始化配置
{
    uapi_pin_set_mode(Servo0, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Servo0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Servo0, GPIO_LEVEL_LOW);
    SetAngle(Servo0,90);
    osal_printk("SERVO Init Success!\n");
}
void Servo12_Init(void)//两侧舵机的初始化配置
{
    uapi_pin_set_mode(Servo1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(Servo2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Servo1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(Servo2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Servo1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(Servo2, GPIO_LEVEL_LOW);
    Servo12SetAngle(90);
    osal_printk("SERVO12 Init Success!\n");
}
void Servo3_Init(void)//侧面控制旋转的360舵机
{
    uapi_pin_set_mode(Servo3, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Servo3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Servo3, GPIO_LEVEL_LOW);
    SetDuty(Servo3,0);
    osal_printk("SERVO3 Init Success!\n");
}

void Servo12SetAngle(unsigned int angle)
{       
    
    unsigned int duty = (unsigned int)(500 + (angle*2000)/180);
    for (int i = 0; i < COUNT; i++) {
        unsigned int time = FREQ_TIME;
        uapi_gpio_set_val(Servo1, GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(Servo2, GPIO_LEVEL_HIGH);
        uapi_systick_delay_us(duty);
        uapi_gpio_set_val(Servo1, GPIO_LEVEL_LOW);
        uapi_gpio_set_val(Servo2, GPIO_LEVEL_LOW);
        uapi_systick_delay_us(time - duty);
    }
    osal_printk("Servo12 is %d` \n",angle);
}

















// pwm_config_t Servo0_pwm = {
//         740000,     //低电平
//         60000,    //高电平
//         0,
//         0,
//         true
//     };

// static errcode_t pwm0_callback(uint8_t channel)//这个回调函数就可以用于闭环控制！
// {
//     osal_printk("PWM0's channel %d, cycle done. \r\n", channel);
//     return ERRCODE_SUCC;
// }

// void Servo0_Init()//底座舵机的初始化配置
// {

//     uapi_pin_set_mode(Servo0, PWM_PIN_MODE);
//     uapi_pwm_open(PWM0_CHANNEL, &Servo0_pwm);
//     uapi_pwm_unregister_interrupt(PWM0_CHANNEL);
//     uapi_pwm_register_interrupt(PWM0_CHANNEL, pwm0_callback);
//     uint8_t channel_id = PWM0_CHANNEL;
//     uapi_pwm_set_group(PWM0_GROUP_ID, &channel_id, 1);
//     errcode_t ret = uapi_pwm_start_group(PWM0_GROUP_ID);
//     if (ret != ERRCODE_SUCC) {
//         osal_printk("Servo0 Init fail, err=%d\r\n", ret);
//     }
//     else {
//         osal_printk("Servo0 Init SUCC!\n");
//     }
//     // uint32_t fre = uapi_pwm_get_frequency(PWM0_CHANNEL);
//     // osal_printk("fre is : %d\n",fre);
    
// }

// errcode_t ServoSetAngle(uint8_t channel, unsigned int angle)
// {
//     // if (angle > 180) angle = 180;          // 上限保护
//     /* 1. 角度 → 高电平 (us)，线性插值 */
//     uint32_t high_us = SERVO_MIN_US +
//                        ((uint32_t)angle * (SERVO_MAX_US - SERVO_MIN_US)) / 180;

//     /* 2. 低电平时长 = 总周期 - 高电平 */
//     uint32_t low_us  = SERVO_PERIOD_US - high_us;

//     /* 3. 热更新占空比；下一 PWM 周期自动生效 */
//     errcode_t ret = 0;
//     if(channel == 0){
//         Servo0_pwm.high_time = high_us ;
//         Servo0_pwm.low_time = low_us ;
//         uapi_pwm_close(channel);
//         uapi_pwm_open(PWM0_CHANNEL, &Servo0_pwm);
//         uapi_pwm_unregister_interrupt(PWM0_CHANNEL);
//         uapi_pwm_register_interrupt(PWM0_CHANNEL, pwm0_callback);
//         uint8_t channel_id = PWM0_CHANNEL;
//         uapi_pwm_set_group(PWM0_GROUP_ID, &channel_id, 1);
//         ret = uapi_pwm_start_group(PWM0_GROUP_ID);
//         if (ret != ERRCODE_SUCC) {
//             osal_printk("ServoSetAngle: ch%d update fail, err=%d\r\n", channel, ret);
//             }
//          else {
//          osal_printk("ServoSetAngle: ch%d update  SUCC! \nAngle is :%d\r\n", channel,angle);
//     }
//     }
    
//     return ret;
// }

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

