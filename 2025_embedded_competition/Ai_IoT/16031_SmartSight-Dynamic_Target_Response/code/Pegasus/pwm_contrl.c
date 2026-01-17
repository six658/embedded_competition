#include <stdio.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "hi_time.h"
#include "iot_pwm.h"
#include "stdbool.h"
#define  FREQ_TIME    20000
#define IOT_FREQ 65535
#define IOT_DUTY_LEFT_HEAD 1
#define IOT_DUTY_RIGHT_HEAD 82
#define IOT_DUTY_LEFT_DOWN 90
#define IOT_DUTY_RIGHT_DOWN 1
#define IOT_DUTY_LEFT_ALL 98
#define IOT_PWM_PORT_PWM0 0
#define IOT_PWM_PORT_PWM1 1

#define MOTOR_BASE_SPEED  80    // 基础速度 (0-100)
#define MOTOR_MAX_SPEED   98   // 最大速度

#define GUN_COOLDOWN 2000    // 发射冷却时间(ms)

static uint32_t last_gun_time = 0;  // 上次发射时间

extern int target_locked = false;
static osMutexId_t g_pwm_mutex;
void pwm_init(void){
    IoTGpioInit(IOT_IO_NAME_GPIO_11);//控制一级发射电源
    IoTGpioInit(IOT_IO_NAME_GPIO_13);//控制升压
    IoTGpioInit(IOT_IO_NAME_GPIO_14);//控制发送
    IoTGpioInit(IOT_IO_NAME_GPIO_6);//舵机
    IoTGpioInit(IOT_IO_NAME_GPIO_5);//车
    IoTGpioInit(IOT_IO_NAME_GPIO_7);//PWM控制车
    IoTGpioInit(IOT_IO_NAME_GPIO_8);//PWM控制车
    IoTGpioInit(IOT_IO_NAME_GPIO_2);//车
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_PWM0_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_8, IOT_IO_FUNC_GPIO_8_PWM1_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_2, IOT_IO_FUNC_GPIO_2_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_11, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_13, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_14, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_8, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_2, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM0);
    IoTPwmInit(IOT_PWM_PORT_PWM1);
    IoTPwmStart(IOT_PWM_PORT_PWM0, 1, IOT_FREQ);
    IoTPwmStart(IOT_PWM_PORT_PWM1, 1, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_11, 0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, 0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14, 0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, 0);
}
void car_stop(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 0);
    IoTPwmStart(IOT_PWM_PORT_PWM0, 1, IOT_FREQ);
    IoTPwmStart(IOT_PWM_PORT_PWM1, 1, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 0);
}
void car_head(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 1);
    IoTPwmStart(IOT_PWM_PORT_PWM0, IOT_DUTY_LEFT_HEAD, IOT_FREQ);
    IoTPwmStart(IOT_PWM_PORT_PWM1, IOT_DUTY_RIGHT_HEAD, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 0);
}
void car_down(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 0);
    IoTPwmStart(IOT_PWM_PORT_PWM0, IOT_DUTY_LEFT_DOWN, IOT_FREQ);
    IoTPwmStart(IOT_PWM_PORT_PWM1, IOT_DUTY_RIGHT_DOWN, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 1);
}
void car_left(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 0);
    IoTPwmStart(IOT_PWM_PORT_PWM0, 99, IOT_FREQ);
    IoTPwmStart(IOT_PWM_PORT_PWM1, 99, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 0);
}
void car_right(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 1);
    IoTPwmStart(IOT_PWM_PORT_PWM0, 1, IOT_FREQ);
    IoTPwmStart(IOT_PWM_PORT_PWM1, 1, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 1);
}
void PWM_SetDutyCycle(unsigned int duty){
    // 关闭中断（最强制保护）
    uint32_t intSave = LOS_IntLock();
    unsigned int time = FREQ_TIME;
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE1);
    hi_udelay(duty);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    hi_udelay(time - duty);
    LOS_IntRestore(intSave);
}
void Send_Gun(void){
    // 关闭中断（最强制保护）
    uint32_t intSave = LOS_IntLock();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_11, 1);
    hi_udelay(50000);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, 1);
    hi_udelay(2000000);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, 0);
    hi_udelay(400000);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14, 1);
    hi_udelay(600000);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14, 0);
    hi_udelay(1000000);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_11, 0);
    LOS_IntRestore(intSave);
}
// 通用电机控制函数
static void MotorControl(int left_speed, int right_speed) {
    // 左侧电机控制
    if (left_speed > 0) {
        IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 1); // 正转
        IoTPwmStart(IOT_PWM_PORT_PWM0, 99-abs(left_speed), IOT_FREQ);
    } else if (left_speed < 0) {
        IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, 0); // 反转
        IoTPwmStart(IOT_PWM_PORT_PWM0, abs(left_speed), IOT_FREQ);
    } else {
        IoTPwmStart(IOT_PWM_PORT_PWM0, 0, IOT_FREQ); // 停止
    }

    // 右侧电机控制
    if (right_speed > 0) {
        IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 0); // 正转
        IoTPwmStart(IOT_PWM_PORT_PWM1, abs(right_speed), IOT_FREQ);
    } else if (right_speed < 0) {
        IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, 1); // 反转
        IoTPwmStart(IOT_PWM_PORT_PWM1, 99-abs(right_speed), IOT_FREQ);
    } else {
        IoTPwmStart(IOT_PWM_PORT_PWM1, 0, IOT_FREQ); // 停止
    }
}
void TrackMiddleX(int x_center,int MIDDLE_X) {
    int x_error = x_center - MIDDLE_X;
    float turn_ratio = x_error / ((float)MIDDLE_X-100); // -1.0~1.0
    
    // 差速控制计算
    int left_speed = MOTOR_BASE_SPEED * turn_ratio;
    int right_speed = -MOTOR_BASE_SPEED * turn_ratio;

    // if(abs(left_speed-base_speed_all)<=5||abs(right_speed-base_speed_all)<=5){
    //     left_speed = left_speed+(left_speed-base_speed_all)*5;
    //     right_speed = right_speed+(right_speed-base_speed_all)*5;
    // }else if(abs(left_speed-base_speed_all)<=10||abs(right_speed-base_speed_all)<=10){
    //     left_speed = left_speed+(left_speed-base_speed_all)*4;
    //     right_speed = right_speed+(right_speed-base_speed_all)*4;
    // }else if(abs(left_speed-base_speed_all)<=20||abs(right_speed-base_speed_all)<=20){
    //     left_speed = left_speed+(left_speed-base_speed_all)*3;
    //     right_speed = right_speed+(right_speed-base_speed_all)*3;
    // }else if(abs(left_speed-base_speed_all)<=25||abs(right_speed-base_speed_all)<=25){
    //     left_speed = left_speed+(left_speed-base_speed_all)*2;
    //     right_speed = right_speed+(right_speed-base_speed_all)*2;
    // }
    if(abs(left_speed)<=5||abs(right_speed)<=5){
        left_speed = left_speed*5;
        right_speed = right_speed*5;
    }else if(abs(left_speed)<=10||abs(right_speed)<=10){
        left_speed = left_speed*4;
        right_speed = right_speed*4;
    }else if(abs(left_speed)<=20||abs(right_speed)<=20){
        left_speed = left_speed*3;
        right_speed = right_speed*3;
    }else if(abs(left_speed)<=25||abs(right_speed)<=25){
        left_speed = left_speed*2;
        right_speed = right_speed*2;
    }
    if(abs(left_speed<=60)||abs(right_speed)<=60){
        if(left_speed>0){
            left_speed = left_speed + 20;
            right_speed = right_speed - 30;
        }
        else{
            left_speed = left_speed - 10;
            right_speed = right_speed + 15;
        }
    }
    // else if(abs(left_speed>=80)||abs(right_speed)>=80){
    //     if(left_speed>0){
    //         left_speed = left_speed - 10;
    //         right_speed = right_speed + 10;
    //     }else if(left_speed<0){
    //         left_speed = left_speed + 10;
    //         right_speed = right_speed - 10;
    //     }
    // }
    
    // 速度限幅
    left_speed = (left_speed > MOTOR_MAX_SPEED) ? MOTOR_MAX_SPEED : 
                (left_speed < -MOTOR_MAX_SPEED) ? -MOTOR_MAX_SPEED : left_speed;
    right_speed = (right_speed > MOTOR_MAX_SPEED) ? MOTOR_MAX_SPEED : 
                 (right_speed < -MOTOR_MAX_SPEED) ? -MOTOR_MAX_SPEED : right_speed;
    MotorControl(left_speed, right_speed);
}
// 带冷却的发射控制
void SafeSendGun(void) {
    uint32_t now = osKernelGetTickCount();
    if(now - last_gun_time >= GUN_COOLDOWN) {
        Send_Gun();
        last_gun_time = now;
        printf("Gun fired! Next available at %lu\n", last_gun_time + GUN_COOLDOWN);
        target_locked = true;
    } else {
        printf("Gun cooling down! Remaining: %lums\n", 
              GUN_COOLDOWN - (now - last_gun_time));
    }
}
