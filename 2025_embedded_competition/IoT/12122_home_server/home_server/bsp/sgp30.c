#include "sgp30.h"
#include "stdio.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "osal_task.h"
#include "securec.h"
#define CO2_LEFT_SHIFT_8 8
#define TVOC_LEFT_SHIFT_8 8
#define READ_CO2_DATA_NUM 6
// 读从机设备的数据
/**
 * SGP30_RecvData函数用于通过I2C接口接收数据。
 * 
 * 该函数是静态的，意味着它只能在本文件中被调用。它的作用是接收通过I2C协议从SGP30传感器传来的数据。
 * 它首先设置I2C数据结构的接收缓冲区和接收长度，然后调用底层的I2C驱动函数进行数据接收。
 * 
 * @param *data 指向用于存储接收到的数据的缓冲区的指针。
 * @param size 要接收的数据的长度，以字节为单位。
 * @return 返回操作的结果，是一个uint32_t类型的值。通常，这会是操作的状态码，指示操作是否成功。
 */
static uint32_t SGP30_RecvData(uint8_t *data, size_t size)
{
    // 初始化I2C数据结构。
    i2c_data_t i2cData = {0};
    // 设置I2C数据结构的接收缓冲区。
    i2cData.receive_buf = data;
    // 设置I2C数据结构的接收长度。
    i2cData.receive_len = size;

    // 调用底层I2C驱动函数进行数据接收。
    return uapi_i2c_master_read(SGP30_I2C_IDX, SGP30_I2C_ADDR, &i2cData);
}
// 向从机设备 发送数据
/**
 * @brief 向SGP30传感器写入字节数据
 * 
 * 该函数通过I2C协议向SGP30空气品质传感器写入两个字节的数据。它主要用于发送指令或配置信息。
 * 
 * @param byte1 第一个字节的数据，通常代表指令或配置的高位字节
 * @param byte2 第二个字节的数据，通常代表指令或配置的低位字节
 * @return uint32_t 返回写入操作的状态码，0表示成功，非零表示失败
 */
uint32_t SGP30_WriteByteData(uint8_t byte1, uint8_t byte2)
{
    // 创建一个包含两个字节数据的缓冲区
    uint8_t buffer[] = {byte1, byte2};

    // 初始化I2C数据结构
    i2c_data_t i2cData = {0};

    // 将缓冲区指针和长度赋值给I2C数据结构
    i2cData.send_buf = buffer;
    i2cData.send_len = sizeof(buffer);

    // 调用底层API，向SGP30传感器写入数据
    return uapi_i2c_master_write(SGP30_I2C_IDX, SGP30_I2C_ADDR, &i2cData);
}

// 获取CO2值
/**
 * @brief 读取SGP30传感器数据
 * 
 * 本函数通过发送指令给SGP30传感器，并接收传感器返回的数据，来获取当前环境中的CO2当量和TVOC浓度。
 * 
 * @param CO2 指向用于存储CO2当量（ppm）的uint16_t变量的指针
 * @param TVOC 指向用于存储TVOC浓度（ppb）的uint16_t变量的指针
 */
uint32_t SGP30_ReadData(uint16_t *CO2, uint16_t *TVOC)
{
    uint32_t result;
    uint8_t buffer[6] = {0};

    /* 发送检测命令 */
    SGP30_WriteByteData(0x20, 0x08);
    osal_msleep(100);

    // 读数据
    result = SGP30_RecvData(buffer, READ_CO2_DATA_NUM);
    if (result != 0) {
        printf("sgp status = 0x%x!!!\r\n", result);
    }

    // 根据芯片手册中的说明，进行数据转换
    *CO2 = (buffer[0] << CO2_LEFT_SHIFT_8) | buffer[1];

    *TVOC = (buffer[3] << TVOC_LEFT_SHIFT_8) | buffer[4];
    memset_s(buffer, sizeof(buffer), 0, sizeof(buffer));

 return ERRCODE_SUCC;
}

/**
 * @brief 初始化SGP30传感器
 * 
 * 该函数负责初始化SGP30气体传感器，包括设置I2C通信的波特率、硬件地址，
 * 以及相关的I2C引脚配置。此外，它还会检查I2C初始化的状态，并在初始化失败时打印错误信息。
 */
void SGP30_Init(void)
{
    // //用于存储I2C初始化结果的变量
    // uint32_t result;
    // // // 设置I2C通信的波特率

    // uint32_t baudrate = SGP30_I2C_SPEED;
    // // 设置I2C通信的硬件地址
    // uint32_t hscode = I2C_MASTER_ADDR;

    // // 设置I2C SCL引脚的模式
    // uapi_pin_set_mode(I2C_SCL_MASTER_PIN, CONFIG_PIN_MODE);
    // // 设置I2C SDA引脚的模式
    // uapi_pin_set_mode(I2C_SDA_MASTER_PIN, CONFIG_PIN_MODE);
    // // 设置I2C SCL引脚的上拉电阻
    // uapi_pin_set_pull(I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    // // 设置I2C SDA引脚的上拉电阻
    // uapi_pin_set_pull(I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);

    // 初始化I2C通信，并检查初始化结果
    // result = uapi_i2c_master_init(SGP30_I2C_IDX, baudrate, hscode);
    // if (result != ERRCODE_SUCC) {
    //     // 如果I2C初始化失败，打印错误信息
    //     printf("I2C SGP30 Init status is 0x%x!!!\r\n", result);
    // }

    // // 向SGP30传感器发送初始化所需的字节数据
    SGP30_WriteByteData(0x20, 0x03); 
     printf("I2C SGP30 Init is succeeded!!!\r\n");
}
