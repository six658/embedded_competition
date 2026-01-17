#ifndef __public_h
#define __public_h

#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_uart.h"
#include "hi_uart.h"

#include <stdio.h>
#include <unistd.h>
#include <math.h>
#include <stdlib.h>

#include "iot_gpio_ex.h"
#include "iot_gpio.h"

#include "iot_watchdog.h"
#include "iot_errno.h"
#include "hi_i2c.h"
extern int car_mode11;
extern int c42_statre11;
extern int clearn_mode11;
// // extern int g_ligthStatus111;
typedef struct sharedata{
    int car_mode0;
    int c42_statre0;
    int clearn_mode;
    int clearn_zors;
    long long get_time_old;
    int audio_open;
}sharedata;
extern sharedata sharedadada;
extern osMutexId_t* mutex;


#endif