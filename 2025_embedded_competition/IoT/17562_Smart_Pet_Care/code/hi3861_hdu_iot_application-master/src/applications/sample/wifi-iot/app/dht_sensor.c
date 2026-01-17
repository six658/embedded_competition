#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>

#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "hi_io.h"
#include "hi_time.h"
#include "dht_sensor.h"

// 配置使用的 GPIO 引脚
#define DHT_GPIO 5

// 微秒延时
#define DelayUs(us) hi_udelay(us)
#define DelayMs(ms) usleep((ms)*1000)

static void DHT_SetGpioOutput(void)
{
    IoTGpioInit(DHT_GPIO);
    hi_io_set_func(DHT_GPIO, HI_IO_FUNC_GPIO_5_GPIO);
    IoTGpioSetDir(DHT_GPIO, IOT_GPIO_DIR_OUT);
}

static void DHT_SetGpioInput(void)
{
    IoTGpioInit(DHT_GPIO);
    hi_io_set_func(DHT_GPIO, HI_IO_FUNC_GPIO_5_GPIO);
    IoTGpioSetDir(DHT_GPIO, IOT_GPIO_DIR_IN);
}

static int ReadDhtGpio(IotGpioValue *val)
{
    if (IoTGpioGetInputVal(DHT_GPIO, val) != 0) {
        printf("[DHT] GPIO read error\n");
        return -1;
    }
    return 0;
}

// DHT 初始化：上电等待稳定
void DHT_Init(void)
{
    DHT_SetGpioOutput();
    IoTGpioSetOutputVal(DHT_GPIO, IOT_GPIO_VALUE1); // 拉高
    DelayMs(1000); // 上电延迟
}

// 主机发送启动信号
static void DHT_StartSignal(void)
{
    DHT_SetGpioOutput();
    IoTGpioSetOutputVal(DHT_GPIO, IOT_GPIO_VALUE0); // 拉低
    DelayMs(25); // 最少 18ms
    IoTGpioSetOutputVal(DHT_GPIO, IOT_GPIO_VALUE1); // 拉高
    DelayUs(30); // 20~40us
    DHT_SetGpioInput(); // 准备读取
    DelayUs(10); // 等待传感器响应
}

// 严格等待 DHT 响应信号序列
static int DHT_WaitForResponse(void)
{
    IotGpioValue value;
    int retry = 0;

    // 等待低电平（响应开始）
    retry = 0;
    while (1) {
        ReadDhtGpio(&value);
        if (value == IOT_GPIO_VALUE0) break;
        DelayUs(1);
        if (++retry > 100) {
            printf("[DHT] No response (low)\n");
            return -1;
        }
    }

    // 等待高电平（响应中间）
    retry = 0;
    while (1) {
        ReadDhtGpio(&value);
        if (value == IOT_GPIO_VALUE1) break;
        DelayUs(1);
        if (++retry > 100) {
            printf("[DHT] No response (high)\n");
            return -1;
        }
    }

    // 等待低电平（开始传输数据）
    retry = 0;
    while (1) {
        ReadDhtGpio(&value);
        if (value == IOT_GPIO_VALUE0) break;
        DelayUs(1);
        if (++retry > 100) {
            printf("[DHT] No final sync (data phase)\n");
            return -1;
        }
    }

    return 0;
}

// 读取一个字节
static int DHT_ReadByte(uint8_t *data)
{
    uint8_t byte = 0;
    IotGpioValue value;

    for (int i = 0; i < 8; i++) {
        // 等待低电平结束，进入高电平
        int retry = 0;
        while (1) {
            ReadDhtGpio(&value);
            if (value == IOT_GPIO_VALUE1) break;
            DelayUs(1);
            if (++retry > 100) return -1;
        }

        DelayUs(30); // 采样时机

        ReadDhtGpio(&value);
        if (value == IOT_GPIO_VALUE1) {
            byte = (byte << 1) | 1;
            // 等待高电平结束
            retry = 0;
            while (value == IOT_GPIO_VALUE1) {
                ReadDhtGpio(&value);
                DelayUs(1);
                if (++retry > 100) break;
            }
        } else {
            byte <<= 1;
        }
    }

    *data = byte;
    return 0;
}

// 读取完整数据（温湿度 + 校验）
int DHT_Read(DHT_Data *data)
{
    uint8_t buf[5] = {0};

    DHT_StartSignal();

    if (DHT_WaitForResponse() != 0) {
        return -1;
    }

    // 读取5字节（40位）
    for (int i = 0; i < 5; i++) {
        if (DHT_ReadByte(&buf[i]) != 0) {
            printf("[DHT] Failed to read byte %d\n", i);
            return -1;
        }
    }

    // 校验
    uint8_t checksum = buf[0] + buf[1] + buf[2] + buf[3];
    if (checksum != buf[4]) {
        printf("[DHT] Checksum failed: %d != %d\n", checksum, buf[4]);
        return -1;
    }

    // 提取整数温湿度（DHT11）
    data->humidity = buf[0];      // buf[1] 为小数部分，DHT11 总是 0
    data->temperature = buf[2];   // buf[3] 为小数部分，DHT11 总是 0

    printf("[DHT Raw] %d %d %d %d %d (checksum = %d)\n",
           buf[0], buf[1], buf[2], buf[3], buf[4], checksum);
    printf("[DHT11] Temperature: %.1f°C, Humidity: %.1f%%\n",
           data->temperature, data->humidity);

    return 0;
}
