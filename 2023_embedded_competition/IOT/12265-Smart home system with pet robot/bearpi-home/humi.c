#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "blue.h"

void HUMI_TASK(void)
{
// GpioInit(); //初始化GPIO
IoSetFunc(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_IO_FUNC_GPIO_12_GPIO);//设置GPIO_2的复用功能为普通GPIO
GpioSetDir(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_GPIO_DIR_OUT);//设置GPIO_2为输出模式

    while(1){
       if(HuM_state==10){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_12,1);//设置GPIO_2输出高电平点亮LED灯
       }else{
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_12,0);
       }
      //  printf("%d\r\n",Fan_state);
        osDelay(10);

    }




}