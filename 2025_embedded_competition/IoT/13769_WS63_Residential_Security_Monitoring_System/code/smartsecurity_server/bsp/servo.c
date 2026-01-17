#include "servo.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "systick.h"
#include "cmsis_os2.h"      // 用于创建后台任务(循环)
#include "app_init.h"       // 用于访问全局变量 sys_msg_data
#include "voice_module.h"   // 用于语音播报
#include "bsp_init.h"   // 用于蜂鸣器控制
#include "mqtt.h" 

// --- 宏定义 ---
#define SERVO_PIN               2       // 舵机连接的GPIO口
#define SERVO_PERIOD_US         20000   // PWM周期: 20ms (50Hz)
#define PULSE_COUNT             30      // 驱动舵机转动发送的脉冲个数

#define SERVO_MIN_DEGREE        0
#define SERVO_MAX_DEGREE        270   // 改为实际最大角度
#define SERVO_MIN_DUTY_US       500     // 0度对应的高电平时间(us)
#define SERVO_MAX_DUTY_US       2500    // 180度对应的高电平时间(us)

extern msg_data_t sys_msg_data;
void Servo_SetAngleByDegree(int degree);
void CloseWindow(void);
void OpenWindow(void);



/**
 * @brief 底层函数，通过GPIO模拟PWM驱动舵机转到指定角度
 */
void Servo_SetAngleByDegree(int degree)
{

    // 角度限幅
    degree = (degree < SERVO_MIN_DEGREE) ? SERVO_MIN_DEGREE : 
            ((degree > SERVO_MAX_DEGREE) ? SERVO_MAX_DEGREE : degree);
    
    // 计算高电平时间
    unsigned int duty_us = SERVO_MIN_DUTY_US + (unsigned int)(SERVO_MAX_DUTY_US - SERVO_MIN_DUTY_US) * degree / SERVO_MAX_DEGREE;
    
    // 发送一串脉冲确保舵机转动到位
    for (int i = 0; i < PULSE_COUNT; i++) {
        uapi_gpio_set_val(SERVO_PIN, GPIO_LEVEL_HIGH);
        uapi_systick_delay_us(duty_us);
        uapi_gpio_set_val(SERVO_PIN, GPIO_LEVEL_LOW);
        uapi_systick_delay_us(SERVO_PERIOD_US - duty_us);
    }
}

/**
 * @brief 内部函数：关窗 (舵机转到0度)
 */
void CloseWindow(void)
{
    Servo_SetAngleByDegree(180);
    strcpy(sys_msg_data.windowStatus, "OFF"); // 强制同步为字符串
    
    // 立即触发属性上报
    char msg[128];
    sprintf(msg, "{\"windowStatus\":\"%s\"}", sys_msg_data.windowStatus);
    mqtt_publish(MQTT_DATATOPIC_PUB, msg);
}

/**
 * @brief 内部函数：开窗 (舵机转到90度)
 */
void OpenWindow(void)
{

    Servo_SetAngleByDegree(0);
    strcpy(sys_msg_data.windowStatus, "ON"); // 强制同步为字符串

    // 立即触发属性上报
    char msg[128];
    sprintf(msg, "{\"windowStatus\":\"%s\"}", sys_msg_data.windowStatus);
    mqtt_publish(MQTT_DATATOPIC_PUB, msg);
}


/**
 * @brief (公开接口) 初始化舵机并启动后台自动控制循环
 */
int S92RInit(void)
{
    // 1. 初始化GPIO口
    uapi_pin_set_mode(SERVO_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(SERVO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(SERVO_PIN, GPIO_LEVEL_LOW);
    printf("[Servo Driver] GPIO %d 初始化完成。\n", SERVO_PIN);

    // 初始状态设定：默认开窗
    OpenWindow();
    return 0; // 初始化成功
}