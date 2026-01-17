#define CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "sle_low_latency.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"
#include "hal_gpio.h"
#include "stdint.h"
#include "gpio.h"

#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
#define SLE_UART_BAUDRATE                   115200
#define SLE_UART_TRANSFER_SIZE              512
#define CONFIG_SLE_UART_BUS                 0
#define CONFIG_UART_TXD_PIN                 17
#define CONFIG_UART_RXD_PIN                 18

static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};

static void uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

static void uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = SLE_UART_BAUDRATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_SLE_UART_BUS);
    uapi_uart_init(CONFIG_SLE_UART_BUS, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

// 接收服务端数据并识别"123"
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    
    if (data == NULL || data->data_len == 0 || data->data == NULL) {
        osal_printk("Received empty data\r\n");
        return;
    }
    
    // 打印原始数据
    osal_printk("Received data: %.*s\r\n", data->data_len, data->data);
    
    // 识别"123"
    if (data->data_len == 3 && 
        data->data[0] == '1' && 
        data->data[1] == '2' && 
        data->data[2] == '3') {
        osal_printk("[Client] Detected target data: 123\r\n");
    }
}

// 接收服务端指示（空实现）
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
}

// UART接收中断（空实现）
static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    // 不处理UART输入
    unused(buffer);
    unused(length);
    unused(error);
}

// 客户端主任务
static void *sle_uart_client_task(const char *arg)
{
    unused(arg);

    uart_init_pin();
    uart_init_config();

    uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_client_read_int_handler);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Register uart callback fail.[%x]\r\n", ret);
        return NULL;
    }

    // 初始化SLE客户端，注册回调
    sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);

    // 主循环：保持连接
    while (1) {
        osal_msleep(SLE_UART_TASK_DURATION_MS);
    }
    
    return NULL;
}

static void sle_uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartClientTask",
                                      0x600);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

app_run(sle_uart_entry);