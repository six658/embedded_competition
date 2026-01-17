#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "spi_HX711.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_errno.h"
#include "iot_watchdog.h"
#include "hi_errno.h"
#include "hi_i2c.h"
#include "hi_time.h"
#include "pid.h"

//GPIO2 act as Dout while GPIO9 act as SCK

#define SPI_GPIO_9 IOT_IO_NAME_GPIO_9
#define SPI_GPIO_2 IOT_IO_NAME_GPIO_2
// #define Weight_K
// #define WEIGHT_D
uint32_t weight_raw = 0;
float weight_g = 0;
uint16_t weight_g_int;
uint16_t delta_weight_g_int;
float weight_g_diff = 0;
float weight_g_diff_filtered = 0;
float weight_g_last = 0;





extern int16_t hardware_PWM_duty;
float initial_weight=0;
float initial_weight_0 = 0;
Kalman_struct Kalman_flood = {0,1,0,1,0,0.001,0.02,0};


flag_Hx711 flag_Hx711_1;
flag_Hx711 last_Hx711_state;
short delta_water_weight_set = 0;
void HX711_GPIO_Init()
{
    IoTGpioInit(SPI_GPIO_2);
    IoSetFunc(SPI_GPIO_2, IOT_IO_FUNC_GPIO_2_GPIO);
    IoTGpioSetDir(SPI_GPIO_2 , IOT_GPIO_DIR_IN); 
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO); 
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9 , IOT_GPIO_DIR_OUT); 
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9 , IOT_GPIO_VALUE0); 
}

float Kalman_Filter(float input)
{
    Kalman_flood.x = Kalman_flood.a * Kalman_flood.x + Kalman_flood.b * input;
    Kalman_flood.p = Kalman_flood.a * Kalman_flood.p * Kalman_flood.a + Kalman_flood.q;

    Kalman_flood.g = Kalman_flood.p * Kalman_flood.h /(Kalman_flood.h * Kalman_flood.p * Kalman_flood.h + Kalman_flood.r);
    Kalman_flood.x = Kalman_flood.x + Kalman_flood.g * (input - Kalman_flood.h * Kalman_flood.x);
    Kalman_flood.p = (1 - Kalman_flood.g * Kalman_flood.h) * Kalman_flood.p;

    return Kalman_flood.x;
}

void Hx711_Init()
{
    HX711_GPIO_Init();
    flag_Hx711_1.flag_water_flowing = 0;
    flag_Hx711_1.stop_water_flag = 1;
}

uint32_t HX711_Read()
{
    static uint32_t value = 0;
    static IotGpioValue GPIO_8_value;
    hi_udelay(2);
    
    IoTGpioSetOutputVal(SPI_GPIO_9,0);
    hi_udelay(2);
    IoTGpioGetInputVal(SPI_GPIO_2,&GPIO_8_value);
    while(GPIO_8_value)
    {
    IoTGpioGetInputVal(SPI_GPIO_2,&GPIO_8_value);
    }
    value = 0;
    for(int i=0;i<24;i++)
    {
  
    IoTGpioSetOutputVal(SPI_GPIO_9,1);

    value = value << 1;
 
    IoTGpioSetOutputVal(SPI_GPIO_9,0);
 
    IoTGpioGetInputVal(SPI_GPIO_2,&GPIO_8_value);
    if(GPIO_8_value){
    value ++;
    }
    }

    IoTGpioSetOutputVal(SPI_GPIO_9,1);
    hi_udelay(2);
    value = value^0x800000;
 
    IoTGpioSetOutputVal(SPI_GPIO_9,0);
    hi_udelay(2);
    return value;
}

void Hx711_water_manage_process()
{
    if(last_Hx711_state.flag_water_flowing !=flag_Hx711_1.flag_water_flowing)
    {
        //initial_weight = weight_g;
    }
    if(weight_g - initial_weight > delta_water_weight_set)
    {
        flag_Hx711_1.stop_water_flag = 1;
        flag_Hx711_1.flag_water_flowing = 0;
    }
}

static void HX711_Task(void)
{
    // OledInit();
    // OledFillScreen(0);
    Hx711_Init();
    //HX711_GPIO_Init();
    //pid_Init(&weight_PID,10,0,0,3,10);
    static int i = 0;
    while (1) {
        
        
        weight_raw = HX711_Read();
        weight_g = weight_raw/445.0f+17860.0f-38163.0f+365.3f;
        delta_weight_g_int = (uint16_t)(weight_g-initial_weight_0);
        
        weight_g_diff = weight_g - weight_g_last;
        weight_g_diff_filtered = Kalman_Filter(weight_g_diff);

        
        if(flag_Hx711_1.flag_water_flowing = 1)
            Hx711_water_manage_process();
        else
        {
            flag_Hx711_1.flag_water_flowing = 0;
            flag_Hx711_1.stop_water_flag = 1;
        }
        last_Hx711_state = flag_Hx711_1;
        TaskMsleep(100);
        i = (i+1)%10;
        weight_g_last = weight_g;
        // if(i==0)
        //     last_weight_raw = weight_raw;
        //     weight_d = weight_raw - last_weight_raw;
        //     weight_PID.SetPoint = weight_d_PID_SetPoint;
        //     hardware_PWM_duty = LIMIT_MAX_MIN(hardware_PWM_duty + PID_Calc(&weight_PID,weight_d),100,0);
    }
}

void HX711SampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "HX711_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)HX711_Task, NULL, &attr) == NULL) {
        printf("[HX711_Task] Failed to create HX711_TaskSampleTask!\n");
    }
}

APP_FEATURE_INIT(HX711SampleEntry);