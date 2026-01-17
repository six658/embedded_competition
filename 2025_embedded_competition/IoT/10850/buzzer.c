#include <stdint.h>  // 添加这一行，包含标准整数类型定义
#include "buzzer.h"
#include "los_task.h"

// 初始化蜂鸣器
void BUZZER_Init(void) {
    GpioInit();
    IoSetFunc(BUZZER_PIN, BUZZER_FUNC);
    GpioSetDir(BUZZER_PIN, WIFI_IOT_GPIO_DIR_OUT);
    BUZZER_Off();
    printf("=== 蜂鸣器初始化完成 ===\n");
}

// 打开蜂鸣器
void BUZZER_On(void) {
    GpioSetOutputVal(BUZZER_PIN, 1);
    printf("=== 蜂鸣器已开启 ===\n");
}

// 关闭蜂鸣器
void BUZZER_Off(void) {
    GpioSetOutputVal(BUZZER_PIN, 0);
    printf("=== 蜂鸣器已关闭 ===\n");
}

// 蜂鸣器报警函数（鸣叫n次，间隔interval毫秒）
void BUZZER_Alert(uint8_t times, uint32_t interval) {
    for (uint8_t i = 0; i < times; i++) {
        BUZZER_On();
        LOS_TaskDelay(interval / 10); // 转换为Tick
        BUZZER_Off();
        if (i < times - 1) {
            LOS_TaskDelay(interval / 10);
        }
    }
}