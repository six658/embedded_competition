#ifndef MAKE_COFFEE_HANDLE_H
#define MAKE_COFFEE_HANDLE_H

typedef enum{
    SLEEP,AWAITING,HUOSHAN,YIDAOLIU,SANDUANSHI,SILIUFA,POTWARM,POWDER_ADDING
}make_coffee_state_machine;

typedef struct{
    unsigned short Duoji1; //舵机的0.5ms-2.5ms 映射到short的 500-2500(us)
    unsigned short Duoji2; //舵机的0.5ms-2.5ms 映射到short的 500-2500(us)
    unsigned short Bujin_pos; //步进电机控制的绝对位置，脉冲数/1000
    unsigned short water_limit; //加水上限，单位为g
    float water_speed;
    unsigned short temp_set_now;
}coffee_machine_data;

#define BUJIN_ORIGIN 0
#define BUJIN_LOW 0
#define BUJIN_MIDDLE 3
#define BUJIN_STAY 5
#define BUJIN_HIGH 5

#endif