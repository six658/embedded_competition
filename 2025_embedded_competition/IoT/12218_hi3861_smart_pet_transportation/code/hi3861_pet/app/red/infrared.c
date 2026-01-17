
#include <stdio.h>      // 标准输入输出
#include <unistd.h>     // POSIX标准接口

#include "ohos_init.h"  // 用于初始化服务(services)和功能(features)
#include "cmsis_os2.h"  // CMSIS-RTOS API V2

#include "iot_gpio.h"   // OpenHarmony HAL：IoT硬件设备操作接口-GPIO
#include "hi_io.h"      // 海思 Pegasus SDK：IoT硬件设备操作接口-IO
#include "hi_adc.h"     // 海思 Pegasus SDK：IoT硬件设备操作接口-ADC

// 定义一个宏，用于标识ADC5通道//即GPIO11
#define GAS_SENSOR_CHAN_NAME HI_ADC_CHANNEL_5

// 将ADC值转换为电压值
static float ConvertToVoltage(unsigned short data)
{
    return (float)data * 1.8 * 4 / 4096;
}


float infrared()
{

    unsigned short data = 0;

    // 读取ADC5通道的值
    if (hi_adc_read(GAS_SENSOR_CHAN_NAME, &data, HI_ADC_EQU_MODEL_4,
                    HI_ADC_CUR_BAIS_DEFAULT, 0) == HI_ERR_SUCCESS)
    {

        float Vx = ConvertToVoltage(data);


        float infraredSensorResistance = 5 / Vx - 1;

        // 日志输出ADC值、电阻值
        printf("ADC_VALUE = %d, infraredSensorResistance = %f\n", data, infraredSensorResistance);


        return infraredSensorResistance;
    }

    // 读取失败返回0
    return 0;
}
