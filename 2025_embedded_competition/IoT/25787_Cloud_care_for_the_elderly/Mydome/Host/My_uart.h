#ifndef MY_UART_H
#define MY_UART_H
#define CONFIG_UART_TXD_PIN 7
#define CONFIG_UART_RXD_PIN 8
#define UART2_ID 2

#define UART_TRANSFER_SIZE 12

#define UART1_ID 1


#define CONFIG_UART1_TXD_PIN 15
#define CONFIG_UART1_RXD_PIN 16
#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID 1

void Usart1_init(void);
void Uart2_init(void);
void Uart1_printf(const char *format, ...);
void tjc_skip_page(uint8_t page_id);
void tjc_up_data(uint8_t page_id ,uint8_t data_id,uint16_t data_value);
#endif