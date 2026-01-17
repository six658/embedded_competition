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
#include "uart2.h"

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0
#define UART_BUFF_SIZE 32
// extern char raw_pay_load_msgs[200];
char OLED_show_raw1[50];
unsigned char i_1;
unsigned char i_2;
unsigned char i_3;
extern char UART1_Rx_buffer[32];
extern uint8_t UART1_recieve_flag;
extern char UART2_Rx_buffer[32];
extern uint8_t UART2_recieve_flag;
extern uint8_t uart1_recieve_num;
char OLED_show_buffer[32];
char OLED_show_buffer_uart2[32];

extern uint8_t uart1_recieved_person;
extern UART2_RCV_STRUCT uart2_rcv_buffer;
// char OLED_show_raw2[32];
// extern uint16_t raw_pay_load_msgs_length;
// String_OLED_rsv_count[32];

static void OledmentTask(const char *arg)
{
    //static char String_wight_OLED[32];
    (void)arg;
    OledInit();
    OledFillScreen(0);
    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);
   
    while(1)
    {
        i_1+=1;
        i_2+=2;
        i_3+=3;
        // snprintf(String_OLED_rsv_count,sizeof(String_OLED_rsv_count),"recieve %d chars",raw_pay_load_msgs_length);
        // memcpy(OLED_show_raw1,raw_pay_load_msgs,32);
        // memcpy(OLED_show_raw2,raw_pay_load_msgs+32,32);
        //snprintf(String_wight_OLED,sizeof(String_wight_OLED),"weight: %.2f",(weight_raw/106.5f-77637.0f));
        // OledShowString(0, 3, OLED_show_raw1, 1); /* 屏幕�??20�??3行显�??1�?? */
        if(UART1_recieve_flag)
        {
            if(uart1_recieved_person == 1)
                snprintf(OLED_show_buffer,32,"User Su, have a nice coffee");
            else if(uart1_recieved_person == 2)
            {
                snprintf(OLED_show_buffer,32,"User Zhang, have a nice coffee");
            }
            else
                snprintf(OLED_show_buffer,32,"Some error occured, recieved %d",uart1_recieved_person);
            OledShowString(0, 1, OLED_show_buffer, 1);
            UART1_recieve_flag = 0;
        }

        if(UART2_recieve_flag)
        {  
            snprintf(OLED_show_buffer_uart2,32,"temp:%.2f  water_speed:%.2f",uart2_rcv_buffer.temp_now,uart2_rcv_buffer.weight_g_diff_filtered);
            
            OledShowString(0, 3, OLED_show_buffer_uart2, 1);
            UART2_recieve_flag = 0;
        }
        TaskMsleep(100);
    }
}

static void OledDemo(void)
{
    osThreadAttr_t attr;
    attr.name = "OledmentTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096; /* 任务大小4096 */
    attr.priority = osPriorityNormal;

    if (osThreadNew(OledmentTask, NULL, &attr) == NULL) {
        printf("[OledDemo] Falied to create OledmentTask!\n");
    }
}

APP_FEATURE_INIT(OledDemo);