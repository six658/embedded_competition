#ifndef __MYPWM_H_
#define __MYPWM_H_

void pwm_init(void);
void generatePwm(uint8_t pinNum, float dutyCycle, uint32_t durationMs);
#endif
