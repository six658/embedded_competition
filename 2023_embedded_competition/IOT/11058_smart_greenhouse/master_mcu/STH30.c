#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "hi_i2c.h"
#include "hi_errno.h"
#include "STH30.h"

#define STH30_WRITE_ADDR (0x88)
#define STH30_READ_ADDR (0X89)

//空气温湿度传感器读取函数
static uint32_t STH_Read(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_1, STH30_READ_ADDR, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
/*GPIO9、10*/
static uint32_t STH_Read_B(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_0, STH30_READ_ADDR, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

//空气温湿度写入函数
static uint32_t STH_Write(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_1, STH30_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
/*GPIO9、10*/
static uint32_t STH_Write_B(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, STH30_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

//开始测量温湿度数据
uint32_t STH_Start()
{
    uint8_t STH[2]={0x21,0x26};
    STH_Write_B(STH,sizeof(STH));
    return STH_Write(STH,sizeof(STH));
}

void STH_GetData(uint32_t* Tem,uint32_t* Hum,uint32_t* Tem_B,uint32_t* Hum_B)
{
    uint32_t retval=0,retval_B=0;
    STH_Start();
    usleep(800000);
    if (Tem == NULL || Hum == NULL) {
        return HI_ERR_FAILURE;
    }

    uint8_t buffer[6],buffer_B[6];
    retval=STH_Read(buffer,sizeof(buffer));
    retval_B=STH_Read_B(buffer_B,sizeof(buffer_B));

    uint16_t Temperature=buffer[0];
    Temperature=(Temperature<<8)|buffer[1];
    *Tem=Temperature;

    uint16_t Humity=buffer[3];
    Humity=(Humity<<8)|buffer[4];
    *Hum=Humity;

    uint16_t Temperature_B=buffer_B[0];
    Temperature_B=(Temperature_B<<8)|buffer_B[1];
    *Tem_B=Temperature_B;

    uint16_t Humity_B=buffer_B[3];
    Humity_B=(Humity_B<<8)|buffer_B[4];
    *Hum_B=Humity_B;
}
