#include "pid_control.h"
#include "mpu6050.h"
#include "osal_debug.h"
#include "systick.h"
#include "cmsis_os2.h"
#include <math.h>
#include "gpio.h"
#include "pinctrl.h"
#include "common_def.h"
#include "i2c.h"
#include <bits/alltypes.h>
#include "app_init.h"
#include "soc_osal.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "tcxo.h"
#include "servo_control.h"

#define PID_STACK_SIZE 0x2000
#define PID_TASK_PRIO  28

PIDControl pid ={
    .Kp = 10.0f,
    .Ki = 0.0f,
    .Kd = 0.0f,
    .target = 90.0f
};

void Pid_SetAngle(float angle)
{
    pid.target = angle ;
}

static void pid_task(void *arg)
{
    (void)arg;

    osal_printk("PID Task Started.\r\n");
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
    osal_printk("app_i2c_init_pin SUCC!\r\n");

    uint32_t baudrate = 100000;
    uint32_t hscode = 0x00;

    errcode_t rett = uapi_i2c_master_init(1, baudrate, hscode);
    if (rett != 0) {
        osal_printk("i2c init failed, ret = %0d\r\n", rett);
        
    }
    Servo3_Init();//侧面控制旋转的360舵机
    MPU6050_Init();
    while (1)
    {
        pid.pre_pre_error = pid.pre_error ;
        pid.pre_error = pid.error;
        pid.current =  MPU6050_ReadAngleRoll();
        pid.error = pid.target - pid.current;  // 实际绕 X 轴角度

        pid.integral += pid.error;
        float derivative = pid.error - pid.pre_error;
        unsigned int output = 1500;
        if((int)pid.error>0){
            output = 500 ;
        }
        if((int)pid.error<0){
            output = 2500 ;
        }
        // unsigned int output = (unsigned int)(pid.Kp * pid.error + pid.Ki * pid.integral + pid.Kd * derivative);

        for (int i = 0; i < COUNT; i++) {
            SetDuty(Servo3,output);
        }

        osal_printk("PID: target=%d.%02d, current=%d.%02d, output=%d \r\n",
                    (int)pid.target, (int)((pid.target- (int)pid.target) * 100),  (int)pid.current, (int)((pid.current- (int)pid.current) * 100), output);

       osal_msleep(500);  // 500ms 更新一次
    }
}

void pid_task_entry(void)
{
    osal_kthread_lock();
    osal_task *pid_task_handle = osal_kthread_create((osal_kthread_handler)pid_task, 0,
                                                     "PidControlTask", PID_STACK_SIZE);
    if (pid_task_handle != NULL) {
        osal_kthread_set_priority(pid_task_handle, PID_TASK_PRIO);
    }
    // osThreadAttr_t attr = {
    //     .name       = "PIDTask",
    //     .attr_bits  = 0U,
    //     .cb_mem     = NULL,
    //     .cb_size    = 0U,
    //     .stack_mem  = NULL,
    //     .stack_size = PID_STACK_SIZE,
    //     .priority   = PID_TASK_PRIO
    // };

    // if (osThreadNew((osThreadFunc_t)pid_task, NULL, &attr) == NULL) {
    //     osal_printk("Create pid task failed!\n");
    // }
    osal_kthread_unlock();
}

// app_run(pid_task_entry);



// static void ble_uart_entry(void)
// {
//     // char *arg = NULL;
//     int msg_ret = osal_msg_queue_create("task_msg", msg_rev_size, &mouse_msg_queue, 0, msg_rev_size);
//     if (msg_ret != OSAL_SUCCESS) {
//         osal_printk("msg queue create fail.");
//         return;
//     }
//     osal_task *task_handle = NULL;
//     osal_kthread_lock();
// #if defined(CONFIG_SAMPLE_SUPPORT_BLE_UART_SERVER)
//     // ble_uart_server_task(arg);
//     task_handle = osal_kthread_create((osal_kthread_handler)ble_uart_server_task, 0, "BLEUartServerTask",
//                                       BLE_UART_TASK_STACK_SIZE);
// #elif defined(CONFIG_SAMPLE_SUPPORT_BLE_UART_CLIENT)
//     // ble_uart_client_task(arg);
//     task_handle = osal_kthread_create((osal_kthread_handler)ble_uart_client_task, 0, "BLEUartClientTask",
//                                       BLE_UART_TASK_STACK_SIZE);
// #endif /* CONFIG_SAMPLE_SUPPORT_BLE_UART_CLIENT */
//     if (task_handle != NULL) {
//         osal_kthread_set_priority(task_handle, BLE_UART_TASK_PRIO);
//     }
//     osal_kthread_unlock();
// }

// /* Run the ble_uart_entry. */
// app_run(ble_uart_entry);    