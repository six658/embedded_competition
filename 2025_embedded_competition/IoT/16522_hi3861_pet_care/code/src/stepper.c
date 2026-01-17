#include "stepper.h"
#include "hi_time.h"
#include "stdio.h"
#include <stdlib.h>

// 步进电机8步序列 (4相8拍)
static const uint8_t stepSequence[8] = {
    0x09,  // 1001
    0x08,  // 1000
    0x0C,  // 1100
    0x04,  // 0100
    0x06,  // 0110
    0x02,  // 0010
    0x03,  // 0011
    0x01   // 0001
};

static int currentPosition = 0;  // 当前步进位置

void Stepper_Init(void) {
    // 初始化GPIO
    GpioInit();
    
    // 设置GPIO复用功能为普通GPIO
    IoSetFunc(STEPPER_IN1_PIN, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    IoSetFunc(STEPPER_IN2_PIN, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    IoSetFunc(STEPPER_IN3_PIN, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);
    IoSetFunc(STEPPER_IN4_PIN, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    
    // 设置引脚方向为输出
    GpioSetDir(STEPPER_IN1_PIN, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(STEPPER_IN2_PIN, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(STEPPER_IN3_PIN, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(STEPPER_IN4_PIN, WIFI_IOT_GPIO_DIR_OUT);
    
    // 初始状态，所有引脚置低
    GpioSetOutputVal(STEPPER_IN1_PIN, 0);
    GpioSetOutputVal(STEPPER_IN2_PIN, 0);
    GpioSetOutputVal(STEPPER_IN3_PIN, 0);
    GpioSetOutputVal(STEPPER_IN4_PIN, 0);
    
    printf("Stepper motor initialized.\n");
}

void Stepper_Step(int steps, int direction) {
    int stepDelay = 2000;  // 微秒延迟，控制步进速度
    
    for (int i = 0; i < steps; i++) {
        currentPosition += direction;
        
        // 确保位置在0-7范围内
        if (currentPosition >= 8) {
            currentPosition = 0;
        } else if (currentPosition < 0) {
            currentPosition = 7;
        }
        
        // 设置引脚状态
        GpioSetOutputVal(STEPPER_IN1_PIN, (stepSequence[currentPosition] & 0x01) ? 1 : 0);
        GpioSetOutputVal(STEPPER_IN2_PIN, (stepSequence[currentPosition] & 0x02) ? 1 : 0);
        GpioSetOutputVal(STEPPER_IN3_PIN, (stepSequence[currentPosition] & 0x04) ? 1 : 0);
        GpioSetOutputVal(STEPPER_IN4_PIN, (stepSequence[currentPosition] & 0x08) ? 1 : 0);
        
        hi_udelay(stepDelay);
    }
}

void Stepper_Rotate(int degrees) {
    int steps = (int)((degrees / 360.0) * STEPS_PER_REVOLUTION);
    int direction = (steps > 0) ? 1 : -1;
    
    Stepper_Step(abs(steps), direction);
    
}

void Stepper_Stop(void) {
    // 停止时关闭所有线圈
    GpioSetOutputVal(STEPPER_IN1_PIN, 0);
    GpioSetOutputVal(STEPPER_IN2_PIN, 0);
    GpioSetOutputVal(STEPPER_IN3_PIN, 0);
    GpioSetOutputVal(STEPPER_IN4_PIN, 0);
}
