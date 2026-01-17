/*
 * @Author: GXU 阿巴巴
 * @Date: 2025-05-24 18:25:55
 * @brief: 
 * @LastEditTime: 2025-07-09 18:23:30
 * @FilePath: \hi3861\src\vendor\pzkj\pz_hi3861\demo\smart_glasses\application\UDP_Task.h
 */
/*
 * @Author: GXU 阿巴巴
 * @Date: 2025-05-04 19:05:25
 * @brief: 
 * @LastEditTime: 2025-05-24 15:04:23
 * @FilePath: \hi3861\src\vendor\pzkj\pz_hi3861\demo\smart_glasses\application\UDP_Task.h
 */
#ifndef _UDP_TASK_H_
#define _UDP_TASK_H_

#include <stdio.h>
#include <unistd.h>

#include "My_board.h"
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "drv_wifi.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"

void UDP_Task_run(void);

#endif /* _UDP_TASK_H_ */