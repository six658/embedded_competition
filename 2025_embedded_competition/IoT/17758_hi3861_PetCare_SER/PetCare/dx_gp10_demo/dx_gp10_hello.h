#ifndef __DX_GP10_HELLO_H
#define __DX_GP10_HELLO_H

#include <stdint.h>

void dx_gp10_uart_init(void);
int dx_gp10_read_line(char *buf, int max_len);
void dx_gp10_parse_gpgga(const char *nmea, double *lat, double *lon);

#endif