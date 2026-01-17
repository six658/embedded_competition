#include <stdio.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "hi_uart.h"
#include "hi_adc.h"
#include "hi_io.h"
#include "hi_time.h"
#include "los_task.h"
#include "ph_sensor_demo.h"

#define PH_ADC_CHANNEL   HI_ADC_CHANNEL_6
#define PH_TASK_STACK    1024
#define PH_TASK_PRIO     25

static void PhTask(void)
{
    while (1) {
        hi_u16 adc_value = 0;
        hi_u32 ret;

        ret = hi_adc_read(PH_ADC_CHANNEL, &adc_value, HI_ADC_EQU_MODEL_8, HI_ADC_CUR_BAIS_DEFAULT, 255);
        if (ret != HI_ERR_SUCCESS) {
            printf("ADC read error: 0x%x\r\n", ret);
        } else {
            float adc_voltage = (float)adc_value * 1.8f / 4096.0f;
            float voltage = adc_voltage / 0.4545f;  // 反分压
            float ph = -5.958f * voltage + 21.878f;

            if (ph > 14.0f) ph = 14.0f;
            if (ph < 0.0f) ph = 0.0f;

            printf("Voltage: %.3f V, PH: %.2f\r\n", voltage, ph);
        }

        LOS_Msleep(1000);
    }
}

void PhSensorInit(void)
{
    osThreadAttr_t attr = {
       .name = "PhTask",
       .stack_size = PH_TASK_STACK,
       .priority = PH_TASK_PRIO,
    };
    osThreadNew((osThreadFunc_t)PhTask, NULL, &attr);
}

float ReadPhValue(void)
{
    // 由于PhTask中已经打印了PH值，这里简单返回一个值，实际需要根据情况修改
    return 7.0f;
}