#include <hi_types_base.h>
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "hi_gpio.h"
#include "hi_io.h"

#include "hi_pwm.h"
#include "hi_time.h"

#include "ohos_init.h"  // 用于初始化服务(services)和功能(features)
#include "cmsis_os2.h"  // CMSIS-RTOS API V2


void set_angle(hi_u32 utime)
{
    IoTGpioInit(HI_GPIO_IDX_8);

    hi_io_set_func(HI_GPIO_IDX_8,HI_IO_FUNC_GPIO_8_GPIO);

    IoTGpioSetDir(HI_GPIO_IDX_8, HI_GPIO_DIR_OUT);

    IoTGpioSetOutputVal(HI_GPIO_IDX_8,HI_GPIO_VALUE1);

    hi_udelay(utime);

    IoTGpioSetOutputVal(HI_GPIO_IDX_8,HI_GPIO_VALUE0);
    hi_udelay(20000-utime);
}


//左转
void engine_turn_left(void)//关窗
{
    for (int i = 0; i <10; i++) {
        set_angle(1800);

    }
    printf("左转\n");
}

//右转
void engine_turn_right(void)//开窗
{
    for (int i = 0; i <10; i++) {
        set_angle(650);

    }
    printf("右转\n");
}

//居中
void regress_middle(void)
{
    for (int i = 0; i <10; i++) {
        set_angle(1500);
    }
    printf("转到中间\n");
}

