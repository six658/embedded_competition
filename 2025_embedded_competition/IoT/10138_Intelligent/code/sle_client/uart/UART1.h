#ifndef UART1_H
#define UART1_H


#define uart_id  UART_BUS_1
#define uart1_txt GPIO_15
#define uart1_rxt GPIO_16


extern uint8_t voice_Cmd;    //右转标志位



void uart1_init(void);

#endif