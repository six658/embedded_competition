#ifndef PWM_CONTROL_H
#define PWM_CONTROL_H

void pwm_init(void);
void car_stop(void);
void car_head(void);
void car_down(void);
void car_left(void);
void car_right(void);
void PWM_SetDutyCycle(unsigned int duty);
void Send_Gun(void);
void TrackMiddleX(int x_center,int MIDDLE_X);
void SafeSendGun(void);
#endif // PWM_CONTROL_H