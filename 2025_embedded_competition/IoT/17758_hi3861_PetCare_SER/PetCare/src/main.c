#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_watchdog.h"
#include "30205.h"
//#include "delay.h"

void mdelay(int32_t ms)
{
    usleep(ms * 1000);
}
// 温度传感器应用程序入口
void Temperature_Demo(void)
{
    // 初始化温度传感器
    max_init();
    printf("MAX30205温度传感器初始化完成\r\n");
    
    while (1) {
        // 获取温度值
        double temp = GetTemperature();
        
        // 打印温度值
        printf("当前温度: %.2f °C\r\n", temp);
        
        // 延时1秒
        mdelay(1000);
    }
}

// 应用程序入口
static void TemperatureDemo(void)
{
    // 关闭看门狗，防止程序运行时被复位
    IoTWatchDogDisable();
    
    // 创建温度传感器任务
    osThreadAttr_t attr;
    attr.name = "Temperature_Demo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = 25;
    
    if (osThreadNew((osThreadFunc_t)Temperature_Demo, NULL, &attr) == NULL) {
        printf("创建Temperature_Demo线程失败!\r\n");
    }
}

// 应用程序初始化
SYS_RUN(TemperatureDemo); 