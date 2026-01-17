/*
 * Copyright (C) 2022 HiHope Open Source Organization .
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
 *
 * limitations under the License.
 */

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_watchdog.h"
#include "robot_control.h"
#include "iot_errno.h"
#include "hi_pwm.h"
#include "hi_timer.h"
#include "iot_pwm.h"
#include "robot_hcsr04.h"

#define GPIO0 0
#define GPIO1 1
#define GPIO7 7
#define GPIO8 8
#define GPIO9 9
#define GPIO10 10
#define GPIO11 11
#define GPIO12 12
#define GPIO_FUNC 0
#define car_speed_left 0
#define car_speed_right 0

unsigned int g_car_speed_left = car_speed_left;
unsigned int g_car_speed_right = car_speed_right;
IotGpioValue io_status_left;
IotGpioValue io_status_right;
void timer1_callback(unsigned int arg)
{
    IotGpioValue io_status;

    if (g_car_speed_left != car_speed_left)
    {
        IoTGpioGetInputVal(GPIO11, &io_status);
        if (io_status != IOT_GPIO_VALUE0)
        {
            g_car_speed_left = car_speed_left;
            printf("left speed change \r\n");
        }
    }

    if (g_car_speed_right != car_speed_right)
    {
        IoTGpioGetInputVal(GPIO12, &io_status);
        if (io_status != IOT_GPIO_VALUE0)
        {
            g_car_speed_right = car_speed_right;
            printf("right speed change \r\n");
        }
    }
    if (g_car_speed_left != car_speed_left && g_car_speed_right != car_speed_right)
    {
        g_car_speed_left = car_speed_left;
        g_car_speed_right = car_speed_right;
    }
    IoTGpioGetInputVal(GPIO11, &io_status_left);
    IoTGpioGetInputVal(GPIO12, &io_status_right);
    if (io_status_right == IOT_GPIO_VALUE0 && io_status_left != IOT_GPIO_VALUE0)
    {
        g_car_speed_left = 1;
        g_car_speed_right = car_speed_right;
    }
    if (io_status_right != IOT_GPIO_VALUE0 && io_status_left == IOT_GPIO_VALUE0)
    {
        g_car_speed_left = car_speed_left;
        g_car_speed_right = 1;
    }
    float d;
    static unsigned long start_time = 0, time = 0;
    float distance = 0.0;
    float overflow = 0.0;
    unsigned int flag = 0;
    float pi = 0.034;
    int l = 2;
    unsigned int delayTime = 20;
    int cont = 0;

    IoTWatchDogDisable();
    IotGpioValue value;
    IoTWatchDogDisable();
    hi_io_set_func(GPIO8, GPIO_FUNC);
    IoTGpioSetDir(GPIO8, IOT_GPIO_DIR_IN);

    IoTGpioSetDir(GPIO7, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(GPIO7, IOT_GPIO_VALUE1);
    hi_udelay(delayTime);
    IoTGpioSetOutputVal(GPIO7, IOT_GPIO_VALUE0);

    while (1)
    {
        IoTGpioGetInputVal(GPIO8, &value);
        if (value == IOT_GPIO_VALUE1 && flag == 0)
        {
            start_time = hi_get_us();
            flag = 1;
        }
        if (cont >= 150)
        {
            cont = 0;
            break;
        }
        else if (value == IOT_GPIO_VALUE0 && flag == 1)
        {
            time = hi_get_us() - start_time;
            printf("hscr04 time is %ld\r\n", time);
            cont = 0;
            start_time = 0;
            /*distance = time * pi / l;
            printf("distance is %.2f\r\n", distance);*/
            if (time < 1176.47f)
            {
                g_car_speed_left = 1;
                g_car_speed_right = 1;
            }
            /*else
            {
                IoTGpioGetInputVal(GPIO11, &io_status_left);
                IoTGpioGetInputVal(GPIO12, &io_status_right);
                if (io_status_right == IOT_GPIO_VALUE0 && io_status_left != IOT_GPIO_VALUE0)
                {
                    g_car_speed_left = 1;
                    g_car_speed_right = car_speed_right;
                }
                if (io_status_right != IOT_GPIO_VALUE0 && io_status_left == IOT_GPIO_VALUE0)
                {
                    g_car_speed_left = car_speed_left;
                    g_car_speed_right = 1;
                }
            }*/
            break;
        }
        cont = cont + 1;
        hi_udelay(delayTime);
    }
}

/*void timer2_callback(unsigned int arg)
{

    // d = distance_return();
    // d = GetDistance();
}*/

void trace_module(void)
{
    unsigned int timer_id1;
    //    unsigned int timer_id2;
    hi_timer_create(&timer_id1);
    //    hi_timer_create(&timer_id2);
    hi_timer_start(timer_id1, HI_TIMER_TYPE_PERIOD, 5, timer1_callback, 0);
    //    hi_timer_start(timer_id2, HI_TIMER_TYPE_PERIOD, 200, timer2_callback, 0);
    gpio_control(GPIO0, IOT_GPIO_VALUE0);
    gpio_control(GPIO1, !g_car_speed_left);
    gpio_control(GPIO9, IOT_GPIO_VALUE0);
    gpio_control(GPIO10, !g_car_speed_right);
    unsigned int delay_time = 100;
    // int d = 0;
    // int cont = 0;

    while (1)
    {
        gpio_control(GPIO1, !g_car_speed_left);
        gpio_control(GPIO10, !g_car_speed_right);
        unsigned char status = GetCarStatus();
        // cont = cont + 1;
        hi_udelay(delay_time);

        /*d = (int) GetDistance();
        if (cont > 100){
            cont = 0;
            status = CAR_STOP_STATUS;
        }*/
        // d = GetDistance();
        /*if (d < 20.0f)
        {
            status = CAR_STOP_STATUS;;
        }*/

        if (status != CAR_TRACE_STATUS)
        {
            break;
        }

        /*if (cont == 50)
        {
            break;
        }*/
    }
    hi_timer_delete(timer_id1);
    //    hi_timer_delete(timer_id2);
}
