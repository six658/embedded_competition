#ifndef PWM_H
#define PWM_H

void TIM3_PWM_Init(uint16_t arr,uint16_t psc);
void PWM_Forward();
void PWM_Backward();
void PWM_Stop();
#endif