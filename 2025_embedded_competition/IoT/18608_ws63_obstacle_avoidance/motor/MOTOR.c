#include "pinctrl.h"
#include "watchdog.h"
#include "tcxo.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"

#include "i2c.h"
#include "motor_control.h"

#define WDT_TASK_PRIO             24
#define WDT_TASK_STACK_SIZE       0x1000
#define   CONFIG_I2C_SCL_MASTER_PIN   15
#define   CONFIG_I2C_SDA_MASTER_PIN   16
#define   CONFIG_I2C_MASTER_PIN_MODE  2



static void *motor_task(const char *arg)
{
    UNUSED(arg);
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN,CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN,CONFIG_I2C_MASTER_PIN_MODE);
    uint32_t baudrate =100000;
    uint32_t hscode = 0x00;
    errcode_t ret =uapi_i2c_master_init(1,baudrate,hscode);
    if(ret!=0){
        osal_printk("i2c init failed,ret =%0x\r\n",ret);
    }
    while(1){
        pwm_write(0x16);
        left_wheel_set(500,500,true);
        right_wheel_set(500,500,true);
        osal_msleep(1000);
        }
    return NULL;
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
