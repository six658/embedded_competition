#include <stdio.h>

#include "cmsis_os2.h"
#include "ohos_init.h"

#include "iot_gpio.h"
#include "hi_io.h"

void Addwater()
{
    IoTGpioInit(HI_IO_NAME_GPIO_3);
    IoTGpioInit(HI_IO_NAME_GPIO_4);

    hi_io_set_func(HI_IO_NAME_GPIO_3,HI_IO_FUNC_GPIO_3_GPIO);
    hi_io_set_func(HI_IO_NAME_GPIO_4,HI_IO_FUNC_GPIO_4_GPIO);

    IoTGpioSetDir(HI_IO_NAME_GPIO_3,IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(HI_IO_NAME_GPIO_4,IOT_GPIO_DIR_OUT);

    IoTGpioSetOutputVal(HI_IO_NAME_GPIO_3,IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(HI_IO_NAME_GPIO_4,IOT_GPIO_VALUE0);
}

void stopAdd()
{

    IoTGpioSetOutputVal(HI_IO_NAME_GPIO_3,IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(HI_IO_NAME_GPIO_4,IOT_GPIO_VALUE0);
}