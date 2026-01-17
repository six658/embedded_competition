#include "TCP.h"

//TCP初始化
int TCP_client_init(char * tcp_server_ip) 
{
    int tcp_client;
    // 正确判断 socket 创建是否失败
    if ((tcp_client = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        printf("create socket failed!\r\n");
        return -1;  
    }
    printf("create socket succ!\r\n");

    struct sockaddr_in send_addr;
    send_addr.sin_family = AF_INET;
    send_addr.sin_port = htons(TCP_SERVER_PORT);
    send_addr.sin_addr.s_addr = inet_addr(tcp_server_ip);

    
    while (connect(tcp_client, (struct sockaddr *)&send_addr, sizeof(send_addr)) != 0) {
        // 关闭套接字，避免资源泄漏
        lwip_close(tcp_client);
        osal_msleep(1000);
        // 重新创建套接字
        if ((tcp_client = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
            printf("create socket failed!\r\n");
            return -1;  
        }
    }
    
    return tcp_client;  
}


// 处理接收到的数据
void process_received_data(int sockfd, char *recv_buf, int recv_len, 
                           uint8_t **answers, int *answer_waiting_state, 
                           int *need_send_uart, int answer_reported[]) {
    unused(sockfd);
    if (recv_len > 0) {
        recv_buf[recv_len] = '\0';
        if (strcmp((const char*)recv_buf, "begin") == 0) {
            ClearAnswerList();
            *answers = getAnswerList();
            *answer_waiting_state = 0;
            memset(answer_reported, 0, MAX_QUESTIONS * sizeof(int));
            my_io_setval(LED_IO, GPIO_LEVEL_LOW);
            *need_send_uart = 1;
            printf("我正在进入语音控制\n");
        }
    }
}

// 处理TCP重新初始化（修正参数类型）
void handle_tcp_reinit(volatile int *need_reinit_tcp, char **tcp_server_ip, char **lhj_ip) {
    if (*need_reinit_tcp == 1) {
        SSD1306_CLS();
        SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "TCP_DISCONNECT", TEXT_SIZE_16);
        *tcp_server_ip = *lhj_ip;  // 修正指针赋值
        *lhj_ip = NULL;
        *need_reinit_tcp = 0;
    }
}

// 处理回答状态机
void process_answer_state_machine(int sockfd, uint8_t *answers, int *answer_waiting_state,
                                 int answer_reported[], int *need_send_uart, int question_num) {
    if (*answer_waiting_state >= 0 && *answer_waiting_state <= question_num && answers != NULL) {
        // 发送UART命令
        if (*need_send_uart) {
            send_uart_command(*answer_waiting_state);
            *need_send_uart = 0;
        }

        // 处理回答数据
        if (answers[*answer_waiting_state] != 0 && !answer_reported[*answer_waiting_state]) {
            if (*answer_waiting_state < 3) {
                process_pain_answer(sockfd, *answer_waiting_state, answers[*answer_waiting_state]);
            } else if (*answer_waiting_state == 3) {
                process_location_answer(sockfd, answers[3]);
            }
            answer_reported[*answer_waiting_state] = 1;
            osal_mdelay(200);
            (*answer_waiting_state)++;
            
            if (*answer_waiting_state < question_num) {
                *need_send_uart = 1;
            } else {                       
                send(sockfd, "end\r\n", strlen("end\r\n"), 0);
                my_io_setval(LED_IO, GPIO_LEVEL_HIGH);
                *answer_waiting_state = -1;
            }
        }
    }
}

// 发送UART命令帧
void send_uart_command(int state) {
    switch (state) {
        case 0:
            UART_SendFrame(0xAA, 0x55, 0x01, 0x01, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        case 1:
            UART_SendFrame(0xAA, 0x55, 0x02, 0x02, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        case 2:
            UART_SendFrame(0xAA, 0x55, 0x03, 0x03, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        case 3:
            UART_SendFrame(0xAA, 0x55, 0x07, 0x07, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        default: break;
    }
}

// 处理疼痛问题回答
void process_pain_answer(int sockfd, int state, uint8_t answer) {
    switch (answer) {
        case 1:
            switch(state) {
                case 0: send(sockfd, "肚子痛\r\n", strlen("肚子痛\r\n"), 0); break;
                case 1: send(sockfd, "头痛\r\n", strlen("头痛\r\n"), 0); break;
                case 2: send(sockfd, "额头痛\r\n", strlen("额头痛\r\n"), 0); break;
                default: break;
            }
            break;
        case 2:
            switch(state) {
                case 0: send(sockfd, "肚子不痛\r\n", strlen("肚子不痛\r\n"), 0); break;
                case 1: send(sockfd, "头不痛\r\n", strlen("头不痛\r\n"), 0); break;
                case 2: send(sockfd, "额头不痛\r\n", strlen("额头不痛\r\n"), 0); break;
                default: break;
            }
            break;
        default:
            break;
    }
}

// 处理地点问题回答
void process_location_answer(int sockfd, uint8_t answer) {
    unused(sockfd);
    switch (answer) {
        case 4:
            my_io_setval(GPIO_03, GPIO_LEVEL_LOW);
            my_io_setval(GPIO_06, GPIO_LEVEL_LOW);
            Motor_Speed_Run1(0);
            UART_SendFrame(0xAA, 0x55, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        case 5:
            my_io_setval(GPIO_06, GPIO_LEVEL_LOW);
            Motor_Speed_Run1(0);
            Motor_Speed_Run0(0);
            AW2013_Control_RGB(0, 0, 0);
            UART_SendFrame(0xAA, 0x55, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        case 6:
            my_io_setval(GPIO_03, GPIO_LEVEL_LOW);
            Motor_Speed_Run1(0);
            Motor_Speed_Run0(0);
            AW2013_Control_RGB(0, 0, 0);
            UART_SendFrame(0xAA, 0x55, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x55, 0xAA);
            break;
        default: break;
    }
}