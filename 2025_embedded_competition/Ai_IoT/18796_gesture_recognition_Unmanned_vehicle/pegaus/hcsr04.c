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
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_gpio_ex.h"
#include "sg92r_control.h"
#include "motor_control.h"
#include "hcsr04.h"
#include "BEEP.h"
#include "Receive.h"

#define CAR_TURN_LEFT                     (0)
#define CAR_TURN_RIGHT                    (1)
#define DISTANCE_BETWEEN_CAR_AND_OBSTACLE (20.0)
#define turn_time 750 //小弯90度
#define turn_time_1 1900 //大弯90度

void Hcsr04Init(void)
{
    // 设置超声波Echo为输入模式
    // 设置GPIO8功能（设置为GPIO功能）
    IoSetFunc(IOT_IO_NAME_GPIO_8, IOT_IO_FUNC_GPIO_8_GPIO);
    // 设置GPIO8为输入方向
    IoTGpioSetDir(IOT_IO_NAME_GPIO_8, IOT_GPIO_DIR_IN);

    // 设置GPIO7功能（设置为GPIO功能）
    IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_GPIO);
    // 设置GPIO7为输出方向
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);
}

float GetDistance(void)
{
    // 定义变量
    static unsigned long start_time = 0, time = 0;
    float distance = 0.0;
    IotGpioValue value = IOT_GPIO_VALUE0;
    unsigned int flag = 0;

    // 设置GPIO7输出低电平
    /* 给trig发送至少10us的高电平脉冲，以触发传感器测距 */
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE1);
    // 延时函数20us（设置高电平持续时间）
    hi_udelay(20);
    // 设置GPIO7输出高电平
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE0);
    /* 计算与障碍物之间的距离 */
    while (1) {
        // 获取GPIO8的输入电平状态
        IoTGpioGetInputVal(IOT_IO_NAME_GPIO_8, &value);
        // 判断GPIO8的输入电平是否为高电平并且flag为0
        if (value == IOT_GPIO_VALUE1 && flag == 0) {
            // 获取系统时间
            start_time = hi_get_us();
            // 将flag设置为1
            flag = 1;
        }
        // 判断GPIO8的输入电平是否为低电平并且flag为1
        if (value == IOT_GPIO_VALUE0 && flag == 1) {
            // 获取高电平持续时间
            time = hi_get_us() - start_time;
            break;
        }
    }
    // 计算距离障碍物距离（340米/秒 转换为 0.034厘米/微秒,一去一回2倍距离）
    distance = time * 0.034 / 2;
    //printf("distance is %f cm\r\n", distance);
    return distance;


}

/* Judge steering gear */
unsigned int engine_go_where(void)
{
    float left_distance = 0.0;
    float right_distance = 0.0;
    /* 舵机往左转动测量左边障碍物的距离 */
    
    EngineTurnLeft_small();
    TaskMsleep(200); // 200ms
    left_distance = GetDistance();
    printf("left_dis:%f\n",left_distance);
    TaskMsleep(200); // 200ms
    /* 归中 */
    RegressMiddle();
    TaskMsleep(200); // 200ms

    /* 舵机往右转动测量右边障碍物的距离 */
    EngineTurnRight_small();
    TaskMsleep(200); // 200ms
    right_distance = GetDistance();
    printf("right_dis:%f\n",right_distance);
    TaskMsleep(200); // 200ms
    /* 归中 */
    RegressMiddle();

    if (left_distance > right_distance) {
        return CAR_TURN_LEFT;
    } else {
        return CAR_TURN_RIGHT;
    }
}

/*
 * 根据障碍物的距离来判断小车的行走方向
 * 1、距离大于等于15cm继续前进
 * 2、距离小于15cm，先停止再后退0.1s,继续进行测距,再进行判断
 */
/* Judge the direction of the car */
unsigned int car_where_to_go(float distance)
{
    printf("当前距离：%f\n",distance);
    float cur_dis = 0.0;
    int j=0;
    if (distance < DISTANCE_BETWEEN_CAR_AND_OBSTACLE) {
        car_stop();
        unsigned int ret = engine_go_where();
        int temp_time = 0;
        if (ret == CAR_TURN_LEFT) {//小车准备左转
            printf("\n开始左转!\n");
            //开始左转
            car_left();
            TaskMsleep(turn_time); // 400ms
            car_stop();
            EngineTurnRight();
            TaskMsleep(40);
            //左转结束，开始右转2次
            int i=0;
            while(i<2){
                printf("开始第%d次右转\n",i+1);
            cur_dis = GetDistance();
            printf("第%d次右转开始距离:%f\n",i+1,cur_dis);
            while(temp_time<8){
                car_forward();
                printf("dis1 = %f\n",cur_dis);
                TaskMsleep(50);
                if(i==0) j++;
                cur_dis = GetDistance();
                if(cur_dis<90) break;
                temp_time++;
            }
            cur_dis = GetDistance();
            while(cur_dis < 90){
                if(i==0) j++;
                car_forward();
                TaskMsleep(50);
                cur_dis = GetDistance();
                printf("第%d次右转途中距离:%f\n",i+1,cur_dis);
                if(cur_dis >100){
                    car_forward();
                    int k=0;
                    while(k<2){
                        cur_dis = GetDistance();
                        TaskMsleep(10);
                        printf("距离消抖:%f\n",cur_dis);
                        k++;
                        if(cur_dis<90){
                            printf("当前距离为抖动，已消除!\n");
                            break;
                        }
                    }
                }
            }
            car_forward();
            TaskMsleep(400);
            if(i==0) j=j+400/50;
            if(i==0) printf("第一次右转耗时%f秒,j=%d\n",j*1.0/20,j);
                printf("\n第%d次右转结束\n",i+1);
                car_stop();
                TaskMsleep(1000);
                car_right_big();
                if(i==0){
                    TaskMsleep(turn_time_1);
                }else{
                    TaskMsleep(turn_time_1+100);
                }
                car_stop();
                TaskMsleep(1000);
                i++;
        }
            //右转结束，左转返回
            printf("\n右转结束!\n");
            
            while(j>0){
                printf("j=%d\n",j);
                car_forward();
                TaskMsleep(50);
                j--;
            }
            car_stop();
            TaskMsleep(20);
            car_left();
            TaskMsleep(turn_time); // 400ms
            car_stop();
            RegressMiddle();
        } 
        

        else if (ret == CAR_TURN_RIGHT) {//小车准备右转
            //开始右转
            printf("\n开始右转!\n");
            car_right();
            TaskMsleep(turn_time); // 400ms
            car_stop();
            EngineTurnLeft();
            //右转结束，开始左转2次
            int i=0;
            cur_dis = GetDistance();
            while(i<2){
                printf("开始第%d次左转\n",i+1);
            cur_dis = GetDistance();
            printf("第%d次左转开始距离:%f\n",i+1,cur_dis);
            cur_dis = GetDistance();
            while(temp_time<8){
                car_forward();
                printf("dis1 = %f\n",cur_dis);
                TaskMsleep(50);
                if(i==0) j++;
                cur_dis = GetDistance();
                if(cur_dis<90) break;
                temp_time++;
            }
            while(cur_dis < 90){
                if(i==0) j++;
                car_forward();
                TaskMsleep(50);
                cur_dis = GetDistance();
                printf("第%d次左转途中距离:%f\n",i+1,cur_dis);
                if(cur_dis >100){
                    car_forward();
                    int k=0;
                    while(k<2){
                        cur_dis = GetDistance();
                        TaskMsleep(10);
                        printf("距离消抖:%f\n",cur_dis);
                        k++;
                        if(cur_dis<90){
                            printf("当前距离为抖动，已消除!\n");
                            break;
                        }
                    }
                }
            }
                car_forward();
                TaskMsleep(400);
                if(i==0) j=j+400/50;
                if(i==0) printf("第一次左转耗时%f秒,j=%d\n",j*1.0/20,j);
                printf("\n第%d次左转结束\n",i+1);
                car_stop();
                TaskMsleep(1000);
                car_left_big();
                if(i==0){
                    TaskMsleep(turn_time_1);
                }else{
                    TaskMsleep(turn_time_1+100);
                }
                car_stop();
                TaskMsleep(1000);
                i++;
        }
            //左转结束，右转返回
            printf("\n左转结束!\n");
            while(j>0){
                printf("j=%d\n",j);
                car_forward();
                TaskMsleep(50);
                j--;
            }
            car_stop();
            TaskMsleep(20);
            car_right();
            TaskMsleep(turn_time); // 400ms
            car_stop();
            RegressMiddle();
        }
        car_stop();
    } else {
        car_forward();
    }
    return 1;
}

/* 超声波避障 */
void ultrasonic_demo(void)
{
    printf("\nultrasonic_demo\n");
    float m_distance = 0.0;
    // regress_middle();
    /* 获取前方物体的距离 */
    m_distance = GetDistance();
    if(m_distance)
    car_where_to_go(m_distance);//0左转1右转
    TaskMsleep(20); // 20ms
}

float emergency(float dis){//突然出现障碍物
    if(dis<=10){
        printf("\nemergency!\n");
        car_stop();
        BEEP_1();
        BEEP_0();
        BEEP_1();
        BEEP_0();
        car_backward();
        TaskMsleep(400); 
        car_stop();
        TaskMsleep(1500);//停止1s
        float dis_after = car_distance();
        if(dis_after>DISTANCE_BETWEEN_CAR_AND_OBSTACLE){
            car_forward();
            TaskMsleep(100);
            return dis_after;
        }
        int change = 2;
        int old_flag = -5;
        int flag;
        while(change>0){
                flag = if_run(0);
                TaskMsleep(20);
                if(flag == old_flag){
                    change --;
                }else{
                    change = 2;
                }
                old_flag = flag;
            }
            if(flag != 4){
                car_stop();
                dis_after = car_distance();
                return dis_after;
            }else{ 
            BEEP_1();
            BEEP_0();
            float em_dis;
            em_dis = car_distance();
                while(em_dis < DISTANCE_BETWEEN_CAR_AND_OBSTACLE+5){
                    car_backward();
                    TaskMsleep(20);
                    em_dis = car_distance();
                }
                em_dis = car_distance();
                car_forward();
            return  em_dis;
            }
        }
    return dis;
}

float car_distance(){
    float m_distance = 0.0;
    m_distance = GetDistance();
   // printf("m_distance = %0.2f\n",m_distance);
    TaskMsleep(10);
    return m_distance;
}