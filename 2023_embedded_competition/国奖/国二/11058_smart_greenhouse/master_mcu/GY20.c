#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "hi_i2c.h"
#include "hi_errno.h"
#include "GY20.h"

#define GY_START (0x01)
#define GY_TEST (0x10)
#define GY_GND_ADDR (0x23)
#define GY_VCC_ADDR (0x5C)
#define GY_GND_WRITE (0x46)
#define GY_GND_READ (0x47)
#define GY_VCC_WRITE (0xB8)
#define GY_VCC_READ (0xB9)

//光照强度传感器读取函数  GND
static uint32_t GY_Read(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_1, GY_GND_READ, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead3() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
//光照强度传感器读取函数  VCC
static uint32_t GY_Read_VCC(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_1, GY_VCC_READ, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead3() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

//光照强度传感器写入函数   GND
static uint32_t GY_Write(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_1, GY_GND_WRITE, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
//光照强度传感器写入函数   VCC
static uint32_t GY_Write_VCC(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_1, GY_VCC_WRITE, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

uint32_t GY20_Init()
{
   uint8_t GY[1]={0x01};
    GY_Write_VCC(GY,sizeof(GY));
    return GY_Write(GY,sizeof(GY));
    
}

uint32_t GY_StartMeasure()
{
     uint8_t GY[1] = {0x10};
     GY_Write_VCC(GY,sizeof(GY));
    return GY_Write(GY, sizeof(GY));
}

void GY_GetData(uint32_t *Light)
{
    uint32_t retval=0,retval_VCC=0;
    uint8_t buffer[6],buffer_VCC[6];   
    *Light=0;
    GY_StartMeasure();
    usleep(130000);
    if(Light==NULL)
    {
        return HI_ERR_FAILURE;
    }
    retval=GY_Read(buffer,sizeof(buffer));
    retval_VCC=GY_Read_VCC(buffer_VCC,sizeof(buffer_VCC));
    *Light=(((buffer[0]<<8)|buffer[1])+((buffer_VCC[0]<<8)|buffer_VCC[1]))/2;
    
}