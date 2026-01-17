#include "../inc/servo.h"
#include <stdio.h>
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "app_init.h"
#include "systick.h"

static const pin_t SERVO_PINS[NUM_SERVOS] = {2, 3, 6, 7};

typedef struct {
    pin_t gpio;
    ServoState state;
    uint32_t pulseStartTime;
    uint32_t pulseWidth;
    bool isPulseHigh;
} ServoControl;

static ServoControl servos[NUM_SERVOS];
static int ledState = 0;

void Servo_Init(void)
{
    for(int i = 0; i < NUM_SERVOS; i++) 
    {
        servos[i].gpio = SERVO_PINS[i];
        servos[i].state = STATE_STOP;
        servos[i].pulseWidth = PWM_STOP;
        servos[i].isPulseHigh = false;
        servos[i].pulseStartTime = 0;
        uapi_pin_set_mode(servos[i].gpio, HAL_PIO_FUNC_GPIO);
        uapi_gpio_set_dir(servos[i].gpio, GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(servos[i].gpio, GPIO_LEVEL_LOW);
    }
    uapi_pin_set_mode(BSP_LED, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_LED, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_LED, GPIO_LEVEL_LOW);
    printf("Servo control initialized\n");
}


void Servo1_Control(ServoState state)
{
    ControlServo_REVERSE(0, state);
}

void Servo2_Control(ServoState state)
{
    ControlServo_FORWARD(1, state);
}


void AllServos_Stop(void)
{
    for(int i = 0; i < NUM_SERVOS; i++) 
    {
        ControlServo_FORWARD(i, STATE_STOP);
    }
}


void GeneratePWMForAll(void) 
{
    uint32_t currentTime = uapi_systick_get_us();
    for(int i = 0; i < NUM_SERVOS; i++) 
    {
        ServoControl *s = &servos[i];
        if(s->isPulseHigh) 
        {
            if(currentTime - s->pulseStartTime >= s->pulseWidth) 
            {
                uapi_gpio_set_val(s->gpio, GPIO_LEVEL_LOW);
                s->isPulseHigh = false;
            }
        } 
        else 
        {
            if(currentTime - s->pulseStartTime >= PWM_PERIOD) 
            {
                uapi_gpio_set_val(s->gpio, GPIO_LEVEL_HIGH);
                s->isPulseHigh = true;
                s->pulseStartTime = currentTime;
            }
        }
    }
}

void Servo_RunTask(void) 
{
    while(1) 
    {
        uapi_watchdog_kick();
        GeneratePWMForAll();
        uapi_systick_delay_us(100);
    }
}