#include "hi3863_comm.h"
#include "buzzer_control.h"
#include <stdio.h>
#include <hi_uart.h>
#include <hi_gpio.h>
#include <hi_stdlib.h>

#define UART_IDX HI_UART_IDX_1
#define BAUD_RATE 115200

static bool initialized = false;

// 初始化Hi3863通信
bool init_hi3863_communication() {
    // 配置UART参数
    hi_uart_init_param init_param = {0};
    init_param.baud_rate = BAUD_RATE;
    init_param.data_bits = HI_UART_DATA_BITS_8;
    init_param.parity = HI_UART_PARITY_NONE;
    init_param.stop_bits = HI_UART_STOP_BITS_1;
    init_param.flow_control = HI_UART_FLOW_CONTROL_DISABLE;
    
    // 初始化UART
    if (hi_uart_init(UART_IDX, &init_param) != HI_ERR_SUCCESS) {
        printf("Failed to initialize UART\n");
        return false;
    }
    
    // 配置GPIO复用为UART
    hi_gpio_set_func(2, HI_GPIO_FUNC_2_UART1_TXD);  // GPIO2作为UART1_TXD
    hi_gpio_set_func(3, HI_GPIO_FUNC_3_UART1_RXD);  // GPIO3作为UART1_RXD
    
    initialized = true;
    printf("Hi3863 communication initialized\n");
    return true;
}

// 发送警报信息到Hi3863
bool send_alert_to_hi3863(AlertType alert_type) {
    if (!initialized) return false;
    
    uint8_t message[2] = {0xAA, alert_type};
    uint32_t sent_len = 0;
    
    // 发送消息
    if (hi_uart_write(UART_IDX, message, 2, &sent_len) != HI_ERR_SUCCESS || sent_len != 2) {
        printf("Failed to send alert message\n");
        return false;
    }
    
    printf("Alert sent: %d\n", alert_type);
    return true;
}

// 处理来自Hi3863的消息
void handle_hi3863_messages() {
    if (!initialized) return;
    
    uint8_t buffer[32];
    uint32_t read_len = 0;
    
    // 读取UART数据
    if (hi_uart_read(UART_IDX, buffer, sizeof(buffer), &read_len) == HI_ERR_SUCCESS && read_len > 0) {
        // 处理接收到的消息
        for (uint32_t i = 0; i < read_len; i++) {
            printf("Received UART data: 0x%02X\n", buffer[i]);
        }
    }
}

// 清理资源
void deinit_hi3863_communication() {
    if (!initialized) return;
    
    // 关闭UART
    hi_uart_deinit(UART_IDX);
    
    initialized = false;
    printf("Hi3863 communication deinitialized\n");
}  