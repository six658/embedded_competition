#ifndef __UDP_RECV_TASK_H
#define __UDP_RECV_TASK_H
#include "hi_types_base.h"

void uart_send_buff(char *str, hi_u16 len);
void udp_recv_task(void);

#endif

