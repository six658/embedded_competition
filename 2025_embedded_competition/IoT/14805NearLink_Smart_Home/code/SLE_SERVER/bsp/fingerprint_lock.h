#ifndef _FINGERPRINT_LOCK
#define _FINGERPRINT_LOCK

#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "hal_bsp_pcf8574.h"
#include "bsp_init.h"
#include "app_init.h"
#include "osal_task.h"

// 录入指纹信息
extern uint8_t cmd_input[12];
extern uint8_t cmd_generate1[13];
extern uint8_t cmd_generate2[13];
extern uint8_t cmd_merge[12];
extern uint8_t cmd_library[15];
extern uint8_t cmd_compare[];

void myfinger_main_task(void);

// 指纹锁的状态选择
void myfinger_mode_select(void);

// 根据录入或测试模式进行操作1 先录入指纹，再对比指纹
void myfinger_recv_task(void);

extern osMutexId_t Mutex_ID;// 定义互斥锁 ID

#endif