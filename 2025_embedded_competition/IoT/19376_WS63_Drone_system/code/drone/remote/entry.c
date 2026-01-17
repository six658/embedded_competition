#include "pinctrl.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "user_remote.h"

#define JOY_TASK_STACK_SIZE               0x1000
#define JOY_TASK_PRIO                     (osPriority_t)(17)

static void joystick_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "joystickTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = JOY_TASK_STACK_SIZE;
    attr.priority = JOY_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)joystick_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}



void ENTRY(void)
{
    sle_uart_entry();
    joystick_entry();
    network_wifi_mqtt_example();
}

app_run(ENTRY);

