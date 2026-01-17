#ifndef _SERVO_H
#define _SERVO_H

#include "pinctrl.h"
#include "hal_gpio.h"
#include "systick.h"
#include "servo.h"
#include <stdio.h>
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "watchdog.h"
#include "app_init.h"

#define NUM_SERVOS 4  
#define BSP_LED 10        

#define PWM_PERIOD               20000    
#define DIRECTION_FORWARD        2000    
#define PWM_STOP                 1500       
#define DIRECTION_REVERSE        1000   

typedef enum {
    STATE_STOP,
    STATE_RUN
} ServoState;

void Servo_Init(void);
void Servo1_Control(ServoState state);
void Servo2_Control(ServoState state);
void Servo3_Control(ServoState state);
void Servo4_Control(ServoState state);
void AllServos_Stop(void);

void Servo_LeftPair_Control(ServoState state);
void Servo_RightPair_Control(ServoState state); 
void Servo_FrontPair_Control(ServoState state); 
void Servo_RearPair_Control(ServoState state);  

void Servo_Move_Left(ServoState state);
void Servo_Move_Right(ServoState state);

void GeneratePWMForAll(void);
void Servo_RunTask(void);

#endif 