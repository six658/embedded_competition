#include <stdio.h>
#include "bsp_dc_motor.h"
#include "hi_gpio.h"
#include "bsp_pwm.h"
#include "hi_pwm.h"


#define PWM_DUTY_CYCLE 25
#define PWM_FREQUENCY 1000

// 定义电机控制引脚
#define MOTOR_1_IN1 HI_GPIO_IDX_0
#define MOTOR_1_IN2 HI_GPIO_IDX_1  //左前轮
#define MOTOR_2_IN1 HI_GPIO_IDX_5
#define MOTOR_2_IN2 HI_GPIO_IDX_6  //右前轮
#define MOTOR_3_IN1 HI_GPIO_IDX_10
#define MOTOR_3_IN2 HI_GPIO_IDX_2  //右后轮
#define MOTOR_4_IN1 HI_GPIO_IDX_8
#define MOTOR_4_IN2 HI_GPIO_IDX_11  //左后轮

// 定义 PWM 引脚
#define MOTOR_1_PWM HI_PWM_PORT_PWM0  //IO07
#define MOTOR_2_PWM HI_PWM_PORT_PWM5  //IO14
#define MOTOR_3_PWM HI_PWM_PORT_PWM3  //IO12
#define MOTOR_4_PWM HI_PWM_PORT_PWM4  //IO13                                       
  

// 初始化电机 GPIO 引脚和 PWM
void dc_motor_init(void)
{
    // 初始化 GPIO 引脚为输出模式
    hi_gpio_init();
    hi_gpio_set_dir(MOTOR_1_IN1, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_1_IN2, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_2_IN1, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_2_IN2, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_3_IN1, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_3_IN2, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_4_IN1, HI_GPIO_DIR_OUT);
    hi_gpio_set_dir(MOTOR_4_IN2, HI_GPIO_DIR_OUT);
                         
    // 初始化 PWM
    hi_pwm_init(MOTOR_1_PWM);
    hi_pwm_init(MOTOR_2_PWM);
    hi_pwm_init(MOTOR_3_PWM);
    hi_pwm_init(MOTOR_4_PWM);

    // 初始化 PWM
    hi_pwm_init(MOTOR_1_PWM);
    hi_pwm_init(MOTOR_2_PWM);
    hi_pwm_init(MOTOR_3_PWM);
    hi_pwm_init(MOTOR_4_PWM);

        // 2. 设置所有GPIO为低电平（刹车状态）
    hi_gpio_set_ouput_val(MOTOR_1_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_1_IN2, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_2_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_2_IN2, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_3_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_3_IN2, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_4_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_ouput_val(MOTOR_4_IN2, HI_GPIO_VALUE0);

        // 3. 添加短暂延时确保设置生效
    usleep(10000);  // 10ms延时
    
    // 4. 调试输出
    printf("所有PWM已停止,所有GPIO设置为低电平\n");
}

// 小车前进
void car_forward(void)
{
    // 电机 1 正转
    hi_gpio_set_output_val(MOTOR_1_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_1_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_1_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 电机 2 正转
    hi_gpio_set_output_val(MOTOR_2_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_2_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_2_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 电机 3 正转
    hi_gpio_set_output_val(MOTOR_3_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_3_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_3_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 电机 4 正转
    hi_gpio_set_output_val(MOTOR_4_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_4_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_4_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);
}

// 后退
void car_backward(void)
{
    hi_gpio_set_output_val(MOTOR_1_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_1_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_1_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 电机 2 正转
    hi_gpio_set_output_val(MOTOR_2_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_2_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_2_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 电机 3 正转
    hi_gpio_set_output_val(MOTOR_3_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_3_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_3_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 电机 4 正转
    hi_gpio_set_output_val(MOTOR_4_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_4_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_4_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);
}


// 小车左转
void car_turn_right(void)
{
    // 左侧电机反转
    hi_gpio_set_output_val(MOTOR_1_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_1_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_1_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    hi_gpio_set_output_val(MOTOR_3_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_3_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_3_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 右侧电机正转
    hi_gpio_set_output_val(MOTOR_2_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_2_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_2_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    hi_gpio_set_output_val(MOTOR_4_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_4_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_4_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);
}

// 小车右转
void car_turn_left(void)
{
    // 右侧电机反转
    hi_gpio_set_output_val(MOTOR_2_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_2_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_2_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    hi_gpio_set_output_val(MOTOR_4_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_4_IN2, HI_GPIO_VALUE1);
    hi_pwm_start(MOTOR_4_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    // 左侧电机正转
    hi_gpio_set_output_val(MOTOR_1_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_1_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_1_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);

    hi_gpio_set_output_val(MOTOR_3_IN1, HI_GPIO_VALUE1);
    hi_gpio_set_output_val(MOTOR_3_IN2, HI_GPIO_VALUE0);
    hi_pwm_start(MOTOR_3_PWM, PWM_DUTY_CYCLE, PWM_FREQUENCY);
}

// 小车停止
void car_stop(void)
{
    // 电机 1 停止
    hi_gpio_set_output_val(MOTOR_1_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_1_IN2, HI_GPIO_VALUE0);
    hi_pwm_stop(MOTOR_1_PWM);

    // 电机 2 停止
    hi_gpio_set_output_val(MOTOR_2_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_2_IN2, HI_GPIO_VALUE0);
    hi_pwm_stop(MOTOR_2_PWM);

    // 电机 3 停止
    hi_gpio_set_output_val(MOTOR_3_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_3_IN2, HI_GPIO_VALUE0);
    hi_pwm_stop(MOTOR_3_PWM);

    // 电机 4 停止
    hi_gpio_set_output_val(MOTOR_4_IN1, HI_GPIO_VALUE0);
    hi_gpio_set_output_val(MOTOR_4_IN2, HI_GPIO_VALUE0);
    hi_pwm_stop(MOTOR_4_PWM);
}