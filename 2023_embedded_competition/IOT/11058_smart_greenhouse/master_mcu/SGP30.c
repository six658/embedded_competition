#include <stdio.h>
#include <string.h>
#include <unistd.h>
//#include <SGP30.h>
#include "hi_i2c.h"
#include "hi_errno.h"

#include <stdint.h>
#define SGP30_I2C_IDX 1
#define SGP30_ADDR 0x58
#define SGP30_READ_ADDR (0xB1)
#define SGP30_WRITE_ADDR (0xB0)



static uint32_t SGP_Read(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_1, SGP30_READ_ADDR, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
/*读取gpio9、10*/
static uint32_t SGP_Read_B(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_0, SGP30_READ_ADDR, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

static uint32_t SGP_Write(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_1, SGP30_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

static uint32_t SGP_Write_B(uint32_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SGP30_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

//发送初始空气质量命令
uint32_t SGP_init()
{
    uint8_t triggerCmd[2] = {0x20, 0x03};
    SGP_Write_B(triggerCmd, sizeof(triggerCmd));
    return SGP_Write(triggerCmd, sizeof(triggerCmd));

}
//发送测量空气质量命令
uint32_t SGP_StartMeasure(void)
{
    uint8_t triggerCmd[2] = {0x20, 0x08};
    SGP_Write_B(triggerCmd, sizeof(triggerCmd));
    return SGP_Write(triggerCmd, sizeof(triggerCmd));
}

uint8_t sgp_read_data()
{
    uint8_t buffer[6],buf[6];
    uint8_t retval;
    //memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));
    retval=SGP_Read(buffer,sizeof(buffer));
    SGP_Read_B(buf,sizeof(buf));
}

void SGP_DetMeasureResult(uint32_t* CO2)
{
    uint32_t retval=0,i=0;
    uint8_t P;
    SGP_StartMeasure();
    usleep(30000);
    if (CO2 == NULL ) {
        return HI_ERR_FAILURE;
    }
    uint8_t buffer[6];
    //memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));
    retval=SGP_Read(buffer,sizeof(buffer));
    uint32_t CO2data=buffer[0];
    CO2data = (CO2data<<8)|buffer[1];
    *CO2=CO2data;
    
    
}

void SGP_DetMeasureResult_B(uint32_t* CO2)
{
    uint32_t retval=0,i=0;
    uint8_t P;
    * CO2=0;
    SGP_StartMeasure();
    usleep(30000);
    if (CO2 == NULL ) {
        return HI_ERR_FAILURE;
    }
    uint8_t buffer[6];
    //memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));
    retval=SGP_Read_B(buffer,sizeof(buffer));
    uint32_t CO2data=buffer[0];
    CO2data = (CO2data<<8)|buffer[1];
    *CO2=CO2data;
}

