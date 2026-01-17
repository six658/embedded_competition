/* DS18B20.c */
#include "DS18B20.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include <stdint.h>
#include <stdio.h>

// 精准软件延时（适配 Hi3861 指令周期）
static void SoftwareDelayUs(uint32_t us) {
    for (uint32_t i = 0; i < us * 10; i++) {
        __asm__ volatile ("nop");
    }
}

// 复位DS18B20并检测应答
static uint8_t DS18B20_Reset(void) {
    uint8_t presence = 1;
    WifiIotGpioValue val;

    GpioSetDir(DS18B20_GPIO, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(DS18B20_GPIO, 0);
    SoftwareDelayUs(480);  // 强制拉低480us

    GpioSetOutputVal(DS18B20_GPIO, 1);
    SoftwareDelayUs(60);   // 等待传感器应答

    GpioSetDir(DS18B20_GPIO, WIFI_IOT_GPIO_DIR_IN);
    if (GpioGetInputVal(DS18B20_GPIO, &val) == 0) {
        presence = val;
    }
    SoftwareDelayUs(420);  // 补足剩余时序
    return presence;
}

// 写1位数据
static void DS18B20_WriteBit(uint8_t bit) {
    GpioSetDir(DS18B20_GPIO, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(DS18B20_GPIO, 0);

    if (bit) {
        SoftwareDelayUs(15);  // 写1：拉低15us后释放
        GpioSetOutputVal(DS18B20_GPIO, 1);
        SoftwareDelayUs(58);  // 保持总线高电平至60us
    } else {
        SoftwareDelayUs(60);  // 写0：持续拉低60us
        GpioSetOutputVal(DS18B20_GPIO, 1);
        SoftwareDelayUs(2);   // 短暂恢复
    }
}

// 读1位数据
static uint8_t DS18B20_ReadBit(void) {
    uint8_t bit = 0;
    WifiIotGpioValue val;

    GpioSetDir(DS18B20_GPIO, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(DS18B20_GPIO, 0);
    SoftwareDelayUs(1);     // 拉低总线1us发读命令
    GpioSetOutputVal(DS18B20_GPIO, 1);
    GpioSetDir(DS18B20_GPIO, WIFI_IOT_GPIO_DIR_IN);

    SoftwareDelayUs(14);    // 等待传感器输出数据
    if (GpioGetInputVal(DS18B20_GPIO, &val) == 0) {
        bit = val;
    }
    SoftwareDelayUs(45);    // 等待总线恢复
    return bit;
}

// 写1字节数据
static void DS18B20_WriteByte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        DS18B20_WriteBit(byte & 0x01);
        byte >>= 1;
    }
}

// 读1字节数据
static uint8_t DS18B20_ReadByte(void) {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        byte >>= 1;
        if (DS18B20_ReadBit()) {
            byte |= 0x80;
        }
    }
    return byte;
}

// 初始化DS18B20
void DS18B20_Init(void) {
    GpioInit();
    IoSetFunc(DS18B20_GPIO, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);  // 设置为GPIO功能
    GpioSetDir(DS18B20_GPIO, WIFI_IOT_GPIO_DIR_OUT);          // 初始化为输出模式
    GpioSetOutputVal(DS18B20_GPIO, 1);                          // 初始上拉
}
// 获取温度（修复编译错误）
float DS18B20_GetTemp(void) {
    int16_t tempRaw = 0;
    float temperature = -127.0f;  // 错误标志值

    if (DS18B20_Reset() == 0) {   // 传感器存在检测
        DS18B20_WriteByte(0xCC);  // 跳过ROM
        DS18B20_WriteByte(0x44);  // 启动温度转换
        SoftwareDelayUs(750000);  // 等待转换完成（750ms）

        if (DS18B20_Reset() == 0) {
            DS18B20_WriteByte(0xCC);  // 跳过ROM
            DS18B20_WriteByte(0xBE);  // 读暂存器

            uint8_t tempL = DS18B20_ReadByte();
            uint8_t tempH = DS18B20_ReadByte();

            tempRaw = (tempH << 8) | tempL;
            
            // 修复：使用正确的类型比较（避免编译警告）
            if (tempRaw != -1 && tempRaw != 0) {  // 过滤无效值（全1或全0）
                if (tempRaw & 0x8000) {  // 负温度
                    tempRaw = ~tempRaw + 1;
                    temperature = - (float)tempRaw / 16.0f;
                } else {
                    temperature = (float)tempRaw / 16.0f;
                }
            }
        }
    }
    return temperature;
}
