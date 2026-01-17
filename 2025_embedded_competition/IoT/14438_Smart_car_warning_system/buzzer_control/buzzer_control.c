#include "buzzer_control.h"
#include <stdio.h>
#include <hi_gpio.h>
#include <hi_pwm.h>
#include <hi_time.h>

#define BUZZER_GPIO 2  // GPIO2 (PWM1)
#define BUZZER_PWM 1   // PWM通道1

// 初始化蜂鸣器
bool init_buzzer() {
    // 配置GPIO为PWM功能
    hi_gpio_set_func(BUZZER_GPIO, HI_GPIO_FUNC_2_PWM1_OUT);
    
    // 初始化PWM
    if (hi_pwm_init(BUZZER_PWM) != HI_ERR_SUCCESS) {
        printf("Failed to initialize PWM for buzzer\n");
        return false;
    }
    
    // 初始关闭蜂鸣器
    hi_pwm_stop(BUZZER_PWM);
    
    printf("Buzzer initialized\n");
    return true;
}

// 控制蜂鸣器
void control_buzzer(BuzzerAction action) {
    printf("Controlling buzzer: %d\n", action);
    
    // 配置PWM参数：频率2kHz，占空比50%
    hi_pwm_set_clock(HI_PWM_CLK_80M);
    
    switch (action) {
        case BUZZER_ONE_TIME:
            // 响一声，持续500ms
            hi_pwm_start(BUZZER_PWM, 40000, 80000);
            hi_sleep(500);
            hi_pwm_stop(BUZZER_PWM);
            break;
        case BUZZER_THREE_TIMES:
            // 响三声，每声持续300ms，间隔1000ms
            for (int i = 0; i < 3; i++) {
                hi_pwm_start(BUZZER_PWM, 40000, 80000);
                hi_sleep(300);
                hi_pwm_stop(BUZZER_PWM);
                if (i < 2) {
                    hi_sleep(1000); // 间隔1秒
                }
            }
            break;
        default:
            printf("Unknown buzzer action: %d\n", action);
    }
}

// 清理资源
void deinit_buzzer() {
    // 停止PWM
    hi_pwm_stop(BUZZER_PWM);
    
    // 释放PWM资源
    hi_pwm_deinit(BUZZER_PWM);
    
    printf("Buzzer deinitialized\n");
}  