#include "bsp_init.h"
#include "stdio.h"
#include "hal_bsp_sht20.h"
#include "uart.h"
#include "..//wifi/weather.h"
#include <errno.h>  // 用于错误检测
#include <stdlib.h> 
#include <math.h>
/*串口接收缓冲区大小*/
#define UART_RX_MAX 512
uint8_t uart_rx_buffer[UART_RX_MAX];
/* 串口接收io*/
#define CONFIG_UART_TXD_PIN 8
#define CONFIG_UART_RXD_PIN 7
#define CONFIG_UART_PIN_MODE 2

#define COEFFICIENT_1000 1000.0
system_value_t systemValue = {0}; // 系统全局变量
uart_recv uart2_recv = {0};
// OLED显示屏显示任务
char oledShowBuff[50] = {0};
char *endptr;
float cpucset_f;
float gpucset_f;
  // 截断到1位小数

float dsbzs(char *ssmdbb)//数组传到函数时加个*
{
    float xsbzs = strtof(ssmdbb, &endptr);
    xsbzs = (int)(xsbzs * 10) / 10.0f;  // 截断到1位小数
    return(xsbzs);
}
void user_led_init(void)
{
    uapi_pin_set_mode(USER_LED, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_LED, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_LED, GPIO_LEVEL_HIGH);
}
void user_beep_init(void)
{
    uapi_pin_set_mode(USER_BEEP, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_BEEP, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
}
// 切换小车的工作状态

// 屏幕显示
void oled_show(void)
{
    /* 显示当前温度 */
    
    // char *endptr;
    // float cpucset_f = strtof(cpucset_Id, &endptr);
    // cpucset_f = (int)(cpucset_f * 10) / 10.0f;  // 截断到1位小数
    
    cpucset_f = dsbzs(cpucset_Id);
    if (sprintf(oledShowBuff, "cpucset: %.1f", cpucset_f) > 0) {
        printf("AAA%f",cpucset_f);
        SSD1306_ShowStr(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, oledShowBuff, TEXT_SIZE_16);
      
    }
    memset_s((char *)oledShowBuff, sizeof(oledShowBuff), 0, sizeof(oledShowBuff));
    if (sprintf((char *)oledShowBuff, "power: %.1fV", (float)(systemValue.battery_voltage) / COEFFICIENT_1000) > 0) {
        SSD1306_ShowStr(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, oledShowBuff, TEXT_SIZE_16);
    }
    /* 显示小车当前的状态 */

    /* 显示小车当前的速度 */
    
}
// 解析语音模块包
void voice_control_data(uint8_t *pstr)
{
    uint8_t cmd[6] = {0xAA, 0X55, 0X01, 0X00, 0x55, 0xAA};
    


    // uint8_t cmd-1[6] = {0xAA, 0X55, 0X06, 0X00, 0x55, 0xAA};
    switch (pstr[0]) {
        case 0x02: // 获取温湿度
            cmd[3] = (uint8_t)Temp;
            uart_send_buff(cmd, sizeof(cmd));
            printf("CS%d",Temp);
            break;
        case 0x04 : // 关闭智能面板
            SSD1306_OFF();

            break;
        case 0x03: // 打开智能面板
        case 0x05:
            SSD1306_ON();
            break;
        case 0x07: // 关闭智能面板
            cmd[2] = 0X06;
            cpucset_f = dsbzs(cpucset_Id);
            cmd[3] = (uint8_t)cpucset_f;
            uart_send_buff(cmd, sizeof(cmd));
            printf("cpuc=%d",cpucset_f);
            break;
        case 0x09: // 关闭智能面板
            cmd[2] = 0X08;
            gpucset_f = dsbzs(gpucset_Id);
            cmd[3] = (uint8_t)gpucset_f;
            uart_send_buff(cmd, sizeof(cmd));
            printf("gpuc=%d",gpucset_f);
            break;
        default:
            break;
    }
}
// 发送数据包
uint32_t uart_send_buff(uint8_t *str, uint16_t len)
{
    uint32_t ret = 0;
    ret = uapi_uart_write(UART_ID, str, len, 0xffffffff);
    if (ret != 0) {
        printf("send lenth:%d\n", ret);
    }
    return ret;
}
// 读取队列中接收到的回复 并打印
void recv_uart_hex(void)
{
    printf("recv:");
    for (uint16_t k = 0; k < uart2_recv.recv_len; k++) {
        /* code */
        printf("%X ", uart2_recv.recv[k]);
    }
    printf("\r\n");
    // 解析数据包
    voice_control_data(uart2_recv.recv);
    uart2_recv.recv_flag = 0;
}

/* 串口接收回调 */
void uart_read_handler(const void *buffer, uint16_t length, bool error)
{
    printf("CS%d",Temp);
    unused(error);
    uart2_recv.recv_len = 0;
    memset(uart2_recv.recv, 0, sizeof(uart2_recv.recv));
    memcpy_s(uart2_recv.recv, length, buffer, length);
    uart2_recv.recv_len = length;
    uart2_recv.recv_flag = 1;
}

/* 串口初始化配置*/
void app_uart_init_config(void)
{
    uart_buffer_config_t uart_buffer_config;
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);
    uart_attr_t attr = {
        .baud_rate = 115200, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};
    uart_buffer_config.rx_buffer_size = 512;
    uart_buffer_config.rx_buffer = uart_rx_buffer;
    uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(UART_ID);
    int res = uapi_uart_init(UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
    if (uapi_uart_register_rx_callback(UART_ID, UART_RX_CONDITION_MASK_IDLE, 1, uart_read_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", UART_BUS_0);
    }
}
// void app_uart_init_config(void)
// {
//     // 使用新头文件中的引脚配置
//     uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
//     uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);

//     uart_attr_t attr = {
//         .baud_rate = SLE_UART_BAUDRATE,
//         .data_bits = UART_DATA_BIT_8,
//         .stop_bits = UART_STOP_BIT_1,
//         .parity = UART_PARITY_NONE
//     };

//     uart_pin_config_t pin_config = {
//         .tx_pin = CONFIG_UART_TXD_PIN,
//         .rx_pin = CONFIG_UART_RXD_PIN,
//         .cts_pin = PIN_NONE,
//         .rts_pin = PIN_NONE
//     };
//     uapi_uart_deinit(CONFIG_UART_ID);
//     uapi_uart_init(CONFIG_UART_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
// }