#ifndef TCP_H
#define TCP_H

#include "lwip/def.h"
#include "lwip/sockets.h"
#include "lwip/netifapi.h"
#include "lwip/nettool/misc.h"
#include "lwip/ip4_addr.h"

#include "errcode.h"
#include "soc_osal.h"

#include "uart_yuy.h"
#include "DC_motor.h"
#include "hal_bsp_aw2013.h"
#include "bsp.h"
#include "hal_bsp_ssd1306.h"

#define TCP_SERVER_IP "%s"
#define TCP_SERVER_PORT 2198


// 定义最大问题数量
#define MAX_QUESTIONS 5

// 函数声明
int TCP_client_init(char * tcp_server_ip);
void process_received_data(int sockfd, char *recv_buf, int recv_len, 
                           uint8_t **answers, int *answer_waiting_state, 
                           int *need_send_uart, int answer_reported[]);
void handle_tcp_reinit(volatile int *need_reinit_tcp, char **tcp_server_ip, char **lhj_ip);
void process_answer_state_machine(int sockfd, uint8_t *answers, int *answer_waiting_state,
                                 int answer_reported[], int *need_send_uart, int question_num);
void send_uart_command(int state);
void process_pain_answer(int sockfd, int state, uint8_t answer);
void process_location_answer(int sockfd, uint8_t answer);




#endif