#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"
#include "hi_types_base.h"
#include "hi_i2c.h"
#include "pwm_control.h"
#include "iot_pwm.h"
#include "iot_uart.h"

PID_STRUCT pid_motor_r = {  //电机速度环
     .p = 0.2,//0.20,
     .i = 0.02,//0.02,
     .d = 0,
     .target = 0,
     .measure = 0,
     .I_count = 0,
     .ICOUNTMAX = 2000,
     .error = 0,
     .error_last = 0,
     .error_last_last = 0,
     .output = 1,
     .OUTPUT_LIMIT = 99,
};

PID_STRUCT pid_motor_angle = {  //电机方向角度环
     .p = 0,
     .i = 0,
     .d = 0,
     .target = 0,
     .measure = 0,
     .I_count = 0,
     .ICOUNTMAX = 2000,
     .error = 0,
     .error_last = 0,
     .error_last_last = 0,
     .output = 1,
     .OUTPUT_LIMIT = 99,
};

PID_STRUCT pid_motor_gyro = {  //电机方向角速度环
     .p = 1,
     .i = 0,
     .d = 0.1,
     .target = 0,
     .measure = 0,
     .I_count = 0,
     .ICOUNTMAX = 2000,
     .error = 0,
     .error_last = 0,
     .error_last_last = 0,
     .output = 1,
     .OUTPUT_LIMIT = 99,
};



PID_STRUCT pid_servo_angle = {  //角度环，外层
     .p = 0,    //这个p应该是负的
     .i = 0,
     .d = 0,
     .target = 0,
     .measure = 0,
     .I_count = 0,
     .ICOUNTMAX = 300,
     .error = 0,
     .error_last = 0,
     .error_last_last = 0,
     .output = 0,
     .OUTPUT_LIMIT = 99,
};

PID_STRUCT pid_servo_gyro = {   //角速度环，内层
     .p = 0.5,
     .i = 0,
     .d = 0.01,
     .target = 0,
     .measure = 0,
     .I_count = 0,
     .ICOUNTMAX = 300,
     .error = 0,
     .error_last = 0,
     .error_last_last = 0,
     .output = 1,
     .OUTPUT_LIMIT = 99,
};


//-----------------------GPIO模拟50hz舵机----------------------------------------------
// void init_servo(void)
// {
//     IoTGpioInit(IOT_IO_NAME_GPIO_4);
//     IoSetFunc(IOT_IO_NAME_GPIO_4, IOT_IO_FUNC_GPIO_4_GPIO);
//     IoTGpioSetDir(IOT_IO_NAME_GPIO_4, IOT_GPIO_DIR_OUT);
// }

// ////中值1435      1200---1670
// void Servo_duty_control(int servo_duty)
// {
//     unsigned int time = SERVO_FREQ_TIME;
//     for (int i = 0; i < COUNT; i++) {
//         IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE1);
//         hi_udelay(servo_duty);
//         IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE0);
//         hi_udelay(time - servo_duty);
//     }
// }

//-----------------------GPIO模拟50hz舵机----------------------------------------------



void init_pwm_control (void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_2);
    IoSetFunc(IOT_IO_NAME_GPIO_2, IOT_IO_FUNC_GPIO_2_PWM2_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_2, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM2);

    IoTGpioInit(IOT_IO_NAME_GPIO_14);
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_PWM5_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_14, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM5);

    IoTPwmStop(IOT_PWM_PORT_PWM2);
    IoTPwmStop(IOT_PWM_PORT_PWM5);

    IoTPwmStart(IOT_PWM_PORT_PWM2, MOTOR_PWM_duty, MOTOR_PWM_FREQ);     //左    
    IoTPwmStart(IOT_PWM_PORT_PWM5, 100 - MOTOR_PWM_duty, MOTOR_PWM_FREQ);   //右

}

void PID(PID_STRUCT *pid){      //位置式
    pid->error = pid->target - pid->measure;    //

    pid->I_count += pid->error;
    if(pid->I_count > pid->ICOUNTMAX) pid->I_count = pid->ICOUNTMAX;
    if(pid->I_count < -pid->ICOUNTMAX) pid->I_count = -pid->ICOUNTMAX;

    pid->output = pid->p * pid->error + pid->i * pid->I_count + pid->d * (pid->error - pid->error_last);

    if(pid->output > pid->OUTPUT_LIMIT)  {
        pid->output = pid->OUTPUT_LIMIT;
    }
    else if (pid->output < -pid->OUTPUT_LIMIT) {        //换方向
        pid->output = -pid->OUTPUT_LIMIT;
    }

    pid->error_last = pid->error;
}

void PID_delta(PID_STRUCT *pid){        //增量式
    pid->error = pid->target - pid->measure;

    pid->output += pid->p * (pid->error - pid->error_last)
            + pid->i * pid->error
            + pid->d * (pid->error - pid->error_last * 2 + pid->error_last_last);

    if(pid->output > pid->OUTPUT_LIMIT)  {
        pid->output = pid->OUTPUT_LIMIT;
    }
    else if (pid->output < -pid->OUTPUT_LIMIT) {
        pid->output = -pid->OUTPUT_LIMIT;
    }

    pid->error_last_last = pid->error_last;
    pid->error_last = pid->error;
}


void uart_putchar(unsigned int id, unsigned char dat)
{
    unsigned char cmd_w[1] = {0};
    cmd_w[0]=dat;
    int ret = IoTUartWrite(id, (unsigned char *)cmd_w, sizeof(cmd_w));

}

extern PID_STRUCT pid_motor_r ;      //PID

void SCI_Send_Datas(unsigned int id)
{
  static unsigned short int send_data[3][4] = { { 0 }, { 0 }, { 0 } };
  short int checksum=0;
  unsigned char xorsum=0,high,low;

  send_data[0][0] = (unsigned short int)(pid_motor_r.measure);
  send_data[0][1] = (unsigned short int)(pid_motor_r.target);
  send_data[0][2] = (unsigned short int)(0); 
  send_data[0][3] = (unsigned short int)(0);

  send_data[1][0] = (unsigned short int)(pid_motor_r.output);
  send_data[1][1] = (unsigned short int)(0);
  send_data[1][2] = (unsigned short int)(0);
  send_data[1][3] = (unsigned short int)(0);

  send_data[2][0] = (unsigned short int)(pid_motor_r.p*100);
  send_data[2][1] = (unsigned short int)(0);
  send_data[2][2] = (unsigned short int)(0);
  send_data[2][3] = (unsigned short int)(0);

  uart_putchar(id, 'S');
  uart_putchar(id, 'T');
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++)
    {
      low=(unsigned char)(send_data[i][j] & 0x00ff);
      high=(unsigned char)(send_data[i][j] >> 8u);
      uart_putchar(id,low ); 
      uart_putchar(id, high);
      checksum+=low; checksum+=high;
      xorsum^=low; xorsum^= high;
    }
  uart_putchar(id, (unsigned char)(checksum & 0x00ff));
  uart_putchar(id,xorsum);
}