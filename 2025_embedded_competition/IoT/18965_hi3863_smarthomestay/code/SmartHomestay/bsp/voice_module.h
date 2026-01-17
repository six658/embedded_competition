#ifndef VOICE_MODULE_H
#define VOICE_MODULE_H

#include "bsp_init.h"

#define UART_RX_MAX 512
#define CONFIG_UART_TXD_PIN 8
#define CONFIG_UART_RXD_PIN 7
#define CONFIG_UART_PIN_MODE 2
#define UART_ID UART_BUS_2
#define COEFFICIENT_1000 1000.0




void voice_module_init(void);
void voice_control_task(void *argument);
// ================== 温度、湿度播报声明 ==================
void voice_report_temperature(void);
void voice_report_humidity(void);
// ================== END ==================





// extern uart_recv uart2_recv;
void voice_control_data(uint8_t *pstr);
uint32_t uart_send_buff(uint8_t *str, uint16_t len);
void uart_read_handler(const void *buffer, uint16_t length, bool error);
void recv_uart_hex(void);
void voice_report_intrusion(void);

#endif