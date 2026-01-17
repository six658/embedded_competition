/*
 * @Author:
 * @Date: 2025-05-04 19:30:10
 * @brief: 语言接收任务 接收语音指令 发送语言发声指令
 * @LastEditTime: 2025-07-10 09:54:23
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\application\Voice_Task.c
 */

#include "Voice_Task.h"
#include "GPS_Task.h"//引入GPS消息队列的ID导出
#include "Distance_Task.h"

osThreadId_t Voice_Task_ID=0;

 void Voice_Task(void)
 {    
    
    uart2_init(9600);
    
    uint8_t rx2_data[100]={0};
    uint8_t tx2_data[100]={0xff,0x01,0xa0,0x14};
    int len=0;
    uint8_t frame_header[4]={0x00,0x00,0x00,0x00};
    uint8_t GPS_data[8]={0};
    printf("voice task start!\r\n");
    while (1)
    {
        len=uart2_read_data(rx2_data,100);
        if (len>0)
        {
            if (rx2_data[0]==0xff&&rx2_data[1]==0x01&&rx2_data[2]==0x02)
            {
                frame_header[0]="0xff";
                frame_header[1]="0x02";
                osMessageQueueGet(GPS_Queue_ID, &GPS_data, 0, 0); // 获取GPS数据
                sprintf(tx2_data, "%s%s", frame_header, GPS_data);
                uart2_send_data(tx2_data,len); // 发送语音指令到发声模块
            }
            if (rx2_data[0]==0xff&&rx2_data[1]==0x01&&rx2_data[2]==0x03)
            {
                uint8_t distance_data={0x00};
                if (distance==0)
                {
                    distance_data="0xff";
                    frame_header[0]="0xff";
                    frame_header[1]="0x02";
                    sprintf(tx2_data, "%s%s", frame_header, &distance_data);
                    uart2_send_data(tx2_data,len); // 发送语音指令到发声模块
                }
                else
                {
                    frame_header[0]="0xff";
                    frame_header[1]="0x02";
                    sprintf(tx2_data, "%s%s", frame_header, &distance_data);
                    uart2_send_data(tx2_data,len); // 发送语音指令到发声模块
                }
            }
            

        }
        delay_ms(500);
    }
 }
 
/**
 * @description: 启动语音识别与播报任务
 * @param 
 * @brief 
 * @return 
 */
void Voice_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "Voice_Task";              // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级:wq

    Voice_Task_ID = osThreadNew((osThreadFunc_t)Voice_Task, NULL, &taskOptions); // 创建任务1
    if (Voice_Task_ID != NULL) 
    {
        printf("ID = %d, Create Voice_Task is OK!\r\n", Voice_Task);
    }
}

 