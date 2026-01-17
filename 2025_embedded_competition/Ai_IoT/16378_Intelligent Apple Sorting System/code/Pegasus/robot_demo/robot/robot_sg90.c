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

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

#include "uart_ex.h"
#include "app_demo_iot.h"
#include "lwip_tcp_ex_server.h"

#include "robot_action.h"

#define TASK_STAK_SIZE    (1024*10)

/* 任务实现 */
int goodAppleCount;
int badAppleCount;//坏苹果
int huangAppleBigCount;//大黄元帅
int huangAppleSmallCount;//小黄元帅
int hongAppleBigCount;//大红富士
int hongAppleSmallCount;//小红富士
int guoAppleBigCount;//大国光
int guoAppleSmallCount;//小国光

void RobotTask(void* parame)
{
    (void)parame;
    unsigned int time = 200;
    //避免复位时出现意外状况，对复位2次
   
  
   
   // HuangYuanShuaiSmall();
    //osDelay(time);
    resetAction();
     osDelay(time);
   /* osDelay(time);
     HuangYuanShuaiBig();
     osDelay(time);
    resetAction();
    osDelay(time);
     HuangYuanShuaiSmall();
    osDelay(time);
    resetAction();
    osDelay(time);
     HongFuShiBig();
    osDelay(time);
    resetAction();
    osDelay(time);
     HongFuShiSmall();
     osDelay(time);
    resetAction();
    osDelay(time);
     GuoGuangBig();
     osDelay(time);
    resetAction();
    osDelay(time);
     GuoGuangSmall();
    osDelay(time);
    resetAction();
     BadAction2();
    osDelay(time);
    osDelay(time);*/
     resetAction();
    osDelay(time);
    // percise_resetAction();
    // percise_resetAction();
    // CombineAction_Bad_Good();
    // CombineAction_Good_Bad();
    while (1)
    {  
        if (uart_status == 0 && robotstatus == 0)
        {
            printf("\n now uart and robot is dead! \n");
            osDelay(time);
        }
        
        if (uart_status == 0 && robotstatus == 1)
        {
            printf("\n now Robot is ready! But uart is dead! \n");

        }
        if (uart_status == 1 && robotstatus == 1 && tankflag == 0)
        {
            printf("\n now Robot and uart is ready! But apple is invalid! \n");
            
        }
        // 舵机收到相关控制信号(uart已经在正常工作)进行一系列的动作 抓取好苹果
        if (tankflag == 1 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start HongFuShiSmall!!\n ");
            HongFuShiSmall();
        
            hongAppleSmallCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
            }

        }                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           
        // 舵机收到相关控制信号(uart已经在正常工作)进行一系列的动作 抓取坏苹果
        if (tankflag == 2 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start HongFuShiBig!!\n ");
            HongFuShiBig();
            
            hongAppleBigCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }



        if (tankflag == 3 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start GuoGuangSmall!!\n ");
            GuoGuangSmall();
            guoAppleSmallCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }


         if (tankflag == 4 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start guoAppleBigCount!!\n ");
           GuoGuangBig();
            guoAppleBigCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }

         if (tankflag == 5 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start HuangYuanShuaiSmall!!\n ");
           HuangYuanShuaiSmall();
            huangAppleSmallCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }

         if (tankflag == 6 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start  HuangYuanShuaiBig!!\n ");
             HuangYuanShuaiBig();
            huangAppleBigCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }

         if (tankflag == 7 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start Bad Apple!!\n ");
            BadAction2();
            badAppleCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }



             if (tankflag == 8 && uart_status == 1 && (robotstatus == 1 || Tcprobotstatus == 1))
        {
            printf("\n robot start guoAppleSmall!!\n ");
            GuoGuangSmall();
            guoAppleSmallCount++;
            if (robotstatus == 0)
            {
                resetAction();
                resetAction();
                // break;
            }
        }

    


        /*
        下面的代码主要是对机械臂的调整
        */
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot5 == 1)
       {
            /* 复位机械臂 */
            Action_robot_5();
            TcpRobot5 = 0;
       }
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot6 == 1)
       {
            /* 6号机械臂 */
            Action_robot_6();
            TcpRobot6 = 0;
       }
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot7 == 1)
       {
            /* 7号机械臂 */
             Action_robot_7();
             TcpRobot7 = 0;
       }
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot9 == 1)
       {
            /* 9号机械臂 */
             Action_robot_9();
             TcpRobot9 = 0;
       }
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot10 == 1)
       {
            /* 10号机械臂 */
             Action_robot_10();
             TcpRobot10 = 0;
       }
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot8 == 1)
       {
            /* 10号机械臂 */
             Action_robot_8();
             TcpRobot10 = 0;
       }
        if ((robotstatus == 1 || Tcprobotstatus == 1) && TcpRobot11 == 1)
       {
            /* 11号机械臂 */
            Action_robot_11();
            TcpRobot11 = 0;
       }
       
        printf("\n now robot detect is dead! \n");
        osDelay(time);
    }
    
}

static void RobotDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "RobotTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STAK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew(RobotTask, NULL, &attr) == NULL) {
        printf("[RobotDemo] Falied to create RobotTask!\n");
    }
}
APP_FEATURE_INIT(RobotDemo);
// SYS_RUN(RobotDemo);
