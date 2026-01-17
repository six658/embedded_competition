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
// "pwm_engine_calibration:sg92r_control",
/*
    头回舵机有问题啊  该摆6°的 pwm也对了 摆了个3°出来
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "hi_time.h"

#include <math.h>



#include <unistd.h>
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_errno.h"
#include"uart_CMD.h"


#define  COUNT   5
#define  FREQ_TIME    20000

#define PI      3.1415926
//云台的偏移参数  激光射线在转轴上方2.5cm  右方0.7cm 转轴高度10.5cm
#define R1      0.7       //0.65水平有问题调这个      半径越短 转得越少
#define R2      2.4       //高度有问题调这个 2.4 低角度还行  高角度偏高       半径越大，下沉越多
#define H       10.5        //6月27晚取消H,因为发现云台是往上3.4°，所以就以转轴中心为坐标原点了

osThreadId_t task1_id;
osThreadId_t task2_id;
int duty1 = 0;
int duty2 = 0;
double change_flag = 0.2;

double atan2_func(double y, double x)
{
	double th = atan(y/x);
	if (x>=0) return th;
	else if (th > 0) return (th -PI);
	else if (th < 0) return (th +PI);
	else return th;
}

void SetAngle1(void)    //优化，，比较duty1 和duty2大小，，较小的先翻转，较大的后翻转
{

    unsigned int time = FREQ_TIME;
    for (int i = 0; i < COUNT; i++) {

            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE1);
            hi_udelay(duty1);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
            hi_udelay(time - duty1);

    }
    osThreadTerminate(task1_id);
}

void SetAngle2(void)    //优化，，比较duty1 和duty2大小，，较小的先翻转，较大的后翻转
{


    unsigned int time = FREQ_TIME;
    for (int i = 0; i < COUNT; i++) {


            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE1);
            hi_udelay(duty2);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE0);
            hi_udelay(time - duty2);

    }
    osThreadTerminate(task2_id);
}



/* -90°到+90°之间任意角度转动（左正右负，下负上正） 
 * 1、依据角度与脉冲的关系，设置高电平时间为1500 + 2000*angle/180微秒
 * 2、不断地发送信号，控制舵机向右/上旋转 angle角度
*/
/* Steering gear turn left */
void EngineTurnTh(double target_angle1,double target_angle2)
{
    
    if (target_angle1>=90. || target_angle2>=90. || target_angle1<=-90. || target_angle2<=-90.)
    {
        printf("warnning!!!!! this point is ungetable!!! \n");
        return;
    }

    int angle1 = (int)(1500. + 2000. * target_angle1/180.);
    int angle2 = (int)(1500. + 2000. * target_angle2/180.);

    printf("int angle1 = %d , int angle2 = %d \n",angle1,angle2);

    //创建两个线程，同时控制两路舵机
    osThreadAttr_t attr_servo1;
    attr_servo1.name = "Servo1Task";
    attr_servo1.attr_bits = 0U;
    attr_servo1.cb_mem = NULL;
    attr_servo1.cb_size = 0U;
    attr_servo1.stack_mem = NULL;
    attr_servo1.stack_size = 1024 * 5; // 堆栈大小为1024*5 stack size 5*1024
    attr_servo1.priority = osPriorityNormal;
    osThreadAttr_t attr_servo2;
    attr_servo2.name = "Servo2Task";
    attr_servo2.attr_bits = 0U;
    attr_servo2.cb_mem = NULL;
    attr_servo2.cb_size = 0U;
    attr_servo2.stack_mem = NULL;
    attr_servo2.stack_size = 1024 * 5; // 堆栈大小为1024*5 stack size 5*1024
    attr_servo2.priority = osPriorityNormal;
    int arg1[] = {angle1,1};
    int arg2[] = {angle2,2};
    duty1 = angle1;
    duty2 = angle2;
    task1_id = osThreadNew((osThreadFunc_t)SetAngle1, NULL, &attr_servo1);
    task2_id = osThreadNew((osThreadFunc_t)SetAngle2, NULL, &attr_servo2);

    /*     
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle1,1);
    }
    */

}

void S92RInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);

    IoTGpioInit(IOT_IO_NAME_GPIO_7);
    IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);
}

void calcuAngle(double target_x, double target_y, double target_z,double *angle_engine1, double *angle_engine2 )
{
    
    if (target_x == 0.0) target_x = target_x +0.00000001;
    /*      用球面 + 平面联立方程求 圆1 */
    //double y11 = (target_y*pow(R1,2) + pow(pow(R1,4)*pow(target_x,2) + pow(R1 * target_x * target_y,2) - pow(R1,2)*pow(target_x,4) ,0.5))/(pow(target_x,2) + pow(target_y ,2));
    //double y12 = (target_y*pow(R1,2) - pow(pow(R1,4)*pow(target_x,2) + pow(R1 * target_x * target_y,2) - pow(R1,2)*pow(target_x,4) ,0.5))/(pow(target_x,2) + pow(target_y ,2));
    double y11 = (target_y*pow(R1,2) + pow((pow(R1,2)*pow(target_x,4) + pow((R1 * target_x * target_y),2) - pow(R1,4)*pow(target_x,2) ),0.5))/(pow(target_x,2) + pow(target_y ,2));
    double y12 = (target_y*pow(R1,2) - pow((pow(R1,2)*pow(target_x,4) + pow((R1 * target_x * target_y),2) - pow(R1,4)*pow(target_x,2)) ,0.5))/(pow(target_x,2) + pow(target_y ,2));
    double x11 = (pow(R1,2) - y11 * target_y) / target_x;
    double x12 = (pow(R1,2) - y12 * target_y) / target_x;
    double th11 = atan2_func(y11,x11);
    double th12 = atan2_func(y12,x12);
    double th10 = atan2_func(target_y,target_x);
    double x1,y1,th1;
    
    /*   用求 圆2 同款方法求圆1         公式错误！！
    double y11 = -R1*target_x/(pow((pow(target_x,2)+pow(target_y,2)),0.5));
    double y12 = -y11;
    double x11 = -y11*target_y/target_x;
    double x12 = -x11;
    double th11 = atan2_func(y11,x11);
    double th12 = atan2_func(y12,x12);
    double th10 = atan2_func(target_y,target_x);
    double x1,y1,th1;
    */
    if (abs((th11 + th12)/2 - th10) < 0.0001)
    {
        if (th11 < th12)        //两圆中取圆心在顺时针方向的     详细原理看图
        {
            x1 = x11;
            y1 = y11;
            th1 = 180.*th11/PI;
        }
        else
        {
            x1 = x12;
            y1 = y12;
            th1 = 180.*th12/PI;
        }
    }
    else 
    {
        if (th11 < th12)        //应取的在y>0象限，另一个在y<0象限
        {
            x1 = x12;
            y1 = y12;
            th1 = 180.*th12/PI;
        }
        else
        {
            x1 = x11;
            y1 = y11;
            th1 = 180.*th11/PI;
        }
    }
    



    

   
    /*
    //到圆2 与目标点所在平面建立新坐标系（s,z）
    double b = target_z ;
    double s_t = pow( pow(target_x -x1 ,2) + pow(target_y - y1, 2)  ,0.5);
    double r2 = R2;
    *angle_engine2 = (180.*atan((b * s_t - pow(pow(b*r2,2)+pow(s_t*r2,2) - pow(r2,4),0.5))/(pow(s_t,2) - pow(r2,2)))/PI) ;
    */
    double s_t = pow(( pow(target_x -x1 ,2) + pow(target_y - y1, 2) ) ,0.5);
    /*      用球面 + 平面联立方程求 圆1 */
    double z11 = (target_z*pow(R2,2) + pow((pow(R2,2)*pow(s_t,4) + pow((R2 * s_t * target_z),2) - pow(R2,4)*pow(s_t,2)) ,0.5))/(pow(s_t,2) + pow(target_z ,2));
    double z12 = (target_z*pow(R2,2) - pow(pow(R2,2)*pow(s_t,4) + pow((R2 * s_t * target_z),2) - pow(R2,4)*pow(s_t,2) ,0.5))/(pow(s_t,2) + pow(target_z ,2));
    double s11 = (pow(R2,2) - z11 * target_z) / s_t;
    double s12 = (pow(R2,2) - z12 * target_z) / s_t;
    double th21 = atan2_func(-s11,z11);
    double th22 = atan2_func(-s12,z12);
    double th20 = atan2_func(-s_t,target_z);
    double s1,z1,th2;
    
    if (abs((th21 + th22)/2 - th20) < 0.0001)
    {
        if (th21 > th22)        //两圆中取圆心在顺时针方向的     详细原理看图
        {
            s1 = s11;
            z1 = z11;
            th2 = 180.*th21/PI;
        }
        else
        {
            s1 = s12;
            z1 = z12;
            th2 = 180.*th22/PI;
        }
    }
    else 
    {
        if (th21 > th22)        //应取的在y>0象限，另一个在y<0象限
        {
            s1 = s12;
            z1 = z12;
            th2 = 180.*th22/PI;
        }
        else
        {
            s1 = s11;
            z1 = z11;
            th2 = 180.*th21/PI;
        }
    }
    
    *angle_engine1 = th1 ;
    *angle_engine2 = th2 ;

   /*
    *angle_engine1 = -(double)180*atan(target_x/target_y)/PI;
    *angle_engine2 = -(double)180*atan((target_z)/(pow(pow(target_x,2) + pow(target_y,2),0.5)))/PI;
    double b = target_z ;
    double t_y = pow((pow(target_x,2)+pow(target_y,2)),0.5);
    //*angle_engine2 = (double)(180*atan((b * t_y - pow(pow(b*R2,2)+pow(t_y*R2,2) - pow(R2,4),0.5))/(pow(t_y,2) - pow(R2,2)))/PI) ;   //此法可用于激光在转轴正上方，不过在上右方，故不用
    */
}
/*
    此函数用于校正电位计不均匀问题
*/
void angle_adjust(double *angle1 , double *angle2)
{
    //校正angle1
    for (int i = 0; i ==0 ;i++)
    {
        if ( -38. <= *angle1 && *angle1< -36. ) {*angle1 = -38.7 + ( *angle1 -(-38.))/(-36.6 - (-38.7));      break;}
        if ( -36. <= *angle1 && *angle1< -34. ) {*angle1 = -36.6 + ( *angle1 -(-36.))/(-34.9 - (-36.6));      break;}
        if ( -34. <= *angle1 && *angle1< -32. ) {*angle1 = -34.9 + ( *angle1 -(-34.))/(-32.9 - (-34.9));      break;}
        if ( -32. <= *angle1 && *angle1< -30. ) {*angle1 = -32.9 + ( *angle1 -(-32.))/(-30.8 - (-32.9));      break;}
        if ( -30. <= *angle1 && *angle1< -28. ) {*angle1 = -30.8 + ( *angle1 -(-30.))/(-28.7 - (-30.8));      break;}
        if ( -28. <= *angle1 && *angle1< -26. ) {*angle1 = -28.7 + ( *angle1 -(-28.))/(-26.6 - (-28.7));      break;}
        if ( -26. <= *angle1 && *angle1< -24. ) {*angle1 = -26.6 + ( *angle1 -(-26.))/(-24.6 - (-26.6));      break;}
        if ( -24. <= *angle1 && *angle1< -22. ) {*angle1 = -24.6 + ( *angle1 -(-24.))/(-22.1 - (-24.6));      break;}
        if ( -22. <= *angle1 && *angle1< -20. ) {*angle1 = -22.1 + ( *angle1 -(-22.))/(-20.8 - (-22.1));      break;}

        if ( -20. <= *angle1 && *angle1< -18. ) {*angle1 = -20.8 + ( *angle1 -(-20.))/(-18.5 - (-20.8));      break;}
        if ( -18. <= *angle1 && *angle1< -16. ) {*angle1 = -18.5 + ( *angle1 -(-18.))/(-16.2 - (-18.5));      break;}
        if ( -16. <= *angle1 && *angle1< -14. ) {*angle1 = -16.2 + ( *angle1 -(-16.))/(-14.4 - (-16.2));      break;}
        if ( -14. <= *angle1 && *angle1< -12. ) {*angle1 = -14.4 + ( *angle1 -(-14.))/(-12.7 - (-14.4));      break;}
        if ( -12. <= *angle1 && *angle1< -10. ) {*angle1 = -12.7 + ( *angle1 -(-12.))/(-10.5 - (-12.7));      break;}
        if ( -10. <= *angle1 && *angle1< -8. ) {*angle1 = -10.5 + ( *angle1 -(-10.))/(-8.3 - (-10.5));      break;}

        if ( -8. <= *angle1 && *angle1< -6. ) {*angle1 = -8.3 + ( *angle1 -(-8.))/(-5.9 - (-8.3));      break;}
        if ( -6. <= *angle1 && *angle1< -4. ) {*angle1 = -5.9 + ( *angle1 -(-6.))/(-3.8 - (-5.9));      break;}
        if ( -4. <= *angle1 && *angle1< -2. ) {*angle1 = -3.8 + ( *angle1 -(-4.))/(-1.4 - (-3.8));      break;}
        if ( -2. <= *angle1 && *angle1< 0. ) {*angle1 = -1.4 + ( *angle1 -(-2.))/(1.1 - (-1.4));      break;}
        if ( 0. <= *angle1 && *angle1< 2. ) {*angle1 = 1.1 + ( *angle1 -0.)/(3.4 - 1.1);      break;}

        if ( 2. <= *angle1 && *angle1< 4. ) {*angle1 = 3.4 + ( *angle1 -2.)/(5.6 - 3.4);      break;}
        if ( 4. <= *angle1 && *angle1< 6. ) {*angle1 = 5.6 + ( *angle1 -4.)/(8.0 - 5.6);      break;}
        if ( 6. <= *angle1 && *angle1< 8. ) {*angle1 = 8.0 + ( *angle1 -6.)/(9.9 - 8.0);      break;}
        if ( 8. <= *angle1 && *angle1< 10. ) {*angle1 = 9.9 + ( *angle1 -8.)/(11.5 - 9.9);      break;}
        if ( 10. <= *angle1 && *angle1< 12. ) {*angle1 = 11.5 + ( *angle1 -10.)/(13.9 - 11.5);      break;}

        if ( 12. <= *angle1 && *angle1< 14. ) {*angle1 = 13.9 + ( *angle1 -10.)/(15.9 - 13.9);      break;}
        if ( 14. <= *angle1 && *angle1< 16. ) {*angle1 = 15.9 + ( *angle1 -10.)/(18.0 - 15.9);      break;}
        if ( 16. <= *angle1 && *angle1< 18. ) {*angle1 = 18.0 + ( *angle1 -10.)/(19.8 - 18.0);      break;}
        if ( 18. <= *angle1 && *angle1< 20. ) {*angle1 = 19.8 + ( *angle1 -10.)/(22.0 - 19.8);      break;}
    }
    

    //校正angle2
    for (int i = 0; i ==0 ; i++)
    {
        if ( -16. <= *angle2 && *angle2< -14. ) {*angle2 = -14.3 + ( *angle2 -(-16.))/(-12.5 - (-14.3));      break;}
        if ( -14. <= *angle2 && *angle2< -12. ) {*angle2 = -12.5 + ( *angle2 -(-14.))/(-10.0 - (-12.5));      break;}
        if ( -12. <= *angle2 && *angle2< -10. ) {*angle2 = -10.0 + ( *angle2 -(-12.))/(-7.3 - (-10.0));      break;}
        if ( -10. <= *angle2 && *angle2< -8. ) {*angle2 = -7.3 + ( *angle2 -(-10.))/(-6.0 - (-7.3));      break;}

        if ( -8. <= *angle2 && *angle2< -6. ) {*angle2 = -6.0 + ( *angle2 -(-8.))/(-3.3 - (-6.0));      break;}
        if ( -6. <= *angle2 && *angle2< -4. ) {*angle2 = -3.3 + ( *angle2 -(-6.))/(-1.3 - (-3.3));      break;}
        if ( -4. <= *angle2 && *angle2< -2. ) {*angle2 = -1.3 + ( *angle2 -(-4.))/(0.8 - (-1.3));      break;}
        if ( -2. <= *angle2 && *angle2< 0. ) {*angle2 = -0.8 + ( *angle2 -(-2.))/(2.9 - 0.8);      break;}
        if ( 0. <= *angle2 && *angle2< 2. ) {*angle2 = 2.9 + ( *angle2 -0.)/(6.1 - 2.9);      break;}

        if ( 2. <= *angle2 && *angle2< 4. ) {*angle2 = 6.1 + ( *angle2 -2.)/(7.1 - 6.1);      break;}
        if ( 4. <= *angle2 && *angle2< 6. ) {*angle2 = 7.1 + ( *angle2 -4.)/(9.6 - 7.1);      break;}
        if ( 6. <= *angle2 && *angle2< 8. ) {*angle2 = 9.6 + ( *angle2 -6.)/(11.7 - 9.6);      break;}
        if ( 8. <= *angle2 && *angle2< 10. ) {*angle2 = 11.7 + ( *angle2 -8.)/(13.7 - 11.7);      break;}
        if ( 10. <= *angle2 && *angle2< 12. ) {*angle2 = 13.7 + ( *angle2 -10.)/(15.6 - 13.7);      break;}

        if ( 12. <= *angle2 && *angle2< 14. ) {*angle2 = 15.6 + ( *angle2 -10.)/(17.9 - 15.6);      break;}
        if ( 14. <= *angle2 && *angle2< 16. ) {*angle2 = 17.9 + ( *angle2 -10.)/(19.9 - 17.9);      break;}
        if ( 16. <= *angle2 && *angle2< 18. ) {*angle2 = 19.9 + ( *angle2 -10.)/(22.4 - 19.9);      break;}
        if ( 18. <= *angle2 && *angle2< 20. ) {*angle2 = 22.4 + ( *angle2 -10.)/(23.7 - 22.4);      break;}
    }
    




}
void Sg92RTask(void)
{
    unsigned int time_500 = 500;
    unsigned int time_1000 = 1000;
    unsigned int time_1500 = 1500;
    S92RInit();
    TaskMsleep(time_500);
    double angle_engine1 = 0.0;
    double angle_engine2 = 0.0;
    double th = 0. * PI /180.0;             //th 为云台与墙面的夹角

    /*      根据串口的targetxyz 计算得出关节角  */
    while (1)
    {
        calcuAngle(goal_x ,goal_y  ,goal_z ,&angle_engine1,&angle_engine2);
        printf("angle1 = %f , angle2 = %f \n",angle_engine1 ,angle_engine2  );
        angle_adjust(&angle_engine1,&angle_engine2);
        //printf("angle1 = %f , angle2 = %f \n",angle_engine1 ,angle_engine2  );
        EngineTurnTh(angle_engine1,angle_engine2);
        TaskMsleep(time_1000);
    }
    
    
    /*          地面棋盘格2.5cm扫描
    for (int x_t=1;x_t<=5;x_t++)
    {
        for (int y_t=1;y_t<=8;y_t++)
        {
            calcuAngle(x_t*2.5,y_t*2.5,0,&angle_engine1,&angle_engine2);
            printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
            angle_adjust(&angle_engine1,&angle_engine2);
            EngineTurnTh(angle_engine1,angle_engine2);
            TaskMsleep(time);
        }
    }
    */
   /* 45°方向扫描
   for (int i = 1; i <=7;i++)
   {
        calcuAngle(i*2.5,i*2.5,0,&angle_engine1,&angle_engine2);
        printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
        EngineTurnTh(angle_engine1,angle_engine2);
        TaskMsleep(time);
   }
    */
   /* 90°方向扫描
   for (int i = 1; i <=7;i++)
   {
        calcuAngle(i*2.5,0,0,&angle_engine1,&angle_engine2);
        printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
        EngineTurnTh(angle_engine1,angle_engine2);
        TaskMsleep(time);
   }
    */
   /* 0°方向扫描
   for (int i = 1; i <=8;i++)
   {
        calcuAngle(0,i*2.5,0,&angle_engine1,&angle_engine2);
        printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
        EngineTurnTh(angle_engine1,angle_engine2);
        TaskMsleep(time);
   }
   */
    /*     前方棋盘格2.5cm扫描

    for (int z_t=-5;z_t<=6;z_t++)
    {
        for (int x_t=-3 ;x_t<=4 ;x_t++)        //1-8个 测试时保留4个节省时间 -3 3
        {
            calcuAngle(x_t*2.5 ,5.8 + 36  ,z_t*2.5 ,&angle_engine1,&angle_engine2);
            printf("angle1 = %f , angle2 = %f \n",angle_engine1 ,angle_engine2  );
            angle_adjust(&angle_engine1,&angle_engine2);
            //printf("angle1 = %f , angle2 = %f \n",angle_engine1 ,angle_engine2  );
            EngineTurnTh(angle_engine1,angle_engine2);
            TaskMsleep(time_1000);
        }
    }
     */

      /*     相机标定 9点循环
    for (int z_t=0;z_t<=2;z_t++)
    {
        
        for (int x_t=0;x_t<=2;x_t++)        
        {
            calcuAngle(x_t*2.5*3 -5,5.8 + 36.5,z_t*2.5*3 + 2.5,&angle_engine1,&angle_engine2);
            printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
            EngineTurnTh(angle_engine1,angle_engine2);
            TaskMsleep(time_1500);

            if (z_t==2 && x_t == 2) 
            {   z_t = 0;
                x_t = -1;
            }
        }
        
    }
     */
    /*     5°检测 
    for (int i=0;i<=15;i++)
    {
        for (int z_t=-5;z_t<=5;z_t++)
        {
            angle_engine1 = 0.;
            //angle_engine2 = 5.0*z_t;

            angle_engine2 = 180.*atan2_func(2.5*z_t,18+5.8)/PI;

            //calcuAngle(0,5.8 + 36.5,z_t*2.5*3 + 2.5,&angle_engine1,&angle_engine2);
            printf("i = %d  angle1 = %f , angle2 = %f \n",i,angle_engine1,angle_engine2);
            EngineTurnTh(0 ,angle_engine2 + 4.8 + i *0.1);
            TaskMsleep(time_1500);

            

            
        }
        if (i == 15) i = -1;
    
    }
    */
    /*    418mm处 2°检测 
    for (int i=0;i<=15;i++)
    {
        for (int z_t=0;z_t<=16;z_t++)
        {
            angle_engine1 = 0.;
            //angle_engine2 = 5.0*z_t;

            angle_engine2 = 2.0*z_t;

            //calcuAngle(0,5.8 + 36.5,z_t*2.5*3 + 2.5,&angle_engine1,&angle_engine2);
            printf("angle1 = %f \n",angle_engine2);
            EngineTurnTh(-2.*z_t + 0.4 ,2.9);
            TaskMsleep(time_1000);

            

            
        }
        if (i == 15) i = -1;
    
    }
    */
    /* 归于0位*/
    int i=1;

    while (1)
    {
        /*
        calcuAngle(0,5.8+36,0,&angle_engine1,&angle_engine2);
        printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
        EngineTurnTh(angle_engine1,angle_engine2);
        i++;
        TaskMsleep(time_1500);
        */
        //calcuAngle(0,100000000.0,0,&angle_engine1,&angle_engine2);
        //printf("angle1 = %f , angle2 = %f \n",angle_engine1,angle_engine2);
        //EngineTurnTh(angle_engine1,angle_engine2);
        //TaskMsleep(time_1500);
        /**/

        
        i = key_times;
        double th = -15 + i * 0.1;
        EngineTurnTh(1.1,th);
        printf("now th = %f \n" ,th);
        TaskMsleep(time_1000);
        EngineTurnTh(1.1,th -3.0);
        TaskMsleep(time_1000);
        /*   横向左20 到 右38
        EngineTurnTh(22.,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(19.8,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(18.,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(15.9,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(13.9,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(11.5,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(9.9,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(8.,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(5.6,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(3.4,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(1.1,2.9);
        TaskMsleep(time_1000);

        EngineTurnTh(-1.4,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-3.8,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-5.9,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-8.3,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-10.5,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-12.7,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-14.4,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-16.2,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-18.5,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-20.8,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-22.1,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-24.6,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-26.6,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-28.7,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-30.8,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-32.9,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-34.9,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-36.6,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(-38.7,2.9);
        TaskMsleep(time_1000);

        EngineTurnTh(-10.5,2.9);
        TaskMsleep(time_1500);
        */

        
       /*   纵向-16 到20°   
        EngineTurnTh(0.,-14.4);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,-12.5);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,-10.);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,-7.3);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,-6);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,-3.3);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,-1.3);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,0.8);
        TaskMsleep(time_1000);

        EngineTurnTh(0.,2.9);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,6.1);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,7.1);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,9.6);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,11.7);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,13.7);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,15.6);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,17.9);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,19.9);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,22.4);
        TaskMsleep(time_1000);
        EngineTurnTh(0.,23.7);
        TaskMsleep(time_1000);
        */
        /*
        EngineTurnTh(0.,0.);
        TaskMsleep(time_1500);
        EngineTurnTh(45.,0.-3.0);
        TaskMsleep(time_1500);
        EngineTurnTh(-45.,0.+3.0);
        TaskMsleep(time_1500);
        */
    }
    
    
    


}

void Sg92rSampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "Sg92RTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 堆栈大小为1024*5 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)Sg92RTask, NULL, &attr) == NULL) {
        printf("[GA12N205Task] Failed to create Hcsr04SampleTask!\n");
    }
}

APP_FEATURE_INIT(Sg92rSampleEntry);



#define UART_BUFF_SIZE 4096      //100
#define U_SLEEP_TIME   100000
//   Uart 读取3516传来的坐标
void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}


void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

static void UartTask(void)
{
    const char *data = "Hello OpenHarmony !!!\n";
    unsigned char buf_xyz[18] ={0x49,0x00,0x0D,0x11,0x80,0x00,0x00,0x00,0x00,0x00     ,0x00,0x00,0x00,0x00,0x00,0x00  ,0x00,0x4D};
    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE/4] = {0};

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    /*
    signed short fake_x = (signed short)(2.2*1000.0f);      //mm为单位
    signed short fake_y = (signed short)(2.2*1000.0f);
    signed short fake_z = (signed short)(2.2*1000.0f);
    buf_xyz[10] = (unsigned char)fake_x&0xff; 
    buf_xyz[11] = (unsigned char)(fake_x>>8)&0xff;
    buf_xyz[12] = (unsigned char)fake_y&0xff; 
    buf_xyz[13] = (unsigned char)(fake_y>>8)&0xff;
    buf_xyz[14] = (unsigned char)fake_z&0xff; 
    buf_xyz[15] = (unsigned char)(fake_z>>8)&0xff;
    buf_xyz[16] = CheckSum(&buf_xyz[1],15);
    */
    while (1) {
        // 通过UART1 发送数据 Send data through UART1

        //IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
        //IoTUartWrite(HI_UART_IDX_1, (unsigned char*)buf_xyz, 18);
        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, 50);
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
            //printf("Uart1 Read Data is: [ %d ] %s \r\n", count, uartReadBuff);
        }
        for(int i=0; i < len ; i++)
            {
                Cmd_GetPkt(uartReadBuff[i]); // 移植 每收到1字节数据都填入该函数，当抓取到有效的数据包就会回调进入 Cmd_RxUnpack(U8 *buf, U8 DLen) 函数处理
            }
        usleep(U_SLEEP_TIME/10);
        count++;
    }
}


void UartExampleEntry(void)
{
    osThreadAttr_t attr1 ;
    IoTWatchDogDisable();

    attr1.name = "UartTask1";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr1.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr1) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }

}

APP_FEATURE_INIT(UartExampleEntry);
