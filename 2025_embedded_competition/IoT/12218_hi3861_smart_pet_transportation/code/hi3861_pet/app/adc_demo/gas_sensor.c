#include <stdio.h>  // 标准输入输出
#include <unistd.h> // POSIX标准接口

#include "ohos_init.h" // 用于初始化服务(services)和功能(features)
#include "cmsis_os2.h" // CMSIS-RTOS API V2

#include "iot_gpio.h" // OpenHarmony HAL：IoT硬件设备操作接口-GPIO
#include "hi_io.h"    // 海思 Pegasus SDK：IoT硬件设备操作接口-IO
#include "hi_adc.h"   // 海思 Pegasus SDK：IoT硬件设备操作接口-ADC

// 定义一个宏，用于标识ADC5通道（MQ-2可燃气体传感器）
#define GAS_SENSOR_CHAN_NAME HI_ADC_CHANNEL_5

// 将ADC值转换为电压值
static float ConvertToVoltage(unsigned short data)
{
    return (float)data * 1.8 * 4 / 4096;
}

// 主线程函数 
static void ADCGasTask(void *arg)
{
    (void)arg;

    // 工作循环，每隔100ms获取一次ADC5通道的值
    while (1)
    {
        // 用于接收MQ-2可燃气体传感器的值
        unsigned short data = 0;

        // 读取ADC5通道的值
        if (hi_adc_read(GAS_SENSOR_CHAN_NAME, &data, HI_ADC_EQU_MODEL_4,
                        HI_ADC_CUR_BAIS_DEFAULT, 0) == HI_ERR_SUCCESS)
        {
            // 空气中可燃气体（或烟雾）浓度增加 -> 燃气传感器的电阻值降低 -> ADC通道的电压增大
            // 转换为电压值
            float Vx = ConvertToVoltage(data);

            float gasSensorResistance = 5 / Vx - 1;

            // 日志输出ADC值、电压值、电阻值
            printf("ADC_VALUE=%d, Voltage=%f, Resistance=%f\n", data, Vx, gasSensorResistance);
        }

        // 等待100ms
        osDelay(10);
    }
}

// 入口函数
static void ADCGasDemo(void)
{
    // 定义线程属性
    osThreadAttr_t attr;
    attr.name = "ADCGasTask";
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;

    // 创建线程(并将其加入活跃线程组中)
    if (osThreadNew(ADCGasTask, NULL, &attr) == NULL)
    {
        printf("[%s] Falied to create ADCGasTask!\n", __func__);
    }
}

// 运行入口函数
APP_FEATURE_INIT(ADCGasDemo);
