#include "voice_module.h"
#include "mqtt.h"


// 声明外部变量
extern msg_data_t sys_msg_data;

uint8_t uart_rx_buffer[UART_RX_MAX];
uart_recv uart2_recv = {0};

void voice_module_init(void) {

    uapi_pin_init();
    
    // 初始化串口
    uart_buffer_config_t uart_buffer_config;
    
    // 设置串口引脚模式
    errcode_t pin_res1 = uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
    errcode_t pin_res2 = uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);
    
    if (pin_res1 != ERRCODE_SUCC || pin_res2 != ERRCODE_SUCC) {
        printf("uart pin set mode failed: tx_res=%d, rx_res=%d\r\n", pin_res1, pin_res2);
        return;
    }
    
    uart_attr_t attr = {
        .baud_rate = 115200, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};
    uart_buffer_config.rx_buffer_size = UART_RX_MAX;
    uart_buffer_config.rx_buffer = uart_rx_buffer;
    
    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,  // 使用8 (S_MGPIO8)
        .rx_pin = CONFIG_UART_RXD_PIN,  // 使用7 (S_MGPIO7)
        .cts_pin = PIN_NONE, 
        .rts_pin = PIN_NONE
    };
    
    // 先反初始化，再初始化
    uapi_uart_deinit(UART_ID);
    int res = uapi_uart_init(UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
        return;
    }
    
    if (uapi_uart_register_rx_callback(UART_ID, 0x01, 1, uart_read_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", UART_BUS_0);
    } else {
        printf("uart register rx callback failed\r\n");
    }
}

void voice_control_task(void *argument) {
    unused(argument);
    uint8_t buffer[UART_RX_MAX];
    uint16_t length;

    while (1) {
        if (uart2_recv.recv_flag) {
            length = uart2_recv.recv_len;
            memcpy(buffer, uart2_recv.recv, length);

            // 解析语音指令
            voice_control_data(buffer);

            uart2_recv.recv_flag = 0;
        }
        osal_msleep(2);
    }
}

//  语音控制主入口 
void voice_control_data(uint8_t *pstr) {
    switch (pstr[0]) {
        case 0x02: // 播报温度
            voice_report_temperature();
            break;
        case 0x03: // 播报湿度
            voice_report_humidity();
            break;
        case 0x09: // 打开蜂鸣器
            uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
            break;
        case 0x0A: // 关闭蜂鸣器
            uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
            break;
        case 0x0B: // 切换回自动模式
            sys_msg_data.buzzerMode = BUZZER_MODE_AUTO;
            break;
        
        default:
            break;
    }
}

// 串口接收回调
void uart_read_handler(const void *buffer, uint16_t length, bool error) {
    unused(error);
    uart2_recv.recv_len = 0;
    memset(uart2_recv.recv, 0, sizeof(uart2_recv.recv));
    memcpy_s(uart2_recv.recv, length, buffer, length);
    uart2_recv.recv_len = length;
    uart2_recv.recv_flag = 1;
}

// 发送数据包
uint32_t uart_send_buff(uint8_t *str, uint16_t len) {
    uint32_t ret = 0;
    ret = uapi_uart_write(UART_ID, str, len, 0xffffffff);
    if (ret != 0) {
        printf("send lenth:%d\n", ret);
    }
    return ret;
}

// 读取队列中接收到的回复 并打印
void recv_uart_hex(void) {
    if (uart2_recv.recv_len == 0) {
        printf("recv_uart_hex: no data!\n");
        return;
    }
    printf("recv:");
    for (uint16_t k = 0; k < uart2_recv.recv_len; k++) {
        printf("%02X ", uart2_recv.recv[k]);
    }
    printf("\r\n");
    // 解析数据包前判断长度
    if (uart2_recv.recv_len >= 1) {
        voice_control_data(uart2_recv.recv);
    }
    uart2_recv.recv_flag = 0;
}

// 语音播报温度
void voice_report_temperature(void) {
    uint8_t cmd[6] = {0xAA, 0X55, 0X00, 0X00, 0x55, 0xAA};
    cmd[3] = (uint8_t)sys_msg_data.temperature;
    uart_send_buff(cmd, sizeof(cmd));
}


// 语音播报湿度
void voice_report_humidity(void) {
    uint8_t cmd[6] = {0xAA, 0X55, 0X01, 0X00, 0x55, 0xAA}; // 协议严格6字节 
    cmd[3] = (uint8_t)sys_msg_data.humidity;
    uart_send_buff(cmd, sizeof(cmd));
}


// 语音播报非法入侵
void voice_report_intrusion(void) {
    uint8_t cmd[5] = {0xAA, 0x55, 0x02, 0x55, 0xAA};
    uart_send_buff(cmd, sizeof(cmd));
}


// 语音播报火灾
void voice_report_fire(void) {
    uint8_t cmd[5] = {0xAA, 0x55, 0x03, 0x55, 0xAA}; 
    uart_send_buff(cmd, sizeof(cmd));
}


// 语音播报烟雾 
void voice_report_smoke(void) {
    uint8_t cmd[5] = {0xAA, 0x55, 0x04, 0x55, 0xAA};
    uart_send_buff(cmd, sizeof(cmd));
}

