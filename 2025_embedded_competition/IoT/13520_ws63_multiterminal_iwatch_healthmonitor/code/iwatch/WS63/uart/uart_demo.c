/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: UART Sample Source. \n
 *
 * History: \n
 * 2023-06-29, Create file. \n
 */
#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"

#define UART_BAUDRATE                      115200
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0
#define UART_TRANSFER_SIZE                 19
#define CONFIG_UART_INT_WAIT_MS            5

#define UART_TASK_STACK_SIZE               0x1000
#define UART_TASK_DURATION_MS              1000
#define UART_TASK_PRIO                     (osPriority_t)(17)

#define SENSOR_GROUP_SIZE                   88
#define SENSOR_TARGET_GROUP_INDEX           20

static uint8_t tx_start[1] = {0x8A};
static uint8_t tx_stop[1] = {0x88};
static uint8_t g_third_group_data[SENSOR_GROUP_SIZE] = {0};
static uint8_t g_received_group_count = 0;

    //心率(bpm)[source:27]
     uint8_t mks_heart_rate;
    //血氧(%)[source:27]
     uint8_t mks_spo2;
    //微循环 [source:27]
     uint8_t mks_bk;
    //疲劳指数 [source:27]
     uint8_t mks_tir;
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
static uint8_t g_app_uart_tx_buff[UART_TRANSFER_SIZE] = "health.n0.val=10";
#endif
static uint8_t g_app_uart_rx_buff[512] = { 0 };
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static uint8_t g_app_uart_int_rx_flag = 0;
#endif
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};
static uart_buffer_config_t g_app_uart_buffer_config1 = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = 512
};


static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID); 
    uapi_uart_init(CONFIG_UART_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

}

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
// 接收中断回调函数：在收到数据后由底层驱动调用
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
     unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", 1);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (length != SENSOR_GROUP_SIZE) {
        osal_printk("uart%d received unexpected length: %d\r\n", 1, length);
        return;
    }

    g_received_group_count++;

    if (g_received_group_count == SENSOR_TARGET_GROUP_INDEX) {
        if (memcpy_s(g_third_group_data, SENSOR_GROUP_SIZE, buff, SENSOR_GROUP_SIZE) != EOK) {
            osal_printk("Copy target group data fail!\r\n");
            return;
        }
    }

    g_app_uart_int_rx_flag = 1;
}

// 发送完成中断回调函数，用于输出调试信息
static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", 1, i, buff[i]);
    }
}
#endif

static void *uart_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    app_uart_init_pin();
    uapi_pin_set_mode(15, PIN_MODE_1);
    uapi_pin_set_mode(16, PIN_MODE_1);
    /* UART init config. */
    app_uart_init_config();
    uart_attr_t attr1 = {
        .baud_rate = 38400,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config1 = {
        .tx_pin = 15,
        .rx_pin = 16,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uapi_uart_deinit(1); // 先反初始化，避免重复初始化
    uapi_uart_init(1, &pin_config1, &attr1, NULL, &g_app_uart_buffer_config1); // 初始化UART


#if defined(CONFIG_UART_INT_TRANSFER_MODE)
    osal_printk("uart%d int mode register receive callback start!\r\n", 1);
    if (uapi_uart_register_rx_callback(1, UART_RX_CONDITION_FULL_OR_IDLE,
                                       1, app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", 1);
    }
#endif
    osal_msleep(30000);
    mks_heart_rate=55;
    mks_spo2=66;
    mks_bk=77;
    mks_tir=88;
    g_app_uart_tx_buff[16]=0xff;
    g_app_uart_tx_buff[17]=0xff;
    g_app_uart_tx_buff[18]=0xff;
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
    // 3. 注册中断接收回调函数
    osal_printk("uart%d int mode register receive callback start!\r\n", 1);
    if (uapi_uart_register_rx_callback(1, UART_RX_CONDITION_FULL_OR_IDLE,
                                       1, app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", 1);
    }
#endif
    while (1) {
        osal_msleep(UART_TASK_DURATION_MS);
        
        

#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
        osal_printk("uart%d poll mode send start!, len = %d\r\n", CONFIG_UART_BUS_ID, sizeof(g_app_uart_rx_buff));
        (void)uapi_watchdog_kick();
        g_app_uart_tx_buff[8]=0x30;
        g_app_uart_tx_buff[14]=mks_heart_rate/10+0x30;
        g_app_uart_tx_buff[15]=mks_heart_rate%10+0x30;
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, UART_TRANSFER_SIZE, 0) == UART_TRANSFER_SIZE) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
        g_app_uart_tx_buff[8]=0x31;
        g_app_uart_tx_buff[14]=mks_spo2/10+0x30;
        g_app_uart_tx_buff[15]=mks_spo2%10+0x30;
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, UART_TRANSFER_SIZE, 0) == UART_TRANSFER_SIZE) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
        g_app_uart_tx_buff[8]=0x32;
        g_app_uart_tx_buff[14]=mks_bk/10+0x30;
        g_app_uart_tx_buff[15]=mks_bk%10+0x30;
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, UART_TRANSFER_SIZE, 0) == UART_TRANSFER_SIZE) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
        g_app_uart_tx_buff[8]=0x33;
        g_app_uart_tx_buff[14]=mks_tir/10+0x30;
        g_app_uart_tx_buff[15]=mks_tir%10+0x30;
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, UART_TRANSFER_SIZE, 0) == UART_TRANSFER_SIZE) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
        if (uapi_uart_read(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, UART_TRANSFER_SIZE, 0) > 0) {
            osal_printk("uart%d poll mode receive succ!, g_app_uart_rx_buff = %s\r\n", CONFIG_UART_BUS_ID,
                        g_app_uart_rx_buff);
        }

#endif
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
        // 等待标志位置位（表示数据已通过中断收到）
        // 启动传感器
        g_received_group_count = 0;
        g_app_uart_int_rx_flag = 0;
        uapi_uart_write_int(1, tx_start, 1, 0, app_uart_write_int_handler);
while (g_received_group_count < SENSOR_TARGET_GROUP_INDEX) {
        if (g_app_uart_int_rx_flag == 1) {
            g_app_uart_int_rx_flag = 0;
            osal_printk("Received group %d\r\n", g_received_group_count);
        } else {
            osal_msleep(CONFIG_UART_INT_WAIT_MS);
        }
    }

    // 关闭传感器
    uapi_uart_write_int(1, tx_stop, 1, 0, app_uart_write_int_handler);

    // 打印数据
    osal_printk("=== Group  data ===\r\n");
    for (int i = 0; i < SENSOR_GROUP_SIZE; i++) {
        osal_printk("0x%02X ", g_third_group_data[i]);
        if ((i + 1) % 16 == 0) {
            osal_printk("\r\n");}
        if(i==65){
             mks_heart_rate =  (uint8_t)g_third_group_data[i];}
        if(i==66){
             mks_spo2 = (uint8_t)g_third_group_data[i];}
        if(i==67){
             mks_bk = (uint8_t)g_third_group_data[i];}
        if(i==68){
             mks_tir = (uint8_t)g_third_group_data[i];}
    }
    osal_printk("\r\n");







      
        


#endif
    }

    return NULL;
}

static void uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)uart_task, 0, "UartTask", UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, UART_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the uart_entry. */
app_run(uart_entry);