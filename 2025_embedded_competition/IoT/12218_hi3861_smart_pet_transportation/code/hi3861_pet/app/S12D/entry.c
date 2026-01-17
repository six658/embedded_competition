
#include "stdio.h"

#include "cmsis_os2.h"

#include "ohos_init.h"

#include "suv.h"

static void suvtask(void *arg)
{
    (void)arg;
    while(1)
    {
        suvLevel();
        osDelay(100);
    }
}


static void SuvEntry(void)
{
    osThreadAttr_t attr;
    attr.name="suvtask";
    attr.stack_size=4096;
    attr.priority = osPriorityBelowNormal;

    if(osThreadNew(suvtask,NULL,&attr) == NULL)
    {
        printf("creat oxygentask fail!\n");
    }
}

SYS_RUN(SuvEntry);