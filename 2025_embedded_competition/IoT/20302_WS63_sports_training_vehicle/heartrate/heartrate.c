#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "i2c.h"
#include "app_init.h"
#include "gpio.h"
#include "max30102.h"

#define HR_TASK_PRIO 24
#define HR_TASK_STACK_SIZE 0x1000
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2


static void *max30102_task(const char *arg)
{
    UNUSED(arg);
    
    // 初始化I2C引脚
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
    
    // 初始化I2C控制器
    uint32_t baudrate = 100000; 
    uint32_t hscode = 0x00;
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        osal_printk("I2C init failed, ret = 0x%02X\r\n", ret);
        return NULL;
    }

    // 初始化传感器
    MAX30102_Init();
    
    osal_printk("Heart Rate Monitor Started\r\n");
    
    MAX_Task();

    return NULL;
}

static void max30102_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)max30102_task,  NULL, "HRMonitorTask", HR_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, HR_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the heart rate monitor */
app_run(max30102_entry);