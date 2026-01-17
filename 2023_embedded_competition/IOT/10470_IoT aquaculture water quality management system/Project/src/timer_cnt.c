#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

uint32_t exec1, exec2;
unsigned int timer_cnt;
unsigned int timer_flag1;
unsigned int timer_flag2;
unsigned int timer_flag3;
uint32_t _cnt=0;
/***** 定时器1 回调函数 *****/
void Timer1_Callback(void *arg)
{    
    (void)arg;
    
    timer_cnt++;
    if(timer_cnt==10)
    {
        timer_cnt = 0;
        timer_flag1 = 1;
        
        _cnt +=1;
        if(_cnt%2 == 0)timer_flag2=1;
        if(_cnt%3 == 0)timer_flag3=1;
        printf("_cnt %d",_cnt);
    }
}

/***** 定时器创建 *****/
static void Timer_example(void)
{
    osTimerId_t id;
    uint32_t timerDelay;
    osStatus_t status;

    exec1 = 1U;
    id = osTimerNew(Timer1_Callback, osTimerPeriodic, &exec1, NULL);
    if (id != NULL)
    {

        // Hi3861 1U=10ms,100U=1S
        timerDelay = 10U;

        status = osTimerStart(id, timerDelay);
        if (status != osOK)
        {
            // Timer could not be started
        }
    }
}

APP_FEATURE_INIT(Timer_example);