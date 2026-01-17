
#include "stdio.h"

#include "cmsis_os2.h"

#include "ohos_init.h"

#include "sound.h"

static void soundtask(void *arg)
{
    (void)arg;
    while(1)
    {
        GetSoundLevel();
        osDelay(100);
    }
}


static void SoundEntry(void)
{
    osThreadAttr_t attr;
    attr.name="soundtask";
    attr.stack_size=4096;
    attr.priority = osPriorityBelowNormal;

    if(osThreadNew(soundtask,NULL,&attr) == NULL)
    {
        printf("creat soundtask fail!\n");
    }
}

SYS_RUN(SoundEntry);