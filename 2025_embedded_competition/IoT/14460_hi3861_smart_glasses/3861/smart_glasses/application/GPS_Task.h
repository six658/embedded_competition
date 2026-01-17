#ifndef _GPS_TASK_H_    
#define _GPS_TASK_H_

#include "My_board.h"
#include "drv_uart1.h"

extern osMessageQueueId_t GPS_Queue_ID; // 消息队列的ID

void GPS_Task_run(void);

#endif /* _GPS_TASK_H_ */