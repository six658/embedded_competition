#include "gpio.h"
#include "i2c.h"
#include "pinctrl.h"
#include "soc_osal.h" // 用于osal_udelay
#include "gpio_i2c.h"

// ----------- 延时函数 -----------
static void I2C_Delay(uint32_t t)
{
    osal_udelay(t); // 微秒级延时，保证I2C时序
}

// ----------- I2C初始化（每对I2C都需调用一次） -----------
void gpio_i2c_init(int scl_pin, int sda_pin)
{
    uapi_pin_set_mode(scl_pin, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(sda_pin, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(scl_pin, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(sda_pin, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(scl_pin, 1);
    uapi_gpio_set_val(sda_pin, 1);
}

/*
 *  函数名：I2C_Start
 *  功能描述：模拟I2C起始信号（SDA高到低，SCL高）
 *  输入参数：scl_pin, sda_pin
 */
void I2C_Start(int scl_pin, int sda_pin)
{
    SCL_H(scl_pin);
    SDA_H(sda_pin);
    I2C_Delay(20);
    SDA_L(sda_pin);
    I2C_Delay(20);
    // SCL_L(scl_pin);
    // I2C_Delay(20);
}

/*
 *  函数名：I2C_Stop
 *  功能描述：模拟I2C停止信号（SDA低到高，SCL高）
 *  输入参数：scl_pin, sda_pin
 */
void I2C_Stop(int scl_pin, int sda_pin)
{
    SCL_H(scl_pin);
    SDA_L(sda_pin);
    I2C_Delay(20);
    SDA_H(sda_pin);
    I2C_Delay(20);
}

/*
 *  函数名：I2C_GetAck
 *  功能描述：主机读取从机的ACK信号（SCL高时SDA应为低）
 *  返回值：0=收到ACK，-1=超时未收到ACK
 */
int I2C_GetAck(int scl_pin, int sda_pin)
{
    int i = 0;
    SCL_L(scl_pin);
    SDA_H(sda_pin); // 释放SDA
    I2C_Delay(20);

    SCL_H(scl_pin);
    I2C_Delay(20);
    while (SDA_IN(sda_pin) != 0) // 等待SDA被拉低
    {
        i++;
        if (i > 100) // 超时
        {
            SCL_L(scl_pin);
            return -1;
        }
        I2C_Delay(2);
    }
    SCL_L(scl_pin);
    return 0;
}

/*
 *  函数名：I2C_ACK
 *  功能描述：主机发出ACK信号（SCL高时SDA拉低）
 */
void I2C_ACK(int scl_pin, int sda_pin)
{
    SCL_L(scl_pin);
    SDA_L(sda_pin);
    I2C_Delay(20);
    SCL_H(scl_pin);
    I2C_Delay(20);
    // SCL_L(scl_pin);
}

/*
 *  函数名：I2C_NACK
 *  功能描述：主机发出NACK信号（SCL高时SDA拉高）
 */
void I2C_NACK(int scl_pin, int sda_pin)
{
    SCL_L(scl_pin);
    SDA_H(sda_pin);
    I2C_Delay(20);
    SCL_H(scl_pin);
    I2C_Delay(20);
    // SCL_L(scl_pin);
}

/*
 *  函数名：I2C_WriteByte
 *  功能描述：主机通过I2C发送一个字节（MSB先行）
 *  输入参数：data=要发送的数据
 */
void I2C_WriteByte(int scl_pin, int sda_pin, uint8_t data)
{
    uint8_t i = 0;
    for (i = 0; i < 8; i++)
    {
        SCL_L(scl_pin);
        I2C_Delay(20);

        if (data & 0x80)
            SDA_H(sda_pin);
        else
            SDA_L(sda_pin);

        data <<= 1;
        // I2C_Delay(20);
        SCL_H(scl_pin);
        I2C_Delay(20);
    }
    // SCL_L(scl_pin);
    I2C_GetAck(scl_pin, sda_pin);
}

/*
 *  函数名：I2C_ReadByte
 *  功能描述：主机通过I2C读取一个字节
 *  输入参数：ack=0发送ACK，1发送NACK
 *  返回值：读取到的数据
 */
uint8_t I2C_ReadByte(int scl_pin, int sda_pin, uint8_t ack)
{
    uint8_t i = 0;
    uint8_t data = 0;
    SDA_H(sda_pin); // 释放SDA
    for (i = 0; i < 8; i++)
    {
        SCL_L(scl_pin);
        I2C_Delay(20);
        SCL_H(scl_pin);
        I2C_Delay(20);
        data <<= 1;
        // if (SDA_IN(sda_pin))
        //     data |= 1;
        // I2C_Delay(20);
        data |= (SDA_IN(sda_pin) == 1) ? 1 : 0;
    }
    SCL_L(scl_pin);
    if (!ack)
        I2C_ACK(scl_pin, sda_pin);
    else
        I2C_NACK(scl_pin, sda_pin);
    return data;
}

errcode_t gpio_i2c_master_write(int scl_pin, int sda_pin, uint16_t dev_addr, i2c_data_t *data) 
{

    if (data == NULL || data->send_buf == NULL) 
    {
        return ERRCODE_FAIL;
    }

    I2C_Start(scl_pin, sda_pin);

    // 写设备地址（低位为0，即写模式）
    I2C_WriteByte(scl_pin, sda_pin, dev_addr & 0xFE);
    if (I2C_GetAck(scl_pin, sda_pin) != 0) 
    {
        I2C_Stop(scl_pin, sda_pin);
        return ERRCODE_FAIL;
    }

    // 发送数据缓冲区
    for (uint32_t i = 0; i < data->send_len; i++) 
    {
        I2C_WriteByte(scl_pin, sda_pin, data->send_buf[i]);
        if (I2C_GetAck(scl_pin, sda_pin) != 0) 
        {
            I2C_Stop(scl_pin, sda_pin);
            return ERRCODE_FAIL;
        }
    }

    I2C_Stop(scl_pin, sda_pin);
    return ERRCODE_SUCC;
}

errcode_t gpio_i2c_master_writeread(int scl_pin, int sda_pin, uint16_t dev_addr, i2c_data_t *data)
{

    if (data == NULL ||data->send_buf == NULL || data->send_len == 0 ||data->receive_buf == NULL || data->receive_len == 0) 
    {
        return ERRCODE_FAIL;
    }

    // ----------- 写阶段（发送寄存器地址） -----------
    I2C_Start(scl_pin, sda_pin);
    I2C_WriteByte(scl_pin, sda_pin, dev_addr & 0xFE);  // 写地址
    if (I2C_GetAck(scl_pin, sda_pin) != 0) 
    {
        I2C_Stop(scl_pin, sda_pin);
        return ERRCODE_FAIL;
    }

    for (uint32_t i = 0; i < data->send_len; i++) 
    {
        I2C_WriteByte(scl_pin, sda_pin, data->send_buf[i]);
        if (I2C_GetAck(scl_pin, sda_pin) != 0) 
        {
            I2C_Stop(scl_pin, sda_pin);
            return ERRCODE_FAIL;
        }
    }

    // ----------- 重启并读数据阶段 -----------
    I2C_Start(scl_pin, sda_pin);
    I2C_WriteByte(scl_pin, sda_pin, dev_addr | 0x01);  // 读地址
    if (I2C_GetAck(scl_pin, sda_pin) != 0) 
    {
        I2C_Stop(scl_pin, sda_pin);
        return ERRCODE_FAIL;
    }

    for (uint32_t i = 0; i < data->receive_len; i++) 
    {
        uint8_t ack = (i == data->receive_len - 1) ? 1 : 0;  // 最后一个字节发NACK
        data->receive_buf[i] = I2C_ReadByte(scl_pin, sda_pin, ack);
    }

    I2C_Stop(scl_pin, sda_pin);
    return ERRCODE_SUCC;
}