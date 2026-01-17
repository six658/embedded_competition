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
#include "../client/dtof/range.h"
#include "../client/sle_client/sle_client.h"

#define TASK_PRIO 19
#define TASK_STACK_SIZE 1024

static void task_client_entry(void)
{
    uint32_t ret;
    osal_task *dtof_task;
    osal_task *sle_client_task;

    osal_kthread_lock();
    uapi_watchdog_disable();
    dtof_task = osal_kthread_create((osal_kthread_handler)dtof, NULL, "dtof", TASK_STACK_SIZE);
    ret = osal_kthread_set_priority(dtof_task, TASK_PRIO);
    if (ret != OSAL_SUCCESS)
    {
        printf("create task1 failed .\n");
    }

    sle_client_task = osal_kthread_create((osal_kthread_handler)example_sle_led_client_task, 0, "example_sle_led_client_task", 0x2000);
    if (sle_client_task != NULL)
    {
        osal_kthread_set_priority(sle_client_task, 20);
        osal_kfree(sle_client_task);
    }
    osal_kthread_unlock();
}

app_run(task_client_entry);