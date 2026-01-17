#include "gpio.h"
#include "hal_gpio.h"
#include "pinctrl.h"
#include "gpiomq3.h"

// #define BUTTON_GPIO 2 // 按键，随便乱定的
// #define BUTTON_TASK_STACK_SIZE 0x1000   //应该不用吧
// #define BUTTON_TASK_PRIO 17 //不知道是大了好还是小了好

// #define MQ3_TASK_PRIO          25
// #define MQ3_TASK_STACK_SIZE    0x1000
// #define ADC_CHANNEL            3
// #define READ_CYCLES            50
// #define READ_INTERVAL_MS       1000  // 3秒读取一次
// #define MQ3_WARM_UP_TIME_MS    10000 // 预热30秒


// #define CONFIG_I2C_SCL_MASTER_PIN 15
// #define CONFIG_I2C_SDA_MASTER_PIN 16
// #define CONFIG_I2C_MASTER_PIN_MODE 2
// #define I2C_MASTER_ADDR 0x0
// #define I2C_SLAVE1_ADDR 0x38
// #define I2C_SET_BANDRATE 400000

// #define HX710_OUT_PIN 1
// #define HX710_SCK_PIN 14

// // MQ-3传感器校准参数
// #define RL_VALUE               10     // 负载电阻值(kΩ)
// #define RO_CLEAN_AIR_FACTOR    9.83   // MQ-3在洁净空气中的RO值因子



void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(15, 2);
    uapi_pin_set_mode(16, 2);
}

void ap_init_pin(void)
{    

      //sck引脚设置推挽输出，output引脚设置input模式
    uapi_pin_set_mode(1, HAL_PIO_FUNC_GPIO);
   
    //试一下这个方法：gpio_select_core(HX710_OUT_PIN, CORES_APPS_CORE);

    uapi_gpio_set_dir(1, GPIO_DIRECTION_INPUT);
    uapi_pin_set_mode(14, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(14, GPIO_DIRECTION_OUTPUT);

}

void button_init_pin(void)
{
    uapi_pin_set_mode(2, HAL_PIO_FUNC_GPIO);
    gpio_select_core(2, CORES_APPS_CORE);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_INPUT);
}

void PumpCoolerSet(void)
{
    uapi_pin_set_mode(13, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(13, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(4, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(4, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(5, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(5, GPIO_DIRECTION_OUTPUT); 
    uapi_pin_set_mode(6, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(6, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(3, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(3, GPIO_DIRECTION_OUTPUT);       

}

void PumpCoolerAllOut(void)
{
    uapi_gpio_set_val(13,GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(2,GPIO_LEVEL_HIGH);    
    uapi_gpio_set_val(4,GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(5,GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(6,GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(3,GPIO_LEVEL_HIGH);            
}