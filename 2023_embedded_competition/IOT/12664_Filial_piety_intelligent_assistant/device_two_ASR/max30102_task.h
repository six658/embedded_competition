#ifndef __MAX30102_TASK_H
#define __MAX30102_TASK_H



void OledDemo(void);
extern int assistant_client;//作为全局变量，存放连接服务器后的socket号
void max30102_measurement(void);
#endif


