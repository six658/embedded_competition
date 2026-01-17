#include "soil_moisture.h"


void adc_init(void)
{
    osal_printk("start adc sample test");
    uapi_adc_init(ADC_CLOCK_500KHZ);                    // 初始化ADC，设置ADC时钟为500KHZ
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);     // 启用ADC校准
}


// 定义ADC测试回调函数，用于处理扫描到的数据
    // 参数ch为ADC通道号
    // 参数buffer为存储ADC采样数据的缓冲区指针
    // 参数length为缓冲区中数据的长度，即buffer的长度
    // 参数next为一个布尔指针，用于指示是否进行下一次采样，这里未使用，不用管
void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
    // 标记next参数未使用，避免编译器警告
    UNUSED(next);
        if (ch == Q_SENSOR_CHAN_NAME)
    {
        // 跳过第一个无效值
        if (length <= 1)
        {
            osal_printk("[IRQ]channel: %d, no valid data\r\n", ch);
            return;
        }

        // 直接取第二个值
        uint32_t adc_value = buffer[1];

        //分别计算a和b
        int a = adc_value - AIR_READING;
        int b = WATER_READING - AIR_READING;

        // 将传感器读数转换为土壤湿度百分比
        float soil_moisture = ((float)a / b) * 100;

        // 确保土壤湿度百分比在0%到100%之间
        if (soil_moisture < 0) {
            soil_moisture = 0;
        } else if (soil_moisture > 100) {
            soil_moisture = 100;
        }

        char moisture_str[20];
        // 将浮点数土壤湿度转换为字符串
        sprintf(moisture_str, "%.2f", soil_moisture);

        // // 打印a和b的值
        // printf("a: %d, b: %d\r\n",a, b);
        printf("channel: %d, voltage: %dmv\r\n", ch, adc_value);
        printf("soil moisture: %s %%\r\n",  moisture_str);
    }

}

// 定义ADC任务函数
// 参数arg为传入的参数，这里未使用
void adc_task(void)
{
    // 打印启动ADC采样测试的信息

    // 定义ADC扫描配置结构体并初始化,一般不改动
    adc_scan_config_t config = {
        .type = 0,  // 扫描类型为0
        .freq = 1,  // 扫描频率为1
    };
    
    // 进入无限循环
    while (1)
    {
        // 启用ADC通道0的自动扫描功能，并指定扫描配置 和 回调函数!!!
        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_0, config, test_adc_callback);
        // 禁用ADC通道0的自动扫描功能
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_0);
        // 任务休眠指定的时间，时间间隔为ADC_AUTO_SAMPLE_TEST_TIMES毫秒
        osal_msleep(ADC_AUTO_SAMPLE_TEST_TIMES);
    }

}

     