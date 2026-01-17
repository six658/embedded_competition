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

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_errno.h"

#include "oled_ssd1306.h"

#include "iot_watchdog.h"
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_time.h"
#include "hi_i2c.h"
#include "iot_gpio_ex.h"
#include "max30102.h"
#include "algorithm.h"
#include "max30102_task.h"

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0 // IIC0

// max30102参数
uint32_t aun_ir_buffer[500];      // IR LED sensor data   红外数据，用于计算血氧
int32_t n_ir_buffer_length = 500; // data length
uint32_t aun_red_buffer[500];     // Red LED sensor data  红光数据，用于计算心率曲线以及计算心率
int32_t n_sp02;                   // SPO2 value   血氧饱和度值
int8_t ch_spo2_valid;             // indicator to show if the SP02 calculation is valid   显示 SP02 计算是否有效的指示器
int32_t n_heart_rate;             // heart rate value 心率值
int8_t ch_hr_valid;               // indicator to show if the heart rate calculation is valid
#define MAX_BRIGHTNESS 255

// 数据处理
uint8_t cnt = 0; // 记录正常值次数
uint32_t hr_sum, hr_avg;
uint32_t ox_sum, ox_avg;

uint8_t IR_channel_data, RED_channel_data;
char buf[33];
uint8_t dis_hr = 0, dis_spo2 = 0;

void max30102_measurement(void)
{
    int i;
    unsigned int max30102_int_val;
    uint8_t temp[6];

    for (i = 0; i < 500; i++)
    {
        do
        {
            IoTGpioGetInputVal(9, &max30102_int_val);
        } while (max30102_int_val == 1);

        max30102_FIFO_ReadBytes(REG_FIFO_DATA, temp);                                                        // 读取传感器数据，赋值到temp中
        aun_red_buffer[i] = (long)((long)((long)temp[0] & 0x03) << 16) | (long)temp[1] << 8 | (long)temp[2]; // 将值合并得到实际数字，数组400-500为新读取数据
        aun_ir_buffer[i] = (long)((long)((long)temp[3] & 0x03) << 16) | (long)temp[4] << 8 | (long)temp[5];  // 将值合并得到实际数字，数组400-500为新读取数据
    }
    maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);
    while (1)
    {
        // 将前100组样本转储到内存中（实际没有），并将后400组样本移到顶部，将100-500缓存数据移位到0-400
        for (i = 100; i < 500; i++)
        {
            aun_red_buffer[i - 100] = aun_red_buffer[i]; // 将100-500缓存数据移位到0-400
            aun_ir_buffer[i - 100] = aun_ir_buffer[i];   // 将100-500缓存数据移位到0-400
        }
        // 在计算心率前取100组样本，取的数据放在400-500缓存数组中
        for (i = 400; i < 500; i++)
        {
            do
            {
                IoTGpioGetInputVal(9, &max30102_int_val);
            } while (max30102_int_val == 1);

            max30102_FIFO_ReadBytes(REG_FIFO_DATA, temp);                                                        // 读取传感器数据，赋值到temp中
            aun_red_buffer[i] = (long)((long)((long)temp[0] & 0x03) << 16) | (long)temp[1] << 8 | (long)temp[2]; // 将值合并得到实际数字，数组400-500为新读取数据
            aun_ir_buffer[i] = (long)((long)((long)temp[3] & 0x03) << 16) | (long)temp[4] << 8 | (long)temp[5];  // 将值合并得到实际数字，数组400-500为新读取数据
        }
        // 传入500个心率和血氧数据计算传感器检测结论，反馈心率和血氧测试结果
        maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);
        if (ch_hr_valid == 1 && n_heart_rate < 120)
        { //**/ ch_hr_valid == 1 && ch_spo2_valid ==1 && n_heart_rate<120 && n_sp02<101
            dis_hr = n_heart_rate;
            dis_spo2 = n_sp02;

            sprintf((char *)buf, "H:%4d S:%4d ", dis_hr, dis_spo2); //**HR:%3d SpO2:%3d
            OLED_Fill(0, 23, 127, 63, 0);
            dis_DrawCurve(aun_red_buffer, 20);
            dis_DrawCurve(aun_ir_buffer, 0);
            OLED_Refresh_Gram();          // 更新显示到OLED
            OledShowString(0, 0, buf, 1); /* 屏幕第0列2行显示1行 */
        }
        else
        {
            dis_hr = 0;
            dis_spo2 = 0;

            sprintf((char *)buf, "H:---- S:---- "); //**HR:%3d SpO2:%3d
            OLED_Fill(0, 23, 127, 63, 0);
            OledShowString(0, 0, buf, 1); /* 屏幕第0列2行显示1行 */
        }
        printf("n_heart_rate=%d    ch_hr_valid=%d    n_sp02=%d    ch_spo2_valid=%d\r\n", n_heart_rate, ch_hr_valid, n_sp02, ch_spo2_valid);
        if (ch_hr_valid == 1 && ch_spo2_valid == 1)
        {
            if (n_heart_rate < 100)
            {
                cnt++;
                hr_sum += n_heart_rate;
                ox_sum += n_sp02;
            }
            if (cnt == 5)
            {
                char str[30];
                hr_avg = hr_sum / 5;
                ox_avg = ox_sum / 5;
                printf("send heart_rate = %d  spo2 = %d\r\n", hr_avg, ox_avg);
                sprintf(str, "HeartRate:%d,spo2:%d", hr_avg, ox_avg);
                if (lwip_write(assistant_client, str, strlen(str)) < 0)
                {
                    printf("... socket send failed\r\n");
                }
                hr_sum = ox_sum = cnt = 0;
                OledFillScreen(0);
                char text[33];
                sprintf((char *)text, "Welcome to");
                OledShowString(25 ,1, text, 1);
                sprintf((char *)text, "the filial piety");
                OledShowString(0, 3, text, 1);
                sprintf((char *)text, "assistant");
                OledShowString(25, 5, text, 1);
                break;
            }
        }
    }
}

void OledDemo(void)
{
    printf("[OledDemo] hello process\n"); // process增加的代码

    OledInit();
    OledFillScreen(0);
    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);

    IoTGpioInit(9);
    IoTGpioSetDir(9, IOT_GPIO_DIR_IN); // max中断引脚
    IoSetPull(9, IOT_IO_PULL_UP);      // 设置为上拉模式，即max30102转换完成其INT会输出0,主控读取数据后其会变为1
    unsigned int max30102_int_val;
    // IoTGpioGetInputVal(9,&max30102_int_val);
    // printf("==============%d\r\n",max30102_int_val);
    printf("max30102 test\r\n");
    // 成功的话，可读取ID REG_PART_ID = %d \n
    max30102_init(); // 看输出Faild 还是Successful
    printf("test11");
    char text[33];
    sprintf((char *)text, "Welcome to");
    OledShowString(25 ,1, text, 1);
    sprintf((char *)text, "the filial piety");
    OledShowString(0, 3, text, 1);
    sprintf((char *)text, "assistant");
    OledShowString(25, 5, text, 1);
}
