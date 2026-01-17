#ifndef CALL_H
#define CALL_H

#define GPIO_HIGH       (1)
#define GPIO_LOW        (0)
#define PWM_FREQ 40000
// extern float out;
// extern uint8_t temp;
// extern uint32_t counters_9; 
// extern uint32_t counters_10;
// extern uint8_t State,Status[3];
// extern uint8_t Num1;

void GPIO8_Init(void);
void PWM_Init(void);
void Uart2GpioInit(void);
void Uart2Config(void);
void Place_Measure1();
void Place_Measure2();
void Place_Measure3();
void Move();              //测高函数
void reverse_first();     //倒车函数
void soil_judge();
//void Count9_Update(void);
void Compare(void);         


#endif



