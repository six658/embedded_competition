#ifndef VOICE_TASK_H
#define VOICE_TASK_H

#include "My_board.h"
#include "drv_uart2.h"
#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "drv_wifi.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"
#include "Distance_Task.h"

void Voice_Task_run(void);

#endif /* VOICE_TASK_H */