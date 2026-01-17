/*
 * @Author: GXU 阿巴巴
 * @Date: 2025-05-04 15:57:44
 * @brief: 基于hi3861的智能眼镜项目  OHOS主函数
 * @LastEditTime: 2025-07-09 21:32:54
 * @FilePath: \hi3861\src\vendor\pzkj\pz_hi3861\demo\smart_glasses\smart_glasses.c
 */

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "My_board.h"
#include "LED_Task.h"
#include "Key_Task.h"
#include "Distance_Task.h"
#include "GPS_Task.h"

/**
 * @description: 运行所有任务
 * @param {*}
 * @return {*}
 */
static void Start(void)
{
    printf("connect\r\n");
    
    GPS_Task_run();
    LED_Task_run();
    Key_Task_run();
    Distance_Task_run();
    UDP_Task_run();
    Voice_Task_run();
    
}
SYS_RUN(Start);
