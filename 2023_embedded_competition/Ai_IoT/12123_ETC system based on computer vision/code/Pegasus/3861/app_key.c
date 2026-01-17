/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <hi_stdlib.h>
#include <hi_watchdog.h>
#include <hi_early_debug.h>
#include <hi_time.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include <hi_adc.h>
#include <hi_task.h>
#include <hi_pwm.h>
#include "app_key.h"
#include "iot_adc.h"
#include "iot_gpio.h"



#define IOT_GPIO_IDX_5 5 // for hispark_pegasus
#define key1 1
#define key2 2
#define key3 3
#define noanwser 0



#define     ADC_TEST_LENGTH             (20)
#define     VLT_MIN                     (100)

#define VOLTAGE_1_8_V  ((float)1.8)
#define VOLTAGE_4_TIMES (4)

#define VOLTAGE_0_6_V   ((float)0.6)
#define VOLTAGE_1_V   ((float)1.0)
#define VOLTAGE_1_5_V   ((float)1.5)
#define VOLTAGE_3_V   ((float)3.0)

#define ADC_CHANNAL_RANGE ((float)4096.0)

unsigned short g_gpio5AdcBuf[ADC_TEST_LENGTH] = { 0 };

void key_init()
{
    unsigned int ret;
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    ret=IoTGpioSetDir(IOT_GPIO_IDX_5, IOT_GPIO_DIR_IN);
    if (ret != HI_ERR_SUCCESS) {
    printf("===== ERROR ======gpio -> hi_gpio_set_dir1 ret:%d\r\n", ret);
    return;
    }
}


int key_value(void)
{
    unsigned short data = 0;
    unsigned short vlt;
    float voltage;
    float vltMax = 0,vlt_val=0;
    float vltMin = VLT_MIN;
    memset_s(g_gpio5AdcBuf, sizeof(g_gpio5AdcBuf), 0x0, sizeof(g_gpio5AdcBuf));
    for (int i = 0; i < ADC_TEST_LENGTH; i++) {
        // ADC_Channal_2  自动识别模式  CNcomment:4次平均算法模式 CNend */
        unsigned int ret = AdcRead(IOT_ADC_CHANNEL_2, &data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xF0);
        if (ret != HI_ERR_SUCCESS) {
            printf("ADC Read Fail\n");
            return  HI_NULL;
        }
        g_gpio5AdcBuf[i] = data;
    }
     for (int i = 0; i < ADC_TEST_LENGTH; i++) {
        vlt = g_gpio5AdcBuf[i];
        /* vlt * 1.8* 4 / 4096.0为将码字转换为电压 */
        voltage = (float)vlt * VOLTAGE_1_8_V * VOLTAGE_4_TIMES / ADC_CHANNAL_RANGE;
        vltMax = (voltage > vltMax) ? voltage : vltMax;
        vltMin = (voltage < vltMin) ? voltage : vltMin;
    }
       vlt_val = (vltMax + vltMin)/2.0;

    if((vlt_val > 0.4) && (vlt_val < 0.6))
    {
        printf("k1被按下");
        return key1;
    }
    if((vlt_val > 0.8) && (vlt_val < 1.1))
    {
        printf("k2被按下");
        return key2;
    }

    if((vlt_val > 0.01) && (vlt_val < 0.3))
    {
        printf("k3被按下");
        return key3;
    }

    if(vlt_val > 3.0)
    {
        return noanwser;
    }
}