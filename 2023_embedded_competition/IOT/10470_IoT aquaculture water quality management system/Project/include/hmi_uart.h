#ifndef __HMI_UART__
#define __HMI_UART__

extern int orp_data[24];
extern float ph_data[24];
extern int orp_data2[24];
extern float ph_data2[24];

void uart_config(void);
void one_second_send(int time_hour,int time_minter,float wengdu,float ph,int opr);
void hmiData_init(void);
void DATA_SEND(void);
#endif