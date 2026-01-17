#ifndef BUZZER_CONTROL_H
#define BUZZER_CONTROL_H

#include <stdint.h>

// 蜂鸣器动作枚举
typedef enum {
    BUZZER_ONE_TIME = 1,
    BUZZER_THREE_TIMES = 2
} BuzzerAction;

// 初始化蜂鸣器
bool init_buzzer(void);

// 控制蜂鸣器
void control_buzzer(BuzzerAction action);

// 清理资源
void deinit_buzzer(void);

#endif // BUZZER_CONTROL_H  