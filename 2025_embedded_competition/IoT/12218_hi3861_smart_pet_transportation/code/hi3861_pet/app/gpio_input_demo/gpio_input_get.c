#include <stdio.h>      // 标准输入输出
#include "ohos_init.h"  // 用于初始化服务(services)和功能(features)
#include "cmsis_os2.h"  // CMSIS-RTOS API V2

#include "iot_gpio.h"   // OpenHarmony HAL API：IoT硬件设备操作接口-GPIO
#include "hi_io.h"      // 海思Pegasus SDK API：IoT硬件设备操作接口-IO

// 定义GPIO引脚，尽量避免直接用数值
#define LED_GPIO 9
#define BUTTON_GPIO 5

// 主线程函数
static void GpioTask(void *arg)
{
    (void)arg;

    // 初始化GPIO模块
    IoTGpioInit(LED_GPIO);
    IoTGpioInit(BUTTON_GPIO);

    // Hi3861芯片外设接口多，引脚数量少，部分引脚有多个功能，需要设置引脚功能。
    // 设置GPIO9为GPIO功能。
    hi_io_set_func(LED_GPIO, HI_IO_FUNC_GPIO_9_GPIO);

    // 设置GPIO9为输出模式（引脚方向为输出）。
    IoTGpioSetDir(LED_GPIO, IOT_GPIO_DIR_OUT);

    // 设置GPIO5为GPIO功能。
    hi_io_set_func(BUTTON_GPIO, HI_IO_FUNC_GPIO_5_GPIO);

    // 设置GPIO5为输入模式（引脚方向为输入）。
    IoTGpioSetDir(BUTTON_GPIO, IOT_GPIO_DIR_IN);

    // 设置GPIO5为上拉模式（引脚上拉）。
    // 引脚上拉后，在按键没有被按下时，读取到的值为1高电平，在按键按下时，读取到的值为0低电平。
    //引脚上拉是一种电子电路设计技术，用于确保电路中的输入信号在没有外部输入时保持稳定状态，
    //通常为高电平（1）。这可以防止输入信号浮动或产生不确定的值。
    hi_io_set_pull(BUTTON_GPIO, HI_IO_PULL_UP);
    //设置引脚5为引脚上拉模式 在此模式中按键没有按下引脚5读入高电平 按一下引脚5读入低电平

    // 工作循环
    while (1)
    {
        // 获取GPIO5引脚的输入电平（1高电平，0低电平）。
        IotGpioValue value = IOT_GPIO_VALUE0;
        //设置变量value初始值为低电平

        //这个接口是得到目标引脚的值 这里是得到BUTTON_GPIO引脚5的值 并赋值给value
        //如果按了那么引脚5的值就是低电平 赋值给value就是低电平

        //1 引脚5设置位读取值 不按则引脚5接收到的信号是高电平 按一下引脚5接收到低电平信号 信号赋值给value
        //IoTGpioGetInputVal  get获得 获得引脚5的值放在value
        IoTGpioGetInputVal(BUTTON_GPIO, &value);

        // 设置GPIO9引脚的输出电平。
        // 输出低电平，点亮LED。输出高电平，熄灭LED。
        printf("Button value: %d\n", value);
        //将value的值传给引脚9 告诉他输出怎样的电平 引脚9通过条帽键连接的led灯 电平是led量或者熄灭
        IoTGpioSetOutputVal(LED_GPIO, value);//引脚9被设置成输出 这里IoTGpioSetOutputVal设置它的输出值

        // 每隔0.1秒读取一次GPIO5引脚的输入电平。单位是10ms。
        // 注意，如果不加osDelay，则会导致程序出现0x80000021错误。
        osDelay(10);
    }
}

// 入口函数
static void GpioEntry(void)
{
    // 定义线程属性
    osThreadAttr_t attr = {0};
    // 线程属性设置：设置线程名称
    attr.name = "GpioTask";
    // 线程属性设置：设置线程栈大小
    attr.stack_size = 4096;
    // 线程属性设置：设置线程优先级
    attr.priority = osPriorityNormal;

    // 创建线程
    if (osThreadNew(GpioTask, NULL, &attr) == NULL)
    {
        printf("[GpioDemo] Create GpioTask failed!\n");
    }
}

// 运行入口函数
// ohos_init.h 中定义的宏，让函数在系统启动时执行
SYS_RUN(GpioEntry);
