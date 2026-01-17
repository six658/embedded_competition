#include "ap3216.h"
#include "stdio.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "securec.h"

#define AP3216C_SYSTEM_ADDR 0x00
#define AP3216C_IR_L_ADDR 0x0A
#define AP3216C_IR_H_ADDR 0x0B
#define AP3216C_ALS_L_ADDR 0x0C
#define AP3216C_ALS_H_ADDR 0x0D
#define AP3216C_PS_L_ADDR 0x0E
#define AP3216C_PS_H_ADDR 0x0F

#define AP3216C_RESET_TIME 50
#define LEFT_SHIFT_2 2
#define LEFT_SHIFT_4 4
#define LEFT_SHIFT_8 8

// 向从机设备 发送数据
/**
 * @brief 向AP3216C传感器写入字节数据
 * 
 * 该函数通过I2C协议向AP3216C传感器写入一个字节的数据。它首先将要写入的数据准备在一个缓冲区中，
 * 然后配置I2C数据结构以进行传输，最后调用I2C主模式写入函数执行数据写入操作。
 * 
 * @param byte 要写入AP3216C传感器的字节数据
 * @return uint32_t 返回I2C操作的结果状态码
 */
static uint32_t AP3216C_WiteByteData(uint8_t byte)
{
    // 准备要写入的数据到缓冲区
    uint8_t buffer[] = {byte};
    
    // 初始化I2C数据结构
    i2c_data_t i2cData = {0};
    
    // 配置I2C数据结构的发送缓冲区和长度
    i2cData.send_buf = &byte;
    i2cData.send_len = sizeof(buffer);
    
    // 调用I2C主模式写入函数向AP3216C传感器写入数据
    return uapi_i2c_master_write(AP3216C_I2C_IDX, AP3216C_I2C_ADDR, &i2cData);
}
// 读从机设备数据
/**
 * @brief 接收AP3216C传感器的数据
 * 
 * 该函数通过I2C协议从AP3216C传感器接收数据。它准备一个i2c_data_t结构体，用于配置I2C传输，
 * 包括接收缓冲区和接收数据的长度。然后调用底层I2C驱动函数完成数据接收。
 * 
 * @param data 指向用于存储接收到的数据的缓冲区
 * @param size 要接收的数据长度
 * @return uint32_t 返回接收结果，通常包括成功或错误代码
 */
static uint32_t AP3216C_RecvData(uint8_t *data, size_t size)
{
    // 初始化i2c_data_t结构体用于配置I2C传输
    i2c_data_t i2cData = {0};
    // 设置接收数据的缓冲区
    i2cData.receive_buf = data;
    // 设置期望接收的数据长度
    i2cData.receive_len = size;

    // 调用I2C底层驱动函数进行数据接收
    return uapi_i2c_master_read(AP3216C_I2C_IDX, AP3216C_I2C_ADDR, &i2cData);
}

// 向寄存器中写数据
/**
 * @brief 向AP3216C传感器写入命令和字节数据
 * 
 * 该函数通过I2C协议向AP3216C传感器的指定寄存器写入一个字节的数据。它主要用于配置传感器或启动传感器的某些操作。
 * 
 * @param regAddr 寄存器地址，指定数据写入的传感器内部寄存器位置
 * @param byte 要写入的字节数据，根据传感器的命令规范确定
 * @return uint32_t 返回写入操作的状态码，0表示成功，非零表示失败
 */
static uint32_t AP3216C_WiteCmdByteData(uint8_t regAddr, uint8_t byte)
{
    // 创建一个包含寄存器地址和字节数据的缓冲区
    uint8_t buffer[] = {regAddr, byte};
    
    // 初始化I2C数据结构
    i2c_data_t i2cData = {0};
    i2cData.send_buf = buffer;    // 设置发送缓冲区
    i2cData.send_len = sizeof(buffer);  // 设置发送长度
    
    // 调用上层API函数，通过I2C总线向AP3216C传感器写入数据
    return uapi_i2c_master_write(AP3216C_I2C_IDX, AP3216C_I2C_ADDR, &i2cData);
}

// 读寄存器中的数据   参数: regAddr 目标寄存器地址, byte: 取到的数据
/**
 * @brief 读取AP3216C传感器的寄存器字节数据
 * 
 * 本函数通过I2C接口读取AP3216C传感器指定寄存器的字节数据。首先向传感器发送寄存器地址，
 * 然后从传感器接收数据。使用此函数可以方便地读取传感器的状态或测量数据。
 * 
 * @param regAddr 寄存器地址，指定需要读取数据的寄存器位置
 * @param byte 指向用于存储读取到的数据的指针
 * @return uint32_t 返回操作结果，0表示成功，非0表示失败
 */
static uint32_t AP3216C_ReadRegByteData(uint8_t regAddr, uint8_t *byte)
{
    uint32_t result = 0;
    uint8_t buffer[2] = {0};

    // 写命令
    result = AP3216C_WiteByteData(regAddr);
    if (result != ERRCODE_SUCC) {
        printf("I2C AP3216C status = 0x%x!!!\r\n", result);
        return result;
    }

    // 读数据
    result = AP3216C_RecvData(buffer, 1);
    if (result != ERRCODE_SUCC) {
        printf("I2C AP3216C status = 0x%x!!!\r\n", result);
        return result;
    }
    *byte = buffer[0];

    return ERRCODE_SUCC;
}

/**
 * 读取AP3216C传感器的数据
 * 此函数从AP3216C传感器读取红外(IR)、环境光(ALS)和接近(PS)数据
 * 并通过指针参数返回这些数据
 * 
 * @param irData 指向存储IR数据的变量的指针
 * @param alsData 指向存储ALS数据的变量的指针
 * @param psData 指向存储PS数据的变量的指针
 * @return 返回操作的结果，0表示成功，非零表示失败
 */
uint32_t AP3216C_ReadData(uint16_t *irData, uint16_t *alsData, uint16_t *psData)
{
    uint32_t result = 0;
    uint8_t data_H = 0;
    uint8_t data_L = 0;

    // 读取IR传感器数据    10-bit
    result = AP3216C_ReadRegByteData(AP3216C_IR_L_ADDR, &data_L);
    if (result != ERRCODE_SUCC) {
        return result;
    }

    result = AP3216C_ReadRegByteData(AP3216C_IR_H_ADDR, &data_H);
    if (result != ERRCODE_SUCC) {
        return result;
    }

    if (data_L & 0x80) {
        // IR_OF为1, 则数据无效
        *irData = 0;
    } else {
        // 芯片数据手册中有数据转换的说明
        *irData = ((uint16_t)data_H << LEFT_SHIFT_2) | (data_L & 0x03);
    }

    // 读取ALS传感器数据    16-bit
    result = AP3216C_ReadRegByteData(AP3216C_ALS_L_ADDR, &data_L);
    if (result != ERRCODE_SUCC) {
        return result;
    }

    result = AP3216C_ReadRegByteData(AP3216C_ALS_H_ADDR, &data_H);
    if (result != ERRCODE_SUCC) {
        return result;
    }

    // 芯片数据手册中有数据转换的说明
    *alsData = ((uint16_t)data_H << LEFT_SHIFT_8) | (data_L);

    // 读取PS传感器数据    10-bit
    result = AP3216C_ReadRegByteData(AP3216C_PS_L_ADDR, &data_L);
    if (result != ERRCODE_SUCC) {
        return result;
    }

    result = AP3216C_ReadRegByteData(AP3216C_PS_H_ADDR, &data_H);
    if (result != ERRCODE_SUCC) {
        return result;
    }

    if (data_L & 0x40) {
        // IR_OF为1, 则数据无效
        *psData = 0;
    } else {
        // 芯片数据手册中有数据转换的说明
        *psData = ((uint16_t)(data_H & 0x3F) << LEFT_SHIFT_4) | (data_L & 0x0F);
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 初始化AP3216C传感器
 * 
 * 本函数通过I2C接口对AP3216C传感器进行初始化设置，包括复位传感器和开启传感器的ALS、PS、IR功能
 * 
 * @return uint32_t 返回初始化结果，成功返回ERRCODE_SUCC，失败返回相应的错误代码
 */
uint32_t AP3216C_Init(void)
{
    uint32_t result;
    // uint32_t baudrate = AP3216C_I2C_SPEED;
    // uint32_t hscode = I2C_MASTER_ADDR;
    // uapi_pin_set_mode(I2C_SCL_MASTER_PIN, CONFIG_PIN_MODE);
    // uapi_pin_set_mode(I2C_SDA_MASTER_PIN, CONFIG_PIN_MODE);
    // uapi_pin_set_pull(I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    // uapi_pin_set_pull(I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);


    // 复位芯片
    result = AP3216C_WiteCmdByteData(AP3216C_SYSTEM_ADDR, 0x04);
    if (result != ERRCODE_SUCC) {
        printf("I2C AP3216C AP3216C_SYSTEM_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }

    // 等待复位时间
    osDelay(AP3216C_RESET_TIME);

    // 开启ALS\PS\IR
    result = AP3216C_WiteCmdByteData(AP3216C_SYSTEM_ADDR, 0x03);
    if (result != ERRCODE_SUCC) {
        printf("I2C AP3216C AP3216C_SYSTEM_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }
    // 初始化成功提示
    printf("I2C AP3216C Init is succeeded!!!\r\n");

    return ERRCODE_SUCC;
}
