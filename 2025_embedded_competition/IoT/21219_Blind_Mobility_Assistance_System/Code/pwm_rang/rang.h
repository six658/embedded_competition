#ifndef DTOF_TASK_H
#define DTOF_TASK_H

#include <stdint.h>  

#define UART_BAUDRATE          115200
#define UART_PARITY_BIT        0
#define UART_TRANSFER_SIZE     500

#define IOT_GPIO_RX           16
#define IOT_GPIO_TX           15

#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID   1

#define IOT_UART_IDX_1        1
#define DTOF_DATA_LEN         137
#define CRC_LEN               133

#define TASK_STACK_SIZE       1024
#define TASK_PRIO             24
typedef struct {
    int mathloog;     
    char* direction; 
} DtofResult;

void gpio_init(void);
void usr_uart_config(void);
void init_crc_table(void);
DtofResult dtof_task(void);

#endif