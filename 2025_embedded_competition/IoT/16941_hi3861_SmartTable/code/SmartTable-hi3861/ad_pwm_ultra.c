/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * You may not use this file except in compliance with the License.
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
 #include "iot_gpio_ex.h"
 #include "iot_gpio.h"
 #include "iot_adc.h"
 #include "iot_pwm.h"
 #include "cmsis_os2.h"
 #include "ohos_init.h"
 #include "ad_pwm_ultra.h"
 #include "mqtt_recv_task.h"
 #include "mqtt_send_task.h"
 
 volatile unsigned short adcValue = 0; // ADC 采集值
 volatile float distance = 0.0;//距离采集值
 //超声波初始化
 void Hcsr04Init(void)
 {
    
     IoSetFunc(IOT_IO_NAME_GPIO_8, IOT_IO_FUNC_GPIO_8_GPIO);
     IoTGpioSetDir(IOT_IO_NAME_GPIO_8, IOT_GPIO_DIR_IN);
     IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_GPIO);
     IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);
 }
 void AdcInit(void)
 {
     // 初始化 ADC 通道 0
     IoTGpioInit(IOT_IO_NAME_GPIO_12); // GPIO12 用于 ADC 通道
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_GPIO);
     IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_IN); // 设置为输入方向

     printf("ADC initialized on GPIO12\n");
 }
void PwmInit(void)
{
    // 设置 GPIO5 的管脚复用关系为 PWM2 输出
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_PWM2_OUT);
    // GPIO5 方向设置为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    // 初始化 PWM2
    IoTPwmInit(IOT_PWM_PORT_PWM2);

    printf("PWM initialized on GPIO5\n");
}

//算距离的函数
 float GetDistance(void)
 {
     static unsigned long start_time = 0, time = 0;
     float temp_distance = 0.0;
     //函数内的变量distance与函数外的重名，加个temp表示作用域
     IotGpioValue value = IOT_GPIO_VALUE0;
     unsigned int flag = 0;
     /*
      * 设置GPIO7输出低电平
      * 给trig发送至少10us的高电平脉冲，以触发传感器测距
      * Set GPIO7 to output direction
      * Send a high level pulse of at least 10us to the trig to trigger the range measurement of the sensor
      */
     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE1);
     hi_udelay(DELAY_US20);
     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE0);
     /*
      * 计算与障碍物之间的距离
      * Calculate the distance from the obstacle
      */
     while (1) {
         /*
          * 获取GPIO8的输入电平状态
          * Get the input level status of GPIO8
          */
         IoTGpioGetInputVal(IOT_IO_NAME_GPIO_8, &value);
         /*
          * 判断GPIO8的输入电平是否为高电平并且flag为0
          * Judge whether the input level of GPIO8 is high and the flag is 0
          */
         if (value == IOT_GPIO_VALUE1 && flag == 0) {
             /*
              * 获取系统时间
              * get SysTime
              */
             start_time = hi_get_us();
             flag = 1;
         }
         /*
          * 判断GPIO8的输入电平是否为低电平并且flag为1
          * Judge whether the input level of GPIO8 is low and the flag is 1
          */
         if (value == IOT_GPIO_VALUE0 && flag == 1) {
          
             time = hi_get_us() - start_time;
             break;
         }
     }
     
     temp_distance = time * 0.034 / 2;
    // printf("distance is %0.2f cm\r\n", distance);
     return temp_distance;
 }

 //超声波传感器历程
 void Hcsr04Task(void)
 {
     
     printf("Hcsr04Task init\r\n");
     while (1)
    {
         distance=GetDistance();
        usleep(100000); // 每 100ms 更新一次
        
     }
 }

 // ADC 采集PWM输出线程
 void AdcPwmTask(void)
{
    //目前占空比仅仅再adc历程中用到，定义为局部变量即可
    volatile int dutyCycle = 0;
    int mode = led_mode;
    while (1) 
    {
        mode = led_mode;
        printf("mode = %d\n",mode);
        if(mode == 0)
        {
            // 使用 GPIO12 对应的 ADC 通道 0 进行采集
            AdcRead(IOT_ADC_CHANNEL_0, &adcValue, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
            dutyCycle = (adcValue * PWM_MAX_DUTY) / ADC_MAX_VALUE; // 根据 ADC 值计算占空比
        }
        else if(mode == 1)  
        {
            dutyCycle = led_duty;
        }
        IoTPwmStart(IOT_PWM_PORT_PWM2, dutyCycle, IOT_FREQ);
        printf("ADC Value: %d, PWM Duty Cycle: %d\n", adcValue, dutyCycle);
        usleep(100000); // 每 100ms 更新一次
    }
}
