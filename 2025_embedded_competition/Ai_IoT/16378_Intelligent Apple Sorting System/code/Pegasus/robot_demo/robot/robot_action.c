#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

#include "robot_action.h"

// #define GPIO2 2
#define GPIO6 6 // 机械爪子
#define GPIO7 7 // 机械臂头部
#define GPIO9 9 // 机械臂颈部
#define GPIO10 10  // 机械臂躯干


#define GPIO8 8  //机械臂尾巴
#define GPIO11 11 //底座云台

#define COUNT 10
//500μs对应舵机的0度，2500μs对应舵机的180度，因此每个度的变动大约需要（2500 - 500）μs / 180 = 11.11μs。

void set_angle(unsigned int duty, int gpio)
{
    unsigned int time = 20000;

    if (GPIO6 == gpio)
    {     
        IoTGpioSetDir(GPIO6, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(GPIO6, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO6, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
        //  printf("\n this is 6 \n");
    }
    if (GPIO7 == gpio)
    {
        IoTGpioSetDir(GPIO7, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(GPIO7, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO7, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
        // printf("\n this is 7 \n");

    }
    if (GPIO9 == gpio)
    {
        IoTGpioSetDir(GPIO9, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(GPIO9, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO9, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
        // printf("\n this is 9 \n");
        
    }
    if (GPIO10 == gpio)
    {
        IoTGpioSetDir(GPIO10, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(GPIO10, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO10, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
        // printf("\n this is 10 \n");
    }
    if (GPIO8 == gpio)
    {
        IoTGpioSetDir(GPIO8, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(GPIO8, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO8, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
        // printf("\n this is 8 \n");
    }
    if (GPIO11 == gpio)
    {
        IoTGpioSetDir(GPIO11, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(GPIO11, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO11, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
        // printf("\n this is 11 \n");
    }
}
/* Turn 45 degrees to the left of the steering gear
1、依据角度与脉冲的关系，设置高电平时间为1000微秒
2、不断地发送信号，控制舵机向左旋转45度
*/
void engine_turn_left_5(int gpio)
{
    unsigned int angle = 1330;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_10(int gpio)
{
    unsigned int angle = 1389;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_15(int gpio)
{
    unsigned int angle = 1334;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_20(int gpio)
{
    unsigned int angle = 1278;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_left_30(int gpio)
{
    unsigned int angle = 1167;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_35(int gpio)
{
    unsigned int angle = 1110;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_38(int gpio)
{
    unsigned int angle = 1080;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}


void engine_turn_left_40(int gpio)
{
    unsigned int angle = 1055;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_left_45(int gpio)
{
    unsigned int angle = 1000;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}


void engine_turn_left_50(int gpio)
{
    unsigned int angle = 945;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_left_55(int gpio)
{
    unsigned int angle = 889;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_60(int gpio)
{
    unsigned int angle = 834;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_left_65(int gpio)
{
    unsigned int angle = 778;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_70(int gpio)
{
    unsigned int angle = 723;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_75(int gpio)
{
    unsigned int angle = 667;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_80(int gpio)
{
    unsigned int angle = 612;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_left_85(int gpio)
{
    unsigned int angle = 557;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}


// custome
void percise_engine_turn_left_45(int gpio) 
{ 
    float angle = 1500.0; 
    float pulseIncrement = 500.0 / 128.0; // Calculate pulse increment for each step
    for (int i = 0; i < 128; i++) {
        set_angle((int)angle, gpio);
        osDelay(10); // Adjust the delay time as needed
        angle -= pulseIncrement; 
    }
}

/* Turn 90 degrees to the left of the steering gear
1、依据角度与脉冲的关系，设置高电平时间为500微秒
2、不断地发送信号，控制舵机向左旋转90度
*/
void engine_turn_left_90(int gpio)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
// custome
void percise_engine_turn_left_90(int gpio) 
{ 
    float angle = 1500.0; 
    float pulseIncrement = 1000.0 / 128.0; // Calculate pulse increment for each step
    for (int i = 0; i < 128; i++) {
        set_angle((int)angle, gpio);
        osDelay(10); // Adjust the delay time as needed
        angle -= pulseIncrement; 
    }
}

/* Turn 45 degrees to the right of the steering gear
1、依据角度与脉冲的关系，设置高电平时间为2000微秒
2、不断地发送信号，控制舵机向右旋转45度
*/


void engine_turn_right_5(int gpio)
{
    unsigned int angle = 1555;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_10(int gpio)
{
    unsigned int angle = 1610;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_15(int gpio)
{
    unsigned int angle = 1666;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_20(int gpio)
{
    unsigned int angle = 1722;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_right_25(int gpio)
{
    unsigned int angle = 1777;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_right_30(int gpio)
{
    unsigned int angle = 1833;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_35(int gpio)
{
    unsigned int angle = 1888;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_40(int gpio)
{
    unsigned int angle = 1935;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_45(int gpio)
{
    unsigned int angle = 2000;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_right_50(int gpio)
{
    unsigned int angle = 2055;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_55(int gpio)
{
    unsigned int angle = 2111;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_60(int gpio)
{
    unsigned int angle = 2166;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_right_65(int gpio)
{
    unsigned int angle = 2222;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}


void engine_turn_right_70(int gpio)
{
    unsigned int angle = 2277;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}

void engine_turn_right_75(int gpio)
{
    unsigned int angle = 2333;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_right_80(int gpio)
{
    unsigned int angle = 2386;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
void engine_turn_right_85(int gpio)
{
    unsigned int angle = 2444;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
// custome
void percise_engine_turn_right_45(int gpio) 
{ 
    float angle = 1500.0; 
    float pulseIncrement = 500.0 / 128.0; // Calculate pulse increment for each step
    for (int i = 0; i < 128; i++) {
        set_angle((int)angle, gpio);
        osDelay(10); // Adjust the delay time as needed
        angle += pulseIncrement; 
    }
}

/* Turn 90 degrees to the right of the steering gear
1、依据角度与脉冲的关系，设置高电平时间为2500微秒
2、不断地发送信号，控制舵机向右旋转90度
*/
void engine_turn_right_90(int gpio)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
         set_angle(angle, gpio);
    }
}
// custome
void percise_engine_turn_right_90(int gpio) 
{ 
    float angle = 1500.0; 
    float pulseIncrement = 1000.0 / 128.0; // Calculate pulse increment for each step
    for (int i = 0; i < 128; i++) {
        set_angle((int)angle, gpio);
        osDelay(10); // Adjust the delay time as needed
        angle += pulseIncrement; 
    }
}

/* The steering gear is centered
1、依据角度与脉冲的关系，设置高电平时间为1500微秒
2、不断地发送信号，控制舵机居中
*/
void regress_middle(int gpio)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}
// custome
void percise_regress_middle(int gpio) 
{ 
    float angle = 1500.0; 
    float pulseIncrement = 0.0 / 128.0; // Calculate pulse increment for each step
    for (int i = 0; i < 128; i++) {
        set_angle((int)angle, gpio);
        osDelay(10); // Adjust the delay time as needed
        angle += pulseIncrement; 
    }
}

// custome
// 向左旋转77.5度
void engine_turn_left_77_5(int gpio)
{
    unsigned int angle = 750;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}
// 向左旋转22.5度
void engine_turn_left_22_5(int gpio)
{
    unsigned int angle = 1250;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}

void engine_turn_left_25(int gpio)
{
    unsigned int angle = 1290;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}



void engine_turn_left_26(int gpio)
{
    unsigned int angle = 1302;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}
// 向右旋转22.5度
void engine_turn_right_22_5(int gpio)
{
    unsigned int angle = 1750;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}
// 向右旋转77.5度
void engine_turn_right_77_5(int gpio)
{
    unsigned int angle = 2250;
    for (int i = 0; i < COUNT; i++) {
        set_angle(angle, gpio);
    }
}
void resetAction()
{
    unsigned int time = 80;
    engine_turn_right_90(GPIO6);
    osDelay(time);
    regress_middle(GPIO8);
    osDelay(time);
    regress_middle(GPIO10);
    osDelay(time);
    regress_middle(GPIO9);
    osDelay(time);
    engine_turn_right_40(GPIO11);
    osDelay(time);
     engine_turn_right_40(GPIO11);
      osDelay(time);
   regress_middle(GPIO7);
    
    printf("\n Reset aready! \n");
   
}
void percise_resetAction()
{
    unsigned int time = 200;
    percise_regress_middle(GPIO6);
    osDelay(time);
    percise_regress_middle(GPIO8);
    osDelay(time);
    percise_regress_middle(GPIO10);
    osDelay(time);
    percise_regress_middle(GPIO9);
    osDelay(time);
    percise_regress_middle(GPIO11);
    osDelay(time);
    percise_regress_middle(GPIO7);
    osDelay(time);
    
    osDelay(time);
    printf("\n Reset aready! \n");
}
void resetAction2()
{
    unsigned int time = 50;
    osDelay(time);
    engine_turn_right_35(GPIO8);
    osDelay(time);
    engine_turn_right_85(GPIO7);
     osDelay(time);
      engine_turn_right_85(GPIO7);;
    osDelay(time);
    engine_turn_left_5(GPIO8);

  /*  osDelay(time);
    engine_turn_left_38(GPIO10);
    osDelay(time);
    engine_turn_left_38(GPIO10);
    osDelay(time);
    engine_turn_left_55(GPIO9);*/
    osDelay(100);
    // regress_middle(GPIO6);
    // osDelay(time);
    printf("\n Reset aready! \n");
}  

void resetAction3()
{
    unsigned int time = 50;
    osDelay(time);
    engine_turn_right_45(GPIO8);
    osDelay(time);
    engine_turn_right_45(GPIO8);
    osDelay(time);
    engine_turn_right_85(GPIO7);
     osDelay(time);
      engine_turn_right_85(GPIO7);
    osDelay(time);
    engine_turn_left_5(GPIO8);
    osDelay(time);
    engine_turn_left_5(GPIO8);
    osDelay(time);
    engine_turn_left_5(GPIO8);
    osDelay(time);
    engine_turn_left_5(GPIO8);
    osDelay(time);
    regress_middle(GPIO10);
    osDelay(time);
    regress_middle(GPIO10);
    osDelay(time);
    regress_middle(GPIO9);
    osDelay(100);
    // regress_middle(GPIO6);
    // osDelay(time);
    printf("\n Reset aready! \n");
}  

//
void ActionOne()
{
    unsigned int time = 200;

    engine_turn_left_90(GPIO6);//爪子张开90度
    osDelay(time);

    engine_turn_left_90(GPIO7);//机械臂头部向左旋转90度
    osDelay(time);

    engine_turn_left_90(GPIO9);//机械臂颈部向左(下)旋转90度
    osDelay(time);

    // engine_turn_left_90(GPIO10);//机械臂躯干向下旋转90度
    // osDelay(time);

    engine_turn_left_45(GPIO10);//机械臂躯干向下旋转90度
    osDelay(time);

    // engine_turn_left_45(GPIO8);//机械臂尾巴向后45度
    // osDelay(time);

    engine_turn_right_45(GPIO8);//机械臂尾巴向前45度
    osDelay(time);

}
//机械臂热身动作
void ActionTwo()
{
    unsigned int time = 200;
    engine_turn_left_22_5(GPIO6);
    osDelay(time);
    engine_turn_left_45(GPIO6);
    osDelay(time);
    engine_turn_left_77_5(GPIO6);
    osDelay(time);
    engine_turn_left_90(GPIO6);
    osDelay(time);

}
//机械臂爪子动作
void ActionThree()
{
    unsigned int time = 200;
    regress_middle(GPIO6);
    osDelay(time);
    engine_turn_left_90(GPIO6);
    osDelay(time);
    regress_middle(GPIO6);
    osDelay(time);
    engine_turn_right_90(GPIO6);
    osDelay(time);
    printf("\n zhauazi tiaozheng!!! \n");
}
//Bad Action
void BadAction()
{
    unsigned int time = 200;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
    engine_turn_right_22_5(GPIO8);
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
    engine_turn_right_45(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_77_5(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
    regress_middle(GPIO6);
    osDelay(time);
    printf("\n zhuaqu!\n");   
    //向上
    engine_turn_left_22_5(GPIO8);
    osDelay(time);
    //旋转
    engine_turn_right_45(GPIO11);
    osDelay(time);
    engine_turn_right_90(GPIO11);
    osDelay(time);
    printf("\n dizongyuntaizhuandong!\n");  
    printf("\n xiangxia90du!\n");  
    //打开爪子将目标物体丢入指定的区域
    engine_turn_left_77_5(GPIO10);//向下
    osDelay(time);
    engine_turn_left_90(GPIO6);//丢弃
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
    engine_turn_left_22_5(GPIO8);//向上
    osDelay(time);
    //转回中间
    engine_turn_right_45(GPIO11);
    osDelay(time);
    regress_middle(GPIO11);
    osDelay(time);
    printf("\n Good Aplle End! \n");
}
//Bad2 Action
void BadAction2()
{
   unsigned int time = 60;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
    
    
   engine_turn_left_26(GPIO10);
    osDelay(time);
   
     
    engine_turn_right_50(GPIO8);
     osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
  
    
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction3();
    // 翻山
  
    engine_turn_right_45(GPIO10);
    osDelay(time);

    
    engine_turn_right_75(GPIO9);
    osDelay(time);
    //打开爪子将目标物体丢入指定的区域;
      regress_middle(GPIO7);
    osDelay(time);
    engine_turn_right_60(GPIO6);
    osDelay(time);
    resetAction();
    osDelay(time);
    printf("\n Good Aplle End! \n");
}
//Good Action
void GoodAction()
{
    unsigned int time = 200;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
    engine_turn_right_22_5(GPIO8);
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
    engine_turn_right_45(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_77_5(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
    regress_middle(GPIO6);
    osDelay(time);
    printf("\n zhuaqu!\n");   
    //向上
    engine_turn_left_22_5(GPIO8);
    osDelay(time);
    //旋转
    engine_turn_left_45(GPIO11);
    osDelay(time);
    engine_turn_left_90(GPIO11);
    osDelay(time);
    printf("\n dizongyuntaizhuandong!\n");  
    printf("\n xiangxia90du!\n");  
    //打开爪子将目标物体丢入指定的区域
    engine_turn_left_77_5(GPIO10);//向下
    osDelay(time);
    engine_turn_left_90(GPIO6);//丢弃
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
    engine_turn_left_22_5(GPIO8);//向上
    osDelay(time);
    //转回中间
    regress_middle(GPIO11);
    osDelay(time);
    printf("\n Good Aplle End! \n");
}
void GoodAction2()
{
    unsigned int time = 200;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
    engine_turn_right_22_5(GPIO8);
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
    engine_turn_right_45(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_77_5(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
    regress_middle(GPIO6);
    osDelay(time);
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    // 翻山
    engine_turn_right_45(GPIO10);
    osDelay(time);
    engine_turn_right_90(GPIO9);
    osDelay(time);
    //打开爪子将目标物体丢入指定的区域
    engine_turn_left_90(GPIO6);
    osDelay(time);
    resetAction();
    osDelay(time);
    printf("\n GoodA1 Aplle End! \n");
}


void HuangYuanShuaiBig()
{
     unsigned int time = 60;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
   engine_turn_left_26(GPIO10);
    osDelay(time);
    engine_turn_right_50(GPIO8);
     osDelay(time);
    engine_turn_right_50(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    osDelay(time);
    engine_turn_right_90(GPIO6);
    // 翻山
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_75(GPIO11);
     osDelay(time);
     engine_turn_right_90(GPIO6);
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
    engine_turn_left_50(GPIO9);
    osDelay(time);
    engine_turn_right_25(GPIO8);
     osDelay(100);
     osDelay(100);
    //打开爪子将目标物体丢入指定的区域
    engine_turn_right_40(GPIO6);
    osDelay(100);
    resetAction();
    osDelay(100);
    resetAction();
    osDelay(time);
    printf("\n HYBig Aplle End! \n");
    
}

void HuangYuanShuaiSmall()
{
     unsigned int time = 60;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
   engine_turn_left_26(GPIO10);
    osDelay(time);
    engine_turn_right_50(GPIO8);
     osDelay(time);
    engine_turn_right_50(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    // 翻山
    osDelay(time);
     engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO11);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
    engine_turn_left_45(GPIO10);
    osDelay(time);
  
    
   
    //打开爪子将目标物体丢入指定的区域
    engine_turn_left_45(GPIO9);
    osDelay(time);
    engine_turn_right_20(GPIO8);
    osDelay(100);
    osDelay(100);
     engine_turn_right_40(GPIO6);
    osDelay(100);
    osDelay(100);
    resetAction();
    osDelay(time);
     resetAction();
    osDelay(time);
    printf("\n HYSm Aplle End! \n");

   
    
}

void HongFuShiBig()
{
    unsigned int time = 60;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
   engine_turn_left_26(GPIO10);
    osDelay(time);
    engine_turn_right_50(GPIO8);
     osDelay(time);
    engine_turn_right_50(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    // 翻山
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_45(GPIO11);
    osDelay(time);
     engine_turn_right_90(GPIO6);
    osDelay(time);
    engine_turn_left_35(GPIO10);
    osDelay(time);
    engine_turn_left_60(GPIO9);
    osDelay(time);
    
    //打开爪子将目标物体丢入指定的区域
     engine_turn_right_5(GPIO8);
    osDelay(100);
    osDelay(100);
   engine_turn_right_40(GPIO6);
    osDelay(100);
    osDelay(100);
    resetAction();
    osDelay(time);
     resetAction();
    osDelay(time);
    printf("\n FuShiBig Aplle End! \n");
    
}


void HongFuShiSmall()
{
   /* unsigned int time = 60;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
   engine_turn_left_26(GPIO10);
    osDelay(time);
    engine_turn_right_50(GPIO8);
     osDelay(time);
    engine_turn_right_50(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    // 翻山
    osDelay(time);
     engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_45(GPIO11);
    osDelay(time);
     engine_turn_right_90(GPIO6);
    osDelay(time);
     engine_turn_right_45(GPIO10);
    osDelay(time);
    engine_turn_right_70(GPIO9);
    osDelay(time);
    //打开爪子将目标物体丢入指定的区域
    engine_turn_right_70(GPIO9);
    osDelay(time);
     engine_turn_left_25(GPIO8);
    osDelay(time);
    engine_turn_right_40(GPIO6);
    osDelay(time);
    resetAction();
    osDelay(time);
    resetAction();
    osDelay(time);
    printf("\n FuShiBig Aplle End! \n");
    osDelay(100);



    GuoGuangSmall();*/


    // 翻山
    /*osDelay(time);
    engine_turn_left_65(GPIO11);
    osDelay(time);
     engine_turn_right_90(GPIO6);
    osDelay(time);
    engine_turn_right_45(GPIO10);
    osDelay(time);
    engine_turn_right_70(GPIO9);
    osDelay(time);
    //打开爪子将目标物体丢入指定的区域
    engine_turn_right_70(GPIO9);
    osDelay(time);
    engine_turn_left_25(GPIO8);
    osDelay(100);
    osDelay(300);
    engine_turn_right_45(GPIO6);
    osDelay(100);
    osDelay(300);
    resetAction();
    osDelay(time);
     resetAction();
    osDelay(time);
    printf("\n FUShiSm Aplle End! \n");*/
    BadAction2();
    
}

void GuoGuangBig()
{
      unsigned int time = 60;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
  engine_turn_left_26(GPIO10);
    osDelay(time);
    engine_turn_right_50(GPIO8);
     osDelay(time);
    engine_turn_right_50(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    osDelay(time);
    // 翻山
    osDelay(time);
     engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_right_5(GPIO11);
    osDelay(time);
    osDelay(time);
     engine_turn_right_90(GPIO6);
    osDelay(time);
    osDelay(time);
    engine_turn_right_30(GPIO10);
    osDelay(time);
    engine_turn_right_70(GPIO9);
    osDelay(time);
  
    //打开爪子将目标物体丢入指定的区域
    engine_turn_right_70(GPIO9);
    osDelay(time);
     
    engine_turn_left_25(GPIO8);
    osDelay(100);
    osDelay(100);
    engine_turn_right_40(GPIO6);
    osDelay(100);
    osDelay(100);
    resetAction();
    osDelay(time);
     resetAction();
    osDelay(time);
    printf("\n GupGuangBig Aplle End! \n");
    
}

void GuoGuangSmall()
{
    unsigned int time = 50;
    //旋转头部
    // engine_turn_right_90(GPIO7);
    // osDelay(time); 
    printf("\n xuanzhuantoubu!\n");
    //打开爪子
    engine_turn_left_90(GPIO6);
    osDelay(time);
    printf("\n dakaizhuazi!\n");   
    //向下
   engine_turn_left_26(GPIO10);
    osDelay(time);
    engine_turn_right_50(GPIO8);
     osDelay(time);
    engine_turn_right_50(GPIO8);
    osDelay(time);

    // engine_turn_left_77_5(GPIO10);
    // osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    printf("\n xiangxia!\n");
    //抓取
    engine_turn_left_45(GPIO6);
    osDelay(time);
   engine_turn_right_90(GPIO6);
    osDelay(time);
   
    printf("\n zhuaqu!\n");   
    //向上 其实是复位
    resetAction2();
    osDelay(time);
    // 翻山
    osDelay(time);
     engine_turn_left_10(GPIO10);
    osDelay(time);
    engine_turn_left_10(GPIO10);
    osDelay(time);
  engine_turn_left_5(GPIO11);
    osDelay(time);
     engine_turn_right_90(GPIO6);
    osDelay(time);
    engine_turn_right_45(GPIO10);
    osDelay(time);
    engine_turn_right_70(GPIO9);
    osDelay(time);
    //打开爪子将目标物体丢入指定的区域
    engine_turn_right_70(GPIO9);
    osDelay(time);
     engine_turn_left_5(GPIO8);
      osDelay(100);
      osDelay(100);
     engine_turn_right_40(GPIO6);
    osDelay(100);
    osDelay(100);
    resetAction();
    osDelay(time);
     resetAction();
    osDelay(time);
    printf("\n GupGuangSmall Aplle End! \n");
    
}

void CombineAction_Good_Bad()
{
    for (int i = 0; i < 1; i++)
    {
        GoodAction();//左右摆动
        BadAction2();//翻山
    }
}
void CombineAction_Bad_Good()
{
    for (int i = 0; i < 1; i++)
    {
        BadAction2();
        GoodAction();
    }
}

/*
custome 机械臂动作调整
*/
void Action_robot_5()
{
    resetAction();
}
void Action_robot_6()
{
    unsigned int time = 200;
    regress_middle(GPIO6);
    osDelay(time);
    engine_turn_left_90(GPIO6);
    osDelay(time);
    regress_middle(GPIO6);
    osDelay(time);
    engine_turn_right_90(GPIO6);
    osDelay(time);
    regress_middle(GPIO6);
    osDelay(time);
    printf("\n 6 finish !\n");
} 
void Action_robot_7()
{
    unsigned int time = 200;
    regress_middle(GPIO7);
    osDelay(time);
    engine_turn_left_90(GPIO7);
    osDelay(time);
    regress_middle(GPIO7);
    osDelay(time);
    engine_turn_right_90(GPIO7);
    osDelay(time);
    regress_middle(GPIO7);
    osDelay(time);
    printf("\n 7 finish !\n");
}
void Action_robot_9()
{
    unsigned int time = 200;
    regress_middle(GPIO9);
    osDelay(time);
    engine_turn_left_90(GPIO9);
    osDelay(time);
    regress_middle(GPIO9);
    osDelay(time);
    engine_turn_right_90(GPIO9);
    osDelay(time);
    regress_middle(GPIO9);
    osDelay(time);
    printf("\n 9 finish !\n");
}
void Action_robot_10()
{
    unsigned int time = 200;
    regress_middle(GPIO10);
    osDelay(time);
    engine_turn_left_90(GPIO10);
    osDelay(time);
    regress_middle(GPIO9);
    osDelay(time);
    engine_turn_right_90(GPIO10);
    osDelay(time);
    regress_middle(GPIO10);
    osDelay(time);
    printf("\n 10 finish !\n");
}
void Action_robot_8()
{
    unsigned int time = 200;
    regress_middle(GPIO8);
    osDelay(time);
    engine_turn_left_90(GPIO8);
    osDelay(time);
    regress_middle(GPIO8);
    osDelay(time);
    engine_turn_right_90(GPIO8);
    osDelay(time);
    regress_middle(GPIO8);
    osDelay(time);
    printf("\n 8 finish !\n");
}
void Action_robot_11()
{
    unsigned int time = 200;
    regress_middle(GPIO11);
    osDelay(time);
    engine_turn_left_90(GPIO11);
    osDelay(time);
    regress_middle(GPIO11);
    osDelay(time);
    engine_turn_right_90(GPIO11);
    osDelay(time);
    regress_middle(GPIO11);
    osDelay(time);
    printf("\n 11 finish !\n");
}
