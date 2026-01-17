#include "sk9822_interface.h"
#include "soc_osal.h"
#include "spi.h"  // 假设使用 SPI 接口驱动 SK9822

// 定义 SK9822 灯带的像素数量
#define SK9822_PIXEL_COUNT 30

// 定义 SK9822 灯带的亮度寄存器
#define SK9822_BRIGHTNESS_REGISTER 0xE0

// 初始化 SK9822 灯带
void sk9822_init(void) {
    // 设置 SPI 引脚模式
    uapi_pin_set_mode(CONFIG_SPI_SCLK_PIN, PIN_MODE_SPI);
    uapi_pin_set_mode(CONFIG_SPI_MOSI_PIN, PIN_MODE_SPI);

    // 初始化 SPI
    spi_attr_t attr = {
       .baud_rate = 8000000,  // 8MHz
       .data_bits = SPI_DATA_BIT_8,
       .mode = SPI_MODE_0
    };
    uapi_spi_init(CONFIG_SPI_BUS, &attr);

    // 发送初始化数据
    uint8_t init_data[4] = {0x00, 0x00, 0x00, 0x00};
    uapi_spi_write(CONFIG_SPI_BUS, init_data, sizeof(init_data));
}

// 设置 SK9822 灯带亮度的函数
void sk9822_set_brightness(uint8_t brightness) {
    // 计算亮度值，SK9822 的亮度范围是 0-31
    uint8_t sk9822_brightness = brightness >> 3;

    // 构建亮度数据
    uint8_t brightness_data = SK9822_BRIGHTNESS_REGISTER | sk9822_brightness;

    // 发送亮度数据到所有像素
    uint8_t data[SK9822_PIXEL_COUNT * 4];
    for (int i = 0; i < SK9822_PIXEL_COUNT; i++) {
        data[i * 4] = brightness_data;
        data[i * 4 + 1] = 0x00;  // 蓝色
        data[i * 4 + 2] = 0x00;  // 绿色
        data[i * 4 + 3] = 0x00;  // 红色
    }

    // 发送数据到 SPI 总线
    uapi_spi_write(CONFIG_SPI_BUS, data, sizeof(data));

    // 发送结束数据
    uint8_t end_data[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    uapi_spi_write(CONFIG_SPI_BUS, end_data, sizeof(end_data));
}












文件名修