
#include "stdio.h"

#include "cmsis_os2.h"

#include "ohos_init.h"

#include "oxygen.h"

static void oxygentask(void *arg)
{
    (void)arg;
    while(1)
    {
        GetOxygenLevel();
        osDelay(100);
    }
}


static void OxygenEntry(void)
{
    osThreadAttr_t attr;
    attr.name="oxygentask";
    attr.stack_size=4096;
    attr.priority = osPriorityBelowNormal;

    if(osThreadNew(oxygentask,NULL,&attr) == NULL)
    {
        printf("creat oxygentask fail!\n");
    }
}

SYS_RUN(OxygenEntry);