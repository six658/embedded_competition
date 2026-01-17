#include "hal_bsp_sht20.h"
#include "stdio.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "osal_task.h"
#include "securec.h"

// 读从机设备的数据
static uint32_t SHT20_RecvData(uint8_t *data, size_t size)
{
    i2c_data_t i2cData = {0};
    i2cData.receive_buf = data;
    i2cData.receive_len = size;

    return uapi_i2c_master_read(SHT20_I2C_IDX, SHT20_I2C_ADDR, &i2cData);
}

// 向从机设备 发送数据
static uint32_t SHT20_WiteByteData(uint8_t byte)
{
    uint8_t buffer[] = {byte};
    i2c_data_t i2cData = {0};
    i2cData.send_buf = buffer;
    i2cData.send_len = sizeof(buffer);

    return uapi_i2c_master_write(SHT20_I2C_IDX, SHT20_I2C_ADDR, &i2cData);
}

// 获取温湿度值
void SHT20_ReadData(float *temp, float *humi)
{
    uint32_t result;
    uint8_t buffer[3] = {0};

    // 读温度
    SHT20_WiteByteData(SHT20_NoHoldMaster_Temp_REG_ADDR);
    osal_msleep(100);
    result = SHT20_RecvData(buffer, 3);
    if (result != 0) {
        printf("sht20 temp read status = 0x%x!!!\r\n", result);
    }
    uint16_t temp_raw = (buffer[0] << 8) | buffer[1];
    *temp = -46.85 + 175.72 * ((float)temp_raw / 65536);

    // 读湿度
    SHT20_WiteByteData(SHT20_NoHoldMaster_Humi_REG_ADDR);
    osal_msleep(100);
    result = SHT20_RecvData(buffer, 3);
    if (result != 0) {
        printf("sht20 humi read status = 0x%x!!!\r\n", result);
    }
    uint16_t humi_raw = (buffer[0] << 8) | buffer[1];
    *humi = -6 + 125 * ((float)humi_raw / 65536);
}

void SHT20_Init(void)
{
    //  设置引脚用的，暂时用不上吧
}