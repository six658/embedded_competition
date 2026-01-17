// #include <stdio.h>
// #include <unistd.h>
// #include <hi_types_base.h>
// #include <hi_io.h>
// #include <hi_early_debug.h>
// #include <hi_gpio.h>
// #include <hi_task.h>

// #include "ohos_init.h"
// #include "cmsis_os2.h"
// #include "hi_wifi_api.h"
// #include "lwip/ip_addr.h"
// #include "lwip/netifapi.h"
// #include "lwip/sockets.h"
// #include "configwifi.h"

// void *wifi_config_thread(const char *arg)
// {
//     arg = arg;
//     printf("主机WiFi已开启\r\n");
//     wifi_start_softap();

//     osThreadExit();
//     return NULL;
// }

// void wifi_config_entry(void)
// {
//     osThreadAttr_t attr;

//     attr.name = "wifi_config_thread";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = 4096;
//     attr.priority = 36;

//     if (osThreadNew((osThreadFunc_t)wifi_config_thread, NULL, &attr) == NULL) {
//         printf("[LedExample] Falied to create LedTask!\n");
//     }
// }


// SYS_RUN(wifi_config_entry);

