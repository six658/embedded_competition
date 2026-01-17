#include "soc_osal.h"
#include "common_def.h"
#include "timer.h"
#include "chip_core_irq.h"
#include "my_timer.h"

#define SAMPLE_INTERVAL_MS 1000
osal_timer g_timer = { 0 };
static void timing_sample_cb(unsigned long data)
{
     
    printf("it's timer!!!\r\n");
    osal_timer_start(&g_timer);
}
void init_g_timer()
{
    g_timer.handler = timing_sample_cb;
    g_timer.data = 0;
    g_timer.interval = SAMPLE_INTERVAL_MS;
    osal_timer_init(&g_timer);
    osal_timer_start(&g_timer);
}