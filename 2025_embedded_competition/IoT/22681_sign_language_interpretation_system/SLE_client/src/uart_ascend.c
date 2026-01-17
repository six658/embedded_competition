#include "../inc/uart_ascend.h"

uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
uint8_t g_app_uart_int_rx_flag = 0;
uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE};

void uart_init(void)
{
    uapi_pin_set_mode(CONFIG_UART0_TXD_PIN, CONFIG_UART0_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART0_RXD_PIN, CONFIG_UART0_PIN_MODE);

    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT};

    uart_pin_config_t pin_config = {
        .tx_pin = S_MGPIO0,
        .rx_pin = S_MGPIO1,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE};

    uapi_uart_deinit(CONFIG_UART0_BUS_ID);
    int res = uapi_uart_init(CONFIG_UART0_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
    if (res != 0)
    {
        printf("UART初始化失败，错误码：%02x\r\n", res);
    }
}

bool g_data_complete = false;

void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0)
    {
        osal_printk("uart%d 中断模式接收数据非法！\r\n", CONFIG_UART0_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, sizeof(g_app_uart_rx_buff), buff, length) != EOK)
    {
        osal_printk("uart%d 中断模式数据拷贝失败！\r\n", CONFIG_UART0_BUS_ID);
        return;
    }
    g_app_uart_rx_buff[length] = '\0';
    osal_printk("uart 接收到的数据：%s\r\n", g_app_uart_rx_buff);

    send_command_to_server((const char *)g_app_uart_rx_buff, "测试服务", "手语终端");
    osal_printk("发送数据成功\r\n");

    for (uint16_t i = 0; i < length; i++)
    {
        if (buff[i] == 'f')
        {
            g_app_uart_rx_buff[i] = 'f';
            g_data_complete = true;
            break;
        }
    }

    if (g_data_complete)
    {
        osal_printk("uart 接收到完整的数据：%s\r\n", g_app_uart_rx_buff);
        send_command_to_server((const char *)g_app_uart_rx_buff, "测试服务", "手语服务终端");
        osal_printk("发送数据成功\r\n");
        g_data_complete = false;
        memset(g_app_uart_rx_buff, 0, sizeof(g_app_uart_rx_buff));
    }
    else
    {
        osal_printk("uart 接收到部分数据，等待更多数据...\r\n");
    }
}