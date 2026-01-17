#ifndef WIFI_CONNECT_H
#define WIFI_CONNECT_H

// 由于提示检测到 #include 错误，假设更新 includePath 后文件路径需要调整，
// 若实际项目中 "lwip/netifapi.h" 所在目录有变化，需修改此处路径。

#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "stdlib.h"
#include "uart.h"
#include "lwip/nettool/misc.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"

#define CONFIG_WIFI_SSID "abc"       // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "12345678" // 要连接的WiFi 热点密码

errcode_t wifi_connect(char *ssid, char *psk);

#endif