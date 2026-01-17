

#ifndef __PWM_CONTROL_H
#define __PWM_CONTROL_H



#define     IOT_PWM_PORT_PWM2       2
#define     IOT_PWM_PORT_PWM5       5

#define     MOTOR_PWM_FREQ          50000   //初始电机频率
#define     MOTOR_PWM_duty          3       //初始电机PWM占空比


#define     COUNT                   10
#define     SERVO_FREQ_TIME         20000

#define IOT_UART_IDX_0 0


typedef struct
{
    double p;
    double i;
    double d;
    double target;
    double measure;
    double I_count;
    double ICOUNTMAX;
    double error;
    double error_last;
    double error_last_last;
    double output;
    double OUTPUT_LIMIT;
}PID_STRUCT;




void PID(PID_STRUCT *pid);
void PID_delta(PID_STRUCT *pid);


void init_pwm_control (void);
void uart_putchar(unsigned int id, unsigned char dat);
void SCI_Send_Datas(unsigned int id);
// void Servo_duty_control(int servo_duty);
// void init_servo(void);


#endif 

