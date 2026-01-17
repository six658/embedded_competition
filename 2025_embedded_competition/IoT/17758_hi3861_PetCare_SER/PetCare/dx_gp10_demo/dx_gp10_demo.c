#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "dx_gp10_hello.h"

static void *gpsTask(const char *arg) {
    (void)arg;
    dx_gp10_uart_init();
    char buf[128];
    double lat = 0, lon = 0;
    while (1) {
        if (dx_gp10_read_line(buf, sizeof(buf)) > 0) {
            if (strncmp(buf, "$GPGGA", 6) == 0) {
                dx_gp10_parse_gpgga(buf, &lat, &lon);
                printf("GPS: lat=%.6f, lon=%.6f\n", lat, lon);
            }
        }
        usleep(100000);
    }
    return NULL;
}

static void GpsDemo(void) {
    osThreadAttr_t attr;
    attr.name = "gpsTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;
    if (osThreadNew(gpsTask, NULL, &attr) == NULL) {
        printf("[GpsDemo] Failed to create gpsTask!\n");
    }
    printf("[GpsDemo] Succ to create gpsTask!\n");
}

SYS_RUN(GpsDemo);