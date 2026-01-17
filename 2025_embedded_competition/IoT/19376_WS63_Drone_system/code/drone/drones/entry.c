#include "pinctrl.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "user_drone.h"

#define PWM_TASK_STACK_SIZE        0x1000
#define PWM_TASK_PRIO              (osPriority_t)(20)

static void pwm_entry(void)
{
    osThreadAttr_t attr = {
        .name = "PWMTask",
        .attr_bits = 0U,
        .cb_mem = NULL,
        .cb_size = 0U,
        .stack_mem = NULL,
        .stack_size = PWM_TASK_STACK_SIZE,
        .priority = PWM_TASK_PRIO
    };

    if (osThreadNew((osThreadFunc_t)pwm_task, NULL, &attr) == NULL) {
        // 任务创建失败处理
    }
}

#define CONTROL_TASK_STACK_SIZE        0x1000
#define CONTROL_TASK_PRIO              (osPriority_t)(19)

static void control_entry(void)
{
    osThreadAttr_t attr = {
        .name = "CONTROLTask",
        .attr_bits = 0U,
        .cb_mem = NULL,
        .cb_size = 0U,
        .stack_mem = NULL,
        .stack_size = CONTROL_TASK_STACK_SIZE,
        .priority = CONTROL_TASK_PRIO
    };

    if (osThreadNew((osThreadFunc_t)control_task, NULL, &attr) == NULL) {
        // 任务创建失败处理
    }
}

#define MPU6050_TASK_STACK_SIZE      0x1000
#define MPU6050_TASK_PRIO           (osPriority_t)(18)

static void mpu6050_entry(void) {
    osThreadAttr_t attr = {
        .name = "MPU6050Task",
        .stack_size = MPU6050_TASK_STACK_SIZE,
        .priority = MPU6050_TASK_PRIO
    };
    osThreadNew((osThreadFunc_t)mpu6050_task, NULL, &attr);
}

#define DATA_TASK_STACK_SIZE      0x1000
#define DATA_TASK_PRIO           (osPriority_t)(12)

static void data_entry(void) {
    osThreadAttr_t attr = {
        .name = "dataTask",
        .stack_size = DATA_TASK_STACK_SIZE,
        .priority = DATA_TASK_PRIO
    };
    osThreadNew((osThreadFunc_t)data_task, NULL, &attr);
}

#define SPL06TASK_STACK_SIZE      0x1000
#define SPL06TASK_PRIO           (osPriority_t)(16)

static void spl06_task(void) {
    osThreadAttr_t attr = {
        .name = "SPLTask",
        .stack_size = SPL06TASK_STACK_SIZE,
        .priority = SPL06TASK_PRIO
    };
    osThreadNew((osThreadFunc_t)spl06_demo_task, NULL, &attr);
}

#define FLOW_TASK_STACK_SIZE      0x1000
#define FLOW_TASK_PRIO           (osPriority_t)(17)

static void optical_flow_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)optical_flow_task, 0, "optical_flow_task", FLOW_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, FLOW_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}


void ENTRY(void)
{
    mpu6050_entry();
    //optical_flow_entry();

    data_entry();

    //spl06_task();
    sle_uart_entry();
    control_entry();
}

app_run(ENTRY);

