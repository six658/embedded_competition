#if defined(CONFIG_PWM_SUPPORT_LPM)
#include "pm_veto.h"
#endif
#include "common_def.h"
#include "pinctrl.h"
#include "pwm.h"
#include "tcxo.h"
#include "soc_osal.h"
#include "app_init.h"
#include "math.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "ws2812.h"
#include "sensor_collect.h"
#include "pwm_demo.h"
#define UART_BAUDRATE 115200
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 18
#define CONFIG_UART1_TXD_PIN 8
#define CONFIG_UART1_RXD_PIN 7 
#define CONFIG_UART1_PIN_MODE 2
#define CONFIG_UART1_BUS_ID 2
#define CONFIG_UART_INT_WAIT_MS 5
#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_DURATION_MS 1000
#define WS2812B_CNT 30
#define OFFSET_INCREMENT 1                        // 每次滚动的增量
#define MAX_LED_OFFSET (65535 - OFFSET_INCREMENT) // 防止溢出的阈值


static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
int key=0;
uint32_t led_colors[WS2812B_CNT] = {0};
uint32_t red = 0xff0000;
uint32_t blue = 0x0000ff;
uint32_t green = 0x00ff00;
uint32_t white = 0xffffff;
static uint8_t g_app_uart_int_rx_flag = 0;
static uart_buffer_config_t g_app_uart_buffer_config = {.rx_buffer = g_app_uart_rx_buff,
                                                        .rx_buffer_size = UART_TRANSFER_SIZE};
static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, CONFIG_UART1_PIN_MODE);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {.baud_rate = UART_BAUDRATE,
                        .data_bits = UART_DATA_BITS,
                        .stop_bits = UART_STOP_BITS,
                        .parity = UART_PARITY_BIT};

    uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(CONFIG_UART1_BUS_ID); // 重点，UART初始化之前需要去初始化，否则会报0x80001044
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
}
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);

    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }
    osal_printk("uart write data = %s\r\n", buff);
    if (strncmp((const char *)buff, "on",2) == 0) {  // 前2个字符匹配即视为"on"
        uint32_t grb_data[WS2812B_CNT];
        for (int i = 0; i < WS2812B_CNT; i++) {
             grb_data[i] = 0xFFFFFF;  // 每个 LED 都设置颜色     
        }
        ws2812b_send_color_8(grb_data);
        key=1;

    }
    if ((strncmp((const char *)buff, "off",3) == 0)|(strncmp((const char *)buff, "B",1) == 0)|(strncmp((const char *)buff, "D",1) == 0)) {  // 前2个字符匹配即视为"on"
        key=0;
        uint32_t grb_data[WS2812B_CNT];
        for (int i = 0; i < WS2812B_CNT; i++) {
             grb_data[i] = 0;  // 每个 LED 都设置颜色     
        }
        ws2812b_send_color_8(grb_data);
        fan_task("OFF");
    }

    if (strncmp((const char *)buff, "A",1) == 0) {  // 前2个字符匹配即视为"on"
        key=1;
        uint16_t offset = 0;
        generate_rainbow_colors(led_colors, offset); // 生成带有当前偏移的彩虹色
        ws2812b_send_color_8(led_colors);            // 发送颜色到LED
        if (offset >= MAX_LED_OFFSET) { // 增加偏移，实现滚动效果
            offset = 0;
        }
        offset += OFFSET_INCREMENT;
        osal_msleep(10);
    }
    if(strncmp((const char *)buff,"C",1)==0){ //打开风扇
        key=1;
        fan_task("ON");
    }
    if(strncmp((const char *)buff,"E",1)==0){ //打开风扇
        key=1;
        Sg92R4Task("ON");
    }
    if(strncmp((const char *)buff,"F",1)==0){ //打开风扇
        key=1;
        Sg92R4Task("OFF");
    }
    if (strncmp((const char *)buff, "G",1) == 0) {  // 前2个字符匹配即视为"on"
        uint32_t grb_data[WS2812B_CNT];
        for (int i = 0; i < WS2812B_CNT; i++) {
             grb_data[i] = 0xC8FF00;  // 每个 LED 都设置颜色     
        }
        ws2812b_send_color_8(grb_data);
        key=1;
    }
    osal_printk("key = %d\r\n",key);
    g_app_uart_int_rx_flag = 1;
}
void UART_SendNum(char *name,float number)
{
    char buffer[30]={0};
    int len=snprintf(buffer, sizeof(buffer), "%s=%d\xff\xff\xff", name, (int)(number*100));
    printf("%s",buffer);
    uapi_uart_write(CONFIG_UART1_BUS_ID,(const uint8_t *)buffer,len, 0);
    memset(buffer, 0, sizeof(buffer));
}
void uart_task(void)
{
    app_uart_init_pin();
    /* UART init config. */
    app_uart_init_config();
    osal_printk("uart%d int mode register receive callback start!\r\n", CONFIG_UART1_BUS_ID);
    if (uapi_uart_register_rx_callback(CONFIG_UART1_BUS_ID, UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE, 1,
                                       app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART1_BUS_ID);
    }
    else
    {
        osal_printk("uart%d int mode register receive callback fail!\r\n", CONFIG_UART1_BUS_ID);
    }
    ws2812b_send_color_8(led_colors);
    osal_printk("Color RGB start.\r\n"); 
    osal_msleep(UART_TASK_DURATION_MS);
}
// void uart_xuancai(void)
// {
//     uint16_t offset = 0;
//     if(key==1)
//     {   
//         //  osal_printk("kaile\r\n");
//         generate_rainbow_colors(led_colors, offset); // 生成带有当前偏移的彩虹色
//         ws2812b_send_color_8(led_colors);            // 发送颜色到LED
//         if (offset >= MAX_LED_OFFSET) { // 增加偏移，实现滚动效果
//             offset = 0;
//         }
//         offset += OFFSET_INCREMENT;
//         osal_msleep(10);
//     } 
// }
