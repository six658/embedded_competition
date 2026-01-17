#include <stdio.h>
#include "iot_i2c.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"
#include "iot_watchdog.h"
#include "hi_i2c.h"
#include "relay.h"
#include "sht31.h"

#define SHT31_DEFAULT_ADDR         (uint8_t)(0x44<<1) //SHT31的I2C从机地址
// 单次测量
#define SHT31_MEAS_HIGHREP_STRETCH 0x2C06 
#define SHT31_MEAS_MEDREP_STRETCH  0x2C0D 
#define SHT31_MEAS_LOWREP_STRETCH  0x2C10 
#define SHT31_MEAS_HIGHREP         0x2400 
#define SHT31_MEAS_MEDREP          0x240B
#define SHT31_MEAS_LOWREP          0x2416
// 自带加热器（默认关闭）
#define SHT31_READSTATUS           0xF32D
#define SHT31_CLEARSTATUS          0x3041
#define SHT31_SOFTRESET            0x30A2
#define SHT31_HEATER_ENABLE        0x306D
#define SHT31_HEATER_DISABLE       0x3066
//CRC校验
#define CRC8_POLYNOMIAL 0x31  // 多项式: x^8 + x^5 + x^4 + 1
#define CRC8_INIT_VALUE 0xFF  // 初始化值为0xFF
#define CRC8_XOR_OUT 0x00    // 最终异或值为0x00

#define IOT_I2C_IDX_BAUDRATE (100 * 1000) //波特率设置100k
#define SHT31_I2C_IDX 0 //I2C0

void SHT31_Init()
{
    IoTGpioInit(IOT_IO_NAME_GPIO_10);
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoTI2cInit(SHT31_I2C_IDX, IOT_I2C_IDX_BAUDRATE); //初始化I2C设备0，指定波特率
    IoTI2cSetBaudrate(SHT31_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    
    //设置GPIO管脚复用关系
    IoSetFunc(IOT_IO_NAME_GPIO_10,IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    IoSetFunc(IOT_IO_NAME_GPIO_9,IOT_IO_FUNC_GPIO_9_I2C0_SCL);

}

uint8_t calculateCRC8(const uint8_t *data, uint8_t len) {
    uint8_t crc = CRC8_INIT_VALUE;
    
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ CRC8_POLYNOMIAL;
            } else {
                crc <<= 1;
            }
        }
    }
    
    return crc ^ CRC8_XOR_OUT;
}

void SHT31_ReadTempHumi(double *temperature,double *humidity,uint16_t measure_cmd)
{
    uint8_t cmd[2]={
        (measure_cmd>>8)&0xFF, //命令的高八位
        measure_cmd&0xFF //命令的低八位
    };
    uint8_t data[6]; //存放温湿度读取 共6个8位字节
    IoTI2cWrite(SHT31_I2C_IDX, SHT31_DEFAULT_ADDR, cmd, 2);//连续写入两个字节，命令

    osDelay(20); //延时

    //读取数据
    IoTI2cRead(SHT31_I2C_IDX,SHT31_DEFAULT_ADDR,data,6);
    uint16_t temp_raw = (data[0]<<8)|data[1];
    uint16_t humi_raw = (data[3]<<8)|data[4];
    
    uint8_t temp_crc = calculateCRC8(data,2);
    uint8_t humi_crc = calculateCRC8(data+3,2);

    if (temp_crc != data[2] || humi_crc != data[5]) {
        // CRC校验失败
        return;
    }

    *temperature = -45+(175*(float)temp_raw/65535.0);
    *humidity = (100*(float)humi_raw/65535.0);

}
