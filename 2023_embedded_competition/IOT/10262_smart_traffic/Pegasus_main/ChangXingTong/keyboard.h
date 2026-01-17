#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio.h"

#define LED_TASK_GPIO 9
#define IOT_GPIO_KEY 5
#define DELAY_TICKS_30 (30)
#define LED_TASK_STACK_SIZE 10240 * 5
#define LED_TASK_PRIO (25)
#define GPIO_HIGH (1)
#define GPIO_LOW (0)


char get_char(int column, int row)
{
    char info='n';
    if(column==1)
    {
        if(row==1)info='1';
        else if(row==2)info='4';
        else if(row==3)info='7';
        else if(row==4)info='*';

    }
    else if(column==2)
    {
        if(row==1)info='2';
        else if(row==2)info='5';
        else if(row==3)info='8';
        else if(row==4)info='0';
    }
    else if(column==3)
    {
        if(row==1)info='3';
        else if(row==2)info='6';
        else if(row==3)info='9';
        else if(row==4)info='#';
    }
    else if(column==4)
    {
        if(row==1)info='A';
        else if(row==2)info='B';
        else if(row==3)info='C';
        else if(row==4)info='D';
    }
    return info;
}

int get_row(int column_fun)
{
    int label=0;
    int row=0;
    int value_in1 = 1;
    int value_in2 = 1;
    int value_in3 = 1;
    int value_in4 = 1;
    int value_out1 = 1;
    int value_out2 = 1;
    int value_out3 = 1;
    int value_out4 = 1;

    if(column_fun==1){
        if(label==0){
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if(value_in1==1){
                label=1;
                row=1;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if(value_in1==1){
                label=1;
                row=2;
            }            
        }
        if(label==0){
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if(value_in1==1){
                label=1;
                row=3;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if(value_in1==1){
                label=1;
                row=4;
            }
        }
    }
    else if(column_fun==2)
    {
        if(label==0){
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if(value_in2==1){
                label=1;
                row=1;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if(value_in2==1){
                label=1;
                row=2;
            }            
        }
        if(label==0){
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if(value_in2==1){
                label=1;
                row=3;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if(value_in2==1){
                label=1;
                row=4;
            }
        }
    }
    else if(column_fun==3)
    {
        if(label==0){
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if(value_in3==1){
                label=1;
                row=1;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if(value_in3==1){
                label=1;
                row=2;
            }            
        }
        if(label==0){
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if(value_in3==1){
                label=1;
                row=3;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if(value_in3==1){
                label=1;
                row=4;
            }
        }
    }
    else if(column_fun==4)
    {
        if(label==0){
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if(value_in4==1){
                label=1;
                row=1;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if(value_in4==1){
                label=1;
                row=2;
            }            
        }
        if(label==0){
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if(value_in4==1){
                label=1;
                row=3;
            }
        }
        if(label==0){
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if(value_in4==1){
                label=1;
                row=4;
            }
        }
    }
    return row;



    
}

int get_column()
{
    int column=0;
    int value_in1 = 1;
    int value_in2 = 1;
    int value_in3 = 1;
    int value_in4 = 1;
    int value_out1 = 1;
    int value_out2 = 1;
    int value_out3 = 1;
    int value_out4 = 1;
    IoTGpioSetOutputVal(6, 0);
    IoTGpioSetOutputVal(8, 0);
    IoTGpioSetOutputVal(7, 0);
    IoTGpioSetOutputVal(2, 0);
    IoTGpioGetOutputVal(6, &value_out1);
    IoTGpioGetOutputVal(8, &value_out2);
    IoTGpioGetOutputVal(7, &value_out3);
    IoTGpioGetOutputVal(2, &value_out4);
    IoTGpioGetInputVal(9, &value_in1);
    IoTGpioGetInputVal(11, &value_in2);
    IoTGpioGetInputVal(12, &value_in3);
    IoTGpioGetInputVal(5, &value_in4);
    if(value_in1==0){
        column=1;
    }
    else if(value_in2==0){
        column=2;
    }
    else if(value_in3==0){
        column=3;
    }
    else if(value_in4==0){
        column=4;
    }
    //printf("value_out1=%d value_out2=%d value_out3=%d value_out4=%d\n", value_out1, value_out2, value_out3, value_out4);
    //printf("value_in1=%d value_in2=%d value_in3=%d value_in4=%d\n", value_in1, value_in2, value_in3, value_in4);
    return column;

    
}
