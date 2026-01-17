#include "iot_gpio.h"
#include "iot_i2c.h"
#include "ohos_types.h"
#include <unistd.h>
#include <stdio.h>
#include "hi_time.h"
#include "iot_gpio_ex.h"
#include "bsp_bh1750.h"


#define BH1750_I2C_BAUDRATE     (400 * 1000)        //硬件I2C的速率
#define BH1750_POWER_ON         0x01                //上电启动
#define BH1750_CONT_H_RES       0x10                // 连续高分辨率模式
#define BH1750_ADDR             0x46                //地址

typedef struct {
    /** Pointer to the buffer storing data to send */
    unsigned char *sendBuf;
    /** Length of data to send */
    unsigned int  sendLen;
    /** Pointer to the buffer for storing data to receive */
    unsigned char *receiveBuf;
    /** Length of data received */
    unsigned int  receiveLen;
} IotI2cData;

static IotI2cData i2cData;

void BH1750Init(void)
{
    IoTGpioInit(13); /* 初始化gpio3 I2C1SDA*/
    IoSetFunc(13, IOT_IO_FUNC_GPIO_13_I2C0_SDA); /* gpio3使用6功能 */
    IoTGpioInit(14); /* 初始化gpio4 I2C1SCL*/
    IoSetFunc(14, IOT_IO_FUNC_GPIO_14_I2C0_SCL); /* gpio4使用6功能 */

    IoTI2cInit(0, BH1750_I2C_BAUDRATE);

    uint8_t cmd1 = BH1750_POWER_ON;
    IoTI2cWrite(0, BH1750_ADDR, &cmd1, 1);  // 上电
    uint8_t cmd2 = BH1750_CONT_H_RES;
    IoTI2cWrite(0, BH1750_ADDR, &cmd2, 1);  // 设置连续高分辨率模式
    usleep(18000);  // 等待 18ms

}

float BH1750ReadLux(void)
{
    int raw;
    uint8_t recv[3] = {0};
    i2cData.receiveBuf = recv;
    i2cData.receiveLen = 3;
    i2cData.sendBuf = NULL;
    i2cData.sendLen = 0;

    IoTI2cRead(0, BH1750_ADDR+1, recv, 2);
    raw = recv[0];
    raw = (raw << 8) + recv[1];
    float lux = raw / 1.2f;  // 数据表说明：1 lx = raw / 1.2
    return lux;
}