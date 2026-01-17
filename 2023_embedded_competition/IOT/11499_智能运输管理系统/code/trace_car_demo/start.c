#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "iot_pwm.h"
#include "motor_control.h"
#include "measure.h"
#include "app_demo_iot.h"
#include "iot_main.h"

void Task(void)
{
   L298NInit();
   MeasureInit();
   TaskMsleep(200);

    while(1){ 
    car_tracking();
    }
    osDelay(2);
}

void Entry(void)
{
    osThreadAttr_t attr;
    attr.name = "Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 15; // 堆栈大小为1024*5,stack size 1024*5
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)Task, NULL, &attr) == NULL) {
        printf("[Task] Failed to create Hcsr04SampleTask!\n");
    }
}

APP_FEATURE_INIT(Entry);