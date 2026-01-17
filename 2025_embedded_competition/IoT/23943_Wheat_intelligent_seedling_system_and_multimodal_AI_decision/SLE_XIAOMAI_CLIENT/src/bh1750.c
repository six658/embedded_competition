#include "bh1750.h"

#define I2C_MASTER_ADDR  0x0               // 定义 I2C 主设备地址为 0x0

//函数 IIC GPIO初始化
static void i2c_init_pin(void)
{
    uapi_pin_set_mode(I2C1_SDA_GPIO, FUNC_GPIO_15_I2C1_SDA); // GPIO_15复用为I2C1_SDA
    uapi_pin_set_mode(I2C1_SCL_GPIO, FUNC_GPIO_16_I2C1_SCL); // GPIO_16复用为I2C1_SCL

    uint32_t baudrate = WIFI_IOT_I2C_BAUDRATE;                      //定义 I2C 总线的波特率，使用预定义的常量
    uint32_t hscode = I2C_MASTER_ADDR;                              //定义 I2C 主设备地址为 0x0
    //调用 I2C 主设备初始化函数，初始化 I2C 接口 1
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);      
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
    }
}

// 写命令初始化BH1750
static int InitBH1750(void)
{
    int ret;          // 定义返回值变量
    // 定义要发送的初始化命令数据，0x01 是 BH1750 的初始化命令
    uint8_t send_data[1] = { 0x01 };
    i2c_data_t data = {0};                // 定义 I2C 数据结构体，并初始化为 0
    data.send_buf = send_data;            //将发送数据的缓冲区指针赋值给 I2C 数据结构体
    data.send_len = 1;                    // 调用 I2C 主设备写函数，向 BH1750 传感器发送初始化命令
    ret = uapi_i2c_master_write(WIFI_IOT_I2C_IDX_1, BH1750_ADDR, &data);
    if (ret != 0) {
        printf("Error: I2C write ret = 0x%x! \r\n", ret);
        return -1;
    }
    return 0;
}

//启动BH1750
static int StartBH1750(void)
{
    int ret;
    uint8_t send_data[1] = { 0x10 };          // 定义要发送的启动命令数据，0x10 是 BH1750 的启动测量命令
    i2c_data_t data = {0};                    // 将发送数据的缓冲区指针赋值给 I2C 数据结构体
    data.send_buf = send_data;                // 将发送数据的长度赋值给 I2C 数据结构体
    data.send_len = 1;   
    ret = uapi_i2c_master_write(WIFI_IOT_I2C_IDX_1, BH1750_ADDR, &data);
    if (ret != 0) {
        printf("Error: I2C write ret = 0x%x! \r\n", ret);
        return -1;
    }
    return 0;
}

//初始化E53_IA1
int E53IA1Init(void)
{
    int ret;
    // 调用 GPIO 初始化函数，初始化 I2C 通信所需的 GPIO 引脚和 I2C 主设备
    i2c_init_pin();
    ret = InitBH1750();
    if (ret != 0) {
        printf("Init BH1750 failed!\r\n");
        return -1;
    }
    return 0;
}

// 测量光照强度; 参数: ReadData,光照强度数据
int BH1750ReadData(E53IA1Data *ReadData)
{
    int ret;
    ret = StartBH1750(); // 启动传感器采集数据
    if (ret != 0) {
        printf("Start BH1750 failed!\r\n");
        return -1;
    }
    osal_msleep(BH1750_READ_DELAY_US);
    uint8_t recv_data[BH1750_RECV_DATA_LEN] = { 0 };         // 定义用于存储从 BH1750 传感器接收数据的缓冲区
    i2c_data_t data2 = {0};
    data2.receive_buf = recv_data;
    data2.receive_len = BH1750_RECV_DATA_LEN;
    // 调用 I2C 主设备读函数，从 BH1750 传感器读取光照强度数据
    ret = uapi_i2c_master_read(WIFI_IOT_I2C_IDX_1, BH1750_ADDR, &data2); 
    if (ret != 0) {
        printf("Error reading BH1750 data!\r\n");
        return -1;
    }
    // 将从 BH1750 传感器读取的原始数据转换为光照强度值，并存储到结构体中
    ReadData->Lux = (float)(((recv_data[0] << 8) + recv_data[1]) / BH1750_COEFFICIENT_LUX);
    return 0;
}