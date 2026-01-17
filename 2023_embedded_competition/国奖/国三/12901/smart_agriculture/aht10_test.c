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

#include "AHT10.h"

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "hi_i2c.h"

#include "pid.h"
#include "pwm.h"

#define STACK_SIZE     (4096)
#define I2C_DATA_RATE  (400 * 1000)  // 400K
#define DELAY_S        (2)

void AHT10TestTask(void)
{
    uint32_t retval = 0;
    int i1 = 1;
    int i2 = 50;

    PID_State state;
    state.target = 28;
    state.time_delta = 0.01;
    PID_Calibration calibration;
    calibration.kp = 0.2;
    calibration.kd = 0.05;
    calibration.ki = 0.1;

    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);

    hi_i2c_init(HI_I2C_IDX_0, I2C_DATA_RATE);

    retval = AHT10_Calibrate();
    printf("AHT10_Calibrate: %u\r\n", retval);

    while (1)
    {
        float temp = 0.0, humi = 0.0;

        retval = AHT10_StartMeasure();

        retval = AHT10_GetMeasureResult(&temp, &humi);

        if(temp == 30)
        {
            state.integral = 0;
        }
        else
        {
            state.actual = (double)temp;

            // calculate difference between desired and actual values (the error)   计算期望值和实际值之间的差值(误差)
            double error = state.target - state.actual;
            // calculate and update integral    计算和更新积分
            state.integral += (error * state.time_delta);
            // calculate derivative    计算导数
            double derivative = (error - state.previous_error) / state.time_delta;
            // calculate output value according to algorithm    根据算法计算输出值
            state.output = ((calibration.kp * error) + (calibration.ki * state.integral) + (calibration.kd * derivative));
            // update state.previous_error to the error value calculated on this iteration    更新状态。Previous_error设置为在此迭代中计算的错误值
            state.previous_error = error;

            printf("error: %.02f\n", error);

            if (error>0)
            {
                if(error>5)
                {
                    Motorstop();
                    PWMheater(i1);
                    i1+=10;
                    if(i1>=99)
                    {
                        i1=99;
                    }
                }

                if(error>2 && error<=5)
                {
                    Motorstop();
                    PWMheater(i1);
                    i1+=5;
                    if(i1>=99)
                    {
                        i1=99;
                    }
                    printf("error: %.03f\n", error);
                }

                if(error>1 && error<=2)
                {
                    Motorstop();
                    PWMheater(i1);
                    if(derivative>0)
                    {
                        i1+=2;
                    }
                    else if(derivative<0)
                    {
                        i1-=2;
                    }
                    if(i1>=99)
                    {
                        i1=99;
                    }
                }

                if(error>0.5 && error<=1)
                {
                    Motorstop();
                    PWMheater(i1);
                    if(derivative>0)
                    {
                        i1++;
                    }
                    else if(derivative<0)
                    {
                        i1--;
                    }
                    if(i1<=0)
                    {
                        i1=0;
                        heaterstop();
                    }
                }

                if(error>0 && error<=0.8)
                {
                    Motorstop();
                    PWMheater(i1);
                }
            }
            else
            {
                if(error<-5)
                {
                    heaterstop();
                    PWMMotor(i2);
                    i2+=5;
                    if(i2>=99)
                    {
                        i2=99;
                    }
                }
                else if(error<-1)
                {
                    heaterstop();
                    PWMMotor(i2);
                    if(derivative<0)
                    {
                        i2++;
                    }
                    else if(derivative>0)
                    {
                        i2--;
                    }
                    if(i2>=99)
                    {
                        i2=99;
                    }
                }
                else if(error<-0.5)
                {
                    heaterstop();
                    PWMMotor(i2);
                    if(derivative<0)
                    {
                        i2++;
                    }
                    else if(derivative>0)
                    {
                        i2--;
                    }
                    if(i2<=0)
                    {
                        i2 = 0;
                        Motorstop();
                    }
                }
                else
                {
                    heaterstop();
                    PWMMotor(i2);
                }
            }
        }
        printf("AHT10_GetMeasureResult:temp = %.2f, humi = %.2f\r\n", temp, humi);

        usleep(1000000);
    }
}


