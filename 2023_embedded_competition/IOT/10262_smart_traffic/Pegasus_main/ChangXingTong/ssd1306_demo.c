/*
 * Copyright (C) 2021 HiHope Open Source Organization .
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

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "iot_pwm.h"
#include "hi_io.h"

#include "ssd1306.h"
#include "ssd1306_tests.h"
#include "keyboard.h"
#include "stdlib.h"

// #define OLED_I2C_BAUDRATE (400 * 1000)
// #define STACK_SIZE (102400)
// #define DELAY_1S (1)
// #define DELAY_2S (2)
// #define DELAY_25MS (25)
// #define NUMBER_2 (2)
// #define NUMBER_100 (100)
// #define MAX_COUNT (20)

// int crsdirnum = 0;
// int trfdirnum = 0;
// unsigned char changelights[256] = "10,07,10,07,10,07,10,07,10,07 "; // 加个黄灯周期吧
// unsigned char initlights[256] = "10,07,10,07,10,07,10,07,10,07 ";



void TestGetTick(void)
{
    uint32_t tick = NUMBER_100 * NUMBER_100; // 10 * 1000;0.1s?
    for (int i = 0; i < MAX_COUNT; i++)
    {
        usleep(tick);
        printf("HAL_GetTick(): %d\r\n", HAL_GetTick());
    }

    for (int i = 0; i < MAX_COUNT; i++)
    {
        HAL_Delay(DELAY_25MS);
        printf(" HAL_GetTick(): %d\r\n", HAL_GetTick());
    }
}

void Ssd1306TestTask(void)
{ // keyboard

    gpioinit();
    //initializekeyboard();

    initoledi2c();
   
    wholefunc();
    // humanadjust();

    // TestDrawChinese1();
    // // sleep(5);
    // autoorhumman();
    // sleep(2);

    // // entercrsroads();
    // // //enternumbers(&crsrdirnum);
    // // crsrdwnum();
    // // sleep(2);
    // trfdirection();
    // //enternumbers(&trfdirnum);
    // //printf("trfdirnum%d\n", trfdirnum);
    // trfdirwnum();
    

    // sleep(5);
    // lightsec();
    // sleep(2);
    // lightsecwnum();









    // // TestDrawChinese2();
    // // sleep(2);
    // // TestGetTick();
    // // TestDrawChinese2();

    // //     int testCount = 100; // test 100 times
    // //     while (testCount--) {
    // //         ssd1306_TestAll();
    // //         // usleep(10000);
    // //         usleep(NUMBER_100 * NUMBER_100);//0.01s?
    // //     }
}

void Ssd1306TestDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "Ssd1306Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew(Ssd1306TestTask, NULL, &attr) == NULL)
    {
        printf("[Ssd1306TestDemo] Falied to create Ssd1306TestTask!\n");
    }
}
APP_FEATURE_INIT(Ssd1306TestDemo);