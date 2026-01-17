#ifndef _MYUDP_WIFI_
#define _MYUDP_WIFI_

#include "lwip/nettool/misc.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"

#include "cmsis_os2.h"
#include "app_init.h"
#include "soc_osal.h"
#include "wifi_connect.h"



#define UDP_CLIENT_TASK_PRIO                  (osPriority_t)(13)
#define UDP_CLIENT_TASK_DURATION_MS           2000
#define UDP_CLIENT_TASK_STACK_SIZE            0x1000

#define CONFIG_WIFI_SSID            "chen"                              // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD             "123456789"                        // 要连接的WiFi 热点密码
#define CONFIG_SERVER_IP            "117.78.5.125"                     // 要连接的服务器IP
#define CONFIG_SERVER_PORT          1883                                // 要连接的服务器端口

#endif