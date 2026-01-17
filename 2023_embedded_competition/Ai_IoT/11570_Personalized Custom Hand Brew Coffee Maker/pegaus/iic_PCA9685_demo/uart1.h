#ifndef UART_1_H
#define UART_1_H

typedef struct {
    unsigned char mode;
    unsigned char temp_1;
    unsigned short water_1;
    unsigned char temp_2;
    unsigned short water_2;
    unsigned char temp_3;
    unsigned short water_3;
    unsigned char powder;
    float speed;
    unsigned char split;
}make_coffee_struct;

typedef struct {
    unsigned short Duoji1; //舵机的0.5ms-2.5ms 映射到short的 500-2500(us)
    unsigned short Duoji2; //舵机的0.5ms-2.5ms 映射到short的 500-2500(us)
    unsigned short Bujin_pos; //步进电机控制的绝对位置，脉冲数/1000
    unsigned short water_limit; //加水上限，单位为g
    unsigned char temp_set;
    float water_speed;
}uart1_test_struct;




#endif