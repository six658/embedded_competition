#ifndef BSP_UART_H
#define BSP_UART_H


void UART1_Init(void);
void UART2_Init(void);
void UART1_Send_Data(unsigned char *data);
uint16_t UART1_Read_Data(char *buf , int len);
void UART2_Send_Data(unsigned char *data);
uint16_t UART2_Read_Data(char *buf , int len);

#endif