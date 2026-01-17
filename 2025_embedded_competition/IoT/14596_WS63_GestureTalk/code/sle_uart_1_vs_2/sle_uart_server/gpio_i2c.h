#ifndef __GPIO_I2C_H__
#define __GPIO_I2C_H__

#include <stdint.h>
// ----------- 多对I2C引脚定义（示例，按需修改） -----------
#define I2C0_SCL_PIN   0
#define I2C0_SDA_PIN   2
#define I2C1_SCL_PIN   5
#define I2C1_SDA_PIN   7
#define I2C2_SCL_PIN   8
#define I2C2_SDA_PIN   10

// ----------- 基本GPIO操作宏（适配H3863） -----------
#define SCL_H(pin)   uapi_gpio_set_val(pin, 1)   // SCL拉高
#define SCL_L(pin)   uapi_gpio_set_val(pin, 0)   // SCL拉低
#define SDA_H(pin)   do { uapi_gpio_set_dir(pin, GPIO_DIRECTION_OUTPUT); uapi_gpio_set_val(pin, 1); } while(0) // SDA拉高
#define SDA_L(pin)   do { uapi_gpio_set_dir(pin, GPIO_DIRECTION_OUTPUT); uapi_gpio_set_val(pin, 0); } while(0) // SDA拉低
#define SDA_IN(pin)  (uapi_gpio_set_dir(pin, GPIO_DIRECTION_INPUT), uapi_gpio_get_val(pin)) // 读取SDA输入

// I2C初始化（每对I2C都需调用一次）
void gpio_i2c_init(int scl_pin, int sda_pin);

// 产生I2C起始信号
void I2C_Start(int scl_pin, int sda_pin);

// 产生I2C停止信号
void I2C_Stop(int scl_pin, int sda_pin);

// 读取从机ACK信号，返回0表示收到ACK，-1表示超时
int I2C_GetAck(int scl_pin, int sda_pin);

// 主机发出ACK信号
void I2C_ACK(int scl_pin, int sda_pin);

// 主机发出NACK信号
void I2C_NACK(int scl_pin, int sda_pin);

// 发送一个字节
void I2C_WriteByte(int scl_pin, int sda_pin, uint8_t data);

// 读取一个字节，ack=0发送ACK，ack=1发送NACK
uint8_t I2C_ReadByte(int scl_pin, int sda_pin, uint8_t ack);

#endif // __GPIO_I2C_H__