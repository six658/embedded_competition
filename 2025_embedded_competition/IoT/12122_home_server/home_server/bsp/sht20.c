#include "sht20.h"
#include "stdio.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "securec.h"
#define SHT20_HOLDMASTER_TEMP_REG_ADDR 0xE3 // 主机模式会阻塞其他IIC设备的通信
#define SHT20_HOLDMASTER_HUMI_REG_ADDR 0xE5
#define SHT20_NOHOLDMASTER_TEMP_REG_ADDR 0xF3
#define SHT20_NOHOLDMASTER_HUMI_REG_ADDR 0xF5
#define SHT20_W_USER_REG_ADDR 0xE6
#define SHT20_R_USER_REG_ADDR 0xE7
#define SHT20_SW_REG_ADDR 0xFE

#define TEMP_VALUE_1 175.72
#define TEMP_VALUE_2 65536.0
#define TEMP_VALUE_3 46.85
#define TEMP_LEFT_SHIFT_8 8

#define HUMI_VALUE_1 125
#define HUMI_VALUE_2 65536.0
#define HUMI_VALUE_3 6
#define HUMI_LEFT_SHIFT_8 8
#define DELAY_TIME_MS 1
// 读从机设备的数据
/**
 * @brief 从SHT20温湿度传感器接收数据
 * 
 * 该函数通过I2C协议从SHT20温湿度传感器接收指定数量的数据字节
 * 它主要用于在I2C通信中读取传感器的数据
 * 
 * @param data 接收数据的缓冲区指针通过这个指针将接收到的数据存储到相应的内存中
 * @param size 要接收的数据字节数表示需要从传感器读取多少数据
 * @return uint32_t 返回接收结果的状态码通常为0表示成功，非零表示失败
 */
static uint32_t SHT20_RecvData(uint8_t *data, size_t size)
{
    // 初始化I2C数据结构用于配置和执行I2C通信
    i2c_data_t i2cData = {0};
    // 设置I2C接收缓冲区即将接收到的数据存储在何处
    i2cData.receive_buf = data;
    // 设置期望接收的数据字节数
    i2cData.receive_len = size;

    // 调用I2C主模式读取函数以从SHT20传感器读取数据
    // 这里指定了I2C总线的索引和SHT20的I2C地址以及配置好的I2C数据结构
    // 返回值表示操作是否成功
    return uapi_i2c_master_read(SHT20_I2C_IDX, SHT20_I2C_ADDR, &i2cData);
}

// 向从机设备 发送数据
/**
 * 向SHT20温度湿度传感器写入字节数据
 * 
 * @param byte 要写入的字节数据
 * @return 返回写入操作的状态，0表示成功，非零表示失败
 * 
 * 本函数通过I2C协议向SHT20传感器写入一个字节的数据
 * 它首先将要写入的数据准备在缓冲区中，然后通过I2C主设备写入函数
 * 将数据发送到SHT20传感器这是与硬件通信的一个低级操作
 */
uint32_t SHT20_WriteByteData(uint8_t byte)
{
    // 准备要写入的数据字节
    uint8_t buffer[] = {byte};

    // 初始化I2C数据结构
    i2c_data_t i2cData = {0};

    // 配置I2C数据结构以进行数据发送
    i2cData.send_buf = buffer;
    i2cData.send_len = sizeof(buffer);

    // 调用I2C主设备写入函数将数据写入到SHT20传感器
    return uapi_i2c_master_write(SHT20_I2C_IDX, SHT20_I2C_ADDR, &i2cData);
}
#define READ_TEMP_DATA_NUM 3
#define READ_HUMI_DATA_NUM 3

// 读温湿度的值
/**
 * @brief 读取SHT20传感器的数据
 * 
 * 本函数通过I2C接口与SHT20温湿度传感器通信，读取并计算当前的温度和湿度值。
 * 它首先发送温度测量命令，等待测量完成并读取数据，然后重复这个过程来测量湿度。
 * 
 * @param temp 指向一个浮点数变量的指针，用于存储读取到的温度值
 * @param humi 指向一个浮点数变量的指针，用于存储读取到的湿度值
 * @return uint32_t 返回错误代码，如果操作成功则返回ERRCODE_SUCC
 */
uint32_t SHT20_ReadData(float *temp, float *humi)
{
    uint32_t result;
    uint8_t buffer[4] = {0};

    // 发送检测温度的命令
    osDelay(10);
    result = SHT20_WriteByteData(SHT20_NOHOLDMASTER_TEMP_REG_ADDR);
    if (result != ERRCODE_SUCC) {
        printf(" SHT20 Write status = 0x%x!!!\r\n", result);
        return result;
    }
    // 延迟等待温度测量完成，根据数据手册，典型值为66ms，最大值为85ms
    osDelay(8); 
    // 读取温度数据
    result = SHT20_RecvData(buffer, READ_TEMP_DATA_NUM);
    if (result != ERRCODE_SUCC) {
        printf(" SHT20 Recv status = 0x%x!!!\r\n", result);
        return result;
    }

    // 根据芯片手册中的转换公式计算温度值
    *temp = TEMP_VALUE_1 * (((((int)buffer[0]) << TEMP_LEFT_SHIFT_8) + buffer[1]) / TEMP_VALUE_2) - TEMP_VALUE_3;

    // 清空缓冲区以准备下一次读取
    memset_s(buffer, sizeof(buffer), 0, sizeof(buffer));

    // 发送检测湿度的命令
    result = SHT20_WriteByteData(SHT20_NOHOLDMASTER_HUMI_REG_ADDR);
    if (result != ERRCODE_SUCC) {
        printf(" SHT20 Write status = 0x%x!!!\r\n", result);
        return result;
    }
    // 延迟等待湿度测量完成，根据数据手册，典型值为22ms，最大值为29ms
    osDelay(5); 
    // 读取湿度数据
    result = SHT20_RecvData(buffer, READ_HUMI_DATA_NUM);
    if (result != ERRCODE_SUCC) {
        printf(" SHT20 Recv status = 0x%x!!!\r\n", result);
        return result;
    }

    // 根据芯片手册中的转换公式计算湿度值
    *humi = HUMI_VALUE_1 * (((((int)buffer[0]) << HUMI_LEFT_SHIFT_8) + buffer[1]) / HUMI_VALUE_2) - HUMI_VALUE_3;

    // 成功完成读取操作
    return ERRCODE_SUCC;
}

// 传感器 SHT20 的初始化
/**
 * SHT20 初始化函数
 * 
 * 该函数负责初始化I2C接口，并设置SHT20温湿度传感器的相关配置
 * 它首先配置I2C的引脚模式和上拉电阻，然后初始化I2C通信
 * 最后，它通过发送软复位命令来初始化SHT20传感器
 * 
 * @return uint32_t 返回初始化状态，0表示成功，非0表示失败
 */
uint32_t SHT20_Init(void)
{
    uint32_t result;
    // 设置I2C通信速率
    uint32_t baudrate = SHT20_I2C_SPEED;
    // 设置I2C主机地址
    uint32_t hscode = I2C_MASTER_ADDR;
    
    // 配置I2C SCL引脚模式
    uapi_pin_set_mode(I2C_SCL_MASTER_PIN, CONFIG_PIN_MODE);
    // 配置I2C SDA引脚模式
    uapi_pin_set_mode(I2C_SDA_MASTER_PIN, CONFIG_PIN_MODE);
    // 为I2C SCL引脚设置上拉电阻
    uapi_pin_set_pull(I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    // 为I2C SDA引脚设置上拉电阻
    uapi_pin_set_pull(I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
    
    // 等待一段时间，以确保I2C初始化完成
    osDelay(DELAY_TIME_MS);
    
       result = uapi_i2c_master_init(SHT20_I2C_IDX, baudrate, hscode);
    if (result != ERRCODE_SUCC) {
        printf("I2C Init status is 0x%x!!!\r\n", result);
        return result;
    }
    
    // 软复位
    result = SHT20_WriteByteData(SHT20_SW_REG_ADDR);
    if (result != ERRCODE_SUCC) {
        printf("I2C SHT20 status = 0x%x!!!\r\n", result);
        return result;
    }

    // 等待一段时间，以确保SHT20初始化完成
    osDelay(DELAY_TIME_MS);
    
    // 打印初始化成功信息
    printf("I2C SHT20 Init is succeeded!!!\r\n");
    
    // 返回成功状态
    return ERRCODE_SUCC;
}
