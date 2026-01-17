#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

#define GPIO2 2     // GPIO2  is connected to the SG90
#define GPIO_7 7    // GPIO7  is connected to the ultrasonic_Echo
#define GPIO_8 8    // GPIO8  is connected to the ultrasonic_Trig

//a function used to set the direction of SG90
void SG90_angle_set(int angle)
{
    for (int i = 0; i < 10; i++)
    {
        unsigned int duty = 1500 + angle / 0.18;
        IoTGpioInit(GPIO2);
        IoTGpioSetDir(GPIO2, 1); // output
        IoTGpioSetOutputVal(GPIO2, 1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(GPIO2, 0);
        hi_udelay(20000 - duty);
    }
}

//a function used to get the distance in a wanted direction
float  HCSR04_distance_get (int angle) {
    static unsigned long beginning = 0, time = 0;
    float distance = 0.0;
    unsigned int Echo = 0;
    unsigned int flag = 0;
    IoTWatchDogDisable();

    hi_io_set_func(GPIO_8, 0);
    IoTGpioSetDir(GPIO_8, 0); //input
    IoTGpioSetDir(GPIO_7, 1); //output

    //turn the ultrasonic sensor to the wanted direction
    SG90_angle_set(angle);
    hi_sleep(100);
    //send signal to trigger the ultrasonic sensor
    IoTGpioSetOutputVal(GPIO_7, 1);
    hi_udelay(20);
    IoTGpioSetOutputVal(GPIO_7, 0);

    //record the time spent during the transmission of ultrasonic 
    while (1) {
        IoTGpioGetInputVal(GPIO_8, &Echo);
        if ( Echo == 1 && flag == 0) {
            beginning = hi_get_us();
            flag = 1;
        }
        if (Echo == 1 && flag == 1) {
            time = hi_get_us() - beginning;
            beginning = 0;
            break;
        }
    }
    //calculate the distance
    distance = time * 0.034 / 2;
    printf("distance is %f\r\n",distance);
    return distance;
}

