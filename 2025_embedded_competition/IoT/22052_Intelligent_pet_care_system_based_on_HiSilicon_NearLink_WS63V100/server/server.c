#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "test_suite_log.h"
#include "app_init.h"
#include "systick.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"

#include "../server/sle_mqtt/mqtt_demo.h"
#include "../server/sle_mqtt/sle/inc/server.h"

#define TASK_PRIO 19
#define TASK_STACK_SIZE 1024
static void task_server_entry(void)
{
    uint32_t ret;
    osal_kthread_lock();
    uapi_watchdog_disable();
    ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS)
    {
        printf("create queue failure!,error:%x\r\n", ret);
    }
    printf("create the queue success! queue_id = %d\r\n", g_msg_queue);
    osal_task *task_handle = NULL;
    osal_task *task_handle2 = NULL;
    osal_task *task_handle3 = NULL;

    task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "MqttDemoTask", 4 * 1024);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, 20);
        osal_kfree(task_handle);
    }

    task_handle2 = osal_kthread_create((osal_kthread_handler)mqtt_recive, 0, "mqtt_recive", 4 * 1024);
    if (task_handle2 != NULL)
    {
        osal_kthread_set_priority(task_handle2, 21);
        osal_kfree(task_handle2);
    }

    task_handle3 = osal_kthread_create((osal_kthread_handler)sle_connect, 0, "sle_connect", 0x2000);
    if (task_handle3 != OSAL_SUCCESS)
    {
        osal_kthread_set_priority(task_handle3, 22);
        osal_kfree(task_handle3);
    }
    osal_kthread_unlock();
}

app_run(task_server_entry);