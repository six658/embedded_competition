/*
 * PID Controller Implementation in C
 * 
 * Created by Joshua Saxby (aka @saxbophone) on 1 Jan, 2016
 * 
 * My own attempt at implementing the PID algorithm in some (hopefully) clean, understandable C.
 *
 * See LICENSE for licensing details.
 */

#include "pid.h"


PID_State pid_iterate(PID_Calibration calibration, PID_State state) {
    // calculate difference between desired and actual values (the error)   计算期望值和实际值之间的差值(误差)
    double error = state.target - state.actual;
    // calculate and update integral    计算和更新积分
    state.integral += (error * state.time_delta);
    // calculate derivative    计算导数
    double derivative = (error - state.previous_error) / state.time_delta;
    // calculate output value according to algorithm    根据算法计算输出值
    state.output = (
        (calibration.kp * error) + (calibration.ki * state.integral) + (calibration.kd * derivative)
    );
    // update state.previous_error to the error value calculated on this iteration    更新状态。Previous_error设置为在此迭代中计算的错误值
    state.previous_error = error;
    // return the state struct reflecting the calculations    返回反映计算结果的状态结构
    return state;
}

int i1 = 1;
int i2 = 70;
int i3=1;

void pidpwm1(float lux, float temp, float humi)
{

    PID_State state2;
    state2.target = settemp;
    state2.time_delta = 0.01;
    PID_Calibration calibration2;
    calibration2.kp = 0.2;
    calibration2.kd = 0.05;
    calibration2.ki = 0.1;

    PID_State state1;
    state1.target = setlux;
    state1.time_delta = 0.15;
    PID_Calibration calibration1;
    calibration1.kp = 20;
    calibration1.kd = 0.05;
    calibration1.ki = 0.1;

        if(lux == 100)
        {
            state1.integral = 0;
        }
        else
        {   
            IoTProfileService service;
            IoTProfileKV property;

            memset_s(&property, sizeof(property), 0, sizeof(property));
            property.type = EN_IOT_DATATYPE_STRING;
            property.key = "light";
            property.value = "ON ";
            memset_s(&service, sizeof(service), 0, sizeof(service));
            service.serviceID = "agriculture";
            service.serviceProperty = &property;

            OledShowString(50,6,property.value,1);

            IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

            state1.actual = (double)lux;

            // calculate difference between desired and actual values (the error)   计算期望值和实际值之间的差值(误差)
            double error = state1.target - state1.actual;
            // calculate and update integral    计算和更新积分
            state1.integral += (error * state1.time_delta);
            // calculate derivative    计算导数
            double derivative = (error - state1.previous_error) / state1.time_delta;
            // calculate output value according to algorithm    根据算法计算输出值
            state1.output = ((calibration1.kp * error) + (calibration1.ki * state1.integral) + (calibration1.kd * derivative));
            // update state.previous_error to the error value calculated on this iteration    更新状态。Previous_error设置为在此迭代中计算的错误值
            state1.previous_error = error;

            printf("error: %.02f\n", error);
            
            if(error>100)
            {
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                PWMLight(i3);
                if(i3>=99)
                {
                    i3=99;
                }
            }
            else if(error>50)
            {
                
                i3++;
                i3++;
                i3++;
                i3++;
                i3++;
                PWMLight(i3);
                if(i3>=99)
                {
                    i3=99;
                }
            }
            else if(error>30)
            {
                
                i3++;
                i3++;
                i3++;
                PWMLight(i3);
                if(i3>=99)
                {
                    i3=99;
                }
            }
            else if(error>10)
            {
                i3++;
                PWMLight(i3);
                if(i3>=99)
                {
                    i3=99;
                }
            }
            else if(error<=10 && error>=-10)
            {
                PWMLight(i3);
                if(i3>=99)
                {
                    i3=99;
                }
            }
            else if(error<-200)
            {
                i3-=20;
                PWMLight(i3);
                if(i3<=0)
                {
                    Lightstop();
                }
            }
            else if(error<-100)
            {
                
                i3-=10;
                PWMLight(i3);
                if(i3<=0)
                {
                    Lightstop();
                }
            }
            else if(error<-50)
            {
                
                i3-=4;
                PWMLight(i3);
                if(i3<=0)
                {
                    Lightstop();
                }
            }
            else if(error<-30)
            {
                
                i3-=2;
                PWMLight(i3);
                if(i3<=0)
                {
                    Lightstop();
                }
            }
            else if(error<-20)
            {
                
                i3--;
                PWMLight(i3);
                if(i3<=0)
                {
                    Lightstop();
                }
            }
            else if(error<-10)
            {
                PWMLight(i3);
                i3--;
                if(i3<=0)
                {
                    Lightstop();
                }
            }
        }

        if(temp == 28)
        {
            state2.integral = 0;
        }
        else
        {
            state2.actual = (double)temp;

            // calculate difference between desired and actual values (the error)   计算期望值和实际值之间的差值(误差)
            double error2 = state2.target - state2.actual;
            // calculate and update integral    计算和更新积分
            state2.integral += (error2 * state2.time_delta);
            // calculate derivative    计算导数
            double derivative2 = (error2 - state2.previous_error) / state2.time_delta;
            // calculate output value according to algorithm    根据算法计算输出值
            state2.output = ((calibration2.kp * error2) + (calibration2.ki * state2.integral) + (calibration2.kd * derivative2));
            // update state.previous_error to the error value calculated on this iteration    更新状态。Previous_error设置为在此迭代中计算的错误值
            state2.previous_error = error2;

            printf("error: %.02f\n", error2);

            if (error2>0)
            {
                if(error2>5)
                {
                    Motorstop();
                    PWMheater(i1);
                    i1+=10;
                    if(i1>=99)
                    {
                        i1=99;
                    }
                }

                if(error2>2 && error2<=5)
                {
                    Motorstop();
                    PWMheater(i1);
                    i1+=5;
                    if(i1>=99)
                    {
                        i1=99;
                    }
                    printf("error: %.03f\n", error2);
                }

                if(error2>1 && error2<=2)
                {
                    Motorstop();
                    PWMheater(i1);
                    if(derivative2>0)
                    {
                        i1+=2;
                    }
                    else if(derivative2<0)
                    {
                        i1-=2;
                    }
                    if(i1>=99)
                    {
                        i1=99;
                    }
                }

                if(error2>0.5 && error2<=1)
                {
                    Motorstop();
                    PWMheater(i1);
                    if(derivative2>0)
                    {
                        i1++;
                    }
                    else if(derivative2<0)
                    {
                        i1--;
                    }
                    if(i1<=0)
                    {
                        i1=0;
                        heaterstop();
                    }
                }

                if(error2>0 && error2<=0.5)
                {
                    Motorstop();
                    PWMheater(i1);
                }
            }
            else
            {
                if(error2<-3)
                {
                    heaterstop();
                    PWMMotor(i2);
                    i2+=2;
                    if(i2>=99)
                    {
                        i2=99;
                    }
                }
                else if(error2<-1.5)
                {
                    heaterstop();
                    PWMMotor(i2);
                    if(derivative2<0)
                    {
                        i2++;
                    }
                    else if(derivative2>0)
                    {
                        i2-=5;
                    }
                    if(i2>=99)
                    {
                        i2=99;
                    }
                    
                }
                else if(error2<-1)
                {
                    heaterstop();
                    PWMMotor(i2);
                    if(derivative2<0)
                    {
                        i2++;
                    }
                    else if(derivative2>0)
                    {
                        i2-=10;
                    }
                    if(i2>=99)
                    {
                        i2=99;
                    }
                    else if(i2<=70)
                    {
                        i2 = 70;
                    }
                }
                else if(error2<-0.5)
                {
                    heaterstop();
                    PWMMotor(i2);
                    if(derivative2<0)
                    {
                        i2++;
                    }
                    else if(derivative2>0)
                    {
                        i2-=10;
                    }
                    if(i2<=70)
                    {
                        i2 = 70;
                    }
                }
                else
                {
                    i2-=5;
                    heaterstop();
                    PWMMotor(i2);
                    if(i2<=70)
                    {
                        i2 = 70;
                    }
                }
            }
        }

        printf("AHT10_GetMeasureResult:temp = %.2f, humi = %.2f\r\n", temp, humi);
        printf("sensor val: %.02f [Lux]\n", lux);
}
