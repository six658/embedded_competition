#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_errno.h"
#include "wifiiot_adc.h"


/***** 获取电压值函数 *****/
float GetVoltage1(void)
{
    unsigned int ret1;
    unsigned short data1;

    ret1 = AdcRead(WIFI_IOT_ADC_CHANNEL_5, &data1, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret1 != WIFI_IOT_SUCCESS)
    {
        printf("ADC1 Read Fail\n");
    }

    printf("vlt1:%.3fV\n", ((float)data1 * 1.8 * 4 / 4096.0));

    return (float)data1 * 1.8 * 4 / 4096.0;
}

float GetVoltage2(void)
{
    unsigned int ret2;
    unsigned short data2;

    ret2 = AdcRead(WIFI_IOT_ADC_CHANNEL_4, &data2, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);

    if (ret2 != WIFI_IOT_SUCCESS)
    {
        printf("ADC2 Read Fail\n");
    }

    printf("vlt2:%.3fV\n", ((float)data2 * 1.8 * 4 / 4096.0));
    return (float)data2 * 1.8 * 4 / 4096.0;
}