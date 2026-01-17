#ifndef PWM_H
#define PWM_H

#include <stdint.h>

void PWMLight(int i);

void PWMMotor(int i);

void PWMheater(int i);

void Motorstop(void);

void Lightstop(void);

void heaterstop(void);

#endif