/*
 * Copyright (c) 2020 Huawei Device Co., Ltd.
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

#include <stdio.h>

#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_adc.h"
#include "iot_errno.h"
#include "hi_types_base.h"

#define     TASK_STAK_SIZE      (1024)
#define     TASK_PRIORITY     (25)
#define     ADC_TEST_LENGTH  128
#define     VLT_MIN 100

typedef enum {
    KEY_EVENT_NONE,

    KEY_EVENT_S1,

    KEY_EVENT_S2,

    KEY_EVENT_S3,
}KEY_EVENT_num;

hi_u16 g_adc_buf[ADC_TEST_LENGTH] = { 0 };

hi_void test_para(hi_void)
{
    hi_u32 ret;
    hi_u16 data = 0;
    printf("********ADC Test Para Set Start********\n");
    ret = hi_adc_read(IOT_ADC_CHANNEL_BUTT, &data, IOT_ADC_EQU_MODEL_1, IOT_ADC_CUR_BAIS_DEFAULT, 0);
    if (ret == HI_ERR_ADC_PARAMETER_WRONG) {
        printf("ADC TEST WRONG Channel SUCCESS!\n");
    }
    ret = hi_adc_read(IOT_ADC_CHANNEL_7, HI_NULL, IOT_ADC_EQU_MODEL_1, IOT_ADC_CUR_BAIS_DEFAULT, 0);
    if (ret == HI_ERR_ADC_PARAMETER_WRONG) {
        printf("ADC TEST WRONG Data point SUCCESS!\n");
    }
    ret = hi_adc_read(IOT_ADC_CHANNEL_7, &data, IOT_ADC_EQU_MODEL_BUTT, IOT_ADC_CUR_BAIS_DEFAULT, 0);
    if (ret == HI_ERR_ADC_PARAMETER_WRONG) {
        printf("ADC TEST WRONG Average Algorithm SUCCESS!\n");
    }
    ret = hi_adc_read(IOT_ADC_CHANNEL_7, &data, IOT_ADC_EQU_MODEL_1, IOT_ADC_CUR_BAIS_BUTT, 0);
    if (ret == HI_ERR_ADC_PARAMETER_WRONG) {
        printf("ADC TEST WRONG Analog Power Control SUCCESS!\n");
    }
    ret = hi_adc_read(IOT_ADC_CHANNEL_7, &data, IOT_ADC_EQU_MODEL_1, IOT_ADC_CUR_BAIS_DEFAULT, 0xFFF);
    if (ret == HI_ERR_ADC_PARAMETER_WRONG) {
        printf("ADC TEST WRONG Reset Count SUCCESS!\n");
    }
}

/* asic adc test  */
hi_void convert_to_voltage(hi_u32 data_len) //输出ADC电压，最大值和最小值
{
    hi_u32 i;
    float vlt_max = 0;
    float vlt_min = VLT_MIN;
    hi_u16 vlt;
    for (i = 0; i < data_len; i++) {
        vlt = g_adc_buf[i];
        float voltage = (float)vlt * 1.8 * 4 / 4096.0;  /* vlt * 1.8 * 4 / 4096.0: Convert code into voltage */
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }
    printf("vlt_min:%.3f, vlt_max:%.3f \n", vlt_min, vlt_max);
}

hi_void app_demo_adc_test(hi_void)  //读ADC的值
{
    hi_u32 ret, i;
    hi_u16 data;  /* 10 */
    printf("ADC Test Start\n");

    memset_s(g_adc_buf, sizeof(g_adc_buf), 0x0, sizeof(g_adc_buf));

    // for (hi_u8 ch = 0; ch < IOT_ADC_CHANNEL_BUTT; ch++) {
        for (i = 0; i < ADC_TEST_LENGTH; i++) {
            ret = hi_adc_read((IotAdcChannelIndex)IOT_ADC_CHANNEL_2, &data, IOT_ADC_EQU_MODEL_1, IOT_ADC_CUR_BAIS_DEFAULT, 0);
            if (ret != HI_ERR_SUCCESS) {
                printf("ADC Read Fail\n");
                return;
            }
            g_adc_buf[i] = data;
        }
        // convert_to_voltage(ADC_TEST_LENGTH);
    // }
    printf("ADC Test Channels End\n");

    // memset_s(g_adc_buf, sizeof(g_adc_buf), 0x0, sizeof(g_adc_buf));
    // for (hi_u8 em = 0; em < IOT_ADC_EQU_MODEL_BUTT; em++) {
    //     for (i = 0; i < ADC_TEST_LENGTH; i++) {
    //         ret = hi_adc_read(IOT_ADC_CHANNEL_7, &data, (IotAdcEquModelSel)em, IOT_ADC_CUR_BAIS_DEFAULT, 0);
    //         if (ret != HI_ERR_SUCCESS) {
    //             printf("ADC Read Fail\n");
    //             return;
    //         }
    //         g_adc_buf[i] = data;
    //     }
    //     convert_to_voltage(ADC_TEST_LENGTH);
    // }
    // printf("ADC Test Average Mode End\n");

    // memset_s(g_adc_buf, sizeof(g_adc_buf), 0x0, sizeof(g_adc_buf));
    // for (hi_u16 rc = 0; rc <= 0xFF0; rc += 0xF) {
    //     for (i = 0; i < ADC_TEST_LENGTH; i++) {
    //         ret = hi_adc_read(IOT_ADC_CHANNEL_7, &data, IOT_ADC_EQU_MODEL_8, IOT_ADC_CUR_BAIS_DEFAULT, rc);
    //         if (ret != HI_ERR_SUCCESS) {
    //             printf("ADC Read Fail\n");
    //             return;
    //         }
    //         g_adc_buf[i] = data;
    //     }
    //     convert_to_voltage(ADC_TEST_LENGTH);
    // }
    // printf("ADC Test Reset Count End\n");

    // test_para();

    // printf("ADC Test End!\n");
}


hi_u32 get_key_event(hi_void){  //根据电压值判断哪个按键

    hi_u32 key_status;
    hi_u32 i;
    float vlt_max = 0;
    float vlt_min = VLT_MIN;
    float vlt_val = 0;
    hi_u16 vlt;
    hi_u32 data_len = ADC_TEST_LENGTH;
    hi_u32 key_flg = 0;
    for (i = 0; i < data_len; i++) {
        vlt = g_adc_buf[i];
        float voltage = (float)vlt * 1.8 * 4 / 4096.0;  /* vlt * 1.8 * 4 / 4096.0: Convert code into voltage */
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }

    vlt_val = (vlt_min + vlt_max)/2.0;
    if(vlt_val > 0.3)
    {
        key_flg = 0;
        key_status = KEY_EVENT_NONE;
    }

    if((vlt_val > 0.4) && (vlt_val < 0.6))
    {
        if(key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S1;
        }
    }
    if((vlt_val > 0.8) && (vlt_val < 1.1))
    {
        if(key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S2;
        }
    }
    if((vlt_val > 0.01) && (vlt_val < 0.3))
    {
        if(key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S3;
        }
    }

    return key_status;
}


static void *Task(const char *arg)
{
    hi_u32 ret;
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    ret = IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_IN);

    (void)arg;

    if (ret != HI_ERR_SUCCESS) {
        printf("===== ERROR ======gpio -> hi_gpio_set_dir1 ret:%d\r\n", ret);
        return;
    }
    app_demo_adc_test();
    while (1) {
        // app_demo_adc_test();
        switch (get_key_event())
        {
            case KEY_EVENT_NONE:
            {

            }
            break;

            case KEY_EVENT_S1:
            {
                printf("KEY_EVENT_S1 \r\n");
            }
            break;


            case KEY_EVENT_S2:
            {
                printf("KEY_EVENT_S2 \r\n");

            }
            break;

            case KEY_EVENT_S3:
            {
                printf("KEY_EVENT_S3 \r\n");

            }
            break;
            
            default:
                break;
        }
        
        usleep(30000);
    }

    return NULL;
}

static void TESTExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STAK_SIZE;
    attr.priority = TASK_PRIORITY;

    if (osThreadNew((osThreadFunc_t)Task, NULL, &attr) == NULL) {
        printf("[TestExample] Falied to create Task!\n");
    }
}
SYS_RUN(TESTExampleEntry);
