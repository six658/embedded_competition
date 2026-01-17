#ifndef CARMQTT_H
#define CARMQTT_H

#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include "sample_comm.h"
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/fcntl.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */


#define             MQTT_LOG_IS_SALOF

#define             MQTT_LOG_LEVEL                      MQTT_LOG_INFO_LEVEL   //MQTT_LOG_WARN_LEVEL MQTT_LOG_DEBUG_LEVEL

#ifdef MQTT_LOG_IS_SALOF
    #define         SALOF_USING_LOG                     (1U)
    #define         SALOF_USING_SALOF                   (1U)
    #define         SALOF_LOG_LEVEL                     MQTT_LOG_LEVEL
    #define         SALOF_OS                            SALOF_USING_LINUX
    #define         SALOF_USING_IDLE_HOOK               (0U)
    #define         SALOF_LOG_COLOR                     (1U)
    #define         SALOF_LOG_TS                        (0U)
    #define         SALOF_LOG_TAR                       (0U)
    #define         SALOF_BUFF_SIZE                     512
    #define         SALOF_FIFO_SIZE                     4096
    #define         SALOF_TASK_STACK_SIZE               1024
    #define         SALOF_TASK_TICK                     50
#endif

#define     MQTT_MAX_PACKET_ID                  (0xFFFF - 1)
#define     MQTT_TOPIC_LEN_MAX                  64
#define     MQTT_ACK_HANDLER_NUM_MAX            64
#define     MQTT_DEFAULT_BUF_SIZE               1024
#define     MQTT_DEFAULT_CMD_TIMEOUT            5000
#define     MQTT_MAX_CMD_TIMEOUT                20000
#define     MQTT_MIN_CMD_TIMEOUT                1000
#define     MQTT_KEEP_ALIVE_INTERVAL            50         // unit: second
#define     MQTT_VERSION                        4           // 4 is mqtt 3.1.1
#define     MQTT_RECONNECT_DEFAULT_DURATION     1000
#define     MQTT_THREAD_STACK_SIZE              2048
#define     MQTT_THREAD_PRIO                    5
#define     MQTT_THREAD_TICK                    50

void MQTT_Init(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif