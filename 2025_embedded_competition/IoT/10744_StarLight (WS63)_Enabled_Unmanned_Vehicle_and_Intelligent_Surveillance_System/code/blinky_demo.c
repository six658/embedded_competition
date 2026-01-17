#include <stdio.h>
#include "pinctrl.h"
#include "common_def.h"
#include "motor_control.h"
#include "i2c.h"
#include "ssd1306.h"
#include "io_expander.h"   
#include "systick.h"
#include "pwm.h"

// ====== 配置常量 ======
#define CONFIG_I2C_SCL_MASTER_PIN   15
#define CONFIG_I2C_SDA_MASTER_PIN   16
#define CONFIG_I2C_MASTER_PIN_MODE  2  
#define DEFAULT_PWM_LIMIT           500

// 方向定义
#define DIR_FORWARD  true
#define DIR_BACKWARD false

extern volatile int LED; // 来自 io_expander.c 的按键状态

// ====== OLED 更新函数 ======
void update_oled_display(void) {
    ssd1306_ClearOLED();
    ssd1306_SetCursor(0, 0);
    ssd1306_printf("PWM: %d%%", 50);  // 固定显示 50%

    ssd1306_SetCursor(0, 16);
    switch(LED) {
        case 0: ssd1306_printf("Stop"); break;
        case 1: ssd1306_printf("Left"); break;
        case 2: ssd1306_printf("Right"); break;
        default: ssd1306_printf("Unknown");
    }

    ssd1306_UpdateScreen();
    printf("update succ!");
}

// ====== 主任务线程 ======
// ====== 主任务线程 ======
static void *tricolored_task(const char *arg){
    (void)arg;

    // 设置 I2C 引脚模式
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);

    // 初始化 I2C
    errcode_t ret = uapi_i2c_master_init(1, 8000, 0x00);
    if(ret != 0){
        printf("I2C Init Failed: 0x%X\n", ret);
        return NULL;
    }

    //初始化 OLED
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();

    // 初始化 IO 扩展器
    io_expander_init();

    // 记录上次按键状态
    int last_but = -1;

    pwm_init();
    printf("[INFO] Starting straight driving...\n");
    
    // 设置左右轮以相同速度正转
    left_wheel_set(500, 500, DIR_FORWARD);
    right_wheel_set(500, 500, DIR_BACKWARD);

    //启动主循环
    while (1) {
    int current_but = LED;

    if (current_but == last_but) {
        osal_msleep(200);  // 非忙等
        continue;
    }

    // 更新 OLED 显示（可取消注释）
     update_oled_display();

    // 根据当前按键状态设置电机
    switch(current_but) {
        case 0: // Stop
            pwm_init();
            left_wheel_set(0, DEFAULT_PWM_LIMIT, DIR_FORWARD);
             pwm_init();
            right_wheel_set(0, DEFAULT_PWM_LIMIT, DIR_FORWARD);
            break;
        case 1: // Left
            pwm_init();
            left_wheel_set(500, DEFAULT_PWM_LIMIT, DIR_FORWARD);
            pwm_init();
            right_wheel_set(500, DEFAULT_PWM_LIMIT, DIR_FORWARD);
            break;
        case 2: // Right
            pwm_init();
            left_wheel_set(500, DEFAULT_PWM_LIMIT, DIR_BACKWARD);
             pwm_init();
            right_wheel_set(500, DEFAULT_PWM_LIMIT, DIR_BACKWARD);
            break;
        case 3: // Full stop
            pwm_init();
            left_wheel_set(0, DEFAULT_PWM_LIMIT, 0);
             pwm_init();
            right_wheel_set(0, DEFAULT_PWM_LIMIT, 0);
            break;
        default:
            pwm_init();
            left_wheel_set(0, DEFAULT_PWM_LIMIT, DIR_FORWARD);
             pwm_init();
            right_wheel_set(0, DEFAULT_PWM_LIMIT, DIR_BACKWARD);
            break;
    }

    last_but = current_but;
}
    

    return NULL;
}

static void blinky_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)tricolored_task, 0, "tricolored_task", 0x20000);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 24);
    }
    osal_kthread_unlock();
}

/* Run the blinky_entry. */
app_run(blinky_entry);