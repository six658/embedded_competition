// /*
//  * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
//  * Licensed under the Apache License, Version 2.0 (the "License");
//  * you may not use this file except in compliance with the License.
//  * You may obtain a copy of the License at
//  *
//  *     http://www.apache.org/licenses/LICENSE-2.0
//  *
//  * Unless required by applicable law or agreed to in writing, software
//  * distributed under the License is distributed on an "AS IS" BASIS,
//  * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  * See the License for the specific language governing permissions and
//  * limitations under the License.
//  */

// #include <stdio.h>
// #include <unistd.h>
// #include <string.h>

// #include "iot_pwm.h"
// #include "hi_time.h"
// #include "iot_gpio_ex.h"
// #include "ohos_init.h"
// #include "cmsis_os2.h"
// #include "iot_gpio.h"
// #include "iot_uart.h"
// #include "hi_uart.h"
// #include "iot_watchdog.h"
// #include "iot_errno.h"
// #include "uart_control.h"

// #define LED_INTERVAL_TIME_US 300000
// #define LED_TASK_STACK_SIZE 512
// #define LED_TASK_PRIO 25

// #define IOT_PWM_PORT_PWM1   1
// #define IOT_PWM_BEEP        10
// const char *data3 = "oklaotie !!!\n";
// const char *data4 = "oklaotie  111 !!!\n";
// static void *PWMledTask(const char *arg)
// {
//      uint32_t led_len = 0;
//      unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
//     while (1) {
//     //      led_len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE - 1);
//     // if (led_len > 0) {
//     //     uartReadBuff[led_len] = '\0'; // 确保字符串终止
//     //      if (strcmp(uartReadBuff, "333") == 0) {
//     //         // 清空缓冲区，防止新数据干扰
//     //         while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0) {}
            
//     //         IoTPwmStart(IOT_PWM_PORT_PWM1, 20, 4000);
//     //         IoTUartWrite(HI_UART_IDX_2, (unsigned char*)data3, strlen(data3));
//     //     } 
//     //     else if (strcmp(uartReadBuff, "222") == 0) {
//     //         while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0) {}
//     //         IoTPwmStart(IOT_PWM_PORT_PWM1, 50, 4000);
//     //         IoTUartWrite(HI_UART_IDX_2, (unsigned char*)data4, strlen(data4));
//     //     } 
//     //     else {
//     //         printf("未知命令: %s (长度: %d)\n", uartReadBuff, led_len);
//     //     }
//     //     }
//     //     else  IoTPwmStart(IOT_PWM_PORT_PWM1, 35, 4000);
//     IoTPwmStart(IOT_PWM_PORT_PWM1, 35, 4000);
//     // 
//     }
//     }

//     static void StartPWMBeepTask(void)
// {
//     osThreadAttr_t attr;

//     IoTGpioInit(IOT_PWM_BEEP);
//     IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_PWM1_OUT); /* 设置IO5的功能 */
//     IoTGpioSetDir(IOT_PWM_BEEP, IOT_GPIO_DIR_OUT);
//     IoTPwmInit(IOT_PWM_PORT_PWM1);
//     IoTWatchDogDisable();

//     attr.name = "PWMledTask";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = 1024; /* 堆栈大小为1024 */
//     attr.priority = osPriorityNormal;

//     if (osThreadNew((osThreadFunc_t)PWMledTask, NULL, &attr) == NULL) {
//         printf("[StartPWMBeepTask] Failed to create PWMBeepTask!\n");
//     }
// }

// APP_FEATURE_INIT(StartPWMBeepTask);