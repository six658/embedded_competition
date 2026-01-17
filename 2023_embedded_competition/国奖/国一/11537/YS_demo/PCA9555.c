#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"
#include "hi_types_base.h"
#include "hi_i2c.h"
#include "PCA9555.h"


uint32_t PCA_WriteReg(uint8_t reg_addr, uint8_t reg_val)
{
    uint8_t buffer[2];
    
    buffer[0] = reg_addr;
    buffer[1] = reg_val;

    uint32_t retval = IoTI2cWrite(PCA5555_I2C_IDX, PCA9555_WRITE_ADDR, buffer, 2);
    if (retval != IOT_SUCCESS) {
        printf("IoTI2cWrite failed\n");
        return retval;
    }
    return IOT_SUCCESS;
}

void InitPCA9555(void)
{
    IoTI2cInit(0, IOT_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    IoTI2cSetBaudrate(0, IOT_I2C_IDX_BAUDRATE);
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_I2C0_SCL);

    PCA_WriteReg(PCA9555_REG_CFG0, 0x00);
    PCA_WriteReg(PCA9555_REG_CFG1, 0x00); 

    PCA_WriteReg(PCA9555_REG_OUT0,0x08);
    PCA_WriteReg(PCA9555_REG_OUT1,0x00);    //停止旋转
}