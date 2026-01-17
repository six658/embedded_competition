#ifndef _SHT30_H_
#define _SHT30_H_

#include <stdint.h>
#include <stdbool.h>

/* 错误码定义 */
#define SHT30_SUCCESS             0
#define SHT30_ERROR_WRITE         1
#define SHT30_ERROR_READ          2
#define SHT30_ERROR_CRC           3
#define SHT30_ERROR_I2C_INIT      4

/* I2C配置参数 */
#define TEST_I2C           1       // 根据实际硬件调整I2C总线编号
#define I2C_BAUDRATE       400000  // I2C通信速率
#define I2C_MASTER_PIN_MODE 2      // I2C引脚模式
#define SHT30_ADDR         0x44    // SHT30设备地址(ADDR引脚接地时为0x44，接高电平时为0x45)

/* 函数声明 */
/**
 * @brief 初始化SHT30传感器
 * @return 返回操作结果，SHT30_SUCCESS表示成功，其他值表示失败
 */
uint8_t SHT30_Init(void);

/**
 * @brief 读取SHT30传感器的温度和湿度数据
 * @param temperature 用于存储温度值的指针(摄氏度)
 * @param humidity 用于存储湿度值的指针(相对湿度%)
 * @return 返回操作结果，SHT30_SUCCESS表示成功，其他值表示失败
 */
uint8_t SHT30_ReadData(double *temperature, double *humidity);

/**
 * @brief 获取当前温度值
 * @return 返回当前温度值(摄氏度)，如果读取失败返回-1.0
 */
double get_temperature(void);
double get_Humidity(void);


#endif /* _SHT30_H_ */