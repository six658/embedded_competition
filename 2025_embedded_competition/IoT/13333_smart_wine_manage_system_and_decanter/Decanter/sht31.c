#include "sht31.h"
 
 
#define POLYNOMIAL_CXDZ 0x31 // X^8 + X^5 + X^4 + 1
#define CONFIG_I2C_MASTER_BUS_ID 1
#define SHT30_ADDR 0x44  // SHT30的IIC地址

// 硬件IIC发送数据函数
static uint32_t sht30_SendData(uint8_t *buffer, uint32_t size)
{
    uint16_t dev_addr = SHT30_ADDR;
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = size;
    uint32_t retval = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("SHT30 I2C Write failed, %0X!\n", retval);
        return retval;
    }
    return 0;
}

// 硬件IIC接收数据函数
static uint32_t sht30_ReceiveData(uint8_t *buffer, uint32_t size)
{
    uint16_t dev_addr = SHT30_ADDR;
    i2c_data_t data = {0};
    data.receive_buf = buffer;
    data.receive_len = size;
    uint32_t retval = uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("SHT30 I2C Read failed, %0X!\n", retval);
        return retval;
    }
    return 0;
}

// 硬件IIC写入命令函数
static uint32_t sht30_WriteCommand(uint16_t cmd)
{
    uint8_t buffer[2];
    buffer[0] = (cmd >> 8) & 0xFF;  // MSB
    buffer[1] = cmd & 0xFF;         // LSB
    return sht30_SendData(buffer, sizeof(buffer));
}

void SHT30_Init(void)	
{
    // 硬件IIC初始化在主函数中已完成
    // 这里只需要等待SHT30上电稳定
    osal_mdelay(10);
}

//SHT3X CRC校验
unsigned char SHT3X_CRC(uint8_t *data, uint8_t len)
{
    uint8_t bit;        // bit mask
    uint8_t crc = 0xFF; // calculated checksum
    uint8_t byteCtr;    // byte counter
 
    // calculates 8-Bit checksum with given polynomial
    for(byteCtr = 0; byteCtr < len; byteCtr++) {
        crc ^= (data[byteCtr]);
        for(bit = 8; bit > 0; --bit) {
            if(crc & 0x80) {
                crc = (crc << 1) ^ POLYNOMIAL_CXDZ;
            } else {
                crc = (crc << 1);
            }
        }
    }
    return crc;
}

//SHT30命令函数
void SHT30_CMD(uint16_t cmd)
{
    uint32_t retval = sht30_WriteCommand(cmd);
    if (retval != 0) {
        printf("SHT30 send command failed!\n");
    }
    osal_mdelay(50); // 命令发完后需要等待20ms以上才能读写
}

//SHT30读取温湿度
//temp:温度，-400~1250，实际温度=temp/10,分辨率0.1℃,精度±0.3℃
//humi:湿度，0~1000，实际湿度=humi/10,分辨率0.1%rh,精度±3
//返回0成功，1失败
uint8_t SHT30_Read_Humiture(int *temp, uint16_t *humi)
{
    uint8_t buff[6];
    uint32_t retval;
    
    // 发送读取温湿度命令
    retval = sht30_WriteCommand(SHT30_READ_HUMITURE);
    if (retval != 0) {
        printf("SHT30 send read command failed!\n");
        return 1;
    }
    
    // 等待测量完成
    osal_mdelay(20);
    
    // 读取6字节数据
    retval = sht30_ReceiveData(buff, 6);
    if (retval != 0) {
        printf("SHT30 read data failed!\n");
        return 1;
    }
    
    //printf("buff=%d,%d,%d,%d,%d,%d\r\n",buff[0],buff[1],buff[2],buff[3],buff[4],buff[5]);
    
    // CRC校验
    if(SHT3X_CRC(&buff[0], 2) == buff[2] && SHT3X_CRC(&buff[3], 2) == buff[5])
    {
        // 温度计算：-45 + 175 * (ST/65535)
        *temp = (-45 + (175.0 * ((buff[0] << 8) + buff[1]) / 65535.0));
        
        // 湿度计算：100 * (SRH/65535)
        *humi = 100 * (((buff[3] << 8) + buff[4]) / 65535.0);
        
        // 温度范围限制
        if(*temp > 12500) *temp = 12500;
        else if(*temp < -4000) *temp = -4000;
        
        return 0;

		//         // 提取原始数据
        // int raw_temp = (buff[0] << 8) | buff[1];
        // int raw_humi = (buff[3] << 8) | buff[4];
        
        // // 温度计算（正确缩放10倍，保留一位小数）
        // // 公式: T(°C) = -45 + 175 * (raw_temp / 65535)
        // // 先乘以10再计算，避免整数除法精度丢失
        // *temp = (int)((-450 + 1750 * (float)raw_temp / 65535.0) + 0.5);
        
        // // 湿度计算（正确缩放10倍，保留一位小数）
        // // 公式: RH(%) = 100 * (raw_humi / 65535)
        // *humi = (uint16_t)((1000 * (float)raw_humi / 65535.0) + 0.5);
        
        // // 温度范围限制
        // if(*temp > 1250) *temp = 1250;
        // else if(*temp < -400) *temp = -400;
        
        // return 0;

    }
    else {
        printf("SHT30 CRC check failed!\n");
        return 1;
    }
}