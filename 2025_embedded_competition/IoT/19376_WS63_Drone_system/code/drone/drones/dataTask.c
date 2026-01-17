#include "pinctrl.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "user_drone.h"
#include "mpu6050.h"
#include "stdio.h"
#include "math.h"
#include "gpio.h"

#define I2C_MASTER_ADDR          0x0
#define I2C_SET_BAUDRATE         400000
#define I2C_MASTER_PIN_MODE      2
#define I2C_SCL_MASTER_PIN       16      
#define I2C_SDA_MASTER_PIN       15   
#define I2C_BUS_ID               1 


float Pressure_hPa;  // 使用hPa更直观
char buffer_send_sle[30];
bool error_test;
static uint32_t counter = 0;

void *data_task(const char *arg) {
    unused(arg);
    uapi_pin_set_mode(13, PIN_MODE_0);
    uapi_gpio_set_dir(13, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(13, GPIO_LEVEL_HIGH);

    uapi_pin_set_mode(14, PIN_MODE_0);
    uapi_gpio_set_dir(14, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(14, GPIO_LEVEL_HIGH);
    while(1) {
        sprintf(buffer_send_sle, "Accel: X=%6.3fg, Y=%6.3fg, Z=%6.3fg", 
                accel_g[0], accel_g[1], accel_g[2]);
        //osal_printk(buffer_send_sle);
        sle_server_send_data(buffer_send_sle, strlen(buffer_send_sle), error_test);
        osal_msleep(1000);
    }
    return NULL;
}
