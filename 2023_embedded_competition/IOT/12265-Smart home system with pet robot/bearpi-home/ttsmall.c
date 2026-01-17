#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "blue.h"

void TTS_TASK(void)
{
GpioInit(); //初始化GPIO
IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);//设置GPIO_2的复用功能为普通GPIO
GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);//设置GPIO_2为输出模式

    while(1){
       if(Fan_state==1){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,1);//设置GPIO_2输出高电平点亮LED灯
       }else{
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,0);
       }
      //  printf("%d\r\n",Fan_state);
        osDelay(10);

    }




}

// static void MY_TASK(void)
// {

//     osThreadAttr_t attr;

//     attr.name = "TTS_TASK";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = 1024*4;
//     attr.priority = 25;

//     if (osThreadNew((osThreadFunc_t)TTS_TASK, NULL, &attr) == NULL)
//     {
//         printf("[ADCExample] Falied to creaE TTSTASK_Task!\n");
//     }
    
// }

// APP_FEATURE_INIT(MY_TASK);