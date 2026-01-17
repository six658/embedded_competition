#include "dx_gp10_hello.h"
#include <stdio.h>
#include <string.h>
#include "hi_uart.h"
#include "hi_io.h"

#define DX_GP10_UART_ID HI_UART_IDX_1
#define DX_GP10_UART_BAUDRATE 9600

void dx_gp10_uart_init(void) {
    hi_uart_attribute uart_attr = {
        .baud_rate = DX_GP10_UART_BAUDRATE,
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0
    };
    hi_io_set_func(HI_IO_NAME_GPIO_6, HI_IO_FUNC_GPIO_6_UART1_TXD); // TXD
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_UART1_RXD); // RXD
    hi_uart_init(DX_GP10_UART_ID, &uart_attr, NULL);
}

int dx_gp10_read_line(char *buf, int max_len) {
    int i = 0;
    char ch;
    while (i < max_len - 1) {
        if (hi_uart_read(DX_GP10_UART_ID, (uint8_t *)&ch, 1) == 1) {
            buf[i++] = ch;
            if (ch == '\n') break;
        }
    }
    buf[i] = '\0';
    return i;
}

// 简单解析GPGGA语句，获取纬度和经度
void dx_gp10_parse_gpgga(const char *nmea, double *lat, double *lon) {
    if (strncmp(nmea, "$GPGGA", 6) != 0) return;
    char temp[80];
    strcpy(temp, nmea);
    char *token = strtok(temp, ",");
    int field = 0;
    while (token) {
        field++;
        if (field == 3) *lat = atof(token);
        if (field == 5) *lon = atof(token);
        token = strtok(NULL, ",");
    }
}