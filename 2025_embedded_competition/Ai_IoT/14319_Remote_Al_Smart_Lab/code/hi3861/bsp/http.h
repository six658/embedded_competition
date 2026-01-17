#ifndef BSP_HTTP_H
#define BSP_HTTP_H

#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "bsp_led.h"
#include "bsp_wifi.h"
#include "hi_stdlib.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "isp.h"
#include "mfrc522.h"
#include "los_task_pri.h"
#include <stdbool.h>

int http_server_get(const char *url, char *output_url, size_t output_size,char *file_data);
int http_client_get(const char *url,uint8_t *file_data);
int http_client_post(const char *server_ip, int port, const char *path, bool bool1, bool bool2) ;
#endif
