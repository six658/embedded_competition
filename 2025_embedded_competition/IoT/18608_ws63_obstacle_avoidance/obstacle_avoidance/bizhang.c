#include "pinctrl.h"
#include "watchdog.h"
#include "tcxo.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"

#include "common_def.h"
#include "systick.h"
#include "osal_debug.h"

#include "i2c.h"
#include "motor_control.h"

#include "ssd1306.h"
#include "ssd1306_fonts.h"

#include "hal_gpio.h"

#define BSP_LED_0 0
#define BSP_LED_1 1

#define BSP_SG92R 2

#define WDT_TASK_PRIO             24
#define WDT_TASK_STACK_SIZE       0x1000
#define   CONFIG_I2C_SCL_MASTER_PIN   15
#define   CONFIG_I2C_SDA_MASTER_PIN   16
#define   CONFIG_I2C_MASTER_PIN_MODE  2

#define OBSTACLE_DISTANCE_CM      30  // 障碍物阈值30厘米


extern float GetDistance(void);

extern void RegressMiddle(void);
extern void EngineTurnLeft(void);
extern void EngineTurnRight(void);


static void avoid_obstacle(void) {
    // 停止电机
    pwm_write(0x16);
    left_wheel_set(0, 500, true);
    right_wheel_set(0, 500, true);
    osal_msleep(500);
    
    // 使用舵机扫描三个方向
    float distances[3]; // 0:左 1:中 2:右
    
    RegressMiddle();
    osal_msleep(150);
    // 测量左侧距离
    EngineTurnLeft();
    osal_msleep(150);
    distances[0] = GetDistance();
    osal_msleep(150);
    // 测量中间距离
    RegressMiddle();
    osal_msleep(150);
    distances[1] = GetDistance();
    osal_msleep(150);
    // 测量右侧距离
    EngineTurnRight();
    osal_msleep(150);
    distances[2] = GetDistance();
    osal_msleep(150);
    // 回归中间位置
    RegressMiddle();
    osal_msleep(200);
    // 选择最远距离的方向
    uint8_t best_dir = 1; // 默认为中间
    if(distances[0] > distances[1] && distances[0] > distances[2]) {
        best_dir = 0; // 左侧最远
    } else if(distances[2] > distances[1] && distances[2] > distances[0]) {
        best_dir = 2; // 右侧最远
    }
    
    // 根据最佳方向转向（增大转向幅度）
    switch(best_dir) {
        case 0: // 左转
            pwm_write(0x16);
            left_wheel_set(400, 500, false);
            right_wheel_set(400, 500, true);
            osal_msleep(1100);  // 延长转向时间
            break;
            
        case 2: // 右转
            pwm_write(0x16);
            left_wheel_set(400, 500, true);
            right_wheel_set(400, 500, false);
            osal_msleep(1100);  // 延长转向时间
            break;
            
        default: // 前进或随机转向
            if(distances[1] < OBSTACLE_DISTANCE_CM + 10) {
                // 前方仍有障碍，随机转向
                if(rand() % 2) {
                    pwm_write(0x16);
                    left_wheel_set(400, 500, false);
                    right_wheel_set(400, 500, true);
                } else {
                    pwm_write(0x16);
                    left_wheel_set(400, 500, true);
                    right_wheel_set(400, 500, false);
                }
                osal_msleep(1200);
            }
            break;
    }
}

static void *motor_task(const char *arg) {
    UNUSED(arg);
    printf("Hcsr04SampleTask init\r\n");

    uapi_pin_set_mode(BSP_LED_0, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_LED_0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_LED_0, GPIO_LEVEL_LOW);
    uapi_pin_set_mode(BSP_LED_1, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_LED_1, GPIO_DIRECTION_INPUT);

    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uint32_t baudrate = 100000;
    uint32_t hscode = 0x00;
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        osal_printk("i2c init failed,ret =%0x\r\n", ret);
    }
    ssd1306_Init(); // 初始化OLED
    ssd1306_Fill(Black);
    while(1) {
        GetDistance();
        // 检测前方障碍
        float distance = GetDistance();
        if(distance < OBSTACLE_DISTANCE_CM) {
            avoid_obstacle(); // 触发避障
        } else {
            // 正常前进
            pwm_write(0x16);
            left_wheel_set(500, 500, true);
            right_wheel_set(500, 500, true);
        }
        osal_msleep(100);
    }
    return 0;
}

static void motor_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)motor_task, 0, "WatchdogTask", WDT_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, WDT_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the motor_entry. */
app_run(motor_entry);
