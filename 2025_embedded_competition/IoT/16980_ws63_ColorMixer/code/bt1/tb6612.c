#include "pinctrl.h"     // 提供 uapi_pin_set_mode
#include "gpio.h"        // 提供 uapi_gpio_* 系列函数
#include "soc_osal.h"    // 提供 osal_* 操作系统抽象层函数
#include "app_init.h"    // 提供 app_run
#include "math.h"
/*
 * ==============================================================================
 * ===                      用户配置区 (USER CONFIGURATION)                   ===
 * ==============================================================================
 */

#define PWM_A_PIN               2
#define PWM_B_PIN               1
#define PWM_C_PIN               3
// --- 2. 引脚功能及电平常量 ---
#define MOTOR_PIN_MODE_FOR_GPIO  PIN_MODE_0
#define MOTOR_GPIO_DIR_OUT       GPIO_DIRECTION_OUTPUT
#define MOTOR_GPIO_LEVEL_HIGH    GPIO_LEVEL_HIGH
#define MOTOR_GPIO_LEVEL_LOW     GPIO_LEVEL_LOW

// --- 3. 任务配置 ---
#define MOTOR_TASK_PRIO          37
#define MOTOR_TASK_STACK_SIZE    0x1000

/* ======================= 配置区结束 (END OF CONFIGURATION) ======================= */

static void motor_run_A(void)
{
    uapi_gpio_set_val(PWM_A_PIN, MOTOR_GPIO_LEVEL_HIGH);
}

static void motor_run_B(void)
{
    uapi_gpio_set_val(PWM_B_PIN, MOTOR_GPIO_LEVEL_HIGH);
}

static void motor_run_C(void)
{
    uapi_gpio_set_val(PWM_C_PIN, MOTOR_GPIO_LEVEL_HIGH);
}

static void motor_stop_A(void)
{
    uapi_gpio_set_val(PWM_A_PIN, MOTOR_GPIO_LEVEL_LOW);
}

static void motor_stop_B(void)
{
    uapi_gpio_set_val(PWM_B_PIN, MOTOR_GPIO_LEVEL_LOW);
}

static void motor_stop_C(void)
{
    uapi_gpio_set_val(PWM_C_PIN, MOTOR_GPIO_LEVEL_LOW);
}

// 修正：将初始化逻辑移出
static void MotorWork_A(int volumn)
{
    motor_run_A();
    osal_printk("Motor A ON\n");
    osal_msleep(30 * volumn); // 0.64ml/s, 313ms for 0.2ml
    motor_stop_A();
    osal_printk("Motor A OFF\n");
}

// 修正：将初始化逻辑移出
static void MotorWork_B(int volumn)
{
    motor_run_B();
    osal_printk("Motor B ON\n");
    osal_msleep(30 * volumn); // 0.64ml/s, 313ms for 0.2ml
    motor_stop_B();
    osal_printk("Motor B OFF\n");
}

static void MotorWork_C(int volumn)
{
    motor_run_C();
    osal_printk("Motor C ON\n");
    osal_msleep(30 * volumn); // 0.64ml/s, 313ms for 0.2ml
    motor_stop_C();
    osal_printk("Motor C OFF\n");
}
int transformer(int value)
{
    int k=100-value*100/255;
    return k;
}
// 修正：增加volumn参数
int Choose(int choice, int volumn)
{
    if (choice == 1) {
        MotorWork_A(volumn);
    } else if (choice == 2) {
        MotorWork_B(volumn);
    } else if (choice == 3){
        MotorWork_C(volumn);
    }
    return 0;
}

// 新增：统一的硬件初始化函数
void MotorDriverInit(void)
{
    uapi_gpio_init();
    
    // 初始化所有电机相关的引脚
    uapi_pin_set_mode(PWM_A_PIN, MOTOR_PIN_MODE_FOR_GPIO);
    uapi_pin_set_mode(PWM_B_PIN, MOTOR_PIN_MODE_FOR_GPIO);
    uapi_pin_set_mode(PWM_C_PIN, MOTOR_PIN_MODE_FOR_GPIO);
    // 设置所有电机相关引脚为输出方向
    uapi_gpio_set_dir(PWM_A_PIN, MOTOR_GPIO_DIR_OUT);
    uapi_gpio_set_dir(PWM_B_PIN, MOTOR_GPIO_DIR_OUT);
    uapi_gpio_set_dir(PWM_C_PIN, MOTOR_GPIO_DIR_OUT);
    // 确保初始状态为停止
    motor_stop_A();
    motor_stop_B();
    motor_stop_C();
    osal_printk("All Motor Drivers Initialized.\n");
} 