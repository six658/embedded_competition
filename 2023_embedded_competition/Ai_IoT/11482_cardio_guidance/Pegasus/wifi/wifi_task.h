#ifndef _WIFI_TASK_H
#define _WIFI_TASK_H

#include <stdio.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "wifi_starter.h"
#include "wifi_connecter.h"
#include "udp_task.h"

void WifiConnectDemo(void);

void WifiHotspotDemo(void);

void WifiDemo(void);

void OnButtonPressed2(char *arg);

#endif